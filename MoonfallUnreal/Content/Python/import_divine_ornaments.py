"""Import the three divine ornaments into isolated UE5 packages.
Requires the active MoonfallUnreal editor. No source art or existing package changes.
"""
from pathlib import Path
import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
SOURCE = PROJECT / "Art/Production/DivineBosses"
DEST = "/Game/MoonfallProduction/DivineBosses/Ornaments"
NAMES = ("SM_MF_Z_VoidDiadem", "SM_MF_Nyra_EclipseHalo", "SM_MF_Morvella_GraveCrown")

def run():
    if not (PROJECT / "MoonfallUnreal.uproject").is_file():
        raise RuntimeError("Open MoonfallUnreal first.")
    tasks = []
    for name in NAMES:
        path = SOURCE / (name + ".obj")
        target = DEST + "/" + name
        if not path.is_file() or not path.with_suffix(".mtl").is_file():
            raise RuntimeError("Missing divine ornament source: " + name)
        if unreal.EditorAssetLibrary.does_asset_exist(target):
            raise RuntimeError("Existing package preserved: " + target)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(path))
        task.set_editor_property("destination_path", DEST)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", False)
        options = unreal.FbxImportUI()
        options.set_editor_property("import_as_skeletal", False)
        options.set_editor_property("import_mesh", True)
        options.set_editor_property("import_materials", True)
        options.set_editor_property("import_textures", False)
        options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
        data = options.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", False)
        data.set_editor_property("generate_lightmap_u_vs", True)
        task.set_editor_property("options", options)
        tasks.append((target, task))
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t for _,t in tasks])
    for target,task in tasks:
        if not task.get_editor_property("imported_object_paths") or not isinstance(unreal.EditorAssetLibrary.load_asset(target),unreal.StaticMesh):
            raise RuntimeError("Ornament import failed: " + target)
    unreal.log("Review imported ornament axis, scale, material and silhouette before saving packages.")

if __name__ == "__main__":
    run()
