"""Generate optional preview-only animated caustic floor material in UE5.4."""
PACKAGE = "/Game/DeepWaters/Materials"
NAME = "M_DeepWatersCausticFloor"


def main():
    import unreal
    assets = unreal.EditorAssetLibrary
    path = PACKAGE + "/" + NAME
    if assets.does_asset_exist(path):
        unreal.log("Existing caustic material preserved.")
        return
    assets.make_directory(PACKAGE)
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, PACKAGE, unreal.Material, unreal.MaterialFactoryNew())
    if mat is None:
        raise RuntimeError("Unable to create caustic floor material")
    edit = unreal.MaterialEditingLibrary

    def node(cls, x, y):
        return edit.create_material_expression(mat, cls, x, y)

    def link(source, target, pin):
        if not edit.connect_material_expressions(source, "", target, pin):
            raise RuntimeError("Caustic graph connection failed: " + pin)

    def output(source, prop):
        if not edit.connect_material_property(source, "", prop):
            raise RuntimeError("Caustic material output connection failed")

    base = node(unreal.MaterialExpressionConstant3Vector, -500, -180)
    base.set_editor_property("constant", unreal.LinearColor(0.07, 0.12, 0.13, 1.0))
    rough = node(unreal.MaterialExpressionConstant, -500, -40)
    rough.set_editor_property("r", 0.85)
    effect = node(unreal.MaterialExpressionCustom, -180, 200)
    effect.set_editor_property("description", "Soft animated caustic approximation")
    effect.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    effect.set_editor_property("code", """
float2 p = Position.xy * 0.028;
float a = sin(p.x + sin(p.y * 0.83 + Seconds * 0.65));
float b = sin(p.y - sin(p.x * 1.13 - Seconds * 0.53));
float ridge = saturate(1.0 - abs(a + b) * 1.8);
float light = ridge * ridge * 0.12;
return float3(0.45, 0.8, 1.0) * light;
""")
    inputs = []
    for pin in ("Position", "Seconds"):
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", unreal.Name(pin))
        inputs.append(entry)
    effect.set_editor_property("inputs", inputs)
    link(node(unreal.MaterialExpressionWorldPosition, -800, 100), effect, "Position")
    link(node(unreal.MaterialExpressionTime, -800, 280), effect, "Seconds")
    output(base, unreal.MaterialProperty.MP_BASE_COLOR)
    output(rough, unreal.MaterialProperty.MP_ROUGHNESS)
    output(effect, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError("Could not save caustic floor material")


if __name__ == "__main__":
    main()
