"""Read-only preflight for reviewed ArcaneSheepChef FBX imports."""
from pathlib import Path
import unreal

ROOT = "/Game/MoonfallProduction/Rigs/ArcaneSheepChef"
CLIPS = ("Idle","Walk","Stir","Chop","Infuse","Serve","Bow","Greet","Celebrate","Dismiss")

def run():
    if not (Path(unreal.Paths.project_dir()) / "MoonfallUnreal.uproject").is_file():
        raise RuntimeError("Open MoonfallUnreal.")
    lib = unreal.EditorAssetLibrary
    def load(name):
        path = ROOT + "/" + name
        return lib.load_asset(path) if lib.does_asset_exist(path) else None
    mesh = load("SK_MF_ArcaneSheepChef")
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise RuntimeError("Missing ArcaneSheepChef skeletal mesh.")
    skeleton = mesh.get_editor_property("skeleton")
    if skeleton is None:
        raise RuntimeError("Missing chef skeleton.")
    errors = []
    for clip in CLIPS:
        asset = load("A_MF_ArcaneSheepChef_" + clip)
        if not isinstance(asset, unreal.AnimSequence):
            errors.append(clip + ": missing animation sequence")
        elif asset.get_editor_property("skeleton") != skeleton:
            errors.append(clip + ": skeleton mismatch")
        elif asset.get_editor_property("enable_root_motion"):
            errors.append(clip + ": root motion must remain disabled")
    for error in errors:
        unreal.log_error(error)
    if errors:
        raise RuntimeError("Chef preflight failed; no assets changed.")
    unreal.log("Chef package links and root-motion flags passed; review playback and appearance separately.")

if __name__ == "__main__":
    run()
