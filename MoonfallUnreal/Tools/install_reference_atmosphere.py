"""Opt-in regional atmosphere preview for UE5.4; run in the isolated map.
No campaign changes, no automatic map saving, no global fog actor.
Regional post-process volumes use modest grading without forcing Lumen.
"""
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
PROFILES = (
    (0, "Coastal overcast", (0.94, 0.99, 1.04, 1.0), 0.12),
    (1, "Autumn rose light", (1.06, 0.97, 1.01, 1.0), 0.22),
)

def run():
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open the isolated Northern Expanse preview.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls = getattr(unreal, "MoonfallNorthContinentActor", None)
    if actors is None or cls is None:
        raise RuntimeError("Compile Moonfall and open the editor first.")
    existing = actors.get_all_level_actors()
    tag = unreal.Name("MoonfallReferenceAtmosphere")
    if any(tag in a.get_editor_property("tags") for a in existing):
        raise RuntimeError("Reference atmosphere already installed.")
    continents = [a for a in existing if isinstance(a, cls)]
    if len(continents) != 1:
        raise RuntimeError("Expected exactly one continent.")
    # Post-process volumes are global when unbound, so use local blend radius
    # on bounded volumes only. Brush extent must be reviewed in the editor.
    prepared = []
    for zone, label, gain, bloom in PROFILES:
        settings = unreal.PostProcessSettings()
        for name, value in {
            "color_gain": unreal.Vector4(*gain),
            "bloom_intensity": bloom,
            "motion_blur_amount": 0.0,
            "scene_fringe_intensity": 0.0,
        }.items():
            settings.set_editor_property("override_" + name, True)
            settings.set_editor_property(name, value)
        position = continents[0].get_province_center_world_location(zone)
        prepared.append((label, settings, position))
    created = []
    with unreal.ScopedEditorTransaction("Install reference atmosphere"):
        try:
            for label, settings, position in prepared:
                volume = actors.spawn_actor_from_class(
                    unreal.PostProcessVolume, position, unreal.Rotator(0, 0, 0))
                if volume is None:
                    raise RuntimeError("Could not spawn grading volume.")
                created.append(volume)
                volume.set_actor_label("Moonfall " + label)
                volume.set_editor_property("tags", [tag])
                volume.set_editor_property("unbound", False)
                volume.set_editor_property("priority", 20.0)
                volume.set_editor_property("blend_radius", 1200.0)
                volume.set_editor_property("blend_weight", 0.65)
                volume.set_editor_property("settings", settings)
                volume.set_actor_scale3d(unreal.Vector(10.0, 10.0, 5.0))
        except Exception:
            for volume in reversed(created):
                actors.destroy_actor(volume)
            raise
    unreal.log("Regional grading preview placed. Inspect brush bounds and transitions; save manually. Fog and water are not installed.")

if __name__ == "__main__":
    run()
