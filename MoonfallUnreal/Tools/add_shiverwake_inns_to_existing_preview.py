"""Run in UE5 Editor with the Northern Expanse preview already open."""
import sys
from pathlib import Path
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from shiverwake_inn_editor import install_shiverwake_inns

def main():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    npc = getattr(unreal, "MoonfallWorldNPC", None)
    if level is None:
        raise RuntimeError("Level editor subsystem unavailable")
    count = install_shiverwake_inns(actors, npc)
    if count and not level.save_current_level():
        raise RuntimeError("Could not save the updated preview; inspect unsaved changes")
    unreal.log("Shiverwake inn installation: %d new actors" % count)

if __name__ == "__main__":
    main()
