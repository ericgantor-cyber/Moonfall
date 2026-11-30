"""Explicitly create a new isolated pilot test level in UE5.4.
Run in the editor after saving the reviewed pilot GameMode and pawn.
The current map must be clean. This script saves only the new test map.
"""
import unreal

PILOT = "/Game/MoonfallProduction/CustomPlayerPilot"
MAP = PILOT + "/L_MF_CustomPlayerPilot"

def run():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    if not levels or not actors or not editor or levels.is_in_play_in_editor():
        raise RuntimeError("Use an idle Unreal level editor.")
    mode = unreal.EditorAssetLibrary.load_asset(PILOT + "/BP_MF_CustomPlayerPilotMode")
    if not isinstance(mode, unreal.Blueprint) or not mode.generated_class():
        raise RuntimeError("Review and save the pilot GameMode first.")
    mode_class = mode.generated_class()
    defaults = unreal.get_default_object(mode_class)
    pawn_class = defaults.get_editor_property("default_pawn_class")
    if not pawn_class:
        raise RuntimeError("Pilot GameMode missing pawn.")
    pawn = unreal.get_default_object(pawn_class)
    if (not isinstance(pawn, unreal.MoonfallCustomPlayerPawn)
            or not pawn.get_editor_property("use_pilot_test_save")
            or not pawn.get_editor_property("auto_start_pilot_locomotion")):
        raise RuntimeError("Require the explicitly configured isolated pilot pawn.")
    for key in ("spawn_legacy_arena", "generate_dungeon_world", "enable_living_world_pulse"):
        if defaults.get_editor_property(key):
            raise RuntimeError("Pilot GameMode must disable: " + key)
    cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
    if not isinstance(cube, unreal.StaticMesh):
        raise RuntimeError("Engine cube unavailable.")
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        raise RuntimeError("Existing test map left untouched.")
    saving = unreal.EditorLoadingAndSavingUtils
    if saving.get_dirty_map_packages() or saving.get_dirty_content_packages():
        raise RuntimeError("Save or review all dirty packages before creating a test map.")
    if not levels.new_level(MAP, is_partitioned_world=False):
        raise RuntimeError("Failed to create the isolated test level.")
    world = editor.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Unexpected active world. No actor placement attempted.")
    settings = world.get_world_settings()
    settings.set_editor_property("default_game_mode", mode_class)
    if settings.get_editor_property("default_game_mode") != mode_class:
        raise RuntimeError("Pilot GameMode override did not apply.")

    def place(cls, label, xyz, rotation=None):
        actor = actors.spawn_actor_from_class(cls, unreal.Vector(*xyz),
                                            rotation or unreal.Rotator())
        if not actor or actor.get_world() != world:
            raise RuntimeError("Failed to place pilot actor: " + label)
        actor.set_actor_label(label)
        return actor

    def block(label, xyz, scale):
        actor = place(unreal.StaticMeshActor, label, xyz)
        component = actor.get_component_by_class(unreal.StaticMeshComponent)
        if not component or not component.set_static_mesh(cube):
            raise RuntimeError("Missing pilot block mesh: " + label)
        actor.set_actor_scale3d(unreal.Vector(*scale))
        component.set_collision_profile_name("BlockAll")
        if component.get_collision_profile_name() != "BlockAll":
            raise RuntimeError("Pilot collision profile failed: " + label)
        return actor

    # Engine cubes are 100 cm. A flat 80 m by 40 m walking area, with
    # a small stepped landing platform at one end. No workout interaction.
    block("Pilot floor", (0, 0, -25), (80, 40, 0.5))
    for index in range(4):
        height = 25 * (index + 1)
        block("Pilot step " + str(index+1), (1800+index*150, 0, height/2),
              (1.5, 4, height/100))
    block("Pilot landing platform", (2800, 0, 50), (15, 8, 1))
    place(unreal.PlayerStart, "Pilot player start", (-2500, 0, 120))
    place(unreal.DirectionalLight, "Pilot daylight", (0, 0, 1500),
          unreal.Rotator(pitch=-50.0, yaw=-35.0, roll=0.0))
    place(unreal.SkyLight, "Pilot ambient light", (0, 0, 1000))
    if world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Active world changed; refusing to save.")
    if not levels.save_current_level():
        raise RuntimeError("Pilot map save failed; inspect the new map manually.")
    unreal.log("Isolated pilot test map saved. Review spawn, collisions, lighting and animation in standalone play. No existing map or project default changed. Water and combat encounters are not included.")

if __name__ == "__main__":
    run()
