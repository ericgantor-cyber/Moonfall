"""Create an opt-in custom-player pilot Blueprint without changing maps or defaults.
Run in UE5.4 after reviewing and saving the pilot body and locomotion assets.
"""
import math
import unreal

PILOT = "/Game/MoonfallProduction/CustomPlayerPilot"
LOC = PILOT + "/Locomotion"
NAME = "BP_MF_CustomPlayerPilot"

def run():
    parent = unreal.load_class(None, "/Script/MoonfallUnreal.MoonfallCustomPlayerPawn")
    if not parent:
        raise RuntimeError("Compile the custom player native class first.")
    body = unreal.EditorAssetLibrary.load_asset(PILOT + "/SK_MF_CustomPlayerPhysiquePilot")
    if not isinstance(body, unreal.SkeletalMesh):
        raise RuntimeError("Missing reviewed pilot body.")
    skeleton = body.get_editor_property("skeleton")
    if not isinstance(skeleton, unreal.Skeleton) or not skeleton.get_path_name().startswith(PILOT + "/"):
        raise RuntimeError("Pilot must use its isolated skeleton.")
    blend = unreal.EditorAssetLibrary.load_asset(LOC + "/BS_MF_CustomPlayer_Ground")
    if not isinstance(blend, unreal.BlendSpace1D) or blend.get_editor_property("skeleton") != skeleton:
        raise RuntimeError("Missing compatible ground BlendSpace.")
    clips = {}
    for label, duration in (("Idle", 2.0), ("Walk", 1.0), ("Run", 0.75),
                            ("Fall", 1.0), ("Swim", 1.25)):
        sequence = unreal.EditorAssetLibrary.load_asset(LOC + "/AN_MF_CustomPlayer_" + label)
        if not isinstance(sequence, unreal.AnimSequence) or sequence.get_editor_property("skeleton") != skeleton:
            raise RuntimeError("Missing compatible sequence: " + label)
        length = sequence.get_play_length()
        if not math.isfinite(length) or abs(length-duration) > 1.0/24.0:
            raise RuntimeError("Unexpected duration: " + label)
        clips[label] = sequence
    samples = blend.get_editor_property("sample_data")
    for index, label in enumerate(("Idle", "Walk", "Run")):
        matches = [s for s in samples if s.get_editor_property("animation") == clips[label]
                   and s.get_editor_property("sample_value") == unreal.Vector(float(index), 0.0, 0.0)]
        if len(samples) != 3 or len(matches) != 1:
            raise RuntimeError("Unexpected ground sample: " + label)
    if unreal.EditorAssetLibrary.does_asset_exist(PILOT + "/" + NAME):
        raise RuntimeError("Existing pilot Blueprint left untouched.")
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, PILOT, unreal.Blueprint, factory)
    if not isinstance(blueprint, unreal.Blueprint):
        raise RuntimeError("Pilot Blueprint creation failed.")
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    generated = blueprint.generated_class()
    if not generated:
        raise RuntimeError("Pilot generated class missing.")
    defaults = unreal.get_default_object(generated)
    settings = (("configured_custom_body", body),
                ("configured_pilot_ground_blend_space", blend),
                ("configured_pilot_fall", clips["Fall"]),
                ("configured_pilot_swim", clips["Swim"]),
                ("auto_start_pilot_locomotion", True),
                ("use_pilot_test_save", True),
                ("align_pilot_body_to_capsule", True))
    for key, value in settings:
        defaults.set_editor_property(key, value)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    defaults = unreal.get_default_object(blueprint.generated_class())
    for key, value in settings:
        if defaults.get_editor_property(key) != value:
            raise RuntimeError("Blueprint default did not survive compilation: " + key)
    unreal.log("Pilot Blueprint configured in memory. Review the inherited mesh, material visibility, default properties and preview before saving. Select it only in an isolated test GameMode/map. No game mode, map, existing asset or original hero was changed.")

if __name__ == "__main__":
    run()
