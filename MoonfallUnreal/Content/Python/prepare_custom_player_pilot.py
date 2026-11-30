"""Interactive fresh-pilot setup. Run explicitly in UE5.4's idle editor.
Creates only the pilot namespace. Existing or partial setups must be reviewed manually.
"""
import hashlib
import json
from pathlib import Path
import runpy
import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
ART = PROJECT / "Saved/CustomPlayerArt"
PILOT = "/Game/MoonfallProduction/CustomPlayerPilot"
SCRIPTS = PROJECT / "Content/Python"
STAGES = (
    "import_custom_player_physique.py",
    "import_custom_player_locomotion.py",
    "create_custom_player_blendspace.py",
    "create_custom_player_pawn.py",
    "create_custom_player_gamemode.py",
)
MAP_STAGE = "create_custom_player_test_map.py"
CLIPS = {"Idle": 48, "Walk": 24, "Run": 18, "Fall": 24, "Swim": 30}

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def verify_inputs():
    name = "SK_MF_CustomPlayerPhysiquePilot"
    body = json.loads((ART / "roundtrip-report.json").read_text(encoding="utf-8"))
    motion = json.loads((ART / "locomotion-report.json").read_text(encoding="utf-8"))
    if (body.get("status") != "passed" or motion.get("status") != "passed"
            or body.get("source_sha256") != sha(PROJECT / "Art/Production/Rigs" / (name + ".gltf"))
            or body.get("fbx_sha256") != sha(ART / (name + ".fbx"))
            or motion.get("body_sha256") != body.get("fbx_sha256")
            or set(motion.get("clips", {})) != set(CLIPS)):
        raise RuntimeError("Require current, verified body and five animation artifacts.")
    require_animated_body = runpy.run_path(str(SCRIPTS / "custom_player_animation_evidence.py"))["require_animated_body"]
    for label, frames in CLIPS.items():
        evidence = motion["clips"][label]
        if (evidence.get("frames") != frames
                or evidence.get("sha256") != sha(ART / ("AN_MF_CustomPlayer_" + label + ".fbx"))):
            raise RuntimeError("Stale animation artifact: " + label)
        require_animated_body(evidence, label)

def run():
    if not (PROJECT / "MoonfallUnreal.uproject").is_file():
        raise RuntimeError("Open the Moonfall Unreal project.")
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    saving = unreal.EditorLoadingAndSavingUtils
    if not levels or levels.is_in_play_in_editor():
        raise RuntimeError("Use an idle level editor.")
    if saving.get_dirty_map_packages() or saving.get_dirty_content_packages():
        raise RuntimeError("Review and save existing dirty packages first.")
    if unreal.EditorAssetLibrary.does_directory_exist(PILOT):
        if unreal.EditorAssetLibrary.list_assets(PILOT, recursive=True, include_folder=False):
            raise RuntimeError("Existing pilot namespace left untouched; review partial setup manually.")
    for cls in ("MoonfallCustomPlayerPawn", "MoonfallUnrealGameMode"):
        if not unreal.load_class(None, "/Script/MoonfallUnreal." + cls):
            raise RuntimeError("Compile native class first: " + cls)
    for stage in STAGES + (MAP_STAGE,):
        if not (SCRIPTS / stage).is_file():
            raise RuntimeError("Missing setup stage: " + stage)
    verify_inputs()
    answer = unreal.EditorDialog.show_message(
        "Create isolated Moonfall pilot?",
        "Create and save new prototype assets and a test map in the empty pilot namespace. "
        "These assets are not visually reviewed and must still pass native verification. "
        "Existing assets and campaign settings will not be changed. Continue?",
        unreal.AppMsgType.YES_NO, unreal.AppReturnType.NO)
    if answer != unreal.AppReturnType.YES:
        unreal.log("Pilot setup cancelled before asset creation.")
        return
    for stage in STAGES:
        unreal.log("Pilot setup: " + stage)
        runpy.run_path(str(SCRIPTS / stage), run_name="__main__")
        if saving.get_dirty_map_packages():
            raise RuntimeError("Unexpected dirty map; refusing to save.")
        packages = list(saving.get_dirty_content_packages())
        if any(not p.get_path_name().startswith(PILOT + "/") for p in packages):
            raise RuntimeError("Unexpected dirty package outside pilot; refusing to save.")
    # Save only newly created pilot packages, never global dirty packages.
    packages = list(saving.get_dirty_content_packages())
    if not packages or not saving.save_packages(packages, True):
        raise RuntimeError("Pilot package save failed; inspect partial assets.")
    if saving.get_dirty_map_packages() or saving.get_dirty_content_packages():
        raise RuntimeError("Dirty packages remain; refusing to create the test map.")
    runpy.run_path(str(SCRIPTS / MAP_STAGE), run_name="__main__")
    unreal.log("Pilot setup completed. Review the new assets and run Start-CustomPlayerPilot.ps1 "
               "for native gates and standalone play. No native success or visual quality claimed.")

if __name__ == "__main__":
    run()
