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

# World-space frequency per centimeter and bounded tint variation.
DETAIL = {
    "Basalt": (0.09, 0.18), "Sandstone": (0.055, 0.14),
    "DarkWood": (0.11, 0.16), "ForgedSteel": (0.20, 0.035),
    "AgedBronze": (0.12, 0.08), "Snow": (0.10, 0.04),
    "GlacialIce": (0.035, 0.08), "ForestSoil": (0.16, 0.18),
    "Moonstone": (0.07, 0.10),
}

def validate_profiles():
    names = set()
    for name, color, roughness, metallic in PROFILES:
        if name in names or not name.isalnum():
            raise ValueError("Invalid or duplicate material profile")
        names.add(name)
        frequency, amplitude = DETAIL[name]
        if not 0 < frequency <= 0.25 or not 0 <= amplitude <= 0.2:
            raise ValueError("Invalid detail profile: " + name)
        if len(color) != 3 or not all(0 <= v <= 1 for v in color):
            raise ValueError("Invalid linear color: " + name)
        if not 0 <= roughness <= 1 or metallic not in (0.0, 1.0):
            raise ValueError("Invalid PBR values: " + name)

TIERS = {"flat": "M_MF_Preview_", "detail": "M_MF_DetailPreview_",
         "roughness": "M_MF_RoughnessPreview_", "bump": "M_MF_BumpPreview_"}

def generate(quality):
    import unreal
    validate_profiles()
    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    edit = unreal.MaterialEditingLibrary
    assets.make_directory(PACKAGE)
    for name, color, roughness, metallic in PROFILES:
        asset_name = TIERS[quality] + name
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
            frequency, amplitude = DETAIL[name]
            if quality != "flat":
                position = edit.create_material_expression(
                    mat, unreal.MaterialExpressionWorldPosition, -900, -420)
                detail = edit.create_material_expression(
                    mat, unreal.MaterialExpressionCustom, -600, -420)
                detail.set_editor_property("description", "Bounded world-space surface variation")
                detail.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
                # Fade variation when its spatial frequency is too high for the
                # pixel footprint; avoid distant shimmer without extra textures.
                anisotropy = 0.12 if name == "DarkWood" else 1.0
                detail.set_editor_property("code", """
    float3 p = Position.xyz * %s * float3(1.0, 1.0, %s);
    float footprint = max(length(ddx(p)), length(ddy(p)));
    float fade = 1.0 - smoothstep(0.35, 1.2, footprint);
    float pattern = sin(p.x + 0.7 * sin(p.z)) * sin(p.y + 0.6 * cos(p.z));
    return 1.0 + pattern * fade * %s;
    """ % (frequency, anisotropy, amplitude))
                entry = unreal.CustomInput()
                entry.set_editor_property("input_name", unreal.Name("Position"))
                detail.set_editor_property("inputs", [entry])
                shaded = edit.create_material_expression(
                    mat, unreal.MaterialExpressionMultiply, -160, -180)
                for source, target, pin in ((position, detail, "Position"),
                                            (tint, shaded, "A"), (detail, shaded, "B")):
                    if not edit.connect_material_expressions(source, "", target, pin):
                        raise RuntimeError("Detail connection failed: " + name + " " + pin)
                nodes = [(shaded, unreal.MaterialProperty.MP_BASE_COLOR)]
            if quality == "bump":
                # Perturb the geometric world normal using the screen-space
                # gradient of the filtered height signal. No mesh displacement.
                mat.set_editor_property("tangent_space_normal", False)
                geometric = edit.create_material_expression(
                    mat, unreal.MaterialExpressionVertexNormalWS, -900, 380)
                bump = edit.create_material_expression(
                    mat, unreal.MaterialExpressionCustom, -160, 380)
                bump.set_editor_property("description", "Bounded surface gradient normal")
                bump.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
                bump.set_editor_property("code", """
    float3 n = normalize(Geometric);
    float3 dx = ddx(Position);
    float3 dy = ddy(Position);
    float3 r1 = cross(dy, n);
    float3 r2 = cross(n, dx);
    float det = dot(dx, r1);
    if (abs(det) < 0.00001) return n;
    float3 gradient = (r1 * ddx(Height) + r2 * ddy(Height)) / det;
    gradient -= n * dot(n, gradient);
    gradient *= min(1.0, 0.18 / max(length(gradient), 0.00001));
    return normalize(n - gradient);
    """)
                inputs = []
                for pin in ("Geometric", "Position", "Height"):
                    entry = unreal.CustomInput()
                    entry.set_editor_property("input_name", unreal.Name(pin))
                    inputs.append(entry)
                bump.set_editor_property("inputs", inputs)
                # Convert the filtered detail signal into a small height in cm.
                height = edit.create_material_expression(
                    mat, unreal.MaterialExpressionMultiply, -450, 380)
                height.set_editor_property("const_b", 2.0)
                for source, target, pin in (
                    (detail, height, "A"), (height, bump, "Height"),
                    (position, bump, "Position"), (geometric, bump, "Geometric"),
                ):
                    if not edit.connect_material_expressions(source, "", target, pin):
                        raise RuntimeError("Bump connection failed: " + name + " " + pin)
                nodes.append((bump, unreal.MaterialProperty.MP_NORMAL))
            for index, (param, value, output) in enumerate((
                ("Roughness", roughness, unreal.MaterialProperty.MP_ROUGHNESS),
                ("Metallic", metallic, unreal.MaterialProperty.MP_METALLIC),
            )):
                scalar = edit.create_material_expression(
                    mat, unreal.MaterialExpressionScalarParameter, -450, index * 150)
                scalar.set_editor_property("parameter_name", unreal.Name(param))
                scalar.set_editor_property("default_value", value)
                if param == "Roughness" and quality in ("roughness", "bump"):
                    # Reuse the filtered tint variation rather than sampling a
                    # second pattern. Keep the result physically bounded.
                    variation = edit.create_material_expression(
                        mat, unreal.MaterialExpressionCustom, 20, 20)
                    variation.set_editor_property("description", "Correlated surface roughness")
                    variation.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
                    variation.set_editor_property("code",
                        "return clamp(Base + (1.0 - Detail) * 0.6, 0.04, 1.0);")
                    inputs = []
                    for pin in ("Base", "Detail"):
                        entry = unreal.CustomInput()
                        entry.set_editor_property("input_name", unreal.Name(pin))
                        inputs.append(entry)
                    variation.set_editor_property("inputs", inputs)
                    for source, pin in ((scalar, "Base"), (detail, "Detail")):
                        if not edit.connect_material_expressions(source, "", variation, pin):
                            raise RuntimeError("Roughness connection failed: " + name)
                    nodes.append((variation, output))
                else:
                    nodes.append((scalar, output))
            for node, output in nodes:
                if not edit.connect_material_property(node, "", output):
                    raise RuntimeError("Material graph connection failed: " + name)
            edit.recompile_material(mat)
            if not assets.save_loaded_asset(mat):
                raise RuntimeError("Material save failed: " + name)
        except Exception:
            # Only this invocation's newly created asset may be removed.
            # Existing assets never enter this block.
            try:
                if not assets.delete_asset(path):
                    unreal.log_error("Cleanup failed; inspect incomplete asset: " + path)
                else:
                    unreal.log_warning("Removed failed preview material: " + path)
            except Exception as cleanup_error:
                unreal.log_error("Cleanup failed for " + path + ": " + str(cleanup_error))
            raise
    unreal.log(quality + " PBR preview palette generated; no existing meshes reassigned.")


def main(qualities=tuple(TIERS)):
    qualities = tuple(qualities)
    if not qualities or any(q not in TIERS for q in qualities) or len(set(qualities)) != len(qualities):
        raise ValueError("Choose distinct supported material tiers.")
    for quality in qualities:
        generate(quality)

if __name__ == "__main__":
    main()
