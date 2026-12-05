"""Read-only Hellforge preview scene validation (not a native playtest)."""
import unreal
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from create_hellforge_preview import MAP

def require(condition, message):
    if not condition:
        raise RuntimeError(message)

def main():
    require(unreal.EditorAssetLibrary.does_asset_exist(MAP), "Generate HellforgePreview first")
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    require(levels is not None and levels.load_level(MAP), "Cannot load Hellforge preview")
    world = unreal.EditorLevelLibrary.get_editor_world()
    override = world.get_world_settings().get_editor_property("default_game_mode")
    require("MoonfallNorthPreviewGameMode" in str(override), "Wrong game mode")
    actors = unreal.EditorLevelLibrary.get_all_level_actors()
    forge = [a for a in actors if a.get_class().get_name() == "MoonfallNorthContinentActor"]
    require(len(forge) == 1, "Expected one forge actor")
    forge = forge[0]
    require(forge.get_editor_property("b_hellforge_preview") and forge.get_editor_property("b_enable_dragon_lairs"), "Hellforge disabled")
    floor = forge.get_editor_property("dragon_lair_floors")
    require(floor.get_instance_count() == 10 and floor.get_collision_enabled() == unreal.CollisionEnabled.QUERY_AND_PHYSICS, "Invalid arena floor or trail")
    require(forge.get_editor_property("province_pads").get_instance_count() == 1, "Expected isolated arrival court")
    require(forge.get_editor_property("province_roads").get_instance_count() == 0, "Northern road geometry leaked")
    ruins = forge.get_editor_property("dragon_lair_ruins")
    require(ruins.get_instance_count() == 37 and ruins.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION, "Invalid forge scenery")
    require(sum(a.get_class().get_name() == "PlayerStart" for a in actors) == 1, "Expected one player start")
    require(not any(a.get_class().get_name() in ("MoonfallEnemy", "MoonfallWorldNPC", "MoonfallArena") for a in actors), "Runtime actors must not be baked in")
    unreal.log("Hellforge editor validation passed; native combat remains unverified")

if __name__ == "__main__":
    main()
