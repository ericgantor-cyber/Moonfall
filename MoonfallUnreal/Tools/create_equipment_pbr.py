"""Generate standalone UE5.4 equipment finish previews, not character replacements.

UV-space wear follows moving equipment rather than sliding in world space.
Requires suitable mesh UVs; no actual mesh assignments or texture imports.
"""
PACKAGE = "/Game/MoonfallProduction/EquipmentMaterialPreview"
# Name, clean color, worn color, clean roughness, worn roughness, metal.
PROFILES = (
    ("PolishedSteel", (.56,.58,.62), (.42,.44,.47), .22,.48,1.0),
    ("BlackenedSteel", (.12,.13,.15), (.42,.44,.48), .40,.56,1.0),
    ("Silver", (.72,.74,.78), (.52,.54,.58), .20,.44,1.0),
    ("Bronze", (.49,.25,.09), (.28,.15,.06), .32,.62,1.0),
    ("Gold", (.78,.52,.16), (.60,.35,.10), .24,.46,1.0),
    ("Obsidian", (.025,.03,.045), (.06,.07,.09), .19,.40,0.0),
    ("Leather", (.16,.075,.035), (.25,.13,.07), .69,.88,0.0),
    ("Cloth", (.10,.12,.17), (.17,.19,.24), .80,.95,0.0),
    ("WoodGrip", (.15,.07,.03), (.23,.13,.06), .64,.82,0.0),
    ("Bone", (.61,.53,.40), (.43,.35,.25), .56,.77,0.0),
)

def validate():
    names = set()
    for name, a, b, ra, rb, metal in PROFILES:
        if not name.isalnum() or name in names:
            raise ValueError("Duplicate or invalid profile")
        names.add(name)
        if len(a) != 3 or len(b) != 3 or not all(0 <= v <= 1 for v in a+b):
            raise ValueError("Invalid colors: " + name)
        if not 0 <= ra <= rb <= 1 or metal not in (0.0, 1.0):
            raise ValueError("Invalid surface parameters: " + name)

def main():
    import unreal
    validate()
    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    edit = unreal.MaterialEditingLibrary
    assets.make_directory(PACKAGE)
    for name, a, b, ra, rb, metal in PROFILES:
        asset_name = "M_MF_Equipment_" + name
        path = PACKAGE + "/" + asset_name
        if assets.does_asset_exist(path):
            continue
        mat = tools.create_asset(asset_name, PACKAGE, unreal.Material, unreal.MaterialFactoryNew())
        if mat is None:
            raise RuntimeError("Could not create " + path)
        try:
            def node(cls, x, y):
                n = edit.create_material_expression(mat, cls, x, y)
                if n is None:
                    raise RuntimeError("Expression creation failed")
                return n
            def connect(source, target, pin):
                if not edit.connect_material_expressions(source, "", target, pin):
                    raise RuntimeError("Connection failed: " + pin)
            def output(source, prop):
                if not edit.connect_material_property(source, "", prop):
                    raise RuntimeError("Material output failed")
            def param(name, value, x, y):
                vector = isinstance(value, tuple)
                cls = unreal.MaterialExpressionVectorParameter if vector else unreal.MaterialExpressionScalarParameter
                n = node(cls, x, y)
                n.set_editor_property("parameter_name", unreal.Name(name))
                n.set_editor_property("default_value", unreal.LinearColor(*value, 1.0) if vector else value)
                return n
            uv = node(unreal.MaterialExpressionTextureCoordinate, -900, -350)
            amount = param("WearAmount", .35, -900, -100)
            mask = node(unreal.MaterialExpressionCustom, -600, -350)
            mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
            inputs = []
            for name_in in ("UV", "Amount"):
                entry = unreal.CustomInput()
                entry.set_editor_property("input_name", unreal.Name(name_in))
                inputs.append(entry)
            mask.set_editor_property("inputs", inputs)
            mask.set_editor_property("code", """
float2 p = UV * float2(180.0, 27.0);
float wave = sin(p.x + 2.0*sin(p.y)) * sin(p.y + 0.5*cos(p.x));
float width = clamp(fwidth(wave)+0.12, 0.12, 1.0);
float fade = 1.0-smoothstep(0.4, 1.5, max(length(ddx(p)),length(ddy(p))));
return saturate(Amount) * smoothstep(0.35-width,0.35+width,wave) * fade;
""")
            connect(uv, mask, "UV")
            connect(amount, mask, "Amount")
            for row, label, values, prop in (
                (0,"Color",(a,b),unreal.MaterialProperty.MP_BASE_COLOR),
                (1,"Roughness",(ra,rb),unreal.MaterialProperty.MP_ROUGHNESS),
            ):
                blend = node(unreal.MaterialExpressionLinearInterpolate, 0, row*320)
                for idx, value in enumerate(values):
                    pin = "A" if idx == 0 else "B"
                    connect(param(label+pin,value,-350,row*320+idx*140),blend,pin)
                connect(mask,blend,"Alpha")
                output(blend,prop)
            output(param("Metallic",metal,-350,700),unreal.MaterialProperty.MP_METALLIC)
            edit.recompile_material(mat)
            if not assets.save_loaded_asset(mat):
                raise RuntimeError("Save failed: " + path)
        except Exception:
            try:
                if not assets.delete_asset(path):
                    unreal.log_error("Cleanup failed: " + path)
            except Exception as error:
                unreal.log_error("Cleanup failed: " + str(error))
            raise
    unreal.log("Equipment finish previews generated; no meshes reassigned.")

if __name__ == "__main__":
    main()
