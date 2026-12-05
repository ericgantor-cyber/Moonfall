"""Run in UE5.4 after creating the isolated DeepWatersPreview map.
Select one authored rectangular water PhysicsVolume (at least 60 x 40 x 5 m).
Set the level game mode to MoonfallNorthPreviewGameMode before running.
The script never saves or edits the selected volume or any existing actors.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from deep_waters_layout import (
    grotto_layout, grotto_geometry, grotto_art, shoreline_geometry, ruin_geometry, wreck_geometry,
    MIN_HALF_WIDTH, MIN_HALF_LENGTH, MIN_DEPTH, EXPANDED_HALF_WIDTH, EXPANDED_HALF_LENGTH,
    cave_geometry, island_geometry, settlement_geometry, ISLAND_RESIDENTS, ocean_resources
)

MAP_PATH = "/Game/DeepWaters/Maps/DeepWatersPreview"
TAG = "MoonfallDeepWatersPreview"


def main():
    import unreal
    import math

    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or not world.get_path_name().startswith(MAP_PATH + "."):
        raise RuntimeError("Open only the isolated DeepWatersPreview level")
    preview_mode = getattr(unreal, "MoonfallNorthPreviewGameMode", None)
    pocket_class = getattr(unreal, "MoonfallAirPocket", None)
    treasure_class = getattr(unreal, "MoonfallGrottoTreasure", None)
    enemy_class = getattr(unreal, "MoonfallEnemy", None)
    npc_class = getattr(unreal, "MoonfallWorldNPC", None)
    if any(cls is None for cls in (preview_mode, pocket_class, treasure_class, enemy_class, npc_class)):
        raise RuntimeError("Compile MoonfallUnreal before installing the preview")
    if world.get_world_settings().get_editor_property("default_game_mode") != preview_mode:
        raise RuntimeError("Use the save-isolated MoonfallNorthPreviewGameMode")
    selected = actors.get_selected_level_actors()
    if len(selected) != 1 or not isinstance(selected[0], unreal.PhysicsVolume):
        raise RuntimeError("Select exactly one authored rectangular PhysicsVolume")
    volume = selected[0]
    if not volume.get_editor_property("water_volume"):
        raise RuntimeError("Enable Water Volume on the selected physics volume")
    rotation = volume.get_actor_rotation()
    if any(abs(value) > 0.01 for value in (rotation.pitch, rotation.yaw, rotation.roll)):
        raise RuntimeError("The test pool must be axis aligned")
    origin, extent = volume.get_actor_bounds(False)
    if not all(math.isfinite(v) for v in (origin.x, origin.y, origin.z, extent.x, extent.y, extent.z)):
        raise RuntimeError("Invalid pool bounds")
    if extent.x < MIN_HALF_WIDTH or extent.y < MIN_HALF_LENGTH or extent.z * 2 < MIN_DEPTH:
        raise RuntimeError("Pool must be at least 60 x 40 x 5 meters")
    existing = actors.get_all_level_actors()
    if any(TAG in [str(t) for t in a.get_editor_property("tags")] for a in existing):
        raise RuntimeError("Preview already installed; no duplicate geometry created")
    if any(isinstance(a, unreal.PlayerStart) for a in existing):
        raise RuntimeError("Remove existing PlayerStarts from this dedicated test map first")
    cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
    if cube is None:
        raise RuntimeError("Engine greybox cube unavailable")
    art_meshes = {
        name: unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/" + name + "." + name)
        for name in ("Cone", "Sphere", "Cylinder")
    }
    if any(mesh is None for mesh in art_meshes.values()):
        raise RuntimeError("Required grotto ornament meshes unavailable")

    water_material = unreal.EditorAssetLibrary.load_asset(
        "/Game/DeepWaters/Materials/M_DeepWatersSurface"
    )
    plane = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Plane.Plane")
    if water_material is None or plane is None:
        raise RuntimeError("Run create_deep_waters_material.py first; water surface asset required")

    surface = origin.z + extent.z
    created = []

    def place(cls, label, pos):
        x, y, z = pos
        actor = actors.spawn_actor_from_class(
            cls, unreal.Vector(origin.x + x, origin.y + y, surface + z),
            unreal.Rotator(0, 0, 0)
        )
        if actor is None:
            raise RuntimeError("Could not place " + label)
        created.append(actor)
        actor.set_actor_label(label)
        actor.set_editor_property("tags", [unreal.Name(TAG)])
        return actor

    def block(label, pos, scale, yaw=0.0):
        actor = place(unreal.StaticMeshActor, label, pos)
        mesh = actor.get_editor_property("static_mesh_component")
        mesh.set_static_mesh(cube)
        mesh.set_collision_profile_name("BlockAll")
        actor.set_actor_scale3d(unreal.Vector(*scale))
        if yaw:
            actor.set_actor_rotation(unreal.Rotator(0, 0, yaw), False)

    def decorate(name, index, x, y):
        ornaments, light_pos, color = grotto_art(index, x, y)
        for label, shape, pos, scale in ornaments:
            actor = place(unreal.StaticMeshActor, name + " " + label, pos)
            mesh = actor.get_editor_property("static_mesh_component")
            mesh.set_static_mesh(art_meshes[shape])
            mesh.set_collision_profile_name("NoCollision")
            mesh.set_editor_property("cast_shadow", False)
            actor.set_actor_scale3d(unreal.Vector(*scale))
        lamp = place(unreal.PointLight, name + " ambient beacon", light_pos)
        light = lamp.get_component_by_class(unreal.PointLightComponent)
        if light is None:
            raise RuntimeError("Missing grotto point light component")
        light.set_light_color(unreal.LinearColor(*color, 1.0))
        light.set_intensity(1800.0)
        light.set_attenuation_radius(480.0)
        light.set_editor_property("cast_shadows", False)

    try:
        # Visual plane is separate from water physics; it cannot block sight,
        # swimming, spell traces, pickups or emergency ascent.
        water = place(unreal.StaticMeshActor, "Deep Waters visible surface", (0, 0, 0))
        mesh = water.get_editor_property("static_mesh_component")
        mesh.set_static_mesh(plane)
        mesh.set_material(0, water_material)
        mesh.set_collision_profile_name("NoCollision")
        mesh.set_editor_property("cast_shadow", False)
        water.set_actor_scale3d(unreal.Vector(extent.x / 50, extent.y / 50, 1.0))
        # A dry deck adjacent to the pool, with a submerged step and open exit.
        for label, pos, scale in shoreline_geometry(extent.x):
            block("Deep Waters " + label, pos, scale)
        for label, pos, scale in ruin_geometry():
            block(label, pos, scale)
        for label, pos, scale, yaw in wreck_geometry():
            block(label, pos, scale, yaw)
        if extent.x >= EXPANDED_HALF_WIDTH and extent.y >= EXPANDED_HALF_LENGTH:
            for label, pos, scale in cave_geometry():
                block(label, pos, scale)
            for label, pos, scale in island_geometry():
                block(label, pos, scale)
            block("Moonwatch Isle foundation", (0, 3300, -190), (12, 8, 4.4))
            for label, pos, scale in settlement_geometry():
                block(label, pos, scale)
            for name, resident_id, pos in ISLAND_RESIDENTS:
                npc = place(npc_class, name, pos)
                npc.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("MoonfallIslandPreview")])
                npc.set_editor_property("display_name", unreal.Text(name))
                npc.set_editor_property("resident_id", unreal.Name(resident_id))
                npc.set_editor_property("settlement_id", unreal.Name("Moonwatch"))
                npc.set_editor_property("use_personality_routines", False)
                npc.set_editor_property("ambient_visitor", True)
            # Extend the dry northern edge without placing dragons in the settlement or water.
            roost_class = getattr(unreal, "MoonfallIslandDragonRoost", None)
            if roost_class is None:
                raise RuntimeError("Compile MoonfallIslandDragonRoost before installing expanded basin")
            roost = place(roost_class, "Moonwatch Dragon Roost", (0, 3800, 80))
            floors = roost.get_editor_property("roost_floors")
            if floors is None or floors.get_instance_count() != 2:
                raise RuntimeError("Dragon roost requires a continuous dry approach and landing pad")
            unreal.log("Expanded basin enabled: two caverns, Moonwatch settlement and fourteen dragon encounters.")
        for index, label, shape, pos, scale in ocean_resources(extent.x):
            resource = place(treasure_class, label, pos)
            resource.set_editor_property("resource_index", index)
            mesh = resource.get_editor_property("chest_mesh")
            mesh.set_static_mesh(art_meshes[shape])
            mesh.set_relative_scale3d(unreal.Vector(*scale))
        place(unreal.PlayerStart, "Deep Waters start", (-extent.x - 300, 0, 150))
        block("Deep Waters pool floor", (0, 0, -430), (extent.x / 50, extent.y / 50, 0.4))
        for index, (name, (x, y, z)) in enumerate(grotto_layout()):
            for piece, position, scale in grotto_geometry(x, y):
                block(name + " " + piece, position, scale)
            place(pocket_class, name + " Air Pocket", (x, y, z))
            decorate(name, index, x, y)
            chest = place(treasure_class, name + " Treasure", (x, y + 155.0, -300.0))
            chest.set_editor_property("grotto_index", index)
            enemy = place(enemy_class, name + " Aquatic Guardian", (x, y - 240.0, -225.0))
            enemy.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("MoonfallAquaticPreview")])
            enemy.set_editor_property("aquatic_profile_id", index)
        place(unreal.DirectionalLight, "Deep Waters preview light", (0, 0, 1500))
    except Exception:
        for actor in reversed(created):
            actors.destroy_actor(actor)
        raise
    unreal.log("Installed visible water, six grottoes, air pockets, art, chests and encounters. Inspect and save manually.")


if __name__ == "__main__":
    main()
