"""Generate isolated procedural in-place locomotion samples for the pilot rig.
Requires the verified FBX. These are prototype animation clips, not game assets.
"""
import hashlib
import json
import math
from pathlib import Path
import bpy
import os
from mathutils import Quaternion

ROOT = Path(__file__).resolve().parents[1]
DIR = ROOT / "Saved/CustomPlayerArt"
ALLOWED_BODIES = ("SK_MF_CustomPlayerPhysiquePilot", "SK_MF_FantasyBody_Slender", "SK_MF_FantasyBody_Broad", "SK_MF_FantasyBody_Sturdy")
NAME = os.environ.get("MOONFALL_CUSTOM_BODY", ALLOWED_BODIES[0])
if NAME not in ALLOWED_BODIES:
    raise RuntimeError("Unknown custom body name: " + NAME)
IS_PILOT = NAME == ALLOWED_BODIES[0]
SUFFIX = "" if IS_PILOT else NAME.removeprefix("SK_MF_") + "_"
SOURCE = ROOT / "Art/Production/Rigs" / (NAME + ".gltf")
FBX = DIR / (NAME + ".fbx")
REPORT = DIR / ("roundtrip-report.json" if IS_PILOT else NAME + "-roundtrip-report.json")
DEST = DIR / (SUFFIX + "locomotion-report.json")
CLIPS = {"Idle": (48, 0.0, 0.0, 2.0),
         "Walk": (24, 18.0, 16.0, 3.0),
         "Run": (18, 28.0, 25.0, 5.0),
         "Fall": (24, 0.0, 0.0, 0.0),
         "Swim": (30, 0.0, 0.0, 0.0)}

def load(path, animation):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "FINISHED" not in bpy.ops.import_scene.fbx(filepath=str(path), use_anim=animation):
        raise RuntimeError("FBX import failed: " + str(path))
    rigs = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"]
    if len(rigs) != 1 or len(rigs[0].data.bones) != 18:
        raise RuntimeError("Unexpected animation skeleton.")
    return rigs[0]

def write_clip(name, spec, path):
    rig = load(FBX, False)
    bones = sorted(b.name for b in rig.data.bones)
    scene = bpy.context.scene
    scene.render.fps = 24
    scene.render.fps_base = 1.0
    duration, legs, arms, sway = spec
    scene.frame_start, scene.frame_end = 1, duration+1
    for bone in rig.pose.bones:
        bone.rotation_mode = "QUATERNION"
    # Measure the actual skinned sole envelope for each authored ground pose.
    ground_mesh = None
    leg_names = tuple(part+"_"+side for part in ("thigh","calf","foot") for side in ("l","r"))
    if name in ("Walk", "Run"):
        meshes = [o for o in scene.objects if o.type == "MESH" and
                  any(m.type == "ARMATURE" and m.object == rig for m in o.modifiers)]
        if len(meshes) != 1:
            raise RuntimeError("Expected one ground correction mesh.")
        ground_mesh = meshes[0]
        foot_groups = {ground_mesh.vertex_groups[n].index for n in ("foot_l", "foot_r")}
        foot_vertices = [v.index for v in ground_mesh.data.vertices if any(
            g.group in foot_groups and g.weight >= 0.5 for g in v.groups)]
        if not foot_vertices:
            raise RuntimeError("No ground sole vertices.")
        def lowest_sole():
            bpy.context.view_layer.update()
            evaluated = ground_mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
            data = evaluated.to_mesh()
            try:
                return min((evaluated.matrix_world @ data.vertices[i].co).z for i in foot_vertices)
            finally:
                evaluated.to_mesh_clear()
        rest_sole = lowest_sole()
    ground_candidates = []
    for frame in range(1, duration+2):
        scene.frame_set(frame)
        phase = 2*math.pi*(frame-1)/duration
        s, c = math.sin(phase), math.cos(phase)
        # Local axes follow the already verified pilot FBX bone convention.
        rotations = {
            "spine": ("Y", sway*s), "chest": ("Y", -sway*s*0.5),
            "upper_arm_l": ("X", -arms*s), "upper_arm_r": ("X", arms*s),
            "thigh_l": ("X", legs*s), "thigh_r": ("X", -legs*s),
            "calf_l": ("X", max(0.0, -s)*legs*0.7),
            "calf_r": ("X", max(0.0, s)*legs*0.7),
            "forearm_l": ("X", max(0.0, c)*arms*0.3),
            "forearm_r": ("X", max(0.0, -c)*arms*0.3),
        }
        if name == "Fall":
            # Small controlled movement around a braced airborne pose.
            rotations = {
                "spine": ("X", -5.0 + 2.0*s), "chest": ("Y", 3.0*s),
                "upper_arm_l": ("Z", 18.0 + 3.0*s),
                "upper_arm_r": ("Z", -18.0 - 3.0*s),
                "forearm_l": ("X", 22.0 + 4.0*c),
                "forearm_r": ("X", 22.0 - 4.0*c),
                "thigh_l": ("X", 12.0 + 4.0*s),
                "thigh_r": ("X", -8.0 - 4.0*s),
                "calf_l": ("X", 15.0 + 3.0*c),
                "calf_r": ("X", 20.0 - 3.0*c),
            }
        elif name == "Swim":
            # In-place alternating stroke sample; body pitch/translation belongs
            # to the eventual swimming animation graph, not the root track.
            rotations = {
                "spine": ("Y", 6.0*s), "chest": ("Y", 8.0*s),
                "upper_arm_l": ("X", 30.0*s), "upper_arm_r": ("X", -30.0*s),
                "forearm_l": ("X", 12.0 + 10.0*c),
                "forearm_r": ("X", 12.0 - 10.0*c),
                "thigh_l": ("X", 12.0*s), "thigh_r": ("X", -12.0*s),
                "calf_l": ("X", 8.0 + 5.0*c), "calf_r": ("X", 8.0 - 5.0*c),
            }
        def set_rotation(bone, axis, angle):
            direction = {"X": (1,0,0), "Y": (0,1,0), "Z": (0,0,1)}[axis]
            bone.rotation_quaternion = Quaternion(direction, math.radians(angle))
        for bone in rig.pose.bones:
            set_rotation(bone, *rotations.get(bone.name, ("X", 0.0)))
        if ground_mesh is not None:
            # Build feasible poses offline, then select a continuous sequence
            # instead of independently snapping to the first passing angle.
            original = tuple(rotations.get(n, ("X",0.0))[1] for n in leg_names)
            candidates = []
            def consider(values):
                for n, angle in zip(leg_names,values):
                    set_rotation(rig.pose.bones[n], "X", angle)
                if lowest_sole() >= rest_sole-0.0005:
                    cost = sum((x-y)**2 for x,y in zip(values,original))
                    candidates.append((values,cost))
            consider(original)
            if frame not in (1,duration+1):
                for amount in (2,4,6,8,12,16,20):
                    for sign in (-1,1):
                        consider(tuple(sign*amount if n.startswith("foot_") else value
                                       for n,value in zip(leg_names,original)))
                for factor in (0.9,0.8,0.7,0.6,0.5,0.4,0.3,0.2,0.1,0.0):
                    consider(tuple(value*factor for value in original))
            if not candidates:
                raise RuntimeError("Ground rotation correction failed before export: " + name)
            ground_candidates.append(candidates)
        for bone in rig.pose.bones:
            bone.keyframe_insert(data_path="rotation_quaternion", frame=frame, group=bone.name)
    if ground_mesh is not None:
        # Dynamic programming over the feasible pose lattice. First and
        # last keys are the same neutral gait pose; no cycle seam snapping.
        costs = [cost for _,cost in ground_candidates[0]]
        predecessors = []
        for previous,current in zip(ground_candidates,ground_candidates[1:]):
            next_costs, links = [], []
            for values, fidelity in current:
                choices = [costs[i]+3.0*sum((x-y)**2 for x,y in zip(values,prior))
                           for i,(prior,_) in enumerate(previous)]
                best = min(range(len(choices)),key=choices.__getitem__)
                next_costs.append(fidelity+choices[best])
                links.append(best)
            costs = next_costs
            predecessors.append(links)
        index = min(range(len(costs)),key=costs.__getitem__)
        selected = [index]
        for links in reversed(predecessors):
            index = links[index]
            selected.append(index)
        selected.reverse()
        for frame,(candidates,index) in enumerate(zip(ground_candidates,selected),1):
            scene.frame_set(frame)
            for n,angle in zip(leg_names,candidates[index][0]):
                bone = rig.pose.bones[n]
                set_rotation(bone,"X",angle)
                bone.keyframe_insert(data_path="rotation_quaternion",frame=frame,group=n)
            if lowest_sole() < rest_sole-0.0005:
                raise RuntimeError("Selected continuous ground pose violates sole constraint.")
    rig.animation_data.action.name = "MF_CustomPlayer_" + SUFFIX + name
    scene.frame_set(1)
    bpy.ops.object.select_all(action="DESELECT")
    rig.select_set(True)
    # A rig-only FBX can omit the skin bind-pose record. When the first
    # key is not neutral, import may then treat that posed joint as rest.
    # Carry the exact reviewed skin in the interchange file; Unreal's
    # importer still explicitly imports animation only, not another mesh.
    bound_meshes = [o for o in scene.objects if o.type == "MESH" and
                    any(m.type == "ARMATURE" and m.object == rig for m in o.modifiers)]
    if len(bound_meshes) != 1:
        raise RuntimeError("Expected one verified bind-pose mesh.")
    bound_meshes[0].select_set(True)
    bpy.context.view_layer.objects.active = rig
    if "FINISHED" not in bpy.ops.export_scene.fbx(filepath=str(path),
            use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
            use_mesh_modifiers=False,
            bake_anim=True, bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False, bake_anim_step=1.0,
            bake_anim_simplify_factor=0.0, axis_forward="-Y", axis_up="Z"):
        raise RuntimeError("Animation export failed.")
    return bones

def inspect_animated_body(animated_rig, start, end):
    """Apply reimported clip poses to the verified skinned body and its morphs."""
    old_objects = set(bpy.context.scene.objects)
    if "FINISHED" not in bpy.ops.import_scene.fbx(filepath=str(FBX), use_anim=False):
        raise RuntimeError("Body import for animated deformation failed.")
    added = [o for o in bpy.context.scene.objects if o not in old_objects]
    rigs = [o for o in added if o.type == "ARMATURE"]
    if len(rigs) != 1:
        raise RuntimeError("Expected one additional body rig.")
    body_rig = rigs[0]
    meshes = [o for o in added if o.type == "MESH" and
              any(m.type == "ARMATURE" and m.object == body_rig for m in o.modifiers)]
    if len(meshes) != 1:
        raise RuntimeError("Expected one skinned pilot body.")
    mesh = meshes[0]
    keys = mesh.data.shape_keys
    names = ("MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning")
    if keys is None or set(k.name for k in keys.key_blocks[1:]) != set(names):
        raise RuntimeError("Animated body missing regional morphs.")
    if set(b.name for b in body_rig.data.bones) != set(b.name for b in animated_rig.data.bones):
        raise RuntimeError("Animation and body bone sets differ.")
    # Transfer local pose deltas only if the two reimported rigs have the same
    # rest frames, in world coordinates. Do not silently retarget another rig.
    for bone in body_rig.data.bones:
        original = body_rig.matrix_world @ bone.matrix_local
        exported = animated_rig.matrix_world @ animated_rig.data.bones[bone.name].matrix_local
        if max(abs(x-y) for row_a,row_b in zip(original,exported)
               for x,y in zip(row_a,row_b)) > 0.001:
            raise RuntimeError("Animation rest frame differs: " + bone.name +
                               "; maximum matrix delta=" + str(max(abs(x-y) for row_a,row_b in zip(original,exported) for x,y in zip(row_a,row_b))))
    mesh.data.calc_loop_triangles()
    faces = [tuple(f.vertices) for f in mesh.data.loop_triangles]
    def positions(weight):
        for name in names:
            keys.key_blocks[name].value = weight
        bpy.context.view_layer.update()
        evaluated = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
        data = evaluated.to_mesh()
        try:
            points = [evaluated.matrix_world @ v.co for v in data.vertices]
            if len(points) != len(mesh.data.vertices) or any(
                    not math.isfinite(x) for p in points for x in p):
                raise RuntimeError("Invalid animated skin positions.")
            return points
        finally:
            evaluated.to_mesh_clear()
    def normal(points, face):
        x,y,z = (points[i] for i in face)
        return (y-x).cross(z-x)
    # Measure the lower envelope of the actual skinned foot vertices,
    # not just joint positions. Record the bind-pose sole plane once.
    foot_indices = {}
    for side in ("l", "r"):
        group = mesh.vertex_groups.get("foot_" + side)
        if group is None:
            raise RuntimeError("Missing foot skin group: " + side)
        indices = [v.index for v in mesh.data.vertices if any(
            g.group == group.index and g.weight >= 0.5 for g in v.groups)]
        if not indices:
            raise RuntimeError("Missing weighted foot vertices: " + side)
        foot_indices[side] = indices
    rest = positions(0.0)
    sole_plane = min(rest[i].z for indices in foot_indices.values() for i in indices)
    if not math.isfinite(sole_plane):
        raise RuntimeError("Invalid rest sole plane.")
    # Metrics are diagnostic: in-place prototypes do not yet have IK or
    # verified stride-speed matching. Do not classify them as planted feet.
    foot_samples = []
    low, high, cosine_min = float("inf"), 0.0, 1.0
    growth_min = float("inf")
    samples = 0
    frames = sorted({start + round((end-start)*i/4) for i in range(5)})
    def apply_pose(frame):
        bpy.context.scene.frame_set(frame)
        bpy.context.view_layer.update()
        for bone in body_rig.pose.bones:
            bone.matrix_basis = animated_rig.pose.bones[bone.name].matrix_basis.copy()
    # Every baked frame, not just quarter-cycle poses. Independent checks
    # keep the existing 186,800 triangle evidence comparable across revisions.
    full_foot_samples = []
    root_start = None
    full_root_drift = 0.0
    for frame in range(start,end+1):
        apply_pose(frame)
        points = positions(0.0)
        root = animated_rig.pose.bones["root"].matrix.to_translation()
        if root_start is None:
            root_start = root.copy()
        full_root_drift = max(full_root_drift,(root-root_start).length)
        offsets = [min(points[i].z for i in indices)-sole_plane
                   for indices in foot_indices.values()]
        if any(not math.isfinite(value) for value in offsets):
            raise RuntimeError("Nonfinite full-frame foot sample.")
        full_foot_samples.append(min(offsets))
    if not math.isfinite(full_root_drift) or full_root_drift>0.001:
        raise RuntimeError("Unexpected root drift between quarter-cycle samples.")
    mixed_count = 0
    mixed_min_cosine = 1.0
    mixed_min_area = float("inf")
    mixed_max_area = 0.0
    # Isolated regions and deliberately uneven physiques. Simultaneous
    # all-region growth alone cannot detect a missing individual target.
    combinations = ((1,0,0,0),(0,1,0,0),(0,0,1,0),(0,0,0,1),
                    (1,0.5,0.25,0.75),(0.25,0.75,1,0.5))
    for frame in frames:
        apply_pose(frame)
        base = positions(0.0)
        foot_samples.append({"frame":frame-start,
            **{side+"_sole_offset_m":min(base[i].z for i in indices)-sole_plane
               for side,indices in foot_indices.items()}})
        reference = [normal(base, f) for f in faces]
        if any(n.length <= 1e-12 for n in reference):
            raise RuntimeError("Collapsed animated baseline triangle.")
        effects = []
        for weight in (0.5, 1.0):
            grown = positions(weight)
            rms = math.sqrt(sum((x-y).length_squared for x,y in zip(base,grown))/len(base))
            if not math.isfinite(rms) or rms <= 0.0001:
                raise RuntimeError("Morph deformation lost in animation.")
            effects.append(rms)
            for face, n in zip(faces, reference):
                g = normal(grown,face)
                ratio = g.length/n.length
                if not math.isfinite(ratio) or not 0.2 <= ratio <= 5.0:
                    raise RuntimeError("Excessive animated morph distortion.")
                cosine = g.dot(n)/(g.length*n.length)
                if not math.isfinite(cosine) or cosine <= 0.0:
                    raise RuntimeError("Folded animated morph triangle.")
                low,high,cosine_min = min(low,ratio),max(high,ratio),min(cosine_min,cosine)
                samples += 1
        if effects[1] <= effects[0]:
            raise RuntimeError("Full growth did not exceed half growth.")
        growth_min = min(growth_min,effects[1])
        for weights in combinations:
            for name, weight in zip(names,weights):
                keys.key_blocks[name].value = weight
            bpy.context.view_layer.update()
            evaluated = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
            data = evaluated.to_mesh()
            try:
                grown = [evaluated.matrix_world @ v.co for v in data.vertices]
            finally:
                evaluated.to_mesh_clear()
            if len(grown)!=len(base) or any(not math.isfinite(x) for p in grown for x in p):
                raise RuntimeError("Invalid mixed-growth skin positions.")
            if max((p-q).length for p,q in zip(grown,base))<=0.0001:
                raise RuntimeError("Independent physique target lost under animation.")
            for face,n in zip(faces,reference):
                g = normal(grown,face)
                ratio = g.length/n.length
                if not math.isfinite(ratio) or not 0.2<=ratio<=5.0:
                    raise RuntimeError("Mixed-growth triangle distortion.")
                cosine = g.dot(n)/(g.length*n.length)
                if not math.isfinite(cosine) or cosine<=0.0:
                    raise RuntimeError("Mixed-growth triangle inversion.")
                mixed_min_cosine=min(mixed_min_cosine,cosine)
                mixed_min_area=min(mixed_min_area,ratio)
                mixed_max_area=max(mixed_max_area,ratio)
                mixed_count+=1
    return {"frames_sampled":len(frames), "triangle_samples":samples,
            "min_area_ratio":low, "max_area_ratio":high, "min_normal_cosine":cosine_min,
            "min_full_growth_rms_m":growth_min,
            "sole_plane_m":sole_plane, "foot_samples":foot_samples,
            "full_frame_count":len(full_foot_samples),
            "full_frame_min_sole_offset_m":min(full_foot_samples),
            "full_frame_root_drift_m":full_root_drift,
            "mixed_triangle_samples":mixed_count,
            "mixed_min_area_ratio":mixed_min_area,
            "mixed_max_area_ratio":mixed_max_area,
            "mixed_min_normal_cosine":mixed_min_cosine,
            "ground_contact_verified":False}

def verify_clip(path, bones):
    rig = load(path, True)
    if sorted(b.name for b in rig.data.bones) != bones:
        raise RuntimeError("Animation FBX changed bone names.")
    if not rig.animation_data or not rig.animation_data.action:
        raise RuntimeError("Animation curves missing after reimport.")
    start, end = (round(x) for x in rig.animation_data.action.frame_range)
    if end-start < 8:
        raise RuntimeError("Animation is too short.")
    scene = bpy.context.scene
    def sample(frame):
        scene.frame_set(frame)
        bpy.context.view_layer.update()
        return {b.name: b.matrix.copy() for b in rig.pose.bones}
    first, middle, last = sample(start), sample((start+end)//2), sample(end)
    for pose in (first, middle, last):
        if any(not math.isfinite(x) for m in pose.values() for row in m for x in row):
            raise RuntimeError("Nonfinite animation pose.")
    quarter = sample(start+(end-start)//4)
    motion = max((first[n].to_translation()-quarter[n].to_translation()).length
                 for n in bones)
    closure = max((first[n].to_translation()-last[n].to_translation()).length
                  for n in bones)
    if motion <= 0.0001 or closure > 0.005:
        raise RuntimeError("Animation is static or does not loop.")
    root_drift = max((first["root"].to_translation()-pose["root"].to_translation()).length
                     for pose in (quarter,middle,last))
    if root_drift > 0.001:
        raise RuntimeError("Unexpected root translation in in-place clip.")
    deformation = inspect_animated_body(rig, start, end)
    if path.stem in tuple("AN_MF_CustomPlayer_" + SUFFIX + clip for clip in ("Walk", "Run")):
        minimum = deformation["full_frame_min_sole_offset_m"]
        if minimum < -0.002:
            raise RuntimeError("Ground sole penetrates bind plane after FBX reimport: " + path.stem + " " + str(minimum))
        deformation["ground_sole_penetration_gate_m"] = 0.002
    return {"frames": end-start, "pose_motion_m": motion,
            "loop_error_m": closure, "root_drift_m": root_drift,
            "animated_body": deformation,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}

def run():
    evidence = json.loads(REPORT.read_text(encoding="utf-8"))
    if (not bpy.app.background or evidence.get("status") != "passed"
            or evidence.get("source_sha256") != hashlib.sha256(SOURCE.read_bytes()).hexdigest()
            or evidence.get("fbx_sha256") != hashlib.sha256(FBX.read_bytes()).hexdigest()):
        raise RuntimeError("Require exact verified custom body FBX.")
    outputs = {name: DIR / ("AN_MF_CustomPlayer_" + SUFFIX + name + ".fbx") for name in CLIPS}
    if DEST.exists() or any(path.exists() for path in outputs.values()):
        raise RuntimeError("Existing locomotion outputs left untouched.")
    results = {}
    for name, spec in CLIPS.items():
        path = outputs[name]
        bones = write_clip(name, spec, path)
        results[name] = verify_clip(path, bones)
    DEST.write_text(json.dumps({"status":"passed", "clips":results,
        "body_sha256":evidence["fbx_sha256"], "unreal_import_verified":False},
        indent=2)+"\n", encoding="utf-8")
    print(DEST.read_text(encoding="utf-8"))

if __name__ == "__main__":
    run()
