"""Create a bounded flowing-water look-development material in UE5.4."""
PACKAGE = "/Game/MoonfallProduction/ReferenceScenery"
NAME = "M_ReferenceFlowingWater"


def create_bank(unreal,assets):
    path=PACKAGE+"/M_ReferenceStreamBank"
    if assets.does_asset_exist(path):
        if not isinstance(assets.load_asset(path),unreal.MaterialInterface):
            raise RuntimeError("Existing bank asset is not a material.")
        return
    edit=unreal.MaterialEditingLibrary
    material=unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_ReferenceStreamBank",PACKAGE,unreal.Material,unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError("Could not create stream bank material.")
    try:
        tint=edit.create_material_expression(material,unreal.MaterialExpressionConstant3Vector,-300,0)
        rough=edit.create_material_expression(material,unreal.MaterialExpressionConstant,-300,150)
        if tint is None or rough is None:
            raise RuntimeError("Missing bank material expressions.")
        tint.set_editor_property("constant",unreal.LinearColor(0.13,0.10,0.065,1))
        rough.set_editor_property("r",0.82)
        for expr,prop in ((tint,unreal.MaterialProperty.MP_BASE_COLOR),(rough,unreal.MaterialProperty.MP_ROUGHNESS)):
            if not edit.connect_material_property(expr,"",prop):
                raise RuntimeError("Bank graph wiring failed.")
        edit.recompile_material(material)
        if not assets.save_loaded_asset(material):
            raise RuntimeError("Could not save bank material.")
    except Exception:
        assets.delete_asset(path)
        raise


def run():
    import unreal
    assets = unreal.EditorAssetLibrary
    assets.make_directory(PACKAGE)
    create_bank(unreal,assets)
    path = PACKAGE + "/" + NAME
    if assets.does_asset_exist(path):
        if not isinstance(assets.load_asset(path), unreal.MaterialInterface):
            raise RuntimeError("Existing asset is not a material.")
        return
    assets.make_directory(PACKAGE)
    edit = unreal.MaterialEditingLibrary
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, PACKAGE, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError("Unable to create flowing water material.")
    try:
        def node(cls, x, y):
            n = edit.create_material_expression(material, cls, x, y)
            if n is None:
                raise RuntimeError("Missing expression.")
            return n

        uv = node(unreal.MaterialExpressionTextureCoordinate, -750, -100)
        clock = node(unreal.MaterialExpressionTime, -750, 150)
        flow = node(unreal.MaterialExpressionCustom, -350, 0)
        flow.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        flow.set_editor_property("description", "Downstream flow and soft foam ribbons")
        inputs = []
        for name in ("UV", "Seconds"):
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", unreal.Name(name))
            inputs.append(pin)
        flow.set_editor_property("inputs", inputs)
        flow.set_editor_property("code", """
float u=UV.x*8.0-Seconds*1.4;
float v=UV.y*11.0;
float wave=sin(u*6.283+sin(v*2.1)*0.65);
float crosswave=cos(u*3.2+v*1.7);
float crest=smoothstep(0.72,0.98,wave*0.8+crosswave*0.2);
float edge=smoothstep(0.38,0.49,abs(UV.y-0.5));
float foam=saturate(crest*0.48+edge*0.30);
return lerp(float3(0.028,0.105,0.135),float3(0.60,0.74,0.79),foam);
""")
        for source, pin in ((uv,"UV"),(clock,"Seconds")):
            if not edit.connect_material_expressions(source,"",flow,pin):
                raise RuntimeError("Flow expression wiring failed.")
        rough = node(unreal.MaterialExpressionConstant,-350,240)
        rough.set_editor_property("r",0.28)
        material.set_editor_property("two_sided",True)
        for expr,prop in ((flow,unreal.MaterialProperty.MP_BASE_COLOR),
                          (rough,unreal.MaterialProperty.MP_ROUGHNESS)):
            if not edit.connect_material_property(expr,"",prop):
                raise RuntimeError("Water output wiring failed.")
        edit.recompile_material(material)
        if not assets.save_loaded_asset(material):
            raise RuntimeError("Could not save material.")
    except Exception:
        assets.delete_asset(path)
        raise
    unreal.log("Flowing water preview material created; inspect shader and direction in editor.")


if __name__ == "__main__":
    run()
