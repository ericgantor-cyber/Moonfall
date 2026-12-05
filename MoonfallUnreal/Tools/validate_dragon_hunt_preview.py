"""Read-only editor validation for the separate dragon hunt preview."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import validate_northern_expanse_preview as validator

if __name__ == "__main__":
    validator.MAP = "/Game/NorthernExpanse/Maps/DragonHuntPreview"
    validator.EXPECT_DRAGON_LAIRS = True
    validator.main()
