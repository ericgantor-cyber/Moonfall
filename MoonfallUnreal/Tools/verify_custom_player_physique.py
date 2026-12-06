"""Verify the exported custom body survives a real Blender FBX round trip.
Run in a separate background Blender process after export_custom_player_physique.py.
This is asset conversion evidence, not Unreal gameplay or native build evidence.
"""
import json
import hashlib
import math
from itertools import product
from pathlib import Path
import bpy
import os
from mathutils import Matrix

ROOT = Path(__file__).resolve().parents[1]
ALLOWED_BODIES = ("SK_MF_CustomPlayerPhysiquePilot", "SK_MF_FantasyBody_Slender", "SK_MF_FantasyBody_Broad", "SK_MF_FantasyBody_Sturdy")
NAME = os.environ.get("MOONFALL_CUSTOM_BODY", ALLOWED_BODIES[0])
if NAME not in ALLOWED_BODIES:
    raise RuntimeError("Unknown custom body name: " + NAME)
SOURCE = ROOT / "Art/Production/Rigs" / (NAME + ".gltf")
FBX = ROOT / "Saved/CustomPlayerArt" / (NAME + ".fbx")
REPORT = FBX.with_name("roundtrip-report.json" if NAME == ALLOWED_BODIES[0] else NAME + "-roundtrip-report.json")
NAMES = ("MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning")

def inspect_pose_deformation(mesh, rig, keys, faces):
    """Exercise Blender's actual armature modifier, not just raw shape keys."""
    poses = {
        "stride_sample": (("thigh_l", "X", 18), ("thigh_r", "X", -18),
                          ("calf_r", "X", 20), ("upper_arm_l", "X", -12)),
        "arm_flex_sample": (("upper_arm_l", "Z", 15), ("forearm_l", "X", 25),
                            ("upper_arm_r", "Z", -10), ("forearm_r", "X", 20)),
        "torso_turn_sample": (("spine", "Y", 12), ("chest", "Y", 15),
                              ("thigh_r", "X", 10)),
    }
    saved_pose = {bone.name: bone.matrix_basis.copy() for bone in rig.pose.bones}
    saved_values = {name: keys.key_blocks[name].value for name in NAMES}
    def sample(weight):
        for name in NAMES:
            keys.key_blocks[name].value = weight
        bpy.context.view_layer.update()
        evaluated = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
        data = evaluated.to_mesh()
        try:
            if len(data.vertices) != len(mesh.data.vertices):
                raise RuntimeError("Pose changed vertex count.")
            points = [evaluated.matrix_world @ vertex.co for vertex in data.vertices]
            if any(not math.isfinite(v) for point in points for v in point):
                raise RuntimeError("Nonfinite skinned position.")
            return points
        finally:
            evaluated.to_mesh_clear()
    def rms(a, b):
        return math.sqrt(sum((x-y).length_squared for x, y in zip(a, b))/len(a))
    def face_normal(points, face):
        a, b, c = (points[i] for i in face)
        return (b-a).cross(c-a)
    reports = {}
    try:
        neutral = sample(0.0)
        for name, rotations in poses.items():
            for bone in rig.pose.bones:
                bone.matrix_basis = saved_pose[bone.name]
            for bone_name, axis, degrees in rotations:
                bone = rig.pose.bones[bone_name]
                bone.matrix_basis = saved_pose[bone_name] @ Matrix.Rotation(
                    math.radians(degrees), 4, axis)
            posed = sample(0.0)
            motion = rms(neutral, posed)
            if not math.isfinite(motion) or motion < 0.001:
                raise RuntimeError("Armature pose did not deform mesh: " + name)
            reference = [face_normal(posed, face) for face in faces]
            if any(n.length <= 1e-12 for n in reference):
                raise RuntimeError("Collapsed triangle in posed baseline: " + name)
            minimum, maximum, min_cosine = float("inf"), 0.0, 1.0
            effects = []
            for weight in (0.5, 1.0):
                grown = sample(weight)
                effect = rms(posed, grown)
                if not math.isfinite(effect) or effect <= 0.0001:
                    raise RuntimeError("Physique morph lost under skinning: " + name)
                effects.append(effect)
                for face, original in zip(faces, reference):
                    normal = face_normal(grown, face)
                    ratio = normal.length / original.length
                    if not math.isfinite(ratio) or not 0.2 <= ratio <= 5.0:
                        raise RuntimeError("Excessive posed morph deformation: " + name)
                    cosine = normal.dot(original) / (normal.length * original.length)
                    if not math.isfinite(cosine) or cosine <= 0.0:
                        raise RuntimeError("Folded posed morph triangle: " + name)
                    minimum, maximum = min(minimum, ratio), max(maximum, ratio)
                    min_cosine = min(min_cosine, cosine)
            if effects[1] <= effects[0]:
                raise RuntimeError("Full physique failed to exceed half physique: " + name)
            reports[name] = {"motion_rms_m": motion, "half_growth_rms_m": effects[0],
                             "full_growth_rms_m": effects[1], "min_area_ratio": minimum,
                             "max_area_ratio": maximum, "min_normal_cosine": min_cosine,
                             "triangle_samples": len(faces)*2}
    finally:
        for bone in rig.pose.bones:
            bone.matrix_basis = saved_pose[bone.name]
        for name, value in saved_values.items():
            keys.key_blocks[name].value = value
        bpy.context.view_layer.update()
    return reports

def inspect():
    objects = list(bpy.context.scene.objects)
    rigs = [o for o in objects if o.type == "ARMATURE"]
    if len(rigs) != 1:
        raise RuntimeError("Expected exactly one armature.")
    rig = rigs[0]
    # Blender's glTF importer can create a mesh used solely as a pose-bone
    # display shape. Exclude only actual referenced display helpers, never
    # ignore extra body geometry by name or weaken the skin/morph checks.
    display_shapes = {bone.custom_shape for bone in rig.pose.bones if bone.custom_shape}
    meshes = []
    for obj in objects:
        if obj.type != "MESH":
            continue
        is_skinned = any(m.type == "ARMATURE" for m in obj.modifiers)
        if obj in display_shapes and not is_skinned and obj.data.shape_keys is None:
            print("Excluded pose-bone display helper:", obj.name, flush=True)
            continue
        meshes.append(obj)
    print("Scene objects:", [(o.name, o.type, o.parent.name if o.parent else None) for o in objects], flush=True)
    print("Body mesh count:", len(meshes), "Armature count:", len(rigs), flush=True)
    if len(meshes) != 1:
        raise RuntimeError("Expected exactly one body mesh after excluding verified bone display helpers.")
    mesh, rig = meshes[0], rigs[0]
    bones = sorted(b.name for b in rig.data.bones)
    if len(bones) != 18 or not any(m.type == "ARMATURE" and m.object == rig for m in mesh.modifiers):
        raise RuntimeError("Missing original 18-bone skin.")
    keys = mesh.data.shape_keys
    if keys is None or {k.name for k in keys.key_blocks[1:]} != set(NAMES):
        raise RuntimeError("Shape target names changed or targets were lost.")
    basis = keys.reference_key
    world = mesh.matrix_world
    linear = world.to_3x3()
    points = [world @ p.co for p in basis.data]
    if not points or any(not math.isfinite(v) for p in points for v in p):
        raise RuntimeError("Invalid body coordinates.")
    height = max(p.z for p in points) - min(p.z for p in points)
    if not 1.7 <= height <= 1.95:
        raise RuntimeError("Body height is not in expected metre scale: " + str(height))
    groups = {g.index for g in mesh.vertex_groups if g.name in bones}
    for vertex in mesh.data.vertices:
        total = sum(g.weight for g in vertex.groups if g.group in groups)
        if not math.isfinite(total) or abs(total - 1.0) > 0.005:
            raise RuntimeError("Invalid skin weight at vertex " + str(vertex.index))
    morphs = {}
    vectors = []
    profiles = {}
    for name in NAMES:
        key = keys.key_blocks[name]
        if len(key.data) != len(basis.data):
            raise RuntimeError("Morph topology mismatch: " + name)
        delta = [linear @ (v.co - b.co) for v, b in zip(key.data, basis.data)]
        vectors.append(delta)
        lengths = [v.length for v in delta]
        if not lengths or any(not math.isfinite(x) for x in lengths):
            raise RuntimeError("Nonfinite morph data: " + name)
        maximum = max(lengths)
        if not 0.0001 < maximum < 0.12:
            raise RuntimeError("Morph displacement outside expected range: " + name)
        morphs[name] = maximum
        profiles[name] = {"rms_m": math.sqrt(sum(x*x for x in lengths)/len(lengths)),
                          "active_vertices": sum(x > 0.0001 for x in lengths)}
    mesh.data.calc_loop_triangles()
    faces = [tuple(t.vertices) for t in mesh.data.loop_triangles]
    def face_normal(positions, face):
        a, b, c = (positions[i] for i in face)
        return (b-a).cross(c-a)
    base = [face_normal(points, face) for face in faces]
    areas = [normal.length for normal in base]
    if not areas or any(not math.isfinite(x) or x <= 1e-12 for x in areas):
        raise RuntimeError("Degenerate baseline triangle.")
    low, high, cosine_min = float("inf"), 0.0, 1.0
    samples = 0
    for blend in product((0.0, 0.5, 1.0), repeat=4):
        deformed = [p + vectors[0][i]*blend[0] + vectors[1][i]*blend[1]
                    + vectors[2][i]*blend[2] + vectors[3][i]*blend[3]
                    for i, p in enumerate(points)]
        for face, original, area in zip(faces, base, areas):
            normal = face_normal(deformed, face)
            size = normal.length
            ratio = size / area
            if not math.isfinite(ratio) or not 0.5 <= ratio <= 2.0:
                raise RuntimeError("Excessive triangle deformation: " + str(blend))
            cosine = normal.dot(original) / (size * area)
            if not math.isfinite(cosine) or cosine <= 0.5:
                raise RuntimeError("Folded triangle: " + str(blend))
            low, high = min(low, ratio), max(high, ratio)
            cosine_min = min(cosine_min, cosine)
            samples += 1
    pose_report = inspect_pose_deformation(mesh, rig, keys, faces)
    return {"vertices": len(mesh.data.vertices), "triangles": len(faces),
            "height_m": height, "bones": bones, "max_morph_displacement_m": morphs,
            "morph_profiles": profiles, "posed_deformation": pose_report, "combined_deformation": {
                "combinations": 81, "triangle_samples": samples,
                "min_area_ratio": low, "max_area_ratio": high,
                "min_normal_cosine": cosine_min}}

def run():
    if not bpy.app.background or not SOURCE.is_file() or not FBX.is_file() or REPORT.exists():
        raise RuntimeError("Run in background with source, FBX and a fresh report destination.")
    source_sha256 = hashlib.sha256(SOURCE.read_bytes()).hexdigest()
    fbx_sha256 = hashlib.sha256(FBX.read_bytes()).hexdigest()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "FINISHED" not in bpy.ops.import_scene.gltf(filepath=str(SOURCE)):
        raise RuntimeError("Source glTF import failed.")
    source = inspect()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "FINISHED" not in bpy.ops.import_scene.fbx(filepath=str(FBX)):
        raise RuntimeError("FBX reimport failed.")
    result = inspect()
    if (result["bones"] != source["bones"] or result["triangles"] != source["triangles"]
            or result["vertices"] != source["vertices"]):
        raise RuntimeError("FBX changed skeleton or triangle count.")
    if abs(result["height_m"] - source["height_m"]) > 0.015:
        raise RuntimeError("FBX changed body height.")
    for name in NAMES:
        a, b = source["max_morph_displacement_m"][name], result["max_morph_displacement_m"][name]
        if abs(a-b) > max(0.0005, a*0.03):
            raise RuntimeError("FBX changed target displacement: " + name)
    for name in NAMES:
        a, b = source["morph_profiles"][name], result["morph_profiles"][name]
        if abs(a["rms_m"]-b["rms_m"]) > max(0.0001, a["rms_m"]*0.03):
            raise RuntimeError("FBX changed regional morph strength: " + name)
        if abs(a["active_vertices"]-b["active_vertices"]) > max(2, a["active_vertices"]*0.01):
            raise RuntimeError("FBX changed regional morph coverage: " + name)
    for metric in ("min_area_ratio", "max_area_ratio", "min_normal_cosine"):
        if abs(source["combined_deformation"][metric]-result["combined_deformation"][metric]) > 0.03:
            raise RuntimeError("FBX changed combined deformation: " + metric)
    if (hashlib.sha256(SOURCE.read_bytes()).hexdigest() != source_sha256
            or hashlib.sha256(FBX.read_bytes()).hexdigest() != fbx_sha256):
        raise RuntimeError("Source or FBX changed during verification.")
    REPORT.write_text(json.dumps({"status": "passed", "blender": bpy.app.version_string,
        "source_sha256": source_sha256, "fbx_sha256": fbx_sha256,
        "source": source, "fbx": result, "unreal_import_verified": False}, indent=2) + "\n", encoding="utf-8")
    print(REPORT.read_text(encoding="utf-8"))

if __name__ == "__main__":
    run()
