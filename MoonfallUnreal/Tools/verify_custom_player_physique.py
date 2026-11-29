"""Verify the exported custom body survives a real Blender FBX round trip.
Run in a separate background Blender process after export_custom_player_physique.py.
This is asset conversion evidence, not Unreal gameplay or native build evidence.
"""
import json
import math
from pathlib import Path
import bpy

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Art/Production/Rigs/SK_MF_CustomPlayerPhysiquePilot.gltf"
FBX = ROOT / "Saved/CustomPlayerArt/SK_MF_CustomPlayerPhysiquePilot.fbx"
REPORT = FBX.with_name("roundtrip-report.json")
NAMES = ("MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning")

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
    for name in NAMES:
        key = keys.key_blocks[name]
        if len(key.data) != len(basis.data):
            raise RuntimeError("Morph topology mismatch: " + name)
        lengths = [(linear @ (v.co - b.co)).length for v, b in zip(key.data, basis.data)]
        if not lengths or any(not math.isfinite(x) for x in lengths):
            raise RuntimeError("Nonfinite morph data: " + name)
        maximum = max(lengths)
        if not 0.0001 < maximum < 0.12:
            raise RuntimeError("Morph displacement outside expected range: " + name)
        morphs[name] = maximum
    mesh.data.calc_loop_triangles()
    return {"vertices": len(mesh.data.vertices), "triangles": len(mesh.data.loop_triangles),
            "height_m": height, "bones": bones, "max_morph_displacement_m": morphs}

def run():
    if not bpy.app.background or not SOURCE.is_file() or not FBX.is_file() or REPORT.exists():
        raise RuntimeError("Run in background with source, FBX and a fresh report destination.")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "FINISHED" not in bpy.ops.import_scene.gltf(filepath=str(SOURCE)):
        raise RuntimeError("Source glTF import failed.")
    source = inspect()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "FINISHED" not in bpy.ops.import_scene.fbx(filepath=str(FBX)):
        raise RuntimeError("FBX reimport failed.")
    result = inspect()
    if result["bones"] != source["bones"] or result["triangles"] != source["triangles"]:
        raise RuntimeError("FBX changed skeleton or triangle count.")
    if abs(result["height_m"] - source["height_m"]) > 0.015:
        raise RuntimeError("FBX changed body height.")
    for name in NAMES:
        a, b = source["max_morph_displacement_m"][name], result["max_morph_displacement_m"][name]
        if abs(a-b) > max(0.0005, a*0.03):
            raise RuntimeError("FBX changed target displacement: " + name)
    REPORT.write_text(json.dumps({"status": "passed", "blender": bpy.app.version_string,
        "source": source, "fbx": result, "unreal_import_verified": False}, indent=2) + "\n", encoding="utf-8")
    print(REPORT.read_text(encoding="utf-8"))

if __name__ == "__main__":
    run()
