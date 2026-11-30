"""Explicitly import the verified prototype locomotion clips in UE5.4.
Import the pilot body first. No existing package is replaced or saved.
"""
import hashlib
import json
import math
import runpy
from pathlib import Path
import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
DIR = PROJECT / "Saved/CustomPlayerArt"
PILOT = "/Game/MoonfallProduction/CustomPlayerPilot"
BODY_NAME = "SK_MF_CustomPlayerPhysiquePilot"
DEST = PILOT + "/Locomotion"
CLIPS = {"Idle": 48, "Walk": 24, "Run": 18, "Fall": 24, "Swim": 30}

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def run():
    if not (PROJECT / "MoonfallUnreal.uproject").is_file():
        raise RuntimeError("Open the Moonfall Unreal project first.")
    source = PROJECT / "Art/Production/Rigs" / (BODY_NAME + ".gltf")
    body_fbx = DIR / (BODY_NAME + ".fbx")
    body_report = json.loads((DIR / "roundtrip-report.json").read_text(encoding="utf-8"))
    anim_report = json.loads((DIR / "locomotion-report.json").read_text(encoding="utf-8"))
    if (body_report.get("status") != "passed" or anim_report.get("status") != "passed"
            or body_report.get("source_sha256") != digest(source)
            or body_report.get("fbx_sha256") != digest(body_fbx)
            or anim_report.get("body_sha256") != body_report.get("fbx_sha256")):
        raise RuntimeError("Locomotion evidence does not match the verified pilot body.")
    clips = anim_report.get("clips", {})
    if set(clips) != set(CLIPS):
        raise RuntimeError("Expected all five verified locomotion clips.")
    require_animated_body = runpy.run_path(str(PROJECT / "Content/Python/custom_player_animation_evidence.py"))["require_animated_body"]
    inputs = {}
    for label, frames in CLIPS.items():
        name = "AN_MF_CustomPlayer_" + label
        path = DIR / (name + ".fbx")
        if (path.resolve().parent != DIR.resolve() or clips[label].get("frames") != frames
                or clips[label].get("sha256") != digest(path)):
            raise RuntimeError("Invalid or stale animation artifact: " + label)
        require_animated_body(clips[label], label)
        inputs[name] = (path, frames)
    body = unreal.EditorAssetLibrary.load_asset(PILOT + "/" + BODY_NAME)
    if not isinstance(body, unreal.SkeletalMesh):
        raise RuntimeError("Import and review the custom body first.")
    skeleton = body.get_editor_property("skeleton")
    if not isinstance(skeleton, unreal.Skeleton) or not skeleton.get_path_name().startswith(PILOT + "/"):
        raise RuntimeError("Pilot must use its own isolated skeleton.")
    if unreal.EditorAssetLibrary.does_directory_exist(DEST):
        if unreal.EditorAssetLibrary.list_assets(DEST, recursive=True, include_folder=False):
            raise RuntimeError("Locomotion destination is not empty; existing packages left untouched.")
    # All artifacts and destination are checked before starting any import.
    for name, (path, frames) in inputs.items():
        task = unreal.AssetImportTask()
        for key, value in (("filename", str(path)), ("destination_path", DEST),
                           ("destination_name", name), ("automated", True),
                           ("replace_existing", False), ("save", False)):
            task.set_editor_property(key, value)
        options = unreal.FbxImportUI()
        for key, value in (("automated_import_should_detect_type", False),
                           ("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION),
                           ("import_as_skeletal", True), ("import_mesh", False),
                           ("import_animations", True), ("import_materials", False),
                           ("import_textures", False), ("skeleton", skeleton)):
            options.set_editor_property(key, value)
        data = options.get_editor_property("anim_sequence_import_data")
        data.set_editor_property("use_default_sample_rate", False)
        data.set_editor_property("custom_sample_rate", 24)
        task.set_editor_property("options", options)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        imported = task.get_editor_property("imported_object_paths")
        sequence = unreal.EditorAssetLibrary.load_asset(DEST + "/" + name)
        if not imported or not isinstance(sequence, unreal.AnimSequence):
            raise RuntimeError("Animation import not verified: " + name)
        if sequence.get_editor_property("skeleton") != skeleton:
            raise RuntimeError("Animation bound to an unexpected skeleton: " + name)
        length = sequence.get_play_length()
        if not math.isfinite(length) or abs(length - frames/24.0) > 1.0/24.0:
            raise RuntimeError("Unexpected animation duration: " + name)
    unreal.log("Five prototype locomotion sequences imported on the isolated pilot skeleton. Review and save manually; no gameplay assignment or cooking performed.")

if __name__ == "__main__":
    run()
