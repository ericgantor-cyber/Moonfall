"""UE5.4 editor-only lit water look development, no gameplay or map edits.
Opaque dielectric approximations, not physically simulated or transparent water.
"""
PACKAGE = "/Game/MoonfallProduction/ReferenceScenery"
PROFILES = (
    ("M_ReferenceCoastalSea", (0.035, 0.09, 0.115), 0.24, 0.12, 0.025, 1.1),
    ("M_ReferenceAutumnLake", (0.045, 0.10, 0.09), 0.12, 0.045, 0.015, 0.55),
)

def run():
    import unreal
    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    edit = unreal.MaterialEditingLibrary
    assets.make_directory(PACKAGE)
    for name, tint, roughness, strength, frequency, speed in PROFILES:
        path = PACKAGE + "/" + name
        if assets.does_asset_exist(path):
            if not isinstance(assets.load_asset(path), unreal.MaterialInterface):
                raise RuntimeError("Existing asset is not a material: " + path)
            continue
        material = tools.create_asset(name, PACKAGE, unreal.Material, unreal.MaterialFactoryNew())
        if material is None:
            raise RuntimeError("Could not create " + path)
        try:
            def node(cls, x, y):
                n = edit.create_material_expression(material, cls, x, y)
                if n is None:
                    raise RuntimeError("Missing material expression.")
                return n
            def output(n, prop):
                if not edit.connect_material_property(n, "", prop):
                    raise RuntimeError("Material output connection failed.")
            color = node(unreal.MaterialExpressionConstant3Vector, -300, -200)
            color.set_editor_property("constant", unreal.LinearColor(*tint, 1.0))
            output(color, unreal.MaterialProperty.MP_BASE_COLOR)
            rough = node(unreal.MaterialExpressionConstant, -300, -80)
            rough.set_editor_property("r", roughness)
            output(rough, unreal.MaterialProperty.MP_ROUGHNESS)
            normal = node(unreal.MaterialExpressionCustom, -300, 150)
            normal.set_editor_property("description", "Animated low-amplitude world-space ripple normal")
            normal.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
            inputs = []
            for pin in ("Position", "Seconds"):
                entry = unreal.CustomInput()
                entry.set_editor_property("input_name", unreal.Name(pin))
                inputs.append(entry)
            normal.set_editor_property("inputs", inputs)
            normal.set_editor_property("code", """
float2 p = Position.xy * %.6f;
float a = cos(dot(p, float2(0.8,0.6)) + Seconds * %.6f);
float b = cos(dot(p, float2(-0.6,0.8)) - Seconds * %.6f);
float2 slope = %.6f * (a * float2(0.8,0.6) + 0.55*b*float2(-0.6,0.8));
return normalize(float3(slope,1.0));
""" % (frequency, speed, speed*0.73, strength))
            material.set_editor_property("tangent_space_normal", False)
            position = node(unreal.MaterialExpressionWorldPosition, -750, 100)
            clock = node(unreal.MaterialExpressionTime, -750, 300)
            for source, pin in ((position, "Position"), (clock, "Seconds")):
                if not edit.connect_material_expressions(source, "", normal, pin):
                    raise RuntimeError("Ripple connection failed.")
            output(normal, unreal.MaterialProperty.MP_NORMAL)
            edit.recompile_material(material)
            if not assets.save_loaded_asset(material):
                raise RuntimeError("Could not save " + path)
        except Exception:
            assets.delete_asset(path)
            raise
    unreal.log("Created optional lit water materials. Actual reflections depend on scene lighting and rendering settings.")

if __name__ == "__main__":
    run()
