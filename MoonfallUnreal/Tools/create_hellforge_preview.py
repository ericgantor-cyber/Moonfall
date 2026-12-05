"""Create Dom's Hellforge encounter sandbox in Unreal Editor, not the campaign."""
import unreal
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_northern_expanse_preview import required_class, spawn

MAP = "/Game/NorthernExpanse/Maps/HellforgePreview"

def main():
    actor_class = required_class("MoonfallNorthContinentActor")
    game_mode = required_class("MoonfallNorthPreviewGameMode")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if actors is None or levels is None:
        raise RuntimeError("Required editor subsystems unavailable")
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        raise RuntimeError("Hellforge already exists; refusing to overwrite it")
    if not levels.new_level(MAP):
        raise RuntimeError("Could not create Hellforge preview")
    world = unreal.EditorLevelLibrary.get_editor_world()
    settings = world.get_world_settings()
    settings.set_editor_property("default_game_mode", game_mode)
    if settings.get_editor_property("default_game_mode") != game_mode:
        raise RuntimeError("Isolated game mode required")
    forge = spawn(actors, actor_class, (0., 0., 0.), "Hellforge Encounter")
    forge.set_editor_property("b_hellforge_preview", True)
    forge.set_editor_property("b_enable_dragon_lairs", True)
    forge.rerun_construction_scripts()
    if forge.get_editor_property("dragon_lair_floors").get_instance_count() != 10:
        raise RuntimeError("Five Hellforge lairs and approaches required")
    if forge.get_editor_property("province_pads").get_instance_count() != 1:
        raise RuntimeError("Hellforge must have one arrival court")
    spawn(actors, unreal.PlayerStart, (0., -500., 190.), "Hellforge Arrival")
    sun = spawn(actors, unreal.DirectionalLight, (0., 0., 1500.), "Hellforge Light")
    sun.set_actor_rotation(unreal.Rotator(-35., 20., 0.), False)
    if not levels.save_current_level():
        raise RuntimeError("Could not save Hellforge preview")
    unreal.log("Created isolated Hellforge preview: " + MAP)

if __name__ == "__main__":
    main()
