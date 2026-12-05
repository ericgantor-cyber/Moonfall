"""Create a separate, non-overwriting dragon hunt map inside Unreal Editor."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import create_northern_expanse_preview as builder

if __name__ == "__main__":
    builder.LEVEL_PATH = "/Game/NorthernExpanse/Maps/DragonHuntPreview"
    builder.ENABLE_DRAGON_LAIRS = True
    builder.main()
