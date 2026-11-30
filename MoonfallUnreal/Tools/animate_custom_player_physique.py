"""Generate isolated procedural in-place locomotion samples for the pilot rig.
Requires the verified FBX. These are prototype animation clips, not game assets.
"""
import hashlib
import json
import math
from pathlib import Path
import bpy
from mathutils import Quaternion

ROOT = Path(__file__).resolve().parents[1]
DIR = ROOT / "Saved/CustomPlayerArt"
FBX = DIR / "SK_MF_CustomPlayerPhysiquePilot.fbx"
REPORT = DIR / "roundtrip-report.json"
DEST = DIR / "locomotion-report.json"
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
    for frame in range(1, duration+2):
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
        for bone in rig.pose.bones:
            axis, angle = rotations.get(bone.name, ("X", 0.0))
            direction = {"X": (1,0,0), "Y": (0,1,0), "Z": (0,0,1)}[axis]
            bone.rotation_quaternion = Quaternion(direction, math.radians(angle))
            bone.keyframe_insert(data_path="rotation_quaternion", frame=frame, group=bone.name)
    rig.animation_data.action.name = "MF_CustomPlayer_" + name
    scene.frame_set(1)
    bpy.ops.object.select_all(action="DESELECT")
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    if "FINISHED" not in bpy.ops.export_scene.fbx(filepath=str(path),
            use_selection=True, object_types={"ARMATURE"}, add_leaf_bones=False,
            bake_anim=True, bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False, bake_anim_step=1.0,
            bake_anim_simplify_factor=0.0, axis_forward="-Y", axis_up="Z"):
        raise RuntimeError("Animation export failed.")
    return bones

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
    return {"frames": end-start, "pose_motion_m": motion,
            "loop_error_m": closure, "root_drift_m": root_drift,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}

def run():
    evidence = json.loads(REPORT.read_text(encoding="utf-8"))
    if (not bpy.app.background or evidence.get("status") != "passed"
            or evidence.get("fbx_sha256") != hashlib.sha256(FBX.read_bytes()).hexdigest()):
        raise RuntimeError("Require exact verified custom body FBX.")
    outputs = {name: DIR / ("AN_MF_CustomPlayer_" + name + ".fbx") for name in CLIPS}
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
