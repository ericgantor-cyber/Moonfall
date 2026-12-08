"""Generate and validate opt-in divine preview assets without modifying a level.

Run in Unreal Editor Python. Default mode is read-only; pass generate=True
explicitly to create missing isolated preview assets. Never assigns materials,
changes actor tags, replaces existing assets or saves a map.
"""
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parent
ORNAMENTS = "/Game/MoonfallProduction/DivineBosses/Ornaments"
AURA = "/Game/MoonfallProduction/DivineBosses/AuraPreview"
WINGS = ("SM_MF_Z_Wings", "SM_MF_Nyra_Wings", "SM_MF_Morvella_Wings", "SM_MF_Dom_Wings")
CROWNS = ("SM_MF_Z_VoidDiadem", "SM_MF_Nyra_EclipseHalo", "SM_MF_Morvella_GraveCrown", "SM_MF_Dom_HellCrown")
SUFFIXES = ("", "_L", "_R", "_FeatherL", "_FeatherR", "_CoreL", "_CoreR")
FORMS = ("ZVoid", "ZAstral", "ZSovereign", "ZEternal",
         "NyraLunar", "NyraAscendant", "NyraEclipse", "NyraEternal",
         "MorvellaCrimson", "MorvellaSoul", "MorvellaAscendant", "MorvellaFinal",
         "DomHeaven", "DomInfernal", "DomAbyss", "DomHellvoid")


def load_generator(name):
    path = ROOT / (name + ".py")
    spec = importlib.util.spec_from_file_location("_moonfall_" + name, path)
    if not spec or not spec.loader:
        raise RuntimeError("Cannot load " + str(path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def catalog():
    entries = [(ORNAMENTS + "/" + n + s, "wing") for n in WINGS for s in SUFFIXES]
    entries += [(AURA + "/" + p + n, "material")
                for p in ("M_MF_AuraPreview_", "M_MF_FlamePreview_") for n in FORMS]
    entries += [(ORNAMENTS + "/" + n, "crown") for n in CROWNS]
    if len(entries) != 64 or len({path for path, _ in entries}) != len(entries):
        raise RuntimeError("Invalid divine asset catalog")
    return entries


def validate_catalog(wings, aura, flame):
    if tuple(p[0] for p in wings.PROFILES) != WINGS:
        raise RuntimeError("Wing catalog differs from native paths")
    # Generators need the same unique named assets and colors, not the
    # native phase order. FORMS alone controls phase mapping in this report.
    aura_profiles = dict(aura.PROFILES)
    flame_profiles = dict(flame.PROFILES)
    if (len(aura.PROFILES) != len(FORMS) or len(flame.PROFILES) != len(FORMS)
            or set(aura_profiles) != set(FORMS) or aura_profiles != flame_profiles):
        raise RuntimeError("Divine material catalogs differ from native paths")
    if wings.PACKAGE != ORNAMENTS or aura.PACKAGE != AURA or flame.PACKAGE != AURA:
        raise RuntimeError("Unexpected generator package")


def inspect_assets(load, mesh_type, material_type):
    result = {"ready": [], "missing": [], "invalid": []}
    for path, kind in catalog():
        asset = load(path)
        if asset is None:
            result["missing"].append(path)
            continue
        if kind == "material":
            valid = isinstance(asset, material_type)
        else:
            valid = isinstance(asset, mesh_type) and len(asset.get_editor_property("static_materials")) == 1
        result["ready" if valid else "invalid"].append(path)
    return result


def main(generate=False):
    import unreal
    if type(generate) is not bool:
        raise TypeError("generate must be a boolean")
    wings = load_generator("create_divine_wing_previews")
    aura = load_generator("create_divine_aura_previews")
    flame = load_generator("create_divine_flame_previews")
    validate_catalog(wings, aura, flame)
    assets = unreal.EditorAssetLibrary
    def load(path):
        return assets.load_asset(path) if assets.does_asset_exist(path) else None
    report = inspect_assets(load, unreal.StaticMesh, unreal.MaterialInterface)
    if generate:
        if report["invalid"]:
            raise RuntimeError("Existing invalid preview assets must be reviewed; nothing generated: " + ", ".join(report["invalid"]))
        for generator in (wings, aura, flame):
            generator.main()
        report = inspect_assets(load, unreal.StaticMesh, unreal.MaterialInterface)
    unreal.log("Divine preview preflight: %d/64 asset paths ready; %d missing; %d invalid." %
               (len(report["ready"]), len(report["missing"]), len(report["invalid"])))
    for category in ("missing", "invalid"):
        for path in report[category]:
            unreal.log_warning(category + ": " + path)
    unreal.log("Crown meshes must be supplied separately. Shader compilation, orientation, animation graph binding and visual playtesting remain unverified. No actor or map changed.")
    return report


if __name__ == "__main__":
    main()
