"""Generate new UE5.4 environmental material assets, never replacing originals.

Values are linear-color approximations for preview use, not scanned textures.
Run in the Unreal Editor. Existing materials are preserved on reruns.
"""
PACKAGE = "/Game/MoonfallProduction/MaterialPreview"
# name, linear base color, roughness, metallic
PROFILES = (
    ("Basalt", (0.085, 0.095, 0.11), 0.88, 0.0),
    ("Sandstone", (0.38, 0.25, 0.15), 0.82, 0.0),
    ("DarkWood", (0.12, 0.055, 0.025), 0.72, 0.0),
    ("ForgedSteel", (0.52, 0.55, 0.59), 0.38, 1.0),
    ("AgedBronze", (0.48, 0.24, 0.085), 0.48, 1.0),
    ("Snow", (0.72, 0.80, 0.88), 0.75, 0.0),
    ("GlacialIce", (0.22, 0.42, 0.57), 0.22, 0.0),
    ("ForestSoil", (0.095, 0.072, 0.042), 0.94, 0.0),
    ("Moonstone", (0.25, 0.30, 0.42), 0.43, 0.0),
)

def validate_profiles():
    names = set()
    for name, color, roughness, metallic in PROFILES:
        if name in names or not name.isalnum():
            raise ValueError("Invalid or duplicate material profile")
        names.add(name)
        if len(color) != 3 or not all(0 <= v <= 1 for v in color):
            raise ValueError("Invalid linear color: " + name)
        if not 0 <= roughness <= 1 or metallic not in (0.0, 1.0):
            raise ValueError("Invalid PBR values: " + name)

def main():
    import unreal
    validate_profiles()
    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    edit = unreal.MaterialEditingLibrary
    assets.make_directory(PACKAGE)
    for name, color, roughness, metallic in PROFILES:
        asset_name = "M_MF_Preview_" + name
        path = PACKAGE + "/" + asset_name
        if assets.does_asset_exist(path):
            unreal.log("Existing material preserved: " + path)
            continue
        mat = tools.create_asset(asset_name, PACKAGE, unreal.Material,
                                 unreal.MaterialFactoryNew())
        if mat is None:
            raise RuntimeError("Could not create " + path)
        try:
            tint = edit.create_material_expression(
                mat, unreal.MaterialExpressionVectorParameter, -450, -180)
            tint.set_editor_property("parameter_name", unreal.Name("Color"))
            tint.set_editor_property("default_value", unreal.LinearColor(*color, 1.0))
            nodes = [(tint, unreal.MaterialProperty.MP_BASE_COLOR)]
            for index, (param, value, output) in enumerate((
                ("Roughness", roughness, unreal.MaterialProperty.MP_ROUGHNESS),
                ("Metallic", metallic, unreal.MaterialProperty.MP_METALLIC),
            )):
                scalar = edit.create_material_expression(
                    mat, unreal.MaterialExpressionScalarParameter, -450, index * 150)
                scalar.set_editor_property("parameter_name", unreal.Name(param))
                scalar.set_editor_property("default_value", value)
                nodes.append((scalar, output))
            for node, output in nodes:
                if not edit.connect_material_property(node, "", output):
                    raise RuntimeError("Material graph connection failed: " + name)
            edit.recompile_material(mat)
            if not assets.save_loaded_asset(mat):
                raise RuntimeError("Material save failed: " + name)
        except Exception:
            unreal.log_error("Inspect incomplete newly created material: " + path)
            raise
    unreal.log("PBR preview palette generated; no existing meshes reassigned.")

if __name__ == "__main__":
    main()
