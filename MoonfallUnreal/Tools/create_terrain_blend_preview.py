"""Create optional two-surface terrain material previews in UE5.4.

World-space blend masks soften local surface transitions. These are not
landscape layers or automatic transitions between separate province meshes.
No existing assets or maps are modified.
"""
PACKAGE = "/Game/MoonfallProduction/MaterialPreview"
PROFILES = (
    ("SnowStone", (0.72, 0.80, 0.88), (0.085, 0.095, 0.11), 0.75, 0.88),
    ("AutumnLeafSoil", (0.28, 0.075, 0.045), (0.16, 0.12, 0.045), 0.94, 0.91),
    ("CoastalGraniteScrub", (0.24, 0.26, 0.24), (0.075, 0.115, 0.055), 0.88, 0.96),
    ("SoilStone", (0.095, 0.072, 0.042), (0.085, 0.095, 0.11), 0.94, 0.88),
    ("SandstoneBasalt", (0.38, 0.25, 0.15), (0.085, 0.095, 0.11), 0.82, 0.88),
)

def main():
    import unreal
    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    edit = unreal.MaterialEditingLibrary
    assets.make_directory(PACKAGE)
    for name, a, b, ra, rb in PROFILES:
        asset_name = "M_MF_BlendPreview_" + name
        path = PACKAGE + "/" + asset_name
        if assets.does_asset_exist(path):
            continue
        mat = tools.create_asset(asset_name, PACKAGE, unreal.Material, unreal.MaterialFactoryNew())
        if mat is None:
            raise RuntimeError("Could not create " + path)
        try:
            def node(cls, x, y):
                result = edit.create_material_expression(mat, cls, x, y)
                if result is None:
                    raise RuntimeError("Could not create material expression")
                return result

            def connect(source, target, pin):
                if not edit.connect_material_expressions(source, "", target, pin):
                    raise RuntimeError("Connection failed: " + pin)

            pos = node(unreal.MaterialExpressionWorldPosition, -1000, -300)
            mask = node(unreal.MaterialExpressionCustom, -700, -300)
            mask.set_editor_property("description", "Filtered terrain transition mask")
            mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", unreal.Name("Position"))
            mask.set_editor_property("inputs", [pin])
            mask.set_editor_property("code", """
float2 p = Position.xy * 0.004;
float wave = sin(p.x + 0.7 * sin(p.y)) * cos(p.y - 0.4 * sin(p.x));
float width = clamp(0.18 + fwidth(wave), 0.18, 1.0);
return smoothstep(-width, width, wave);
""")
            connect(pos, mask, "Position")
            for row, values, prop in (
                (0, (a, b), unreal.MaterialProperty.MP_BASE_COLOR),
                (1, (ra, rb), unreal.MaterialProperty.MP_ROUGHNESS),
            ):
                lerp = node(unreal.MaterialExpressionLinearInterpolate, 0, row * 350)
                for index, value in enumerate(values):
                    cls = (unreal.MaterialExpressionVectorParameter if row == 0
                           else unreal.MaterialExpressionScalarParameter)
                    parameter = node(cls, -350, row * 350 + index * 140)
                    parameter.set_editor_property("parameter_name",
                        unreal.Name(("Color" if row == 0 else "Roughness") + ("A" if index == 0 else "B")))
                    parameter.set_editor_property("default_value",
                        unreal.LinearColor(*value, 1.0) if row == 0 else value)
                    connect(parameter, lerp, "A" if index == 0 else "B")
                connect(mask, lerp, "Alpha")
                if not edit.connect_material_property(lerp, "", prop):
                    raise RuntimeError("Material output connection failed")
            edit.recompile_material(mat)
            if not assets.save_loaded_asset(mat):
                raise RuntimeError("Could not save " + path)
        except Exception:
            try:
                if not assets.delete_asset(path):
                    unreal.log_error("Cleanup failed: " + path)
            except Exception as error:
                unreal.log_error("Cleanup failed: " + str(error))
            raise
    unreal.log("Terrain blend previews generated. No meshes reassigned.")

if __name__ == "__main__":
    main()
