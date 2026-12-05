"""Source/geometry checks, not Unreal gameplay validation."""
import ast
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ARENA = ROOT / "MoonfallUnreal/Source/MoonfallUnreal/MoonfallArena.cpp"
PREVIEW = ROOT / "MoonfallUnreal/Tools/shiverwake_inn_editor.py"
CREATE = ROOT / "MoonfallUnreal/Tools/create_northern_expanse_preview.py"
UPDATE = ROOT / "MoonfallUnreal/Tools/add_shiverwake_inns_to_existing_preview.py"

class InnNetwork(unittest.TestCase):
    def test_exact_mainland_count_and_road_bounds(self):
        source = ARENA.read_text(encoding="utf-8")
        catalog = source.split("static const FInnSite Inns[]={", 1)[1].split("};", 1)[0]
        rows = re.findall(r'\{(\d),(\d),TEXT\("(inn_[a-z_]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),(\d+)\}', catalog)
        self.assertEqual(len(rows), 11)
        counts = [0, 0, 1, 0, 0, 0] # Existing Pip at X=-850.
        self.assertIn('TEXT("Pip Hearthfoot"), 4, TEXT("Wanderers"), TEXT("Innkeeper")', source)
        for zone, slot, *_ in rows:
            zone, slot = int(zone), int(slot)
            counts[zone] += 1
            self.assertIn(slot, (0, 1))
            x = (zone*5+2-14.5)*1350 + slot*1350
            self.assertEqual(int((x+20250)//6750), zone)
            self.assertTrue(-2950 <= (-2100 if slot == 0 else -2300) <= -2050)
        self.assertEqual(counts, [2]*6)
        for index in (2, 3, 4, 5):
            self.assertEqual(len({r[index] for r in rows}), 11)
        self.assertIn('Keeper->SocialRole=FName(TEXT("Innkeeper"));', source)
        self.assertLess(source.index('Keeper->SocialRole='), source.index('Keeper->FinishSpawning(Pose)'))
        self.assertIn('Shelter->SetCollisionEnabled(ECollisionEnabled::NoCollision)', source)

    def test_two_island_inns_on_pad(self):
        source = PREVIEW.read_text(encoding="utf-8")
        tree = ast.parse(source)
        assignment = next(n for n in tree.body if isinstance(n, ast.Assign)
                          and any(isinstance(t, ast.Name) and t.id == "SHIVERWAKE_INNS" for t in n.targets))
        sites = ast.literal_eval(assignment.value)
        self.assertEqual(len(sites), 2)
        self.assertEqual(len({s[0] for s in sites}), 2)
        for _, _, _, (x, y, z) in sites:
            self.assertLessEqual(abs(x), 1200)
            self.assertLessEqual(abs(y), 1200)
            self.assertEqual(z, 60)
            for px, py in ((0,-1200),(650,-1200),(675,-850),(225,-850)):
                self.assertGreater((x-px)**2+(y-py)**2, 440**2)
        self.assertIn('keeper.set_editor_property("social_role", unreal.Name("Innkeeper"))', source)

    def test_one_named_cook_per_inn(self):
        source = ARENA.read_text(encoding="utf-8")
        names = source.split("static const TCHAR* CookNames[]={",1)[1].split("};",1)[0]
        self.assertEqual(len(set(re.findall(r'TEXT\("([^"]+)"\)', names))), 11)
        self.assertIn('SpawnInnCook(TEXT("PipHearthfoot"),TEXT("Elsie Hearth")', source)
        self.assertIn('SpawnInnCook(Inn.Id,CookName', source)
        self.assertIn('Cook->SocialRole=FName(TEXT("Cook"));', source)
        self.assertIn('InnId+TEXT("_cook")', source)
        island = PREVIEW.read_text(encoding="utf-8")
        self.assertIn('cook_id = inn_id + "_cook"', island)
        self.assertIn('cook.set_editor_property("social_role", unreal.Name("Cook"))', island)
        self.assertIn("Duplicate cook:", island)

    def test_existing_map_installer_safety(self):
        source = PREVIEW.read_text(encoding="utf-8")
        self.assertIn('world.get_path_name().split(".")[0] != LEVEL_PATH', source)
        self.assertIn("MoonfallNorthPreviewGameMode", source)
        self.assertIn("Duplicate resident:", source)
        self.assertIn("Customized innkeeper preserved:", source)
        self.assertIn("for actor in reversed(created):", source)
        self.assertIn("actors.destroy_actor(actor)", source)
        self.assertIn("install_shiverwake_inns(actor_subsystem, npc_class)", CREATE.read_text())
        self.assertIn("install_shiverwake_inns(actors, npc)", UPDATE.read_text())
        self.assertIn("prop.set_actor_enable_collision(False)", source)

if __name__ == "__main__":
    unittest.main()
