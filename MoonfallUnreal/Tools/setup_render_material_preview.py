"""One entry point for the Northern Expanse material preview pipeline.

Run after integrating PRs 1969, 1970, 1972 and 1973 (or equivalent changes).
Generates assets, verifies the requested palette, then assigns terrain.
Existing assets are preserved. The map is never automatically saved.
"""
import importlib
import inspect
import sys
from pathlib import Path

QUALITY = "flat"
BLEND_SURFACES = False
BLEND_ROADS = False
GENERATE_EQUIPMENT = True
GENERATE_ALL_TIERS = True
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"

def main():
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open the isolated Northern Expanse preview first.")
    directory = str(Path(__file__).resolve().parent)
    if directory not in sys.path:
        sys.path.insert(0, directory)
    modules = {}
    for name in ("create_environment_pbr", "create_terrain_blend_preview",
                 "create_equipment_pbr", "install_northern_terrain_materials"):
        module = importlib.import_module(name)
        # Prevent stale cached modules after updating scripts in the editor.
        module = importlib.reload(module)
        if Path(module.__file__).resolve().parent != Path(directory).resolve():
            raise RuntimeError("Unexpected module origin: " + name)
        modules[name] = module
    environment = modules["create_environment_pbr"]
    blend = modules["create_terrain_blend_preview"]
    equipment = modules["create_equipment_pbr"]
    installer = modules["install_northern_terrain_materials"]
    if QUALITY not in environment.TIERS or environment.TIERS != installer.TIERS:
        raise RuntimeError("Incompatible material tier catalogs.")
    inspect.signature(environment.main).bind((QUALITY,))
    inspect.signature(installer.main).bind(QUALITY, BLEND_SURFACES, BLEND_ROADS)
    environment.validate_profiles()
    equipment.validate()
    tiers = tuple(environment.TIERS) if GENERATE_ALL_TIERS else (QUALITY,)
    # Asset creation is deliberately separate from map mutation. If any
    # generator fails, previously saved assets remain available for retry.
    environment.main(tiers)
    if BLEND_SURFACES or BLEND_ROADS:
        blend.main()
    if GENERATE_EQUIPMENT:
        equipment.main()
    expected = []
    for tier in tiers:
        expected.extend(environment.PACKAGE + "/" + environment.TIERS[tier] + p[0]
                        for p in environment.PROFILES)
    if BLEND_SURFACES or BLEND_ROADS:
        expected.extend(blend.PACKAGE + "/M_MF_BlendPreview_" + p[0] for p in blend.PROFILES)
    if GENERATE_EQUIPMENT:
        expected.extend(equipment.PACKAGE + "/M_MF_Equipment_" + p[0] for p in equipment.PROFILES)
    for path in expected:
        if not isinstance(unreal.EditorAssetLibrary.load_asset(path), unreal.MaterialInterface):
            raise RuntimeError("Missing or invalid material: " + path)
    installer.main(QUALITY, BLEND_SURFACES, BLEND_ROADS)
    unreal.log("Verified %d material assets; terrain assigned in unsaved preview. "
               "Shader compilation, visual inspection and GPU profiling still required." % len(expected))

if __name__ == "__main__":
    main()
