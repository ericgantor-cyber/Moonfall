"""Run explicitly in the Moonfall UE5.4 editor after the Blender conversion.
Imports a single pilot into a new isolated namespace; never replaces existing packages.
"""
from pathlib import Path
import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
NAME = "SK_MF_CustomPlayerPhysiquePilot"
SOURCE = PROJECT / "Saved" / "CustomPlayerArt" / (NAME + ".fbx")
DEST = "/Game/MoonfallProduction/CustomPlayerPilot"
TARGET = DEST + "/" + NAME

def run():
    if not (PROJECT / "MoonfallUnreal.uproject").is_file() or not SOURCE.is_file():
        raise RuntimeError("Open MoonfallUnreal and convert the custom FBX first.")
    if SOURCE.resolve().parent != (PROJECT / "Saved/CustomPlayerArt").resolve():
        raise RuntimeError("Unexpected FBX source path.")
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
