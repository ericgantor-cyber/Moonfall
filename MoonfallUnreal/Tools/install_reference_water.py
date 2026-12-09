"""Place two visual-only water surfaces in the isolated Northern preview.
Uses the existing animated Deep Waters material by default, or optional lit
regional materials. Does not create swimming volumes or save the level.
"""
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
TAG = "MoonfallReferenceWater"
# Offset from province center in local cm; surfaces sit beyond the greybox
# pads on the side away from connected roads. These are composition tests.
PROFILES = (
    (0, "Coastal sea preview", (0, -3600, -120), (5200, 1800)),
    (1, "Autumn lake preview", (-2900, 0, -80), (1200, 1500)),
)

# Expanded terrain extends to 3000 cm from its center. Keep the water
# outside the walkable footprint, with a 300 cm visual separation.
EXPANDED_PROFILES = (
    (0, "Coastal sea preview", (0, -5100, -120), (5200, 1800)),
    (1, "Autumn lake preview", (-4500, 0, -80), (1200, 1500)),
)

USE_LIT_WATER = False

def run(use_lit=USE_LIT_WATER):
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open only the isolated Northern Expanse preview.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls = getattr(unreal, "MoonfallNorthContinentActor", None)
    if actors is None or cls is None:
        raise RuntimeError("Compile Moonfall and open the editor first.")
    existing = actors.get_all_level_actors()
    tag = unreal.Name(TAG)
    if any(tag in a.get_editor_property("tags") for a in existing):
        raise RuntimeError("Reference water already installed.")
    continents = [a for a in existing if isinstance(a, cls)]
    if len(continents) != 1:
        raise RuntimeError("Expected exactly one continent.")
    continent = continents[0]
    rotation = continent.get_actor_rotation()
    scale = continent.get_actor_scale3d()
    if any(abs(v) > 0.01 for v in (rotation.pitch, rotation.yaw, rotation.roll)) or any(abs(v-1.0) > 0.001 for v in (scale.x, scale.y, scale.z)):
        raise RuntimeError("Preview installer requires an unrotated, unit-scale continent.")
    plane = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Plane.Plane")
    paths = (
        ("/Game/MoonfallProduction/ReferenceScenery/M_ReferenceCoastalSea",
         "/Game/MoonfallProduction/ReferenceScenery/M_ReferenceAutumnLake")
        if use_lit else ("/Game/DeepWaters/Materials/M_DeepWatersSurface",)*2
    )
    materials = [unreal.EditorAssetLibrary.load_asset(path) for path in paths]
    if plane is None or any(not isinstance(m, unreal.MaterialInterface) for m in materials):
        raise RuntimeError("Generate the selected water material tier first.")
    prepared = []
    expanded = (continent.get_editor_property("b_enable_reference_terrain")
                and continent.get_editor_property("b_expand_reference_terrain"))
    for zone, label, offset, half in (EXPANDED_PROFILES if expanded else PROFILES):
        center = continent.get_province_center_world_location(zone)
        prepared.append((label, unreal.Vector(center.x+offset[0], center.y+offset[1],
                         center.z-100+offset[2]), half, materials[zone]))
    created = []
    with unreal.ScopedEditorTransaction("Install reference water preview"):
        try:
            for label, position, half, material in prepared:
                actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, position, unreal.Rotator(0,0,0))
                if actor is None:
                    raise RuntimeError("Unable to place " + label)
                created.append(actor)
                actor.set_actor_label(label)
                actor.set_editor_property("tags", [tag])
                mesh = actor.get_editor_property("static_mesh_component")
                if mesh is None:
                    raise RuntimeError("Missing surface component.")
                mesh.set_static_mesh(plane)
                mesh.set_material(0, material)
                mesh.set_collision_profile_name("NoCollision")
                mesh.set_editor_property("cast_shadow", False)
                mesh.set_can_ever_affect_navigation(False)
                actor.set_actor_scale3d(unreal.Vector(half[0]/50.0, half[1]/50.0, 1.0))
        except Exception:
            for actor in reversed(created):
                actors.destroy_actor(actor)
            raise
    unreal.log("Visual water previews placed. Inspect shore composition and save manually.")

if __name__ == "__main__":
    run()
