"""Install an authored volumetric cloud material in the isolated UE5.4 preview.

The selected material must be a working Volume-domain cloud material.
No automatic asset creation, campaign edits, or level saves.
"""
MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
TAG = "MoonfallCloudPreview"


def main():
    import unreal
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open the isolated Northern Expanse preview first.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if actors is None:
        raise RuntimeError("Editor actor subsystem unavailable.")
    existing = actors.get_all_level_actors()
    if any(isinstance(a, unreal.VolumetricCloud) for a in existing):
        raise RuntimeError("Existing clouds preserved; no duplicate layer created.")
    if not any(isinstance(a, unreal.SkyAtmosphere) for a in existing):
        raise RuntimeError("Install the sky atmosphere preview first.")
    selected = unreal.EditorUtilityLibrary.get_selected_assets()
    if len(selected) != 1 or not isinstance(selected[0], unreal.MaterialInterface):
        raise RuntimeError("Select one authored cloud material in the Content Browser.")
    material = selected[0]
    base = material
    # Follow material instance parents with a bounded traversal.
    for _ in range(32):
        if isinstance(base, unreal.Material):
            break
        if not isinstance(base, unreal.MaterialInstance):
            raise RuntimeError("Unsupported cloud material type.")
        base = base.get_editor_property("parent")
    if not isinstance(base, unreal.Material):
        raise RuntimeError("Could not resolve cloud material domain.")
    if base.get_editor_property("material_domain") != unreal.MaterialDomain.MD_VOLUME:
        raise RuntimeError("Cloud material must use Volume domain.")
    cloud = None
    try:
        with unreal.ScopedEditorTransaction("Install Moonfall cloud preview"):
            cloud = actors.spawn_actor_from_class(
                unreal.VolumetricCloud, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
            if cloud is None:
                raise RuntimeError("Cloud actor unavailable.")
            cloud.set_actor_label("Moonfall northern high clouds")
            cloud.set_editor_property("tags", [unreal.Name(TAG)])
            component = cloud.get_component_by_class(unreal.VolumetricCloudComponent)
            if component is None:
                raise RuntimeError("Cloud component unavailable.")
            settings = {
                "material": material,
                "layer_bottom_altitude": 2.0,
                "layer_height": 3.0,
                "tracing_max_distance": 50.0,
                "view_sample_count_scale": 0.5,
                "reflection_sample_count_scale": 0.25,
                "shadow_view_sample_count_scale": 0.5,
            }
            for name, value in settings.items():
                component.set_editor_property(name, value)
    except Exception:
        if cloud is not None:
            actors.destroy_actor(cloud)
        raise
    unreal.log("Unsaved cloud preview installed. Check GPU cost, material and sunlight before saving.")


if __name__ == "__main__":
    main()
