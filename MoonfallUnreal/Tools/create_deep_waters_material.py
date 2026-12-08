"""Create the preview-only water material in UE5.4, without overwriting assets."""
PACKAGE = "/Game/DeepWaters/Materials"
NAME = "M_DeepWatersSurface"


def main():
    import unreal
    path = PACKAGE + "/" + NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.log("Water material already exists; leaving it untouched.")
        return
    unreal.EditorAssetLibrary.make_directory(PACKAGE)
    factory = unreal.MaterialFactoryNew()
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, PACKAGE, unreal.Material, factory
    )
    if mat is None:
        raise RuntimeError("Could not create preview water material")
    try:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("two_sided", True)
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        edit = unreal.MaterialEditingLibrary
        # View-angle tint and opacity approximate a water surface without
        # expensive scene-color sampling or moving collision geometry.
        fresnel = edit.create_material_expression(mat, unreal.MaterialExpressionFresnel, -650, 220)
        fresnel.set_editor_property("exponent", 4.0)
        fresnel.set_editor_property("base_reflect_fraction", 0.02)
        deep = edit.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -650, -240)
        deep.set_editor_property("constant", unreal.LinearColor(0.025, 0.16, 0.22, 1.0))
        edge = edit.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -650, -60)
        edge.set_editor_property("constant", unreal.LinearColor(0.11, 0.36, 0.42, 1.0))
        color = edit.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -300, -100)
        alpha = edit.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -300, 220)
        alpha.set_editor_property("const_a", 0.18)
        alpha.set_editor_property("const_b", 0.40)
        for source, target, pin in ((deep, color, "A"), (edge, color, "B"),
                                    (fresnel, color, "Alpha"), (fresnel, alpha, "Alpha")):
            if not edit.connect_material_expressions(source, "", target, pin):
                raise RuntimeError("Water graph connection failed: " + pin)
        # Two low-amplitude traveling bands in world space, with different
        # directions and frequencies. Pixel shading only: no vertex movement.
        ripple = edit.create_material_expression(mat, unreal.MaterialExpressionCustom, -300, -420)
        ripple.set_editor_property("description", "World-space water ripples")
        ripple.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        ripple.set_editor_property("code", """
float a = sin(dot(Position.xy, float2(0.035, 0.018)) + Seconds * 1.7);
float b = sin(dot(Position.xy, float2(-0.021, 0.049)) - Seconds * 1.1);
return 1.0 + 0.055 * a + 0.035 * b;
""")
        inputs = []
        for pin in ("Position", "Seconds"):
            entry = unreal.CustomInput()
            entry.set_editor_property("input_name", unreal.Name(pin))
            inputs.append(entry)
        ripple.set_editor_property("inputs", inputs)
        position = edit.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -900, -520)
        clock = edit.create_material_expression(mat, unreal.MaterialExpressionTime, -900, -380)
        shaded = edit.create_material_expression(mat, unreal.MaterialExpressionMultiply, 0, -100)
        for source, target, pin in ((position, ripple, "Position"), (clock, ripple, "Seconds"),
                                    (color, shaded, "A"), (ripple, shaded, "B")):
            if not edit.connect_material_expressions(source, "", target, pin):
                raise RuntimeError("Water ripple graph connection failed: " + pin)
        if not edit.connect_material_property(shaded, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
            raise RuntimeError("Water color connection failed")
        if not edit.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY):
            raise RuntimeError("Water opacity connection failed")
        edit.recompile_material(mat)
        if not unreal.EditorAssetLibrary.save_loaded_asset(mat):
            raise RuntimeError("Could not save new water material")
    except Exception:
        unreal.log_error("Incomplete new material: inspect or remove it before retrying.")
        raise


if __name__ == "__main__":
    main()
