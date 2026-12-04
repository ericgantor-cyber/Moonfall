"""Run with Blender 4.x: blender --background --factory-startup --python-exit-code 1 --python export_custom_player_physique.py
Convert only the standalone pilot, never any original character asset.
"""
from pathlib import Path
import math
import bpy
import os

ROOT = Path(__file__).resolve().parents[1]
ALLOWED_BODIES = ("SK_MF_CustomPlayerPhysiquePilot", "SK_MF_FantasyBody_Slender", "SK_MF_FantasyBody_Broad", "SK_MF_FantasyBody_Sturdy")
NAME = os.environ.get("MOONFALL_CUSTOM_BODY", ALLOWED_BODIES[0])
if NAME not in ALLOWED_BODIES:
    raise RuntimeError("Unknown custom body name: " + NAME)
SOURCE = ROOT / "Art/Production/Rigs" / (NAME + ".gltf")
DEST = ROOT / "Saved/CustomPlayerArt" / (NAME + ".fbx")
NAMES = ("MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning")

def run():
    if not bpy.app.background:
        raise RuntimeError("Run this converter in a separate background Blender process.")
    if not (ROOT / "MoonfallUnreal.uproject").is_file() or not SOURCE.is_file():
        raise RuntimeError("Missing Moonfall pilot source or project.")
    if DEST.exists():
        raise RuntimeError("Existing FBX left unchanged: " + str(DEST))
    # Only the fresh background scene is cleared; never save a .blend file.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    result = bpy.ops.import_scene.gltf(filepath=str(SOURCE))
    if "FINISHED" not in result:
        raise RuntimeError("glTF import failed.")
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
    if len(rig.data.bones) != 18 or not any(m.type == "ARMATURE" and m.object == rig for m in mesh.modifiers):
        raise RuntimeError("Unexpected skin or missing armature modifier.")
    keys = mesh.data.shape_keys
    if keys is None or tuple(k.name for k in keys.key_blocks[1:]) != NAMES:
        raise RuntimeError("Expected four exact morph target names.")
    basis = keys.reference_key
    for key in keys.key_blocks[1:]:
        if len(key.data) != len(basis.data):
            raise RuntimeError("Morph topology mismatch: " + key.name)
        delta = max((v.co - b.co).length for v, b in zip(key.data, basis.data))
        if not math.isfinite(delta) or not 0.0001 < delta < 0.12:
            raise RuntimeError("Invalid morph displacement: " + key.name)
        key.value = 0.0
    DEST.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    mesh.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    result = bpy.ops.export_scene.fbx(filepath=str(DEST), use_selection=True,
        object_types={"ARMATURE", "MESH"}, use_mesh_modifiers=False,
        add_leaf_bones=False, bake_anim=False, axis_forward="-Y", axis_up="Z")
    if "FINISHED" not in result or not DEST.is_file() or DEST.stat().st_size == 0:
        raise RuntimeError("FBX export failed.")
    print("Custom player FBX exported; inspect imported morphs and rig in Unreal:", DEST)

if __name__ == "__main__":
    run()
