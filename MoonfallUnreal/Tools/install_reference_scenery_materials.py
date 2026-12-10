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

REGIONAL_PROFILES = (
    ("M_TundraStone", (0.52, 0.58, 0.64), 0.83),
    ("M_GravewindStone", (0.13, 0.105, 0.12), 0.94),
    ("M_VerdantFoliage", (0.055, 0.22, 0.075), 0.88),
    ("M_SkyshardRock", (0.23, 0.27, 0.30), 0.84),
    ("M_SunkenMasonry", (0.29, 0.22, 0.15), 0.91),
    ("M_StarveilCrystal", (0.26, 0.16, 0.46), 0.26),
    ("M_NightspireObsidian", (0.055, 0.035, 0.075), 0.32),
)

USE_WIND = False
# Amplitudes in centimeters. Keep the displacement bounded to a few cm.
WIND = {"autumn_canopy_preview": (3.5, 0.75),
        "coastal_scrub_preview": (1.8, 1.25)}

def add_wind(unreal, edit, material, amplitude, speed):
    # Use the unoffset world position to avoid a WPO dependency cycle.
    position = edit.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -850, 250)
    position.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    clock = edit.create_material_expression(material, unreal.MaterialExpressionTime, -850, 420)
    wind = edit.create_material_expression(material, unreal.MaterialExpressionCustom, -400, 300)
    if any(n is None for n in (position, clock, wind)):
        raise RuntimeError("Missing wind expression.")
    wind.set_editor_property("description", "Bounded regional wind motion")
    wind.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for pin in ("Position", "Seconds"):
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", unreal.Name(pin))
        inputs.append(entry)
    wind.set_editor_property("inputs", inputs)
    wind.set_editor_property("code", """
float phase = dot(Position.xy, float2(0.008,0.004));
float t = Seconds * %.6f;
float sway = sin(phase+t) * 0.7 + sin(phase*0.57+t*1.9)*0.3;
return float3(sway,0.35*sway,0.0)*%.6f;
""" % (speed, amplitude))
    for source, pin in ((position, "Position"), (clock, "Seconds")):
        if not edit.connect_material_expressions(source, "", wind, pin):
            raise RuntimeError("Wind graph connection failed.")
    if not edit.connect_material_property(wind, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        raise RuntimeError("Wind displacement connection failed.")

def run(use_wind=USE_WIND):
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
        wind = WIND.get(component_name) if use_wind else None
        if wind:
            name += "_Wind"
        prepared.append((component, name, color, roughness, component.get_material(0), wind))
    if (continent.get_editor_property("b_enable_reference_terrain")
            and continent.get_editor_property("b_expand_reference_terrain")
            and continent.get_editor_property("b_enable_all_province_terrain")):
        groups = list(continent.get_editor_property("regional_scenery_preview"))
        if len(groups) != len(REGIONAL_PROFILES):
            raise RuntimeError("Unexpected regional scenery group count.")
        for component, (name, color, roughness) in zip(groups, REGIONAL_PROFILES):
            if component is None or component.get_num_materials() < 1:
                raise RuntimeError("Missing regional scenery component: " + name)
            prepared.append((component, name, color, roughness, component.get_material(0), None))
    assets = unreal.EditorAssetLibrary
    edit = unreal.MaterialEditingLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    assets.make_directory(PACKAGE)
    resolved = []
    for component, name, color, roughness, previous, wind in prepared:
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
                if wind:
                    add_wind(unreal, edit, mat, *wind)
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
