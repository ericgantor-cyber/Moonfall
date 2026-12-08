"""Generate separate opaque emissive swatches for divine ornaments.

These are material previews, not full-body replacements or particle systems.
Bind AuraStrength, SignatureActive and TransitionActive to the optional
Divine.* rig controls on an approved ornament material slot only.
"""
PACKAGE = "/Game/MoonfallProduction/DivineBosses/AuraPreview"
PROFILES = (
    ("ZVoid", (.12,.025,.55)),
    ("ZAstral", (.32,.10,.78)),
    ("ZSovereign", (.20,.045,.92)),
    ("ZEternal", (.62,.22,.95)),
    ("NyraLunar", (.08,.45,.72)),
    ("NyraAscendant", (.23,.65,.85)),
    ("NyraEternal", (.85,.32,.58)),
    ("NyraEclipse", (.65,.035,.20)),
    ("MorvellaCrimson", (.70,.035,.055)),
    ("MorvellaSoul", (.32,.025,.18)),
    ("MorvellaAscendant", (.85,.08,.19)),
    ("MorvellaFinal", (.90,.24,.30)),
    ("DomHeaven", (.85,.65,.30)),
    ("DomInfernal", (.85,.12,.025)),
    ("DomAbyss", (.16,.025,.50)),
    ("DomHellvoid", (.55,.035,.30)),
)

def main():
    import unreal
    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    edit = unreal.MaterialEditingLibrary
    assets.make_directory(PACKAGE)
    for name, color in PROFILES:
        asset_name = "M_MF_AuraPreview_" + name
        path = PACKAGE + "/" + asset_name
        if assets.does_asset_exist(path):
            continue
        mat = tools.create_asset(asset_name, PACKAGE, unreal.Material,
                                 unreal.MaterialFactoryNew())
        if mat is None:
            raise RuntimeError("Creation failed: " + path)
        try:
            def node(cls, x, y):
                result = edit.create_material_expression(mat, cls, x, y)
                if result is None:
                    raise RuntimeError("Expression creation failed")
                return result
            def connect(source, target, pin):
                if not edit.connect_material_expressions(source, "", target, pin):
                    raise RuntimeError("Connection failed: " + pin)
            def output(source, prop):
                if not edit.connect_material_property(source, "", prop):
                    raise RuntimeError("Output connection failed")
            def scalar(label, value, y):
                n = node(unreal.MaterialExpressionScalarParameter, -700, y)
                n.set_editor_property("parameter_name", unreal.Name(label))
                n.set_editor_property("default_value", value)
                return n
            tint = node(unreal.MaterialExpressionVectorParameter, -700, 0)
            tint.set_editor_property("parameter_name", unreal.Name("AuraTint"))
            tint.set_editor_property("default_value", unreal.LinearColor(*color, 1.0))
            # The effect is steady; no time-driven flashing or oscillation.
            strength = scalar("AuraStrength", .25, 200)
            cast = scalar("SignatureActive", 0.0, 350)
            transition = scalar("TransitionActive", 0.0, 500)
            effect = node(unreal.MaterialExpressionCustom, -250, 0)
            effect.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
            inputs = []
            for label, source in (("Tint", tint), ("Strength", strength),
                                  ("Cast", cast), ("Transition", transition)):
                entry = unreal.CustomInput()
                entry.set_editor_property("input_name", unreal.Name(label))
                inputs.append(entry)
            effect.set_editor_property("inputs", inputs)
            effect.set_editor_property("code", """
float s = saturate(Strength);
// Keep intensity bounded; zero strength always extinguishes emission.
return saturate(Tint.rgb) * s * (1.0 + 0.25 * max(saturate(Cast), saturate(Transition)));
""")
            for label, source in (("Tint", tint), ("Strength", strength),
                                  ("Cast", cast), ("Transition", transition)):
                connect(source, effect, label)
            output(effect, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
            output(scalar("Roughness", .45, 650), unreal.MaterialProperty.MP_ROUGHNESS)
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
    unreal.log("Sixteen divine aura swatches generated; no existing assets reassigned.")

if __name__ == "__main__":
    main()
