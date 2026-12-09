"""Opt-in local fog preview, UE5.4. Never changes global fog or project settings.
Uses documented LocalFogVolumeComponent properties; inspect visibility manually.
"""
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
TAG = "MoonfallReferenceMist"
# Zone, label, local offset cm, uniform scale, radial/height extinction, tint.
PROFILES = (
    (0, "Coastal sea haze", (0, -2600, 220), 12.0, 0.10, 0.13, (0.68, 0.77, 0.83)),
    (1, "Autumn lake mist", (-2000, 0, 120), 8.0, 0.12, 0.18, (0.78, 0.74, 0.80)),
)

def run():
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open only the isolated Northern Expanse preview.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls = getattr(unreal, "MoonfallNorthContinentActor", None)
    fog_cls = getattr(unreal, "LocalFogVolume", None)
    if actors is None or cls is None or fog_cls is None:
        raise RuntimeError("Compile Moonfall and use an editor supporting local fog volumes.")
    existing = actors.get_all_level_actors()
    tag = unreal.Name(TAG)
    if any(tag in a.get_editor_property("tags") for a in existing):
        raise RuntimeError("Reference mist already installed.")
    continents = [a for a in existing if isinstance(a, cls)]
    if len(continents) != 1:
        raise RuntimeError("Expected exactly one continent.")
    continent = continents[0]
    rotation = continent.get_actor_rotation()
    scale = continent.get_actor_scale3d()
    if any(abs(v) > 0.01 for v in (rotation.pitch, rotation.yaw, rotation.roll)) or any(abs(v-1.0) > 0.001 for v in (scale.x, scale.y, scale.z)):
        raise RuntimeError("Use an unrotated unit-scale continent.")
    created = []
    with unreal.ScopedEditorTransaction("Install regional reference mist"):
        try:
            for zone, label, offset, size, radial, height, color in PROFILES:
                center = continent.get_province_center_world_location(zone)
                position = unreal.Vector(center.x+offset[0], center.y+offset[1], center.z-100+offset[2])
                actor = actors.spawn_actor_from_class(fog_cls, position, unreal.Rotator(0,0,0))
                if actor is None:
                    raise RuntimeError("Unable to spawn " + label)
                created.append(actor)
                actor.set_actor_label(label)
                actor.set_editor_property("tags", [tag])
                component = actor.get_editor_property("local_fog_volume_volume")
                if component is None:
                    raise RuntimeError("Missing local fog volume component.")
                component.set_radial_fog_extinction(radial)
                component.set_height_fog_extinction(height)
                component.set_height_fog_falloff(1500.0)
                component.set_height_fog_offset(0.0)
                component.set_fog_albedo(unreal.LinearColor(*color, 1.0))
                component.set_fog_phase_g(0.2)
                actor.set_actor_scale3d(unreal.Vector(size,size,size))
        except Exception:
            for actor in reversed(created):
                actors.destroy_actor(actor)
            raise
    unreal.log("Local mist preview installed. Check combat visibility and GPU cost before saving.")

if __name__ == "__main__":
    run()
