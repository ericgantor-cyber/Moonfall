"""Run with Blender 4.x: blender --background --factory-startup --python-exit-code 1 --python export_custom_player_physique.py
Convert only the standalone pilot, never any original character asset.
"""
from pathlib import Path
import math
import bpy

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Art/Production/Rigs/SK_MF_CustomPlayerPhysiquePilot.gltf"
DEST = ROOT / "Saved/CustomPlayerArt/SK_MF_CustomPlayerPhysiquePilot.fbx"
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
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    rigs = [obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE"]
    print("Scene objects:", [(o.name, o.type, o.parent.name if o.parent else None) for o in bpy.context.scene.objects], flush=True)
    print("Mesh count:", len(meshes), "Armature count:", len(rigs), flush=True)
    if len(meshes) != 1 or len(rigs) != 1:
        raise RuntimeError("Expected one custom mesh and one armature.")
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
