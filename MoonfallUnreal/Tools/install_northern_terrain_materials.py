"""Assign generated PBR materials to the isolated Northern Expanse greybox.

Explicit editor action only. Does not save the map or change collision.
Select a complete material tier or explicitly opt into four regional blend overrides.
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
BLEND_SURFACES = False
BLEND_ROADS = False
REFERENCE_SURFACES = False
REFERENCE_BLENDS = {0: "CoastalGraniteScrub", 1: "AutumnLeafSoil"}
# Explicit regional overrides; unlisted provinces retain their selected tier.
BLENDS = {1: "SoilStone", 2: "SnowStone", 4: "SoilStone", 6: "SandstoneBasalt"}


def main(quality=QUALITY, blend_surfaces=BLEND_SURFACES, blend_roads=BLEND_ROADS, reference_surfaces=REFERENCE_SURFACES):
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
    use_terrain = continent.get_editor_property("b_enable_reference_terrain")
    if not continent.get_editor_property("b_enable_biome_surface_preview"):
        raise RuntimeError("Enable biome surface preview first.")
    terrain = continent.get_editor_property("reference_terrain") if use_terrain else None
    expanded = use_terrain and continent.get_editor_property("b_expand_reference_terrain")
    all_terrain = expanded and continent.get_editor_property("b_enable_all_province_terrain")
    zone_sections = len(BIOMES) if all_terrain else 2
    if use_terrain and (terrain is None or terrain.get_num_materials() < zone_sections):
        raise RuntimeError("Rebuild the procedural terrain sections first.")
    assignments = [
        (terrain, index, name) if use_terrain and index < zone_sections else (overlay, 0, name)
        for index, (overlay, name) in enumerate(zip(overlays, BIOMES))
    ]
    assignments.extend((
        (continent.get_editor_property("province_roads"), 0, "Sandstone"),
        (continent.get_editor_property("province_landmarks"), 0, "Basalt"),
    ))
    if quality not in TIERS:
        raise ValueError("Unknown material quality: " + str(quality))
    prefix = TIERS[quality]
    # Resolve every final asset before modifying any components. The blend
    # options deliberately replace selected biome surfaces and optionally
    # the road material; landmarks retain the requested quality tier.
    resolved = []
    materials = {}
    for index, (component, slot, name) in enumerate(assignments):
        if reference_surfaces and index in REFERENCE_BLENDS:
            asset = "M_MF_BlendPreview_" + REFERENCE_BLENDS[index]
        elif blend_surfaces and index in BLENDS:
            asset = "M_MF_BlendPreview_" + BLENDS[index]
        elif blend_roads and index == len(BIOMES):
            # Shared world-space mask across all existing road instances.
            # This is weathered road shading, not endpoint-aware blending.
            asset = "M_MF_BlendPreview_SandstoneBasalt"
        else:
            asset = prefix + name
        if asset not in materials:
            material = unreal.EditorAssetLibrary.load_asset(PACKAGE + "/" + asset)
            if not isinstance(material, unreal.MaterialInterface):
                raise RuntimeError("Missing required material: " + asset)
            materials[asset] = material
        resolved.append((component, slot, materials[asset], asset))
    if expanded:
        # Thirteen links in the authored nine-province graph, one in reference-only mode.
        corridor_count = 13 if all_terrain else 1
        expected = zone_sections + corridor_count
        if terrain.get_num_materials() < expected:
            raise RuntimeError("Rebuild the expanded terrain corridors first.")
        road_material = resolved[len(BIOMES)][2]
        for slot in range(zone_sections, expected):
            resolved.append((terrain, slot, road_material, "Reference corridor"))
    prepared = []
    for component, slot, material, name in resolved:
        if component is None or component.get_num_materials() <= slot:
            raise RuntimeError("Missing component or material slot: " + name)
        prepared.append((component, slot, material, component.get_material(slot)))
    applied = []
    with unreal.ScopedEditorTransaction("Apply northern terrain PBR preview"):
        try:
            for component, slot, material, original in prepared:
                applied.append((component, slot, original))
                component.modify()
                component.set_material(slot, material)
                if component.get_material(slot) != material:
                    raise RuntimeError("Material assignment did not persist.")
        except Exception:
            for component, slot, original in reversed(applied):
                component.set_material(slot, original)
            raise
    unreal.log("Assigned " + quality + " palette; regional blends " + str(bool(blend_surfaces)) + "; road blends " + str(bool(blend_roads)) + ". Review and save manually.")


if __name__ == "__main__":
    main()
