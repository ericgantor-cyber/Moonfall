"""Verify that the live UE5 inventory HUD uses the tested forge preview safely."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal"

class ForgeHUDPreview(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        cls.hero = (ROOT / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        cls.policy = (ROOT / "MoonfallForgeForecast.h").read_text(encoding="utf-8")

    def test_forecast_uses_selected_item_and_current_salvage(self):
        self.assertIn('#include "MoonfallForgeForecast.h"', self.hud)
        selected = self.hud.split("const int32 SelectedCode = Hero->InventoryItemCodes[Selected];", 1)[1]
        preview = selected.split("// Read-only five-tier projection",1)[1].split("const int32 ReforgeCost",1)[0]
        for item in ("if (PanelHeight >= 500.f)", "MoonfallForgeForecast::Preview(SelectedCode, Hero->Salvage, 5)",
                     "Plan.FinalTier", "Plan.TotalCost", "Plan.Upgrades", "Plan.NextTierCost"):
            self.assertIn(item, preview)
        self.assertNotIn("Salvage -=", preview)
        self.assertNotIn("InventoryItemCodes[", preview)
        self.assertNotIn("UpgradeSelectedInventoryItem(", preview)
        self.assertNotIn("SpawnActor", preview)

    def test_forecast_matches_actual_single_upgrade_cost(self):
        self.assertIn("const int Cost(int Tier, int Rarity)", self.policy.replace("constexpr int Cost(int Tier, int Rarity)", "const int Cost(int Tier, int Rarity)"))
        self.assertIn("4 + Tier * 2 + Rarity * 3", self.policy)
        self.assertIn("const int32 Cost = MoonfallForgeForecast::Cost(Tier, Rarity);", self.hero)
        self.assertIn("ForgeFiveSelectedInventoryItem", self.hero)

    def test_batch_keeps_original_physical_item(self):
        batch = self.hero.split("int32 AMoonfallHeroPawn::ForgeInventoryItemLevels(", 1)[1].split("\n}\n", 1)[0]
        capture = batch.index("const int64 InitialInstanceId = GetBagItemInstanceId(InventoryIndex);")
        loop = batch.index("for (int32 Step = 0; Step < Limit; ++Step)")
        self.assertLess(capture, loop)
        self.assertIn("InitialInstanceId <= 0", batch[:loop])
        self.assertIn("!HasAuthority()", batch[:loop])
        self.assertIn("!bWorldProgressInitialized", batch[:loop])
        for identity in ("ForgeWorld=GetWorld()", "ForgeController=GetController()", "ForgeEpoch=CombatLifecycleEpoch"):
            self.assertIn(identity, batch[:loop])
        body = batch[loop:]
        for guard in ("GetBagItemInstanceId(InventoryIndex) != InitialInstanceId",
                      "InventoryItemCodes[InventoryIndex] != InitialCode + Upgraded",
                      "bMerchantSaleInProgress", "!ForgeWorld.IsValid()", "GetWorld()!=ForgeWorld.Get()",
                      "GetController()!=ForgeController.Get()", "bHadController&&!ForgeController.IsValid()",
                      "CombatLifecycleEpoch!=ForgeEpoch", "!HasAuthority()", "!bWorldProgressInitialized",
                      "bWorldProgressSaveInProgress"):
            self.assertLess(body.index(guard), body.index("if (!UpgradeInventoryItem(InventoryIndex))"))

    def test_respects_small_screens_and_keeps_existing_details(self):
        for item in ("Top + PanelHeight - 230.f", "Top + PanelHeight - 207.f",
                     "Top + PanelHeight - 182.f", "Top + PanelHeight - 156.f"):
            self.assertIn(item, self.hud)
        self.assertIn("GetProjectedSetPieceCount", self.hud)
        self.assertNotIn("GetAttackWarningRemaining", self.hud)

if __name__ == "__main__":
    unittest.main()
