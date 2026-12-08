"""Standalone character material foundations for UE5.4.

No character, skeletal mesh, texture, or original art is reassigned.
Skin uses the inexpensive Subsurface shading model, not a calibrated profile.
Hair and eye swatches are opaque default-lit placeholders, not strand/cornea shaders.
"""
PACKAGE = "/Game/MoonfallProduction/CharacterMaterialPreview"
# name, linear base color, roughness, specular, subsurface tint or None
PROFILES = (
    ("SkinLight", (.55,.30,.20), .48,.35,(.70,.25,.15)),
    ("SkinMedium", (.31,.15,.085), .49,.35,(.52,.18,.09)),
    ("SkinDeep", (.105,.052,.028), .50,.35,(.30,.10,.055)),
    ("SkinFantasyAsh", (.26,.30,.34), .49,.35,(.30,.20,.25)),
    ("HairBlack", (.025,.018,.015), .38,.45,None),
    ("HairBrown", (.12,.055,.025), .40,.45,None),
    ("HairSilver", (.55,.58,.63), .36,.45,None),
    ("EyeAmber", (.45,.20,.045), .20,.45,None),
    ("EyeBlue", (.055,.18,.32), .20,.45,None),
    ("EyeGreen", (.075,.26,.12), .20,.45,None),
    ("ClothLinen", (.38,.33,.25), .87,.25,None),
    ("ClothVelvet", (.12,.025,.055), .78,.30,None),
)

def validate():
    names = set()
    for name, color, roughness, specular, scatter in PROFILES:
        if not name.isalnum() or name in names:
            raise ValueError("Invalid profile: " + name)
        names.add(name)
        for rgb in (color, scatter):
            if rgb is not None and (len(rgb) != 3 or not all(0 <= v <= 1 for v in rgb)):
                raise ValueError("Invalid color: " + name)
        if not 0 <= roughness <= 1 or not 0 <= specular <= 1:
            raise ValueError("Invalid surface parameter: " + name)

def main():
    import unreal
    validate()
    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    edit = unreal.MaterialEditingLibrary
    assets.make_directory(PACKAGE)
    for name, color, roughness, specular, scatter in PROFILES:
        asset_name = "M_MF_CharacterPreview_" + name
        path = PACKAGE + "/" + asset_name
        if assets.does_asset_exist(path):
            continue
        material = tools.create_asset(asset_name, PACKAGE, unreal.Material,
                                      unreal.MaterialFactoryNew())
        if material is None:
            raise RuntimeError("Creation failed: " + path)
        try:
            if scatter is not None:
                material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
            outputs = [
                ("Color", color, unreal.MaterialProperty.MP_BASE_COLOR),
                ("Roughness", roughness, unreal.MaterialProperty.MP_ROUGHNESS),
                ("Specular", specular, unreal.MaterialProperty.MP_SPECULAR),
                ("Metallic", 0.0, unreal.MaterialProperty.MP_METALLIC),
            ]
            if scatter is not None:
                outputs.extend((
                    ("SubsurfaceTint", scatter, unreal.MaterialProperty.MP_SUBSURFACE_COLOR),
                    ("SubsurfaceOpacity", .75, unreal.MaterialProperty.MP_OPACITY),
                ))
            for row, (label, value, output) in enumerate(outputs):
                vector = isinstance(value, tuple)
                cls = unreal.MaterialExpressionVectorParameter if vector else unreal.MaterialExpressionScalarParameter
                parameter = edit.create_material_expression(material, cls, -400, row * 150)
                if parameter is None:
                    raise RuntimeError("Expression failed: " + label)
                parameter.set_editor_property("parameter_name", unreal.Name(label))
                parameter.set_editor_property("default_value",
                    unreal.LinearColor(*value, 1.0) if vector else value)
                if not edit.connect_material_property(parameter, "", output):
                    raise RuntimeError("Connection failed: " + label)
            edit.recompile_material(material)
            if not assets.save_loaded_asset(material):
                raise RuntimeError("Save failed: " + path)
        except Exception:
            try:
                if not assets.delete_asset(path):
                    unreal.log_error("Cleanup failed: " + path)
            except Exception as error:
                unreal.log_error("Cleanup failed: " + str(error))
            raise
    unreal.log("Character material swatches generated; no character assets modified.")

if __name__ == "__main__":
    main()
