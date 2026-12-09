"""Optional material blockout for the two reference scenery groups.
Creates original simple PBR color assets; never overwrites existing assets.
Run in UE5.4 after compiling the scenery preview. Save the map manually.
"""
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
PACKAGE = "/Game/MoonfallProduction/ReferenceScenery"
PROFILES = (
    ("autumn_tree_preview", "M_AutumnBark", (0.075, 0.039, 0.022), 0.92),
    ("autumn_canopy_preview", "M_AutumnCrimson", (0.29, 0.055, 0.028), 0.88),
    ("coastal_rock_preview", "M_CoastalGranite", (0.21, 0.23, 0.21), 0.86),
    ("coastal_scrub_preview", "M_CoastalScrub", (0.048, 0.11, 0.036), 0.94),
)

def run():
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open only the isolated Northern preview.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls = getattr(unreal, "MoonfallNorthContinentActor", None)
    if actors is None or cls is None:
        raise RuntimeError("Compile Moonfall first.")
    continents = [a for a in actors.get_all_level_actors() if isinstance(a, cls)]
    if len(continents) != 1:
        raise RuntimeError("Expected exactly one continent actor.")
    continent = continents[0]
    if not continent.get_editor_property("b_enable_reference_scenery"):
        raise RuntimeError("Enable reference scenery first.")
    prepared = []
    for component_name, name, color, roughness in PROFILES:
        component = continent.get_editor_property(component_name)
        if component is None or component.get_num_materials() < 1:
            raise RuntimeError("Missing preview component: " + component_name)
        prepared.append((component, name, color, roughness, component.get_material(0)))
    assets = unreal.EditorAssetLibrary
    edit = unreal.MaterialEditingLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    assets.make_directory(PACKAGE)
    resolved = []
    for component, name, color, roughness, previous in prepared:
        path = PACKAGE + "/" + name
        if assets.does_asset_exist(path):
            mat = assets.load_asset(path)
            if not isinstance(mat, unreal.MaterialInterface):
                raise RuntimeError("Existing asset is not a material: " + path)
        else:
            mat = tools.create_asset(name, PACKAGE, unreal.Material, unreal.MaterialFactoryNew())
            if mat is None:
                raise RuntimeError("Unable to create " + path)
            try:
                tint = edit.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, -100)
                rough = edit.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 100)
                tint.set_editor_property("constant", unreal.LinearColor(*color, 1.0))
                rough.set_editor_property("r", roughness)
                if not edit.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR):
                    raise RuntimeError("Unable to connect base color.")
                if not edit.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS):
                    raise RuntimeError("Unable to connect roughness.")
                edit.recompile_material(mat)
                if not assets.save_loaded_asset(mat):
                    raise RuntimeError("Unable to save new material.")
            except Exception:
                assets.delete_asset(path)
                raise
        resolved.append((component, mat, previous))
    applied = []
    with unreal.ScopedEditorTransaction("Apply reference scenery materials"):
        try:
            for component, material, previous in resolved:
                applied.append((component, previous))
                component.modify()
                component.set_material(0, material)
                if component.get_material(0) != material:
                    raise RuntimeError("Material assignment failed.")
        except Exception:
            for component, previous in reversed(applied):
                component.set_material(0, previous)
            raise
    unreal.log("Reference scenery colors installed. Review the preview and save manually.")

if __name__ == "__main__":
    run()
