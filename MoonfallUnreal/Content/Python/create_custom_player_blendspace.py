"""Explicit UE5.4 editor-only creation of the isolated pilot BlendSpace.
Run after importing and reviewing the body and three locomotion sequences.
Never overwrites an existing asset or saves packages automatically.
"""
import math
import unreal

PILOT = "/Game/MoonfallProduction/CustomPlayerPilot"
DEST = PILOT + "/Locomotion"
NAME = "BS_MF_CustomPlayer_Ground"
CLIPS = (("Idle", 0.0, 2.0), ("Walk", 1.0, 1.0), ("Run", 2.0, 0.75))

def run():
    body = unreal.EditorAssetLibrary.load_asset(PILOT + "/SK_MF_CustomPlayerPhysiquePilot")
    if not isinstance(body, unreal.SkeletalMesh):
        raise RuntimeError("Review the isolated pilot body before creating locomotion.")
    skeleton = body.get_editor_property("skeleton")
    if not isinstance(skeleton, unreal.Skeleton) or not skeleton.get_path_name().startswith(PILOT + "/"):
        raise RuntimeError("Expected the isolated pilot skeleton.")
    samples = []
    for label, coordinate, duration in CLIPS:
        sequence = unreal.EditorAssetLibrary.load_asset(DEST + "/AN_MF_CustomPlayer_" + label)
        if not isinstance(sequence, unreal.AnimSequence) or sequence.get_editor_property("skeleton") != skeleton:
            raise RuntimeError("Missing or incompatible pilot sequence: " + label)
        length = sequence.get_play_length()
        if not math.isfinite(length) or abs(length-duration) > 1.0/24.0:
            raise RuntimeError("Unexpected animation duration: " + label)
        sample = unreal.BlendSample()
        sample.set_editor_property("animation", sequence)
        sample.set_editor_property("sample_value", unreal.Vector(coordinate, 0.0, 0.0))
        sample.set_editor_property("rate_scale", 1.0)
        samples.append(sample)
    if unreal.EditorAssetLibrary.does_asset_exist(DEST + "/" + NAME):
        raise RuntimeError("Existing BlendSpace left untouched.")
    factory = unreal.BlendSpaceFactory1D()
    factory.set_editor_property("target_skeleton", skeleton)
    factory.set_editor_property("preview_skeletal_mesh", body)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, DEST, unreal.BlendSpace1D, factory)
    if not isinstance(asset, unreal.BlendSpace1D) or asset.get_editor_property("skeleton") != skeleton:
        raise RuntimeError("BlendSpace creation failed.")
    # The editor property is a fixed-size array, not a dynamic sample list.
    axes = asset.get_editor_property("blend_parameters")
    axis = axes[0]
    for key, value in (("display_name", "GroundLocomotionBlend"), ("min", 0.0),
                       ("max", 2.0), ("grid_num", 2), ("wrap_input", False)):
        axis.set_editor_property(key, value)
    axes[0] = axis
    asset.set_editor_property("blend_parameters", axes)
    asset.set_editor_property("loop", True)
    asset.set_editor_property("target_weight_interpolation_speed_per_sec", 6.0)
    asset.set_editor_property("sample_data", samples)
    # Check reflected data rather than assuming successful creation.
    actual_axis = asset.get_editor_property("blend_parameters")[0]
    if actual_axis.get_editor_property("min") != 0.0 or actual_axis.get_editor_property("max") != 2.0:
        raise RuntimeError("BlendSpace axis did not apply.")
    actual = asset.get_editor_property("sample_data")
    if len(actual) != len(samples):
        raise RuntimeError("BlendSpace sample count did not apply.")
    for observed, expected in zip(actual, samples):
        if (observed.get_editor_property("animation") != expected.get_editor_property("animation")
                or observed.get_editor_property("sample_value") != expected.get_editor_property("sample_value")):
            raise RuntimeError("BlendSpace samples did not apply.")
    unreal.log("Pilot BlendSpace created in memory. Open it in the editor, verify interpolation and rebuild/validate samples if needed before saving. Connect GroundLocomotionBlend in the custom animation graph. No runtime verification performed.")

if __name__ == "__main__":
    run()
