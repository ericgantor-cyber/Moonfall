"""Source regressions for solo gameplay and legacy companion equipment recovery.

Native runtime save/load and inventory tests remain required.
"""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
UE = ROOT / "MoonfallUnreal" / "Source" / "MoonfallUnreal"
GODOT = ROOT / "godot-v38" / "scripts"


class SoloCompanionRemovalTests(unittest.TestCase):
    def test_unreal_no_recruitment_or_attachment(self):
        mode = (UE / "MoonfallUnrealGameMode.cpp").read_text()
        recruit = mode.split("bool AMoonfallUnrealGameMode::RecruitLocalCompanion(", 1)[1].split("\n}", 1)[0]
        attach = mode.split("void AMoonfallUnrealGameMode::AttachCompanionParty(", 1)[1].split("\n}", 1)[0]
        self.assertIn("return false;", recruit)
        self.assertNotIn("AttachCompanionParty(", recruit)
        self.assertNotIn("LocalCompanion=Resident", attach)
        self.assertNotIn("SetTimer(", attach)

    def test_legacy_gear_recovery_preserves_owned_copies_and_ids(self):
        hero = (UE / "MoonfallHeroPawn.cpp").read_text()
        self.assertNotIn("CompanionParty=Save->Version>=16", hero)
        self.assertIn("CompanionParty=FMoonfallCompanionPartyRecord{};", hero)
        recovery = hero.split("bool bRecoveredLegacyGear=false;", 1)[1].split("CachedRuneRevision=0;", 1)[0]
        self.assertIn("if(!bUseVault&&InventoryItemCodes.Num()>=10000)continue;", recovery)
        self.assertIn("if(NewId<=0)continue;", recovery)
        self.assertIn("VaultItemCodes.Add(Code);VaultInstanceIds.Add(NewId);", recovery)
        self.assertIn("InventoryItemCodes.Add(Code);BagInstanceIds.Add(NewId);", recovery)
        self.assertLess(recovery.index("AllocateInventoryInstanceId()"), recovery.index("Record->Set(Slot,0);"))
        self.assertLess(recovery.index("BagInstanceIds.Add(NewId);"), recovery.index("Record->Set(Slot,0);"))
        self.assertIn("Save->CompanionGear = CompanionGear;", hero)
        self.assertIn("RuneLedger.NextId=static_cast<uint64_t>(NextInventoryInstanceId);", recovery)

    def test_godot_no_companion_target_or_spawn(self):
        follower = (GODOT / "native_v38_4.gd").read_text()
        combat = (GODOT / "native_v38_5.gd").read_text()
        base = (GODOT / "native_v11.gd").read_text()
        self.assertNotIn("realm_follower = Node3D.new()", follower)
        self.assertNotIn("_defeat_beast(", combat)
        self.assertNotIn("KEY_T:_tame()", base)
        self.assertNotIn('var pet:Variant=data.get("companion",{})', base)
        self.assertNotIn("Your companion intercepted the hit!", base)


if __name__ == "__main__":
    unittest.main()
