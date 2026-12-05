"""Source-level integration checks for native inn hospitality (not gameplay tests)."""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "MoonfallUnreal/Source/MoonfallUnreal"
class InnkeeperIntegration(unittest.TestCase):
    def test_role_and_bounded_pulse(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        self.assertIn('SocialRole==FName(TEXT("Innkeeper"))', npc)
        self.assertIn("LivingIntent=InnActivity", npc)
        self.assertIn("bRoutineHome=true", npc)
        self.assertIn("if(bInnkeeper||bGuide", npc)
        self.assertIn("PrimaryActorTick.bCanEverTick = false", npc)
        self.assertIn("if(IsProtectedResident())return 0.f", npc)

    def test_transaction_order_and_confirmation(self):
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        service = hero.split("bool AMoonfallHeroPawn::ChooseInnService(int32 Choice)",1)[1].split("bool AMoonfallHeroPawn::CanOpenCoinMerchant()",1)[0]
        for guard in ("HasAuthority()", "CanHeroInteract(this)", "IsRecentlyInCombatForAmbientAI()", "bWorldProgressSaveInProgress", "Candidate.Debit(Price(Choice))", "InnConfirmWallet!=WalletCopper", "InnConfirmResident!=Resident->ResidentId", "FPlatformTime::Seconds()<InnConfirmAfter"):
            self.assertIn(guard, service)
        self.assertLess(service.index("if(!SaveWorldProgress()){WalletCopper=Before;"), service.index("Health=NewHealth;Mana=NewMana;Stamina=NewStamina;"))
        self.assertIn("if(CanOpenInnServices())return 5;", hero)
        self.assertIn("void AMoonfallHeroPawn::CloseResidentContext() {\n ClearInnConfirmation();", hero)
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text()
        self.assertIn("Names[3]=Hero->GetInnServiceLabel(3)", hud)
        self.assertIn("Names[4]=Hero->GetInnServiceLabel(4)", hud)

if __name__ == "__main__":
    unittest.main()
