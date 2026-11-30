"""Create the dedicated pilot test GameMode, without changing project or map defaults.
Run explicitly in UE5.4 after reviewing and saving the custom pawn Blueprint.
"""
import unreal

PILOT = "/Game/MoonfallProduction/CustomPlayerPilot"
NAME = "BP_MF_CustomPlayerPilotMode"

def run():
    parent = unreal.load_class(None, "/Script/MoonfallUnreal.MoonfallUnrealGameMode")
    custom_parent = unreal.load_class(None, "/Script/MoonfallUnreal.MoonfallCustomPlayerPawn")
    pawn = unreal.EditorAssetLibrary.load_asset(PILOT + "/BP_MF_CustomPlayerPilot")
    if not parent or not custom_parent or not isinstance(pawn, unreal.Blueprint):
        raise RuntimeError("Compile the native classes and review the pilot pawn first.")
    pawn_class = pawn.generated_class()
    if not pawn_class:
        raise RuntimeError("Pilot pawn Blueprint is not compiled.")
    defaults = unreal.get_default_object(pawn_class)
    if not isinstance(defaults, unreal.MoonfallCustomPlayerPawn):
        raise RuntimeError("Expected a custom-player pawn subclass.")
    body = defaults.get_editor_property("configured_custom_body")
    blend = defaults.get_editor_property("configured_pilot_ground_blend_space")
    if not isinstance(body, unreal.SkeletalMesh) or not isinstance(blend, unreal.BlendSpace1D):
        raise RuntimeError("Pilot pawn has incomplete body or ground animation.")
    skeleton = body.get_editor_property("skeleton")
    if not isinstance(skeleton, unreal.Skeleton) or not skeleton.get_path_name().startswith(PILOT + "/"):
        raise RuntimeError("Pilot must use its own isolated skeleton.")
    if blend.get_editor_property("skeleton") != skeleton:
        raise RuntimeError("Pilot ground animation skeleton mismatch.")
    for key in ("configured_pilot_fall", "configured_pilot_swim"):
        clip = defaults.get_editor_property(key)
        if not isinstance(clip, unreal.AnimSequence) or clip.get_editor_property("skeleton") != skeleton:
            raise RuntimeError("Missing compatible pilot clip: " + key)
    if not defaults.get_editor_property("use_pilot_test_save"):
        raise RuntimeError("Pilot pawn must opt into its isolated test save slot.")
    if not defaults.get_editor_property("auto_start_pilot_locomotion"):
        raise RuntimeError("Pilot locomotion startup must be explicitly enabled.")
    if unreal.EditorAssetLibrary.does_asset_exist(PILOT + "/" + NAME):
        raise RuntimeError("Existing pilot GameMode left untouched.")
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, PILOT, unreal.Blueprint, factory)
    if not isinstance(blueprint, unreal.Blueprint):
        raise RuntimeError("Pilot GameMode creation failed.")
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    generated = blueprint.generated_class()
    if not generated:
        raise RuntimeError("Pilot GameMode generated class missing.")
    mode = unreal.get_default_object(generated)
    settings = (("default_pawn_class", pawn_class),
                ("spawn_legacy_arena", False),
                ("generate_dungeon_world", False),
                ("enable_living_world_pulse", False))
    for key, value in settings:
        mode.set_editor_property(key, value)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    mode = unreal.get_default_object(blueprint.generated_class())
    for key, value in settings:
        if mode.get_editor_property(key) != value:
            raise RuntimeError("GameMode setting did not survive compilation: " + key)
    unreal.log("Pilot test GameMode configured in memory. Review and save manually. Select it only as a level-specific override in a dedicated test map with collision and PlayerStart. No project defaults or existing maps modified.")

if __name__ == "__main__":
    run()
