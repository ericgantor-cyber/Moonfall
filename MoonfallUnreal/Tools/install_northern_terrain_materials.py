"""Assign generated PBR materials to the isolated Northern Expanse greybox.

Explicit editor action only. Does not save the map or change collision.
Select a complete material tier explicitly; never mix partial palettes.
"""
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
PACKAGE = "/Game/MoonfallProduction/MaterialPreview"
BIOMES = (
    "GlacialIce", "ForestSoil", "Snow", "Basalt", "ForestSoil",
    "Basalt", "Sandstone", "Moonstone", "Basalt",
)


TIERS = {
    "flat": "M_MF_Preview_",
    "detail": "M_MF_DetailPreview_",
    "roughness": "M_MF_RoughnessPreview_",
    "bump": "M_MF_BumpPreview_",
}
# Edit this setting before running in the editor. Flat remains the default
# until the advanced shader variants pass native GPU and visual tests.
QUALITY = "flat"


def main(quality=QUALITY):
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open the isolated Northern Expanse preview.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls = getattr(unreal, "MoonfallNorthContinentActor", None)
    if actors is None or cls is None:
        raise RuntimeError("Compile Moonfall and open the editor first.")
    continents = [a for a in actors.get_all_level_actors() if isinstance(a, cls)]
    if len(continents) != 1:
        raise RuntimeError("Expected exactly one northern continent actor.")
    continent = continents[0]
    overlays = list(continent.get_editor_property("biome_surface_overlays"))
    if len(overlays) != len(BIOMES) or any(c is None for c in overlays):
        raise RuntimeError("Unexpected biome overlay layout.")
    if not continent.get_editor_property("b_enable_biome_surface_preview"):
        raise RuntimeError("Enable biome surface preview first.")
    assignments = list(zip(overlays, BIOMES))
    assignments.extend((
        (continent.get_editor_property("province_roads"), "Sandstone"),
        (continent.get_editor_property("province_landmarks"), "Basalt"),
    ))
    if quality not in TIERS:
        raise ValueError("Unknown material quality: " + str(quality))
    prefix = TIERS[quality]
    materials = {}
    for name in sorted({name for _, name in assignments}):
        material = unreal.EditorAssetLibrary.load_asset(PACKAGE + "/" + prefix + name)
        if not isinstance(material, unreal.MaterialInterface):
            raise RuntimeError("Incomplete " + quality + " palette; missing " + name)
        materials[name] = material
    prepared = []
    for component, name in assignments:
        material = materials[name]
        if component is None or component.get_num_materials() < 1:
            raise RuntimeError("Missing component or material slot: " + name)
        prepared.append((component, material, component.get_material(0)))
    applied = []
    with unreal.ScopedEditorTransaction("Apply northern terrain PBR preview"):
        try:
            for component, material, original in prepared:
                applied.append((component, original))
                component.modify()
                component.set_material(0, material)
                if component.get_material(0) != material:
                    raise RuntimeError("Material assignment did not persist.")
        except Exception:
            for component, original in reversed(applied):
                component.set_material(0, original)
            raise
    unreal.log("Assigned " + quality + " palette to nine biomes, roads and landmarks. Review and save manually.")


if __name__ == "__main__":
    main()
