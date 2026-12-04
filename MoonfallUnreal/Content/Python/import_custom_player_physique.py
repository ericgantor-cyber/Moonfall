"""Run explicitly in the Moonfall UE5.4 editor after the Blender conversion.
Imports a single pilot into a new isolated namespace; never replaces existing packages.
"""
from pathlib import Path
import hashlib
import os
import json
import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
ALLOWED_BODIES = ("SK_MF_CustomPlayerPhysiquePilot", "SK_MF_FantasyBody_Slender", "SK_MF_FantasyBody_Broad", "SK_MF_FantasyBody_Sturdy")
NAME = os.environ.get("MOONFALL_CUSTOM_BODY", ALLOWED_BODIES[0])
if NAME not in ALLOWED_BODIES:
    raise RuntimeError("Unknown custom body name: " + NAME)
SOURCE = PROJECT / "Saved" / "CustomPlayerArt" / (NAME + ".fbx")
DEST = "/Game/MoonfallProduction/CustomPlayerPilot" if NAME == ALLOWED_BODIES[0] else "/Game/MoonfallProduction/FantasyBodies/" + NAME
TARGET = DEST + "/" + NAME

def run():
    if not (PROJECT / "MoonfallUnreal.uproject").is_file() or not SOURCE.is_file():
        raise RuntimeError("Open MoonfallUnreal and convert the custom FBX first.")
    if SOURCE.resolve().parent != (PROJECT / "Saved/CustomPlayerArt").resolve():
        raise RuntimeError("Unexpected FBX source path.")
    report = SOURCE.with_name("roundtrip-report.json" if NAME == ALLOWED_BODIES[0] else NAME + "-roundtrip-report.json")
    original = PROJECT / "Art/Production/Rigs" / (NAME + ".gltf")
    if not report.is_file() or not original.is_file():
        raise RuntimeError("Current Blender verification report and source model required.")
    evidence = json.loads(report.read_text(encoding="utf-8"))
    if (evidence.get("status") != "passed"
            or evidence.get("source_sha256") != hashlib.sha256(original.read_bytes()).hexdigest()
            or evidence.get("fbx_sha256") != hashlib.sha256(SOURCE.read_bytes()).hexdigest()):
        raise RuntimeError("FBX or source changed since verification; regenerate the report before importing.")
    if unreal.EditorAssetLibrary.does_directory_exist(DEST):
        if unreal.EditorAssetLibrary.list_assets(DEST, recursive=True, include_folder=False):
            raise RuntimeError("Pilot namespace is not empty; existing assets left untouched.")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(SOURCE))
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", False)
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    options.set_editor_property("import_as_skeletal", True)
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_animations", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.set_editor_property("create_physics_asset", False)
    options.set_editor_property("skeleton", None)
    data = options.get_editor_property("skeletal_mesh_import_data")
    data.set_editor_property("import_morph_targets", True)
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    mesh = unreal.EditorAssetLibrary.load_asset(TARGET)
    if not paths or not isinstance(mesh, unreal.SkeletalMesh):
        raise RuntimeError("Skeletal mesh import not verified: " + TARGET)
    # Leave packages unsaved until the artist verifies morphs and skin deformation.
    unreal.log("Pilot skeletal mesh imported into isolated namespace. Verify all four morph targets, skeleton, materials and deformation; save reviewed packages manually. No player assignment or cooking performed.")

if __name__ == "__main__":
    run()
