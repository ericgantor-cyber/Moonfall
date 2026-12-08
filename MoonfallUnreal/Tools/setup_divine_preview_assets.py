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


def material_contract(path, scalar_names, vector_names):
    """Check parameter presence and type, not shader connectivity or compilation."""
    scalars = {"AuraStrength", "SignatureActive", "TransitionActive", "Roughness"}
    if path.startswith(AURA + "/M_MF_FlamePreview_"):
        scalars.add("FlameMotion")
    # Unreal FName comparisons are case-insensitive.
    available_scalars = {str(name).casefold() for name in scalar_names}
    available_vectors = {str(name).casefold() for name in vector_names}
    return (["Missing scalar: " + name for name in sorted(scalars)
             if name.casefold() not in available_scalars]
            + (["Missing vector: AuraTint"] if "auratint" not in available_vectors else []))


def inspect_assets(load, mesh_type, material_type, material_parameters=None, exists=None):
    result = {"ready": [], "missing": [], "invalid": [], "issues": {},
              "material_parameters_checked": material_parameters is not None}
    for path, kind in catalog():
        issues = []
        try:
            asset = load(path)
            if asset is None:
                if exists is not None and exists(path):
                    issues.append("Existing asset could not be loaded")
                else:
                    result["missing"].append(path)
                    continue
            elif kind == "material":
                if not isinstance(asset, material_type):
                    issues.append("Expected MaterialInterface")
                elif material_parameters is not None:
                    scalars, vectors = material_parameters(asset)
                    issues.extend(material_contract(path, scalars, vectors))
            elif not isinstance(asset, mesh_type):
                issues.append("Expected StaticMesh")
            elif len(asset.get_editor_property("static_materials")) != 1:
                issues.append("Expected exactly one mesh material slot")
        except Exception as error:
            issues.append("Asset inspection failed: " + str(error))
        result["invalid" if issues else "ready"].append(path)
        if issues:
            result["issues"][path] = issues
    return result


def summarize_gods(report):
    """Describe asset prerequisites, not actual runtime or shader verification."""
    statuses = {}
    for category in ("ready", "missing", "invalid"):
        for path in report[category]:
            if path in statuses:
                raise ValueError("Duplicate asset status: " + path)
            statuses[path] = category
    if set(statuses) != {path for path, _ in catalog()}:
        raise ValueError("Incomplete or unknown asset paths in report")

    def ready(paths):
        return all(statuses[path] == "ready" for path in paths)

    gods = {}
    for index, god in enumerate(("Z", "Nyra", "Morvella", "Dom")):
        wing = ORNAMENTS + "/" + WINGS[index]
        crown = ORNAMENTS + "/" + CROWNS[index]
        split = ready((wing + "_L", wing + "_R"))
        feathers = split and ready(tuple(wing + s for s in SUFFIXES[3:]))
        bilateral = ready((wing,))
        forms = {}
        for phase, form in enumerate(FORMS[index*4:index*4+4], 1):
            aura = AURA + "/M_MF_AuraPreview_" + form
            flame = AURA + "/M_MF_FlamePreview_" + form
            forms[phase] = {
                "name": form,
                "aura_asset_ready": ready((aura,)),
                "flame_asset_ready": ready((flame,)),
                "crown_aura_prerequisites": ready((crown, aura)),
                "crown_flame_prerequisites": ready((crown, flame)),
                "wing_glow_prerequisites": (split or bilateral) and ready((aura,)),
            }
        paths = [wing + s for s in SUFFIXES] + [crown]
        paths += [AURA + "/" + prefix + form for prefix in ("M_MF_AuraPreview_", "M_MF_FlamePreview_")
                  for form in FORMS[index*4:index*4+4]]
        gods[god] = {
            "ready_count": sum(statuses[path] == "ready" for path in paths),
            "missing": [path for path in paths if statuses[path] == "missing"],
            "invalid": [path for path in paths if statuses[path] == "invalid"],
            "wing_mode": "split" if split else "bilateral" if bilateral else "unavailable",
            "feather_prerequisites": feathers,
            "crown_asset_ready": ready((crown,)),
            "forms": forms,
        }
    return gods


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
    edit = unreal.MaterialEditingLibrary
    def parameters(asset):
        return edit.get_scalar_parameter_names(asset), edit.get_vector_parameter_names(asset)
    report = inspect_assets(load, unreal.StaticMesh, unreal.MaterialInterface, parameters, assets.does_asset_exist)
    if generate:
        if report["invalid"]:
            raise RuntimeError("Existing invalid preview assets must be reviewed; nothing generated: " + ", ".join(report["invalid"]))
        for generator in (wings, aura, flame):
            generator.main()
        report = inspect_assets(load, unreal.StaticMesh, unreal.MaterialInterface, parameters, assets.does_asset_exist)
    unreal.log("Divine preview preflight: %d/64 asset paths ready; %d missing; %d invalid." %
               (len(report["ready"]), len(report["missing"]), len(report["invalid"])))
    for category in ("missing", "invalid"):
        for path in report[category]:
            unreal.log_warning(category + ": " + path)
            for issue in report["issues"].get(path, []):
                unreal.log_warning("  " + issue)
    report["gods"] = summarize_gods(report)
    for god, detail in report["gods"].items():
        unreal.log("%s: %d/16 asset paths ready; wing mode=%s; feather prerequisites=%s; crown=%s" %
                   (god, detail["ready_count"], detail["wing_mode"], detail["feather_prerequisites"],
                    detail["crown_asset_ready"]))
        for phase, form in detail["forms"].items():
            unreal.log("  Phase %d %s: aura=%s flame=%s crown aura=%s crown flame=%s wing glow=%s" %
                       (phase, form["name"], form["aura_asset_ready"], form["flame_asset_ready"],
                        form["crown_aura_prerequisites"], form["crown_flame_prerequisites"],
                        form["wing_glow_prerequisites"]))
    unreal.log("Crown meshes must be supplied separately. Shader compilation, orientation, animation graph binding and visual playtesting remain unverified. No actor or map changed.")
    return report


if __name__ == "__main__":
    main()
