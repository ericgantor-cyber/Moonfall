"""UE5 editor-only preflight for manually imported Warden source art.

No asset creation, import, modification, deletion, saving, or gameplay binding.
The specified package names are an authoring convention, not existing assets.
"""
from pathlib import Path
import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
ROOT = "/Game/MoonfallProduction/Rigs"
VARIANTS = ("FirstlightWarden_ExpandedMotion", "AshenWarden", "FrostboundWarden")
CLIPS = ("Idle", "Walk", "Attack", "Guard", "HitReact", "Run",
         "HeavyAttack", "Stagger", "Defeat")

def validate(load, mesh_type, anim_type):
    """Collect errors without changing imported assets or their skeletons."""
    errors = []
    for variant in VARIANTS:
        folder = ROOT + "/" + variant
        mesh_path = folder + "/SK_MF_" + variant
        mesh = load(mesh_path)
        if not isinstance(mesh, mesh_type):
            errors.append("Missing or incorrect skeletal mesh: " + mesh_path)
            continue
        skeleton = mesh.get_editor_property("skeleton")
        if skeleton is None:
            errors.append("No skeletal mesh skeleton: " + mesh_path)
            continue
        for clip in CLIPS:
            path = folder + "/A_MF_" + variant + "_" + clip
            sequence = load(path)
            if not isinstance(sequence, anim_type):
                errors.append("Missing or incorrect animation sequence: " + path)
                continue
            if sequence.get_editor_property("skeleton") != skeleton:
                errors.append("Animation skeleton mismatch: " + path)
            if sequence.get_editor_property("enable_root_motion"):
                errors.append("Root motion must remain disabled for cosmetic clips: " + path)
    return errors

def run():
    if not (PROJECT / "MoonfallUnreal.uproject").is_file():
        raise RuntimeError("Open MoonfallUnreal, not the comparison project.")
    lib = unreal.EditorAssetLibrary
    def load(path):
        return lib.load_asset(path) if lib.does_asset_exist(path) else None
    errors = validate(load, unreal.SkeletalMesh, unreal.AnimSequence)
    for error in errors:
        unreal.log_error(error)
    if errors:
        raise RuntimeError("Warden art preflight failed: {} issue(s). No assets changed.".format(len(errors)))
    unreal.log("Warden art package types, skeleton links and root-motion flags passed. Native animation, visual and gameplay review remain required.")

if __name__ == "__main__":
    run()
