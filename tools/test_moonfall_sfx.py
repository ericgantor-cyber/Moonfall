"""Source contracts for shared audio. Does not replace native UE playback tests."""
import ast
import re
import unittest
from pathlib import Path
from generate_moonfall_sfx import PROFILES, RATE, render

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "MoonfallUnreal/Source/MoonfallUnreal"

class SfxTests(unittest.TestCase):
    def test_bank_matches_generator_and_importer(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        bank = source.split("const TCHAR* const CueNames[]={",1)[1].split("};",1)[0]
        self.assertEqual(set(re.findall(r'TEXT\("([^"]+)"\)',bank)), set(PROFILES))
        importer = ast.parse((ROOT / "MoonfallUnreal/Content/Python/import_moonfall_sfx.py").read_text())
        names = next(ast.literal_eval(node.value) for node in importer.body if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=="names" for t in node.targets))
        self.assertEqual(set(names),set(PROFILES))
        for name,profile in PROFILES.items():
            data = render(name,profile)
            self.assertEqual(len(data),2*int(RATE*profile[0]))
            self.assertEqual(data,render(name,profile))
            self.assertTrue(any(data))
    def test_budget_and_commit_hooks(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        for anchor in ("MaxStartsPerWindow=16","WindowCount>=MaxStartsPerWindow","CueInterval=.075","NM_DedicatedServer","SfxVolume<=0.f","Position.ContainsNaN()","IsLocallyControlled()"):
            self.assertIn(anchor,source)
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        self.assertIn('Stamina = FMath::Clamp(Stamina - Cost, 0.f, MaxStamina);\n UMoonfallSfxSubsystem::Emit',hero)
        self.assertIn('Mana -= Costs[School] * Multiplier;\n UMoonfallSfxSubsystem::Emit',hero)
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        self.assertIn('if (ActualDamage <= 0.f) return;\n  if(!bPeriodicDamageHit)UMoonfallSfxSubsystem::Emit',enemy)
        self.assertNotIn("bReduceMotion",source)

if __name__ == "__main__":
    unittest.main()
