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

    def test_two_or_three_maids_per_inn(self):
        source = ARENA.read_text(encoding="utf-8")
        names = source.split("static const TCHAR* MaidNames[][3]={",1)[1].split("};",1)[0]
        groups = re.findall(r'\{([^{}]+)\}', names)
        roster = [re.findall(r'TEXT\("([^"]+)"\)', group) for group in groups]
        self.assertEqual([len(group) for group in roster], [3,2,3,2,3,3,2,3,2,3,2])
        self.assertEqual(sum(map(len, roster)), 28)
        self.assertIn("MaidCount=Inn.Slot==0?3:2", source)
        self.assertIn('Maid->SocialRole=FName(TEXT("Maid"));', source)
        self.assertIn("DontSpawnIfColliding", source)
        central = source.split("CrossroadsMaidNames[]={",1)[1].split("};",1)[0]
        self.assertEqual(len(re.findall(r'TEXT\("([^"]+)"\)', central)), 3)
        island = PREVIEW.read_text(encoding="utf-8")
        self.assertIn("Duplicate maid:", island)
        self.assertIn("Customized maid preserved:", island)
        self.assertIn('maid.set_editor_property("social_role", unreal.Name("Maid"))', island)
        tree = ast.parse(island)
        assignment = next(node for node in ast.walk(tree) if isinstance(node, ast.Assign)
                          and any(isinstance(t, ast.Name) and t.id == "maid_names" for t in node.targets))
        island_roster = ast.literal_eval(assignment.value)
        self.assertEqual([len(group) for group in island_roster.values()], [3,3])
        all_names = [name for group in roster for name in group] + re.findall(r'TEXT\("([^"]+)"\)', central) + [name for group in island_roster.values() for name in group]
        self.assertEqual(len(all_names), 37)
        self.assertEqual(len(set(all_names)), 37)

    def test_named_guest_roster(self):
        source = ARENA.read_text(encoding="utf-8")
        names = source.split("static const TCHAR* GuestNames[][3]={",1)[1].split("};",1)[0]
        groups = re.findall(r'\{([^{}]+)\}', names)
        roster = [re.findall(r'TEXT\("([^"]+)"\)', group) for group in groups]
        self.assertEqual([len(group) for group in roster], [3,2,3,2,3,3,2,3,2,3,2])
        central = source.split("CrossroadsGuestNames[]={",1)[1].split("};",1)[0]
        all_names = [name for group in roster for name in group] + re.findall(r'TEXT\("([^"]+)"\)', central)
        self.assertEqual(len(all_names), 31)
        self.assertIn('Guest->SocialRole=FName(TEXT("Guest"));', source)
        island = PREVIEW.read_text(encoding="utf-8")
        tree = ast.parse(island)
        assignment = next(node for node in ast.walk(tree) if isinstance(node, ast.Assign)
                          and any(isinstance(t, ast.Name) and t.id == "guest_names" for t in node.targets))
        all_names += [name for group in ast.literal_eval(assignment.value).values() for name in group]
        self.assertEqual(len(all_names), 37)
        self.assertEqual(len(set(all_names)), 37)
        self.assertIn("Duplicate guest:", island)
        self.assertIn('guest.set_editor_property("social_role", unreal.Name("Guest"))', island)

    def test_private_guest_wardrobe_profiles(self):
        source = ARENA.read_text(encoding="utf-8")
        guest = source.split("const auto SpawnInnGuest=",1)[1].split("static const TCHAR* CrossroadsGuestNames",1)[0]
        profiles = guest.split("static const FName PrivateWardrobeGuests[]={",1)[1].split("};",1)[0]
        ids = re.findall(r'FName\(TEXT\("([^"]+)"\)\)', profiles)
        self.assertEqual(len(ids), 6)
        self.assertEqual(len(set(ids)), 6)
        self.assertTrue(all("_guest_" in value for value in ids))
        self.assertIn('Guest->PrivateGuestWardrobeProfile=FName(TEXT("AdultPrivateTopless"))', guest)
        self.assertLess(guest.index("Guest->PrivateGuestWardrobeProfile="), guest.index("Guest->FinishSpawning(Pose)"))
        self.assertNotIn("SetSkeletalMesh", guest)
        self.assertNotIn("SetVisibility", guest)
        header = ARENA.with_name("MoonfallWorldNPC.h").read_text(encoding="utf-8")
        self.assertIn("FName PrivateGuestWardrobeProfile=NAME_None;", header)
        self.assertIn("FName CommonRoomGuestWardrobeProfile=NAME_None;", header)
        self.assertIn('Guest->CommonRoomGuestWardrobeProfile=FName(TEXT("AdultCommonRoomTopless"))', guest)
        self.assertLess(guest.index("Guest->CommonRoomGuestWardrobeProfile="), guest.index("Guest->FinishSpawning(Pose)"))


    def test_lodging_apron_connects_to_road_and_clears_shrine(self):
        source = ARENA.read_text(encoding="utf-8")
        self.assertIn('TEXT("RegionalInnLodgingFloors")', source)
        self.assertIn("LodgingFloor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics)", source)
        self.assertIn("FVector(Local.X,-1930.f,-20.f),FVector(10.8f,4.f,.4f)", source)
        self.assertIn("FVector(0.f,110.f,0.f)", source)
        # Cube dimensions are 100cm. Road and apron tops are both Z=0.
        north_edge, south_edge = -1930+200, -1930-200
        self.assertEqual(-2050-south_edge, 80)
        self.assertLess(north_edge, -1500-200)
        for inn_y,offsets,bed_y in ((-2100,((-440,0),(440,0),(0,110)),100),
                                    (-2300,((-440,0),(440,0)),320)):
            for x,y in offsets:
                self.assertLessEqual(abs(x)+45,540)
                self.assertGreaterEqual(inn_y+y+bed_y-80,south_edge)
                self.assertLessEqual(inn_y+y+bed_y+80,north_edge)

    def test_crossroads_inn_furniture_preserves_main_route(self):
        source = ARENA.read_text(encoding="utf-8")
        furniture = source.split('TEXT("CrossroadsInnFurniture")',1)[1].split("// Eleven new mainland hospitality stops",1)[0]
        for token in ("PipFurniture->SetCollisionEnabled(ECollisionEnabled::NoCollision)", "PipFurniture->SetCanEverAffectNavigation(false)", 'TEXT("CrossroadsInnSign")', "for(float X:{-1050.f,-650.f})", "for(float Y:{-1100.f,-700.f,-300.f})"):
            self.assertIn(token, furniture)
        # Check the largest furniture footprints against the arena boundary
        # and 400cm-wide central passage, without needing native UE.
        footprints = [(-1290,40),(-1050,65),(-650,65),(-1120,65),(-1350,45)]
        for center, half_width in footprints:
            self.assertGreaterEqual(center-half_width,-1450)
            self.assertLess(center+half_width,-200)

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
