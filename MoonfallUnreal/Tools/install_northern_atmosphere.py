"""Opt-in atmospheric depth for the isolated UE5.4 Northern Expanse preview.

Preserves authored sky, lights and fog. Does not save the level.
Run in the Unreal Editor Python environment.
"""
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
TAG = "MoonfallAtmospherePreview"


def main():
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open the isolated Northern Expanse preview first.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if actors is None:
        raise RuntimeError("Editor actor subsystem unavailable.")
    existing = actors.get_all_level_actors()
    if any(TAG in [str(t) for t in a.get_editor_property("tags")] for a in existing):
        raise RuntimeError("Atmosphere already installed; existing actors preserved.")
    if any(isinstance(a, unreal.ExponentialHeightFog) for a in existing):
        raise RuntimeError("Authored fog already present; refusing to override it.")
    created = []
    try:
        with unreal.ScopedEditorTransaction("Install Moonfall atmosphere preview"):
            fog = actors.spawn_actor_from_class(
                unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0),
                unreal.Rotator(0, 0, 0))
            if fog is None:
                raise RuntimeError("Could not create atmospheric fog.")
            created.append(fog)
            fog.set_actor_label("Moonfall restrained atmospheric haze")
            fog.set_editor_property("tags", [unreal.Name(TAG)])
            component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
            if component is None:
                raise RuntimeError("Height fog component unavailable.")
            settings = {
                "fog_density": 0.008,
                "fog_height_falloff": 0.25,
                "fog_max_opacity": 0.30,
                "start_distance": 1500.0,
                "fog_inscattering_color": unreal.LinearColor(0.35, 0.43, 0.54, 1.0),
                "volumetric_fog": False,
            }
            for name, value in settings.items():
                component.set_editor_property(name, value)
            if not any(isinstance(a, unreal.SkyAtmosphere) for a in existing):
                sky = actors.spawn_actor_from_class(
                    unreal.SkyAtmosphere, unreal.Vector(0, 0, 0),
                    unreal.Rotator(0, 0, 0))
                if sky is None:
                    raise RuntimeError("Could not create sky atmosphere.")
                created.append(sky)
                sky.set_actor_label("Moonfall sky atmosphere")
                sky.set_editor_property("tags", [unreal.Name(TAG)])
    except Exception:
        for actor in reversed(created):
            actors.destroy_actor(actor)
        raise
    unreal.log("Unsaved atmosphere preview installed. Verify sun integration, fog visibility and GPU cost before saving.")


if __name__ == "__main__":
    main()
