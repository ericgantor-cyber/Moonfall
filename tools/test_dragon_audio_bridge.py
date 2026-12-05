"""Source-level dragon audio integration contracts; no engine dependency."""
from pathlib import Path
import unittest
import re

SRC = Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal"

class DragonAudioBridgeTests(unittest.TestCase):
    def test_optional_shared_audio_dependency(self):
        bridge = (SRC / "MoonfallDragonAudioBridge.h").read_text()
        self.assertIn('#if __has_include("MoonfallSfxSubsystem.h")', bridge)
        self.assertIn("Audio->EmitDragonEvent(Dragon,Cue)", bridge)
        self.assertIn("(void)Dragon;", bridge)
        self.assertIn("!IsInGameThread()", bridge)

    def test_all_profiles_have_valid_audio_families(self):
        bridge = (SRC / "MoonfallDragonAudioBridge.h").read_text()
        profiles = (SRC / "MoonfallDragonProfiles.h").read_text()
        values = re.search(r"Families\[\]=\{([^}]+)\}",bridge)
        self.assertIsNotNone(values)
        families = [int(x) for x in values.group(1).split(",")]
        species = re.search(r"enum class EDragon \{([^}]+)\}",profiles)
        self.assertEqual(len(families),len(species.group(1).split(","))-1)
        self.assertEqual(set(families),set(range(8)))
        self.assertIn("Population>=0?Population:Profile",bridge)
        self.assertIn("Audio->EmitDragonVariantEvent",bridge)

    def test_committed_event_hooks(self):
        source = (SRC / "MoonfallEnemy.cpp").read_text()
        for cue in ("DragonTakeoff", "DragonLand", "DragonWingbeat", "DragonRoar",
                    "DragonBreath", "DragonBite", "DragonFeed", "DragonDefeat"):
            self.assertIn('MoonfallDragonAudio::Emit(this,FName(TEXT("' + cue + '")),DragonProfileId,DragonPopulationId)', source)
        self.assertIn("if(Mode!=PreviousAudioMode)", source)
        self.assertIn("Mode==EFlightMode::Grounded&&PreviousAudioMode==EFlightMode::Landing", source)
        self.assertIn('DragonBreathPulses=Pattern.Pulses;\n    MoonfallDragonAudio::Emit', source)
        self.assertIn('if(bConsumed&&Health>0.f)', source)
        self.assertIn('MoonfallDragonAudio::Emit(this,FName(TEXT("DragonRoar")),DragonProfileId,DragonPopulationId);\n    OnDragonAttackTelegraphed', source)
        self.assertNotIn("SetTimer", (SRC / "MoonfallDragonAudioBridge.h").read_text())

if __name__ == "__main__":
    unittest.main()
