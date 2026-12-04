"""Import approved Z and Nyra artwork, never overwrite an existing package.
Run in MoonfallUnreal UE5 editor from a full repository checkout.
"""
import hashlib
from pathlib import Path
import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
ROOT = PROJECT.parent
DEST = "/Game/MoonfallProduction/OriginalHeroes"
HEROES = {
    "Z": ("Z_Original.webp", "81b8ac6bae0830ab8d8bf53d2cdcbc8bae07256a8b7a9d4398ce4591bafd0666",
          "e5641ad2cb1b9e32b77c6d45801ff0c2153e29b9065c3a098d8db4f422c045ad"),
    "Nyra": ("Nyra_Original.png", "64aa23e2de7ea0e07347171c3ebe4beae13166359b08855d1076db9dd25871a9",
             "64aa23e2de7ea0e07347171c3ebe4beae13166359b08855d1076db9dd25871a9"),
}

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def run():
    if not (PROJECT / "MoonfallUnreal.uproject").is_file():
        raise RuntimeError("Open MoonfallUnreal first.")
    tasks = []
    # Preflight BOTH source files and converted PNGs before writing any package.
    for hero, (source_name, source_hash, png_hash) in HEROES.items():
        source = ROOT / "godot-v38/assets/heroes" / source_name
        png = ROOT / "engine-comparison/unreal/MoonfallPrototype/SourceArt/MoonfallArt/heroes" / (hero + "_Original.png")
        if digest(source) != source_hash or digest(png) != png_hash:
            raise RuntimeError("Original or converted hero art changed: " + hero)
        name = "T_MF_" + hero + "_Original"
        target = DEST + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(target):
            raise RuntimeError("Existing hero package preserved; review manually: " + target)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(png))
        task.set_editor_property("destination_path", DEST)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", False)
        tasks.append((target, task))
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t for _, t in tasks])
    textures = []
    for target, task in tasks:
        asset = unreal.EditorAssetLibrary.load_asset(target)
        if not task.get_editor_property("imported_object_paths") or not isinstance(asset, unreal.Texture2D):
            raise RuntimeError("Portrait import failed: " + target)
        asset.set_editor_property("srgb", True)
        asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        asset.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        asset.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        asset.set_editor_property("virtual_texture_streaming", False)
        asset.set_editor_property("never_stream", True)
        textures.append(asset)
    # Deliberately unsaved: inspect the originals at native resolution before saving.
    unreal.log("Z and Nyra original portraits imported in memory. Review both, then save their new packages explicitly.")

if __name__ == "__main__":
    run()
