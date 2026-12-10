#!/usr/bin/env python3
"""Fast source-contract checks; not a substitute for compiling Unreal."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal"

class MoonfallIntegrationChecks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hero_h = (ROOT / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
        cls.hero_cpp = (ROOT / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        cls.enemy_h = (ROOT / "MoonfallEnemy.h").read_text(encoding="utf-8")
        cls.enemy_cpp = (ROOT / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        cls.hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")

    def test_bag_upgrade_confirmation_binds_reviewed_wallet_and_capacity(self):
        hero = self.hero_cpp
        guard = hero.split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()", 1)[1].split("\n}", 1)[0]
        buy = hero.split("bool AMoonfallHeroPawn::ConfirmBagUpgrade()", 1)[1].split("\n}", 1)[0]
        clear = hero.split("void AMoonfallHeroPawn::ClearMerchantConfirmation()", 1)[1].split("\n}", 1)[0]
        self.assertIn("PendingBagUpgradeCapacity!=BagCapacity", guard)
        self.assertIn("PendingBagUpgradeWallet!=WalletCopper", guard)
        self.assertIn("bResidentVaultMenu", guard)
        self.assertIn("Resident->CanHeroInteract(this)", guard)
        self.assertIn("PendingBagUpgradeWallet=WalletCopper;", buy)
        self.assertIn("PendingBagUpgradeWallet=-1;", clear)
        self.assertLess(buy.index("IsBagUpgradeConfirmationCurrent()"), buy.index("BagCapacity+=MoonfallMoney::BagStep"))
        self.assertLess(buy.index("BagUpgradeConfirmAfter"), buy.index("BagCapacity+=MoonfallMoney::BagStep"))
        self.assertIn("if(!bSaved){BagCapacity=PreviousCapacity;WalletCopper=PreviousWallet;}", buy)
        self.assertIn("if(PendingBagUpgradeCapacity!=0&&!IsBagUpgradeConfirmationCurrent())", hero)

    def test_vault_transfer_ownership_and_rollback(self):
        guard=self.hero_cpp.split("bool AMoonfallHeroPawn::CanTransferVaultItem()",1)[1].split("\n}",1)[0]
        for required in ("HasBagRoom()", "VaultHasRoom", "CanRemoveFullCopy", "IsRecentlyInCombatForAmbientAI()"):
            self.assertIn(required,guard)
        transfer=self.hero_cpp.split("bool AMoonfallHeroPawn::ChooseVaultAction(",1)[1].split("\n}",1)[0]
        self.assertLess(transfer.index("IsVaultConfirmationCurrent()"),transfer.index("Destination.Add(Code)"))
        self.assertLess(transfer.index("VaultConfirmAfter"),transfer.index("Destination.Add(Code)"))
        self.assertIn("Destination.RemoveAt(Added);Source.Insert(Code,Index);",transfer)
        self.assertIn("Resident->CanHeroInteract(this)",guard)
        self.assertIn("bPendingVaultWithdraw=bVaultWithdraw;",transfer)
        confirmation=self.hero_cpp.split("bool AMoonfallHeroPawn::IsVaultConfirmationCurrent()",1)[1].split("\n}",1)[0]
        self.assertIn("bPendingVaultWithdraw==bVaultWithdraw",confirmation)
        self.assertIn("GetVaultTransferStatusText()",transfer)
        self.assertIn("Hero->GetVaultTransferStatusText()",self.hud)
        self.assertIn("Save->VaultItemCodes=VaultItemCodes;",self.hero_cpp)
        self.assertIn("VaultItemCodes=Save->VaultItemCodes;",self.hero_cpp)
        self.assertIn("Save->VaultItemCodes.Num()>MoonfallMoney::VaultMax",self.hero_cpp)
        self.assertIn('TEXT("Storage vault")',self.hud)
        self.assertIn("if(bResidentVaultMenu)return 7;",self.hero_cpp)
        self.assertIn('TEXT("Previous 25 items")',self.hud)
        self.assertIn('TEXT("Next 25 items")',self.hud)
        page=transfer.split("if(Choice==5||Choice==6)",1)[1].split("return true;",1)[0]
        self.assertLess(page.index("ClearMerchantConfirmation();"),page.index("VaultPageSelection("))

    def test_merchant_sale_page_navigation_clears_pending_trade(self):
        hero = self.hero_cpp
        rows = hero.split("int32 AMoonfallHeroPawn::GetResidentContextRowCount()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if(bResidentVaultMenu)return 7;", rows)
        self.assertIn("if(bResidentMerchantMenu)return MerchantTradeMode==0?9:7;", rows)
        body = hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(", 1)[1]
        page = body.split("if(Choice==7||Choice==8)", 1)[1].split("return true;", 1)[0]
        self.assertIn("if(MerchantTradeMode!=0)return false;", page)
        self.assertLess(page.index("ClearMerchantConfirmation();"), page.index("VaultPageSelection("))
        self.assertIn("SelectMerchantSaleItem(0);", page)
        self.assertIn('TEXT("Previous 25 bag items")', self.hud)
        self.assertIn('TEXT("Next 25 bag items")', self.hud)

    def test_merchant_transactions_require_live_confirm_and_atomic_save(self):
        sell = self.hero_cpp.split("bool AMoonfallHeroPawn::SellMerchantItem()",1)[1].split("\n}",1)[0]
        buy = self.hero_cpp.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("\n}",1)[0]
        for body, mutation in ((sell,"InventoryItemCodes.RemoveAt(Index)"),(buy,"InventoryItemCodes.Add(Code)")):
            self.assertLess(body.index("IsMerchantConfirmationCurrent()"),body.index(mutation))
            self.assertLess(body.index("MerchantConfirmAfter"),body.index(mutation))
            self.assertLess(body.index("MerchantBuybackRecords."),body.index("SaveWorldProgress()"))
            self.assertIn("WalletCopper=PreviousWallet;",body)
            self.assertIn("PreviousHistory",body.split("if(!SaveWorldProgress())",1)[1])
        confirm=self.hero_cpp.split("bool AMoonfallHeroPawn::IsMerchantConfirmationCurrent()",1)[1].split("\n}",1)[0]
        self.assertIn("IsRecentlyInCombatForAmbientAI()",confirm)
        self.assertIn("MerchantConfirmLoadout!=GetEquipmentLoadoutFingerprint()",confirm)
        self.assertIn("Pending.Matches(Current)",confirm)
        self.assertIn("MerchantConfirmWallet!=WalletCopper",confirm)
        self.assertIn("MerchantConfirmResident!=Resident->ResidentId",confirm)
        self.assertIn("Resident->CanHeroInteract(this)",confirm)
        self.assertIn("HasBagRoom()&&Candidate.Debit(Current.Price)",confirm)
        self.assertIn("MerchantConfirmWallet=WalletCopper;MerchantConfirmResident=Resident->ResidentId;",self.hero_cpp)
        self.assertIn("if(bMerchantConfirmPending&&!IsMerchantConfirmationCurrent())",self.hero_cpp)
        self.assertIn("MerchantConfirmLoadout=GetEquipmentLoadoutFingerprint();",self.hero_cpp)
        self.assertIn("MerchantConfirmAfter=FPlatformTime::Seconds()+0.35;",self.hero_cpp)

    def test_quest_log_mouse_auto_tracking_reset_matches_button(self):
        log=self.hud.split("if(Hero->bQuestLogOpen) {",1)[1].split("// Wide illustrated Atlas",1)[0]
        self.assertIn("MoonfallQuestXP::Preview(Cost,Hero->Level,Hero->Experience,Hero->ExperienceToNextLevel)",log)
        self.assertIn('TEXT("MAX LEVEL")',log)
        self.assertIn('Reward.LevelsGained>0?TEXT(" | LEVEL UP")',log)
        self.assertIn("Cost,*RewardLabel",log)
        self.assertNotIn("MoonfallQuestXP::Reward(Cost,Hero->Level)",log)
        self.assertIn("LB/RB: page",log)
        for side, direction in (("Left", -1), ("Right", 1)):
            shoulder=self.hero_cpp.split("void AMoonfallHeroPawn::Controller"+side+"Shoulder()",1)[1].split("\n}",1)[0]
            self.assertIn("StepQuestLogPage("+str(direction)+"); return;",shoulder)
            self.assertLess(shoulder.index("StepQuestLogPage"),shoulder.index("Cast"+side+"()"))
        page=self.hero_cpp.split("void AMoonfallHeroPawn::StepQuestLogPage(int32 Direction)",1)[1].split("void AMoonfallHeroPawn::ToggleSelectedQuestTracking()",1)[0]
        self.assertIn("J::SelectPage(QuestLogSelection,J::PageRows(AtlasViewport.Height)",page)
        self.assertIn("if (ViewW<300 || ViewH<240) return;",page)
        self.assertIn("Health<=0.f",page)
        self.assertIn('TEXT("AUTO TRACK")',log)
        self.assertIn("J::HeaderButtons(Width)",log)
        self.assertIn("DrawHoverFrame(Left+Buttons.AutoX,Top+46.f,Buttons.Width,20.f)",log)
        self.assertIn("DrawHoverFrame(Left+Buttons.MapX,Top+46.f,Buttons.Width,20.f)",log)
        pointer=self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()",1)[1].split("const float SidebarWidth",1)[0]
        self.assertIn("if(bQuestLogOpen) {",pointer)
        self.assertIn("MoonfallQuestJournal::HeaderButtons(PanelW)",pointer)
        self.assertIn("if (QuestButtons.HitMap(MouseX-PanelL,MouseY-PanelT))",pointer)
        atlas=self.hud.split("// Atlas close remains independent",1)[1].split("const float AtlasSidebarWidth",1)[0]
        self.assertIn("MoonfallQuestJournal::HeaderButtons(Width)",atlas)
        self.assertIn('bCompactAtlasHeader?TEXT("QUESTS"):TEXT("QUESTS [L]")',atlas)
        self.assertIn("DrawHoverFrame(Left+QuestButtons.MapX,Top+46.f,QuestButtons.Width,20.f)",atlas)
        self.assertNotIn("if(Width>=480.f)",atlas)
        self.assertIn("QuestButtons.HitAuto(MouseX-PanelL,MouseY-PanelT)) { ResetQuestTracking(); return; }",pointer)
        self.assertLess(pointer.index("ResetQuestTracking(); return;"),pointer.index("MoonfallQuestJournal::HitRow"))
        self.assertIn("J::PageButtons(Width,Height)",log)
        self.assertIn("MoonfallQuestJournal::PageButtons(PanelW,PanelH)",pointer)
        self.assertIn("MoonfallQuestJournal::SelectPage(Selected,Rows,Count,PageDirection)",pointer)
        self.assertLess(pointer.index("MoonfallQuestJournal::SelectPage"),pointer.index("ToggleSelectedQuestTracking()"))
        self.assertIn('TEXT("< PREV")',log)
        self.assertIn('TEXT("NEXT >")',log)
        load=self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()",1)[1].split("\n}\n",1)[0]
        self.assertIn("ManualQuestMask=ManualQuestMask&RestoredActiveQuests;",load)
        self.assertIn("QuestLogSelection=FMath::Clamp(QuestLogSelection,0,FMath::Max(0,MoonfallQuestJournal::Count(RestoredActiveQuests)-1));",load)
        self.assertLess(load.index("ResidentQuestStates.Reset()"),load.index("ManualQuestMask=ManualQuestMask&RestoredActiveQuests;"))
        self.assertLess(load.index("ManualQuestMask=ManualQuestMask&RestoredActiveQuests;"),load.index("OnHealthChanged(Health, MaxHealth)"))
        reset=self.hero_cpp.split("void AMoonfallHeroPawn::ResetQuestTracking()",1)[1].split("void AMoonfallHeroPawn::ToggleAtlasChronicleFocus()",1)[0]
        self.assertIn("bManualQuestTracking=false;",reset)
        self.assertIn("ManualQuestMask={};",reset)

    def test_combined_quest_journal_matches_resident_save_contract(self):
        import re
        journal = (ROOT / "MoonfallQuestJournal.h").read_text(encoding="utf-8")
        ids = re.findall(r'^\s*\{"([^"]+)"', journal, re.MULTILINE)
        self.assertEqual(len(ids), len(set(x.casefold() for x in ids)))
        self.assertEqual(len(ids), 27)
        catalog = self.hero_cpp.split("const TArray<FName>& NamedMoonfallResidentIds() {", 1)[1].split("bool IsNamedMoonfallResident(FName Id) {", 1)[0]
        self.assertIn("static const TArray<FName> Keys=[]", catalog)
        self.assertIn("Result.Reserve(MoonfallQuestJournal::ResidentCount)", catalog)
        self.assertIn("for (const auto& Entry : MoonfallQuestJournal::Residents)", catalog)
        self.assertIn("Result.Add(FName(UTF8_TO_TCHAR(Entry.Id)))", catalog)
        self.assertIn("return NamedMoonfallResidentIds().Contains(Id);", self.hero_cpp)
        tracker = self.hud.split("// World-wide quest tracker", 1)[1].split(
            "// Compact circular resource HUD", 1)[0]
        for required in ("Hero->GetResidentQuestState(ResidentKeys[I])",
                         "MoonfallWorldQuest::MaxVisible-Contracts.TrackedCount-(bTrackPath?1:0)",
                         "VisibleRows(Available,TotalRows)",
                         "Contracts.TrackedCount+Goals.Count+(bTrackPath?1:0)+(bTrackDiplomatic?1:0)",
                         "if(bTrackDiplomatic&&Row==Contracts.TrackedCount+(bTrackPath?1:0))",
                         "Goals.Indices[Row-Contracts.TrackedCount-(bTrackPath?1:0)-(bTrackDiplomatic?1:0)]",
                         "MoonfallQuestXP::Preview(Cost,Hero->Level,",
                         "Hero->Experience,Hero->ExperienceToNextLevel)",
                         'TEXT("MAX LEVEL")', 'TEXT(" | LEVEL UP")',
                         "Contracts.Active+MoonfallWorldQuest::ActiveCount(Seen,Defeated)+(bPathActive?1:0)+(Diplomatic>=0?1:0),TotalRows,Rows",
                         "2.28f*OrbRadius-40.f-ExtraTop",
                         'TEXT("SALVAGE READY")', 'TEXT("GATHER SALVAGE")'):
            self.assertIn(required, tracker)
        accept = self.hero_cpp.split("bool AMoonfallHeroPawn::AcceptResidentQuest(", 1)[1].split(
            "bool AMoonfallHeroPawn::CompleteResidentQuest(", 1)[0]
        self.assertIn("ResidentQuestStates.Add(ResidentId, 1);", accept)
        for cap in ("MaxTracked", "MaxVisible", "TrackedCount", "ResidentQuestStates.Num()"):
            self.assertNotIn(cap, accept)
        for forbidden in ("TActorIterator", "GetAllActorsOfClass", "SaveWorldProgress(",
                          "AwardExperience(", "ResidentQuestStates.Add("):
            self.assertNotIn(forbidden, tracker)

    def test_isolated_race_catalog_is_cpp_syntax_safe_and_does_not_replace_persistence(self):
        import re
        catalog = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        catalog_h = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        race_ids = re.findall(r'^\s*\{TEXT\("([a-z_]+)"\),', catalog, re.MULTILINE)
        self.assertEqual(len(race_ids), 30)
        self.assertEqual(len(set(race_ids)), 30)
        # C++ accepts 1.f, not the nonstandard integer token 1f.
        self.assertIsNone(re.search(r'(?<![\w.])\d+f\b', catalog))
        self.assertIn("static bool FindRaceProfile", catalog_h)
        self.assertIn("UMoonfallRaceLibrary::FindRaceProfile", catalog)
        self.assertIn("LoadWorldProgress();", self.hero_cpp)
        self.assertIn("bPersistentSaveWritesBlocked", self.hero_cpp)
        self.assertTrue((ROOT / "MoonfallPersistentSave.h").is_file())
        self.assertFalse((ROOT / "MoonfallRewardSaveGame.h").exists())

    def test_confirmed_hit_camera_feedback_is_shared_by_swords_and_spells(self):
        hero = self.hero_cpp
        helper = hero.split("void AMoonfallHeroPawn::ApplyConfirmedHitFeedback(", 1)[1].split(
            "bool AMoonfallHeroPawn::TryCast(", 1)[0]
        self.assertIn("MoonfallImpactFeedback::ConfirmedHit(", helper)
        for gate in ("bReduceMotion", "bOptionsOpen", "bInventoryOpen", "bAtlasOpen",
                     "bTalentWebOpen", "bResidentContextOpen", "FocusedResident.IsValid()",
                     "bSpellBookOpen", "bCharacterStatsOpen", "bCharacterRacePageOpen",
                     "bCharacterRepPageOpen", "!FMath::IsFinite(Health)", "Health <= 0.f"):
            self.assertIn(gate, helper)
        self.assertIn("ImpactCameraOffset = Feedback.Offset;", helper)
        self.assertIn("LastOffensiveImpactAt = Feedback.LastAt;", helper)
        self.assertIn("float LastOffensiveImpactAt = -100.f;", self.hero_h)
        cast = hero.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        spell_cue = "ApplyConfirmedHitFeedback(Time, ActualSpellDamage, Enemy->bBoss, Enemy->Health <= 0.f);"
        self.assertLess(cast.index("if (ActualSpellDamage > 0.f) {"), cast.index(spell_cue))
        self.assertEqual(cast.count("ApplyConfirmedHitFeedback("), 1)
        melee = hero.split("Enemy->TakeMeleeDamage(", 1)[1].split("void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        sword_cue = "ApplyConfirmedHitFeedback(Now, Dealt, Enemy->bBoss, Enemy->Health <= 0.f);"
        self.assertLess(melee.index("if (bConnected) {"), melee.index(sword_cue))
        self.assertLess(melee.index(sword_cue), melee.index("OnSuccessfulHitCombo("))
        self.assertEqual(melee.count("ApplyConfirmedHitFeedback("), 1)

    def test_spell_impact_presentation_uses_committed_cast_and_captured_hit(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("void OnSpellImpact(int32 School, bool bLeftHand, FVector ImpactPoint,", self.hero_h)
        self.assertIn("float AppliedDamage, bool bCritical, bool bKillingBlow);", self.hero_h)
        capture = cast.index("ResolvedImpactDamage = ActualSpellDamage;")
        self.assertLess(cast.index("if (ActualSpellDamage > 0.f) {"), capture)
        self.assertLess(cast.index("FMath::IsFinite(ActualSpellDamage) && !Hit.ImpactPoint.ContainsNaN()"), capture)
        self.assertLess(cast.index("bResolvedKill = Enemy->Health <= 0.f;"), cast.index("OnSuccessfulHitCombo("))
        self.assertIn("float ResolvedImpactDamage = 0.f;", cast)
        cue = cast.index("OnSpellImpact(School, Hand == 0, ResolvedImpactPoint, ResolvedImpactDamage,")
        for committed in ("Mana -= Costs[School] * Multiplier;", "LastCastTime[Hand] = Time;",
                          "ParryCounterUntil = -1.f;", "OnSpellCast(School, Hand == 0);",
                          "IsValid(this) && !IsActorBeingDestroyed() && GetWorld() && ResolvedImpactDamage > 0.f"):
            self.assertLess(cast.index(committed), cue)
        self.assertEqual(cast.count("OnSpellImpact("), 1)
        self.assertNotIn("Enemy->", cast[cue:])
        # Keep existing visual fallback until actual spell VFX are authored.
        self.assertIn("DrawDebugSphere(", cast)
        self.assertIn("DrawDebugLine(", cast)

    def test_directional_melee_impact_captures_confirmed_hit_before_callbacks(self):
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertIn("void OnMeleeImpact(int32 Angle, FVector ImpactPoint, float AppliedDamage,", self.hero_h)
        self.assertIn("bool bRiposte, bool bKillingBlow);", self.hero_h)
        hit = melee.index("Enemy->TakeMeleeDamage(")
        cue = melee.index("OnMeleeImpact(ResolvedSwordAngle, ResolvedSwordImpact, Dealt,")
        self.assertLess(melee.index("const int32 ResolvedSwordAngle = CurrentSwordAngle;"), hit)
        self.assertLess(melee.index("const FVector ResolvedSwordImpact = Hit.ImpactPoint;"), hit)
        self.assertLess(hit, melee.index("const bool bResolvedSwordKill = bConnected && Enemy->Health <= 0.f;"))
        self.assertIn("const bool bResolvedSwordRiposte = bConnected && bCounterReady;", melee)
        self.assertIn("bEmitSwordImpact = bConnected && FMath::IsFinite(Dealt)", melee)
        self.assertIn("!ResolvedSwordImpact.ContainsNaN() && MoonfallOmniattack::ValidAngle(ResolvedSwordAngle)", melee)
        for committed in ("Stamina = FMath::Clamp(Stamina - Cost", "NextMeleeAttackAt = Now +",
                          "ParryCounterUntil = -1.f;", "OnSuccessfulHitCombo(HitComboStage, false);",
                          "OnMeleeSwing(CurrentSwordAngle, bConnected);",
                          "bEmitSwordImpact && IsValid(this) && !IsActorBeingDestroyed() && GetWorld()"):
            self.assertLess(melee.index(committed), cue)
        self.assertEqual(melee.count("OnMeleeImpact(ResolvedSwordAngle, ResolvedSwordImpact, Dealt,"), 1)
        self.assertEqual(melee.count("OnMeleeImpact(ResolvedSwordAngle,Contact.Hit.ImpactPoint,SideDealt,false,"), 1)
        self.assertLess(melee.index("if(SideDealt<=0.f)continue;"),
                        melee.index("OnMeleeImpact(ResolvedSwordAngle,Contact.Hit.ImpactPoint,SideDealt,false,"))
        self.assertNotIn("Enemy->", melee[cue:])

    def test_impact_feedback_clears_on_defeat_respawn_and_direct_reduced_motion(self):
        hero = self.hero_cpp
        tick = hero.split("void AMoonfallHeroPawn::Tick(", 1)[1].split("const float SafeCameraDelta", 1)[0]
        reset = "ImpactCameraOffset = 0.f;\n  LastOffensiveImpactAt = -100.f;"
        self.assertIn("if (bReduceMotion || bCameraModal)", tick)
        self.assertIn("||!FMath::IsFinite(Health)||Health<=0.f;", tick)
        self.assertIn(reset, tick)
        damage = hero.split("const float DamageTaken = PreviousHealth - Health;", 1)[1].split(
            "OnDamageImpact(DamageTaken);", 1)[0]
        self.assertIn("if (Health <= 0.f || !FMath::IsFinite(Health) || bReduceMotion)", damage)
        self.assertIn(reset, damage)
        self.assertIn("else if (FMath::IsFinite(DamageTaken) && DamageTaken > 0.f)", damage)
        self.assertIn("const float SafeImpulse = FMath::IsFinite(ImpactCameraOffset)", damage)
        self.assertIn("FMath::Clamp(SafeImpulse + FMath::Min(DamageTaken * 0.5f, 18.f), 0.f, 24.f)", damage)
        respawn = hero.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1].split(
            "if (bWorldProgressInitialized || !LoadWorldProgress())", 1)[0]
        self.assertIn("ImpactCameraOffset = 0.f;", respawn)
        self.assertIn("LastOffensiveImpactAt = -100.f;", respawn)

    def test_combat_callbacks_cannot_recursively_cast_or_queue_attacks(self):
        hero = self.hero_cpp
        self.assertIn("bool bResolvingCombatAction = false;", self.hero_h)
        self.assertIn('#include "Misc/GuardValue.h"', hero)
        guard = "TGuardValue<bool> CombatActionGuard(bResolvingCombatAction, true);"
        cast = hero.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertLess(cast.index("if (bResolvingCombatAction) return false;"), cast.index(guard))
        self.assertLess(cast.index(guard), cast.index("Enemy->TakeSpellDamage("))
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertLess(melee.index("if (bResolvingCombatAction) return;"), melee.index(guard))
        self.assertLess(melee.index(guard), melee.index("SwordBuffer.Clear();"))
        for action in ("CastLeft", "CastRight", "CastBoth", "RightHandAction"):
            body = hero.split("void AMoonfallHeroPawn::" + action + "()", 1)[1].split(
                "\n}", 1)[0]
            self.assertLess(body.index("if (bResolvingCombatAction) return;"),
                            body.index("SwordBuffer."))
        dual = hero.split("void AMoonfallHeroPawn::CastBoth()", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("TryCast(LeftSpell, 0, 2.f)", dual)
        self.assertNotIn("OnSpellCast(", dual)
        self.assertLess(cast.index(guard), cast.index("OnSpellCast(School, false);"))
        self.assertLess(cast.index("if (bDualCast) LastCastTime[1] = Time;"),
                        cast.index("OnSpellCast(School, Hand == 0);"))
        self.assertLess(cast.index("if (bDualCast) LastCastTime[1] = Time;"),
                        cast.index("OnHealthChanged(Health, MaxHealth);"))
        self.assertLess(cast.index("TryCooldownRemaining(Cooldowns[School], Time, LastCastTime[1], Haste, Remaining)"),
                        cast.index("Enemy->TakeSpellDamage("))
        self.assertIn("if (bDualCast && IsValid(this) && !IsActorBeingDestroyed() && GetWorld())", cast)

    def test_optional_actor_rig_is_no_tick_and_actor_owned(self):
        rig_cpp = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        rig_h = (ROOT / "MoonfallActorRigComponent.h").read_text(encoding="utf-8")
        current = rig_cpp.split("UMoonfallActorRigComponent::GetCurrentRig() const", 1)[1].split(
            "UMoonfallActorRigComponent::ResolveCurrentRig()", 1)[0]
        resolve = rig_cpp.split("UMoonfallActorRigComponent::ResolveCurrentRig()", 1)[1].split(
            "void UMoonfallActorRigComponent::RefreshRig()", 1)[0]
        play = rig_cpp.split("bool UMoonfallActorRigComponent::PlayRigCue(", 1)[1].split(
            "EMoonfallRigVisualTier UMoonfallActorRigComponent::ChooseVisualTier", 1)[0]
        self.assertIn("PrimaryComponentTick.bCanEverTick = false", rig_cpp)
        self.assertIn("PreferredRigMesh->GetOwner() == Owner", rig_cpp)
        self.assertIn("Mesh->GetOwner() != Owner", current)
        self.assertIn("!Mesh->IsRegistered()", current)
        self.assertIn("!IsValid(Mesh->GetSkeletalMeshAsset())", current)
        self.assertIn("Mesh->GetSkeletalMeshAsset() != ObservedRigAsset.Get()", current)
        self.assertIn("PreferredRigMesh.Get() != ObservedPreferredRigMesh.Get()", current)
        self.assertIn("Owner->IsActorBeingDestroyed()", current)
        self.assertIn("Owner->IsTemplate()", current)
        self.assertIn("RefreshRig();", resolve)
        self.assertIn("return GetCurrentRig();", resolve)
        self.assertLess(play.index("ResolveCurrentRig();"), play.index("Anim->Montage_Play("))
        self.assertLess(play.index("GetCurrentRig()"), play.index("Anim->Montage_Play("))
        self.assertIn("IsValid(Anim)", play)
        self.assertIn("bool PlayRigCue(FName CueId)", rig_h)
        self.assertNotIn("SpawnActor", rig_cpp)


    def test_rig_rejects_montages_for_other_skeletons(self):
        rig = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        play = rig.split("bool UMoonfallActorRigComponent::PlayRigCue(", 1)[1].split(
            "bool UMoonfallActorRigComponent::StopRigCue(", 1)[0]
        self.assertIn('#include "Engine/SkeletalMesh.h"', rig)
        self.assertIn("IsValid(Entry->Get()->GetSkeleton())", play)
        self.assertIn("Entry->Get()->GetSkeleton() == RigMesh->GetSkeletalMeshAsset()->GetSkeleton()", play)
        self.assertLess(play.index("Entry->Get()->GetSkeleton() == "),
                        play.index("Anim->Montage_Play("))
        self.assertIn("const bool bPlayed = bLastCuePlayed;", play)
        self.assertIn("OnRigCue(CueId, bPlayed);", play)
        self.assertIn("return bPlayed;", play)
        self.assertLess(play.index("const bool bPlayed = bLastCuePlayed;"),
                        play.index("OnRigCue(CueId, bPlayed);"))
        self.assertLess(play.index("OnRigCue(CueId, bPlayed);"),
                        play.index("return bPlayed;"))

    def test_npc_cue_discovery_only_reports_rig_compatible_montages(self):
        rig = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        has_cue = rig.split("bool UMoonfallActorRigComponent::HasRigCue(", 1)[1].split(
            "TArray<FName> UMoonfallActorRigComponent::GetRigCueIds()", 1)[0]
        list_cues = rig.split("TArray<FName> UMoonfallActorRigComponent::GetRigCueIds()", 1)[1].split(
            "bool UMoonfallActorRigComponent::IsRigCuePlaying(", 1)[0]
        self.assertIn("GetCurrentRig()", has_cue)
        self.assertIn("if (!Mesh) return false;", has_cue)
        self.assertIn("IsValid(Entry->Get()->GetSkeleton())", has_cue)
        self.assertIn("Entry->Get()->GetSkeleton() == RigMesh->GetSkeletalMeshAsset()->GetSkeleton()", has_cue)
        self.assertIn("if (HasRigCue(Pair.Key))", list_cues)
        self.assertIn("Result.Sort(", list_cues)
        self.assertNotIn("RefreshRig()", has_cue)
        self.assertNotIn("RefreshRig()", list_cues)


    def test_npc_cue_playing_query_is_safe_and_blueprint_readable(self):
        rig = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        header = (ROOT / "MoonfallActorRigComponent.h").read_text(encoding="utf-8")
        query = rig.split("bool UMoonfallActorRigComponent::IsRigCuePlaying(", 1)[1].split(
            "bool UMoonfallActorRigComponent::PlayRigCue(", 1)[0]
        self.assertIn("bool IsRigCuePlaying(FName CueId) const;", header)
        self.assertLess(query.index("if (!HasRigCue(CueId)) return false;"),
                        query.index("Anim->Montage_IsPlaying("))
        self.assertIn("IsValid(Anim)", query)
        self.assertIn("MontageCues.FindChecked(CueId).Get()", query)
        self.assertNotIn("RefreshRig()", query)
        self.assertNotIn("ResolveCurrentRig()", query)


    def test_stopping_npc_cue_validates_montage_skeleton(self):
        rig = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        stop = rig.split("bool UMoonfallActorRigComponent::StopRigCue(", 1)[1].split(
            "bool UMoonfallActorRigComponent::SetRigMaterialScalar(", 1)[0]
        self.assertLess(stop.index("!HasRigCue(CueId)"),
                        stop.index("Anim->Montage_Stop(BlendOutSeconds, Montage);"))
        self.assertIn("MontageCues.FindChecked(CueId).Get()", stop)
        self.assertIn("!Anim->Montage_IsPlaying(Montage)", stop)
        self.assertIn("!FMath::IsFinite(BlendOutSeconds)", stop)
        self.assertNotIn("ResolveCurrentRig()", stop)


    def test_character_primary_rig_precedes_accessory_discovery(self):
        rig = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        self.assertIn('#include "GameFramework/Character.h"', rig)
        refresh = rig.split("void UMoonfallActorRigComponent::RefreshRig()", 1)[1].split(
            "bool UMoonfallActorRigComponent::HasRigCue(", 1)[0]
        self.assertIn("Cast<ACharacter>(Owner)", refresh)
        self.assertIn("Character->GetMesh()", refresh)
        self.assertIn("MainMesh->GetOwner() == Owner", refresh)
        self.assertNotIn("if (!RigMesh.IsValid())", refresh)
        self.assertIn("else\n   {\n    TArray<USkeletalMeshComponent*> Candidates;", refresh)
        self.assertIn("if (RigMesh.IsValid())\n      {\n       RigMesh.Reset();", refresh)
        self.assertIn("Mesh->GetOwner() == Owner", refresh)
        self.assertLess(refresh.index("Character->GetMesh()"),
                        refresh.index("Owner->GetComponents<USkeletalMeshComponent>(Candidates)"))
        self.assertIn("PrimaryComponentTick.bCanEverTick = false", rig)

    def test_race_roster_blueprint_filters_preserve_ids(self):
        race_cpp = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        race_h = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        self.assertIn("static TArray<FName> GetPlayableRaceIds();", race_h)
        self.assertIn("static TArray<FName> GetRaceIdsByFamily(FName Family);", race_h)
        self.assertIn("if (Row.bPlayable) Result.Add(FName(Row.Id));", race_cpp)
        self.assertIn("if (Family.IsNone()) return Result;", race_cpp)
        self.assertIn("if (Family == FName(Row.Family))", race_cpp)
        self.assertIn("if (RaceId.IsNone()) return false;", race_cpp)

    def test_hosted_unreal_packaging_generates_project_owned_startup_level(self):
        workflow = (ROOT.parents[2] / ".github" / "workflows"
                    / "unreal-hosted-windows.yml").read_text(encoding="utf-8")
        prepare = workflow.index("Create and validate Moonfall startup level for packaging")
        package = workflow.index("Package actual Win64 Development game after successful Unreal C++ compile")
        self.assertLess(prepare, package)
        section = workflow[prepare:package]
        self.assertIn("inputs.package_game", section)
        self.assertIn("Create-StartupLevel.py", section)
        self.assertIn("UnrealEditor-Cmd.exe", section)
        self.assertIn("-ExecutePythonScript=", section)
        self.assertIn("MoonfallStart.umap", section)
        self.assertIn("GameDefaultMap", section)
        self.assertIn("EditorStartupMap", section)
        self.assertIn("$sections.Count -ne 1", section)
        self.assertIn("$entries.Count -ne 1", section)
        self.assertIn("GameMapsSettings", section)
        self.assertIn("Groups[1].Value.Trim()", section)
        self.assertIn("Moonfall startup map generation failed", section)
        packaging = workflow[package:]
        self.assertIn('"-map=/Game/Maps/MoonfallStart"', packaging)
        self.assertIn("game-source/MoonfallUnreal/Saved/Logs/", packaging)
        self.assertIn("$game.Length -lt 512", packaging)
        self.assertIn("Assert-Win64Executable.ps1 -Executable $game.FullName", packaging)
        self.assertIn("build-tools", packaging)
        self.assertIn("Assert-CookedContent.ps1 -GameRoot $root", packaging)
        diagnostics = workflow[workflow.index("Collect Unreal AutomationTool failure logs"):]
        self.assertIn("if: failure()", diagnostics)
        self.assertIn("'Unreal Engine\\AutomationTool\\Logs'", diagnostics)
        self.assertIn("Select-Object -First 15", diagnostics)
        self.assertIn("$log.Length -gt 20MB", diagnostics)
        self.assertIn("UE-AutomationLogs/", diagnostics)

    def test_race_profile_catalog_blueprints_are_read_only_and_reuse_original_roster(self):
        import re
        race_cpp = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        race_h = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        for name in ("GetPlayableRaceProfiles", "GetRaceProfilesByFamily"):
            self.assertIn("static TArray<FMoonfallRaceProfile> " + name + "(", race_h)
            self.assertIn("UMoonfallRaceLibrary::" + name + "(", race_cpp)
        self.assertIn("GetPlayableRaceIds()", race_cpp.split("UMoonfallRaceLibrary::GetPlayableRaceProfiles()", 1)[1].split("UMoonfallRaceLibrary::GetRaceProfilesByFamily(", 1)[0])
        self.assertIn("GetRaceIdsByFamily(Family)", race_cpp.split("UMoonfallRaceLibrary::GetRaceProfilesByFamily(", 1)[1].split("UMoonfallRaceLibrary::FindRaceProfile(", 1)[0])
        self.assertEqual(len(re.findall(r'^\s*\{TEXT\("[a-z_]+"\),', race_cpp, re.MULTILINE)), 30)
        for name in ("GetPlayableRaceProfiles", "GetRaceProfilesByFamily"):
            body = race_cpp.split("UMoonfallRaceLibrary::" + name + "(", 1)[1].split("\n}\n", 1)[0]
            self.assertNotIn("SaveGame", body)
            self.assertNotIn("SpawnActor", body)

    def test_npc_rig_exposes_deterministic_cues_and_safe_targeted_stop(self):
        rig_cpp = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        rig_h = (ROOT / "MoonfallActorRigComponent.h").read_text(encoding="utf-8")
        self.assertIn("bool HasRigCue(FName CueId) const;", rig_h)
        self.assertIn("TArray<FName> GetRigCueIds() const;", rig_h)
        self.assertIn("bool StopRigCue(FName CueId, float BlendOutSeconds = 0.2f);", rig_h)
        self.assertIn("A.LexicalLess(B)", rig_cpp)
        stop = rig_cpp.split("bool UMoonfallActorRigComponent::StopRigCue(", 1)[1].split(
            "bool UMoonfallActorRigComponent::SetRigMaterialScalar(", 1)[0]
        self.assertLess(stop.index("!HasRigCue(CueId)"), stop.index("Anim->Montage_Stop("))
        self.assertIn("Anim->Montage_IsPlaying(Montage)", stop)
        self.assertIn("Anim->Montage_Stop(BlendOutSeconds, Montage);", stop)
        self.assertNotIn("Montage_Stop(BlendOutSeconds, nullptr)", rig_cpp)
        self.assertNotIn("PrimaryComponentTick.bCanEverTick = true", rig_cpp)

    def test_roster_cosmetic_rig_and_wardrobe_safety(self):
        rig = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text(encoding="utf-8")
        enemy = (ROOT / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        for actor in (hero, npc, enemy):
            self.assertIn('CreateDefaultSubobject<UMoonfallActorRigComponent>(TEXT("CharacterPresentationRig"))', actor)
        play = rig.split("bool UMoonfallActorRigComponent::PlayPresentationCue(", 1)[1].split(
            "bool UMoonfallActorRigComponent::SetRigExpression(", 1)[0]
        compatible = rig.split("UMoonfallActorRigComponent::FindCompatiblePresentationCue(", 1)[1].split(
            "bool UMoonfallActorRigComponent::HasPresentationCue(", 1)[0]
        tier_update = rig.split("void UMoonfallActorRigComponent::UpdateVisualTierFromObserver(", 1)[1].split(
            "bool UMoonfallActorRigComponent::SetRigVisualTier(", 1)[0]
        self.assertIn("GetCurrentRig()", tier_update)
        self.assertIn("NM_DedicatedServer", tier_update)
        self.assertIn("FVector::DistSquared", tier_update)
        self.assertIn("if (Next != VisualTier)", tier_update)
        self.assertNotIn("ResolveCurrentRig()", tier_update)
        self.assertIn("CharacterRig->UpdateVisualTierFromObserver(Hero->GetActorLocation(), bPriority)", enemy)
        phase_visual = enemy.split("// Optional authored boss material", 1)[1].split("// A corrupt nonfinite windup", 1)[0]
        for guard in ("bBoss", "bVisualEligible", "BossPhase>=1 && BossPhase<=VisualPhaseCount",
                      "MaterialScalars.Contains(PhaseControl)"):
            self.assertLess(phase_visual.index(guard), phase_visual.index("SetRigMaterialScalar(PhaseControl"))
        self.assertIn("float(BossPhase-1)/float(VisualPhaseCount-1)", phase_visual)
        self.assertNotIn("PlayPresentationCue", phase_visual)
        self.assertNotIn("NextAttackAt =", phase_visual)
        self.assertNotIn("WindupEndsAt =", phase_visual)
        wear_visual = enemy.split("// Authored wear/damage appearance", 1)[1].split("// A corrupt nonfinite windup", 1)[0]
        for guard in ("if (bRefreshResources)", "MaterialScalars.Contains(WearControl)",
                      "TryQuantizeResourceVisual(Health,MaxHealthAtSpawn,true,Wear)"):
            self.assertLess(wear_visual.index(guard), wear_visual.index("SetRigMaterialScalar(WearControl"))
        self.assertNotIn("Health =", wear_visual)
        self.assertNotIn("PlayPresentationCue", wear_visual)
        defense_visual = enemy.split("// Optional defensive-state material controls", 1)[1].split("// A corrupt nonfinite windup", 1)[0]
        for guard in ("if (bVisualEligible)", "TryQuantizeResourceVisual(Posture,MaxPosture,false,Pressure)"):
            self.assertLess(defense_visual.index(guard), defense_visual.index("SetRigMaterialScalar(PostureControl"))
        self.assertIn("Now<PostureBrokenUntil?1.f:0.f", defense_visual)
        budget = enemy.split("// Stagger continuous material reads", 1)[1].split("// Optional authored boss material", 1)[0]
        for guard in ("!CharacterRig->MaterialScalars.IsEmpty()", "NM_DedicatedServer",
                      "VisualTier!=EMoonfallRigVisualTier::Minimal", "bVisualEligible?FPlatformTime::Seconds():0.0",
                      "FMath::IsFinite(VisualNow)",
                      "VisualNow>=NextResourceVisualRefreshAt", "PreviousVisualTier!=CharacterRig->VisualTier",
                      "NextResourceVisualRefreshAt=VisualNow+0.25"):
            self.assertIn(guard, budget)
        self.assertIn("if (bRefreshResources)", wear_visual)
        self.assertIn("bRefreshResources && CharacterRig->MaterialScalars.Contains(PostureControl)", defense_visual)
        self.assertIn("if (CharacterRig->MaterialScalars.Contains(BrokenControl)", defense_visual)
        self.assertNotIn("bRefreshResources", phase_visual.split("// Authored wear/damage appearance", 1)[0])
        self.assertNotIn("Posture =", defense_visual)
        self.assertNotIn("PlayPresentationCue", defense_visual)
        routine_visual = npc.split("// Material state follows the existing routine", 1)[1].split("// Optional one-shot reactions", 1)[0]
        for guard in ("NM_DedicatedServer", "bRigAvailable", "EMoonfallRigVisualTier::Minimal"):
            self.assertLess(routine_visual.index(guard), routine_visual.index("SetRigMaterialScalar(AlertControl"))
        self.assertIn("bSheltering?1.f:0.f", routine_visual)
        self.assertIn("CharacterRig->UpdateVisualTierFromObserver(HeroLocation, bInConversation || bHoldCompanion)", npc)
        reaction = npc.split("// Optional one-shot reactions on changes", 1)[1].split("const bool bNearHero", 1)[0]
        for guard in ("!bInConversation", "!bCompanionDowned", "!bHoldCompanion",
                      "NM_DedicatedServer", "VisualTier!=EMoonfallRigVisualTier::Minimal",
                      "Cue!=LastEnvironmentPresentationCue", "PresentationCues.Contains(Cue)"):
            self.assertLess(reaction.index(guard), reaction.index("PlayPresentationCue(Cue)"))
        self.assertLess(reaction.index("LastEnvironmentPresentationCue=Cue"), reaction.index("PlayPresentationCue(Cue)"))
        self.assertIn("LastEnvironmentPresentationCue=NAME_None", reaction)
        self.assertNotIn("PlayRigCue", reaction)
        self.assertIn("PresentationCues.Find(CueId)", compatible)
        for guard in ("Montage->HasRootMotion()", "Pair.Value.Get() == Montage",
                      "Montage->GetSkeleton() != Mesh->GetSkeletalMeshAsset()->GetSkeleton()"):
            self.assertIn(guard, compatible)
        for guard in ("FindCompatiblePresentationCue(CueId, Mesh)",
                      "EMoonfallRigVisualTier::Minimal", "Anim->IsAnyMontagePlaying()"):
            self.assertLess(play.index(guard), play.index("Anim->Montage_Play("))
        stop_cosmetic = rig.split("bool UMoonfallActorRigComponent::StopPresentationCue(", 1)[1].split(
            "bool UMoonfallActorRigComponent::PlayPresentationCue(", 1)[0]
        self.assertLess(stop_cosmetic.index("FindCompatiblePresentationCue(CueId, Mesh)"),
                        stop_cosmetic.index("Anim->Montage_Stop(BlendOutSeconds, Montage)"))
        self.assertIn("GetCurrentRig()", stop_cosmetic)
        for name in ("PlayPresentationCue", "SetRigExpression", "SetRigMaterialScalar", "SetRigClothSuspended"):
            cosmetic = rig.split("bool UMoonfallActorRigComponent::" + name + "(", 1)[1].split("\n}\n", 1)[0]
            self.assertLess(cosmetic.index("Owner->GetNetMode() == NM_DedicatedServer"),
                            cosmetic.index("ResolveCurrentRig()"))
        self.assertNotIn("ResolveCurrentRig()", stop_cosmetic)
        refresh_rig = rig.split("void UMoonfallActorRigComponent::RefreshRig()", 1)[1].split(
            "bool UMoonfallActorRigComponent::HasRigCue(", 1)[0]
        self.assertIn("if (PreviousMesh != RigMesh", refresh_rig)
        self.assertIn("ReleaseOwnedMaterials(PreviousMesh.Get());", refresh_rig)
        self.assertIn("if (const ACharacter* Character = Cast<ACharacter>(Owner))", refresh_rig)
        self.assertIn("else\n   {\n    TArray<USkeletalMeshComponent*> Candidates;", refresh_rig)
        self.assertIn("if (RigMesh.IsValid())\n      {\n       RigMesh.Reset();", refresh_rig)
        self.assertNotIn("if (!RigMesh.IsValid())", refresh_rig)
        restore = rig.split("bool UMoonfallActorRigComponent::RestoreRigMaterialSlot(", 1)[1].split(
            "bool UMoonfallActorRigComponent::RestoreOwnedMaterialSlot(", 1)[0]
        self.assertIn("RestoreOwnedMaterialSlot(GetCurrentRig(), MaterialSlot)", restore)
        self.assertNotIn("ResolveCurrentRig()", restore)
        owned = rig.split("bool UMoonfallActorRigComponent::RestoreOwnedMaterialSlot(", 1)[1].split(
            "void UMoonfallActorRigComponent::ReleaseOwnedMaterials(", 1)[0]
        for guard in ("Mesh->GetOwner() != GetOwner()", "Mesh->GetSkeletalMeshAsset() != ObservedRigAsset.Get()",
                      "Mesh->GetMaterial(MaterialSlot) != Instance"):
            self.assertLess(owned.index(guard), owned.index("Mesh->SetMaterial(MaterialSlot, Original)"))
        release = rig.split("void UMoonfallActorRigComponent::ReleaseOwnedMaterials(", 1)[1].split(
            "bool UMoonfallActorRigComponent::AttachRigCosmetic(", 1)[0]
        self.assertIn("PrivateMaterialInstances.GetKeys(Slots)", release)
        self.assertIn("RestoreOwnedMaterialSlot(Mesh, Slot)", release)
        self.assertLess(release.index("Mesh->GetSkeletalMeshAsset() == ObservedRigAsset.Get()"),
                        release.index("Mesh->SetMaterial(Slot, nullptr)"))
        self.assertLess(release.index("Mesh->GetMaterial(Slot) == Instance"),
                        release.index("Mesh->SetMaterial(Slot, nullptr)"))
        prepare = rig.split("bool UMoonfallActorRigComponent::PrepareRigForAssetChange()", 1)[1].split(
            "bool UMoonfallActorRigComponent::RestoreOwnedMaterialSlot(", 1)[0]
        self.assertIn("GetCurrentRig()", prepare)
        self.assertIn("RestoreOwnedMaterialSlot(Mesh, Slot)", prepare)
        self.assertLess(prepare.index("Mesh->GetMaterial(Slot) != Instance"),
                        prepare.index("PrivateMaterialInstances.Remove(Slot)"))
        self.assertLess(prepare.index("OriginalMaterials.Remove(Slot)"),
                        prepare.index("RestoreOwnedMaterialSlot(Mesh, Slot)"))
        self.assertIn("bAllRestored = false;", prepare)
        self.assertIn("return bAllRestored;", prepare)
        self.assertNotIn("ResolveCurrentRig()", prepare)
        self.assertIn("PrivateMaterialInstances.Reset();", release)
        self.assertIn("OriginalMaterials.Reset();", release)
        teardown = rig.split("void UMoonfallActorRigComponent::EndPlay(", 1)[1].split(
            "UMoonfallActorRigComponent::GetCurrentRig()", 1)[0]
        self.assertLess(teardown.index("ReleaseOwnedMaterials(RigMesh.Get())"), teardown.index("ObservedRigAsset.Reset()"))
        self.assertIn("Super::EndPlay(EndPlayReason)", teardown)
        material = rig.split("bool UMoonfallActorRigComponent::SetRigMaterialScalar(", 1)[1].split(
            "bool UMoonfallActorRigComponent::AttachRigCosmetic(", 1)[0]
        self.assertIn("GetScalarParameterValue", material)
        self.assertIn("Previous->Get() != Instance", material)
        self.assertLess(material.index("if (FMath::IsNearlyEqual(ExistingValue, Value)) return true;"),
                        material.index("Instance->SetScalarParameterValue("))
        register = hero.split("bool AMoonfallHeroPawn::RegisterEquipmentVisual(", 1)[1].split(
            "bool AMoonfallHeroPawn::UnregisterEquipmentVisual(", 1)[0]
        self.assertIn("IsTemplate()", register)
        self.assertIn("CanWearFullItem", register)
        code_match = hero.split("bool AMoonfallHeroPawn::MatchesEquipmentVisualCode(", 1)[1].split(
            "bool AMoonfallHeroPawn::RegisterProgressionEquipmentVisual(", 1)[0]
        for field in ("Slot", "Trait", "Rarity"):
            self.assertIn("First." + field + " == Last." + field, code_match)
            self.assertIn("Worn." + field + " == First." + field, code_match)
        self.assertIn("First.Tier <= Worn.Tier && Worn.Tier <= Last.Tier", code_match)
        for code in ("FirstItemCode", "LastItemCode", "WornCode"):
            self.assertIn("CanWearFullItem(" + code + ", Slot", code_match)
        visual_match = hero.split("bool AMoonfallHeroPawn::MatchesEquipmentVisualEntryCode(",1)[1].split("float AMoonfallHeroPawn::GetWeaponAttunementVisualStrength",1)[0]
        for guard in ("Entry.MagicalStyle==INDEX_NONE", "MatchesEquipmentVisualCode(Entry.Slot,Entry.ItemCode,Entry.LastItemCode,Code)", "Entry.Slot!=0||!MoonfallEquipmentLayout::CanWearFullItem(Code,0,MoonfallEquipmentLayout::ActiveSlotCount)", "MoonfallSpellBook::MagicalWeaponVisualMatches(Entry.MagicalStyle,static_cast<int32>(GetWeaponMovesetForCode(Code)),true)"):
            self.assertIn(guard, visual_match)
        self.assertIn("RegisterProgressionEquipmentVisual(Visual, Slot, ItemCode, ItemCode", register)
        self.assertIn("Entry.LastItemCode = LastItemCode", register)
        self.assertIn("!MatchesEquipmentVisualCode(Slot, ItemCode, LastItemCode, ItemCode)", register)
        self.assertIn("Entry.bOriginalVisibility = Visual->IsVisible()", register)
        self.assertIn("RegisterLayeredEquipmentVisual(Visual, Slot, ItemCode, NAME_None, 0)", register)
        self.assertIn("LayerPriority < 0 || LayerPriority > 255", register)
        self.assertIn("Entry.CoverageGroup == CoverageGroup && Entry.LayerPriority == LayerPriority", register)
        unregister = hero.split("bool AMoonfallHeroPawn::UnregisterEquipmentVisual(", 1)[1].split(
            "bool AMoonfallHeroPawn::RefitEquipmentVisual(", 1)[0]
        self.assertLess(unregister.index("EquipmentVisualEntries.RemoveAtSwap"), unregister.index("Visual->SetVisibility"))
        self.assertIn("IsSafeEquipmentVisual(Visual)", unregister)
        refresh = hero.split("void AMoonfallHeroPawn::RefreshEquipmentVisuals()", 1)[1].split(
            "void AMoonfallHeroPawn::Tick(", 1)[0]
        self.assertLess(refresh.index("bWorldProgressSaveInProgress"), refresh.index("GetValidatedEquipmentCodes"))
        self.assertIn("MatchesEquipmentVisualEntryCode(Entry, Codes[Entry.Slot])", refresh)
        self.assertIn("!IsOwnedEquipmentVisual(Visual)", refresh)
        self.assertIn("Entry.FittedPiece.Get() != Visual->GetStaticMesh()", refresh)
        self.assertIn("Entry.FittedSocket != Visual->GetAttachSocketName()", refresh)
        self.assertIn("MatchesEquipmentVisualFit(Entry) && Codes.IsValidIndex", refresh)
        fit = hero.split("bool AMoonfallHeroPawn::MatchesEquipmentVisualFit(", 1)[1].split(
            "bool AMoonfallHeroPawn::RegisterEquipmentVisual(", 1)[0]
        for guard in ("IsSafeEquipmentVisual(Visual)", "Entry.FittedBody.Get() == GetMesh()->GetSkeletalMeshAsset()",
                      "Entry.FittedPiece.Get() == Visual->GetStaticMesh()", "Entry.FittedSocket == Visual->GetAttachSocketName()"):
            self.assertIn(guard, fit)
        self.assertIn("Entry.FittedBody = GetMesh()->GetSkeletalMeshAsset()", register)
        self.assertIn("bRestore && IsSafeEquipmentVisual(Visual)", unregister)
        refit = hero.split("bool AMoonfallHeroPawn::RefitEquipmentVisual(", 1)[1].split(
            "bool AMoonfallHeroPawn::CanAccessEquipmentAppearance()", 1)[0]
        for guard in ("IsSafeEquipmentVisual(Visual)", "Entry->FittedPiece.Get() != Visual->GetStaticMesh()",
                      "Entry->FittedSocket != Visual->GetAttachSocketName()"):
            self.assertLess(refit.index(guard), refit.index("Entry->FittedBody ="))
        self.assertIn("NextEquipmentVisualRefreshAt = 0.0;", refit)
        self.assertNotIn("Entry->bOriginalVisibility =", refit)
        self.assertNotIn("Entry->ItemCode =", refit)
        self.assertLess(refresh.index("!MatchesEquipmentVisualEntryCode(Entry, Codes[Entry.Slot])"), refresh.index("Layers.Offer"))
        self.assertIn("Layers.Shows(Entry.CoverageGroup, Entry.LayerPriority, bWorn)", refresh)
        self.assertLess(refresh.index("!Entry.bAppearanceEnabled"), refresh.index("Layers.Offer"))
        self.assertIn("Entry.bAppearanceEnabled && Layers.Shows", refresh)
        appearance = hero.split("bool AMoonfallHeroPawn::SetEquipmentAppearanceEnabled(", 1)[1].split(
            "void AMoonfallHeroPawn::RefreshEquipmentVisuals()", 1)[0]
        self.assertLess(appearance.index("MatchesEquipmentVisualFit(*Entry)"), appearance.index("Entry->bAppearanceEnabled = bEnabled"))
        self.assertIn("if (!bEnabled && Visual->IsVisible()) Visual->SetVisibility(false, false)", appearance)
        self.assertNotIn("SetVisibility(true", appearance)
        self.assertIn("if (CanAccessEquipmentAppearance()) RefreshEquipmentVisuals();", appearance)
        self.assertLess(appearance.index("Entry->bAppearanceEnabled = bEnabled"),
                        appearance.index("if (CanAccessEquipmentAppearance()) RefreshEquipmentVisuals();"))
        self.assertIn("NextEquipmentVisualRefreshAt = 0.0;", appearance)
        slot_access = hero.split("bool AMoonfallHeroPawn::CanAccessEquipmentAppearance()", 1)[1].split(
            "EMoonfallEquipmentAppearanceState AMoonfallHeroPawn::GetEquipmentSlotAppearanceState", 1)[0]
        for guard in ("IsLocallyControlled()", "NM_DedicatedServer", "bWorldProgressInitialized",
                      "!bWorldProgressSaveInProgress", "!bEquipmentCraftInProgress",
                      "FMath::IsFinite(Health) && Health > 0.f", "!EquipmentVisualEntries.IsEmpty()"):
            self.assertIn(guard, slot_access)
        slot_query = hero.split("EMoonfallEquipmentAppearanceState AMoonfallHeroPawn::GetEquipmentSlotAppearanceState(", 1)[1].split(
            "bool AMoonfallHeroPawn::SetEquipmentSlotAppearanceEnabled(", 1)[0]
        slot_toggle = hero.split("bool AMoonfallHeroPawn::SetEquipmentSlotAppearanceEnabled(", 1)[1].split(
            "bool AMoonfallHeroPawn::SetEquipmentAppearanceEnabled(", 1)[0]
        for action in (slot_query, slot_toggle):
            self.assertIn("CanAccessEquipmentAppearance()", action)
            self.assertIn("GetValidatedEquipmentCodes(Codes)", action)
            self.assertIn("MatchesEquipmentVisualFit(Entry)", action)
            self.assertIn("MatchesEquipmentVisualEntryCode(Entry, Codes[Slot])", action)
        self.assertIn("State::Mixed", slot_query)
        self.assertLess(slot_toggle.index("MatchesEquipmentVisualEntryCode"), slot_toggle.index("Entry.bAppearanceEnabled = bEnabled"))
        self.assertIn("RefreshEquipmentVisuals();", slot_toggle)
        self.assertLess(slot_toggle.index("if (Entry.bAppearanceEnabled == bEnabled) continue;"),
                        slot_toggle.index("Entry.bAppearanceEnabled = bEnabled"))
        self.assertLess(slot_toggle.index("if (bChanged)"), slot_toggle.index("RefreshEquipmentVisuals();"))
        self.assertIn("return bMatched;", slot_toggle)
        hero_header = (ROOT / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
        layer_policy = hero_header.split("struct FMoonfallWardrobeLayerPolicy", 1)[1].split("UCLASS()", 1)[0]
        self.assertIn("!bWorn || Group.IsNone() || Priority < 0 || Priority > 255", layer_policy)
        self.assertIn("Highest = FMath::Max(Highest, Priority)", layer_policy)
        self.assertIn("if (Group.IsNone()) return Priority == 0;", layer_policy)
        self.assertIn("return Highest && Priority == *Highest;", layer_policy)
        self.assertIn("Visual->SetVisibility(bVisible, false)", refresh)
        self.assertIn("NextEquipmentVisualRefreshAt = VisualNow + 0.25;", hero)
        immersion = hero.split("void AMoonfallHeroPawn::RefreshImmersionVisual(", 1)[1].split(
            "bool AMoonfallHeroPawn::IsOwnedEquipmentVisual(", 1)[0]
        for guard in ("NM_DedicatedServer", "MaterialScalars.Contains(ImmersionControl)",
                      "NextImmersionVisualRefreshAt", "FMath::IsFinite(Now)"):
            self.assertLess(immersion.index(guard), immersion.index("SetRigMaterialScalar"))
        self.assertIn("NextImmersionVisualRefreshAt = Now + 0.25;", immersion)
        for control in ("Combat.DamageWear", "Combat.Fatigue"):
            self.assertIn(control, immersion)
        for guard in ("TryQuantizeResourceVisual(Health,MaxHealth,true,Signal)",
                      "TryQuantizeResourceVisual(Stamina,MaxStamina,true,Signal)"):
            self.assertIn(guard, immersion)
        visual_policy = (ROOT / "MoonfallActorRigComponent.h").read_text(encoding="utf-8").split(
            "static bool TryQuantizeResourceVisual(", 1)[1].split("return true;", 1)[0]
        for guard in ("FMath::IsFinite(Current)", "FMath::IsFinite(Maximum)", "Maximum < 1.f",
                      "FMath::Clamp(Current, 0.f, Maximum)", "FMath::RoundToInt(Signal * 10.f)"):
            self.assertIn(guard, visual_policy)
        self.assertLess(visual_policy.index("return false;"), visual_policy.index("OutValue ="))
        self.assertIn("!bImmersion && !bWear && !bFatigue", immersion)
        self.assertNotIn("Health =", immersion)
        self.assertNotIn("Stamina =", immersion)
        self.assertIn("RefreshImmersionVisual(bWasSwimming != bWaterSwimming || bWasSubmerged != bWaterSubmerged);", hero)
        self.assertIn("bWaterSubmerged = false;\n WaterBreathingDepth=0.f;\n RefreshSwimPose();\n RefreshImmersionVisual(true);", hero)


    def test_unreal_startup_level_generator_is_safe_and_parseable(self):
        import ast
        import json
        generator = (ROOT.parents[1] / "Build" / "Create-StartupLevel.py").read_text(encoding="utf-8")
        ast.parse(generator)
        project = json.loads((ROOT.parents[1] / "MoonfallUnreal.uproject").read_text(encoding="utf-8"))
        self.assertTrue(any(p.get("Name") == "PythonScriptPlugin" and p.get("Enabled") for p in project.get("Plugins", [])))
        self.assertTrue(any(p.get("Name") == "EditorScriptingUtilities" and p.get("Enabled") for p in project.get("Plugins", [])))
        self.assertIn('MAP = "/Game/Maps/MoonfallStart"', generator)
        self.assertIn("EditorAssetLibrary.does_asset_exist(MAP)", generator)
        self.assertIn("def create_new_startup_level():", generator)
        self.assertIn("if not map_exists:", generator)
        self.assertIn("if map_exists:", generator)
        self.assertIn("map_file.stat().st_size <= 0", generator)
        self.assertIn("create_new_startup_level()", generator)
        self.assertIn("if map_file.exists():", generator)
        self.assertIn("levels.new_level(MAP, is_partitioned_world=False)", generator)
        self.assertIn("unreal.PlayerStart", generator)
        self.assertIn("unreal.NavMeshBoundsVolume", generator)
        self.assertIn("levels.save_current_level()", generator)
        self.assertIn("updated_map_config(original_config)", generator)
        self.assertIn("Path(unreal.Paths.project_dir()).resolve()", generator)
        self.assertIn('(project_root / "MoonfallUnreal.uproject").is_file()', generator)
        self.assertNotIn("get_project_file_path()", generator)
        self.assertIn("backup_path.write_text(original_config", generator)
        self.assertIn('backup_path.read_text(encoding="utf-8") != original_config', generator)
        self.assertIn('if backup_path.exists():', generator)
        self.assertIn("config_path.write_text(new_config", generator)

    def test_unreal_startup_map_config_preserves_other_settings(self):
        import ast
        import re
        source = (ROOT.parents[1] / "Build" / "Create-StartupLevel.py").read_text(encoding="utf-8")
        module = ast.parse(source)
        constants = {}
        for item in module.body:
            if isinstance(item, ast.Assign) and len(item.targets) == 1:
                target = item.targets[0]
                if isinstance(target, ast.Name) and target.id in ("MAP", "MAP_SECTION", "MAP_KEYS"):
                    constants[target.id] = ast.literal_eval(item.value)
        fn = next(item for item in module.body
                  if isinstance(item, ast.FunctionDef) and item.name == "updated_map_config")
        isolated = ast.Module(body=[fn], type_ignores=[])
        namespace = {"re": re, **constants}
        exec(compile(ast.fix_missing_locations(isolated), "<startup-config>", "exec"), namespace)
        original = (
            "[/Script/EngineSettings.GameMapsSettings]\n"
            "GlobalDefaultGameMode=/Script/MoonfallUnreal.MoonfallUnrealGameMode\n"
            "GameDefaultMap=/Engine/Maps/Entry\n"
            "EditorStartupMap=/Engine/Maps/Entry\n"
            "\n[/Script/Engine.RendererSettings]\n"
            "r.DefaultFeature.AntiAliasing=2\n"
        )
        revised = namespace["updated_map_config"](original)
        self.assertIn("GameDefaultMap=/Game/Maps/MoonfallStart", revised)
        self.assertIn("EditorStartupMap=/Game/Maps/MoonfallStart", revised)
        self.assertIn("r.DefaultFeature.AntiAliasing=2", revised)
        self.assertEqual(namespace["updated_map_config"](revised), revised)
        with self.assertRaises(ValueError):
            namespace["updated_map_config"](original.replace(
                "GameDefaultMap=/Engine/Maps/Entry\n", ""))
        with self.assertRaises(ValueError):
            namespace["updated_map_config"](original + original)


    def test_launcher_renderer_and_update_interlock(self):
        launcher = (ROOT.parents[1] / "Launcher" / "Program.cs").read_text(encoding="utf-8")
        launch = launcher.split("private void LaunchGame()", 1)[1]
        update = launcher.split("private async Task CheckUpdatesAsync", 1)[1].split("private void UpdateStatus()", 1)[0]
        status = launcher.split("private void UpdateStatus()", 1)[1].split("private void OpenLogs()", 1)[0]
        self.assertIn('Arguments = (rendererChoice.SelectedIndex == 1 ? "-dx11" : "-dx12") + " " + LocalAiSetup.ProfileArgument(LocalAiSetup.ReadProfile())', launch)
        self.assertIn("launchInProgress || downloadCancellation is not null", launch)
        self.assertLess(launch.index("launchInProgress = true;"), launch.index("Process.Start("))
        self.assertIn("play.Enabled = ready && !busy;", status)
        self.assertIn("if (busy) return;", status)
        self.assertLess(update.index("play.Enabled = false;"), update.index("DownloadVerifiedAsync("))
        self.assertIn("downloadCancellation != cancellation", update)
        self.assertIn("!acceptProgress ||", update)
        self.assertIn("!automatic || userAcceptedUpdate", update)
        self.assertLess(update.index("acceptProgress = false;", update.index("DownloadVerifiedAsync(")), update.index("Update verified. Ready to install."))
        self.assertIn("pendingInstaller = null; // Setup now owns", update)
        self.assertIn("File.Delete(pendingInstaller)", update)
        closing = launcher.split("protected override void OnFormClosing", 1)[1].split("protected override void OnPaintBackground", 1)[0]
        self.assertIn("e.Cancel = true;", closing)
        self.assertIn("closeAfterDownload = true;", closing)
        self.assertIn("downloadCancellation.Cancel();", closing)
        self.assertLess(update.index("File.Delete(pendingInstaller)"), update.index("if (closeAfterDownload) Close();"))

    def test_manual_windows_release_smoke_tests_before_installer(self):
        workflow = (ROOT.parents[2] / ".github" / "workflows" /
                    "unreal-windows-build.yml").read_text(encoding="utf-8")
        self.assertIn("Smoke-test packaged Unreal game launch", workflow)
        self.assertIn("Test-PackagedGame.ps1", workflow)
        self.assertIn("-ObservationSeconds 8", workflow)
        self.assertIn("foreach ($renderer in @('DX12','DX11'))", workflow)
        self.assertIn("-GraphicsRHI $renderer", workflow)
        self.assertLess(workflow.index("Smoke-test packaged Unreal game launch"),
                        workflow.index("Upload packaged Windows build"))
        self.assertLess(workflow.index("Smoke-test packaged Unreal game launch"),
                        workflow.index("Build Windows installer with NSIS"))
        self.assertIn("Graphics and gameplay are not verified.", workflow)

    def test_manual_windows_release_uses_startup_map_preflight(self):
        workflow = (ROOT.parents[2] / ".github" / "workflows" /
                    "unreal-windows-build.yml").read_text(encoding="utf-8")
        self.assertIn("Build-Windows.ps1 -UnrealRoot $env:UE54_ROOT -PreflightOnly", workflow)
        self.assertIn("UnrealEditor-Cmd.exe", workflow)
        self.assertIn("-ExecutePythonScript=$script", workflow)
        self.assertIn("Create-StartupLevel.py", workflow)
        self.assertIn("MoonfallStart.umap", workflow)
        self.assertLess(workflow.index("Compile Unreal Editor Win64 Development"),
                        workflow.index("Generate and validate Moonfall startup level"))
        self.assertLess(workflow.index("Generate and validate Moonfall startup level"),
                        workflow.index("Package Windows game using AutomationTool"))
        self.assertLess(workflow.index("Generate and validate Moonfall startup level"),
                        workflow.index("Build-Windows.ps1 -UnrealRoot $env:UE54_ROOT -PreflightOnly"))
        self.assertIn("if (-not (Test-Path -LiteralPath $map -PathType Leaf))", workflow)
        self.assertIn('& $editor $project "-ExecutePythonScript=$script" -unattended -nop4', workflow)
        self.assertNotIn("if (-not (Test-Path -LiteralPath $map -PathType Leaf)) {", workflow.split("& $editor $project", 1)[0])
        self.assertLess(workflow.index("& $editor $project"), workflow.index("if (-not (Test-Path -LiteralPath $map -PathType Leaf))"))
        self.assertIn('"-map=/Game/Maps/MoonfallStart"', workflow)
        self.assertNotIn("Engine\\Content\\Maps\\Entry.umap", workflow)

    def test_self_hosted_windows_package_rejects_stale_outputs_and_wrong_architecture(self):
        workflow = (ROOT.parents[2] / ".github" / "workflows" / "unreal-windows-build.yml").read_text(encoding="utf-8")
        self.assertLess(workflow.index("Refusing stale build output"), workflow.index("Compile Unreal Editor Win64 Development"))
        self.assertLess(workflow.index("Refusing to reuse a previous Windows package"), workflow.index("& $uat BuildCookRun"))
        package = workflow[workflow.index("Package Windows game using AutomationTool"):workflow.index("Smoke-test packaged Unreal game launch")]
        self.assertIn("Assert-Win64Executable.ps1 -Executable $exe.FullName", package)
        validator = (ROOT.parents[1] / "Build" / "Assert-Win64Executable.ps1").read_text(encoding="utf-8")
        for token in ("0x5A4D", "0x00004550", "0x8664", "0x20B", "$reader.Dispose()", "$stream.Dispose()"):
            self.assertIn(token, validator)
        fixtures = (ROOT.parents[1] / "Build" / "Test-FindPackagedGame.Tests.ps1").read_text(encoding="utf-8")
        self.assertIn("Assert-Win64Executable.ps1", fixtures)
        self.assertLess(workflow.index("Refusing to overwrite a previous installer"), workflow.index("& $nsis.Source"))
        self.assertLess(workflow.index("Confirm installer provenance before publication"), workflow.index("Upload Windows installer"))
        self.assertIn("Installer checksum changed after verification", workflow)
        self.assertIn("$actual -cne $env:GITHUB_SHA", workflow)

    def test_windows_package_requires_project_startup_level(self):
        script = (ROOT.parents[1] / "Build" / "Build-Windows.ps1").read_text(encoding="utf-8")
        self.assertIn("MoonfallStart.umap", script)
        self.assertIn("GameDefaultMap", script)
        self.assertIn("if (-not $CompileOnly -and -not $CompilePreflightOnly) {", script)
        self.assertIn("if ($CompilePreflightOnly) {", script)
        self.assertIn("Playable startup level missing:", script)
        self.assertIn("foreach ($mapKey in @('GameDefaultMap', 'EditorStartupMap'))", script)
        self.assertIn("GlobalDefaultGameMode", script)
        self.assertIn("Get-Item -LiteralPath $startupMap", script)
        self.assertIn('"-map=/Game/Maps/MoonfallStart"', script)
        self.assertIn("BuildCookRun", script)
        self.assertIn("$matchingEntries.Count -ne 1", script)
        self.assertIn("$mapSectionMatches.Count -ne 1", script)
        self.assertIn("if ($PreflightOnly)", script)
        self.assertEqual(script.count("if (-not $CompileOnly -and -not $CompilePreflightOnly) {"), 2)
        self.assertNotIn("if (-not $CompileOnly -and -not $PreflightOnly)", script)
        self.assertIn("Get-Command $command", script)
        self.assertIn("makensis.exe", script)
        self.assertIn("dotnet --list-sdks", script)
        self.assertLess(script.index("if (-not $CompileOnly -and -not $CompilePreflightOnly) {", script.index("# Packaging preflight")),
                        script.index("if ($PreflightOnly)"))
        self.assertLess(script.index("dotnet --list-sdks"), script.index("if ($PreflightOnly)"))

    def test_local_build_bootstraps_missing_startup_map_safely(self):
        script = (ROOT.parents[1] / "Build" / "Build-Windows.ps1").read_text(encoding="utf-8")
        generator = (ROOT.parents[1] / "Build" / "Create-StartupLevel.py").read_text(encoding="utf-8")
        self.assertIn("if (-not $CompileOnly -and -not $CompilePreflightOnly -and -not $PreflightOnly) {", script)
        self.assertIn("$editorCompiledForStartupMap = $false", script)
        self.assertIn("if (-not $hasSavedMap -or -not $configIsReady) {", script)
        self.assertIn("Create-StartupLevel.py", script)
        self.assertIn('"-ExecutePythonScript=$generator"', script)
        self.assertIn("if ($LASTEXITCODE -ne 0) { throw \"Startup map generation failed:", script)
        self.assertIn("if (-not $editorCompiledForStartupMap) {", script)
        self.assertLess(script.index("Preparing Moonfall startup map with Unreal Editor"),
                        script.index("if (-not (Test-Path -LiteralPath $startupMap -PathType Leaf))"))
        self.assertIn("if map_file.exists():", generator)
        self.assertIn("if map_exists:", generator)
        self.assertIn("levels.save_current_level()", generator)

    def test_progression_declared_and_defined(self):
        for name in ("AwardExperience", "AwardEquipmentDrop", "RewardPerfectDodge"):
            self.assertIn(name + "(", self.hero_h)
            self.assertIn("AMoonfallHeroPawn::" + name + "(", self.hero_cpp)

    def test_boss_health_and_attack_warning_contract(self):
        for name in ("BossMaxHealth", "BossWarningEndTime", "BossPhase"):
            self.assertIn(name, self.enemy_h)
            self.assertIn("Boss->" + name, self.hud)
        self.assertIn("void AMoonfallEnemy::BeginPlay()", self.enemy_cpp)
        self.assertIn("Hero->SpawnGroundEquipmentDrop", self.enemy_cpp)

    def test_death_closes_inventory_overlay(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("if (Health <= 0.f) {", damage)
        self.assertIn("EndSprint();", damage)
        self.assertIn("EndGuard();", damage)
        self.assertIn("bInventoryOpen = false;", damage)
        self.assertLess(damage.index("EndSprint();"), damage.index("EndGuard();"))
        self.assertLess(damage.index("if (Health <= 0.f) {"), damage.index("bInventoryOpen = false;"))

    def test_death_closes_options_and_inventory_overlays(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        defeat = damage.split("if (Health <= 0.f) {", 1)[1].split("if (!bReduceMotion)", 1)[0]
        self.assertIn("bInventoryOpen = false;", defeat)
        self.assertIn("bOptionsOpen = false;", defeat)
        self.assertLess(defeat.index("EndGuard();"), defeat.index("bOptionsOpen = false;"))

    def test_keyboard_controller_inventory_overlay_navigation_without_confirm_equip(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        for binding in ('ActionName="Inventory",Key=B', 'ActionName="Inventory",Key=I',
                        'ActionName="Inventory",Key=Gamepad_Special_Left'):
            self.assertIn(binding, inputs)
        self.assertIn("bool bInventoryOpen = false;", self.hero_h)
        self.assertIn("int32 InventorySelection = 0;", self.hero_h)
        self.assertIn("void ToggleInventory();", self.hero_h)
        self.assertIn("void EquipSelectedInventoryItem();", self.hero_h)
        self.assertIn('BindAction(TEXT("Inventory"), IE_Pressed', self.hero_cpp)
        self.assertNotIn('BindAction(TEXT("InventoryConfirm"), IE_Pressed', self.hero_cpp)
        toggle = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleInventory()", 1)[1].split(
            "void AMoonfallHeroPawn::AdjustOption", 1)[0]
        self.assertIn("bInventoryOpen = !bInventoryOpen;", toggle)
        self.assertIn("EquipInventoryItem(InventorySelection);", toggle)
        self.assertIn("if (bInventoryOpen) {", toggle)
        self.assertIn("ToggleInventory(); // Same cleanup path as the mouse close button.", toggle)
        self.assertIn("InventorySelection = DisplayOrder[FMath::Clamp(CurrentRow - 1, 0, DisplayOrder.Num() - 1)];", toggle)
        self.assertIn("InventorySelection = DisplayOrder[FMath::Clamp(CurrentRow + 1, 0, DisplayOrder.Num() - 1)];", toggle)
        self.assertIn("if (bInventoryOpen) {", toggle)
        self.assertIn("EquipRightHandFavorite(", toggle)
        self.assertNotIn("void AMoonfallHeroPawn::InventoryConfirm()", self.hero_cpp)
        self.assertNotIn("void InventoryConfirm();", self.hero_h)
        self.assertNotIn('ActionName="InventoryConfirm"', inputs)
        self.assertIn("if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid() || !FMath::IsFinite(Value)) return;", self.hero_cpp)
        self.assertIn("bOptionsOpen || bInventoryOpen || bAtlasOpen || !GetWorld()", self.hero_cpp)
        self.assertIn("if (Hero->bInventoryOpen)", self.hud)
        self.assertIn("const int32 PerPage = Hero->GetInventoryVisibleRows();", self.hud)
        self.assertIn("Hero->InventoryItemCodes[Index]", self.hud)
        self.assertIn('TEXT("%s | %d-%d/%d")', self.hud)
        self.assertIn("const int32 Count = DisplayOrder.Num();", self.hud)
        self.assertIn("PageEnd, Count)", self.hud)
        self.assertIn("DrawCurrencyStrip(Left+18.f,Top+PanelHeight-17.f", self.hud)
        self.assertIn('TEXT("Salvage ")', self.hud)
        self.assertIn("FormatAmount(Hero->Salvage)", self.hud)
        self.assertIn("if (Count > PerPage)", self.hud)
        self.assertIn("const float ThumbHeight = FMath::Max(14.f, TrackHeight * PerPage / Count);", self.hud)
        self.assertIn("const float ThumbY = TrackY + (TrackHeight - ThumbHeight) * PageStart / MaxStart;", self.hud)
        self.assertIn("Hero->EquippedWeaponCode", self.hud)
        self.assertIn("Hero->EquippedArmorCode", self.hud)
        self.assertIn("Hero->EquippedAccessoryCode", self.hud)
        self.assertIn("C/A: stats   P: spell book / Y   J/R3: atlas   B/I/Select/Esc: close", self.hud)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_diablo_style_ground_loot_requires_explicit_pickup(self):
        import re
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        ground_h = (ROOT / "MoonfallGroundLoot.h").read_text(encoding="utf-8")
        ground_cpp = (ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8")
        self.assertIn("Hero->SpawnGroundEquipmentDrop(bElite, bBoss, GetActorLocation());", self.enemy_cpp)
        self.assertNotIn("Hero->AwardEquipmentDrop(", self.enemy_cpp)
        for action in ('ActionName="PickupLoot",Key=F', 'ActionName="ControllerLootOrSalvage",Key=Gamepad_FaceButton_Left'):
            self.assertIn(action, inputs)
        self.assertIn('BindAction(TEXT("PickupLoot"), IE_Pressed', self.hero_cpp)
        self.assertIn("void PickupNearestGroundLoot();", self.hero_h)
        self.assertIn("void SpawnGroundEquipmentDrop(", self.hero_h)
        self.assertIn("bool CollectGroundEquipmentCode(int32 ItemCode);", self.hero_h)
        spawn = self.hero_cpp.split("void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(", 1)[1].split(
            "void AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[0]
        self.assertIn("RollEquipmentCode(bEliteEnemy, bBossEnemy)", spawn)
        self.assertIn("const int32 DropCount = bBossEnemy ? 3 : (bEliteEnemy ? 2 : 1);", spawn)
        self.assertIn("for (int32 Drop = 0; Drop < DropCount; ++Drop)", spawn)
        self.assertIn("Spread * FMath::Cos(Angle)", spawn)
        self.assertIn("Spread * FMath::Sin(Angle)", spawn)
        self.assertIn("SpawnActor<AMoonfallGroundLoot>", spawn)
        self.assertIn("RegisterPersistentEquipmentDrops(Drops,static_cast<int32>(Reward))", spawn)
        self.assertIn("RollRuneDrop(Source,Level", spawn)
        self.assertIn("Loot->InitializeLoot(Record.ItemCode);", spawn)
        self.assertIn("FGuid::NewGuid()", spawn)
        pickup = self.hero_cpp.split("void AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[1].split(
            "void AMoonfallHeroPawn::EquipBestInventoryAction()", 1)[0]
        self.assertIn("bOptionsOpen || bInventoryOpen", pickup)
        self.assertIn("if(!MoonfallLootPickup::TryReachDistance(Delta.X,Delta.Y,Delta.Z,DistanceSq))continue;", pickup)
        self.assertIn("TActorIterator<AMoonfallGroundLoot>", pickup)
        self.assertIn("Loot->TryCollect()", pickup)
        collect = self.hero_cpp.split("bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[1].split(
            "void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(", 1)[0]
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(ItemCode,MoonfallEquipmentLayout::ActiveSlotCount,", collect)
        self.assertIn("InventoryItemCodes.Add(ItemCode);", collect)
        self.assertNotIn("EquippedCode =", collect)
        self.assertNotIn("Salvage =", collect)
        # Failed save operations must roll back the just-added entry, while
        # successful pickups never clean up or auto-salvage inventory items.
        self.assertIn("if (!SaveWorldProgress()) {", collect)
        failed_save = collect.split("if (!SaveWorldProgress()) {", 1)[1].split("return false;", 1)[0]
        self.assertIn("InventoryItemCodes.RemoveAt(AddedIndex);", failed_save)
        self.assertEqual(collect.count("InventoryItemCodes.RemoveAt("), 2)  # invalid reward or failed disk write
        self.assertIn("PrimaryActorTick.bCanEverTick = false;", ground_cpp)
        self.assertIn("CreateDefaultSubobject<UTextRenderComponent>", ground_cpp)
        self.assertIn("CreateDefaultSubobject<UStaticMeshComponent>", ground_cpp)
        self.assertIn("SetTextRenderColor(QualityColor);", ground_cpp)
        self.assertIn("if (bCollected || ItemCode <= 0 || IsActorBeingDestroyed()) return false;", ground_cpp)
        self.assertIn("Hero->CollectGroundEquipmentCode(ItemCode)", ground_cpp)
        self.assertLess(ground_cpp.split("bool AMoonfallGroundLoot::TryCollect()", 1)[1].index("Hero->CollectGroundEquipmentCode(ItemCode)"), ground_cpp.split("bool AMoonfallGroundLoot::TryCollect()", 1)[1].index("Destroy();"))
        self.assertIn("ItemCode = 0;", ground_h)
        self.assertNotIn("SetLifeSpan(", ground_cpp)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_inventory_wheel_scrolls_viewport_without_equipping_or_zooming(self):
        self.assertIn("int32 InventoryViewStart = 0;", self.hero_h)
        zoom_in = self.hero_cpp.split("void AMoonfallHeroPawn::ZoomCameraIn()", 1)[1].split("\n}", 1)[0]
        zoom_out = self.hero_cpp.split("void AMoonfallHeroPawn::ZoomCameraOut()", 1)[1].split("\n}", 1)[0]
        for zoom in (zoom_in, zoom_out):
            self.assertIn("bInventoryOpen && !bCharacterStatsOpen", zoom)
            self.assertIn("InventoryViewStart =", zoom)
            self.assertNotIn("InventorySelection =", zoom)
            self.assertNotIn("EquipInventoryItem(", zoom)
            self.assertLess(zoom.index("InventoryViewStart ="), zoom.index("CameraDistance ="))
        self.assertIn("InventoryViewStart = FMath::Max(0, FMath::Min(InventoryViewStart", zoom_in)
        self.assertIn("InventoryViewStart + 1", zoom_out)
        self.assertIn("KeepInventorySelectionVisible();", self.hero_cpp)
        self.assertIn("FMath::Clamp(Hero->InventoryViewStart, 0, FMath::Max(0, Count - PerPage))", self.hud)
        self.assertIn("const int32 PageEnd = FMath::Min(Count, PageStart + PerPage);", self.hud)
        self.assertIn("Hero->InventoryItemCodes[Index]", self.hud)

    def test_inventory_drag_cancels_when_scrollbar_disappears(self):
        drag = self.hero_cpp.split("bool AMoonfallHeroPawn::ScrollInventoryToMouseTrack()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (Count <= Rows) {", drag)
        self.assertIn("bInventoryScrollbarDragging = false;", drag)
        self.assertIn("InventoryViewStart = 0;", drag)
        self.assertLess(drag.index("if (Count <= Rows) {"), drag.index("bInventoryScrollbarDragging = true;"))

    def test_expanded_responsive_inventory_keeps_visible_selection_and_safe_bounds(self):
        rows = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetInventoryVisibleRows() const", 1)[1].split("\n}", 1)[0]
        selection = self.hero_cpp.split("void AMoonfallHeroPawn::KeepInventorySelectionVisible()", 1)[1].split("\n}", 1)[0]
        self.assertIn("FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f))", rows)
        self.assertIn("FMath::Clamp(FMath::FloorToInt((PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / 25.f), 2, 20)", rows)
        self.assertIn("FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f))", self.hud)
        self.assertIn("FMath::Min(720.f, FMath::Max(280.f, FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)))", self.hud)
        self.assertIn("const int32 PerPage = Hero->GetInventoryVisibleRows();", self.hud)
        self.assertIn("if (SelectedRow < InventoryViewStart)", selection)
        self.assertIn("SelectedRow >= InventoryViewStart + Rows", selection)
        self.assertIn("InventoryViewStart = SelectedRow - Rows + 1;", selection)
        self.assertIn("InventoryViewStart = FMath::Clamp(InventoryViewStart, 0, MaxStart);", selection)
        self.assertIn("GetInventoryDisplayOrder().Num() - GetInventoryVisibleRows()", self.hero_cpp)
        self.assertIn("Mouse wheel: scroll", self.hud)
        self.assertNotIn("InventoryItemCodes.Sort(", selection)
        self.assertNotIn("EquipInventoryItem(", selection)

    def test_inventory_uses_mouse_and_wheel_not_keyboard_paging(self):
        inputs = (ROOT.parents[2] / "MoonfallUnreal" / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        for action in ("InventoryPageUp", "InventoryPageDown", "InventoryFirst", "InventoryLast"):
            self.assertNotIn(f'ActionName="{action}"', inputs)
            self.assertNotIn(f'BindAction(TEXT("{action}")', self.hero_cpp)
            self.assertNotIn(f'void {action}();', self.hero_h)
        hit = self.hero_cpp.split("int32 AMoonfallHeroPawn::HitTestInventoryRow() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bOptionsOpen", hit)
        self.assertIn("PC->GetMousePosition(MouseX, MouseY)", hit)
        self.assertLess(hit.index("Rows <= 0 || InventoryItemCodes.IsEmpty()"), hit.index("/ Rows"))
        self.assertLess(hit.index("MouseY >= FirstY + Rows * Spacing"), hit.index("GetInventoryDisplayOrder()"))
        self.assertGreater(hit.index("MouseY >= FirstY + (End - Start) * Spacing"), hit.index("GetInventoryDisplayOrder()"))
        self.assertIn("const int32 Start = FMath::Clamp(InventoryViewStart", hit)
        self.assertIn("const int32 End = FMath::Min(Count, Start + Rows);", hit)
        self.assertIn("InventoryItemCodes.IsValidIndex(Order[DisplayPosition])", hit)
        left = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        right = self.hero_cpp.split("void AMoonfallHeroPawn::CastRightMouse()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (bInventoryOpen)", left)
        self.assertIn("if (HitIndex != INDEX_NONE) InventorySelection = HitIndex;", left)
        self.assertNotIn("EquipInventoryItem(", left)
        self.assertIn("if (bInventoryOpen)", right)
        self.assertIn("InventorySelection = HitIndex;", right)
        self.assertIn("EquipInventoryItem(HitIndex);", right)
        self.assertLess(right.index("if (HitIndex != INDEX_NONE)"), right.index("EquipInventoryItem(HitIndex);"))
        self.assertIn("PC->bShowMouseCursor = bInventoryOpen;", self.hero_cpp)
        self.assertIn("Mouse wheel: scroll", self.hud)
        self.assertIn("Left click: select", self.hud)
        self.assertIn("Right click: equip", self.hud)
        # Quest log has its own keyboard browsing controls, not bag paging.
        inventory_hud = self.hud.split("if(Hero->bQuestLogOpen) {", 1)[0] + self.hud.split(
            "// Wide illustrated Atlas inspired by ink-wash/hand-drawn cartography.", 1)[1]
        # The Options-only wait dialog has its own keyboard controls.
        wait_start = inventory_hud.index("if(Hero->bCelestialWaitOpen){")
        wait_end = inventory_hud.index("DrawText(bCompactOptions ? TEXT", wait_start)
        wait_hud = inventory_hud[wait_start:wait_end]
        self.assertIn("Home/End", wait_hud)
        self.assertIn("DrawLiveMenuHitCue();", wait_hud)
        inventory_hud = inventory_hud[:wait_start] + inventory_hud[wait_end:]
        self.assertNotIn("PgUp/PgDn", inventory_hud)
        self.assertNotIn("Home/End", inventory_hud)
        log = self.hud.split("if(Hero->bQuestLogOpen) {", 1)[1].split(
            "// Wide illustrated Atlas inspired by ink-wash/hand-drawn cartography.", 1)[0]
        self.assertIn("PgUp/PgDn", log)
        self.assertIn("GetTrackedQuestMask()", log)
        self.assertIn("ToggleSelectedQuestTracking()", left)

    def test_resident_dialogue_entry_validates_player_without_forcing_motion_stop(self):
        for method in ("OpenFocusedResidentContext", "CastRightMouse"):
            body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method + "()", 1)[1].split("\n}", 1)[0]
            entry = body.index("FocusedResident = Resident;")
            validation = body.index("Resident->CanHeroInteract(this)")
            for action in ("DodgeBuffer.Clear();", "SwordBuffer.Clear();"):
                self.assertLess(validation, body.index(action))
                self.assertLess(body.index(action), entry)
            for action in ("StopJumping();", "StopMovementImmediately();", "EndSprint();", "EndGuard();"):
                self.assertNotIn(action, body)
            self.assertLess(entry, body.index("OnResidentContextOpened("))
            self.assertIn("!FMath::IsFinite(Health)", body[:validation])
            self.assertIn("IsActorBeingDestroyed()", body[:validation])

    def test_controller_inventory_dpad_selects_without_confirm_equip(self):
        inputs = (ROOT.parents[2] / "MoonfallUnreal" / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        self.assertIn('ActionName="ResidentContext",Key=Gamepad_DPad_Up', inputs)
        self.assertIn('BindAction(TEXT("ResidentContext"), IE_Pressed', self.hero_cpp)
        resident_up = self.hero_cpp.split("void AMoonfallHeroPawn::OpenFocusedResidentContext()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (bOptionsOpen || bInventoryOpen || bAtlasOpen) { OptionsUp(); return; }", resident_up)
        self.assertIn('ActionName="OptionsDown",Key=Gamepad_DPad_Down', inputs)
        self.assertNotIn('ActionName="InventoryConfirm"', inputs)
        self.assertIn('ActionName="ControllerMoralityPower",Key=Gamepad_FaceButton_Top', inputs)
        self.assertIn('ActionName="RacePower",Key=T', inputs)
        up = self.hero_cpp.split("void AMoonfallHeroPawn::OptionsUp()", 1)[1].split("\n}", 1)[0]
        down = self.hero_cpp.split("void AMoonfallHeroPawn::OptionsDown()", 1)[1].split("\n}", 1)[0]
        left = self.hero_cpp.split("void AMoonfallHeroPawn::OptionsLeft()", 1)[1].split("\n}", 1)[0]
        right = self.hero_cpp.split("void AMoonfallHeroPawn::OptionsRight()", 1)[1].split("\n}", 1)[0]
        for nav in (up, down):
            self.assertIn("if (bInventoryOpen)", nav)
            self.assertIn("InventorySelection =", nav)
            self.assertIn("KeepInventorySelectionVisible();", nav)
        for horizontal in (left, right):
            self.assertIn("if (bInventoryOpen) {", horizontal)
            self.assertIn("!bCharacterStatsOpen && !bOptionsOpen", horizontal)
            self.assertIn("EquipRightHandFavorite(", horizontal)
            # D-pad selects spell/weapon favorites only, never equips a
            # highlighted gear item or bypasses the inventory's confirm action.
            self.assertNotIn("EquipSelectedInventoryItem()", horizontal)
            self.assertNotIn("EquipInventoryItem(", horizontal)
        self.assertNotIn("InventoryConfirm()", self.hero_cpp)

    def test_mouse_sort_is_visual_only_and_safe_with_controller_selection(self):
        sort = self.hero_cpp.split("TArray<int32> AMoonfallHeroPawn::GetInventoryDisplayOrder() const", 1)[1].split("\n}", 1)[0]
        button = self.hero_cpp.split("bool AMoonfallHeroPawn::HitTestInventorySortButton() const", 1)[1].split("\n}", 1)[0]
        left = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        right = self.hero_cpp.split("void AMoonfallHeroPawn::CastRightMouse()", 1)[1].split("\n}", 1)[0]
        selection = self.hero_cpp.split("void AMoonfallHeroPawn::KeepInventorySelectionVisible()", 1)[1].split("\n}", 1)[0]
        self.assertIn("int32 InventorySortMode = 0;", self.hero_h)
        self.assertIn("GetInventoryDisplayOrder() const;", self.hero_h)
        self.assertIn("TArray<int32> Order;", sort)
        self.assertIn("Order.Sort([this,&Keys](int32 A, int32 B)", sort)
        self.assertIn("if (InventorySortMode == 1)", sort)
        self.assertIn("if (SlotA != SlotB)", sort)
        self.assertIn("FullInventorySortSlot(Decoded,MoonfallEquipmentLayout::ActiveSlotCount)", sort)
        self.assertIn("for(const int32 Index:Order)", sort)
        self.assertIn("Keys.SetNum(Count)", sort)
        self.assertEqual(sort.count("DecodeFullItem("), 1)
        self.assertIn("DecodeFullItem(InventoryItemCodes[Index])", sort)
        self.assertLess(sort.index("DecodeFullItem("), sort.index("Order.Sort("))
        self.assertNotIn("DecodeFullItem(", sort.split("Order.Sort(", 1)[1])
        self.assertIn("const FSortKey& KA=Keys[A]", sort)
        self.assertIn("const FSortKey& KB=Keys[B]", sort)
        self.assertIn('&&MoonfallEquipmentLayout::IsRingSlot(SelectedSlot)?TEXT("Ring"):SelectedSlot==0?*Hero->GetWeaponItemLabel(SelectedCode):InventorySlotNames[SelectedSlot]', self.hud)
        self.assertIn("return A < B;", sort)
        self.assertIn("if(CachedInventoryOrderRevision==EquipmentInventoryRevision", sort)
        self.assertNotIn("if (InventorySortMode == 0&&InventoryRarityFilter==-1&&InventorySearchText.IsEmpty()) return Order;", sort)
        self.assertEqual(sort.count("return Order;"), 1)
        self.assertIn("CachedInventoryOrderMode==InventorySortMode", sort)
        self.assertIn("CachedInventoryFilter==InventoryRarityFilter", sort)
        self.assertIn("if(MatchesInventoryFilter(Index))Order.Add(Index)",sort)
        self.assertIn("CachedInventoryOrderSource==InventoryItemCodes", sort)
        self.assertLess(sort.index("return CachedInventoryOrder;"), sort.index("Order.Sort("))
        self.assertLess(sort.index("Order.Sort("), sort.index("CachedInventoryOrder=Order;"))
        self.assertIn("CachedInventoryOrderSource=InventoryItemCodes", sort)
        self.assertIn("CachedInventoryOrderMode=InventorySortMode", sort)
        dirty = self.hero_cpp.split("void AMoonfallHeroPawn::MarkEquipmentInventoryDirty()", 1)[1].split("\n}", 1)[0]
        self.assertIn("CachedInventoryOrderRevision=0;", dirty)
        self.assertIn("mutable TArray<int32> CachedInventoryOrderSource;", self.hero_h)
        for forbidden in ("InventoryItemCodes.Sort(", "InventoryItemCodes.RemoveAt(", "EquipInventoryItem(", "SaveWorldProgress("):
            self.assertNotIn(forbidden, sort)
        self.assertIn("const int32 DisplaySelection = Visible.Find(InventorySelection);", selection)
        self.assertEqual(selection.count("GetInventoryDisplayOrder()"), 1)
        self.assertIn("const TArray<int32> DisplayOrder = Hero->GetInventoryDisplayOrder();", self.hud)
        self.assertIn("const int32 Index = DisplayOrder[DisplayPosition];", self.hud)
        self.assertIn("const float Y = Top + 145.f + (DisplayPosition - PageStart) * RowSpacing;", self.hud)
        self.assertIn("const float SortWidth = PanelWidth < 550.f ? 105.f : 172.f;", button)
        self.assertIn("const float SortY = Top + 14.f;", button)
        self.assertIn("const float SortY = Top + 14.f;", self.hud)
        self.assertIn("SORT: QUALITY", self.hud)
        self.assertIn("SORT: SLOT", self.hud)
        self.assertIn("if (HitTestInventorySortButton())", left)
        self.assertIn("InventorySortMode = (InventorySortMode + 1) % 3;", left)
        self.assertLess(left.index("if (HitTestInventorySortButton())"), left.index("HitTestInventoryRow()"))
        self.assertIn("if (HitTestInventorySortButton()) {CycleInventoryRarityFilter();return;}", right)
        self.assertNotIn("EquipInventoryItem(", button)
        self.assertIn("InventoryItemCodes.IsValidIndex(Order[DisplayPosition])", self.hero_cpp)

    def test_inventory_text_search_is_transient_and_modal(self):
        hero = self.hero_cpp
        match = hero.split("bool AMoonfallHeroPawn::MatchesInventoryFilter(", 1)[1].split("\n}", 1)[0]
        order = hero.split("TArray<int32> AMoonfallHeroPawn::GetInventoryDisplayOrder()", 1)[1].split("\n}", 1)[0]
        opening = hero.split("void AMoonfallHeroPawn::OpenInventorySearch()", 1)[1].split("\n}", 1)[0]
        closing = hero.split("void AMoonfallHeroPawn::CloseInventorySearch()", 1)[1].split("\n}", 1)[0]
        setter = hero.split("void AMoonfallHeroPawn::SetInventorySearchText(", 1)[1].split("\n}", 1)[0]
        self.assertIn("InventorySearchText.ParseIntoArrayWS(ParsedInventorySearchTerms)", match)
        self.assertIn("ParsedInventorySearchText!=InventorySearchText", match)
        self.assertIn("ParsedInventorySearchText=InventorySearchText;", match)
        self.assertIn("ESearchCase::IgnoreCase", match)
        self.assertIn("CachedInventorySearchText==InventorySearchText", order)
        self.assertIn("CachedInventorySearchText=InventorySearchText;", order)
        self.assertIn("FInputModeUIOnly Mode;", opening)
        self.assertIn("Commit==ETextCommit::OnEnter", opening)
        self.assertIn("Commit==ETextCommit::OnCleared", opening)
        self.assertIn("WeakEditor.Pin()", opening)
        for label in ("Apply", "Clear", "Cancel"):
            self.assertIn(f'TEXT("{label}")', opening)
        self.assertIn("Hero->SetInventorySearchText(FString());", opening)
        self.assertIn("Term.Equals(Rarities[Item.Rarity],ESearchCase::IgnoreCase)", match)
        self.assertIn('Term.Equals(FString::Printf(TEXT("T%d"),Item.Tier)', match)
        self.assertIn('Term.Equals(TEXT("tier"),ESearchCase::IgnoreCase)', match)
        self.assertIn("ParsedInventorySearchTerms[++TermIndex]!=FString::FromInt(Item.Tier)", match)
        self.assertIn("Term.Equals(Traits[Item.Trait],ESearchCase::IgnoreCase)", match)
        self.assertEqual(hero.count("static const TCHAR* Slots[]="), 1)
        for method in ("GetMerchantSaleItemText", "GetMerchantTradeItemText", "GetVaultSelectionText"):
            display = hero.split("FString AMoonfallHeroPawn::"+method+"()",1)[1].split("\n}",1)[0]
            self.assertIn("InventoryDisplay::Describe(", display)
        self.assertLess(closing.index("InventorySearchOverlay.Reset()"), closing.index("RemoveViewportWidgetContent"))
        self.assertIn("FInputModeGameOnly()", closing)
        self.assertIn("Text.Left(64).TrimStartAndEnd()", setter)
        self.assertIn("KeepInventorySelectionVisible();", setter)
        self.assertNotIn("SaveWorldProgress", setter)
        self.assertIn("if (HitTestInventorySearchButton()) {OpenInventorySearch();return;}", hero)
        self.assertIn("F9/L3: SEARCH", self.hud)
        route = hero.split("void AMoonfallHeroPawn::ControllerSprintOrSearch()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if(bInventoryOpen)", route)
        self.assertIn("if(HasRingNavigationFocus())return;", route)
        self.assertIn("bRuneSearchPress=true;", route)
        self.assertLess(route.index("bRuneSearchPress=true;"), route.index("BeginSprint();"))
        release = hero.split("void AMoonfallHeroPawn::ControllerSprintOrSearchRelease()", 1)[1].split("\n}", 1)[0]
        self.assertIn("OpenInventorySearch();", release)
        self.assertIn("ToggleRunePanel();return;", release)
        self.assertLess(release.index("ToggleRunePanel();return;"), release.index("OpenInventorySearch();"))
        self.assertIn("Mode.SetWidgetToFocus(FirstPreset)", opening)
        for preset in ("Ring", "Weapon", "Armor"):
            self.assertIn(f'ApplyPreset(TEXT("{preset}"))', opening)
        for rarity, value in (("All", -1), ("Common", 0), ("Uncommon", 1), ("Rare", 2),
                              ("Epic", 3), ("Emerald", 4), ("Legendary", 5)):
            self.assertIn(f'RarityButton(TEXT("{rarity}"),{value})', opening)
        direct = hero.split("void AMoonfallHeroPawn::SetInventoryRarityFilter(", 1)[1].split("\n}", 1)[0]
        reset = hero.split("void AMoonfallHeroPawn::ResetInventoryFilters()", 1)[1].split("\n}", 1)[0]
        self.assertIn("Rarity< -1||Rarity>5", direct)
        self.assertIn("InventoryRarityFilter=Rarity;", direct)
        self.assertIn("InventoryRarityFilter=-1;", reset)
        self.assertIn("InventorySearchText.Reset();", reset)
        for body in (direct, reset):
            self.assertIn("KeepInventorySelectionVisible();", body)
            self.assertIn("CanOpenInventorySearch()", body)
            self.assertNotIn("SaveWorldProgress", body)

    def test_no_implicit_reselection_after_inventory_transaction(self):
        hero = self.hero_cpp
        opening = hero.split("void AMoonfallHeroPawn::ToggleInventory()", 1)[1].split("\n}", 1)[0]
        click = hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        sort = click.split("if (HitTestInventorySortButton())", 1)[1].split("return;", 1)[0]
        up = hero.split("void AMoonfallHeroPawn::OptionsUp()", 1)[1].split("\n}", 1)[0]
        self.assertIn("ReconcileCraftedInventorySelection();", opening)
        self.assertNotIn("InventorySelection = FMath::Clamp", opening)
        self.assertIn("ReconcileCraftedInventorySelection();", sort)
        self.assertIn("CurrentRow==0||DisplayOrder.IsEmpty()", up)
        self.assertNotIn("CurrentRow<=0&&CanFocusRingNavigation()", up)

    def test_committed_bag_removal_preserves_selection_identity(self):
        hero = self.hero_cpp
        helper = hero.split("void AMoonfallHeroPawn::ReconcileRemovedInventorySelection(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if(RemovedIndex!=INDEX_NONE)", helper)
        self.assertIn("if(InventorySelection==RemovedIndex)InventorySelection=INDEX_NONE;", helper)
        self.assertIn("else if(InventorySelection>RemovedIndex)--InventorySelection;", helper)
        self.assertIn("ReconcileCraftedInventorySelection();", helper)
        for method, call in (("SellMerchantItem", "ReconcileRemovedInventorySelection(Index);"),
                             ("ChooseVaultAction", "ReconcileRemovedInventorySelection(bVaultWithdraw?INDEX_NONE:Index);"),
                             ("TradeCompanionGear", "ReconcileRemovedInventorySelection(Index);"),
                             ("BuyMerchantItem", "ReconcileCraftedInventorySelection();")):
            body = hero.split("bool AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            self.assertLess(body.index("SaveWorldProgress()"), body.index(call))

    def test_world_discovery_rejects_overlapping_transactions(self):
        for method, mutation in (("DiscoverShrine", "DiscoveredShrineIds.Add("),
                                 ("MarkDungeonBossDefeated", "DefeatedDungeonBossMask |="),
                                 ("DiscoverDungeonEntrance", "DiscoveredDungeonMask |="),
                                 ("GetOrCreateDungeonTreasureCode", "DungeonTreasureStates.SetNumZeroed(")):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for guard in ("!HasAuthority()", "bWorldProgressSaveInProgress", "bMerchantSaleInProgress",
                          "bEquipmentCraftInProgress", "bEquipBestInProgress", "bTalentAllocationInProgress"):
                self.assertLess(body.index(guard), body.index(mutation))
        boss = self.hero_cpp.split("AMoonfallHeroPawn::MarkDungeonBossDefeated(", 1)[1].split("\n}", 1)[0]
        callbacks = boss.split("OnDungeonBossVictory(Zone, Dungeon, SalvageEarned);", 1)[1]
        self.assertEqual(callbacks.count("if (IsActorBeingDestroyed() || !GetWorld()) return true;"), 2)

    def test_character_progression_rejects_partial_transactions(self):
        for method, mutation in (("ChooseRace", "RaceId = NewRaceId"),
                                 ("ActivateRacePower", "switch (RaceId)"),
                                 ("CommitTalentAllocation", "TalentRanks = Candidate")):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for guard in ("!HasAuthority()", "bWorldProgressSaveInProgress", "bMerchantSaleInProgress",
                          "bEquipmentCraftInProgress", "bEquipBestInProgress", "bTalentAllocationInProgress"):
                self.assertLess(body.index(guard), body.index(mutation))
        power = self.hero_cpp.split("AMoonfallHeroPawn::ActivateRacePower(", 1)[1].split("\n}", 1)[0]
        for resource in ("RacePowerReadyAt", "RacePowerActiveUntil", "Mana", "Stamina", "MaxHealth"):
            self.assertLess(power.index("!FMath::IsFinite(" + resource + ")"), power.index("switch (RaceId)"))

    def test_social_progression_rejects_partial_transactions(self):
        for method, mutation in (("ChangeFactionReputation", "FactionReputation.Add("),
                                 ("ChangeResidentBond", "ResidentBonds.Add("),
                                 ("AcceptResidentQuest", "ResidentQuestStates.Add("),
                                 ("CompleteResidentQuest", "Salvage -= Cost"),
                                 ("CommitCompanionParty", "CompanionParty=Next"),
                                 ("CommitCompanionProfile", "CompanionProfiles.Remove(")):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for guard in ("!HasAuthority()", "bWorldProgressSaveInProgress", "bWorldProgressLoadInProgress",
                          "bMerchantSaleInProgress", "bEquipmentCraftInProgress", "bEquipBestInProgress",
                          "bTalentAllocationInProgress"):
                self.assertLess(body.index(guard), body.index(mutation))
            self.assertIn("SaveWorldProgress()", body)

    def test_save_load_authority_and_reentry_guards(self):
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split("\n}", 1)[0]
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split("\n}", 1)[0]
        self.assertIn("bool bWorldProgressSaveInProgress = false;", self.hero_h)
        self.assertIn("!HasAuthority() || bWorldProgressSaveInProgress || bEquipBestInProgress", save)
        self.assertLess(save.index("SaveGuard(bWorldProgressSaveInProgress,true)"), save.index("SaveGameToSlot"))
        self.assertIn("!HasAuthority() || bWorldProgressSaveInProgress", load)
        self.assertLess(load.index("bWorldProgressSaveInProgress"), load.index("LoadGameFromSlot"))
        self.assertIn('TEXT("MoonfallMasteryPreviewWorldV1")', self.hero_cpp)
        self.assertIn('TEXT("MoonfallPersistentWorldV1")', self.hero_cpp)
        self.assertIn("MoonfallMasterySave::Read(*Save,LoadedMastery)", load)
        self.assertIn("Save->SkillMasteryVersion!=0", load)
        self.assertIn("!MasteryMode->bMasteryLedgerRestored", load)
        self.assertLess(load.index("MoonfallMasterySave::Read(*Save,LoadedMastery)"), load.index("MasteryMode->MasterySessionLedger=LoadedMastery"))
        self.assertNotIn("|| bTalentAllocationInProgress", save.split("SaveGuard", 1)[0])
        self.assertNotIn("bMerchantSaleInProgress", save.split("SaveGuard", 1)[0])

    def test_mastery_preview_identifies_isolated_save(self):
        panel = self.hud.split('TEXT("CHARACTER MASTERY")', 1)[1].split("struct FSkillRow", 1)[0]
        self.assertIn('TEXT("ISOLATED PREVIEW SAVE | bonuses active")', panel)

    def test_recovered_resident_dialogue_is_read_only(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text(encoding="utf-8")
        talk = npc.split("bool AMoonfallWorldNPC::TryTalk(", 1)[1].split("LastSpokenLine = Reaction;", 1)[0]
        self.assertLess(talk.index('Disposition==TEXT("Friendly")'), talk.index("SupportsResidentContract"))
        recovered = talk.split("// Only the actual recruited companion", 1)[1]
        for token in ("GetLocalCompanionForHero(Hero)==this", "Bond>=60", "bCompanionDowned",
                      "EMoonfallCompanionStance::Hold", "EMoonfallCompanionStance::Passive",
                      "EMoonfallCompanionStance::Follow", "GetTotalDefeatedDungeonBosses()",
                      "GetTotalDiscoveredDungeons()", "!Hero->IsRecentlyInCombatForAmbientAI()",
                      "!bWarningSpoken&&!bMemorySpoken", "RegionalDanger>=65&&RegionalDanger<=100"):
            self.assertIn(token, recovered)
        for mutation in ("ChangeResidentBond(", "SetLocalCompanionStance(", "SetLocalCompanionRole(",
                         "AwardExperience(", "SaveWorldProgress("):
            self.assertNotIn(mutation, recovered)

    def test_mastery_agility_jump_bonus_is_grounded_and_scoped(self):
        jump = self.hero_cpp.split("void AMoonfallHeroPawn::CheckJumpInput(", 1)[1].split("void AMoonfallHeroPawn::TryJump(", 1)[0]
        for guard in ("bPressedJump", "IsValid(Movement)", "Movement->IsMovingOnGround()",
                      "FMath::IsFinite(Movement->JumpZVelocity)", "!bWorldProgressSaveInProgress",
                      "SkillMasteryBonus(MoonfallSkillMastery::Skill::Agility)", "FMath::IsFinite(Boosted)"):
            self.assertLess(jump.index(guard), jump.index("TGuardValue<float> ScopedJumpVelocity"))
        self.assertLess(jump.index("TGuardValue<float> ScopedJumpVelocity"), jump.index("Super::CheckJumpInput(DeltaTime)"))
        self.assertNotIn("AirDash", jump)

    def test_mastery_passive_effects_remain_preview_owned(self):
        pawn = self.hero_cpp
        accessor = pawn.split("float AMoonfallHeroPawn::SkillMasteryBonus(", 1)[1].split("void AMoonfallHeroPawn::AwardConfirmedSkillMastery(", 1)[0]
        self.assertIn("GetMasteryPreviewOwner()", accessor)
        self.assertIn("Mode?MoonfallSkillMastery::PassiveBonusBps(Mode->MasterySessionLedger,Skill)*0.0001f:0.f", accessor)
        for effect in ("Survival", "Arcane", "Swordsmanship", "Strength"):
            self.assertIn("(1.f+SkillMasteryBonus(MoonfallSkillMastery::Skill::"+effect+"))", pawn)
        self.assertIn("DamageAfterGuard *= 0.4f;", pawn)
        self.assertNotIn("SkillMasteryBonus(MoonfallSkillMastery::Skill::Defense)", pawn)

    def test_mastery_preview_confirmed_action_guards(self):
        owner = self.hero_cpp.split("AMoonfallHeroPawn::GetMasteryPreviewOwner()", 1)[1].split("\n}", 1)[0]
        for guard in ("HasAuthority()", "IsLocallyControlled()", "GetPlayerPawn(this,0)!=this",
                      "bWorldProgressInitialized", "bWorldProgressLoadInProgress",
                      "bPersistentSaveWritesBlocked", "MasteryPreviewMode(GetWorld())"):
            self.assertIn(guard, owner)
        self.assertIn("HealthBeforeSpell>0.f&&Enemy->Health<=0.f", self.hero_cpp)
        self.assertIn("bResolvedSwordKill&&HealthBefore>0.f", self.hero_cpp)
        self.assertEqual(self.hero_cpp.count("AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::CompletedCraft)"), 3)
        self.assertNotIn("AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::SuccessfulDefense)", self.hero_cpp)
        for callback in ("Crafted", "Reforged", "Ascended"):
            end = self.hero_cpp.index("OnEquipment" + callback + "(NewCode, Cost)")
            start = self.hero_cpp.rfind("Salvage -= Cost;", 0, end)
            self.assertGreaterEqual(start, 0)
            self.assertIn("AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::CompletedCraft)", self.hero_cpp[start:end])

    def test_character_presentation_preview_is_bounded_and_read_only(self):
        from pathlib import Path
        hud = (Path(__file__).resolve().parent.parent / "MoonfallUnreal/Source/MoonfallUnreal/MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        body = hud.split("AMoonfallCombatHUD::UpdateCharacterPreview(", 1)[1].split("\n}", 1)[0]
        for token in ("GetSkeletalMeshAsset()", "ShowOnlyComponent(Mesh)", "PRM_UseShowOnlyList",
                      "bCaptureEveryFrame=false", "bCaptureOnMovement=false", "Now+0.25",
                      "384,576", "bReduceMotion", "NM_Standalone"):
            self.assertIn(token, body)
        for forbidden in ("SetSkeletalMesh", "SetMaterial(", "SetActorLocation", "SetActorRotation", "SpawnActor"):
            self.assertNotIn(forbidden, body)
        self.assertIn("if(!bPortraitSpace)ReleaseCharacterPreview()", hud)
        self.assertIn("MoonfallCharacterPresentation::Resolve", hud)
        self.assertIn("Profile.MasteryX", hud)
        self.assertIn("Profile.PortraitX", hud)
        self.assertIn("CharacterCapture->DestroyComponent()", hud)
        self.assertIn("Authored model unavailable", hud)
        self.assertIn("GetEquipmentLoadoutFingerprint()", body)
        self.assertIn("Hero->bReduceMotion&&!bLoadoutChanged&&!bPortraitViewDirty", body)
        self.assertIn("HandleCharacterPreviewPointer(this,MouseX,MouseY,ViewW,ViewH)", self.hero_cpp)
        self.assertIn("MoonfallCharacterPresentation::ViewButton(Profile,I)", hud)
        self.assertIn("B.BoxExtent.ContainsNaN()", body)

    def test_mastery_profile_uses_read_only_projection(self):
        from pathlib import Path
        hud = (Path(__file__).resolve().parent.parent / "MoonfallUnreal/Source/MoonfallUnreal/MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        profile = hud.split('TEXT("CHARACTER MASTERY")', 1)[1].split("// Character sheet is a read-only page.", 1)[0]
        for token in ("ISOLATED PREVIEW SAVE | bonuses active", "M::ProfileFor", "P.RequiredXP-P.RankXP",
                      "P.NextBps", "M::MaxRank", "GetRegionMasteryOrbCount", "GetCompletedMasteryTrails"):
            self.assertIn(token, profile)
        self.assertNotIn("M::Skill::Defense", profile)
        self.assertNotIn("TryAward(", profile)

    def test_mastery_orb_reconciliation_handles_late_possession(self):
        possession = self.hero_cpp.split("void AMoonfallHeroPawn::PossessedBy(", 1)[1].split("void AMoonfallHeroPawn::ReconcileMasteryOrbOverlaps(", 1)[0]
        schedule = "SetTimerForNextTick(this,&AMoonfallHeroPawn::ReconcileMasteryOrbOverlaps)"
        for guard in ("Super::PossessedBy(NewController)", "HasAuthority()", "bWorldProgressInitialized",
                      "IsMasteryCheckpointPreview()", "IsValid(NewController)", "NewController->IsPlayerController()"):
            self.assertLess(possession.index(guard), possession.index(schedule))
        reconcile = self.hero_cpp.split("void AMoonfallHeroPawn::ReconcileMasteryOrbOverlaps()", 1)[1].split("\n}", 1)[0]
        self.assertLess(reconcile.index("GetMasteryPreviewOwner()"), reconcile.index("TActorIterator<AMoonfallMasteryOrb>"))

    def test_mastery_orb_preview_is_bounded_and_deduplicated(self):
        body = self.hero_cpp.split("AMoonfallHeroPawn::TryCollectMasteryOrb(", 1)[1].split("\n}", 1)[0]
        for guard in ("GetMasteryPreviewOwner()", "IsRouteID(Region,Index)", "bWorldProgressSaveInProgress"):
            self.assertIn(guard, body)
        self.assertIn("TryCollectWithTrailReward", body)
        self.assertIn("SetTimerForNextTick(this,&AMoonfallHeroPawn::ReconcileMasteryOrbOverlaps)", self.hero_cpp)

    def test_enemy_projectile_rejects_invalid_deferred_initialization_and_impact(self):
        projectile = (ROOT / "MoonfallEnemyProjectile.cpp").read_text(encoding="utf-8")
        init = projectile.split("void AMoonfallEnemyProjectile::Initialize(", 1)[1].split("\n}", 1)[0]
        assignment = init.index("SourceEnemy=InSourceEnemy;")
        for guard in ("!HasAuthority()", "IsActorBeingDestroyed()", "bResolved", "SourceEnemy.IsValid()",
                      "HasActorBegunPlay()", "!GetWorld()", "!IsValid(Collision)",
                      "!IsValid(ProjectileMovement)", "!IsValid(Visual)", "!IsValid(ArcaneGlow)",
                      "TargetHero->IsActorBeingDestroyed()", "TargetHero->Health<=0.f",
                      "InSourceEnemy->Health<=0.f", "!InSourceEnemy->HasLiveEncounterParent()",
                      "SafeDirection.ContainsNaN()", "SafeDirection.IsNearlyZero()"):
            self.assertLess(init.index(guard), assignment)
        impact = projectile.split("void AMoonfallEnemyProjectile::ResolveHeroImpact(", 1)[1]
        damage = impact.index("Hero->ApplyMoonfallDamageFrom")
        for guard in ("IsActorBeingDestroyed()", "!GetWorld()", "Hero->GetWorld()!=GetWorld()",
                      "Enemy->GetWorld()!=GetWorld()", "!Enemy->HasLiveEncounterParent()",
                      "bResolved=true;"):
            self.assertLess(impact.index(guard), damage)

    def test_mastery_route_rejects_invalid_terrain_before_spawn(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        route = arena.split("SCENE_QUERY_STAT(MoonfallMasteryRoute)", 1)[1]
        trace = route.index("LineTraceSingleByChannel")
        self.assertLess(route.index("Origin.ContainsNaN()"), trace)
        self.assertLess(route.index("Origin.SizeSquared()>=1.0e14"), trace)
        overlap = route.index("OverlapBlockingTestByChannel")
        for guard in ("!Ground.IsValidBlockingHit()", "Ground.GetActor()!=this",
                      "Ground.ImpactPoint.ContainsNaN()", "Ground.ImpactNormal.ContainsNaN()",
                      "Ground.ImpactNormal.Z<0.7f"):
            self.assertLess(route.index(guard), overlap)
        self.assertLess(overlap, route.index("SpawnActorDeferred<AMoonfallMasteryOrb>"))

    def test_mastery_orb_retirement_rejects_invalid_ledger_and_components(self):
        orb = (ROOT / "MoonfallMasteryOrb.cpp").read_text(encoding="utf-8")
        body = orb.split("void AMoonfallMasteryOrb::CheckHeroAtSpawn(", 1)[1]
        lookup = body.index("MoonfallSkillMastery::IsCollected")
        for guard in ("!HasAuthority()", "!IsValid(PickupRange)",
                      "!PickupRange->IsRegistered()", "!MoonfallSkillMastery::Valid(*Ledger)",
                      "!MoonfallSkillMastery::IsRouteID(Region,Index)",
                      "bHiddenOrb!=(Index%MoonfallSkillMastery::OrbsPerTrail==3)"):
            self.assertLess(body.index(guard), lookup)
        award = body.index("Hero->TryCollectMasteryOrb")
        for guard in ("!IsValid(Capsule)", "!Capsule->IsRegistered()",
                      "!PickupRange->IsOverlappingComponent(Capsule)"):
            self.assertLess(body.index(guard), award)
        self.assertLess(award, body.index("bClaimed=true;"))

    def test_loot_transactions_reject_overlap_before_mutation(self):
        for method, mutation in (("AwardEquipmentDrop", "RollEquipmentCode("),
                                 ("CollectGroundEquipmentCodeImpl", "InventoryItemCodes.Add("),
                                 ("CollectPersistedGroundEquipmentCode", "PendingWorldLoot.RemoveAt("),
                                 ("RegisterPersistentEquipmentDrops", "PendingWorldLoot.Append(")):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for guard in ("!HasAuthority()", "bMerchantSaleInProgress", "bEquipmentCraftInProgress", "bEquipBestInProgress", "bTalentAllocationInProgress"):
                self.assertLess(body.index(guard), body.index(mutation))
            if method != "CollectPersistedGroundEquipmentCode":
                self.assertLess(body.index("TransactionGuard(bMerchantSaleInProgress,true)"), body.index(mutation))
            else:
                self.assertNotIn("TransactionGuard", body)
                self.assertIn("PendingWorldLoot.Insert(Previous, Index)", body)

    def test_equipment_entry_points_reject_overlapping_inventory_transactions(self):
        for method in ("EquipInventoryItemWithPreviousTier", "EquipBestInventoryUpgrades", "CanEditEquippedRings"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for guard in ("HasAuthority()", "bWorldProgressInitialized", "bMerchantSaleInProgress"):
                self.assertIn(guard, body)
        equip = self.hero_cpp.split("AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        self.assertLess(equip.index("bMerchantSaleInProgress"), equip.index("InventoryItemCodes[InventoryIndex]"))
        self.assertIn("Health < 0.f", equip)

    def test_forge_entry_points_reject_overlapping_transactions(self):
        for method in ("UpgradeInventoryItem", "ReforgeInventoryItemAffix", "AscendInventoryItemRarity"):
            body = self.hero_cpp.split("bool AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            guard = body.split("const int32 Code = InventoryItemCodes[InventoryIndex];", 1)[0]
            for condition in ("!HasAuthority()", "!bWorldProgressInitialized", "bWorldProgressLoadInProgress", "bMerchantSaleInProgress", "bEquipBestInProgress", "bEquipmentCraftInProgress"):
                self.assertIn(condition, guard)
            self.assertIn("TGuardValue<bool> CraftGuard(bEquipmentCraftInProgress, true)", body)

    def test_salvage_commits_item_and_reward_before_reconciling_selection(self):
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::SalvageInventoryItem(", 1)[1].split("\n}", 1)[0]
        for guard in ("!HasAuthority()", "!bWorldProgressInitialized", "bEquipBestInProgress", "bMerchantSaleInProgress"):
            self.assertIn(guard, body)
        self.assertLess(body.index("CanRemoveFullCopy"), body.index("InventoryItemCodes.RemoveAt"))
        self.assertLess(body.index("InventoryItemCodes.RemoveAt"), body.index("SaveWorldProgress()"))
        rollback = body.split("if (!SaveWorldProgress()) {", 1)[1].split("return false;", 1)[0]
        self.assertIn("InventoryItemCodes.Insert(Code,InventoryIndex)", rollback)
        self.assertIn("Salvage=PreviousSalvage", rollback)
        self.assertIn("MarkEquipmentInventoryDirty()", rollback)
        self.assertLess(body.index("SaveWorldProgress()"), body.index("ReconcileRemovedInventorySelection"))

    def test_companion_trade_reserves_worn_copies_before_bag_scan(self):
        trade = self.hero_cpp.split("bool AMoonfallHeroPawn::TradeCompanionGear(", 1)[1].split("\n}", 1)[0]
        self.assertIn("Worn[I]=GetRawEquipmentSlotCode(I)", trade)
        self.assertIn("CheckedCodes.Contains(Code)", trade)
        self.assertIn("CanRemoveFullCopy(Code,Worn,", trade)
        self.assertIn("ProtectedCodes.Contains(Code)", trade)
        self.assertIn("||bMerchantSaleInProgress)return false;", trade)
        self.assertLess(trade.index("TransactionGuard(bMerchantSaleInProgress,true)"), trade.index("InventoryItemCodes.RemoveAt"))
        self.assertLess(trade.index("CanRemoveFullCopy"), trade.index("I<InventoryItemCodes.Num()"))
        self.assertNotIn("CanRemoveFullCopy", trade.split("I<InventoryItemCodes.Num()", 1)[1])
        self.assertIn("if(Score>BestScore)", trade)
        self.assertIn("InventoryItemCodes=PreviousBag", trade)
        self.assertIn("MarkEquipmentInventoryDirty();", trade)

    def test_crafting_reconciles_filters_without_selecting_unrelated_item(self):
        hero = self.hero_cpp
        reconcile = hero.split("void AMoonfallHeroPawn::ReconcileCraftedInventorySelection()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if(IsInventorySelectionVisible())", reconcile)
        self.assertIn("KeepInventorySelectionVisible();", reconcile)
        self.assertIn("InventorySelection=INDEX_NONE;", reconcile)
        self.assertIn("GetInventoryDisplayOrder().Num()-GetInventoryVisibleRows()", reconcile)
        self.assertIn("InventoryViewStart=FMath::Clamp(InventoryViewStart,0,MaxStart);", reconcile)
        self.assertNotIn("Visible[0]", reconcile)
        for method, event in (("UpgradeInventoryItem", "OnEquipmentCrafted"),
                              ("ReforgeInventoryItemAffix", "OnEquipmentReforged"),
                              ("AscendInventoryItemRarity", "OnEquipmentAscended")):
            body = hero.split("bool AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            self.assertLess(body.index("Salvage -= Cost;"), body.index("ReconcileCraftedInventorySelection();"))
            self.assertLess(body.index("ReconcileCraftedInventorySelection();"), body.index(event + "("))

    def test_worn_crafting_preserves_previous_tier_and_commits_before_notifications(self):
        hero = self.hero_cpp
        for method, event in (("UpgradeInventoryItem", "OnEquipmentCrafted"),
                              ("ReforgeInventoryItemAffix", "OnEquipmentReforged"),
                              ("AscendInventoryItemRarity", "OnEquipmentAscended")):
            body = hero.split("bool AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("bEquipmentCraftInProgress || bTalentWebOpen", body)
            self.assertIn("const int32 EquippedCode = GetEquipmentSlotCode(Slot);", body)
            self.assertLess(body.index("const int32 PreviousEquippedTier ="),
                            body.index("InventoryItemCodes[InventoryIndex] = NewCode;"))
            self.assertLess(body.index("TGuardValue<bool> CraftGuard"), body.index("InventoryItemCodes[InventoryIndex] = NewCode;"))
            self.assertLess(body.index("EquipInventoryItemWithPreviousTier("), body.index("Salvage -= Cost;"))
            self.assertLess(body.index("Salvage -= Cost;"), body.index(event + "("))
        equip = hero.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        self.assertIn("FMath::Clamp(PreviousTierOverride, 0, 25) : GetValidatedEquippedTier(SlotIndex);", equip)
        self.assertIn("if (!bEquipmentCraftInProgress) OnHealthChanged(Health, MaxHealth);", equip)
        self.assertIn("if (SlotIndex == 0 && !bEquipmentCraftInProgress) ReadyRightHandWeapon();", equip)
        for method in ("SaveWorldProgress", "LoadWorldProgress", "SalvageInventoryItem", "EquipInventoryItem"):
            body = hero.split("bool AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("if (bEquipmentCraftInProgress) return false;", body)

    def test_gear_display_rejects_unowned_wrong_slot_and_invalid_worn_codes(self):
        getter = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetEquipmentSlotCode(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetValidatedEquippedTier(", 1)[0]
        self.assertIn("if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount) return 0;", getter)
        self.assertIn("const int32 Code = GetRawEquipmentSlotCode(Slot);", getter)
        self.assertIn("return GetValidatedEquippedTier(Slot) > 0 ? Code : 0;", getter)
        raw = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetRawEquipmentSlotCode(", 1)[1].split(
            "\n}", 1)[0]
        for slot, field in enumerate(("EquippedWeaponCode", "EquippedArmorCode", "EquippedAccessoryCode")):
            self.assertIn(f"case {slot}: return {field};", raw)
        self.assertIn("Slot >= MoonfallEquipmentLayout::FullSlotCount) return 0;", raw)
        self.assertIn("Slot < MoonfallEquipmentLayout::LegacySlotCount", raw)
        self.assertIn("return ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount];", raw)
        self.assertIn("int32 ExtraEquippedCodes[21] = {};", self.hero_h)
        self.assertNotIn("InventoryItemCodes", raw)
        self.assertIn("int32 GetEquipmentSlotCode(int32 Slot) const;", self.hero_h)
        for slot in range(3):
            self.assertIn(f"Hero->GetItemPower(Hero->GetEquipmentSlotCode({slot}))", self.hud)
        self.assertIn("GetValidatedEquipmentCodes(CachedValidatedEquipmentCodes)", self.hud)
        self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes", self.hud)
        self.assertIn("const TArray<int32>& WornCodes=CachedValidatedEquipmentCodes", self.hud)
        self.assertIn("CanWearFullItem(", self.hud)
        self.assertIn("for(int32 Ring:MoonfallEquipmentLayout::RingSlots", self.hud)
        self.assertIn("const int32 EquippedCode=bFlexibleRingCandidate?0", self.hud)
        self.assertIn("WornCodes.IsValidIndex(SelectedSlot)", self.hud)

    def test_expanded_character_sheet_and_inventory_decode_all_24_slots(self):
        hud = self.hud
        self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes", hud)
        self.assertIn('TEXT("RING 10")', hud)
        self.assertIn("UE_ARRAY_COUNT(SlotNames)==MoonfallEquipmentLayout::FullSlotCount", hud)
        self.assertIn("UE_ARRAY_COUNT(InventorySlotNames)==MoonfallEquipmentLayout::FullSlotCount", hud)
        self.assertIn("InventorySlotNames[SelectedSlot]", hud)
        self.assertIn("GridColumns=bExpandedGear?", hud.replace(" ","").replace("\n",""))
        self.assertIn("ActiveSlotCount>MoonfallEquipmentLayout::SlotCount?4:3", hud.replace(" ","").replace("\n",""))
        self.assertIn("GridRows=(MoonfallEquipmentLayout::ActiveSlotCount+GridColumns-1)/GridColumns", hud.replace(" ","").replace("\n",""))
        self.assertIn("GridRows*(CardHeight+3.f)", hud)
        self.assertIn("GearRows*13.f", hud)
        self.assertIn("FMath::Max(bCompactStats ? 130.f : 144.f,GearReserve)", hud)
        self.assertIn("(PanelWidth-30.f-3.f*(GridColumns-1))/GridColumns", hud)
        self.assertIn('TEXT("EQUIPPED GEAR | %d SLOTS")', hud)
        self.assertIn("DecodeFullItem(Code)", hud)
        self.assertIn("CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount", hud)
        self.assertIn("DecodeFullItem(SelectedCode)", hud)
        self.assertIn("best eligible finger", hud)
        self.assertIn("TMap<int32,int32>& WornRingCopies=CachedWornRingCopies", hud)
        self.assertIn("CachedRingCopiesHero.Get()!=Hero", hud)
        self.assertIn("CachedRingCopiesSource!=Hero->InventoryItemCodes", hud)
        self.assertIn("CachedRingCopiesLoadout!=WornCodes", hud)
        self.assertIn("OwnedRingCopies.Reset()", hud)
        self.assertIn("CachedRingCopiesSource=Hero->InventoryItemCodes", hud)
        self.assertIn("++WornRingCopies.FindOrAdd(WornCodes[Ring])", hud)
        self.assertIn("OwnedRingCopies.Find(Item)", hud)
        self.assertIn('TEXT("  [%d/%d WORN]")', hud)
        self.assertIn('bFlexibleRing?TEXT("Ring"):InventorySlotNames[Slot]', hud)
        self.assertIn("SelectedOwnedCopies>SelectedWornCopies", hud)
        self.assertIn("bAlreadyEquipped=SelectedWornCopies>0&&!bSpareRing", hud)
        self.assertIn('TEXT("SPARE UPGRADE")', hud)
        self.assertIn("IsRingSlot(Slot)", hud)
        self.assertIn("CachedAdvisorLoadoutHash != AdvisorLoadoutHash", hud)
        self.assertIn("CachedAdvisorLoadoutHash = AdvisorLoadoutHash", hud)
        self.assertIn("uint64 CachedAdvisorLoadoutHash = 0;", (ROOT / "MoonfallCombatHUD.h").read_text(encoding="utf-8"))
        self.assertIn("DecodeFullItem(InventoryItemCodes[Index])", self.hero_cpp)
        self.assertIn("GetEquipmentLoadoutFingerprint()", hud)

    def test_selected_gear_comparison_is_read_only_and_slot_specific(self):
        block = self.hud.split("const int32 EquippedCode=bFlexibleRingCandidate?0", 1)[1].split("const int32 NextCost", 1)[0]
        self.assertNotIn("Hero->EquippedWeaponCode", block)
        self.assertNotIn("Hero->EquippedArmorCode", block)
        self.assertNotIn("Hero->EquippedAccessoryCode", block)
        self.assertIn("const int32 PowerDelta=bValidSelection&&bHasDestination", block)
        self.assertIn("Hero->GetItemPower(SelectedCode)-Hero->GetItemPower(CompareCode)", block)
        self.assertIn("WornCodes.IsValidIndex(RingPreview.Target)?WornCodes[RingPreview.Target]:0", block)
        self.assertIn("bValidSelection&&!bAlreadyEquipped&&PowerDelta>0", block)
        self.assertIn("bValidSelection&&!bAlreadyEquipped&&bHasDestination&&PowerDelta<0", block)
        self.assertIn("MoonfallEquipmentLayout::PreviewRingBonuses(PreviewWorn", block)
        self.assertIn("RingPreview.Target!=INDEX_NONE", block)
        for stat in ("Crit", "Haste", "Versatility", "Mastery", "Luck"):
            self.assertIn(f"RingPreview.{stat}Bps", block)
        self.assertIn('FString(TEXT(" Ring"))+DirectStatDelta', block)
        self.assertIn('TEXT("RING DOWNGRADE")', block)
        self.assertIn('TEXT("SPARE DOWNGRADE")', block)
        self.assertIn('TEXT("NO FREE DESTINATION")', block)
        self.assertEqual(block.count("!bHasDestination?FString(CompareWord)"), 2)
        self.assertIn('TEXT(" Speed%+.2f%%")', block)
        self.assertIn('TEXT(" Leech%+.2f%%")', block)
        self.assertIn('FString::Printf(TEXT("  |  %+d gear power"),PowerDelta)', block)
        self.assertNotIn("GetItemPowerDelta(SelectedCode)", block)
        self.assertNotIn("TierDelta", block)
        self.assertNotIn("RarityDelta", block)
        self.assertIn("TEXT(\"UPGRADE\")", block)
        self.assertIn("TEXT(\"LOWER\")", block)
        self.assertIn("TEXT(\"SIDEGRADE\")", block)
        self.assertIn("IsRingSlot(SelectedSlot)", self.hud)
        self.assertIn("const bool bValidSelection=MoonfallEquipmentLayout::CanOperateFull(SelectedCode", self.hud)
        self.assertIn("bValidSelection&&SelectedCode==EquippedCode", block)
        self.assertIn('TEXT("EQUIPPED")', block)
        self.assertIn("bFlexibleRingCandidate", block)
        self.assertIn("best eligible finger", block)
        self.assertIn('!bValidSelection?TEXT("INVALID GEAR")', block)
        self.assertIn("const FString PowerCompareLine = !bValidSelection ? CompareLine", block)
        self.assertIn('FString::Printf(TEXT("%s | %+d power"),CompareWord,PowerDelta)', block)
        self.assertIn("BagText(StatCompareLine,", block)
        self.assertIn("FMath::Clamp(SelectedRarity, 0, 5)", block)
        self.assertIn("FMath::Clamp(SelectedAffix, 0, 3)", block)
        self.assertIn("Top + PanelHeight - 110.f", block)
        for forbidden in ("EquipInventoryItem(", "InventoryItemCodes.RemoveAt(", "SaveWorldProgress("):
            self.assertNotIn(forbidden, block)

    def test_inventory_optional_previews_clear_minimum_height_rows(self):
        bag = self.hud.split("if (Hero->bInventoryOpen)", 1)[1]
        self.assertIn("if (PanelHeight >= 360.f) {", bag)
        self.assertIn("if (PanelHeight >= 320.f) {", bag)
        self.assertLess(bag.index("if (PanelHeight >= 360.f) {"), bag.index("const int32 ReforgeCost"))
        self.assertLess(bag.index("if (PanelHeight >= 320.f) {"), bag.index("const int32 EquippedCode=bFlexibleRingCandidate?0"))
        # Match the shared inventory drawing and mouse hit-test geometry.
        for height in range(280, 861):
            room = height - (430 if height >= 500 else 390)
            rows = max(2, min(20, room // 25))
            row_end = 145 + rows * max(21, room / rows)
            first_footer = (height - 270 if height >= 500 else
                            height - 230 if height >= 420 else
                            height - 156 if height >= 360 else
                            height - 110 if height >= 320 else height - 70)
            self.assertGreaterEqual(first_footer, row_end, height)

    def test_rarity_item_details_and_sorted_controller_selection_are_safe(self):
        up = self.hero_cpp.split("void AMoonfallHeroPawn::OptionsUp()", 1)[1].split("\n}", 1)[0]
        down = self.hero_cpp.split("void AMoonfallHeroPawn::OptionsDown()", 1)[1].split("\n}", 1)[0]
        for method, direction in ((up, "- 1"), (down, "+ 1")):
            self.assertIn("const TArray<int32> DisplayOrder = GetInventoryDisplayOrder();", method)
            self.assertIn("const int32 CurrentRow = DisplayOrder.Find(InventorySelection);", method)
            self.assertIn(f"FMath::Clamp(CurrentRow {direction}, 0, DisplayOrder.Num() - 1)", method)
            self.assertIn("KeepInventorySelectionVisible();", method)
            self.assertNotIn("EquipInventoryItem(", method)
        self.assertIn("const float RowSpacing = FMath::Max(21.f, (PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / PerPage);", self.hud)
        hud = self.hud.split("// A dedicated, read-only selected-item summary", 1)[1].split("const int32 ReforgeCost", 1)[0]
        self.assertIn("PanelHeight >= 500.f", hud)
        self.assertIn("bValidDetail", hud)
        self.assertIn("InventoryRarityColors[SelectedRarity]", hud)
        self.assertIn("Hero->GetSetPieceCount(Trait)", hud)
        self.assertIn("Hero->GetProjectedSetPieceCount(Trait,SelectedCode)", hud)
        self.assertIn("for(int32 Threshold=2;Threshold<=4;++Threshold)", hud)
        self.assertIn("for(int32 Trait=1;Trait<=3;++Trait)", hud)
        self.assertIn("if((Current>=Threshold)==(Projected>=Threshold))continue;", hud)
        self.assertIn("SET PREVIEW:", hud)
        self.assertIn("Top + PanelHeight - 230.f", hud)
        self.assertIn("Top + PanelHeight - 207.f", hud)
        for forbidden in ("EquipInventoryItem(", "SaveWorldProgress(", "InventoryItemCodes.RemoveAt("):
            self.assertNotIn(forbidden, hud)

    def test_inventory_is_right_docked_with_matching_mouse_hit_bounds(self):
        inventory = self.hud.split("if (Hero->bInventoryOpen)", 1)[1].split(
            "// Nearest living boss", 1)[0]
        sort = self.hero_cpp.split("bool AMoonfallHeroPawn::HitTestInventorySortButton() const", 1)[1].split("\n}", 1)[0]
        rows = self.hero_cpp.split("int32 AMoonfallHeroPawn::HitTestInventoryRow() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("const float Left = BagViewport.Width - PanelWidth - 12.f;", inventory)
        for method in (sort, rows):
            self.assertIn("const float Left = BagViewport.Width - PanelWidth - 12.f;", method)
            self.assertNotIn("(BagViewport.Width - PanelWidth) * 0.5f", method)
        self.assertNotIn("(BagViewport.Width - PanelWidth) * 0.5f", inventory)
        self.assertIn("const float Spacing = FMath::Max(21.f, (PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / Rows);", rows)
        self.assertIn("const float RowSpacing = FMath::Max(21.f, (PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / PerPage);", inventory)
        self.assertIn("const float SortX = Left + PanelWidth - SortWidth - 14.f;", sort)
        self.assertIn("const float SortX = Left + PanelWidth - SortWidth - 14.f;", inventory)
        self.assertIn("const float Y = Top + 145.f + (DisplayPosition - PageStart) * RowSpacing;", inventory)

    def test_right_drawer_resizes_and_scrollbar_jumps_without_equipping(self):
        inventory = self.hud.split("if (Hero->bInventoryOpen)", 1)[1].split(
            "// Nearest living boss", 1)[0]
        click = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        scrollbar = self.hero_cpp.split("bool AMoonfallHeroPawn::ScrollInventoryToMouseTrack()", 1)[1].split("\n}", 1)[0]
        self.assertIn("FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)", inventory)
        for handler in ("HitTestInventoryRow", "HitTestInventorySortButton", "ScrollInventoryToMouseTrack"):
            block = self.hero_cpp.split(f"AMoonfallHeroPawn::{handler}(", 1)[1].split("\n}", 1)[0]
            self.assertIn("FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)", block)
            self.assertIn("BagViewport.Width - PanelWidth - 12.f", block)
        self.assertIn("Count <= Rows", scrollbar)
        self.assertIn("TrackX - 8.f", scrollbar)
        self.assertLess(scrollbar.index("MouseX < TrackX - 8.f"), scrollbar.index("GetInventoryDisplayOrder().Num()"))
        self.assertLess(scrollbar.index("Count <= Rows"), scrollbar.index("bInventoryScrollbarDragging = true;"))
        self.assertIn("if (!PC || !PC->bShowMouseCursor) {\n  bInventoryScrollbarDragging = false;", scrollbar)
        self.assertIn("bInventoryScrollbarDragging = true;", scrollbar)
        self.assertIn("TrackHeight = RowSpacing * Rows;", scrollbar)
        self.assertIn("ThumbHeight * 0.5f", scrollbar)
        self.assertIn("InventoryViewStart = FMath::Clamp(FMath::RoundToInt(", scrollbar)
        self.assertNotIn("InventorySelection =", scrollbar)
        self.assertNotIn("EquipInventoryItem(", scrollbar)
        self.assertNotIn("SaveWorldProgress(", scrollbar)
        self.assertIn("if (ScrollInventoryToMouseTrack()) return;", click)
        self.assertLess(click.index("if (ScrollInventoryToMouseTrack()) return;"),
                        click.index("HitTestInventoryRow()"))
        self.assertIn("Drag scrollbar: browse", inventory)

    def test_inventory_drag_and_hover_are_transient(self):
        setup = self.hero_cpp.split("void AMoonfallHeroPawn::SetupPlayerInputComponent(", 1)[1].split("\n}", 1)[0]
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split("\n}", 1)[0]
        scroll = self.hero_cpp.split("bool AMoonfallHeroPawn::ScrollInventoryToMouseTrack()", 1)[1].split("\n}", 1)[0]
        release = self.hero_cpp.split("void AMoonfallHeroPawn::ReleaseInventoryPointer()", 1)[1].split("\n}", 1)[0]
        self.assertIn("bool bInventoryScrollbarDragging = false;", self.hero_h)
        self.assertIn("IE_Released, this, &AMoonfallHeroPawn::ReleaseInventoryPointer", setup)
        self.assertIn("if (bInventoryScrollbarDragging)", tick)
        self.assertIn("ScrollInventoryToMouseTrack();", tick)
        self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bOptionsOpen || !FMath::IsFinite(Health) || Health < 0.f", tick)
        self.assertIn("bInventoryScrollbarDragging = false;", release)
        self.assertIn("!bInventoryScrollbarDragging &&", scroll)
        self.assertIn("bInventoryScrollbarDragging = true;", scroll)
        self.assertIn("InventoryViewStart = FMath::Clamp(", scroll)
        for forbidden in ("InventorySelection =", "EquipInventoryItem(", "InventoryItemCodes.RemoveAt(", "SaveWorldProgress("):
            self.assertNotIn(forbidden, scroll)
        self.assertIn("const int32 HoveredIndex = Hero->HitTestInventoryRow();", self.hud)
        self.assertIn("else if (Index == HoveredIndex)", self.hud)
        self.assertIn("Drag scrollbar: browse", self.hud)
        self.assertIn("TrackX, ThumbY, 6.f, ThumbHeight", self.hud)

    def test_right_inventory_close_button_and_escape_share_cursor_cleanup(self):
        hud = self.hud.split("if (Hero->bInventoryOpen)", 1)[1].split(
            "// Nearest living boss", 1)[0]
        click = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        close = self.hero_cpp.split("bool AMoonfallHeroPawn::HitTestInventoryCloseButton() const", 1)[1].split("\n}", 1)[0]
        escape = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split("\n}", 1)[0]
        toggle = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleInventory()", 1)[1].split("\n}", 1)[0]
        self.assertIn("bool HitTestInventoryCloseButton() const;", self.hero_h)
        self.assertIn("const float CloseX = bCharacterStatsOpen ? Left + PanelWidth - 42.f : SortX - 36.f;", close)
        self.assertIn("MouseX >= CloseX && MouseX <= CloseX + 28.f", close)
        self.assertIn("MouseY >= Top + 14.f && MouseY <= Top + 42.f", close)
        self.assertIn("const float CloseButtonX = Hero->bCharacterStatsOpen ? Left + PanelWidth - 42.f : CloseSortX - 36.f;", hud)
        self.assertIn("DrawText(TEXT(\"X\")", hud)
        self.assertLess(hud.index("DrawText(TEXT(\"X\")"), hud.index("if (Hero->bCharacterStatsOpen)"))
        self.assertIn("if (HitTestInventoryCloseButton()) {", click)
        self.assertIn("OpenOptions();", click)
        self.assertIn("// The X and Esc must back out of character details the same way.", click)
        self.assertLess(click.index("HitTestInventoryCloseButton()"), click.index("HitTestInventorySortButton()"))
        self.assertIn("ToggleInventory(); // Same cleanup path as the mouse close button.", escape)
        self.assertIn("bInventoryScrollbarDragging = false;", toggle)
        self.assertIn("PC->bShowMouseCursor = bInventoryOpen;", toggle)
        for forbidden in ("EquipInventoryItem(", "InventoryItemCodes.RemoveAt(", "SaveWorldProgress("):
            self.assertNotIn(forbidden, close)

    def test_close_x_on_every_native_modal_panel(self):
        hud = self.hud
        mouse = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        options = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split("\n}", 1)[0]
        self.assertIn("const float NpcCloseX = L + W - 42.f;", hud)
        self.assertIn("const float OptionsCloseX = MenuLeft + MenuWidth - 42.f;", hud)
        self.assertIn("const float CloseButtonX = Hero->bCharacterStatsOpen ? Left + PanelWidth - 42.f : CloseSortX - 36.f;", hud)
        self.assertIn("if (bOptionsOpen) {", mouse)
        self.assertIn("const float CloseX = MenuLeft + MenuWidth - 42.f;", mouse)
        self.assertIn("OpenOptions();", mouse)
        self.assertIn("const float NpcCloseX = Left + PanelW - 42.f;", mouse)
        self.assertIn("CloseResidentContext();", mouse)
        self.assertIn("if (HitTestInventoryCloseButton()) {", mouse)
        self.assertIn("// The X and Esc must back out of character details the same way.", mouse)
        self.assertIn("OpenOptions();", mouse)
        self.assertLess(mouse.index("if (bOptionsOpen)"), mouse.index("if (bInventoryOpen)"))
        self.assertLess(mouse.index("NpcCloseX ="), mouse.index("for (int32 Row = 0; Row < GetResidentContextRowCount(); ++Row)"))
        self.assertIn("PC->bShowMouseCursor = bOptionsOpen;", options)
        self.assertIn("ToggleInventory(); // Same cleanup path as the mouse close button.", options)
        self.assertIn("if (bCharacterStatsOpen)", options)
        self.assertIn("bCharacterStatsOpen = false;", options)
        self.assertIn("bInventoryScrollbarDragging = false;", options)
        self.assertLess(options.index("if (bCharacterStatsOpen)"), options.index("ToggleInventory(); // Same cleanup path as the mouse close button."))
        for forbidden in ("EquipInventoryItem(", "SalvageInventoryItem(", "SaveWorldProgress("):
            self.assertNotIn(forbidden, options)

    def test_escape_closes_each_native_modal_and_backs_out_of_character_sheet(self):
        options = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split("\n}", 1)[0]
        close = self.hero_cpp.split("void AMoonfallHeroPawn::CloseResidentContext()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (bResidentContextOpen || FocusedResident.IsValid()) { CloseResidentContext(); return; }", options)
        self.assertIn("if (bOptionsOpen)", self.hero_cpp)
        self.assertIn("if (bInventoryOpen)", options)
        self.assertIn("if (bCharacterStatsOpen)", options)
        self.assertIn("bCharacterStatsOpen = false;", options)
        self.assertIn("ToggleInventory(); // Same cleanup path as the mouse close button.", options)
        self.assertIn("bInventoryScrollbarDragging = false;", options)
        self.assertIn("bOptionsOpen = !bOptionsOpen;", options)
        self.assertIn("PC->bShowMouseCursor = bOptionsOpen;", options)
        self.assertIn("bResidentContextOpen = false;", close)
        self.assertIn("OnResidentContextClosed();", close)

    def test_npc_close_restores_cursor_and_defeat_clears_menu_transients(self):
        close = self.hero_cpp.split("void AMoonfallHeroPawn::CloseResidentContext()", 1)[1].split("\n}", 1)[0]
        escape = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split("\n}", 1)[0]
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(", 1)[1].split("\n}", 1)[0]
        defeat = damage.split("if (Health <= 0.f) {", 1)[1].split("\n }", 1)[0]
        self.assertLess(defeat.index("ReleaseBackpackPointer();"), defeat.index("CloseResidentContext();"))
        self.assertIn("PC->bShowMouseCursor = bOptionsOpen || bInventoryOpen || bAtlasOpen;", close)
        self.assertIn("if (bResidentContextOpen || FocusedResident.IsValid())", escape)
        self.assertIn("bInventoryOpen = false;", defeat)
        self.assertIn("bCharacterStatsOpen = false;", defeat)
        self.assertIn("bOptionsOpen = false;", defeat)
        self.assertIn("bInventoryScrollbarDragging = false;", defeat)
        self.assertIn("PC->bShowMouseCursor = false;", defeat)
        self.assertNotIn("SaveWorldProgress(", close)

    def test_character_x_uses_same_navigation_as_esc_and_npc_choice_has_single_guard(self):
        mouse = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        escape = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split("\n}", 1)[0]
        character_x = mouse.split("if (HitTestInventoryCloseButton()) {", 1)[1].split("\n  }", 1)[0]
        self.assertIn("OpenOptions();", character_x)
        self.assertNotIn("ToggleInventory();", character_x)
        self.assertIn("if (bCharacterStatsOpen)", escape)
        self.assertIn("bCharacterStatsOpen = false;", escape)
        self.assertIn("ToggleInventory();", escape)
        self.assertIn("if (ResidentContextSelection != Row) bResidentTurnInPending = false;", mouse)
        self.assertNotIn("if (ResidentContextSelection != Row)   if", mouse)

    def test_options_mouse_selects_all_visible_settings_rows(self):
        mouse = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        options = mouse.split("if (bOptionsOpen)", 1)[1].split("if (bInventoryOpen)", 1)[0]
        self.assertIn("const auto OptionRows=MoonfallPerformance::OptionLayout(MenuWidth,MenuHeight,OptionsSelection);", options)
        self.assertIn("const float RowHeight=OptionRows.Height;", options)
        self.assertIn("const float FirstRowY = MenuTop + 63.f;", options)
        self.assertIn("const int32 ClickedRow = FMath::FloorToInt((MouseY - FirstRowY) / RowGap);", options)
        self.assertIn("ClickedRow >= 0 && ClickedRow < OptionRows.Count", options)
        self.assertIn("OptionsSelection = OptionRows.First+ClickedRow;", options)
        self.assertIn("const float MinusX = MenuLeft + MenuWidth - 145.f;", options)
        self.assertIn("const float PlusX = MenuLeft + MenuWidth - 37.f;", options)
        self.assertIn("if (MouseX >= MinusX && MouseX <= MinusX + 25.f) AdjustOption(-1);", options)
        self.assertIn("else if (MouseX >= PlusX && MouseX <= PlusX + 25.f) AdjustOption(1);", options)
        self.assertLess(options.index("OptionsSelection = OptionRows.First+ClickedRow;"), options.index("AdjustOption(-1)"))
        self.assertIn("const auto OptionRows=MoonfallPerformance::OptionLayout(MenuWidth,MenuHeight,Hero->OptionsSelection);", self.hud)
        self.assertIn("const float RowHeight=OptionRows.Height;", self.hud)
        self.assertIn("const float FirstRowY = MenuTop + 63.f;", self.hud)
        self.assertIn("const float MinusX = MenuLeft + MenuWidth - 145.f;", self.hud)
        self.assertIn("const float PlusX = MenuLeft + MenuWidth - 37.f;", self.hud)
        self.assertIn("for (int32 Row=0; Row<OptionRows.Count; ++Row)", self.hud)
        self.assertIn("Hero->OptionsSelection == i", self.hud)
        self.assertIn("const int32 i=OptionRows.First+Row;", self.hud)
        self.assertIn("OptionsSelection=MoonfallPerformance::OptionPage(OptionsSelection);", options)
        self.assertIn("MenuHeight-88.f", options)
        self.assertIn("MenuHeight-88.f", self.hud)
        self.assertIn("const FString Names[]", self.hud)
        self.assertIn("const FString Values[]", self.hud)
        self.assertIn("const FString CompactNames[]", self.hud)
        self.assertIn("bCompactOptions ? CompactNames[i] : Names[i]", self.hud)
        self.assertIn("bHoveredRow ? FLinearColor", self.hud)
        self.assertIn("bMinusHover ? HoverButton : IdleButton", self.hud)
        self.assertIn("bPlusHover ? HoverButton : IdleButton", self.hud)
        self.assertIn("MinusX + 31.f", self.hud)
        self.assertIn("OptionsCursorX >= MenuLeft + 10.f", self.hud)
        self.assertIn("Frame generation is a preference only; no runtime integration.", self.hud)
        self.assertIn("const FString SettingHelp[]", self.hud)
        self.assertIn("const FString CompactHelp[]", self.hud)
        self.assertIn("const int32 HelpIndex = FMath::Clamp(Hero->OptionsSelection, 0, MoonfallPerformance::OptionCount-1);", self.hud)
        self.assertIn("FString HelpText = bCompactOptions ? CompactHelp[HelpIndex] : SettingHelp[HelpIndex];", self.hud)
        self.assertIn("FG preference only (inactive)", self.hud)
        self.assertIn('TEXT("Display mode")', self.hud)
        self.assertIn('Settings->GetFullscreenMode() == EWindowMode::Windowed ? TEXT("Windowed") : Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? TEXT("Borderless") : TEXT("Fullscreen")', self.hud)
        self.assertIn("else if (OptionsSelection == 7)", self.hero_cpp)
        self.assertIn("CurrentMode == EWindowMode::WindowedFullscreen ? 1 : 2;", self.hero_cpp)
        self.assertIn("const int32 NextIndex = (CurrentIndex + (Direction < 0 ? 2 : 1)) % 3;", self.hero_cpp)
        self.assertIn("NextIndex == 1 ? EWindowMode::WindowedFullscreen : EWindowMode::Fullscreen;", self.hero_cpp)
        self.assertIn('Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? TEXT("Borderless") : TEXT("Fullscreen")', self.hud)
        self.assertIn("OptionsSelection = (OptionsSelection + MoonfallPerformance::OptionCount-1) % MoonfallPerformance::OptionCount;", self.hero_cpp)
        self.assertIn("OptionsSelection = (OptionsSelection + 1) % MoonfallPerformance::OptionCount;", self.hero_cpp)
        self.assertIn("void AMoonfallHeroPawn::OptionsLeft()", self.hero_cpp)
        self.assertIn("void AMoonfallHeroPawn::OptionsRight()", self.hero_cpp)
        self.assertIn("AdjustOption(-1);", self.hero_cpp)
        self.assertIn("AdjustOption(1);", self.hero_cpp)

    def test_options_mouse_controls_only_adjust_a_selected_row(self):
        mouse = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        options = mouse.split("if (bOptionsOpen)", 1)[1].split("if (bInventoryOpen)", 1)[0]
        adjust = self.hero_cpp.split("void AMoonfallHeroPawn::AdjustOption(int32 Direction)", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (MouseY <= RowY + ButtonHeight)", options)
        self.assertIn("OptionsSelection = OptionRows.First+ClickedRow;", options)
        self.assertIn("AdjustOption(-1);", options)
        self.assertIn("AdjustOption(1);", options)
        self.assertNotIn("CastLeft();", options)
        self.assertNotIn("EquipInventoryItem(", options)
        for index in range(8):
            self.assertIn(f"OptionsSelection == {index}", adjust)
        self.assertIn("Settings->SaveSettings();", adjust)
        self.assertIn('GConfig->Flush(false, GGameUserSettingsIni);', adjust)

    def test_display_mode_directional_navigation_is_reversible(self):
        adjust = self.hero_cpp.split("void AMoonfallHeroPawn::AdjustOption(int32 Direction)", 1)[1].split("\n}", 1)[0]
        mode = adjust.split("else if (OptionsSelection == 7)", 1)[1]
        self.assertIn("CurrentMode == EWindowMode::Windowed ? 0", mode)
        self.assertIn("CurrentMode == EWindowMode::WindowedFullscreen ? 1 : 2", mode)
        self.assertIn("Direction < 0 ? 2 : 1", mode)
        self.assertIn("Settings->SetFullscreenMode(NextMode);", mode)
        self.assertIn("Settings->SaveSettings();", mode)
        modes = ["Windowed", "Borderless", "Fullscreen"]
        for start in range(len(modes)):
            self.assertEqual((start + 1 + 2) % len(modes), start)

    def test_desktop_tsr_configuration_and_temporal_quality(self):
        import configparser
        config = ROOT.parents[1] / "Config"
        engine = configparser.ConfigParser(interpolation=None)
        engine.read_string((config / "DefaultEngine.ini").read_text(encoding="utf-8"))
        renderer = engine["/Script/Engine.RendererSettings"]
        self.assertEqual(renderer.getint("r.AntiAliasingMethod"), 4)
        self.assertEqual(renderer.getint("r.DynamicRes.OperationMode"), 0)
        windows = engine["/Script/WindowsTargetPlatform.WindowsTargetSettings"]
        self.assertEqual(windows["DefaultGraphicsRHI"], "DefaultGraphicsRHI_DX12")
        self.assertEqual(windows["+D3D11TargetedShaderFormats"], "PCD3D_SM5")
        self.assertEqual(windows["+D3D12TargetedShaderFormats"], "PCD3D_SM6")
        quality = configparser.ConfigParser(interpolation=None)
        quality.read_string((config / "DefaultScalability.ini").read_text(encoding="utf-8"))
        for tier in range(4):
            aa = quality[f"AntiAliasingQuality@{tier}"]
            self.assertEqual(aa.getint("r.TSR.History.ScreenPercentage"), 200 if tier == 3 else 100)
            self.assertEqual(aa.getint("r.TSR.ShadingRejection.Flickering"), int(tier >= 2))

    def test_rendering_presets_preserve_readability_and_placed_foliage(self):
        import configparser
        cfg = configparser.ConfigParser(interpolation=None)
        cfg.read_string((ROOT.parents[1] / "Config" / "DefaultScalability.ini").read_text(encoding="utf-8"))
        for tier in range(4):
            post = cfg[f"PostProcessQuality@{tier}"]
            for setting in ("r.MotionBlurQuality", "r.DepthOfFieldQuality", "r.SceneColorFringeQuality", "r.LensFlareQuality"):
                self.assertEqual(post.getint(setting), 0)
            foliage = cfg[f"FoliageQuality@{tier}"]
            self.assertEqual(foliage.getfloat("foliage.DensityScale"), 1.0)
            self.assertGreater(foliage.getfloat("grass.DensityScale"), 0.0)
            self.assertLessEqual(foliage.getfloat("grass.DensityScale"), 1.0)
            textures = cfg[f"TextureQuality@{tier}"]
            self.assertEqual(textures.getint("r.Streaming.LimitPoolSizeToVRAM"), 1)
        for group, setting in (
            ("ReflectionQuality", "r.SSR.Quality"),
            ("ShadowQuality", "r.Shadow.MaxResolution"),
            ("EffectsQuality", "r.TranslucencyLightingVolumeDim"),
            ("GlobalIlluminationQuality", "r.AOQuality"),
            ("TextureQuality", "r.Streaming.PoolSize"),
        ):
            values = [cfg[f"{group}@{tier}"].getint(setting) for tier in range(4)]
            self.assertEqual(values, sorted(values))

    def test_custom_quality_navigation_and_render_scale_preservation(self):
        cycle = self.hero_cpp.split("void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[1].split("\n}", 1)[0]
        adjust = self.hero_cpp.split("void AMoonfallHeroPawn::AdjustOption(int32 Direction)", 1)[1].split("\n}", 1)[0]
        self.assertIn("CurrentQuality<0||CurrentQuality>3 ? 0", cycle)
        self.assertIn("CurrentQuality<0 ? (Direction<0?3:0)", adjust)
        for body, change in ((cycle, "SetOverallScalabilityLevel(Next);"), (adjust, "SetOverallScalabilityLevel(NextQuality);")):
            self.assertLess(body.index(change), body.index("GetResolutionScaleInformationEx(AppliedScale"))
            self.assertLess(body.index("GetResolutionScaleInformationEx(AppliedScale"), body.index("SetResolutionScaleValueEx(FMath::Clamp(Scale,MinScale,MaxScale))"))
        self.assertIn('Quality>=0&&Quality<4 ? QualityName[Quality] : FString(TEXT("Custom"))', self.hud)

    def test_graphics_option_boundaries_skip_reconfiguration_and_audit_reset(self):
        adjust = self.hero_cpp.split("void AMoonfallHeroPawn::AdjustOption(int32 Direction)", 1)[1].split("\n}", 1)[0]
        self.assertIn("(Direction != -1 && Direction != 1)", adjust)
        self.assertIn("OptionsSelection < 0 || OptionsSelection >= MoonfallPerformance::OptionCount", adjust)
        for guard in ("else return; // No renderer reconfiguration at the preset boundary.",
                      "if (FMath::IsNearlyEqual(CurrentScale, NextScale)) return;",
                      "if (CurrentQuality==NextQuality) return;"):
            for work in ("BugBreadcrumbs.Record(", "PerformanceAudit.Reset();",
                         "StageAudit.Reset();", "Settings->ApplySettings(false);",
                         "Settings->SaveSettings();"):
                self.assertLess(adjust.index(guard), adjust.index(work))
        self.assertIn("LowerScale>UpperScale", adjust)
        self.assertLess(adjust.index("!FMath::IsFinite(CurrentScale)"),
                        adjust.index("Settings->SetResolutionScaleValueEx(NextScale);"))
        self.assertIn("Settings->SetOverallScalabilityLevel(NextQuality);", adjust)

    def test_4k_uhd_resolution_preset_is_visible_selectable_and_persisted(self):
        adjust = self.hero_cpp.split("void AMoonfallHeroPawn::AdjustOption(int32 Direction)", 1)[1].split("\n}", 1)[0]
        resolution = adjust.split("if (OptionsSelection == 0)", 1)[1].split("else if (OptionsSelection == 1)", 1)[0]
        self.assertIn("FIntPoint(3840,2160)", resolution)
        self.assertIn("int32 Target = Direction < 0 ? 0 : 3;", resolution)
        self.assertIn("Settings->SetScreenResolution(Resolutions[Target]);", resolution)
        self.assertIn("Settings->ApplySettings(false);", adjust)
        self.assertIn("Settings->SaveSettings();", adjust)
        self.assertIn('Res == FIntPoint(3840,2160) ? TEXT("4K UHD")', self.hud)
        self.assertLess(2560 * 1440, 3840 * 2160)

    def test_4k_ui_explains_resolution_and_render_scale_without_automatic_changes(self):
        options = self.hud.split("if (Hero->bOptionsOpen)", 1)[1].split("if (Hero->bInventoryOpen)", 1)[0]
        self.assertIn("Settings->GetScreenResolution() == FIntPoint(3840,2160)", options)
        self.assertIn("if (HelpIndex == 0)", options)
        self.assertIn("else if (HelpIndex == 1)", options)
        self.assertIn("4K UHD: 3840 x 2160 output; use render scale for performance", options)
        self.assertIn("4K render scale: 100% is sharpest; reduce for performance", options)
        self.assertIn("HelpText = bCompactOptions", options)
        self.assertNotIn("Settings->SetScreenResolution(", options)
        self.assertNotIn("Settings->SetResolutionScaleValueEx(", options)
        self.assertNotIn("Settings->ApplySettings(", options)

    def test_options_resolution_steps_from_actual_custom_resolution(self):
        adjust = self.hero_cpp.split("void AMoonfallHeroPawn::AdjustOption(int32 Direction)", 1)[1].split("\n}", 1)[0]
        resolution = adjust.split("if (OptionsSelection == 0)", 1)[1].split("else if (OptionsSelection == 1)", 1)[0]
        self.assertIn("const FIntPoint CurrentResolution = Settings->GetScreenResolution();", resolution)
        self.assertIn("const int64 CurrentPixels = int64(CurrentResolution.X) * int64(CurrentResolution.Y);", resolution)
        self.assertIn("int32 Target = Direction < 0 ? 0 : 3;", resolution)
        self.assertIn("for (int32 i = 3; i >= 0; --i)", resolution)
        self.assertIn("for (int32 i = 0; i < 4; ++i)", resolution)
        self.assertIn("< CurrentPixels", resolution)
        self.assertIn("> CurrentPixels", resolution)
        self.assertIn("if (CurrentResolution != Resolutions[Target])", resolution)
        self.assertNotIn("int32 Current = 1;", resolution)
        self.assertIn('FString::Printf(TEXT("%dx%d"), Res.X, Res.Y)', self.hud)
        preset_pixels = [1280*720, 1920*1080, 2560*1440, 3840*2160]
        for current in [800*600, 1600*900, 2048*1152, 3440*1440, 4096*2160]:
            down = next((i for i in reversed(range(4)) if preset_pixels[i] < current), 0)
            up = next((i for i in range(4) if preset_pixels[i] > current), 3)
            if current >= preset_pixels[0]:
                self.assertLessEqual(preset_pixels[down], current)
            else:
                self.assertEqual(down, 0)
            if current <= preset_pixels[-1]:
                self.assertGreaterEqual(preset_pixels[up], current)
            else:
                self.assertEqual(up, 3)

    def test_explicit_mouse_equip_button_preserves_selection_only_rows(self):
        self.assertIn("bool HitTestInventoryEquipButton() const;", self.hero_h)
        helper = self.hero_cpp.split("bool AMoonfallHeroPawn::HitTestInventoryEquipButton() const", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetInventoryVisibleRows()", 1)[0]
        self.assertIn("if (PanelWidth < 550.f) return false;", helper)
        self.assertIn("!IsInventorySelectionVisible()", helper)
        self.assertIn("const float EquipY = Top + 87.f;", helper)
        self.assertIn("MouseX <= EquipX + 172.f", helper)
        self.assertIn("MouseY <= EquipY + 30.f", helper)
        click = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split(
            "void AMoonfallHeroPawn::TalkToNearestNPC()", 1)[0]
        self.assertIn("if (HitTestInventoryEquipButton())", click)
        self.assertIn("EquipSelectedInventoryItem();", click)
        self.assertLess(click.index("if (HitTestInventoryEquipButton())"), click.index("HitTestInventoryRow()"))
        self.assertIn("if (HitIndex != INDEX_NONE) InventorySelection = HitIndex;", click)
        self.assertIn('BagText(TEXT("EQUIP SELECTED")', self.hud)
        self.assertIn("const float EquipY = Top + 87.f;", self.hud)

    def test_autoloot_preference_is_user_configurable_and_persisted(self):
        self.assertIn("void SetAutoLootEnabled(bool bEnabled);", self.hero_h)
        method = self.hero_cpp.split("void AMoonfallHeroPawn::SetAutoLootEnabled(bool bEnabled)", 1)[1].split(
            "void AMoonfallHeroPawn::EquipBestInventoryAction()", 1)[0]
        self.assertIn("bAutoLootEnabled = bEnabled;", method)
        self.assertIn("AutoLootElapsed = 0.f;", method)
        self.assertIn('TEXT("AutoLootEnabled")', method)
        self.assertIn("GConfig->Flush(false, GGameUserSettingsIni)", method)
        self.assertIn("CollectPersistedGroundEquipmentCode(ItemCode, PersistentDropId)", (
            ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8"))

    def test_nearby_batch_loot_is_range_and_cover_safe(self):
        pickup = self.hero_cpp.split("void AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[1].split(
            "void AMoonfallHeroPawn::EquipBestInventoryAction()", 1)[0]
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("TActorIterator<AMoonfallGroundLoot> It(GetWorld()); It; ++It", pickup)
        self.assertIn("if(!MoonfallLootPickup::TryReachDistance(Delta.X,Delta.Y,Delta.Z,DistanceSq))continue;", pickup)
        self.assertLess(pickup.index("TryReachDistance("), pickup.index("NearbyLoot.Add("))
        self.assertIn("TWeakObjectPtr<AMoonfallGroundLoot> Loot;", pickup)
        self.assertIn("NearbyLoot.Sort(", pickup)
        self.assertIn("MoonfallLootPickup::Before(A.Order,B.Order)", pickup)
        self.assertIn("if (AMoonfallGroundLoot* Loot=Candidate.Loot.Get();IsValid(Loot)) Loot->TryCollect();", pickup)
        dispatch = pickup.split("for (const FPickupCandidate& Candidate : NearbyLoot)", 1)[1]
        for guard in ("IsActorBeingDestroyed()", "GetWorld()!=PickupWorld",
                      "GetWorld()->IsPaused()", "!FMath::IsFinite(Health)", "Health<=0.f",
                      "UGameplayStatics::GetPlayerPawn(this,0)!=this", "!HasBagRoom()"):
            self.assertLess(dispatch.index(guard), dispatch.index("Loot->TryCollect();"))
        self.assertLess(pickup.index("NearbyLoot.Sort("), pickup.index("Loot->TryCollect();"))
        self.assertNotIn("MaxLootCandidates", pickup)
        self.assertNotIn("MaxLootPerPress", pickup)
        self.assertNotIn("LineTraceSingleByChannel(", pickup)
        self.assertNotIn("EquipInventoryItem(", pickup)
        self.assertIn("AutoLootElapsed >= 0.35f", tick)
        self.assertIn("bAutoLootEnabled &&", tick)
        # Dialogue must suppress automatic collection and reset its timer.
        auto_loot = tick.split("// Throttled automatic pickup", 1)[1].split(
            "// Only track pointer motion", 1)[0]
        self.assertIn("&& !bResidentContextOpen)", auto_loot)
        self.assertLess(auto_loot.index("!bResidentContextOpen"), auto_loot.index(
            "AutoLootElapsed +="))
        self.assertIn("else AutoLootElapsed = 0.f;", auto_loot)
        for guard in ("HasAuthority()", "FMath::IsFinite(Health)", "bWorldProgressSaveInProgress",
                      "bCharacterRacePageOpen", "bCharacterRepPageOpen", "bCharacterProfessionsPageOpen",
                      "bSpellBookOpen", "bQuestLogOpen", "!FocusedResident.IsValid()",
                      "!FMath::IsFinite(AutoLootElapsed) || AutoLootElapsed < 0.f"):
            self.assertLess(auto_loot.index(guard), auto_loot.index("AutoLootElapsed +="))
        for guard in ("!HasAuthority()", "bWorldProgressSaveInProgress", "bCharacterRacePageOpen",
                      "bCharacterRepPageOpen", "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen"):
            self.assertLess(pickup.index(guard), pickup.index("GetOverlappingActors("))
            self.assertLess(pickup.index(guard), pickup.index("TActorIterator<AMoonfallGroundLoot>"))
        # Manual pickup shares the same guard before scanning world loot.
        pickup_guard = pickup.split("return;", 1)[0]
        self.assertIn("bResidentContextOpen", pickup_guard)
        self.assertLess(pickup.index("bResidentContextOpen"), pickup.index(
            "TActorIterator<AMoonfallGroundLoot>"))
        self.assertIn("bool bAutoLootEnabled = true;", self.hero_h)
        self.assertIn('TEXT("AutoLootEnabled"), bAutoLootEnabled', self.hero_cpp)

    def test_unified_v11_world_loot_persistence_is_atomic(self):
        from pathlib import Path
        persistent = (ROOT / "MoonfallPersistentSave.h").read_text()
        ground_h = (ROOT / "MoonfallGroundLoot.h").read_text()
        ground_cpp = (ROOT / "MoonfallGroundLoot.cpp").read_text()
        self.assertIn("int32 Version = 17;", persistent)
        self.assertIn("TArray<FMoonfallWorldLootRecord> PendingWorldLoot;", persistent)
        self.assertIn("TArray<FMoonfallWorldLootRecord> PendingWorldLoot;", self.hero_h)
        self.assertIn("Save->PendingWorldLoot = PendingWorldLoot;", self.hero_cpp)
        self.assertIn("Save->Version > MaxEquipmentSaveVersion", self.hero_cpp)
        self.assertIn("Save->Version >= 11", self.hero_cpp)
        self.assertIn("Seen.Contains(Record.DropId)", self.hero_cpp)
        self.assertIn("PendingWorldLoot = Save->Version >= 11", self.hero_cpp)
        self.assertIn("if (!SaveWorldProgress()) { PendingWorldLoot.SetNum(Before);RuneLedger.Bag=OldRunes;return false; }", self.hero_cpp)
        collect = self.hero_cpp.split(
            "bool AMoonfallHeroPawn::CollectPersistedGroundEquipmentCode",1)[1].split(
            "bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl",1)[0]
        self.assertIn("PendingWorldLoot.RemoveAt(Index);", collect)
        self.assertIn("PendingWorldLoot.Insert(Previous, Index);", collect)
        self.assertIn("CollectGroundEquipmentCodeImpl(ItemCode, INDEX_NONE)", collect)
        self.assertLess(collect.index("PendingWorldLoot.RemoveAt(Index);"),
                        collect.index("CollectGroundEquipmentCodeImpl(ItemCode, INDEX_NONE)"))
        self.assertIn("GetPersistentDropId()", ground_h)
        self.assertIn("Hero->CollectPersistedGroundEquipmentCode(ItemCode, PersistentDropId)", ground_cpp)
        self.assertIn("RestorePendingWorldEquipmentDrops();", self.hero_cpp)
        self.assertNotIn("UMoonfallRewardSaveGame", self.hero_cpp)

    def test_ground_loot_actor_enforces_reachability_before_destruction(self):
        actor = (ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8")
        method = actor.split("bool AMoonfallGroundLoot::TryCollect()", 1)[1]
        hero_guard = method.split("if (!IsValid(Hero)", 1)[1].split("return false;", 1)[0]
        for guard in ("!GetWorld()", "Hero->GetWorld()!=GetWorld()", "!Hero->HasAuthority()",
                      "Hero->IsActorBeingDestroyed()", "!Hero->IsPlayerControlled()",
                      "!FMath::IsFinite(Hero->Health)", "Hero->Health <= 0.f"):
            self.assertIn(guard, hero_guard)
        self.assertIn("bCollectionInProgress || !HasAuthority() || !GetWorld() || GetWorld()->IsPaused()", method)
        self.assertLess(method.index("TGuardValue<bool> CollectionGuard"), method.index("Hero->CollectGroundEquipmentCode(ItemCode)"))
        self.assertLess(method.index("if (!bSaved) return false;"), method.index("Destroy();"))
        reach = actor.split("bool AMoonfallGroundLoot::IsReachableFrom(", 1)[1].split("bool AMoonfallGroundLoot::TryCollect()", 1)[0]
        self.assertIn("HeroPosition.ContainsNaN()", reach)
        self.assertIn("LootPosition.ContainsNaN()", reach)
        self.assertIn("if(!MoonfallLootPickup::TryReachDistance(Delta.X,Delta.Y,Delta.Z,DistanceSq))return false;", reach)
        policy = (ROOT / "MoonfallLootPickupPolicy.h").read_text(encoding="utf-8")
        for guard in ("ReachXY=250.0", "ReachZ=150.0", "!std::isfinite(DX)", "!std::isfinite(DY)", "!std::isfinite(DZ)", "std::abs(DZ)>ReachZ", "DistanceSq>ReachXY*ReachXY"):
            self.assertIn(guard, policy)
        self.assertIn("SightParams.AddIgnoredActor(Hero);", reach)
        self.assertIn("SightParams.AddIgnoredActor(this);", reach)
        self.assertIn("GetWorld()->LineTraceSingleByChannel(SightHit,", reach)
        self.assertIn("ECC_Visibility, SightParams)) return false;", reach)
        self.assertIn("if (!bSaved) return false;", method)
        self.assertLess(reach.index("TryReachDistance("), reach.index("GetWorld()->LineTraceSingleByChannel(SightHit,"))
        self.assertLess(reach.index("GetWorld()->LineTraceSingleByChannel(SightHit,"), reach.index("return true;"))
        self.assertLess(method.index("if(!IsReachableFrom(Hero))return false;"),
                        method.index("Hero->CollectDungeonTreasureCode("))
        self.assertLess(method.index("Hero->CollectGroundEquipmentCode(ItemCode)"),
                        method.index("Destroy();"))

    def test_inventory_accepts_new_loot_without_rejection_or_auto_cleanup(self):
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split(
            "\n}", 1)[0]
        collect = self.hero_cpp.split("bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[1].split(
            "void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(", 1)[0]
        self.assertIn("InventoryItemCodes.Add(ItemCode);", award)
        self.assertNotIn("InventoryItemCodes.Num() >= 30", award)
        self.assertNotIn("DiscardIndex", award)
        self.assertNotIn("DiscardedCode", award)
        self.assertNotIn("InventoryItemCodes.RemoveAt(", award.split("if (!SaveWorldProgress())", 1)[0])
        self.assertEqual(award.count("InventoryItemCodes.RemoveAt("), 1)
        self.assertIn("InventoryItemCodes.RemoveAt(AddedIndex);", award.split("if (!SaveWorldProgress())", 1)[1].split("return;", 1)[0])
        self.assertIn("ReconcileCraftedInventorySelection();", award)
        self.assertLess(award.index("if (!SaveWorldProgress())"), award.index("ReconcileCraftedInventorySelection();"))
        # A failed disk write must not consume ground loot. The rollback is
        # explicitly inside the failed-save branch, never on successful pickup.
        self.assertIn("const int32 AddedIndex = InventoryItemCodes.Add(ItemCode);", collect)
        self.assertIn("if (!SaveWorldProgress()) {", collect)
        self.assertIn("InventoryItemCodes.RemoveAt(AddedIndex);", collect)
        self.assertLess(collect.index("if (!SaveWorldProgress()) {"),
                        collect.index("InventoryItemCodes.RemoveAt(AddedIndex);",
                                      collect.index("if (!SaveWorldProgress()) {")))
        self.assertLess(collect.index("InventoryItemCodes.RemoveAt(AddedIndex);",
                                      collect.index("if (!SaveWorldProgress()) {")),
                        collect.index("return false;", collect.index("if (!SaveWorldProgress()) {")))
        self.assertLess(collect.index("if (!SaveWorldProgress()) {"), collect.rindex("return true;"))

    def test_primary_stats_sheet_is_read_only_and_affects_combat_recovery(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn('ActionName="CharacterStats",Key=C', inputs)
        self.assertNotIn('ActionName="CharacterStats",Key=P', inputs)
        self.assertIn('ActionName="SpellBook",Key=P', inputs)
        self.assertNotIn('ActionName="DualCast",Key=C', inputs)
        # Controller A dispatches once instead of triggering three actions.
        a_mappings = [line for line in inputs.splitlines()
                      if line.startswith("+ActionMappings=") and "Key=Gamepad_FaceButton_Bottom" in line]
        self.assertEqual(a_mappings, ['+ActionMappings=(ActionName="ControllerConfirm",Key=Gamepad_FaceButton_Bottom)'])
        self.assertIn('ActionName="Jump",Key=SpaceBar', inputs)
        self.assertIn('ActionName="TalentSpend",Key=Enter', inputs)
        self.assertIn('BindAction(TEXT("ControllerConfirm"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerConfirm);', self.hero_cpp)
        self.assertIn('BindAction(TEXT("ControllerConfirm"), IE_Released, this, &AMoonfallHeroPawn::ControllerConfirmRelease);', self.hero_cpp)
        self.assertIn("void ControllerConfirm();", self.hero_h)
        confirm = self.hero_cpp.split("void AMoonfallHeroPawn::ControllerConfirm()", 1)[1].split(
            "void AMoonfallHeroPawn::ControllerConfirmRelease()", 1)[0]
        routes = ("if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;",
                  "if (bTalentWebOpen) { TalentSpendSelected(); return; }",
                  "if (bResidentContextOpen) { TryJump(); return; }",
                  "if (bOptionsOpen || bAtlasOpen || FocusedResident.IsValid()) return;",
                  "if (bInventoryOpen && bSpellBookOpen) return;",
                  "if (bInventoryOpen && bCharacterStatsOpen) { ToggleTalentWeb(); return; }",
                  "if (bInventoryOpen) { ToggleCharacterStats(); return; }",
                  " const bool bWasJumpPressed=bPressedJump;",
                  " TryJump();\n bControllerJumpStarted=!bWasJumpPressed && bPressedJump;")
        indices = [confirm.index(route) for route in routes]
        self.assertEqual(indices, sorted(indices))
        self.assertIn('BindAction(TEXT("CharacterStats"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleCharacterStats)', self.hero_cpp)
        self.assertIn("void ToggleCharacterStats();", self.hero_h)
        self.assertIn("bool bCharacterStatsOpen = false;", self.hero_h)
        for name in ("GetMight", "GetInsight", "GetResolve"):
            self.assertIn("int32 " + name + "() const;", self.hero_h)
            self.assertIn("int32 AMoonfallHeroPawn::" + name + "() const", self.hero_cpp)
        self.assertIn("MoonfallAttributes::MightSpellBonus(GetMight())", self.hero_cpp)
        self.assertIn("MoonfallAttributes::MightSpellBonus(Hero->GetMight())*100.f", self.hud)
        self.assertIn("MoonfallAttributes::InsightManaBonus(GetInsight())", self.hero_cpp)
        self.assertIn("MoonfallAttributes::InsightManaBonus(Hero->GetInsight())*100.f", self.hud)
        self.assertIn("MoonfallAttributes::ResolveStaminaBonus(GetResolve())", self.hero_cpp)
        self.assertIn("MoonfallAttributes::ResolveStaminaBonus(Hero->GetResolve())*100.f", self.hud)
        stats = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleCharacterStats()", 1)[1].split(
            "void AMoonfallHeroPawn::ToggleInventory()", 1)[0]
        self.assertIn("if (!bInventoryOpen) {", stats)
        self.assertIn("ToggleInventory();", stats)
        self.assertIn("bCharacterStatsOpen = true;", stats)
        self.assertIn("if (bCharacterStatsOpen) { ToggleCharacterRacePage(); return; }", stats)
        self.assertIn("bCharacterRacePageOpen = false;", stats)
        atlas = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleAtlasChronicleFocus()", 1)[1].split(
            "void AMoonfallHeroPawn::StepAtlasChronicle(", 1)[0]
        self.assertNotIn("ToggleCharacterRacePage();", atlas)
        self.assertIn('ActionName="ChronicleFocus",Key=Tab', inputs)
        self.assertIn("if (bOptionsOpen || Health <= 0.f || !FMath::IsFinite(Health)) return;", stats)
        self.assertIn("if (!bInventoryOpen) {", self.hero_cpp)
        self.assertIn("bCharacterStatsOpen = false;", self.hero_cpp)
        self.assertIn("bSpellBookOpen = false;", self.hero_cpp)
        self.assertIn("if (!bCharacterStatsOpen && !bSpellBookOpen) if(IsInventorySelectionVisible())ForgeInventoryItemLevels(InventorySelection, 5);", self.hero_cpp)
        self.assertIn("if (!bCharacterStatsOpen && !bSpellBookOpen) if(IsInventorySelectionVisible())ReforgeInventoryItemAffix(InventorySelection);", self.hero_cpp)
        self.assertIn("if (Hero->bCharacterStatsOpen)", hud)
        self.assertIn("PRIMARY ATTRIBUTES", hud)
        self.assertIn("SECONDARY STATS", hud)
        self.assertIn("EQUIPMENT SET BONUSES", hud)
        self.assertIn("C / D-pad Left/Right: stats & gear / ancestry / rep", hud)
        self.assertIn('TEXT("EQUIPPED GEAR | %d SLOTS")', hud)
        # The HUD now advertises both Escape and controller B.
        self.assertIn("Esc/Pad B: back", hud)
        options = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split("\n}", 1)[0]
        sheet_back = options.split("if (bCharacterStatsOpen) {", 1)[1].split("if (bSpellBookOpen)", 1)[0]
        self.assertIn("bCharacterStatsOpen = false;", sheet_back)
        self.assertIn("return;", sheet_back)
        self.assertNotIn("ToggleInventory();", sheet_back)
        self.assertIn("P: spell book", hud)
        self.assertIn("C/A: stats", hud)
        self.assertIn("A/K: talents   J/R3: atlas   Esc/Pad B: back   Select: close", hud)

    def test_wow_inspired_secondary_stats_and_three_slot_trait_sets(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        for signature in ("int32 GetSetPieceCount(int32 Affix) const;",
                          "float GetCriticalChance() const;", "float GetHasteBonus() const;",
                          "float GetMasteryBonus() const;", "float GetVersatilityBonus() const;"):
            self.assertIn(signature, self.hero_h)
        sets = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetSetPieceCount(", 1)[1].split(
            "float AMoonfallHeroPawn::GetCriticalChance()", 1)[0]
        set_body = sets.split("int32 AMoonfallHeroPawn::GetMight()", 1)[0]
        self.assertIn("Slot<MoonfallEquipmentLayout::ActiveSlotCount", set_body)
        self.assertIn("DecodeEquippedItem(Codes[Slot],Slot,Trait,Rarity,Tier)", set_body)
        self.assertIn("RefreshValidatedEquipmentSnapshot();", set_body)
        self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes;", set_body)
        self.assertNotIn("DecodeEquippedItem(GetEquipmentSlotCode(Slot),Slot,Trait,Rarity,Tier)", set_body)
        self.assertIn("Rarity>=1", set_body)
        self.assertNotIn("EquippedWeaponCode", set_body)
        decoder = self.hero_cpp.split("bool DecodeEquippedItem(", 1)[1].split("int32 ValidEquippedTier(", 1)[0]
        self.assertIn("ExpectedSlot >= MoonfallEquipmentLayout::ActiveSlotCount", decoder)
        self.assertIn("MoonfallEquipmentLayout::ValidFullItem(Code, ExpectedSlot)", decoder)
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        for guard in ("Code <= 0", "EncodedSlot == Slot", "Affix >= 0 && Affix <= 3",
                      "Rarity >= 0", "Rarity <= 5", "Tier >= 1", "Tier <= 25",
                      "(Rarity != 0 || Affix == 0)",
                      "Code == Affix * 100000 + Slot * 10000 + Rarity * 1000 + Tier"):
            self.assertIn(guard, policy)
        self.assertIn("MoonfallGearAdvisor::Valid(Code-Slot*10000,0)", policy)
        validator = self.hero_cpp.split("bool ValidMoonfallItemCode(int32 Code) {", 1)[1].split("\n}", 1)[0]
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,", validator)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Equip", validator)
        self.assertIn("ValidEquippedTier(OwnedWeaponCode, 0)", self.hero_cpp)
        self.assertIn("ValidEquippedTier(OwnedArmorCode, 1)", self.hero_cpp)
        self.assertIn("ValidEquippedTier(OwnedAccessoryCode, 2)", self.hero_cpp)
        self.assertIn("ValidEquippedTraitRarity(OwnedWeaponCode, 0, 1)", self.hero_cpp)
        self.assertIn("ValidEquippedTraitRarity(OwnedArmorCode, 1, 2)", self.hero_cpp)
        self.assertIn("ValidEquippedTraitRarity(OwnedAccessoryCode, 2, 3)", self.hero_cpp)
        # Every derived bonus must reject valid-looking codes for items not owned.
        stats = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetMight()", 1)[1].split(
            "AMoonfallHeroPawn::AMoonfallHeroPawn()", 1)[0]
        for slot, trait in ((0, 1), (1, 2), (2, 3)):
            self.assertGreaterEqual(stats.count(f"GetValidatedEquippedTier({slot})"), 1)
            self.assertIn(f"ValidEquippedTraitRarity(GetEquipmentSlotCode({slot}), {slot}, {trait})", stats)
        self.assertNotIn("InventoryItemCodes.Contains(", stats)
        for code in ("EquippedWeaponCode", "EquippedArmorCode", "EquippedAccessoryCode"):
            self.assertNotIn(code, stats)
        # Canonical slot reads establish ownership, never bag-wide set bonuses.
        self.assertNotIn("InventoryItemCodes.Contains(", set_body)
        self.assertNotIn("for (int32 Code : InventoryItemCodes)", sets)
        self.assertIn("MoonfallAttributes::TwoPieceSetBonus(1,GetSetPieceCount(1))", self.hero_cpp)
        for method, trait, pieces in (("GetMasteryBonus", 1, "Three"), ("GetVersatilityBonus", 2, "Two"), ("GetHasteBonus", 3, "Two")):
            body = self.hero_cpp.split(f"float AMoonfallHeroPawn::{method}() const", 1)[1].split("\n}", 1)[0]
            self.assertEqual(body.count(f"GetSetPieceCount({trait})"), 1)
            self.assertIn(f"const int32 SetPieces=GetSetPieceCount({trait});", body)
            self.assertIn(f"MoonfallAttributes::{pieces}PieceSetBonus({trait},SetPieces)", body)
            self.assertIn(f"MoonfallAttributes::FourPieceSetBps({trait},SetPieces)", body)
        mastery = self.hero_cpp.split("float AMoonfallHeroPawn::GetMasteryBonus() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("RefreshValidatedEquipmentSnapshot();", mastery)
        self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes;", mastery)
        for slot in range(3):
            self.assertIn(f"ValidEquippedTier(Codes[{slot}],{slot})", mastery)
        self.assertIn("DecodeFullItem(Codes[Slot]).Tier", mastery)
        self.assertIn("IsRingSlot(Slot)", mastery)
        self.assertIn("GetSetPieceCount(2), HasLegendaryPerk(1), ShieldProtection);", self.hero_cpp)
        armor_policy = (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8").split("constexpr float EquipmentMitigation(",1)[1].split("\n }",1)[0]
        self.assertIn("ThreePieceSetBonus(2,WardPieces)", armor_policy)
        self.assertIn("MoonfallAttributes::ThreePieceSetBonus(3,GetSetPieceCount(3))", self.hero_cpp)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("const float Haste = GetHasteBonus();", cast)
        self.assertIn("TryCooldownRemaining(Cooldowns[School], Time, LastCastTime[Hand], Haste, Remaining)", cast)
        self.assertIn("TryCooldownRemaining(Cooldowns[School], Time, LastCastTime[1], Haste, Remaining)", cast)
        self.assertIn("const bool bCriticalSpell = FMath::FRand() < GetCriticalChance();", cast)
        self.assertIn("MoonfallAttributes::CriticalMultiplier(bCriticalSpell,bCriticalSpell&&HasLegendaryPerk(0))", cast)
        self.assertIn("(1.f + GetMasteryBonus()) * (1.f + GetVersatilityBonus())", cast)
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split("void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertIn("MoonfallAttributes::MeleeHasteRate(GetHasteBonus())", melee)
        self.assertIn("Attack.RecoveryScale / MeleeRate", melee)
        self.assertIn("Anim->Montage_Play(Montage, MeleeRate);", melee)
        self.assertLess(melee.index("if (!bLivingTarget"), melee.index("FMath::FRand() < GetCriticalChance()"))
        self.assertIn("TalentMeleeMultiplier * CriticalScale", melee)
        self.assertIn("MoonfallAttributes::GearMasteryRating(PrimaryTierTotal+ExtraTierTotal)", self.hero_cpp)
        self.assertIn("BuildArmorPrimary(MoonfallAttributes::BuildPrimary(Level,Tier(0),Tier(1),Tier(2))", self.hero_cpp)
        self.assertIn("Tier(3),Tier(4),Tier(6)", self.hero_cpp)
        extra = self.hero_cpp.split("float AMoonfallHeroPawn::GetExtraAffixBonus(", 1)[1].split("float AMoonfallHeroPawn::GetCriticalChance()", 1)[0]
        self.assertIn("RefreshValidatedEquipmentSnapshot();", extra)
        self.assertIn("IsRingSlot(Slot)", extra)
        self.assertIn("if(Item.Rarity==5)++LegendaryPieces", extra)
        self.assertIn("LegendaryAffixBps(LegendaryPieces)", extra)
        self.assertIn("EXTRA ARMOR TRAIT DR AFTER 3 PIECES", self.hud)
        self.assertIn("LEGENDARY TRAIT", self.hud)
        for trait in (1,2,3): self.assertIn(f"GetExtraAffixBonus({trait})", self.hero_cpp)
        rings = self.hero_cpp.split("AMoonfallHeroPawn::GetNativeRingBonuses() const", 1)[1].split("float AMoonfallHeroPawn::GetRingLuckBonus()", 1)[0]
        self.assertIn("ActiveSlotCount<=MoonfallEquipmentLayout::LegacySlotCount", rings)
        self.assertIn("RefreshValidatedEquipmentSnapshot();", rings)
        self.assertIn("ValidEquippedRarity(OwnedArmorCode, 1), GetVersatilityBonus(),", self.hero_cpp)
        self.assertIn("SafeVersatility*0.5f", armor_policy)
        self.assertIn("GetSetPieceCount(1)", hud)
        self.assertIn("GetSetPieceCount(2)", hud)
        self.assertIn("GetSetPieceCount(3)", hud)
        self.assertIn("Crit %.1f%%   Haste %.1f%%   Mastery %.1f%%   Versatility %.1f%%", hud)
        self.assertIn("2/3/4pc bonuses", hud)
        self.assertIn("SetBuildProfile(BuildForce,BuildWard,BuildFocus)", hud)
        self.assertIn("SecondaryInDiminishingReturns(Value,Base,Reference)", hud)
        self.assertIn("* DIMINISHING RETURNS", hud)
        self.assertIn("DRMark(SheetCrit,0.05f,0.25f)", hud)
        self.assertIn("DRMark(SheetHaste,0.f,0.20f)", hud)
        self.assertIn("DRMark(SheetMastery,0.f,0.16f)", hud)
        self.assertIn("DRMark(SheetVers,0.f,0.12f)", hud)
        self.assertNotIn("PRIMARY ATTRIBUTES | SOFT CAP 200", hud)
        for stat in ("Strength", "Agility", "Intellect"):
            self.assertIn(f"PrimaryDRMark(Primary.{stat})", hud)
        self.assertNotIn("PrimaryDRMark(Primary.Stamina)", hud)
        for stat, threshold in (("Speed", "0.10f"), ("Leech", "0.05f"), ("Luck", "0.05f")):
            self.assertIn(f"TertiaryDRMark(Sheet{stat},{threshold})", hud)
        self.assertIn("EQUIPMENT SET BONUSES | %s | %s", hud)
        for family, trait in (("Force", 1), ("Ward", 2), ("Focus", 3)):
            self.assertIn(f"{family} %dpc | 2/3/4pc %s%s%s", hud)
            for threshold in (2, 3, 4):
                self.assertIn(f'Build{family}>={threshold}?TEXT("+"):TEXT("-")', hud)
            self.assertIn(f"FourPieceSetBps({trait},Build{family})*0.01f", hud)
            self.assertIn(f"TwoPieceSetBonus({trait},Build{family})*100.f", hud)
            self.assertIn(f"ThreePieceSetBonus({trait},Build{family})*100.f", hud)
        self.assertIn("ThreePieceSetBonus(3,Hero->GetSetPieceCount(3))", hud)
        self.assertIn("raw crit +%.1f%%, mastery +%.1f%%", hud)
        self.assertIn("raw vers +%.1f%%, armor +%.1f%% pre-cap", hud)
        self.assertIn("raw haste +%.1f%%, mana regen +%.1f%%", hud)
        self.assertIn("MULTIPLE PATHS", hud)
        self.assertIn("return !bCompactStats || Row<=13 || Row==22 || Row==26 || Row==27", hud)
        self.assertIn("if(ShowStatRow(Row)) ++VisibleStatRowCount", hud)
        self.assertIn("if (!ShowStatRow(Row)) continue", hud)
        self.assertIn("const float MinStatsHeight=float(VisibleStatRowCount)*9.f", hud)
        self.assertIn("!(bCompactStats && Row==22)", hud)
        self.assertIn("RowY+2.f*StatsRowHeight > StatsBottom", hud)
        self.assertIn("Max health %s | Mana %s | Stamina %s", hud)
        self.assertIn("FMath::IsFinite(Value)&&Value>0.f", hud)
        for resource in ("Health", "Mana", "Stamina"):
            self.assertIn(f"ResourceCapacityLabel(Hero->Max{resource})", hud)
        compact_rows = [row for row in range(28) if row <= 13 or row in (22, 26, 27)]
        self.assertEqual(len(compact_rows), 17)
        self.assertIn(1, compact_rows)
        for heading in (2, 6, 9, 11, 26):
            self.assertIn(heading + 1, compact_rows)
        self.assertIn("TERTIARY STATS | * DIMINISHING RETURNS", hud)
        self.assertIn("MOONFALL TRAITS", hud)
        self.assertIn("Critical Strike %.1f%%%s | Haste %.1f%%%s", hud)
        self.assertIn("Mastery %.1f%%%s | Versatility %.1f%%%s", hud)
        self.assertIn("Strength %d%s | Agility %d%s", hud)
        self.assertIn("Intellect %d%s | Stamina %d", hud)
        self.assertIn("Armor %.1f%% / %.0f%% cap%s", hud)
        self.assertIn("MoonfallAttributes::EquipmentArmorCeiling*100.f,*ShieldStatus", hud)
        self.assertIn("MoonfallAttributes::LegendaryArmorBonus(true)*100.f,", hud)
        self.assertIn("(StatsBottom-StatsStartY)/float(FMath::Max(1,VisibleStatRowCount))", hud)
        self.assertIn("COMBAT EFFECTS | LEVEL: MELEE +%.1f%% / SPELL POWER +%.1f%%", hud)
        self.assertIn("Attributes: melee +%.1f%% | hostile spell +%.1f%%", hud)
        self.assertIn("MoonfallAttributes::MeleeLevelBonusBps(Hero->Level)*0.01f", hud)
        self.assertIn("(MoonfallAttributes::LevelSpellPowerMultiplier(Hero->Level)-1.f)*100.f", hud)
        self.assertIn("MoonfallAttributes::MeleeBonusBps(Primary)*0.01f", hud)
        self.assertIn("MoonfallAttributes::SpellBonusBps(Primary.Intellect)*0.01f", hud)
        self.assertIn("MoonfallAttributes::HealthBonus(Primary.Stamina)", hud)
        self.assertIn("MoonfallAttributes::CriticalMultiplier(true,Hero->HasLegendaryPerk(0))", hud)
        self.assertIn("SETS | Force %d | Ward %d | Focus %d | %s", hud)
        self.assertIn("BuildForce,BuildWard,BuildFocus,*BuildNext", hud)
        self.assertIn("const FString& StatLine=bCompactStats&&Row==22?CompactSetSummary:CharacterLines[Row]", hud)
        self.assertIn("GetTextSize(StatLine,TextW,TextH,StatFont,1.f)", hud)
        self.assertIn("if(StatScale>0.f)DrawText(StatLine,", hud)
        self.assertIn("FMath::Max(0.f,StatPanelWidth-8.f-RightReserve)/TextW", hud)
        self.assertIn("FMath::Max(0.f,StatsRowHeight-2.f)/TextH", hud)
        self.assertIn("Threshold<=4;++Threshold", hud)
        self.assertIn("BonusNames[3][3]", hud)
        # Four-piece bonuses are checked against the single validated SetPieces read above.
        self.assertIn("Top + 145.f + (DisplayPosition - PageStart) * RowSpacing", hud)

    def test_live_combat_never_uses_unverified_equipment_fields(self):
        source = self.hero_cpp
        regen = source.split("const float CombatManaFactor =", 1)[1].split(
            "// Recovery in any menu", 1)[0]
        attack = source.split("const int32 OwnedWeaponCode =", 1)[1].split(
            "const float MomentumBonus", 1)[0]
        defense = source.split("float AMoonfallHeroPawn::GetEquipmentArmorMitigation(bool bIncludeShield) const", 1)[1].split(
            "void AMoonfallHeroPawn::ApplyMoonfallDamage", 1)[0]
        self.assertIn("ValidEquippedTier(OwnedAccessoryCode, 2)", regen)
        self.assertIn("ValidEquippedRarity(OwnedAccessoryCode, 2)", regen)
        self.assertIn("OwnedAccessoryCode = GetEquipmentSlotCode(2)", regen)
        self.assertIn("ValidEquippedTier(OwnedWeaponCode, 0)", attack)
        self.assertIn("ValidEquippedRarity(OwnedWeaponCode, 0)", attack)
        self.assertIn("GetEquipmentSlotCode(0)", attack)
        self.assertIn("ValidEquippedTier(OwnedArmorCode, 1)", defense)
        self.assertIn("ValidEquippedRarity(OwnedArmorCode, 1)", defense)
        self.assertIn("GetEquipmentSlotCode(1)", defense)
        # Match complete identifiers, not the names of validated bonus helpers.
        for block, unsafe in ((regen, "AccessoryTier"), (attack, "WeaponTier"),
                              (defense, "ArmorTier")):
            self.assertNotRegex(block, r"\b" + unsafe + r"\b")

    def test_rare_and_higher_affix_reforging_preserves_equipped_stats_and_costs(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn('ActionName="ReforgeGear",Key=G', inputs)
        self.assertIn('ActionName="ControllerLeftShoulder",Key=Gamepad_LeftShoulder', inputs)
        self.assertIn('BindAction(TEXT("ReforgeGear"), IE_Pressed, this, &AMoonfallHeroPawn::ReforgeSelectedInventoryItem)', self.hero_cpp)
        self.assertIn("bool ReforgeInventoryItemAffix(int32 InventoryIndex);", self.hero_h)
        self.assertIn("void OnEquipmentReforged(int32 NewItemCode, int32 SalvageSpent);", self.hero_h)
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::ReforgeInventoryItemAffix(", 1)[1].split(
            "bool AMoonfallHeroPawn::AscendInventoryItemRarity(", 1)[0]
        self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen", body)
        self.assertIn("|| bOptionsOpen || Health <= 0.f", body)
        self.assertIn("!InventoryItemCodes.IsValidIndex(InventoryIndex)", body)
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,", body)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Reforge", body)
        self.assertIn("const int32 Cost = MoonfallSpellBook::ReforgeSalvageCost(Tier,Rarity);", body)
        policy = (ROOT / "MoonfallSpellBook.h").read_text(encoding="utf-8")
        self.assertIn("Tier<1||Tier>25||Rarity<2||Rarity>5?0:12+Tier*2+Rarity*8", policy)
        self.assertIn("Slot==0?MoonfallSpellBook::NextWeaponRune(Affix)", body)
        self.assertIn("if (Cost<=0||Salvage < Cost) return false;", body)
        self.assertIn("Affix == 0 ? FMath::RandRange(1, 3)", body)
        self.assertIn("FMath::RandRange(1, 2)) % 3", body)
        self.assertIn("const bool bReforgingEquipped = Code == EquippedCode;", body)
        self.assertIn("if (bReforgingEquipped && !EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot))", body)
        self.assertIn("InventoryItemCodes[InventoryIndex] = Code;", body)
        self.assertLess(body.index("EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot)"), body.index("Salvage -= Cost;"))
        self.assertIn("OnEquipmentReforged(NewCode, Cost);", body)
        self.assertNotIn("InventoryItemCodes.RemoveAt(", body)
        self.assertIn("const int32 ReforgeCost = MoonfallSpellBook::ReforgeSalvageCost(SelectedTier,SelectedRarity);", hud)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Reforge", hud)
        self.assertIn("G / LB: reforge", hud)

    def test_emerald_and_legendary_rarity_are_validated_and_visible(self):
        ground = (ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn('TEXT("Emerald"), TEXT("Legendary")', ground)
        self.assertIn('TEXT("Emerald"), TEXT("Legendary")', hud)
        self.assertIn("FColor(58,214,107)", ground)
        self.assertIn("FColor(255,132,32)", ground)
        self.assertIn("FLinearColor(0.23f,0.84f,0.42f)", hud)
        self.assertIn("FLinearColor(1.f,0.52f,0.12f)", hud)
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(InItemCode,MoonfallEquipmentLayout::ActiveSlotCount,", ground)
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(ItemCode,MoonfallEquipmentLayout::ActiveSlotCount,", self.hero_cpp)
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        self.assertIn("Rarity <= 5", policy)
        self.assertIn("case EInventoryOperation::Ascend:return Rarity<5;", policy)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Ascend", hud)
        self.assertIn("DecodeFullItem(SelectedCode)", hud)
        self.assertIn("L>=60&&R<BossLegendaryChance(L)+Luck?5", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))
        self.assertIn("L>=30&&R<BossEpicOrBetterChance(L)+Luck?4", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))
        self.assertIn("MoonfallAttributes::WeaponRaritySpellBonus(ValidEquippedRarity(OwnedWeaponCode, 0))", self.hero_cpp)
        armor_policy = (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8").split("constexpr float EquipmentMitigation(",1)[1].split("\n }",1)[0]
        self.assertIn("Clamp(Rarity,0,5)*0.005f", armor_policy)
        self.assertIn("Raw>EquipmentArmorCeiling?EquipmentArmorCeiling:Raw", armor_policy)
        self.assertIn("TraitBonus(Rarity,0.02f,0.10f)", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))

    def test_controller_back_closes_defeated_inventory_without_mutation(self):
        back = self.hero_cpp.split("void AMoonfallHeroPawn::ControllerBack()", 1)[1].split(
            "void AMoonfallHeroPawn::ControllerConfirm()", 1)[0]
        routes = ("if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health < 0.f) return;",
                  "if (Health == 0.f) { if (bInventoryOpen) OpenOptions(); return; }",
                  "TalentCloseWeb(); return;", "AscendSelectedInventoryItem(); return;", "Dodge();")
        indices = [back.index(route) for route in routes]
        self.assertEqual(indices, sorted(indices))
        options = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1]
        self.assertIn("if (Health == 0.f && bInventoryOpen) { ToggleInventory(); return; }", options)

    def test_item_rarity_ascension_is_paid_bounded_and_updates_equipped_stats(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn('ActionName="AscendGear",Key=R', inputs)
        self.assertIn('ActionName="ControllerBack",Key=Gamepad_FaceButton_Right', inputs)
        self.assertNotIn('ActionName="AscendGear",Key=Gamepad_FaceButton_Right', inputs)
        back = self.hero_cpp.split("void AMoonfallHeroPawn::ControllerBack()", 1)[1].split(
            "void AMoonfallHeroPawn::ControllerConfirm()", 1)[0]
        self.assertIn("if (bInventoryOpen) { AscendSelectedInventoryItem(); return; }", back)
        self.assertLess(back.index("TalentCloseWeb(); return;"), back.index("AscendSelectedInventoryItem(); return;"))
        self.assertLess(back.index("AscendSelectedInventoryItem(); return;"), back.index("Dodge();"))
        self.assertIn('BindAction(TEXT("AscendGear"), IE_Pressed, this, &AMoonfallHeroPawn::AscendSelectedInventoryItem)', self.hero_cpp)
        self.assertIn("bool AscendInventoryItemRarity(int32 InventoryIndex);", self.hero_h)
        self.assertIn("void OnEquipmentAscended(int32 NewItemCode, int32 SalvageSpent);", self.hero_h)
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::AscendInventoryItemRarity(", 1)[1].split(
            "int32 AMoonfallHeroPawn::ForgeInventoryItemLevels(", 1)[0]
        self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen", body)
        self.assertIn("|| bOptionsOpen || Health <= 0.f", body)
        self.assertIn("!InventoryItemCodes.IsValidIndex(InventoryIndex)", body)
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,", body)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Ascend", body)
        self.assertIn("const int32 Cost = 20 + Tier * 3 + Rarity * 15;", body)
        self.assertIn("if (Salvage < Cost) return false;", body)
        self.assertIn("const bool bAscendingEquipped = Code == EquippedCode;", body)
        self.assertIn("if (bAscendingEquipped && !EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot))", body)
        self.assertIn("InventoryItemCodes[InventoryIndex] = Code;", body)
        self.assertLess(body.index("EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot)"), body.index("Salvage -= Cost;"))
        self.assertIn("OnEquipmentAscended(NewCode, Cost);", body)
        self.assertNotIn("InventoryItemCodes.RemoveAt(", body)
        self.assertIn("const int32 AscendCost = 20 + SelectedTier * 3 + SelectedRarity * 15;", hud)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Ascend", hud)
        self.assertIn("R / B: ascend", hud)

    def test_equipped_rarity_adds_bounded_combat_stats_and_inventory_preview(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("MoonfallAttributes::WeaponRaritySpellBonus(ValidEquippedRarity(OwnedWeaponCode, 0))", self.hero_cpp)
        self.assertIn("ValidEquippedRarity(OwnedArmorCode, 1), GetVersatilityBonus(),", self.hero_cpp)
        armor_policy = (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8").split("constexpr float EquipmentMitigation(",1)[1].split("\n }",1)[0]
        self.assertIn("Clamp(Rarity,0,5)*0.005f", armor_policy)
        self.assertIn("MoonfallAttributes::AccessoryRarityManaBonus(ValidEquippedRarity(OwnedAccessoryCode, 2))", self.hero_cpp)
        self.assertIn("MoonfallAttributes::WeaponRaritySpellBonus(ValidEquippedRarity(OwnedWeaponCode, 0))", self.hero_cpp)
        self.assertIn("Raw>EquipmentArmorCeiling?EquipmentArmorCeiling:Raw", armor_policy)
        self.assertIn("FMath::Min(MoonfallAttributes::EquipmentArmorCeiling,Base+(Runes.ProtectionBps+Runes.GuardianBps)*0.0001f)", self.hero_cpp)
        self.assertIn("MoonfallAttributes::AccessoryRarityManaBonus(ValidEquippedRarity(OwnedAccessoryCode, 2))", self.hero_cpp)
        self.assertIn("MoonfallAttributes::WeaponRaritySpellBonus(WeaponRarity)", hud)
        self.assertIn("Hero->GetEquipmentArmorMitigation()", hud)
        self.assertIn("MoonfallAttributes::AccessoryRarityManaBonus(AccessoryRarity)", hud)
        self.assertIn("Equipped: +%.1f%% spell damage", hud)
        self.assertIn("const int32 PerPage = Hero->GetInventoryVisibleRows();", hud)
        self.assertIn("FMath::Clamp(FMath::FloorToInt((PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / 25.f), 2, 20)", self.hero_cpp)
        self.assertIn("Top + 145.f + (DisplayPosition - PageStart) * RowSpacing", hud)
        self.assertIn("Top + 75.f", hud)
        self.assertIn("Hero->GetEquipmentArmorMitigation()", hud)
        self.assertIn("MoonfallAttributes::AccessoryFocusManaBonus(AccessoryTrait == 3 && AccessoryRarity > 0)", hud)
        self.assertIn("MoonfallAttributes::WeaponForceSpellBonus(WeaponTrait == 1 && WeaponRarity > 0)", hud)

    def test_forge_five_reuses_safe_single_tier_crafting_and_hud_previews_cost(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn('ActionName="ForgeFive",Key=H', inputs)
        self.assertIn('ActionName="ControllerRightShoulder",Key=Gamepad_RightShoulder', inputs)
        self.assertIn('BindAction(TEXT("ForgeFive"), IE_Pressed, this, &AMoonfallHeroPawn::ForgeFiveSelectedInventoryItem)', self.hero_cpp)
        self.assertIn('int32 ForgeInventoryItemLevels(int32 InventoryIndex, int32 MaxLevels);', self.hero_h)
        self.assertIn('void ForgeFiveSelectedInventoryItem();', self.hero_h)
        body = self.hero_cpp.split("int32 AMoonfallHeroPawn::ForgeInventoryItemLevels(", 1)[1].split(
            "void AMoonfallHeroPawn::ForgeFiveSelectedInventoryItem()", 1)[0]
        self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen", body)
        self.assertIn("|| bOptionsOpen || Health <= 0.f", body)
        self.assertIn("!InventoryItemCodes.IsValidIndex(InventoryIndex)", body)
        self.assertIn("FMath::Clamp(MaxLevels, 0, 5)", body)
        self.assertIn("if (!UpgradeInventoryItem(InventoryIndex)) break;", body)
        self.assertNotIn("Salvage -=", body)
        self.assertNotIn("InventoryItemCodes.RemoveAt(", body)
        self.assertIn("const int32 NextCost = 4 + SelectedTier * 2 + SelectedRarity * 3;", hud)
        self.assertIn("Hero->Salvage >= NextCost", hud)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Upgrade", hud)
        self.assertIn("H / RB: forge 5", hud)

    def test_salvage_upgrades_equipped_and_unequipped_gear_by_explicit_inventory_action(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn('ActionName="UpgradeGear",Key=U', inputs)
        rt_mappings = [line for line in inputs.splitlines()
                       if line.startswith("+ActionMappings=") and "Key=Gamepad_RightTrigger" in line]
        self.assertEqual(rt_mappings, ['+ActionMappings=(ActionName="RightHandAction",Key=Gamepad_RightTrigger)'])
        self.assertIn('BindAction(TEXT("RightHandAction"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerRightTrigger);', self.hero_cpp)
        self.assertIn("void ControllerRightTrigger();", self.hero_h)
        trigger = self.hero_cpp.split("void AMoonfallHeroPawn::ControllerRightTrigger()", 1)[1].split(
            "void AMoonfallHeroPawn::ControllerBack()", 1)[0]
        routes = ("if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;",
                  "if (bTalentWebOpen || bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;",
                  "if (bInventoryOpen) { UpgradeSelectedInventoryItem(); return; }",
                  " RightHandAction();\n}")
        indices = [trigger.index(route) for route in routes]
        self.assertEqual(indices, sorted(indices))
        self.assertIn('BindAction(TEXT("UpgradeGear"), IE_Pressed, this, &AMoonfallHeroPawn::UpgradeSelectedInventoryItem)', self.hero_cpp)
        self.assertIn('bool UpgradeInventoryItem(int32 InventoryIndex);', self.hero_h)
        self.assertIn('void UpgradeSelectedInventoryItem();', self.hero_h)
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::UpgradeInventoryItem(int32 InventoryIndex)", 1)[1].split(
            "void AMoonfallHeroPawn::UpgradeSelectedInventoryItem()", 1)[0]
        self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen", body)
        self.assertIn("|| bOptionsOpen || Health <= 0.f", body)
        self.assertIn("!InventoryItemCodes.IsValidIndex(InventoryIndex)", body)
        self.assertIn("const int32 EquippedCode = GetEquipmentSlotCode(Slot);", body)
        self.assertIn("const int32 PreviousEquippedTier = GetValidatedEquippedTier(Slot);", body)
        self.assertIn("const bool bUpgradingEquipped = Code == EquippedCode;", body)
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,", body)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Upgrade", body)
        self.assertIn("const int32 Cost = MoonfallForgeForecast::Cost(Tier, Rarity);", body)
        self.assertIn("if (Cost <= 0 || Salvage < Cost) return false;", body)
        self.assertLess(body.index("if (Cost <= 0 || Salvage < Cost)"), body.index("Salvage -= Cost;"))
        policy = (ROOT / "MoonfallForgeForecast.h").read_text(encoding="utf-8")
        self.assertIn("4 + Tier * 2 + Rarity * 3", policy)
        self.assertIn("InventoryItemCodes[InventoryIndex] = NewCode;", body)
        self.assertIn("OnEquipmentCrafted(NewCode, Cost);", body)
        self.assertNotIn("InventoryItemCodes.RemoveAt(", body)
        self.assertIn("if (bUpgradingEquipped && !EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot))", body)
        self.assertIn("InventoryItemCodes[InventoryIndex] = Code;", body)
        self.assertLess(body.index("EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot)"), body.index("Salvage -= Cost;"))
        self.assertIn("U / RT: +1 tier", hud)

    def test_explicit_equip_best_loadout_is_validated_and_never_auto_equips_loot(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        self.assertNotIn('ActionName="EquipBest",Key=B', inputs)
        self.assertIn('ActionName="Inventory",Key=B', inputs)
        lt_mappings = [line for line in inputs.splitlines()
                       if line.startswith("+ActionMappings=") and "Key=Gamepad_LeftTrigger" in line]
        self.assertEqual(lt_mappings, ['+ActionMappings=(ActionName="DualCast",Key=Gamepad_LeftTrigger)'])
        self.assertIn('BindAction(TEXT("DualCast"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerLeftTrigger);', self.hero_cpp)
        self.assertIn("void ControllerLeftTrigger();", self.hero_h)
        trigger = self.hero_cpp.split("void AMoonfallHeroPawn::ControllerLeftTrigger()", 1)[1].split(
            "void AMoonfallHeroPawn::ControllerRightTrigger()", 1)[0]
        routes = ("if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health < 0.f) return;",
                  "if (bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;",
                  "if (bTalentWebOpen) { TalentConfirmRespec(); return; }",
                  "if (bInventoryOpen) { EquipBestInventoryAction(); return; }",
                  "if (Health <= 0.f) return;",
                  " CastBoth();\n}")
        indices = [trigger.index(route) for route in routes]
        self.assertEqual(indices, sorted(indices))
        self.assertIn('BindAction(TEXT("EquipBest"), IE_Pressed, this, &AMoonfallHeroPawn::EquipBestInventoryAction)', self.hero_cpp)
        self.assertIn("void EquipBestInventoryAction();", self.hero_h)
        action = self.hero_cpp.split("void AMoonfallHeroPawn::EquipBestInventoryAction()", 1)[1].split("}", 1)[0]
        self.assertIn("if(IsRunePanelOpen())return;", action)
        self.assertIn("if (!bCharacterStatsOpen && !bSpellBookOpen) EquipBestInventoryUpgrades();", action)
        self.assertIn('int32 EquipBestInventoryUpgrades();', self.hero_h)
        self.assertIn('void OnBestLoadoutEquipped(int32 UpgradesEquipped);', self.hero_h)
        body = self.hero_cpp.split("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[1].split(
            "bool AMoonfallHeroPawn::EquipInventoryItem(", 1)[0]
        self.assertIn("if (!bInventoryOpen || bOptionsOpen || Health < 0.f) return 0;", body)
        self.assertIn("ReadOwnedEquipmentLoadout(*this)", body)
        self.assertIn("InventoryItemCodes.Num()", body)
        self.assertIn("MoonfallEquipmentLayout::FPlanner Planner(EquippedCodes,", body)
        self.assertIn("IsRecentlyInCombatForAmbientAI(),MoonfallEquipmentLayout::ActiveSlotCount)", body)
        self.assertIn("Planner.Add(InventoryItemCodes[Index], Index)", body)
        self.assertIn("Planner.Finish()", body)
        self.assertIn("InventoryItemCodes[Index] != Plan.Codes[Slot]", body)
        self.assertIn("EquipInventoryItem(Index)", body)
        loop = body.split("for (int32 Slot = 0; Slot < MoonfallEquipmentLayout::ActiveSlotCount; ++Slot)", 1)[1]
        self.assertLess(loop.index("if (!IsValid(this) || IsActorBeingDestroyed()) break;"),
                        loop.index("IsRecentlyInCombatForAmbientAI()"))
        self.assertLess(loop.index("if (!IsValid(this) || IsActorBeingDestroyed()) break;"),
                        loop.index("GetEquipmentSlotCode(Slot)"))
        self.assertLess(loop.index("!bInventoryOpen || bOptionsOpen || bCharacterStatsOpen || bSpellBookOpen"),
                        loop.index("InventoryItemCodes[Index] != Plan.Codes[Slot]"))
        self.assertIn("bWorldProgressLoadInProgress || bTalentAllocationInProgress || bEquipmentCraftInProgress) break;", loop)
        self.assertIn("OnBestLoadoutEquipped(UpgradesEquipped);", body)
        self.assertNotIn("SalvageInventoryItem(", body)
        self.assertNotIn("RemoveAt(", body)
        pickup = self.hero_cpp.split("bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[1].split(
            "void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(", 1)[0]
        self.assertNotIn("EquipBestInventoryUpgrades", pickup)

    def test_inventory_salvage_is_validated_and_protects_equipped_gear(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        self.assertIn('ActionName="InventorySalvage",Key=Delete', inputs)
        self.assertIn('ActionName="ControllerLootOrSalvage",Key=Gamepad_FaceButton_Left', inputs)
        x_mappings = [line for line in inputs.splitlines()
                      if line.startswith("+ActionMappings=") and "Key=Gamepad_FaceButton_Left" in line]
        self.assertEqual(x_mappings, ['+ActionMappings=(ActionName="ControllerLootOrSalvage",Key=Gamepad_FaceButton_Left)'])
        self.assertIn("void ControllerLootOrSalvage();", self.hero_h)
        self.assertIn('BindAction(TEXT("ControllerLootOrSalvage"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerLootOrSalvage);', self.hero_cpp)
        route = self.hero_cpp.split("void AMoonfallHeroPawn::ControllerLootOrSalvage()", 1)[1].split("\n}", 1)[0]
        guards = ("if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;",
                  "if (bTalentWebOpen || bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;",
                  "if (bInventoryOpen) { InventorySalvage(); return; }",
                  "PickupNearestGroundLoot();")
        indices = [route.index(guard) for guard in guards]
        self.assertEqual(indices, sorted(indices))
        self.assertIn("bool SalvageInventoryItem(int32 InventoryIndex);", self.hero_h)
        self.assertIn("void SalvageSelectedInventoryItem();", self.hero_h)
        self.assertIn('BindAction(TEXT("InventorySalvage"), IE_Pressed', self.hero_cpp)
        salvage = self.hero_cpp.split("bool AMoonfallHeroPawn::SalvageInventoryItem(int32 InventoryIndex)", 1)[1].split(
            "void AMoonfallHeroPawn::OpenOptions()", 1)[0]
        self.assertIn("InventoryItemCodes.IsValidIndex(InventoryIndex)", salvage)
        self.assertIn("ReconcileRemovedInventorySelection(InventoryIndex);", salvage)
        self.assertIn("Worn[Slot] = GetRawEquipmentSlotCode(Slot);", salvage)
        self.assertIn("Slot < MoonfallEquipmentLayout::ActiveSlotCount", salvage)
        self.assertIn("MoonfallEquipmentLayout::CanRemoveFullCopy(Code,Worn,", salvage)
        self.assertIn("MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes", salvage)
        self.assertLess(salvage.index("MoonfallEquipmentLayout::CanRemoveFullCopy("), salvage.index("Salvage = PreviousSalvage + SalvageReward;"))
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        self.assertIn("(Rarity != 0 || Affix == 0)", policy)
        self.assertIn("Tier >= 1 && Tier <= 25", policy)
        self.assertIn("Slot>=ActiveSlots||!Valid(Code,Slot)", policy)
        self.assertIn("CanOperate(Code,ActiveSlots,EInventoryOperation::Salvage)", policy)
        removal = policy.split("bool CanRemoveSelectedCopy(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if(Worn[Slot]==Code)++References;", removal)
        self.assertIn("Candidate==Code&&++Copies>References", removal)
        full_removal = policy.split("bool CanRemoveFullCopy(", 1)[1].split("\n}", 1)[0]
        self.assertIn("FullWornCopies(Code,Worn,ActiveSlots)+1", full_removal)
        self.assertIn("FullOwnedCopies(Code,Inventory,Required)>=Required", full_removal)
        self.assertIn("const int32 SalvageReward = InventorySalvageReward(Code);", salvage)
        self.assertIn("constexpr int32 InventorySalvageCap = 100000000;", self.hero_cpp)
        self.assertIn("return 1 + ((Code / 1000) % 10) * 2 + (Code % 1000) / 5;", self.hero_cpp)
        self.assertIn("constexpr int32 MaxSalvage = InventorySalvageCap;", salvage)
        cap_guard = "if (SalvageReward <= 0 || SalvageReward > MaxSalvage - Salvage) return false;"
        self.assertLess(salvage.index(cap_guard), salvage.index("Salvage = PreviousSalvage + SalvageReward;"))
        self.assertIn("InventoryItemCodes.Insert(Code,InventoryIndex);", salvage)
        self.assertIn("Salvage=PreviousSalvage;", salvage)
        self.assertNotIn("0, 9999", salvage)
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        self.assertIn("Save->Salvage = FMath::Clamp(Salvage, 0, 100000000);", save)
        self.assertIn("InventoryItemCodes.RemoveAt(InventoryIndex);", salvage)
        self.assertLess(salvage.index("MoonfallEquipmentLayout::CanRemoveFullCopy("), salvage.index("Salvage = PreviousSalvage + SalvageReward;"))
        self.assertLess(salvage.index("Salvage = PreviousSalvage + SalvageReward;"), salvage.index("InventoryItemCodes.RemoveAt(InventoryIndex);"))
        self.assertIn("Hero->Salvage", self.hud)
        self.assertIn("Delete / X: salvage", self.hud)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_inventory_mutation_preflight_rejects_invalid_state(self):
        salvage = self.hero_cpp.split("bool AMoonfallHeroPawn::SalvageInventoryItem(", 1)[1].split("\n}", 1)[0]
        self.assertLess(salvage.index("Salvage < 0 || Salvage > MaxSalvage || bWorldProgressSaveInProgress"),
                        salvage.index("InventoryItemCodes.RemoveAt("))
        equip = self.hero_cpp.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        self.assertLess(equip.index("Health > MaxHealth || bWorldProgressSaveInProgress"),
                        equip.index("const int32 Code ="))
        rings = self.hero_cpp.split("bool AMoonfallHeroPawn::CanEditEquippedRings()", 1)[1].split("\n}", 1)[0]
        self.assertIn("Health<=MaxHealth&&!bWorldProgressSaveInProgress", rings)

    def test_spell_loadout_and_cast_preflight(self):
        for method, mutation in (
            ("EquipSpellBookSelection", "LeftSpell = SpellBookSelection"),
            ("EquipRightHandFavorite", "ReadyRightHandWeapon()"),
            ("ReadyRightHandSpell", "RightSpell = School"),
            ("ReadyRightHandWeapon", "SwordBuffer.Clear()"),
        ):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            self.assertLess(body.index("bWorldProgressSaveInProgress"), body.index(mutation))
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        for guard in ("bWorldProgressSaveInProgress", "bCharacterProfessionsPageOpen"):
            self.assertLess(cast.index(guard), cast.index("Enemy->TakeSpellDamage("))
            self.assertLess(cast.index(guard), cast.index("Mana -= Costs[School] * Multiplier"))
        self.assertLess(cast.index("Mana > MaxMana"), cast.index("Mana -= Costs[School] * Multiplier"))
        self.assertLess(cast.index("if (Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld() || !Enemy->HasLiveEncounterParent()) return false;"),
                        cast.index("Enemy->TakeSpellDamage("))

    def test_inventory_equipping_validates_item_codes_and_recalculates_armor(self):
        self.assertIn("bool EquipInventoryItem(int32 InventoryIndex);", self.hero_h)
        for field in ("EquippedWeaponCode", "EquippedArmorCode", "EquippedAccessoryCode"):
            self.assertIn("int32 " + field + " = 0;", self.hero_h)
        equip = self.hero_cpp.split("bool AMoonfallHeroPawn::EquipInventoryItem(int32 InventoryIndex)", 1)[1]
        self.assertIn("InventoryItemCodes.IsValidIndex(InventoryIndex)", equip)
        self.assertIn("const int32 Code = InventoryItemCodes[InventoryIndex];", equip)
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,", equip)
        self.assertIn("MoonfallEquipmentLayout::EInventoryOperation::Equip", equip)
        self.assertIn("*EquippedTier = Tier;", equip)
        self.assertIn("*EquippedAffix = Affix;", equip)
        self.assertIn("*EquippedCode = Code;", equip)
        self.assertIn("MaxHealth = FMath::Max(1.f, MaxHealth + HealthDelta);", equip)
        self.assertIn("Health = FMath::Clamp(Health + HealthDelta, 1.f, MaxHealth);", equip)
        self.assertIn("OnHealthChanged(Health, MaxHealth);", equip)
        self.assertLess(equip.index("MoonfallEquipmentLayout::CanOperateFull("), equip.index("*EquippedTier = Tier;"))
        loot = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("InventoryItemCodes.Add(ItemCode);", loot)
        self.assertIn("InventoryItemCodes.Add(ItemCode);", loot)
        self.assertNotIn("EquipInventoryItem(", loot)
        self.assertNotIn("*EquippedCode = ItemCode;", loot)

    def test_armor_health_changes_use_validated_previous_equipment(self):
        equip = self.hero_cpp.split("bool AMoonfallHeroPawn::EquipInventoryItem(int32 InventoryIndex)", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("const int32 PreviousTier = PreviousTierOverride >= 0", equip)
        self.assertIn("FMath::Clamp(PreviousTierOverride, 0, 25) : GetValidatedEquippedTier(SlotIndex);", equip)
        self.assertNotIn("const int32 PreviousTier = *EquippedTier;", equip)
        self.assertLess(equip.index("const int32 PreviousTier = PreviousTierOverride >= 0"),
                        equip.index("*EquippedCode = Code;"))
        self.assertIn("const float HealthDelta = MoonfallAttributes::ArmorHealthDelta(PreviousTier,Tier);", equip)
        self.assertIn("MaxHealth = FMath::Max(1.f, MaxHealth + HealthDelta);", equip)

    def test_scripted_rewards_use_validated_equip_and_health_delta(self):
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split(
            "bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[0]
        self.assertIn("InventoryItemCodes.Add(ItemCode);", award)
        self.assertNotIn("EquipInventoryItem(", award)
        self.assertNotIn("MaxHealth +=", award)
        self.assertNotIn("int32* Slot =", award)

    def test_scripted_loot_has_no_obsolete_auto_equip_tier_or_mutations(self):
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split(
            "bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[0]
        self.assertIn("InventoryItemCodes.Add(ItemCode);", award)
        self.assertNotIn("const int32 NewTier = LastLootTier;", award)
        self.assertNotIn("EquipInventoryItem(", award)
        self.assertNotIn("*EquippedCode =", award)
        self.assertNotIn("MaxHealth +=", award)

    def test_scripted_rewards_cannot_exceed_persisted_inventory_capacity(self):
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split(
            "bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[0]
        self.assertIn("if (InventoryItemCodes.Num() >= 10000) return;", award)
        self.assertIn("if (!HasBagRoom()) return;", award)
        self.assertLess(award.index("if (!HasBagRoom()) return;"),award.index("RollEquipmentCode(bEliteEnemy, bBossEnemy)"))
        self.assertIn("if (!ValidMoonfallItemCode(ItemCode)) return;", award)
        self.assertLess(award.index("if (InventoryItemCodes.Num() >= 10000) return;"),
                        award.index("RollEquipmentCode(bEliteEnemy, bBossEnemy)"))
        self.assertLess(award.index("if (!ValidMoonfallItemCode(ItemCode)) return;"),
                        award.index("InventoryItemCodes.Add(ItemCode);"))
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        self.assertIn("InventoryItemCodes.Num() > 10000", save)

    def test_faction_and_resident_records_reject_lossy_save_round_trips(self):
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("for (const auto& Entry : FactionReputation)", save)
        self.assertIn("Entry.Value < -100 || Entry.Value > 100", save)
        self.assertIn("for (const auto& Entry : ResidentBonds)", save)
        self.assertIn("if (!IsNamedMoonfallResident(Entry.Key) || Entry.Value < -100 || Entry.Value > 100) return false;", save)
        self.assertIn("if (!IsNamedMoonfallResident(Entry.Key) || Entry.Value < -100 || Entry.Value > 100)", load)
        self.assertIn("Save->FactionReputation", load)
        self.assertIn("Save->ResidentBonds", load)
        self.assertIn("bPersistentSaveWritesBlocked = true;", load)
        self.assertIn("invalid faction reputation", load)
        self.assertIn("invalid resident bond", load)
        self.assertLess(load.index("invalid faction reputation"),
                        load.index("bWorldProgressLoadInProgress = true;"))
        self.assertLess(load.index("invalid resident bond"),
                        load.index("bWorldProgressLoadInProgress = true;"))

    def test_resident_quest_state_save_and_load_reject_lossy_records(self):
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("for (const auto& Entry : ResidentQuestStates)", save)
        self.assertIn("!IsNamedMoonfallResident(Entry.Key) || (Entry.Value != 1 && Entry.Value != 2)", save)
        self.assertLess(save.index("for (const auto& Entry : ResidentQuestStates)"),
                        save.index("UGameplayStatics::SaveGameToSlot("))
        self.assertIn("if (Save->Version >= 6) {", load)
        self.assertIn("for (const auto& Entry : Save->ResidentQuestStates)", load)
        guard = load.split("// Protect all saved quest entries", 1)[1].split(
            "// Do not silently discard malformed saved gear", 1)[0]
        self.assertIn("!IsNamedMoonfallResident(Entry.Key) || (Entry.Value != 1 && Entry.Value != 2)", guard)
        self.assertIn("bPersistentSaveWritesBlocked = true;", guard)
        self.assertIn("return false;", guard)
        self.assertLess(load.index("// Protect all saved quest entries"),
                        load.index("bWorldProgressLoadInProgress = true;"))

    def test_autosave_failure_retries_are_bounded(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1]
        autosave = tick.split("// Keep one save slot forever;", 1)[1].split("// Give players unlimited time", 1)[0]
        self.assertLess(autosave.index("!FMath::IsFinite(SecondsSinceLastWorldSave)"), autosave.index("SecondsSinceLastWorldSave += SafeTimerDelta;"))
        self.assertLess(autosave.index("FMath::Clamp(SecondsSinceLastWorldSave, 0.f, CharacterAutosaveIntervalSeconds)"), autosave.index("if (SecondsSinceLastWorldSave >= CharacterAutosaveIntervalSeconds"))
        for guard in ("bWorldProgressInitialized", "!bWorldProgressLoadInProgress", "!bPersistentSaveWritesBlocked", "FMath::IsFinite(GetWorld()->GetTimeSeconds())", "SaveNow >= NextSafeCheckpointAt"):
            self.assertLess(autosave.index(guard), autosave.index("if (SaveWorldProgress())"))
        self.assertLess(autosave.index("!FMath::IsFinite(NextSafeCheckpointAt)"), autosave.index("SaveNow >= NextSafeCheckpointAt"))
        self.assertIn("if (SaveWorldProgress()) SecondsSinceLastWorldSave = 0.f;", autosave)
        self.assertIn("else NextSafeCheckpointAt = SaveNow + CharacterAutosaveRetrySeconds;", autosave)
        self.assertEqual(autosave.count("SaveWorldProgress()"), 1)

    def test_character_save_exit_requires_durable_success(self):
        save = self.hero_cpp.split("void AMoonfallHeroPawn::RequestCharacterSave(){", 1)[1].split("void AMoonfallHeroPawn::RequestCharacterSaveExit(){", 1)[0]
        quit_action = self.hero_cpp.split("void AMoonfallHeroPawn::RequestCharacterSaveExit(){", 1)[1].split("void AMoonfallHeroPawn::ExportBugReport()", 1)[0]
        for section in (save, quit_action):
            for guard in ("!bOptionsOpen", "bCelestialWaitOpen", "!IsLocallyControlled()", "GetNetMode()!=NM_Standalone", "bRespawnInProgress"):
                self.assertLess(section.index(guard), section.index("SaveWorldProgress()"))
        self.assertIn('if(!SaveWorldProgress()){CharacterSaveStatus=TEXT("Save failed - exit cancelled");return;}', quit_action)
        self.assertLess(quit_action.index("if(!IsCharacterExitArmed())"), quit_action.index("if(!SaveWorldProgress())"))
        arm = quit_action.split("if(!IsCharacterExitArmed()){",1)[1].split("}",1)[0]
        self.assertIn("CharacterExitArmedAt=Now;", arm)
        self.assertIn("return;", arm)
        self.assertNotIn("QuitGame", arm)
        self.assertIn("Now-CharacterExitArmedAt<=30.0", self.hero_cpp)
        self.assertIn("if(bOptionsOpen){if(!bCelestialWaitOpen)RequestCharacterSave();return;}", self.hero_cpp)
        self.assertIn("if(bOptionsOpen){if(!bCelestialWaitOpen)RequestCharacterSaveExit();return;}", self.hero_cpp)
        self.assertIn('TEXT("CONFIRM EXIT")', self.hud)
        self.assertIn('TEXT("SAVE [F5/X]")', self.hud)
        self.assertLess(quit_action.index("if(!SaveWorldProgress())"), quit_action.index("UKismetSystemLibrary::QuitGame("))
        writer = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        self.assertLess(writer.index("UGameplayStatics::SaveGameToSlot("), writer.index("if(bSaved)SecondsSinceLastWorldSave=0.f;"))
        self.assertIn("return bSaved;", writer)

    def test_saved_character_name_connects_ui_and_dialogue(self):
        getter = self.hero_cpp.split("FString AMoonfallHeroPawn::GetSavedCharacterName(bool bFullName) const{",1)[1].split("bool AMoonfallHeroPawn::ValidCustomPlayerIdentity",1)[0]
        for guard in ("!UsesCustomPlayerSaveSlot()", "!bRaceChosen", "CustomPlayerGivenName.IsEmpty()", "!ValidCustomPlayerIdentity"):
            self.assertIn(guard,getter)
        self.assertIn('CustomPlayerGivenName+TEXT(" ")+CustomPlayerSurname',getter)
        self.assertNotIn("SaveWorldProgress",getter)
        self.assertIn("GetSavedCharacterName(true)",self.hud)
        self.assertIn("GetSavedCharacterName(false)",self.hero_cpp)
        phrase=self.hero_cpp.split("void AMoonfallHeroPawn::HandleResidentPhrase(",1)[1].split("void AMoonfallHeroPawn::CloseResidentContext()",1)[0]
        self.assertLess(phrase.index("if(IsPlayerNameQuestion(Words))"),phrase.index("const auto Requested=Topic(Words)"))
        self.assertIn("The player character's in-world name is %s.",phrase)
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text(encoding="utf-8")
        self.assertIn("GetSavedCharacterName(false)",npc)
        self.assertIn('Disposition!=TEXT("Hostile")&&Disposition!=TEXT("Wary")&&Bond>=15',npc)
        policy=(ROOT/"MoonfallVoiceDialoguePolicy.h").read_text(encoding="utf-8")
        self.assertIn('S=="what is my name"',policy)

    def test_integrated_profile_journey_civic_save_is_one_transaction(self):
        writer = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        loader = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[0]
        durable = "UGameplayStatics::SaveGameToSlot(Save, MoonfallWorldSlot(), 0)"
        self.assertEqual(writer.count(durable), 1)
        for field in ("Save->CustomAppearanceDraft=CustomAppearanceDraft;", "MoonfallJourneySave::Encode(JourneyProgress,JourneyWords)", "CivicMode->CaptureCivicGrowth(Save->CivicGrowthRecords"):
            self.assertLess(writer.index(field), writer.index(durable))
        for marker in ("if(bSaved)SecondsSinceLastWorldSave=0.f;", "if(bSaved&&IsValid(CivicMode))CivicMode->MarkCivicGrowthInitialized();"):
            self.assertLess(writer.index(durable), writer.index(marker))
        mutation = loader.index("bWorldProgressLoadInProgress = true;")
        for check in ("MoonfallJourneySave::Decode(", "MoonfallJourneySave::ReconcileLifetime(", "MoonfallJourneySave::ReconcileShrines(", "ValidCustomPlayerIdentity(Save->CustomPlayerGivenName", "ValidCivicRecordVersion("):
            self.assertLess(loader.index(check), mutation)
        for publish in ("JourneyProgress=LoadedJourney;", "CustomPlayerGivenName=Save->CustomPlayerGivenName;", "CivicMode->RestoreCivicGrowth("):
            self.assertLess(mutation, loader.index(publish))
        respawn = self.hero_cpp.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (bWorldProgressInitialized || !LoadWorldProgress())", respawn)
        self.assertNotIn("JourneyProgress=", respawn)

    def test_world_load_refuses_reentry_and_invalid_context(self):
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[0]
        for guard in ("bEquipmentCraftInProgress", "bWorldProgressLoadInProgress", "bEquipBestInProgress", "!GetWorld()", "IsActorBeingDestroyed()", "!FMath::IsFinite(GetWorld()->GetTimeSeconds())", "GetActorRotation().ContainsNaN()"):
            self.assertLess(load.index(guard), load.index("UGameplayStatics::DoesSaveGameExist("))
        self.assertLess(load.index("bWorldProgressLoadInProgress = true;"), load.index("TeleportTo(SavedCheckpoint"))
        self.assertLess(load.index("OnHealthChanged(Health, MaxHealth);"), load.rindex("bWorldProgressLoadInProgress = false;"))

    def test_load_preflights_worn_item_ownership_before_mutating_progress(self):
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("const int32 SavedWornCodes[3] = {", load)
        self.assertIn("Save->EquippedWeaponCode, Save->EquippedArmorCode, Save->EquippedAccessoryCode", load)
        self.assertIn("TryRestoreFlexibleFullLoadout(", load)
        self.assertIn("SavedWornCodes,UE_ARRAY_COUNT(SavedWornCodes)", load)
        self.assertIn("Save->EquippedSlotCodes.GetData(),Save->EquippedSlotCodes.Num()", load)
        self.assertIn("Save->Version,Save->InventoryItemCodes,CheckedSavedWorn", load)
        self.assertLess(load.index("TryRestoreFlexibleFullLoadout("), load.index("bWorldProgressLoadInProgress = true;"))
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        mirror = policy.split("bool TryRestoreMirroredLoadout(", 1)[1].split("// Exact set-aware", 1)[0]
        self.assertIn("Candidate[Slot]!=Mirrors[Slot]", mirror)
        self.assertIn("Candidate[Slot]!=0", mirror)
        self.assertLess(mirror.index("Candidate[Slot]!=0"), mirror.index("Out=Candidate;"))
        self.assertIn("IsFullLoadoutOwned(CheckedSavedWorn,MoonfallEquipmentLayout::ActiveSlotCount,Save->InventoryItemCodes)", load)
        guard = load.split("const int32 SavedWornCodes[3]", 1)[1].split(
            "// Validate the V7 discovered-shrine ledger", 1)[0]
        self.assertIn("bPersistentSaveWritesBlocked = true;", guard)
        self.assertIn("return false;", guard)
        self.assertLess(load.index("const int32 SavedWornCodes[3]"),
                        load.index("bWorldProgressLoadInProgress = true;"))
        self.assertLess(load.index("const int32 SavedWornCodes[3]"),
                        load.index("RestoreGear(Save->EquippedWeaponCode"))
        extra_restore = "ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount]=CheckedSavedWorn[Slot];"
        self.assertIn(extra_restore, load)
        self.assertLess(load.index("bWorldProgressLoadInProgress = true;"), load.index(extra_restore))

    def test_checkpoint_recovery_checks_full_equipment_ownership(self):
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1]
        for slot in (0, 1, 2):
            self.assertIn(f"MoonfallGearAdvisor::Valid(DefeatedEquipmentSelection[{slot}], {slot})", load)
        recovery = load.split("FFullLoadout RecoveryWorn{}", 1)[1].split("RefreshEquipmentTier();", 1)[0]
        self.assertIn("Slot<MoonfallEquipmentLayout::ActiveSlotCount", recovery)
        self.assertIn("&&MoonfallEquipmentLayout::IsRingSlot(Slot))continue;", recovery)
        self.assertLess(recovery.index("IsFullLoadoutOwned(Candidate,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes)"),
                        recovery.index("ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount]=Code;"))

    def test_save_rejects_unowned_or_wrong_slot_equipped_codes(self):
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        self.assertIn("MoonfallEquipmentLayout::FFullLoadout WornCodes{};", save)
        self.assertIn("WornCodes[Slot]=GetRawEquipmentSlotCode(Slot);", save)
        self.assertIn("TryRestoreFlexibleFullLoadout(", save)
        self.assertIn("WornCodes.data(),SaveSlotCount,EquipmentSaveVersion,InventoryItemCodes,CheckedWorn", save)
        self.assertIn("for(int32 Slot=0;Slot<SaveSlotCount;++Slot)", save)
        self.assertIn("Save->Version=EquipmentSaveVersion;", save)
        self.assertIn("static_assert(EquipmentSaveVersion==17", save)
        self.assertIn("Save->EquippedSlotCodes[Slot]=CheckedWorn[Slot];", save)
        self.assertIn("IsFullLoadoutOwned(WornCodes,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes)", save)
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        restore = policy.split("bool TryRestoreLoadout(", 1)[1].split("// Exact set-aware", 1)[0]
        self.assertIn("Count!=(Expanded?SlotCount:LegacySlotCount)", restore)
        self.assertIn("!Valid(Code,Slot)||!IsOwned(Code)", restore)
        self.assertLess(restore.index("!Valid(Code,Slot)||!IsOwned(Code)"), restore.index("Out=Candidate;"))
        self.assertLess(save.index("MoonfallEquipmentLayout::FFullLoadout WornCodes{};"), save.index("UGameplayStatics::SaveGameToSlot("))

    def test_malformed_inventory_saves_are_preserved_not_silently_truncated(self):
        hero = self.hero_cpp
        save = hero.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        load = hero.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("for (const int32 Code : InventoryItemCodes)", save)
        self.assertIn("if (!ValidMoonfallItemCode(Code)) return false;", save)
        self.assertIn("for (const int32 Code : Save->InventoryItemCodes)", load)
        self.assertIn("if (!ValidSavedItem(Code)) {", load)
        self.assertIn("MoonfallEquipmentLayout::ValidSavedInventoryItem(", load)
        self.assertIn("Code,Save->Version,MoonfallEquipmentLayout::ActiveSlotCount", load)
        self.assertIn("Code != 0 && Code != -1 && !ValidSavedItem(Code)", load)
        self.assertIn("!ValidSavedItem(Record.ItemCode)", load)
        self.assertLess(load.index("const auto ValidSavedItem="),
                        load.index("for (const int32 Code : Save->InventoryItemCodes)"))
        guard = load.split("for (const int32 Code : Save->InventoryItemCodes)", 1)[1].split(
            "// Validate the V7 discovered-shrine ledger", 1)[0]
        self.assertIn("bPersistentSaveWritesBlocked = true;", guard)
        self.assertIn("return false;", guard)
        self.assertLess(load.index("for (const int32 Code : Save->InventoryItemCodes)"),
                        load.index("bWorldProgressLoadInProgress = true;"))

    def test_equipment_preview_and_batch_share_owned_loadout_snapshot(self):
        snapshot = self.hero_cpp.split("MoonfallEquipmentLayout::FLoadout ReadOwnedEquipmentLoadout(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetEquipmentSlotCode", 1)[0]
        self.assertIn("MoonfallEquipmentLayout::FLoadout Equipped{};", snapshot)
        self.assertIn("Slot < MoonfallEquipmentLayout::ActiveSlotCount", snapshot)
        self.assertIn("Slot < MoonfallEquipmentLayout::SlotCount", snapshot)
        self.assertIn("Equipped[Slot] = Hero.GetEquipmentSlotCode(Slot);", snapshot)
        self.assertIn("return Equipped;", snapshot)
        # Pickup feedback is a fourth legitimate consumer of the same validated
        # owned loadout. Check each caller, not merely the aggregate count.
        callers = (
            ("bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl(",
             "bool AMoonfallHeroPawn::RegisterPersistentEquipmentDrops("),
            ("int32 AMoonfallHeroPawn::GetEquipmentUpgradeScore(",
             "int32 AMoonfallHeroPawn::GetRecommendedEquipmentIndex("),
            ("int32 AMoonfallHeroPawn::GetRecommendedEquipmentIndex(",
             "int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades("),
            ("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades(",
             "void AMoonfallHeroPawn::"),
        )
        for start, end in callers:
            with self.subTest(caller=start):
                section = self.hero_cpp.split(start, 1)[1].split(end, 1)[0]
                self.assertEqual(section.count("ReadOwnedEquipmentLoadout(*this)"), 1)
        self.assertEqual(self.hero_cpp.count("ReadOwnedEquipmentLoadout(*this)"), len(callers))
        pickup = self.hero_cpp.split(callers[0][0], 1)[1].split(callers[0][1], 1)[0]
        self.assertIn("GetValidatedEquipmentCodes(Validated)", pickup)
        self.assertIn("FullOwnedCopies(ItemCode,InventoryItemCodes)", pickup)
        self.assertIn("FullCandidateImprovement(ItemCode,Worn,", pickup)
        self.assertIn("CandidateImprovement(ItemCode,", pickup)
        self.assertLess(pickup.index("LastCollectedEquipmentGain=0;"),
                        pickup.index("ReadOwnedEquipmentLoadout(*this)"))
        getter = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetEquipmentSlotCode(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetItemPower(", 1)[0]
        self.assertIn("GetValidatedEquippedTier(Slot) > 0 ? Code : 0", getter)
        self.assertIn("ValidEquippedTier(CachedValidatedEquipmentCodes[Slot],Slot)", getter)
        self.assertNotIn("InventoryItemCodes.Add(", snapshot)
        self.assertNotIn("EquipInventoryItem(", snapshot)

    def test_equip_best_ignores_unowned_equipped_gear(self):
        auto = self.hero_cpp.split("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("ReadOwnedEquipmentLoadout(*this)", auto)
        self.assertIn("Planner.Finish()", auto)
        self.assertIn("InventoryItemCodes[Index] != Plan.Codes[Slot]", auto)
        self.assertIn("EquipInventoryItem(Index)", auto)

    def test_loot_upgrade_preview_uses_validated_equipment_tiers(self):
        hero = self.hero_cpp
        roll = hero.split("int32 AMoonfallHeroPawn::RollEquipmentCode(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[0]
        pickup = hero.split("bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[1].split(
            "void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(", 1)[0]
        craft = hero.split("bool AMoonfallHeroPawn::UpgradeInventoryItem(", 1)[1].split(
            "bool AMoonfallHeroPawn::ReforgeInventoryItemAffix(", 1)[0]
        self.assertIn("GetLootComparisonTier(LastLootSlot)", roll)
        self.assertIn("GetLootComparisonTier(SlotIndex)", pickup)
        comparison = hero.split("int32 AMoonfallHeroPawn::GetLootComparisonTier(", 1)[1].split(
            "void AMoonfallHeroPawn::RefreshEquipmentTier()", 1)[0]
        self.assertIn("GetValidatedEquippedTier(Slot)", comparison)
        self.assertIn("GetValidatedEquipmentCodes(Codes)", comparison)
        self.assertIn("FullLootComparisonTier(Worn,Slot,MoonfallEquipmentLayout::ActiveSlotCount)", comparison)
        self.assertIn("GetValidatedEquippedTier(Slot)", craft)
        self.assertIn("const int32 PreviousEquippedTier = GetValidatedEquippedTier(Slot);", craft)
        self.assertIn("LastLootUpgrade = (Tier + 1) - PreviousEquippedTier;", craft)
        self.assertLess(craft.index("const int32 PreviousEquippedTier ="),
                        craft.index("InventoryItemCodes[InventoryIndex] = NewCode;"))
        self.assertLess(craft.index("const int32 PreviousEquippedTier ="),
                        craft.index("EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot)"))
        self.assertNotIn("LastLootUpgrade = (Tier + 1) - GetValidatedEquippedTier(Slot);", craft)
        for section in (roll, pickup, craft):
            self.assertNotIn("LastLootUpgrade = Tier - WeaponTier", section)

    def test_gear_hud_and_blueprint_tiers_reject_unowned_items(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        getter = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetValidatedEquippedTier(int32 Slot) const", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetSetPieceCount(", 1)[0]
        self.assertIn("int32 GetValidatedEquippedTier(int32 Slot) const;", self.hero_h)
        self.assertIn("Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount", getter)
        self.assertIn("ValidEquippedTier(CachedValidatedEquipmentCodes[Slot],Slot)", getter)
        self.assertIn("GetValidatedEquippedTier(0)", hud)
        self.assertIn("GetValidatedEquippedTier(1)", hud)
        self.assertIn("GetValidatedEquippedTier(2)", hud)
        gear_summary = hud.split('TEXT("Gear W:%d A:%d C:%d', 1)[1].split("FLinearColor(", 1)[0]
        self.assertNotIn("Hero->WeaponTier", gear_summary)
        self.assertNotIn("Hero->ArmorTier", gear_summary)
        self.assertNotIn("Hero->AccessoryTier", gear_summary)

    def test_loot_hud_supports_all_six_rarities_and_uncapped_bag(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        names = hud.split("const TCHAR* RarityNames[] =", 1)[1].split(";", 1)[0]
        for rarity in ("COMMON", "UNCOMMON", "RARE", "EPIC", "EMERALD", "LEGENDARY"):
            self.assertIn(f'TEXT("{rarity}")', names)
        self.assertEqual(names.count('TEXT("'), 6)
        latest = hud.split("const int32 LatestGearCode=", 1)[1].split('if (!bCompactScreen) HudText(TEXT("ESC', 1)[0]
        self.assertIn("MoonfallEquipmentLayout::EncodeFullItem(", latest)
        self.assertIn("Hero->LastLootSlot,Hero->LastLootAffix,Hero->LastLootRarity,Hero->LastLootTier", latest)
        self.assertIn("MoonfallEquipmentLayout::DecodeFullItem(LatestGearCode)", latest)
        self.assertIn("LatestGear.IsValid()", latest)
        self.assertIn("LatestGear.Slot<MoonfallEquipmentLayout::ActiveSlotCount", latest)
        self.assertLess(latest.index("LatestGear.IsValid()"), latest.index("RarityNames[LatestGear.Rarity]"))
        self.assertLess(latest.index("Collected.IsValid()"), latest.index("RarityNames[Collected.Rarity]"))
        self.assertIn("Bag %d", hud)
        self.assertNotIn("Bag %d/30", hud)

    def test_combat_hud_rejects_unowned_and_malformed_equipment(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        preview = hud.split("// Match the combat decoder:", 1)[1].split(
            'DrawText(FString::Printf(TEXT("Equipped: +%.1f%% spell damage', 1)[0]
        self.assertIn("WornCodes.IsValidIndex(ExpectedSlot)", preview)
        self.assertIn("WornCodes[ExpectedSlot]", preview)
        self.assertIn("MoonfallEquipmentLayout::DecodeFullItem(Code)", preview)
        self.assertIn("!Decoded.IsValid()", preview)
        self.assertIn("MoonfallEquipmentLayout::CanWearFullItem(", preview)
        for slot in (0, 2):
            self.assertIn(f"ReadOwnedGear({slot},", preview)
        self.assertIn("Hero->GetEquipmentArmorMitigation()", preview)
        self.assertNotIn("InventoryItemCodes.Contains", preview)
        self.assertNotIn("Code / 100000", preview)
        self.assertIn("Hero->GetValidatedEquipmentCodes(CachedValidatedEquipmentCodes)", hud)
        for unsafe in ("Hero->WeaponTier", "Hero->ArmorTier", "Hero->AccessoryTier",
                       "Hero->WeaponAffix", "Hero->ArmorAffix", "Hero->AccessoryAffix"):
            self.assertNotIn(unsafe, preview)
        # Canonical decoder must still reject malformed and noncanonical codes.
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        encoder = policy.split("constexpr int EncodeFullItem(", 1)[1].split(
            "constexpr FDecodedItem DecodeFullItem(", 1)[0]
        decoder = policy.split("constexpr FDecodedItem DecodeFullItem(", 1)[1].split(
            "constexpr bool ValidFullItem(", 1)[0]
        self.assertIn("(Rarity==0&&Trait!=0)", encoder)
        self.assertIn("EncodeFullItem(Slot,Trait,Rarity,Tier)!=Code", decoder)

    def test_random_item_affixes_apply_bounded_slot_specific_bonuses(self):
        for field in ("LastLootAffix", "WeaponAffix", "ArmorAffix", "AccessoryAffix"):
            self.assertIn("int32 " + field + " = 0;", self.hero_h)
        loot = self.hero_cpp.split("int32 AMoonfallHeroPawn::RollEquipmentCode(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[0]
        self.assertIn("LastLootAffix = LastLootRarity == 0 ? 0", loot)
        self.assertIn("FMath::RandRange(1, 3)", loot)
        self.assertIn("MoonfallEquipmentLayout::EncodeFullItem(LastLootSlot,LastLootAffix,LastLootRarity,NewTier)", loot)
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split(
            "bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[0]
        self.assertNotIn("EquipInventoryItem(", award)
        for unsafe in ("*EquippedAffix = LastLootAffix;", "MaxHealth += 2.f", "*EquippedCode = ItemCode;"):
            self.assertNotIn(unsafe, award)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("MoonfallAttributes::WeaponForceSpellBonus(ValidEquippedTraitRarity(OwnedWeaponCode, 0, 1) > 0.f)", cast)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("const float ArmorMitigation=GetEquipmentArmorMitigation();", damage)
        armor = self.hero_cpp.split("float AMoonfallHeroPawn::GetEquipmentArmorMitigation(bool bIncludeShield) const", 1)[1].split("void AMoonfallHeroPawn::ApplyMoonfallDamage", 1)[0]
        self.assertIn("FMath::Min(MoonfallAttributes::EquipmentArmorCeiling", armor)
        self.assertIn("ValidEquippedTraitRarity(OwnedArmorCode, 1, 2) > 0.f,", armor)
        armor_policy = (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8").split("constexpr float EquipmentMitigation(",1)[1].split("\n }",1)[0]
        self.assertIn("(Ward?0.06f:0.f)", armor_policy)
        self.assertIn("MoonfallAttributes::AccessoryFocusManaBonus(ValidEquippedTraitRarity(OwnedAccessoryCode, 2, 3) > 0.f)", self.hero_cpp)
        self.assertIn("InventoryItemCodes.Add(ItemCode);", self.hero_cpp)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_randomized_loot_rarity_is_bounded_with_boss_guarantees(self):
        loot = self.hero_cpp.split("int32 AMoonfallHeroPawn::RollEquipmentCode(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[0]
        self.assertIn("const int32 LootRoll = FMath::RandRange(0, 9999);", loot)
        self.assertIn("LastLootSlot = MoonfallEquipmentLayout::FullLootCategorySlot(", loot)
        self.assertIn("MoonfallAttributes::LootRarityPrecise(Level,bEliteEnemy,bBossEnemy,LootRoll,", loot)
        self.assertIn("GetNativeRingBonuses().LuckBps", loot)
        ring_policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        for stat in ("Crit", "Haste", "Versatility", "Mastery"):
            self.assertIn(f"RingEffectiveBps(Out.{stat}Bps,Ring{stat}SoftBps)", ring_policy)
        self.assertIn("GearSpeedBps(Feet.Tier,Feet.Rarity)", self.hero_cpp)
        self.assertIn("GearLeechBps(Wrists.Tier,Wrists.Rarity,Hands.Tier,Hands.Rarity)", self.hero_cpp)
        self.assertIn("GearSpeedBps(SelectedTier,SelectedRarity)", self.hud)
        self.assertIn("LeechFor(SelectedTier,SelectedRarity)-LeechFor(EquippedTier,EquippedRarity)", self.hud)
        self.assertIn("L>=60&&R<BossLegendaryChance(L)+Luck?5", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))
        self.assertIn("L>=30&&R<BossEpicOrBetterChance(L)+Luck?4", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))
        self.assertIn("R<3+Bias/3?3", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))
        self.assertIn("R<18+Bias?2", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))
        self.assertIn("R<53+Bias?1:0", (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8"))
        self.assertIn("MoonfallAttributes::LootTier(Level,bEliteEnemy,bBossEnemy)", loot)
        self.assertIn("InventoryItemCodes.Add(ItemCode);", self.hero_cpp)
        self.assertIn("MoonfallEquipmentLayout::EncodeFullItem(LastLootSlot,LastLootAffix,LastLootRarity,NewTier)", loot)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_equipment_stats_affect_combat(self):
        for name in ("WeaponTier", "ArmorTier", "AccessoryTier"):
            self.assertIn(name, self.hero_h)
            self.assertIn(name, self.hero_cpp)
        self.assertIn("InventoryItemCodes.Add(ItemCode);", self.hero_cpp)

    def test_damage_hud_uses_current_max_health(self):
        start = self.hero_cpp.index("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount) {")
        end = self.hero_cpp.index("void AMoonfallHeroPawn::", start + 5)
        damage_code = self.hero_cpp[start:end]
        self.assertIn("OnHealthChanged(Health, MaxHealth)", damage_code)
        self.assertNotIn("OnHealthChanged(Health, 100.f)", damage_code)

    def test_opening_menus_releases_held_sprint(self):
        inventory = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleInventory()", 1)[1].split(
            "void AMoonfallHeroPawn::EquipSelectedInventoryItem()", 1)[0]
        self.assertIn("if (!bInventoryOpen) {\n  StopJumping();\n  if (GetCharacterMovement()) GetCharacterMovement()->StopMovementImmediately();\n  EndSprint();\n  EndGuard();", inventory)
        options = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split(
            "void AMoonfallHeroPawn::OptionsUp()", 1)[0]
        self.assertIn("if (!bOptionsOpen) {\n  StopJumping();\n  if (GetCharacterMovement()) GetCharacterMovement()->StopMovementImmediately();\n  EndSprint();\n  EndGuard();", options)

    def test_options_cannot_reopen_while_hero_is_defeated(self):
        options = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split(
            "void AMoonfallHeroPawn::OptionsUp()", 1)[0]
        self.assertIn("if (Health <= 0.f || !FMath::IsFinite(Health)) return;", options)
        self.assertLess(options.index("if (Health <= 0.f || !FMath::IsFinite(Health)) return;"),
                        options.index("if (bInventoryOpen)"))
        self.assertLess(options.index("if (Health <= 0.f || !FMath::IsFinite(Health)) return;"),
                        options.index("bOptionsOpen = !bOptionsOpen;"))
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("bInventoryOpen = false;", damage)
        self.assertIn("bOptionsOpen = false;", damage)

    def test_batch_menus_keep_enemy_windups_and_followups_live(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        guard = tick.split("// The hostile world stays live while any player menu is open:", 1)[1].split(
            "// A corrupt nonfinite windup", 1)[0]
        for menu in ("bOptionsOpen", "bInventoryOpen", "bAtlasOpen",
                     "bCharacterStatsOpen", "bResidentContextOpen", "bTalentWebOpen",
                     "FocusedResident.IsValid()"):
            self.assertNotIn("Hero->" + menu, guard)
        self.assertIn("!Hero->IsPlayerControlled()", guard)
        self.assertIn("Hero->Health <= 0.f", guard)
        for action in ("CancelDivineSignature();", "WindupEndsAt = -1.f;",
                       "BossWarningEndTime = -1.f;", "bComboSecondHitPending = false;",
                       "bComboSecondHitActive = false;",
                       "LockedAttackDirection = FVector::ZeroVector;"):
            self.assertIn(action, guard)
        self.assertIn("NextAttackAt = FMath::Max(", guard)
        self.assertIn("Now + 0.35f", guard)
        self.assertLess(guard.index("Hero->Health <= 0.f"), guard.index("return;"))
        self.assertLess(tick.index("// The hostile world stays live while any player menu is open:"),
                        tick.index("if (WindupEndsAt > 0.f && Now >= WindupEndsAt)"))
        self.assertEqual(tick.count("AMoonfallHeroPawn* Hero = CachedHero.Get();"), 1)
        self.assertEqual(tick.count("Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));"), 2)
        self.assertLess(tick.index("if (!IsValid(Hero) || !Hero->IsPlayerControlled() || Hero->IsActorBeingDestroyed() || Hero->GetWorld()!=GetWorld())"),
                        tick.index("Hero->Health <= 0.f"))

    def test_batch_guard_validates_timers_before_stance(self):
        begin = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        for field in ("GuardNow", "DamageImmunityUntil", "GuardBrokenUntil", "NextParryAt"):
            self.assertIn(f"!FMath::IsFinite({field})", begin)
            self.assertLess(begin.index(f"!FMath::IsFinite({field})"), begin.index("EndSprint();"))
        end = self.hero_cpp.split("void AMoonfallHeroPawn::EndGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::BeginSprint()", 1)[0]
        self.assertIn("FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt", end)
        self.assertIn("GetWorld()->GetTimeSeconds() + 0.4f", end)

    def test_batch_perfect_parry_requires_finite_windows(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        parry = damage.split("const bool bPerfectParry =", 1)[1].split(
            "const float RequiredGuardCost =", 1)[0]
        self.assertIn("FMath::IsFinite(ParryWindowEndsAt)", parry)
        self.assertIn("FMath::IsFinite(NextParryAt)", parry)
        self.assertIn("Now <= ParryWindowEndsAt && Now <= NextParryAt", parry)

    def test_batch_enemy_posture_uses_finite_frame_delta(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.4f) : 0.f", tick)
        self.assertLess(tick.index("FMath::IsFinite(DeltaSeconds) ? FMath::Clamp("),
                        tick.index("OnPostureChanged(Posture, MaxPosture)"))

    def test_spell_visuals_skip_invalid_or_headless_render_work(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(", 1)[0]
        cue = cast.split("// Presentation is optional.", 1)[1]
        guard = "GetNetMode()!=NM_DedicatedServer && !ResolvedImpactPoint.ContainsNaN()"
        for call in ("TryPlayAuthoredSpellImpact(", "DrawDebugSphere(", "DrawDebugLine("):
            self.assertLess(cue.index(guard), cue.index(call))
            self.assertLess(cue.index("ResolvedImpactDamage > 0.f && !bReduceMotion"), cue.index(call))
        self.assertLess(cue.index("&& ContactFeedbackLive()"), cue.index("DrawDebugSphere("))
        live = cast.split("const auto ContactFeedbackLive=[&](){",1)[1].split("};",1)[0]
        for gate in ("IsValid(this)", "!IsActorBeingDestroyed()", "CastWorld.IsValid()", "GetWorld()==CastWorld.Get()", "CastFeedbackEpoch==SpellFXEpoch", "!GetWorld()->IsPaused()"):
            self.assertIn(gate,live)
        for committed in ("Mana -= Costs[School] * Multiplier;", "LastCastTime[Hand] = Time;",
                          "if (bDualCast) LastCastTime[1] = Time;"):
            self.assertLess(cast.index(committed), cast.index("TryPlayAuthoredSpellImpact("))
        self.assertLess(cast.index("ResolvedImpactOrigin = Origin;"), cast.index("TryPlayAuthoredSpellImpact("))
        primary, splash = cast.split("// Secondary damage is resolved only after a paid, confirmed primary hit.",1)
        self.assertEqual(primary.count("LineTraceSingleByChannel("), 1)
        self.assertIn("LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Params)", primary)
        self.assertEqual(splash.count("LineTraceSingleByChannel("), 1)
        self.assertLess(splash.index("if(AppliedCount>=SplashPolicy.Cap)break;"), splash.index("LineTraceSingleByChannel("))
        self.assertIn("LineTraceSingleByChannel(Block,SplashCenter,P,ECC_Visibility,Sight)", splash)
        self.assertIn("&&Block.GetActor()!=Extra)continue;", splash)
        self.assertLess(splash.index("&&Block.GetActor()!=Extra)continue;"), splash.index("Extra->TakeSpellDamage(Damage)"))
        fx = self.hero_cpp.split("bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        post_spawn = fx.split("UNiagaraComponent* FX=UNiagaraFunctionLibrary::SpawnSystemAtLocation(", 1)[1]
        for gate in ("!IsValid(this)", "IsActorBeingDestroyed()", "GetWorld()!=SpawnWorld", "!IsValid(SpawnWorld)", "SpawnWorld->IsPaused()", "FX->GetWorld()!=SpawnWorld", "bReduceMotion", "SpawnEpoch!=SpellFXEpoch"):
            self.assertLess(post_spawn.index(gate), post_spawn.index("ActiveSpellImpactFX.Add(Entry);"))
        self.assertLess(post_spawn.index("FX->DestroyComponent();"),
                        post_spawn.index("SpawnWorld->GetTimerManager().SetTimer("))

    def test_ai_batch_clamps_chase_and_dash_simulation_steps(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("if (!FMath::IsFinite(Now)) { ClearDivinePresentation(); return; }", tick)
        self.assertIn("const float SafeAIDelta = FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.1f) : 0.f;", tick)
        self.assertIn("FMath::Min(960.f * SafeAIDelta, Remaining)", tick)
        self.assertIn("FMath::IsFinite(ChaseSpeed) ? ChaseSpeed : 0.f", tick)
        self.assertIn("const float SafeChaseSpeed = FMath::Clamp(", tick)
        self.assertIn("ChaseSpeed : 0.f, 0.f, 2000.f);", tick)
        self.assertIn("const float ChaseStep = FMath::Min(Direction.Size(),", tick)
        self.assertIn("FMath::Min(2400.f,SafeChaseSpeed * ChaseMultiplier) * SafeAIDelta * Chill);", tick)
        self.assertIn("AddActorWorldOffset(ChaseDirection * ChaseStep, true, &Hit)", tick)
        self.assertLess(tick.index("const float SafeAIDelta"), tick.index("AddActorWorldOffset("))

    def test_ai_batch_invalid_spell_damage_cannot_consume_shatter(self):
        spell = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::BeginFinisherDefeat(", 1)[0]
        self.assertIn("!FMath::IsFinite(EffectiveDamage) || EffectiveDamage <= 0.f", spell)
        self.assertLess(spell.index("!FMath::IsFinite(EffectiveDamage)"),
                        spell.index("if (bShatterFinisher) bPostureFinisherAvailable = false;"))
        self.assertLess(spell.index("!FMath::IsFinite(EffectiveDamage)"),
                        spell.index("Health = FMath::Max(0.0f, Health -"))

    def test_ai_batch_guard_recovery_and_vitals_are_safe(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : GetWorld()->GetTimeSeconds()", tick)
        guard = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        self.assertIn("Health <= 0.f || !FMath::IsFinite(Health)", guard)
        self.assertLess(guard.index("!FMath::IsFinite(Health)"), guard.index("EndSprint();"))

    def test_enemy_spawn_scaling_rejects_invalid_blueprint_vitals(self):
        begin = self.enemy_cpp.split("void AMoonfallEnemy::BeginPlay()", 1)[1].split(
            "void AMoonfallEnemy::ApplyPostureDamage", 1)[0]
        self.assertIn("FMath::IsFinite(Health) && Health > 0.f ? Health : 1.f", begin)
        self.assertIn("FMath::IsFinite(AttackDamage) && AttackDamage > 0.f ? AttackDamage : 1.f", begin)
        self.assertIn("FMath::Clamp(BaseHealth, 1.f, 100000.f) * HPScale", begin)
        self.assertIn("FMath::Clamp(BaseDamage, 1.f, 10000.f) * DamageScale", begin)
        self.assertLess(begin.index("const float BaseHealth"), begin.index("MaxHealthAtSpawn ="))

    def test_distant_enemy_cancels_entire_attack_commitment(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        distant = tick.split("if (!bInCombatArea) {", 1)[1].split("// Complete the full two-second elite retreat", 1)[0]
        invalid = tick.split("if (!FMath::IsFinite(WindupEndsAt)) {", 1)[1].split("// Visual-only cue", 1)[0]
        for block in (distant, invalid):
            for reset in ("bCompanionAttackCommitted = false;", "LockedCompanionTarget.Reset();", "CommittedSwordAngle = -1;", "WindupEndsAt = -1.f;"):
                self.assertIn(reset, block)
        for reset in ("LockedAttackDirection = FVector::ZeroVector;", "AttackTellMarker->SetVisibility(false);", "BossWarningEndTime = -1.f;", "bComboSecondHitPending = false;", "bComboSecondHitActive = false;"):
            self.assertLess(distant.index(reset), distant.index("return;"))
        self.assertLess(distant.index("if (WindupEndsAt > 0.f || bComboSecondHitPending || bComboSecondHitActive)"), distant.index("NextAttackAt = FMath::Max("))
        self.assertIn("Now + 0.35f", distant)

    def test_enemy_combat_callbacks_cannot_reenter_resolution(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split("void AMoonfallEnemy::BeginFinisherDefeat", 1)[0]
        companion = self.enemy_cpp.split("bool AMoonfallEnemy::TryCompanionSupportStrike(float Amount)", 1)[1].split("void AMoonfallEnemy::TakeMeleeDamage", 1)[0]
        posture = self.enemy_cpp.split("void AMoonfallEnemy::ApplyPostureDamage(float Amount)", 1)[1].split("void AMoonfallEnemy::RegisterComboMilestone", 1)[0]
        self.assertLess(damage.index("if (bResolvingDamage)"), damage.index("TGuardValue<bool> DamageGuard(bResolvingDamage, true);"))
        self.assertLess(companion.index("if (bResolvingDamage)"), companion.index("TakeMeleeDamage(Amount);"))
        self.assertNotIn("TGuardValue<bool> DamageGuard", companion)
        self.assertNotIn("bResolvingDamage = true", companion)
        melee = self.enemy_cpp.split("void AMoonfallEnemy::TakeMeleeDamage(float Amount)", 1)[1].split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[0]
        self.assertIn("TakeSpellDamage(Amount);", melee)
        self.assertLess(companion.index("TakeMeleeDamage(Amount);"), companion.index("return Health<Before;"))
        self.assertLess(damage.index("TGuardValue<bool> DamageGuard"), damage.index("Health = FMath::Max(0.0f, Health -"))
        self.assertLess(posture.index("if (bResolvingPosture"), posture.index("TGuardValue<bool> PostureGuard"))
        self.assertLess(posture.index("TGuardValue<bool> PostureGuard"), posture.index("OnPostureChanged(Posture, MaxPosture);"))
        self.assertIn("bool bResolvingDamage = false;", self.enemy_h)
        self.assertIn("bool bResolvingPosture = false;", self.enemy_h)
        after_callback = posture.split("OnPostureChanged(Posture, MaxPosture);", 1)[1]
        self.assertLess(after_callback.index("IsActorBeingDestroyed()"), after_callback.index("PostureBrokenUntil = Now + VulnerabilitySeconds;"))
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertLess(tick.index("if (!FMath::IsFinite(Health) || IsActorBeingDestroyed())"), tick.index("AMoonfallHeroPawn* Hero = CachedHero.Get();"))

    def test_enemy_posture_break_rejects_invalid_cooldown_timers(self):
        posture = self.enemy_cpp.split("void AMoonfallEnemy::ApplyPostureDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::TakeSpellDamage", 1)[0]
        for field in ("Now", "PostureBrokenUntil", "NextPostureBreakAllowedAt"):
            self.assertIn(f"!FMath::IsFinite({field})", posture)
            self.assertLess(posture.index(f"!FMath::IsFinite({field})"), posture.index("Posture = FMath::Clamp("))
        self.assertIn("if (Now < PostureBrokenUntil || Now < NextPostureBreakAllowedAt) return;", posture)

    def test_enemy_ai_rejects_invalid_hero_and_posture_recovery(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("!FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f", tick)
        self.assertLess(tick.index("!FMath::IsFinite(Hero->Health)"), tick.index("FVector Difference ="))
        self.assertIn("FMath::IsFinite(Posture) && Posture > 0.f", tick)
        self.assertIn("FMath::IsFinite(PostureRecoveryStartsAt) && Now >= PostureRecoveryStartsAt", tick)
        self.assertLess(tick.index("FMath::IsFinite(PostureRecoveryStartsAt)"), tick.index("OnPostureChanged(Posture, MaxPosture)"))

    def test_boss_batch_rejects_corrupted_target_positions(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("HeroPosition.ContainsNaN() || EnemyPosition.ContainsNaN()", tick)
        self.assertIn("if (!FMath::IsFinite(Distance)) return;", tick)
        self.assertLess(tick.index("HeroPosition.ContainsNaN()"), tick.index("const bool bInCombatArea"))

    def test_boss_batch_recovery_preserves_staggers_and_bounds_cooldowns(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("FMath::IsFinite(AttackCooldown) ? FMath::Clamp(AttackCooldown, 0.65f, 10.f) : 1.f", tick)
        self.assertIn("NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, AttackRecoveryAt);", tick)
        self.assertLess(tick.index("const float RecoveryCooldown"), tick.index("const FVector ImpactDirection"))

    def test_boss_batch_validates_attack_damage_before_dodge_or_parry(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("const float IncomingAttackDamage = AttackDamage * FMath::Min(2.3f, CurrentAttackMultiplier);", tick)
        self.assertIn("!FMath::IsFinite(IncomingAttackDamage) || IncomingAttackDamage <= 0.f", tick)
        self.assertLess(tick.index("!FMath::IsFinite(IncomingAttackDamage)"),
                        tick.index("const bool bPerfectDodge = Hero->TryRewardPerfectDodge();"))
        for dispatch in ("Hero->ApplyMoonfallDodgeOnlyDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ActualDamage)",
                         "Hero->ApplyMoonfallDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ActualDamage,bRelicContact",
                         "Hero->ApplyDirectionalSwordDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ResolvedSwordAngle, ActualDamage,&GuardFeedback)"):
            self.assertIn(dispatch, tick)
            self.assertLess(tick.index("!FMath::IsFinite(EffectiveAttackDamage)"), tick.index(dispatch))
        self.assertRegex(tick, r"Hero->ApplyMoonfallDamageFromMeasured\(EffectiveAttackDamage, GetActorLocation\(\), ActualDamage,bRelicContact(?:,RelicProfile(?:,&GuardFeedback)?)?\)")

    def test_boss_batch_invalid_nav_cache_resets_before_chasing(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("!FMath::IsFinite(NextPathRefreshAt) || Now >= NextPathRefreshAt", tick)
        self.assertIn("if (CachedWaypoint.ContainsNaN()) {", tick)
        self.assertIn("CachedWaypoint = FVector::ZeroVector;", tick)
        self.assertLess(tick.index("if (CachedWaypoint.ContainsNaN())"),
                        tick.index("FVector ToWaypoint = CachedWaypoint - GetActorLocation();"))

    def test_unreal_mousewheel_zoom_clean_backport(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        self.assertIn('ActionName="ZoomIn",Key=MouseScrollUp', inputs)
        self.assertIn('ActionName="ZoomOut",Key=MouseScrollDown', inputs)
        self.assertIn('BindAction(TEXT("ZoomIn"), IE_Pressed', self.hero_cpp)
        self.assertIn('BindAction(TEXT("ZoomOut"), IE_Pressed', self.hero_cpp)
        self.assertIn('float CameraDistance = 450.f;', self.hero_h)
        for name, direction in (("ZoomCameraIn", -1), ("ZoomCameraOut", 1)):
            action = self.hero_cpp.split(f"void AMoonfallHeroPawn::{name}()", 1)[1].split("\n}", 1)[0]
            self.assertIn("bOptionsOpen || bInventoryOpen", action)
            self.assertIn("Health <= 0.f", action)
            self.assertNotIn("bWorldMapOpen", action)
            self.assertLess(action.index("bInventoryOpen) return;"), action.index("CameraDistance ="))
            self.assertIn(f"MoonfallImpactFeedback::StepZoom(CameraDistance,{direction})", action)
            self.assertLess(action.index("CameraDistance ="), action.index("QueueCameraPreferenceSave();"))
        queue = self.hero_cpp.split("void AMoonfallHeroPawn::QueueCameraPreferenceSave()", 1)[1].split("\n}", 1)[0]
        self.assertIn('TEXT("ZoomDistance")', queue)
        self.assertIn("!IsLocallyControlled()||!GConfig", queue)
        self.assertIn("CameraPreferencesFlushAt=FPlatformTime::Seconds()+1.0", queue)
        self.assertNotIn("GConfig->Flush(", queue)
        flush = self.hero_cpp.split("void AMoonfallHeroPawn::FlushCameraPreferences()", 1)[1].split("\n}", 1)[0]
        self.assertIn("!bCameraPreferencesDirty||!GConfig", flush)
        self.assertIn("GConfig->Flush(false,GGameUserSettingsIni)", flush)
        self.assertIn("bCameraPreferencesDirty=false", flush)
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("FMath::IsFinite(CameraBoom->TargetArmLength)", tick)
        self.assertIn("MoonfallImpactFeedback::AdaptiveCamera(", tick)
        self.assertIn("MoonfallImpactFeedback::Framing(", tick)
        self.assertIn("MoonfallImpactFeedback::AdvanceFov(", tick)
        self.assertIn("ImpactCameraOffset=CameraFrame.Offset;", tick)
        self.assertIn("CameraBoom->TargetArmLength=CameraFrame.Distance;", tick)

    def test_guard_clears_held_sprint_before_entering_stance(self):
        guard = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        self.assertIn("EndSprint();", guard)
        self.assertLess(guard.index("EndSprint();"), guard.index("bGuarding = true;"))
        self.assertIn("|| Stamina < GuardStaminaCost) return;", guard)
        self.assertLess(guard.index("|| Stamina < GuardStaminaCost) return;"), guard.index("EndSprint();"))

    def test_menu_regen_restores_hp_mana_and_stamina(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("Mana + FMath::Clamp(ManaRegenPerSecond, 0.f, 250.f)", tick)
        self.assertIn("(bOptionsOpen || bInventoryOpen || bAtlasOpen) && Health > 0.f", tick)
        self.assertIn("FMath::IsFinite(MenuHealthRegenPerSecond)", tick)
        self.assertIn("FMath::Clamp(MenuHealthRegenPerSecond, 0.f, 20.f)", tick)
        self.assertIn("OnHealthChanged(Health, MaxHealth)", tick)
        self.assertIn("if (FMath::IsFinite(Health) && Health > 0.f && !bSprinting && !bGuarding && GetWorld()", tick)
        self.assertNotIn("!bOptionsOpen && !bInventoryOpen\n     && !bSprinting", tick)
        self.assertIn("float MenuHealthRegenPerSecond = 2.f;", self.hero_h)
        self.assertIn("float MenuRecoveryMultiplier = 1.5f;", self.hero_h)
        self.assertIn("FMath::Clamp(MenuRecoveryMultiplier, 1.f, 2.f)", tick)
        self.assertIn("Mana + FMath::Clamp(ManaRegenPerSecond, 0.f, 250.f) * (1.f + GetRaceManaRegenBonus()) * MenuRecoveryBoost", tick)

    def test_menu_health_regen_waits_after_real_damage(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("GetWorld()->GetTimeSeconds() >= MenuHealthRegenStartsAt", tick)
        self.assertIn("MenuHealthRegenStartsAt = Now + (FMath::IsFinite(MenuHealthRegenDelaySeconds)", damage)
        self.assertLess(damage.index("if (DamageTaken > 0.f) {"),
                        damage.index("MenuHealthRegenStartsAt = Now +"))
        self.assertIn("float MenuHealthRegenDelaySeconds = 3.f;", self.hero_h)
        self.assertIn("float MenuHealthRegenStartsAt = 0.f;", self.hero_h)

    def test_combat_mana_pacing_and_perfect_parry_reward(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("GetWorld()->GetTimeSeconds() < CombatRecoveryEndsAt", tick)
        self.assertIn("FMath::Clamp(CombatManaRegenMultiplier, 0.f, 1.f)", tick)
        self.assertIn("FMath::Clamp(ManaRegenPerSecond, 0.f, 250.f) * (1.f + GetRaceManaRegenBonus()) * MenuRecoveryBoost * CombatManaFactor", tick)
        self.assertIn("CombatRecoveryEndsAt = FMath::Max(", cast)
        self.assertIn("CombatRecoveryEndsAt = FMath::Max(", damage)
        self.assertIn("Mana + FMath::Clamp(PerfectParryManaReward, 0.f, 15.f)", damage)
        self.assertIn("float CombatRecoverySeconds = 5.f;", self.hero_h)
        self.assertIn("float CombatManaRegenMultiplier = 0.5f;", self.hero_h)
        self.assertIn("float PerfectParryManaReward = 5.f;", self.hero_h)

    def test_menu_hp_healing_requires_out_of_combat_recovery(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("const bool bInCombatRecoveryWindow = GetWorld()", tick)
        health_gate = tick.split("// Recovery in any menu, including the Atlas, is bounded and never revives a defeated hero.", 1)[1].split(
            "const float BeforeRegen = Health;", 1)[0]
        self.assertIn("GetWorld()->GetTimeSeconds() >= MenuHealthRegenStartsAt", health_gate)
        self.assertIn("&& !bInCombatRecoveryWindow) {", health_gate)
        self.assertLess(health_gate.index("GetWorld()->GetTimeSeconds() >= MenuHealthRegenStartsAt"),
                        health_gate.index("&& !bInCombatRecoveryWindow) {"))

    def test_regen_uses_safe_delta_and_combat_fallback(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.1f) : 0.f", tick)
        self.assertIn("const float StaminaDelta = SafeRecoveryDelta;", tick)
        self.assertIn("* SafeRecoveryDelta);", tick)
        self.assertIn("MoonfallAttributes::AccessoryTierManaBonus(ValidEquippedTier(OwnedAccessoryCode, 2))", tick)
        self.assertIn("FMath::Clamp(CombatManaRegenMultiplier, 0.f, 1.f) : 0.5f", tick)
        self.assertIn("Mana >= 0.f && Mana < MaxMana", tick)

    def test_perfect_parry_extends_combat_recovery(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        parry = damage.split("if (bPerfectParry) {", 1)[1].split("bLastIncomingHitParried", 1)[0]
        self.assertIn("CombatRecoveryEndsAt = FMath::Max(", damage)
        self.assertLess(damage.index("CombatRecoveryEndsAt = FMath::Max("), damage.index("if (bPerfectParry) {"))
        self.assertIn("FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f", damage)
        self.assertIn("PerfectParryManaReward", parry)

    def test_combat_recovery_timers_handle_nonfinite_tuning(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("FMath::IsFinite(CombatRecoverySeconds)", cast)
        self.assertEqual(damage.count("FMath::IsFinite(CombatRecoverySeconds)"), 2)
        self.assertIn("FMath::IsFinite(MenuHealthRegenDelaySeconds)", damage)
        self.assertIn("FMath::Clamp(MenuHealthRegenDelaySeconds, 0.f, 10.f) : 3.f", damage)
        self.assertIn("FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f", damage)

    def test_finisher_kills_refresh_combat_recovery(self):
        finisher = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("if (!FMath::IsFinite(Health)||Health<=0.f||!GetWorld()||IsActorBeingDestroyed())", finisher)
        self.assertIn("CombatRecoveryEndsAt = FMath::Max(", finisher)
        self.assertIn("FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f", finisher)
        self.assertLess(finisher.index("if (!FMath::IsFinite(Health)||Health<=0.f||!GetWorld()||IsActorBeingDestroyed())"),
                        finisher.index("CombatRecoveryEndsAt = FMath::Max("))

    def test_normal_blocks_also_refresh_combat_recovery(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        guard = damage.split("if (!bIncomingDamageDodgeOnly && bGuarding && bFrontAttack && !bOptionsOpen", 1)[1].split(
            "if (bPerfectParry) {", 1)[0]
        self.assertIn("CombatRecoveryEndsAt = FMath::Max(", guard)
        self.assertIn("Stamina = FMath::Clamp(Stamina - RequiredGuardCost, 0.f, MaxStamina)", guard)
        self.assertLess(guard.index("CombatRecoveryEndsAt = FMath::Max("), guard.index("Stamina = FMath::Clamp"))

    def test_valid_hostile_cast_sets_combat_without_free_combo(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertLess(cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"),
                        cast.index("CombatRecoveryEndsAt = FMath::Max("))
        self.assertLess(cast.index("CombatRecoveryEndsAt = FMath::Max("),
                        cast.index("if (ActualSpellDamage > 0.f) {"))
        self.assertLess(cast.index("if (ActualSpellDamage > 0.f) {"),
                        cast.index("HitComboStage = bComboAlive"))
        self.assertIn("FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f", cast)

    def test_combat_recovery_windows_never_shorten(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        finisher = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        for body, count in ((cast, 1), (damage, 2), (finisher, 1)):
            self.assertEqual(body.count("CombatRecoveryEndsAt = FMath::Max("), count)
            self.assertEqual(body.count("FMath::IsFinite(CombatRecoveryEndsAt) ? CombatRecoveryEndsAt : 0.f"), count)

    def test_regeneration_rates_are_bounded_even_with_extreme_finite_tuning(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("FMath::IsFinite(ManaRegenPerSecond) && ManaRegenPerSecond > 0.f", tick)
        self.assertIn("FMath::Clamp(ManaRegenPerSecond, 0.f, 250.f)", tick)
        self.assertIn("FMath::IsFinite(StaminaRegenPerSecond) && StaminaRegenPerSecond > 0.f", tick)
        self.assertIn("FMath::Clamp(StaminaRegenPerSecond, 0.f, 250.f)", tick)
        self.assertIn("const float SafeRecoveryDelta = FMath::IsFinite(DeltaSeconds)", tick)

    def test_gameplay_movement_camera_and_jump_obey_menu_and_defeat_locks(self):
        controls = self.hero_cpp.split("void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[1].split(
            "bool AMoonfallHeroPawn::TryCast(", 1)[0]
        self.assertIn('BindAction(TEXT("Jump"), IE_Pressed, this, &AMoonfallHeroPawn::TryJump);', controls)
        self.assertIn('BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);', controls)
        self.assertIn("void TryJump();", self.hero_h)
        jump = controls.split("void AMoonfallHeroPawn::TryJump()", 1)[1].split(
            "void AMoonfallHeroPawn::MoveForward", 1)[0]
        self.assertIn("if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen) return;", jump)
        self.assertLess(jump.index("if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen) return;"),
                        jump.index("Jump();"))
        for axis in ("MoveForward", "MoveRight"):
            body = controls.split(f"void AMoonfallHeroPawn::{axis}(float Value)", 1)[1].split(
                "}", 1)[0]
            self.assertIn("Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid() || !FMath::IsFinite(Value)", body)
        for axis, call in (("Turn", "AddControllerYawInput"), ("LookUp", "AddControllerPitchInput")):
            body = controls.split(f"void AMoonfallHeroPawn::{axis}(float Value)", 1)[1].split("\nvoid AMoonfallHeroPawn::", 1)[0]
            self.assertIn(f"if (Health > 0.f && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bTalentWebOpen && !bResidentContextOpen && FMath::IsFinite(Value)) {call}(Value);", body)
            self.assertLess(body.index("FocusedResident.IsValid()"), body.index(f"{call}(Value)"))

    def test_world_input_rejects_character_and_quest_subpanels(self):
        for method, action in (("MoveForward", "AddMovementInput("), ("MoveRight", "AddMovementInput("),
                               ("Turn", "AddControllerYawInput("), ("LookUp", "AddControllerPitchInput("),
                               ("ControllerLootOrSalvage", "PickupNearestGroundLoot();")):
            with self.subTest(method=method):
                body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method + "(", 1)[1].split(
                    "\nvoid AMoonfallHeroPawn::", 1)[0]
                for panel in ("bCharacterStatsOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                              "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen"):
                    self.assertLess(body.index(panel), body.index(action))
        loot = self.hero_cpp.split("void AMoonfallHeroPawn::ControllerLootOrSalvage()", 1)[1].split("\n}", 1)[0]
        self.assertLess(loot.index("if (bAtlasOpen) { ToggleQuestLog(); return; }"), loot.index("bQuestLogOpen"))

    def test_menu_entry_and_defeat_cancel_lingering_jumps_and_velocity(self):
        inventory = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleInventory()", 1)[1].split(
            "void AMoonfallHeroPawn::EquipSelectedInventoryItem()", 1)[0]
        options = self.hero_cpp.split("void AMoonfallHeroPawn::OpenOptions()", 1)[1].split(
            "void AMoonfallHeroPawn::OptionsUp()", 1)[0]
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        defeat = damage.split("if (Health <= 0.f) {", 1)[1].split("if (!bReduceMotion)", 1)[0]
        for body in (inventory, options, defeat):
            self.assertIn("StopJumping();", body)
            self.assertIn("GetCharacterMovement()->StopMovementImmediately();", body)
            self.assertLess(body.index("StopJumping();"), body.index("EndSprint();"))

    def test_perfect_dodge_rewards_reject_nonfinite_resources_and_tuning(self):
        reward = self.hero_cpp.split("bool AMoonfallHeroPawn::TryRewardPerfectDodge()", 1)[1].split(
            "bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom(", 1)[0]
        self.assertIn("FMath::IsFinite(MaxMana) && MaxMana > 0.f && FMath::IsFinite(Mana)", reward)
        self.assertIn("Mana = FMath::Clamp(Mana + 8.f, 0.f, MaxMana);", reward)
        self.assertIn("FMath::IsFinite(MaxStamina) && MaxStamina > 0.f && FMath::IsFinite(Stamina)", reward)
        self.assertIn("FMath::IsFinite(PerfectDodgeStaminaReward) && PerfectDodgeStaminaReward > 0.f", reward)
        self.assertIn("FMath::Clamp(PerfectDodgeStaminaReward, 0.f, 25.f)", reward)
        self.assertLess(reward.index("LastPerfectDodgeRewardAt = Now;"),
                        reward.index("Mana = FMath::Clamp(Mana + 8.f"))

    def test_perfect_dodge_rewards_require_live_valid_window(self):
        reward = self.hero_cpp.split("bool AMoonfallHeroPawn::TryRewardPerfectDodge()", 1)[1].split(
            "bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom(", 1)[0]
        self.assertIn("Health <= 0.f || bOptionsOpen || bInventoryOpen", reward)
        for guard in ("!FMath::IsFinite(Health)", "bAtlasOpen", "bTalentWebOpen", "bResidentContextOpen", "FocusedResident.IsValid()"):
            self.assertIn(guard, reward)
        self.assertIn("PerfectDodgeRewardEligible(Now,PerfectDodgeWindowStartedAt,", reward)
        self.assertIn("PerfectDodgeWindowUntil,DamageImmunityUntil,LastPerfectDodgeRewardAt)", reward)
        self.assertIn("PerfectDodgeWindowStartedAt = -1.f;", reward)
        self.assertLess(reward.index("bOptionsOpen || bInventoryOpen"), reward.index("LastPerfectDodgeRewardAt = Now;"))
        self.assertLess(reward.index("PerfectDodgeRewardEligible("),
                        reward.index("PerfectDodgeWindowUntil = -1.f;"))

    def test_defense_counter_preview_and_reentrancy_guards(self):
        getter = self.hero_cpp.split("float AMoonfallHeroPawn::GetParryCounterRemaining() const", 1)[1].split("void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "!FMath::IsFinite(ParryCounterUntil)", "!FMath::IsFinite(Now)", "Now >= ParryCounterUntil", "FMath::Clamp(ParryCounterUntil - Now, 0.f, 5.f)"):
            self.assertIn(guard, getter)
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split("float AMoonfallHeroPawn::GetParryCounterRemaining()", 1)[0]
        self.assertLess(dodge.index("if (bResolvingCombatAction) return;"), dodge.index("DodgeBuffer.Queue("))
        self.assertLess(dodge.index("TGuardValue<bool> CombatActionGuard"), dodge.index("Stamina = FMath::Clamp(Stamina - DodgeStaminaCost"))
        self.assertIn("FMath::IsFinite(ParryCounterUntil) && Time <= ParryCounterUntil", self.hero_cpp)

    def test_dodge_buffer_preserves_direction_and_dispatch_priority(self):
        self.assertIn("MoonfallCombatInputBuffer::FSingleSwing DodgeBuffer;", self.hero_h)
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1]
        self.assertLess(tick.index("DodgeBuffer.Consume("), tick.index("SwordBuffer.Consume("))
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split("void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        self.assertIn("bDispatchingBufferedDodge ? BufferedDodgeDirection : LiveDirection", dodge)
        self.assertLess(dodge.index("DodgeBuffer.Queue("), dodge.index("Stamina = FMath::Clamp(Stamina - DodgeStaminaCost"))
        self.assertLess(dodge.index("Direction.ContainsNaN()"), dodge.index("DamageImmunityUntil = Now + 0.24f;"))
        self.assertIn("DodgeBuffer.Clear();", dodge)
        self.assertIn("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::PerformDodge)", dodge)

    def test_buffered_dodge_direction_clears_with_pending_action(self):
        # Every explicit cancellation, including modal entry and real damage,
        # must discard the saved movement direction along with the deadline.
        lines = self.hero_cpp.splitlines()
        clear_sites = [i for i, line in enumerate(lines) if line.strip() == "DodgeBuffer.Clear();"]
        self.assertGreater(len(clear_sites), 0)
        for i in clear_sites:
            self.assertEqual(lines[i + 1].strip(), "BufferedDodgeDirection = FVector::ZeroVector;")
        tick = self.hero_cpp.split("// Replay one deliberately buffered dodge", 1)[1].split(
            "// A second click shortly before recovery", 1)[0]
        self.assertIn("if (DodgeBuffer.HasPending()) {", tick)
        self.assertIn("if (!DodgeBuffer.HasPending()) BufferedDodgeDirection = FVector::ZeroVector;", tick)
        self.assertLess(tick.index("Dodge();"), tick.index("if (!DodgeBuffer.HasPending())"))
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "float AMoonfallHeroPawn::GetParryCounterRemaining()", 1)[0]
        swim, land = dodge.split("const float Now = GetWorld()->GetTimeSeconds();", 1)
        self.assertIn("GetCharacterMovement()->IsSwimming()", swim)
        self.assertIn("if (!bDispatchingBufferedDodge) WaterVerticalIntent", swim)
        self.assertIn("DodgeBuffer.Clear();", swim)
        self.assertIn("BufferedDodgeDirection = FVector::ZeroVector;", swim)
        self.assertNotIn("LaunchCharacter(", swim)
        self.assertLess(land.index("const FVector Direction ="), land.index("BufferedDodgeDirection = FVector::ZeroVector;"))
        self.assertIn("LaunchCharacter(Direction *", dodge)

    def test_dodge_rejects_invalid_timers_and_preserves_stamina_delay(self):
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        for value in ("Now", "NextDodgeAt", "DamageImmunityUntil"):
            self.assertIn(f"!FMath::IsFinite({value})", dodge)
            self.assertLess(dodge.index(f"!FMath::IsFinite({value})"),
                            dodge.index("Stamina = FMath::Clamp(Stamina - DodgeStaminaCost"))
        self.assertIn("Now < NextDodgeAt || Now < DamageImmunityUntil", dodge)
        self.assertIn("StaminaRegenStartsAt = FMath::Max(", dodge)
        self.assertIn("FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : Now", dodge)
        self.assertIn("Now + 0.8f);", dodge)
        self.assertLess(dodge.index("StaminaRegenStartsAt = FMath::Max("),
                        dodge.index("LaunchCharacter("))

    def test_guard_impact_preserves_stamina_delay_and_resets_stale_counter(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        guard = damage.split("if (!bIncomingDamageDodgeOnly && bGuarding && bFrontAttack && !bOptionsOpen", 1)[1].split(
            "OnGuardImpact(", 1)[0]
        self.assertIn("StaminaRegenStartsAt = FMath::Max(", guard)
        self.assertIn("FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : Now", guard)
        self.assertLess(guard.index("StaminaRegenStartsAt = FMath::Max("),
                        guard.index("if (bPerfectParry) {"))
        parry = guard.split("if (bPerfectParry) {", 1)[1]
        self.assertIn("ParryCounterUntil = -1.f;", parry)
        self.assertIn("if (FMath::IsFinite(ParryCounterWindowSeconds) && ParryCounterWindowSeconds > 0.f)", parry)
        self.assertLess(parry.index("ParryCounterUntil = -1.f;"),
                        parry.index("ParryCounterUntil = Now + FMath::Clamp(ParryCounterWindowSeconds"))

    def test_combo_clears_in_inventory_and_rejects_invalid_target_or_timers(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        combo = tick.split("if (HitComboStage > 0 && GetWorld()) {", 1)[1].split(
            "// Bounded camera impulse", 1)[0]
        self.assertIn("bOptionsOpen || bInventoryOpen", combo)
        for check in ("!FMath::IsFinite(ComboTarget->Health)", "!FMath::IsFinite(ComboNow)",
                      "!FMath::IsFinite(LastSuccessfulHitAt)"):
            self.assertIn(check, combo)
        self.assertIn("HitComboStage = 0;", combo)
        self.assertIn("LastHitComboTarget.Reset();", combo)

    def test_camera_impulse_rejects_invalid_delta_and_clamps_zoom(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("if (!FMath::IsFinite(ImpactCameraOffset)) ImpactCameraOffset = 0.f;", tick)
        self.assertIn("const float SafeCameraDelta = FMath::IsFinite(DeltaSeconds)", tick)
        self.assertIn("FMath::Clamp(DeltaSeconds, 0.f, 0.1f)", tick)
        self.assertIn("FMath::Clamp(ImpactCameraOffset, 0.f, 24.f)", tick)
        self.assertIn("MoonfallImpactFeedback::AdaptiveCamera(", tick)
        self.assertIn("MoonfallImpactFeedback::Framing(", tick)
        self.assertIn("MoonfallImpactFeedback::AdvanceFov(", tick)
        self.assertLess(tick.index("if (!FMath::IsFinite(ImpactCameraOffset))"),
                        tick.index("CameraBoom->TargetArmLength"))

    def test_incoming_damage_rejects_invalid_hero_vitals_and_clock(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        for guard in ("Health <= 0.f", "!FMath::IsFinite(Health)", "!FMath::IsFinite(MaxHealth)",
                      "MaxHealth <= 0.f", "!FMath::IsFinite(Amount)", "!FMath::IsFinite(Now)",
                      "!FMath::IsFinite(DamageImmunityUntil)"):
            self.assertIn(guard, damage)
            self.assertLess(damage.index(guard), damage.index("const float PreviousHealth = Health;"))
        self.assertIn("GetWorld()->GetTimeSeconds() < DamageImmunityUntil", damage)
        self.assertLess(damage.index("const float ArmoredDamage = bApplyingDrowningDamage ? Amount : Amount *"),
                        damage.index("const float PreviousHealth = Health;"))

    def test_sprint_input_is_rejected_in_menus_or_after_defeat(self):
        begin = self.hero_cpp.split("void AMoonfallHeroPawn::BeginSprint()", 1)[1].split(
            "void AMoonfallHeroPawn::EndSprint()", 1)[0]
        self.assertIn("if (bOptionsOpen || bInventoryOpen || bAtlasOpen || Health <= 0.f || bResidentContextOpen) return;", begin)
        self.assertLess(begin.index("if (bOptionsOpen || bInventoryOpen || bAtlasOpen || Health <= 0.f || bResidentContextOpen) return;"),
                        begin.index("bSprintHeld = true;"))

    def test_sprint_and_swimming_respect_character_subpanels_and_save_transitions(self):
        sprint = self.hero_cpp.split("void AMoonfallHeroPawn::BeginSprint()", 1)[1].split("\n}", 1)[0]
        drain = self.hero_cpp.split("const bool bCanSprint =", 1)[1].split(";", 1)[0]
        swim = self.hero_cpp.split("bool AMoonfallHeroPawn::CanSteerSwimming() const", 1)[1].split("\n}", 1)[0]
        for guard in ("bWorldProgressLoadInProgress", "bWorldProgressSaveInProgress",
                      "bCharacterStatsOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                      "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen"):
            self.assertLess(sprint.index(guard), sprint.index("bSprintHeld = true;"))
            self.assertIn("!" + guard, drain)
            self.assertIn("!" + guard, swim)

    def test_sprint_drain_is_bounded_and_recovery_is_monotonic(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        sprint = tick.split("if (bCanSprint && Stamina > 0.f) {", 1)[1].split(
            "const bool bSprinting =", 1)[0]
        self.assertIn("FMath::IsFinite(SprintStaminaDrainPerSecond) && SprintStaminaDrainPerSecond > 0.f", tick)
        self.assertIn("FMath::Clamp(SprintStaminaDrainPerSecond, 0.f, 250.f) * StaminaDelta", sprint)
        self.assertIn("const float SprintRecoveryAt = GetWorld()->GetTimeSeconds() + 0.8f;", sprint)
        self.assertIn("FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : SprintRecoveryAt", sprint)
        self.assertIn("StaminaRegenStartsAt = FMath::Max(", sprint)
        self.assertLess(sprint.index("Stamina = FMath::Max("), sprint.index("StaminaRegenStartsAt = FMath::Max("))

    def test_stamina_sprint_has_keyboard_controller_and_exhaustion_gates(self):
        inputs = (ROOT.parents[1] / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        self.assertIn('ActionName="Sprint",Key=LeftShift', inputs)
        self.assertIn('ActionName="ControllerSprintOrSearch",Key=Gamepad_LeftThumbstick', inputs)
        self.assertIn('ActionName="Sprint",Key=LeftShift', inputs)
        self.assertIn('BindAction(TEXT("Sprint"), IE_Pressed', self.hero_cpp)
        self.assertIn('BindAction(TEXT("Sprint"), IE_Released', self.hero_cpp)
        self.assertIn("void AMoonfallHeroPawn::BeginSprint()", self.hero_cpp)
        self.assertIn("const bool bValidStamina = FMath::IsFinite(Stamina) && FMath::IsFinite(MaxStamina)", self.hero_cpp)
        self.assertIn("FMath::IsFinite(SprintRestartStamina)", self.hero_cpp)
        self.assertIn("bValidStamina ? FMath::Clamp(SprintRestartStamina, 0.f, MaxStamina) : 0.f", self.hero_cpp)
        self.assertIn("!bValidStamina || Stamina < Required || Stamina <= 0.f", self.hero_cpp)
        self.assertIn("float SprintRestartStamina = 30.f;", self.hero_h)
        self.assertIn("void AMoonfallHeroPawn::EndSprint()", self.hero_cpp)
        self.assertIn("float SprintStaminaDrainPerSecond = 18.f;", self.hero_h)
        self.assertIn("float SprintSpeedMultiplier = 1.45f;", self.hero_h)
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("bSprintHeld && Stamina <= 0.f", tick)
        self.assertIn("Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina)", tick)
        self.assertIn("!FMath::IsFinite(Stamina) || !FMath::IsFinite(MaxStamina)", tick)
        self.assertIn("!bSprintExhausted && !bGuarding && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && FMath::IsFinite(Health) && Health > 0.f", tick)
        self.assertIn("GetLastMovementInputVector().SizeSquared2D() > 0.01f", tick)
        self.assertIn("GetTimeSeconds() >= DamageImmunityUntil", tick)
        self.assertIn("if (GetCharacterMovement()) GetCharacterMovement()->MaxWalkSpeed = GetEffectiveWalkSpeed();", self.hero_cpp)
        self.assertIn("GetVelocity().SizeSquared2D()", tick)
        self.assertIn("Stamina = FMath::Max(0.f, Stamina - FMath::Clamp(SprintStaminaDrainPerSecond, 0.f, 250.f)", tick)
        self.assertIn("bSprintExhausted = true;", tick)
        self.assertIn("!bSprinting && !bGuarding && GetWorld()", tick)
        self.assertIn("FMath::IsFinite(StaminaRegenPerSecond) && StaminaRegenPerSecond > 0.f", tick)
        self.assertIn("Stamina + FMath::Clamp(StaminaRegenPerSecond, 0.f, 250.f) * (1.f + GetRaceStaminaRegenBonus()) * StaminaDelta * MenuRecoveryBoost", tick)
        self.assertIn("FMath::IsFinite(SprintSpeedMultiplier)", tick)
        self.assertIn("float SprintAccelerationRate = 9.f;", self.hero_h)
        self.assertIn("WalkSpeed * FMath::Clamp(SprintSpeedMultiplier", tick)
        self.assertIn("FMath::FInterpTo(", tick)
        self.assertIn("FMath::Clamp(SprintAccelerationRate, 1.f, 20.f)", tick)
        self.assertIn("GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;", tick)
        self.assertLess(tick.index("if (bSprinting) {"), tick.index("} else if (bGuarding && !bOptionsOpen && Health > 0.f) {"))
        self.assertIn("float GuardMoveSpeedMultiplier = 0.65f;", self.hero_h)
        self.assertIn("FMath::IsFinite(GuardMoveSpeedMultiplier)", tick)
        self.assertIn("WalkSpeed * GuardMultiplier", tick)
        self.assertIn("GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;", tick)
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        self.assertIn("bSprintExhausted = true;", dodge)

    def test_stamina_cost_and_regeneration_are_bounded(self):
        self.assertIn("float Stamina = 100.f;", self.hero_h)
        self.assertIn("float MaxStamina = 100.f;", self.hero_h)
        self.assertIn("float DodgeStaminaCost = 25.f;", self.hero_h)
        self.assertIn("float StaminaRegenPerSecond = 24.f;", self.hero_h)
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        self.assertIn("Stamina < DodgeStaminaCost", dodge)
        self.assertIn("Stamina = FMath::Clamp(Stamina - DodgeStaminaCost", dodge)
        self.assertIn("StaminaRegenStartsAt = FMath::Max(FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : Now, Now + 0.8f);", dodge)
        self.assertLess(dodge.index("Stamina < DodgeStaminaCost"), dodge.index("LaunchCharacter("))
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("GetTimeSeconds() >= StaminaRegenStartsAt", tick)
        self.assertIn("FMath::Clamp(Stamina + FMath::Clamp(StaminaRegenPerSecond, 0.f, 250.f) * (1.f + GetRaceStaminaRegenBonus()) * StaminaDelta * MenuRecoveryBoost", tick)
        self.assertIn("Health > 0.f", tick)

    def test_dodge_cooldown_is_bounded_and_never_overlaps_immunity(self):
        self.assertIn('ClampMin="0.24", ClampMax="5.0"', self.hero_h)
        self.assertIn("float DodgeCooldown = 1.3f;", self.hero_h)
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        self.assertIn("Now < NextDodgeAt || Now < DamageImmunityUntil", dodge)
        self.assertIn("!FMath::IsFinite(DodgeCooldown) || DodgeCooldown <= 0.f", dodge)
        self.assertIn("NextDodgeAt = Now + FMath::Clamp(DodgeCooldown, 0.24f, 5.f);", dodge)
        self.assertLess(dodge.index("!FMath::IsFinite(DodgeCooldown)"),
                        dodge.index("Stamina = FMath::Clamp(Stamina - DodgeStaminaCost"))
        self.assertLess(dodge.index("NextDodgeAt = Now + FMath::Clamp(DodgeCooldown"),
                        dodge.index("DamageImmunityUntil = Now + 0.24f"))
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_dodge_prefers_live_movement_direction_and_bounds_launch_speed(self):
        self.assertIn("float DodgeLaunchSpeed = 650.f;", self.hero_h)
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        self.assertIn("!FMath::IsFinite(DodgeLaunchSpeed)", dodge)
        self.assertIn("GetPendingMovementInputVector().GetSafeNormal2D()", dodge)
        self.assertIn("GetLastMovementInputVector().GetSafeNormal2D()", dodge)
        self.assertIn("GetActorForwardVector().GetSafeNormal2D()", dodge)
        self.assertIn("!PendingDirection.IsNearlyZero() ? PendingDirection", dodge)
        self.assertIn("FMath::Clamp(DodgeLaunchSpeed, 250.f, 1200.f)", dodge)
        self.assertLess(dodge.index("!FMath::IsFinite(DodgeLaunchSpeed)"),
                        dodge.index("Stamina = FMath::Clamp(Stamina - DodgeStaminaCost"))
        self.assertLess(dodge.index("GetPendingMovementInputVector()"),
                        dodge.index("LaunchCharacter("))
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_perfect_dodge_restores_bounded_stamina_once(self):
        self.assertIn("float PerfectDodgeStaminaReward = 10.f;", self.hero_h)
        self.assertIn("float DodgeStaminaCost = 25.f;", self.hero_h)
        self.assertEqual(self.hero_h.count("float DodgeStaminaCost = 25.f;"), 1)
        reward = self.hero_cpp.split("bool AMoonfallHeroPawn::TryRewardPerfectDodge() {", 1)[1].split(
            "bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom", 1)[0]
        self.assertIn("PerfectDodgeWindowUntil,DamageImmunityUntil,LastPerfectDodgeRewardAt)", reward)
        self.assertIn("PerfectDodgeWindowUntil = -1.f;", reward)
        self.assertIn("Stamina = FMath::Clamp(Stamina + FMath::Clamp(PerfectDodgeStaminaReward, 0.f, 25.f), 0.f, MaxStamina);", reward)
        self.assertLess(reward.index("PerfectDodgeWindowUntil = -1.f;"),
                        reward.index("Stamina = FMath::Clamp"))

    def test_orb_displays_stamina_without_replacing_existing_resources(self):
        self.assertIn("Hero->Stamina / FMath::Max(1.f, Hero->MaxStamina)", self.hud)
        self.assertIn("DrawArc(Radius * 1.13f, DisplayStamina", self.hud)
        self.assertIn("Hero->Stamina < Hero->DodgeStaminaCost", self.hud)
        self.assertIn('TEXT("LOW STAMINA")', self.hud)
        self.assertIn('TEXT("SPRINT RECOVERING")', self.hud)
        self.assertIn("Hero->SprintRestartStamina", self.hud)
        self.assertIn("DisplayStamina = Hero->bReduceMotion ? ActualStamina : FMath::FInterpTo(DisplayStamina, ActualStamina", self.hud)
        self.assertIn("DrawArc(Radius * 0.85f, ManaFraction", self.hud)
        self.assertIn("DrawArc(Radius * 0.97f, XpFraction", self.hud)
        self.assertIn("const float HealthFraction = DisplayHealth;", self.hud)

    def test_dodge_immunity_and_perfect_window_order(self):
        start = self.hero_cpp.index("void AMoonfallHeroPawn::Dodge()")
        end = self.hero_cpp.index("void AMoonfallHeroPawn::RewardPerfectDodge()", start)
        dodge_code = self.hero_cpp[start:end]
        self.assertIn("DamageImmunityUntil = Now + 0.24f", dodge_code)
        self.assertIn("PerfectDodgeWindowUntil = Now + 0.14f", dodge_code)
        self.assertIn("Now < NextDodgeAt", dodge_code)

    def test_invalid_damage_rejected_before_health_changes(self):
        player = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount) {", 1)[1].split("\n}", 1)[0]
        enemy = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount) {", 1)[1].split("\n}", 1)[0]
        for body in (player, enemy):
            self.assertIn("FMath::IsFinite(Amount)", body)
            self.assertIn("Amount <= 0.f", body)
            self.assertLess(body.index("FMath::IsFinite(Amount)"), body.index("Health = FMath::Max"))
        self.assertIn("const float ActualDamage = HealthBeforeHit - Health", enemy)

    def test_boss_is_configured_before_begin_play(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        spawn = arena.index("BeginDeferredActorSpawnFromClass")
        boss = arena.index("Enemy->bBoss = true", spawn)
        health = arena.index("Enemy->Health *= 4.f", boss)
        finish = arena.index("FinishSpawningActor(Enemy, SpawnTransform)", health)
        self.assertLess(spawn, boss)
        self.assertLess(boss, health)
        self.assertLess(health, finish)
        begin_play = self.enemy_cpp.split("void AMoonfallEnemy::BeginPlay()", 1)[1].split("\n}", 1)[0]
        self.assertIn("MaxHealthAtSpawn = FMath::Max(1.f, Health)", begin_play)
        self.assertIn("BossMaxHealth = bBoss ? MaxHealthAtSpawn : 0.f", begin_play)

    def test_boss_resists_repeated_hit_stagger(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount) {", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (!bBoss) HitReactionEndsAt = FMath::Max(HitReactionEndsAt, LastHitTime + 0.22f)", damage)
        self.assertIn("BossPhaseMessageUntil = Now + MoonfallBossPhase::TransitionSeconds", damage)
        self.assertIn("WindupEndsAt = -1.f", damage)
        self.assertIn("bComboSecondHitPending = false", damage)

    def test_healing_is_capped_and_updates_hud(self):
        heal = self.hero_cpp.split("if (School == 3) {", 2)[-1]
        self.assertIn("Health = FMath::Min(MaxHealth, Health +", heal)
        self.assertIn("OnHealthChanged(Health, MaxHealth)", heal)

    def test_spell_cast_cost_and_cooldown_contract(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertIn("Mana < Costs[School] * Multiplier", cast)
        self.assertIn("TryCooldownRemaining(Cooldowns[School], Time, LastCastTime[Hand], Haste, Remaining)", cast)
        self.assertIn("Mana -= Costs[School] * Multiplier", cast)
        self.assertIn("LastCastTime[Hand] = Time", cast)
        self.assertLess(cast.index("Mana < Costs[School] * Multiplier"), cast.index("Mana -= Costs[School] * Multiplier"))

    def test_xp_and_loot_only_on_enemy_death(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount) {", 1)[1].split("\n}", 1)[0]
        death = damage.index("if (Health <= 0.0f) {")
        self.assertGreater(damage.index("Hero->AwardExperience", death), death)
        self.assertGreater(damage.index("Hero->SpawnGroundEquipmentDrop", death), death)

    def test_boss_phase_thresholds_are_ordered(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount) {", 1)[1].split("\n}", 1)[0]
        self.assertIn("MoonfallBossPhase::Resolve(BossPhase,Health,MaxHealthAtSpawn)", damage)
        self.assertIn("MoonfallDivineAbilities::ResolveForm(BossPhase,Health,MaxHealthAtSpawn)", damage)
        self.assertIn("TransformationGod!=MoonfallDivineAbilities::God::None", damage)
        policy = (ROOT / "MoonfallBossPhasePolicy.h").read_text(encoding="utf-8")
        self.assertIn("Ratio<=0.33f?3:Ratio<=0.66f?2:1", policy)
        self.assertIn("return Desired>Current?Desired:Current;", policy)
        self.assertIn("Health<=0.f", policy)
        self.assertIn("if (NewPhase > BossPhase)", damage)

    def test_boss_phase_stops_pending_combo(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount) {", 1)[1].split("\n}", 1)[0]
        self.assertIn("NextAttackAt = MoonfallBossPhase::RecoveryDeadline(Now,NextAttackAt,PostureBrokenUntil)", damage)
        self.assertIn("bComboSecondHitPending = false", damage)
        self.assertIn("bComboSecondHitActive = false", damage)

    def test_enemy_ai_uses_distance_based_tick_intervals(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("const bool bDistantDungeonMob = !bBoss && !bElite && !bInCombatArea", tick)
        self.assertIn('static const FName DungeonSimulationTag(TEXT("MoonfallDungeonEncounter"));', tick)
        self.assertIn("const bool bDungeonSimulationMember = ActorHasTag(DungeonSimulationTag);", tick)
        self.assertIn("&& bDungeonSimulationMember;", tick)
        self.assertIn("bDistantDungeonMob ? (Distance >= 10000.f ? 2.0f : 1.0f) : 0.4f", tick)
        self.assertIn("Distance >= 10000.f ? 2.0f : 1.0f", tick)
        self.assertIn("bInCombatArea ? 0.1f", tick)
        self.assertIn("bDashing ? 0.03f", tick)
        self.assertLess(tick.index("const float Distance = Difference.Size();"),
                        tick.index("const bool bDistantDungeonMob"))
        self.assertLess(tick.index("const bool bDistantDungeonMob"),
                        tick.index("SetActorTickInterval(DesiredTickInterval)"))
        self.assertIn("SetActorTickInterval(DesiredTickInterval)", tick)

    def test_every_enemy_melee_can_reward_a_precise_dodge(self):
        impact = self.enemy_cpp.split("if (!bBlocked) {", 1)[1].split(
            "const bool bParried =", 1)[0]
        self.assertIn("Hero->TryRewardPerfectDodge();", impact)
        self.assertNotIn("if (bBoss) Hero->TryRewardPerfectDodge();", impact)
        reward = self.hero_cpp.split(
            "bool AMoonfallHeroPawn::TryRewardPerfectDodge() {", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("PerfectDodgeRewardEligible(Now,PerfectDodgeWindowStartedAt,", reward)
        self.assertIn("PerfectDodgeWindowUntil,DamageImmunityUntil,LastPerfectDodgeRewardAt)", reward)
        self.assertIn("PerfectDodgeWindowUntil = -1.f", reward)

    def test_perfect_dodge_pressures_only_attacker_once(self):
        self.assertIn("void RewardPerfectDodge();", self.hero_h)
        self.assertIn("bool TryRewardPerfectDodge();", self.hero_h)
        self.assertIn("TryRewardPerfectDodge();", self.hero_cpp.split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[1].split(
            "bool AMoonfallHeroPawn::TryRewardPerfectDodge()", 1)[0])
        reward = self.hero_cpp.split("bool AMoonfallHeroPawn::TryRewardPerfectDodge() {", 1)[1].split(
            "bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom", 1)[0]
        self.assertIn("PerfectDodgeWindowUntil,DamageImmunityUntil,LastPerfectDodgeRewardAt)", reward)
        self.assertIn("return false;", reward)
        self.assertIn("return true;", reward)
        self.assertLess(reward.index("PerfectDodgeWindowUntil = -1.f;"), reward.index("return true;"))
        self.assertIn("float PerfectDodgePostureDamage = 18.f;", self.enemy_h)
        self.assertIn("float PerfectDodgeRecoverySeconds = 0.5f;", self.enemy_h)
        self.assertIn("void OnPerfectDodged(float PosturePressure);", self.enemy_h)
        strike = self.enemy_cpp.split("if (!bBlocked) {", 1)[1].split(
            "const bool bParried =", 1)[0]
        self.assertIn("const bool bPerfectDodge = Hero->TryRewardPerfectDodge();", strike)
        self.assertIn("if (bPerfectDodge) {", strike)
        self.assertIn("FMath::Clamp(PerfectDodgePostureDamage, 0.f, 100.f)", strike)
        self.assertIn("ApplyPostureDamage(DodgePressure);", strike)
        self.assertIn("OnPerfectDodged(DodgePressure);", strike)
        self.assertIn("FMath::IsFinite(PerfectDodgeRecoverySeconds)", strike)
        self.assertIn("FMath::Clamp(PerfectDodgeRecoverySeconds, 0.f, 2.f)", strike)
        self.assertIn("HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + RecoverySeconds);", strike)
        self.assertIn("NextAttackAt = FMath::Max(NextAttackAt, HitReactionEndsAt + 0.35f);", strike)
        self.assertIn("bComboSecondHitPending = false;", strike)
        self.assertIn("bComboSecondHitActive = false;", strike)
        self.assertIn("BossWarningEndTime = -1.f;", strike)
        self.assertLess(strike.index("const bool bPerfectDodge = Hero->TryRewardPerfectDodge();"),
                        strike.index("HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + RecoverySeconds);"))
        self.assertLess(strike.index("HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + RecoverySeconds);"),
                        strike.index("OnPerfectDodged(DodgePressure);"))
        self.assertIn("} else if (MoonfallAttackOutcome::MayPlayHitSound(Outcome)) {", self.enemy_cpp)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_boss_posture_adapts_with_bounded_growth_and_elite_finisher_ignores_brace(self):
        self.assertIn("float BossPostureGrowthPerBreak = 0.12f;", self.enemy_h)
        self.assertIn("float BossPostureGrowthCap = 1.75f;", self.enemy_h)
        self.assertIn("float BasePostureAtSpawn = 100.f;", self.enemy_h)
        begin = self.enemy_cpp.split("void AMoonfallEnemy::BeginPlay()", 1)[1].split(
            "void AMoonfallEnemy::ApplyPostureDamage", 1)[0]
        self.assertIn("BasePostureAtSpawn = MaxPosture;", begin)
        posture = self.enemy_cpp.split("void AMoonfallEnemy::ApplyPostureDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::TakeSpellDamage", 1)[0]
        self.assertIn("PostureBreakCount = FMath::Min(PostureBreakCount + 1, 100000);", posture)
        self.assertIn("if (bBoss && FMath::IsFinite(BasePostureAtSpawn) && BasePostureAtSpawn > 0.f)", posture)
        self.assertIn("FMath::Clamp(BossPostureGrowthPerBreak, 0.f, 0.5f)", posture)
        self.assertIn("FMath::Clamp(BossPostureGrowthCap, 1.f, 3.f)", posture)
        self.assertIn("FMath::Min(PostureBreakCount, 100)", posture)
        self.assertIn("MaxPosture = FMath::Min(10000.f, BasePostureAtSpawn", posture)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(", 1)[0]
        self.assertIn("bElite && Now < HitReactionEndsAt && !bShatterFinisher", damage)
        self.assertIn("const float EffectiveDamage = BracedDamage", damage)
        self.assertIn("bShatterFinisher ? FinisherMultiplier : (bPostureExposed ? ExposureMultiplier : 1.f)", damage)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_posture_shatter_finisher_boss_recovery_and_compact_hud(self):
        self.assertIn("float PostureFinisherDamageMultiplier = 1.8f;", self.enemy_h)
        self.assertIn("bool bPostureFinisherAvailable = false;", self.enemy_h)
        self.assertIn("float BossPostureBreakRecoverySeconds = 2.5f;", self.enemy_h)
        begin = self.enemy_cpp.split("void AMoonfallEnemy::BeginPlay()", 1)[1].split(
            "void AMoonfallEnemy::ApplyPostureDamage", 1)[0]
        self.assertIn("const float PostureMultiplier = bBoss ? 1.8f : (bElite ? 1.25f : 1.f);", begin)
        self.assertIn("Posture = 0.f;", begin)
        posture = self.enemy_cpp.split("void AMoonfallEnemy::ApplyPostureDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::TakeSpellDamage", 1)[0]
        self.assertIn("Now < NextPostureBreakAllowedAt", posture)
        self.assertIn("bPostureFinisherAvailable = true;", posture)
        self.assertIn("NextPostureBreakAllowedAt = PostureBrokenUntil", posture)
        self.assertIn("OnPostureBroken(VulnerabilitySeconds);", posture)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(", 1)[0]
        self.assertIn("bPostureExposed && bPostureFinisherAvailable", damage)
        self.assertIn("FMath::Clamp(PostureFinisherDamageMultiplier, 1.f, 4.f)", damage)
        self.assertIn("if (bShatterFinisher) bPostureFinisherAvailable = false;", damage)
        self.assertIn("bShatterFinisher ? FinisherMultiplier : (bPostureExposed ? ExposureMultiplier : 1.f)", damage)
        self.assertLess(damage.index("Health = FMath::Max(0.0f, Health -"),
                        damage.index("if (ActualDamage <= 0.f) return;"))
        self.assertLess(damage.index("if (ActualDamage <= 0.f) return;"),
                        damage.index("if (bShatterFinisher) bPostureFinisherAvailable = false;"))
        self.assertLess(damage.index("if (bShatterFinisher) bPostureFinisherAvailable = false;"),
                        damage.index("OnShatterFinisher(ActualDamage);"))
        self.assertIn('TEXT("POSTURE SHATTERED")', self.hud)
        self.assertIn('TEXT("SHATTERED")', self.hud)
        self.assertIn("Boss->Posture / FMath::Max(1.f, Boss->MaxPosture)", self.hud)
        self.assertIn("PostureTarget->Posture /", self.hud)
        self.assertIn("PostureDistanceSq = FMath::Square(1200.f)", self.hud)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_inventory_menu_cancels_pending_finisher_visuals(self):
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience", 1)[0]
        self.assertIn("if(bBlocked){", update)
        self.assertIn("WaitingEnemy->BeginFinisherDefeat(Pending.Style);", update)
        self.assertIn("PendingFinishers.Reset();", update)
        self.assertIn("while(Age>=Duration&&PendingFinishers.Num()>0)", update)
        self.assertIn("if(!FMath::IsFinite(Age)||Age<0.f||Age>=Duration||bReduceMotion){", update)
        self.assertLess(update.index("PendingFinishers.Reset();"),
                        update.index("while(Age>=Duration"))

    def test_finisher_lifecycle_handles_menu_kills_and_missing_visuals(self):
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience(", 1)[0]
        self.assertIn("if (IsFinisherPresentationBlocked() || GetNetMode()==NM_DedicatedServer", register)
        self.assertIn("if (IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Style);", register)
        self.assertLess(register.index("FinisherManaRestore"), register.index("if (IsFinisherPresentationBlocked()"))
        self.assertLess(register.index("if (IsFinisherPresentationBlocked()"),
                        register.index("PendingFinishers.Num()>0"))
        self.assertIn("const bool bMissingFinisherVisuals=!IsValid(FinisherSlashA)||!IsValid(FinisherSlashB)||!IsValid(FinisherFlash);", update)
        self.assertIn("if(bBlocked){", update)
        self.assertLess(update.index("PendingFinishers.Reset();"),
                        update.index("WaitingEnemy->BeginFinisherDefeat(Pending.Style);"))
        self.assertLess(update.index("PendingFinishers.Reset();"),
                        update.index("if(IsValid(FinisherSlashA))"))
        self.assertIn("if(IsValid(FinisherSlashA))FinisherSlashA->SetHiddenInGame(true);", update)

    def test_finisher_cleanup_when_queue_overflows_or_is_cancelled(self):
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertIn("else if(IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Style);", register)
        self.assertLess(register.index("PendingFinishers.Add(Pending);"),
                        register.index("else if(IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Style);"))
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience(", 1)[0]
        self.assertIn("for(const FPendingFinisher& Pending:Skipped)", update)
        self.assertIn("WaitingEnemy->BeginFinisherDefeat(Pending.Style);", update)
        self.assertLess(update.index("PendingFinishers.Reset();"),
                        update.index("WaitingEnemy->BeginFinisherDefeat(Pending.Style);"))
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::BeginFinisherDefeat(", 1)[0]
        self.assertLess(damage.index("SetLifeSpan(9.5f);"), damage.index("Hero->RegisterFinisherKill("))
        self.assertEqual(damage.count("SetLifeSpan(9.5f);"), 1)
        begin = self.enemy_cpp.split("void AMoonfallEnemy::BeginFinisherDefeat(", 1)[1].split(
            "void AMoonfallEnemy::TickDefeatAnimation(", 1)[0]
        self.assertIn("SetLifeSpan(1.25f);", begin)

    def test_queued_finishers_start_enemy_death_reaction_on_playback(self):
        self.assertIn("TWeakObjectPtr<AMoonfallEnemy> Enemy;", self.hero_h)
        self.assertIn("void BeginFinisherDefeat(int32 Style);", self.enemy_h)
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertIn("Pending.Enemy = DefeatedEnemy;", register)
        self.assertIn("StartFinisherPresentation(Pending);", register)
        presentation = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[1].split(
            "void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[0]
        self.assertIn("if(IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Pending.Style);", presentation)
        self.assertLess(presentation.index("BeginFinisherDefeat(Pending.Style);"), presentation.index("NativeFinisherStartedAt=GetWorld()->GetTimeSeconds();"))
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience(", 1)[0]
        self.assertIn("Pending.Enemy.Get()", update)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::TickDefeatAnimation(", 1)[0]
        self.assertIn("DefeatAnimationStartedAt = -100.f;", damage)
        self.assertIn("SetLifeSpan(9.5f);", damage)
        self.assertIn("Hero->RegisterFinisherKill(bLastHitWasShatter, bBoss, GetActorLocation(), this)", damage)
        begin = self.enemy_cpp.split("void AMoonfallEnemy::BeginFinisherDefeat(int32 Style)", 1)[1].split(
            "void AMoonfallEnemy::TickDefeatAnimation(", 1)[0]
        self.assertIn("DefeatAnimationStyle = FMath::Clamp(Style, 1, 5);", begin)
        self.assertIn("const float Now = GetWorld()->GetTimeSeconds();", begin)
        self.assertIn("if (!FMath::IsFinite(Now)) return;", begin)
        self.assertIn("DefeatAnimationStartedAt = Now;", begin)
        self.assertIn("SetActorTickInterval(0.f);", begin)
        self.assertIn("SetActorTickEnabled(true);", begin)
        self.assertIn("SetLifeSpan(1.25f);", begin)
        self.assertIn("DefeatAnimationStartedAt < 0.f", self.enemy_cpp)
        # Idle defeated enemies have no per-frame work until their queued
        # finisher plays, without disabling the existing fallback lifespan.
        self.assertIn("SetActorTickEnabled(false);", damage)
        self.assertLess(damage.index("SetActorTickEnabled(false);"),
                        damage.index("SetLifeSpan(9.5f);"))
        self.assertLess(begin.index("DefeatAnimationStartedAt = Now;"),
                        begin.index("SetActorTickEnabled(true);"))
        self.assertNotIn("SHATTER KO", self.hud)

    def test_finishers_have_no_shockwave_or_area_posture_pulse(self):
        self.assertNotIn("FinisherShockwave", self.hero_h)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertNotIn("TActorIterator<AMoonfallEnemy>", register)
        self.assertNotIn("NearbyEnemy->ApplyPostureDamage", register)
        self.assertIn("FinisherMomentumUntil = Now +", register)
        self.assertNotIn("SHATTER KO", self.hud)

    def test_finisher_momentum_rewards_combat_resources_and_respects_damage(self):
        for definition in [
            "float FinisherStaminaRestore = 8.f;",
            "float FinisherManaRestore = 6.f;",
            "float FinisherMomentumDamageMultiplier = 1.15f;",
            "float FinisherMomentumDurationSeconds = 6.f;",
            "float FinisherMomentumUntil = -1.f;",
        ]:
            self.assertIn(definition, self.hero_h)
        combo = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertIn("const float KillRewardScale = bBossKill ? 2.f : (bShatterKill ? 1.5f : 1.f);", combo)
        self.assertIn("FMath::Clamp(FinisherStaminaRestore, 0.f, 25.f)", combo)
        self.assertIn("FMath::Clamp(FinisherManaRestore, 0.f, 25.f)", combo)
        self.assertIn("Stamina = FMath::Clamp(", combo)
        self.assertIn("Mana = FMath::Clamp(", combo)
        self.assertIn("FinisherChainCount >= 3", combo)
        self.assertIn("FinisherMomentumUntil = Now + FMath::Clamp(FinisherMomentumDurationSeconds, 1.f, 12.f);", combo)
        self.assertNotIn("Health = ", combo)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("Time <= FinisherMomentumUntil", cast)
        self.assertIn("FMath::Clamp(FinisherMomentumDamageMultiplier, 1.f, 1.5f)", cast)
        self.assertIn("* CounterMultiplier * MomentumBonus * HitComboMultiplier", cast)
        self.assertIn("(1.f + GetMasteryBonus()) * (1.f + GetVersatilityBonus())", cast)
        self.assertIn("if (School == 3 && Health >= MaxHealth) return false;", cast)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("if (DamageTaken > 0.f) {", damage)
        self.assertIn("FinisherMomentumUntil = -1.f;", damage)
        self.assertLess(damage.index("const float DamageTaken = PreviousHealth - Health;"),
                        damage.index("FinisherMomentumUntil = -1.f;"))

    def test_long_finisher_chain_rotates_styles_and_resets_on_gap(self):
        self.assertIn("int32 FinisherSequenceCount = 0;", self.hero_h)
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertIn("Now >= LastFinisherKillAt && Now - LastFinisherKillAt <= Window", register)
        self.assertIn("FMath::Min(FinisherSequenceCount + 1, 1000000) : 1;", register)
        self.assertIn("FinisherChainCount = FMath::Min(FinisherSequenceCount, 5);", register)
        self.assertIn("const int32 ChainStep = (FinisherSequenceCount - 1) % 5 + 1;", register)
        self.assertIn("Pending.Target = DefeatedLocation;", register)
        self.assertIn("PendingFinishers.Num()<MaxPendingFinishers", register)
        self.assertIn("Pending.ChainStep = ChainStep;", register)
        self.assertIn("const int32 Style = bContextual ? ContextualFinisherStyle : (PeriodicStyle>0?PeriodicStyle:ChainStep);", register)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_finisher_queue_preserves_rapid_kill_choreography(self):
        self.assertIn("struct FPendingFinisher", self.hero_h)
        self.assertIn("static constexpr int32 MaxPendingFinishers = 8;", self.hero_h)
        self.assertIn("TArray<FPendingFinisher> PendingFinishers;", self.hero_h)
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertIn("PendingFinishers.Num()>0||(Now>=NativeFinisherStartedAt", register)
        self.assertIn("Now-NativeFinisherStartedAt<ActiveDuration", register)
        self.assertIn("PendingFinishers.Num()<MaxPendingFinishers", register)
        self.assertIn("PendingFinishers.Add(Pending);", register)
        self.assertIn("else if(IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Style);", register)
        self.assertIn("Pending.Target = DefeatedLocation;", register)
        self.assertIn("Pending.Style = Style;", register)
        self.assertIn("return Style;", register)
        presentation = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[1].split(
            "void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[0]
        self.assertIn("NativeFinisherStartedAt=GetWorld()->GetTimeSeconds();", presentation)
        self.assertIn("OnFinisherChain(Pending.ChainStep,Pending.bShatter,Pending.bBoss);", presentation)
        self.assertIn("Anim->Montage_Play(Montage,PlaybackRate)", presentation)
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience(", 1)[0]
        self.assertIn("const FPendingFinisher Pending=PendingFinishers[0];", update)
        self.assertIn("PendingFinishers.RemoveAt(0);", update)
        self.assertIn("StartFinisherPresentation(Pending);", update)
        self.assertIn("PendingFinishers.Reset();", update)
        self.assertLess(update.index("PendingFinishers.RemoveAt(0);"),
                        update.index("StartFinisherPresentation(Pending)"))
        self.assertNotIn("SHATTER KO", self.hud)

    def test_dodge_execution_is_attacker_bound_and_single_use(self):
        attack = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertIn("DodgeExecutionTarget.Get()==Enemy", attack)
        self.assertIn("MoonfallOmniattack::DodgeExecution(BaseExecution,bDodgeExecution", attack)
        self.assertLess(attack.index("Enemy->TakeMeleeDamage(MoonfallAttributes::MeleeHitDamage("),
                        attack.index("if(bConnected&&bDodgeExecution)"))
        self.assertIn("DodgeExecutionTarget.Reset();", attack)
        opening = self.hero_cpp.split("void AMoonfallHeroPawn::RegisterDodgeExecutionOpening(", 1)[1].split(
            "bool AMoonfallHeroPawn::ApplyMoonfallDodgeOnlyDamageFrom", 1)[0]
        self.assertIn("LastPerfectDodgeRewardAt!=Now", opening)
        self.assertIn("DodgeExecutionTarget=Attacker;", opening)
        self.assertIn("DodgeExecutionUntil=Now+1.25f;", opening)
        self.assertIn("Attacker->bBoss", opening)
        self.assertIn('if (bPerfectDodge) {\n     Hero->RegisterDodgeExecutionOpening(this);', self.enemy_cpp)
        self.assertIn("AlternateExecutionMontages.IsValidIndex(Slot)", self.hero_cpp)
        self.assertIn("TArray<TObjectPtr<UAnimMontage>> AlternateExecutionMontages;", self.hero_h)

    def test_finisher_rewards_and_callbacks_fail_closed(self):
        claim = self.enemy_cpp.split("bool AMoonfallEnemy::TryClaimFinisherReward()", 1)[1].split(
            "void AMoonfallEnemy::BeginFinisherDefeat", 1)[0]
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        start = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[1].split(
            "void AMoonfallHeroPawn::CancelExecutionPresentation()", 1)[0]
        for gate in ("bFinisherRewardClaimed", "!bResolvingDamage", "!HasAuthority()", "Health>0.f"):
            self.assertIn(gate, claim)
        self.assertIn("bFinisherRewardClaimed=true;", claim)
        self.assertLess(register.index("TryClaimFinisherReward()"), register.index("FinisherSequenceCount ="))
        self.assertIn("DefeatedEnemy->GetWorld()!=GetWorld()", register)
        self.assertIn("!FMath::IsFinite(Now)||Now<0.f", register)
        self.assertLess(start.index("ActiveExecutionMontage=Montage;"), start.index("Anim->Montage_Play(Montage,PlaybackRate)"))
        self.assertIn("Epoch!=ExecutionPresentationEpoch", start)
        self.assertIn("Epoch==ExecutionPresentationEpoch", start)

    def test_execution_audio_is_one_shot_and_optional(self):
        cue = self.hero_cpp.split("void AMoonfallHeroPawn::PlayExecutionImpactCue()", 1)[1].split(
            "void AMoonfallHeroPawn::CancelExecutionPresentation()", 1)[0]
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner", 1)[0]
        self.assertLess(cue.index("bExecutionImpactPlayed=true;"), cue.index("TryPlayCombatImpactSound("))
        self.assertIn("if(bExecutionImpactPlayed)return;", cue)
        self.assertIn("GetNetMode()==NM_DedicatedServer", cue)
        self.assertIn("FinisherImpactVolume,", cue)
        shared = self.hero_cpp.split("void AMoonfallHeroPawn::TryPlayCombatImpactSound(",1)[1].split("void AMoonfallHeroPawn::TryPlayEnemyContactFeedback(",1)[0]
        self.assertLess(shared.index("ValidImpactAudio(Volume,Pitch)"),shared.index("UGameplayStatics::PlaySoundAtLocation"))
        self.assertIn("MayPlayExecutionImpactSound(Now,LastEnemyImpactSoundAt)",shared)
        self.assertIn("BossFinisherImpactSound.Get()", cue)
        self.assertIn("ShatterFinisherImpactSound.Get()", cue)
        self.assertIn("Set->ExecutionImpactSounds.IsValidIndex(Slot)", cue)
        self.assertIn("FinisherImpactSounds.IsValidIndex(Slot)", cue)
        self.assertIn("if(IsValid(Sound))", cue)
        self.assertIn("ExecutionSoundPitch(NativeFinisherWeapon,bNativeFinisherBoss)", cue)
        self.assertIn("ExecutionCueDue(Age,Duration,AudioMotion.Impact,bExecutionImpactPlayed)", update)
        self.assertLess(update.index("PlayExecutionImpactCue();"), update.index("Age>=Duration||bReduceMotion"))
        self.assertIn("bExecutionImpactPlayed=true;", update)
        self.assertIn("bExecutionImpactPlayed=false;", self.hero_cpp)

    def test_execution_physical_weapon_and_callback_lifetime(self):
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split("void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertLess(melee.index("const int64 SwingWeaponInstance=WornRuneInstanceIds[0]"), melee.index("InstanceGuard(ContextualFinisherWeaponInstance,SwingWeaponInstance)"))
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertIn("Pending.WeaponCode = bContextual?ContextualFinisherWeaponCode:INDEX_NONE;", register)
        self.assertIn("Pending.WeaponInstance = bContextual?ContextualFinisherWeaponInstance:0;", register)
        self.assertLess(register.index("Pending.WeaponInstance!=WornRuneInstanceIds[0]"), register.index("PendingFinishers.Add(Pending)"))
        start = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[1].split("void AMoonfallHeroPawn::PlayExecutionImpactCue(", 1)[0]
        for guard in ("GetWorld()==PresentationWorld.Get()", "Epoch==ExecutionPresentationEpoch", "Pending.WeaponInstance==WornRuneInstanceIds[0]", "!GetWorld()->IsPaused()"):
            self.assertIn(guard, start)
        self.assertLess(start.index("DefeatedEnemy->BeginFinisherDefeat"), start.index("if(!ContextLive())return;"))
        self.assertLess(start.index("if(!ContextLive())return;"), start.index("NativeFinisherStartedAt="))
        self.assertIn("NativeFinisherWeaponInstance=Pending.WeaponInstance;", start)
        self.assertIn("NativeFinisherWeaponInstance==WornRuneInstanceIds[0]", start)
        self.assertLess(start.index("OnFinisherChain("), start.index("if(ContextLive())"))
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner", 1)[0]
        self.assertIn("NativeFinisherWeaponInstance!=WornRuneInstanceIds[0]", update)
        self.assertIn("Pending.WeaponInstance!=WornRuneInstanceIds[0]", update)
        self.assertIn("SkippedEpoch!=ExecutionPresentationEpoch", update)
        self.assertIn("GetWorld()!=SkippedWorld.Get()", update)

    def test_execution_montage_fits_clock_and_retires_before_next_take(self):
        start = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[1].split("void AMoonfallHeroPawn::PlayExecutionImpactCue(", 1)[0]
        self.assertIn("ExecutionMontageRate(Candidate->GetPlayLength(),Candidate->RateScale,NativeFinisherDuration)", start)
        self.assertIn("if(Rate<=0.f)return;", start)
        self.assertIn("if(ExecutionAlternateNext[VariantSlot])TryTake(Alternate,true);", start)
        self.assertLess(start.index("TryTake(Primary,true);"), start.index("TryTake(FinisherMontages["))
        self.assertIn("else if(bWeaponTake&&VariantSlot>=0)", start)
        policy = (ROOT / "MoonfallOmniattack.h").read_text(encoding="utf-8")
        rate = policy.split("inline float ExecutionMontageRate(", 1)[1].split("\n}", 1)[0]
        for guard in ("!std::isfinite(Length)", "!std::isfinite(AssetRate)", "!std::isfinite(Duration)", "Length<=0.f", "AssetRate<=0.f", "Duration<=0.f", "(Length/Duration)/AssetRate", "Rate>=0.65f&&Rate<=1.75f"):
            self.assertIn(guard, rate)
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner", 1)[0]
        retire = update.split("const uint32 RetireEpoch=", 1)[1].split("while(Age>=Duration", 1)[0]
        self.assertLess(retire.index("ActiveExecutionMontage.Reset();"), retire.index("Anim->Montage_Stop("))
        self.assertIn("RetireEpoch!=ExecutionPresentationEpoch", retire)
        self.assertIn("GetWorld()!=RetireWorld.Get()", retire)
        self.assertIn("bReduceMotion&&ActiveExecutionMontage.IsValid()", update)

    def test_execution_queue_admits_only_reachable_playback_slots(self):
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        self.assertLess(register.index("DefeatedEnemy->SetFinisherDefeatWeapon(Pending.WeaponStyle);"), register.index("if (IsFinisherPresentationBlocked()"))
        self.assertIn("float Wait=FMath::Max(0.f,ActiveDuration-(Now-NativeFinisherStartedAt));", register)
        self.assertIn("CanQueueExecution(Now-Queued.RequestedAt+Wait)", register)
        self.assertIn("Wait+=MoonfallOmniattack::ExecutionMotion(Queued.Style,Queued.WeaponStyle,Queued.bBoss,bReduceMotion).Duration;", register)
        self.assertIn("PendingFinishers.Num()<MaxPendingFinishers&&MoonfallOmniattack::CanQueueExecution(Wait)", register)
        self.assertLess(register.index("FinisherManaRestore"), register.index("CanQueueExecution(Wait)"))
        self.assertIn("else if(IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Style);", register)
        policy = (ROOT / "MoonfallOmniattack.h").read_text(encoding="utf-8")
        self.assertIn("ExecutionReplayWindow=1.55f", policy)
        self.assertIn("std::isfinite(Wait)&&Wait>=0.f&&Wait<=ExecutionReplayWindow", policy)
        self.assertIn("return CanQueueExecution(Age)", policy)
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner", 1)[0]
        self.assertIn("!FMath::IsFinite(Age)||!FMath::IsFinite(Duration)||Duration<=0.f", update)
        self.assertIn("Pending.Enemy->GetWorld()!=GetWorld()", update)

    def test_execution_transitions_preserve_live_combat_and_spell_presentation(self):
        guard = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()",1)[1].split("void AMoonfallHeroPawn::EndGuard()",1)[0]
        self.assertLess(guard.index("!FMath::IsFinite(NextParryAt)"), guard.index("CancelExecutionPresentation();"))
        self.assertLess(guard.index("CancelExecutionPresentation();"), guard.index("bGuarding = true;"))
        self.assertIn("GetController()!=GuardController.Get()", guard)
        jump = self.hero_cpp.split("void AMoonfallHeroPawn::TryJump()",1)[1].split("void AMoonfallHeroPawn::MoveForward(",1)[0]
        self.assertLess(jump.index("if(CanJump())"), jump.index("CancelExecutionPresentation();"))
        self.assertLess(jump.index("CancelExecutionPresentation();"), jump.index("Jump();"))
        self.assertIn("GetController()!=JumpController.Get()", jump)
        for method,boundary in (("PossessedBy","Super::PossessedBy(NewController)"),("UnPossessed","Super::UnPossessed()")):
            body = self.hero_cpp.split("void AMoonfallHeroPawn::"+method+"(",1)[1].split("\n}",1)[0]
            self.assertLess(body.index("CancelExecutionPresentation();"), body.index(boundary))
        travel = self.hero_cpp.split("bool AMoonfallHeroPawn::TeleportTo(",1)[1].split("\n}",1)[0]
        self.assertLess(travel.index("if(bIsATest)return Super::TeleportTo"), travel.index("CancelExecutionPresentation();"))
        self.assertLess(travel.index("CancelExecutionPresentation();"), travel.rindex("return Super::TeleportTo"))
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(",1)[1].split("void AMoonfallHeroPawn::CastLeft()",1)[0]
        for token in ("WornRuneInstanceIds[0]==CastWeaponInstance","GetWorld()==CastWorld.Get()","!GetWorld()->IsPaused()","!IsFinisherPresentationBlocked()"):
            self.assertIn(token,cast)
        self.assertIn("ActiveExecutionMontage.IsValid()||PendingFinishers.Num()>0",cast)
        self.assertIn("&& !ExecutionOwnsPresentation() && HitComboStage",cast)
        self.assertIn("&&CastPresentationLive()&&!ExecutionOwnsPresentation()",cast)
        self.assertIn("if(AuthoredCastBurst.IsValid()&&!CastBurstSocket.IsNone()&&CastPresentationLive()",cast)

    def test_execution_victim_profiles_and_interrupt_settle(self):
        policy = (ROOT / "MoonfallOmniattack.h").read_text(encoding="utf-8")
        self.assertIn("ExecutionVictimStyle(1).Side<0.f&&ExecutionVictimStyle(3).Side>0.f", policy)
        self.assertIn("ExecutionVictimStyle(5).Drop>ExecutionVictimStyle(2).Drop", policy)
        release = self.enemy_cpp.split("void AMoonfallEnemy::ReleaseFinisherDefeat()",1)[1].split("void AMoonfallEnemy::TickDefeatAnimation(",1)[0]
        for guard in ("Health>0.f","!IsActorTickEnabled()","DefeatReleaseAt>=0.f","Now-DefeatAnimationStartedAt>=0.95f"):
            self.assertIn(guard,release)
        self.assertLess(release.index("DefeatReleaseRotation=Rotation;"),release.index("DefeatReleaseAt=Now;"))
        self.assertLess(release.index("DefeatReleaseLocation=Location;"),release.index("DefeatReleaseAt=Now;"))
        self.assertNotIn("SetLifeSpan(",release)
        defeat = self.enemy_cpp.split("void AMoonfallEnemy::TickDefeatAnimation(",1)[1].split("bool AMoonfallEnemy::HasLiveEncounterParent",1)[0]
        self.assertIn("ExecutionVictimStyle(DefeatAnimationStyle)",defeat)
        self.assertIn("bBoss?0.45f:(bElite?0.75f:1.f)",defeat)
        self.assertIn("ExecutionCollapse(ReleaseAge,0.f,0.22f)",defeat)
        self.assertIn("FQuat::Slerp(DefeatReleaseRotation.Quaternion(),Final.Quaternion(),Blend)",defeat)
        self.assertIn("FMath::Lerp(DefeatReleaseLocation-DefeatBodyLocation,FinalOffset,Blend)",defeat)
        self.assertIn("bSettled=ReleaseAge>=0.22f",defeat)
        self.assertNotIn("SetActorLocation(",defeat)
        self.assertNotIn("SetRelativeScale",defeat)
        start = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(",1)[1].split("void AMoonfallHeroPawn::PlayExecutionImpactCue(",1)[0]
        self.assertIn("ActiveExecutionVictim=Pending.Enemy;",start)
        cancel = self.hero_cpp.split("void AMoonfallHeroPawn::CancelExecutionPresentation()",1)[1].split("void AMoonfallHeroPawn::UpdateNativeFinisher(",1)[0]
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(",1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner",1)[0]
        for body in (cancel,update):
            self.assertLess(body.index("ActiveExecutionVictim.Reset();"),body.index("Enemy->ReleaseFinisherDefeat();"))

    def test_execution_weapon_impact_profiles_are_bounded_and_contact_anchored(self):
        policy = (ROOT / "MoonfallOmniattack.h").read_text(encoding="utf-8")
        profile = policy.split("inline constexpr FExecutionImpactProfile ExecutionImpactProfile(",1)[1].split("\n}",1)[0]
        for weapon in range(1,8):
            self.assertIn("Weapon=="+str(weapon)+"?FExecutionImpactProfile",profile)
        self.assertIn("ExecutionImpactProfile(Weapon).Pitch",policy)
        self.assertIn("Contact*Contact*(3.f-2.f*Contact)",policy)
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(",1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner",1)[0]
        self.assertIn("ExecutionImpactProfile(NativeFinisherWeapon)",update)
        self.assertIn("ExecutionTrailContact(Age,Motion.Duration*Motion.Impact,Motion.Duration)",update)
        self.assertIn("FMath::Lerp(SweepCenter,ContactCenter,ContactBlend*0.75f)",update)
        self.assertIn("BladeLength * ImpactProfile.Secondary * Envelope",update)
        self.assertIn("0.055f*ImpactProfile.Thickness",update)
        self.assertIn("FLinearColor(ImpactProfile.R,ImpactProfile.G,ImpactProfile.B)",update)
        self.assertIn("FMath::Min(2900.f,",update)
        self.assertIn("FinisherFlash->SetVisibility(Contact>0.f)",update)
        self.assertNotIn("SetActorLocation(",update)
        constructor = self.hero_cpp.split("FinisherSlashA = CreateDefaultSubobject",1)[1].split("void AMoonfallHeroPawn::CacheStartingSanctuaryAnchor",1)[0]
        for token in ("Slash->SetGenerateOverlapEvents(false)","Slash->SetCanEverAffectNavigation(false)","Slash->SetAbsolute(true,true,true)","FinisherFlash->SetAbsolute(true,true,true)"):
            self.assertIn(token,constructor)

    def test_execution_expired_montage_and_replay_ownership(self):
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(",1)[1].split("void AMoonfallHeroPawn::StartFinisherPresentation(",1)[0]
        self.assertIn("||ActiveExecutionMontage.IsValid()) {",register)
        self.assertLess(register.index("||ActiveExecutionMontage.IsValid()) {"),register.index("PendingFinishers.Add(Pending)"))
        self.assertIn("GetWorld()->IsPaused()||bRespawnInProgress||bWorldProgressLoadInProgress",register)
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(",1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner",1)[0]
        self.assertIn("GetWorld()->IsPaused()||bRespawnInProgress||bWorldProgressLoadInProgress",update)
        self.assertLess(update.index("if(Age>=Duration)ActiveExecutionVictim.Reset();"),update.index("while(Age>=Duration&&PendingFinishers.Num()>0)"))
        replay = update.split("const uint32 ExpectedEpoch=ExecutionPresentationEpoch+1u;",1)[1]
        self.assertLess(replay.index("StartFinisherPresentation(Pending);"),replay.index("ExpectedEpoch!=ExecutionPresentationEpoch"))
        self.assertLess(replay.index("ExpectedEpoch!=ExecutionPresentationEpoch"),replay.index("Age=Now-NativeFinisherStartedAt"))
        self.assertIn("GetWorld()!=ReplayWorld.Get()",replay)
        self.assertIn("!IsValid(FinisherSlashA)||!IsValid(FinisherSlashB)||!IsValid(FinisherFlash)",replay)

    def test_execution_contact_feedback_independent_of_optional_audio(self):
        cue = self.hero_cpp.split("void AMoonfallHeroPawn::PlayExecutionImpactCue()",1)[1].split("void AMoonfallHeroPawn::CancelExecutionPresentation()",1)[0]
        self.assertLess(cue.index("bExecutionImpactPlayed=true;"),cue.index("MoonfallImpactFeedback::ExecutionContact("))
        self.assertIn("!IsLocallyControlled()",cue)
        self.assertLess(cue.index("OnExecutionContact("),cue.index("TryPlayCombatImpactSound("))
        self.assertLess(cue.index("ContactEpoch!=ExecutionPresentationEpoch"),cue.index("TryPlayCombatImpactSound("))
        self.assertLess(cue.index("ContactFXEpoch!=SpellFXEpoch"),cue.index("TryPlayBoundedSpellFX("))
        self.assertNotIn("UGameplayStatics::PlaySoundAtLocation",cue)
        self.assertIn("bNativeFinisherShatter,bReduceMotion,false",cue)
        self.assertIn("void OnExecutionContact(",self.hero_h)
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(",1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner",1)[0]
        self.assertLess(update.index("PlayExecutionImpactCue();"),update.index("CueEpoch!=ExecutionPresentationEpoch"))
        self.assertLess(update.index("CueEpoch!=ExecutionPresentationEpoch"),update.index("const float T = FMath::Clamp(Age / Duration"))
        self.assertIn("GetWorld()!=CueWorld.Get()",update)

    def test_elemental_execution_provenance_and_presentation(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(",1)[1].split("void AMoonfallHeroPawn::CastLeft()",1)[0]
        primary = cast.split("const float HealthBeforeSpell = Enemy->Health;",1)[1].split("const auto TargetUsable",1)[0]
        self.assertIn("SchoolGuard(ContextualFinisherSchool,bEligibleSpell?School:INDEX_NONE)",primary)
        self.assertIn("SecondaryGuard(bContextualFinisherSecondary,false)",primary)
        self.assertLess(primary.index("InstanceGuard(ContextualFinisherWeaponInstance,CastWeaponInstance)"),primary.index("Enemy->TakeSpellDamage("))
        splash = cast.split("for(const auto& Contact:SplashContacts)",1)[1]
        self.assertLess(splash.index("TargetGuard(ContextualFinisherTarget,Contact.Target)"),splash.index("Extra->TakeSpellDamage(Damage)"))
        self.assertLess(splash.index("SecondaryGuard(bContextualFinisherSecondary,true)"),splash.index("Extra->TakeSpellDamage(Damage)"))
        self.assertIn("PeriodicSchoolGuard(PeriodicExecutionSchool,VictorySchool)",self.enemy_cpp)
        self.assertIn("return bPeriodicDamageHit?PeriodicExecutionSchool:INDEX_NONE",self.enemy_h)
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(",1)[1].split("void AMoonfallHeroPawn::StartFinisherPresentation(",1)[0]
        self.assertIn("DefeatedEnemy->GetPeriodicExecutionSchool()",register)
        self.assertIn("Pending.School = bContextual?ContextualFinisherSchool:(PeriodicStyle>0?PeriodicSchool:INDEX_NONE)",register)
        self.assertIn("Pending.bSecondary = bContextual?bContextualFinisherSecondary:PeriodicStyle>0",register)
        start = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(",1)[1].split("void AMoonfallHeroPawn::PlayExecutionImpactCue(",1)[0]
        self.assertIn("NativeFinisherSchool=Pending.School;",start)
        self.assertIn("!bReduceMotion&&GetMesh()&&NativeFinisherSchool==INDEX_NONE",start)
        self.assertIn("OnSpellExecutionStarted(NativeFinisherSchool",start)
        cue = self.hero_cpp.split("void AMoonfallHeroPawn::PlayExecutionImpactCue()",1)[1].split("void AMoonfallHeroPawn::CancelExecutionPresentation()",1)[0]
        self.assertIn("OnSpellExecutionContact(NativeFinisherSchool",cue)
        self.assertIn("SpellFinisherImpactSounds.IsValidIndex(NativeFinisherSchool)",cue)
        self.assertIn("NativeFinisherSchool==INDEX_NONE&&FinisherImpactSounds.IsValidIndex(Slot)",cue)
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(",1)[1].split("AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner",1)[0]
        element = update.split("if(NativeFinisherSchool!=INDEX_NONE){",1)[1].split("// Snapshot facing",1)[0]
        for token in ("FinisherSlashA->SetHiddenInGame(true)","FinisherSlashB->SetHiddenInGame(true)","FLinearColor(Element.R,Element.G,Element.B)","FinisherFlash->SetVisibility(ContactBlend>0.f)","return;"):
            self.assertIn(token,element)

    def test_execution_impact_clock_is_shared(self):
        start = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[1].split(
            "void AMoonfallHeroPawn::CancelExecutionPresentation()", 1)[0]
        defeat = self.enemy_cpp.split("void AMoonfallEnemy::TickDefeatAnimation(", 1)[1].split(
            "bool AMoonfallEnemy::HasLiveEncounterParent", 1)[0]
        self.assertLess(start.index("SetFinisherDefeatWeapon(Pending.WeaponStyle)"), start.index("BeginFinisherDefeat(Pending.Style)"))
        self.assertIn("ExecutionImpactSeconds(DefeatAnimationStyle,DefeatExecutionWeapon,bBoss)", defeat)
        self.assertIn("ExecutionContact(Age,Impact,0.14f)", defeat)
        self.assertIn("ExecutionCollapse(Age,Impact,0.95f)", defeat)
        self.assertIn("ExecutionContact(Age,Motion.Duration*Motion.Impact", self.hero_cpp)
        self.assertIn("FinisherFlash->SetWorldLocation(NativeFinisherTarget+FVector::UpVector*65.f)", self.hero_cpp)

    def test_execution_variants_and_live_action_priority(self):
        start = self.hero_cpp.split("void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[1].split(
            "void AMoonfallHeroPawn::CancelExecutionPresentation()", 1)[0]
        cancel = self.hero_cpp.split("void AMoonfallHeroPawn::CancelExecutionPresentation()", 1)[1].split(
            "void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[0]
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner", 1)[0]
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "float AMoonfallHeroPawn::GetParryCounterRemaining()", 1)[0]
        self.assertIn("ExecutionVariantSlot(NativeFinisherWeapon,NativeFinisherStyle)", start)
        self.assertIn("ExecutionAlternateNext[VariantSlot]=!ExecutionAlternateNext[VariantSlot]", start)
        self.assertIn("NativeFinisherWeaponCode==GetEquipmentSlotCode(0)", start)
        self.assertLess(cancel.index("ActiveExecutionMontage.Reset();"), cancel.index("Anim->Montage_Stop("))
        self.assertLess(cancel.index("PendingFinishers.Reset();"), cancel.index("WaitingEnemy->BeginFinisherDefeat"))
        self.assertIn("ExecutionTravelSafe(FVector::DistSquared(GetActorLocation(),NativeFinisherOrigin))", update)
        self.assertIn("Pending.WeaponCode!=GetEquipmentSlotCode(0)", update)
        self.assertLess(melee.index("if (Stamina < Cost) return;"), melee.index("CancelExecutionPresentation();"))
        self.assertLess(melee.index("CancelExecutionPresentation();"), melee.index("Stamina = FMath::Clamp(Stamina - Cost"))
        self.assertLess(dodge.index("if (Now < NextDodgeAt || Now < DamageImmunityUntil)"), dodge.index("CancelExecutionPresentation();"))
        self.assertLess(dodge.index("CancelExecutionPresentation();"), dodge.index("LaunchCharacter("))
        self.assertIn("CancelExecutionPresentation();", self.hero_cpp.split("if (DamageTaken > 0.f)", 1)[1].split("if (Health <= 0.f)", 1)[0])

    def test_contextual_execution_replay_and_accessibility(self):
        register = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::StartFinisherPresentation(", 1)[0]
        update = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner", 1)[0]
        blocked = self.hero_cpp.split("bool AMoonfallHeroPawn::IsFinisherPresentationBlocked() const", 1)[1].split(
            "int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[0]
        for menu in ("bAtlasOpen", "bTalentWebOpen", "bSpellBookOpen", "bQuestLogOpen", "bResidentContextOpen", "bCelestialWaitOpen", "IsRunePanelOpen()"):
            self.assertIn(menu, blocked)
        self.assertIn("CanReplayExecution(0.f,0.0", register)
        self.assertIn("CanReplayExecution(Now-Pending.RequestedAt", update)
        self.assertIn("FVector::DistSquared(Position,Pending.RequestedOrigin)", update)
        self.assertIn("FVector::DistSquared(Position,Pending.Target)", update)
        self.assertIn("ActiveExecutionMontage.Reset();", update)
        self.assertIn("Anim->Montage_Stop(0.08f,Montage)", update)
        self.assertIn("NativeFinisherStartedAt=-100.f;", update)
        self.assertIn("TArray<TObjectPtr<UAnimMontage>> ExecutionMontages;", self.hero_h)
        self.assertIn("const int32 Slot=NativeFinisherStyle-1;", self.hero_cpp)
        self.assertIn("Set->ExecutionMontages.IsValidIndex(Slot)", self.hero_cpp)
        self.assertIn("OnContextualExecution(NativeFinisherStyle,NativeFinisherWeapon", self.hero_cpp)

    def test_finisher_direction_is_locked_to_killed_target(self):
        self.assertIn("FVector NativeFinisherOrigin = FVector::ZeroVector;", self.hero_h)
        self.assertIn("FVector NativeFinisherForward = FVector::ForwardVector;", self.hero_h)
        self.assertIn("int32 NativeFinisherStyle = 1;", self.hero_h)
        self.assertIn("bool bNativeFinisherBoss = false;", self.hero_h)
        combo = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[0]
        self.assertIn("NativeFinisherStyle=FMath::Clamp(Pending.Style,1,5);", combo)
        self.assertIn("NativeFinisherForward=(NativeFinisherTarget-NativeFinisherOrigin).GetSafeNormal2D();", combo)
        native = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience(", 1)[0]
        self.assertIn("const FVector Origin = NativeFinisherOrigin;", native)
        self.assertIn("const FVector Forward = NativeFinisherForward;", native)
        self.assertIn("FMath::Clamp(NativeFinisherStyle, 1, 5)", native)
        self.assertNotIn("(NativeFinisherTarget - Origin).GetSafeNormal2D()", native)
        self.assertNotIn("FMath::Clamp(FinisherChainCount, 1, 5)", native)

    def test_builtin_five_style_finisher_visuals_require_no_animation_assets(self):
        hero_ctor = self.hero_cpp.split("AMoonfallHeroPawn::AMoonfallHeroPawn()", 1)[1].split(
            "void AMoonfallHeroPawn::BeginPlay()", 1)[0]
        self.assertIn('CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FinisherSlashA"))', hero_ctor)
        self.assertIn('CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FinisherSlashB"))', hero_ctor)
        self.assertIn('CreateDefaultSubobject<UPointLightComponent>(TEXT("FinisherFlash"))', hero_ctor)
        self.assertIn('/Engine/BasicShapes/Cube.Cube', hero_ctor)
        self.assertIn("ECollisionEnabled::NoCollision", hero_ctor)
        self.assertIn("UpdateNativeFinisher(DeltaSeconds);", self.hero_cpp)
        native = self.hero_cpp.split("void AMoonfallHeroPawn::UpdateNativeFinisher(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience(", 1)[0]
        self.assertIn("const int32 Style = FMath::Clamp(NativeFinisherStyle, 1, 5);", native)
        self.assertIn("const FVector Origin = NativeFinisherOrigin;", native)
        self.assertIn("const FVector Forward = NativeFinisherForward;", native)
        self.assertIn("bNativeFinisherBoss ? 3.2f", native)
        self.assertIn("bNativeFinisherBoss?2600.f:1800.f", native)
        self.assertIn("FinisherSlashA->SetWorldLocationAndRotation", native)
        self.assertIn("FinisherSlashB->SetWorldLocationAndRotation", native)
        self.assertIn("FinisherFlash->SetIntensity", native)
        self.assertIn("bReduceMotion?0.22f:NativeFinisherDuration", native)
        self.assertIn("FinisherSlashA->SetHiddenInGame(bReduceMotion);", native)
        self.assertIn("OnFinisherChain(Pending.ChainStep,Pending.bShatter,Pending.bBoss);", self.hero_cpp)
        self.assertIn("void TickDefeatAnimation(float DeltaSeconds);", self.enemy_h)
        defeat = self.enemy_cpp.split("void AMoonfallEnemy::TickDefeatAnimation(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[0]
        self.assertIn("MoonfallOmniattack::ExecutionMotion(DefeatAnimationStyle,DefeatExecutionWeapon,bBoss,false)", defeat)
        self.assertIn("Body->SetRelativeRotation", defeat)
        self.assertNotIn("Body->SetRelativeScale3D", defeat)
        self.assertNotIn("SetActorLocation(", defeat)
        self.assertIn("Body->SetRelativeLocation(DefeatBodyLocation+Offset);", defeat)
        self.assertIn("if (Health <= 0.f) {", self.enemy_cpp)
        self.assertIn("TickDefeatAnimation(DeltaSeconds);", self.enemy_cpp)
        self.assertNotIn("SetActorHiddenInGame(true);", self.enemy_cpp)
        self.assertNotIn("SHATTER KO", self.hud)
        self.assertNotIn("KO -%.0f", self.hud)

    def test_chainable_finisher_montages_and_no_ko_text(self):
        self.assertIn("TArray<TObjectPtr<UAnimMontage>> FinisherMontages;", self.hero_h)
        self.assertIn("float FinisherChainWindowSeconds = 4.f;", self.hero_h)
        self.assertIn("int32 FinisherChainCount = 0;", self.hero_h)
        self.assertIn("int32 RegisterFinisherKill(bool bShatterKill, bool bBossKill, FVector DefeatedLocation, AMoonfallEnemy* DefeatedEnemy);", self.hero_h)
        self.assertIn("void OnFinisherChain(int32 ChainStep, bool bShatterKill, bool bBossKill);", self.hero_h)
        combo = self.hero_cpp.split("int32 AMoonfallHeroPawn::RegisterFinisherKill(", 1)[1].split(
            "void AMoonfallHeroPawn::AwardExperience(", 1)[0]
        self.assertIn("FMath::Clamp(FinisherChainWindowSeconds, 0.5f, 10.f)", combo)
        self.assertIn("FMath::Min(FinisherSequenceCount + 1, 1000000) : 1", combo)
        self.assertIn("FinisherChainCount = FMath::Min(FinisherSequenceCount, 5);", combo)
        self.assertIn("const int32 ChainStep = (FinisherSequenceCount - 1) % 5 + 1;", combo)
        self.assertIn("NativeFinisherStartedAt=GetWorld()->GetTimeSeconds();", combo)
        self.assertIn("NativeFinisherTarget=Pending.Target;", combo)
        self.assertIn("NativeFinisherOrigin=GetActorLocation();", combo)
        self.assertIn("NativeFinisherForward=(NativeFinisherTarget-NativeFinisherOrigin).GetSafeNormal2D();", combo)
        self.assertIn("NativeFinisherStyle=FMath::Clamp(Pending.Style,1,5);", combo)
        self.assertIn("bNativeFinisherBoss=Pending.bBoss;", combo)
        self.assertIn("!bReduceMotion&&GetMesh()", combo)
        self.assertIn("Anim->Montage_Play(Montage,PlaybackRate)", combo)
        self.assertIn("OnFinisherChain(Pending.ChainStep,Pending.bShatter,Pending.bBoss);", combo)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(", 1)[0]
        self.assertIn("Hero->RegisterFinisherKill(bLastHitWasShatter, bBoss, GetActorLocation(), this)", damage)
        self.assertNotIn("SHATTER KO", self.hud)
        self.assertNotIn("KO -%.0f", self.hud)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_killing_hit_keeps_damage_text_and_defeat_rewards_one_shot(self):
        self.assertIn("bool bKillingBlow = false;", self.enemy_h)
        self.assertIn("void OnEnemyDefeated(bool bKillingBlowWasShatter);", self.enemy_h)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(", 1)[0]
        self.assertIn("if (!FMath::IsFinite(Amount) || Amount <= 0.f || Health <= 0.f) return;", damage)
        self.assertIn("Entry.bKillingBlow = Health <= 0.f;", damage)
        self.assertIn("OnEnemyDefeated(bLastHitWasShatter);", damage)
        self.assertIn("DefeatAnimationStartedAt = -100.f;", damage)
        self.assertIn("SetLifeSpan(9.5f);", damage)
        self.assertLess(damage.index("Entry.bKillingBlow = Health <= 0.f;"), damage.index("if (Health <= 0.0f) {"))
        self.assertLess(damage.index("SetActorEnableCollision(false);"), damage.index("OnEnemyDefeated(bLastHitWasShatter);"))
        self.assertLess(damage.index("OnEnemyDefeated(bLastHitWasShatter);"), damage.index("Hero->AwardExperience"))
        self.assertLess(damage.index("SetLifeSpan(9.5f);"), damage.index("Hero->RegisterFinisherKill("))
        self.assertNotIn('TEXT("SHATTER KO -%.0f")', self.hud)
        self.assertNotIn('TEXT("KO -%.0f")', self.hud)
        self.assertIn('FString::Printf(TEXT("-%.0f"), Hit.Amount)', self.hud)
        self.assertIn("Hero->RegisterFinisherKill(bLastHitWasShatter, bBoss, GetActorLocation(), this)", damage)
        self.assertIn("VisibleDamageNumbers < 32", self.hud)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_rapid_hits_keep_independent_bounded_damage_labels(self):
        self.assertIn("static constexpr int32 DamageHistorySize = 4;", self.enemy_h)
        self.assertIn("FRecentDamageHit DamageHistory[DamageHistorySize];", self.enemy_h)
        self.assertIn("int32 NextDamageHistorySlot = 0;", self.enemy_h)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(", 1)[0]
        self.assertIn("if (ActualDamage > 0.f && FMath::IsFinite(ActualDamage) && GetWorld())", damage)
        self.assertIn("FRecentDamageHit& Entry = DamageHistory[NextDamageHistorySlot];", damage)
        self.assertIn("Entry.Amount = ActualDamage;", damage)
        self.assertIn("Entry.Time = LastHitTime;", damage)
        self.assertIn("Entry.bShatter = bLastHitWasShatter;", damage)
        self.assertIn("NextDamageHistorySlot = (NextDamageHistorySlot + 1) % DamageHistorySize;", damage)
        self.assertIn("Slot < AMoonfallEnemy::DamageHistorySize && VisibleDamageNumbers < 32", self.hud)
        self.assertIn("const AMoonfallEnemy::FRecentDamageHit& Hit = Enemy->DamageHistory[Slot];", self.hud)
        self.assertIn("const float Age = WorldTime - Hit.Time;", self.hud)
        self.assertIn("!FMath::IsFinite(Hit.Amount) || Hit.Amount <= 0.f", self.hud)
        self.assertIn("Screen.X + HorizontalOffset", self.hud)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_shatter_finisher_has_distinct_floating_damage_feedback(self):
        self.assertIn("bool bLastHitWasShatter = false;", self.enemy_h)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(", 1)[0]
        self.assertIn("bLastHitWasShatter = bShatterFinisher && ActualDamage > 0.f;", damage)
        self.assertLess(damage.index("const float ActualDamage ="),
                        damage.index("bLastHitWasShatter = bShatterFinisher"))
        self.assertIn("const bool bShatter = Hit.bShatter;", self.hud)
        self.assertIn('FString::Printf(TEXT("SHATTER -%.0f"), Hit.Amount)', self.hud)
        self.assertIn('FString::Printf(TEXT("-%.0f"), Hit.Amount)', self.hud)
        self.assertIn("(bShatter ? 1.55f : 1.3f) * Hero->CombatTextScale", self.hud)
        self.assertIn("VisibleDamageNumbers < 32", self.hud)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_shatter_finisher_expires_and_phase_transition_preserves_stagger(self):
        self.assertIn("float PosturePressureRecoveryDelaySeconds = 3.f;", self.enemy_h)
        self.assertIn("int32 PostureBreakCount = 0;", self.enemy_h)
        self.assertIn("void OnShatterFinisher(float DamageDealt);", self.enemy_h)
        posture = self.enemy_cpp.split("void AMoonfallEnemy::ApplyPostureDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::TakeSpellDamage", 1)[0]
        self.assertIn("PostureBreakCount = FMath::Min(PostureBreakCount + 1, 100000);", posture)
        self.assertIn("FMath::Clamp(PosturePressureRecoveryDelaySeconds, 0.f, 5.f)", posture)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[0]
        self.assertIn("if (bShatterFinisher && ActualDamage > 0.f)", damage)
        self.assertIn("OnShatterFinisher(ActualDamage);", damage)
        self.assertIn("NextAttackAt = MoonfallBossPhase::RecoveryDeadline(Now,NextAttackAt,PostureBrokenUntil);", damage)
        policy = (ROOT / "MoonfallBossPhasePolicy.h").read_text(encoding="utf-8")
        self.assertIn("TransitionSeconds=1.5f", policy)
        self.assertIn("Existing>Result", policy)
        self.assertIn("PostureUntil+0.35f", policy)
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("if (bPostureFinisherAvailable && Now >= PostureBrokenUntil)", tick)
        self.assertIn("bPostureFinisherAvailable = false;", tick)
        self.assertLess(tick.index("if (bPostureFinisherAvailable && Now >= PostureBrokenUntil)"),
                        tick.index("const bool Staggered = Now < HitReactionEndsAt;"))
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_enemy_posture_break_pressure_and_vulnerability(self):
        self.assertIn("float MaxPosture = 100.f;", self.enemy_h)
        self.assertIn("float ParryPostureDamage = 40.f;", self.enemy_h)
        self.assertIn("float SpellPostureScale = 0.3f;", self.enemy_h)
        self.assertIn("float BrokenPostureDamageMultiplier = 1.35f;", self.enemy_h)
        self.assertIn("void OnPostureBroken(float VulnerabilitySeconds);", self.enemy_h)
        self.assertIn("void OnPostureChanged(float CurrentPosture, float MaximumPosture);", self.enemy_h)
        posture = self.enemy_cpp.split("void AMoonfallEnemy::ApplyPostureDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::TakeSpellDamage", 1)[0]
        self.assertIn("!FMath::IsFinite(Amount) || Amount <= 0.f", posture)
        self.assertIn("if (Now < PostureBrokenUntil || Now < NextPostureBreakAllowedAt) return;", posture)
        self.assertIn("Posture = FMath::Clamp(Posture + Amount, 0.f, MaxPosture);", posture)
        self.assertIn("PostureRecoveryStartsAt = Now + (FMath::IsFinite(PosturePressureRecoveryDelaySeconds)", posture)
        self.assertIn("const float VulnerabilitySeconds = bBoss ? 1.5f : (bElite ? 2.f : 2.5f);", posture)
        self.assertIn("HitReactionEndsAt = FMath::Max(HitReactionEndsAt, PostureBrokenUntil);", posture)
        self.assertIn("WindupEndsAt = -1.f;", posture)
        self.assertIn("bComboSecondHitPending = false;", posture)
        self.assertIn("OnPostureBroken(VulnerabilitySeconds);", posture)
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::Tick(", 1)[0]
        self.assertIn("Now < PostureBrokenUntil", damage)
        self.assertIn("bPostureExposed ? ExposureMultiplier : 1.f", damage)
        self.assertIn("ApplyPostureDamage(ActualDamage * FMath::Clamp(SpellPostureScale, 0.f, 2.f))", damage)
        self.assertIn("HitReactionEndsAt = FMath::Max(HitReactionEndsAt, LastHitTime + 0.22f);", damage)
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("Now >= PostureRecoveryStartsAt", tick)
        self.assertIn("OnPostureChanged(Posture, MaxPosture);", tick)
        parry = self.enemy_cpp.split("if (bParried) {", 1)[1].split("} else {", 1)[0]
        self.assertIn("ApplyPostureDamage(FMath::Max(0.f, ParryPostureDamage));", parry)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_perfect_parry_reaction_feedback_is_one_shot(self):
        self.assertIn("void OnPerfectParried(float StaggerSeconds);", self.enemy_h)
        self.assertIn("const float ParryStaggerSeconds = bBoss ? 0.45f : 0.75f;", self.enemy_cpp)
        self.assertIn("OnPerfectParried(ParryStaggerSeconds);", self.enemy_cpp)
        parry_branch = self.enemy_cpp.split("if (bParried) {", 1)[1].split("} else {", 1)[0]
        self.assertIn("OnPerfectParried(ParryStaggerSeconds);", parry_branch)
        self.assertIn("#if ENABLE_DRAW_DEBUG", parry_branch)
        self.assertIn("FColor::Cyan", parry_branch)

    def test_perfect_parry_staggers_attacker_and_breaks_combo(self):
        self.assertIn("bool ApplyMoonfallDamageFrom(float Amount, const FVector& SourceLocation)", self.hero_h)
        self.assertIn("TGuardValue<bool> ParryResultGuard(bLastIncomingHitParried, false);", self.hero_cpp)
        self.assertIn("bLastIncomingHitParried = bHasIncomingDamageSource;", self.hero_cpp)
        self.assertIn("return bLastIncomingHitParried;", self.hero_cpp)
        self.assertIn("const bool bParried = bDodgeOnlyStrike", self.enemy_cpp)
        self.assertIn("HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + ParryStaggerSeconds);", self.enemy_cpp)
        self.assertIn("NextAttackAt = FMath::Max(NextAttackAt, HitReactionEndsAt + 0.35f);", self.enemy_cpp)
        self.assertIn("bComboSecondHitPending = false;", self.enemy_cpp)
        self.assertIn("if (bParried)", self.enemy_cpp)

    def test_guard_only_catches_front_facing_enemy_strikes(self):
        self.assertIn("ApplyMoonfallDamageFrom(float Amount, const FVector& SourceLocation)", self.hero_h)
        self.assertIn("Hero->ApplyMoonfallDamageFromMeasured(", self.enemy_cpp)
        self.assertIn("GetActorLocation());", self.enemy_cpp)
        self.assertIn("const FVector GuardForward = GetActorForwardVector().GetSafeNormal2D();", self.hero_cpp)
        self.assertIn("const FVector ToSource = (IncomingDamageSource - GetActorLocation()).GetSafeNormal2D();", self.hero_cpp)
        self.assertIn("FVector::DotProduct(GuardForward, ToSource) >= 0.258819f", self.hero_cpp)
        self.assertIn("bGuarding && bFrontAttack && !bOptionsOpen", self.hero_cpp)
        self.assertIn("TGuardValue<bool> HasSourceGuard(bHasIncomingDamageSource, true);", self.hero_cpp)

    def test_directional_guard_matches_character_facing_not_camera(self):
        self.assertIn("bOrientRotationToMovement = true", self.hero_cpp)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount) {", 1)[1]
        damage = damage.split("\n}", 1)[0]
        self.assertIn("GetActorForwardVector().GetSafeNormal2D()", damage)
        self.assertNotIn("GetControlRotation().Vector().GetSafeNormal2D()", damage)
        self.assertIn("FVector::DotProduct(GuardForward, ToSource) >= 0.258819f", damage)

    def test_parry_timing_is_bounded_and_environment_cannot_trigger_counter(self):
        self.assertIn("float ParryCooldownSeconds = 0.8f;", self.hero_h)
        self.assertIn("float ParryWindowSeconds = 0.18f;", self.hero_h)
        guard = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        self.assertIn("FMath::IsFinite(ParryWindowSeconds)", guard)
        self.assertIn("FMath::IsFinite(ParryCooldownSeconds)", guard)
        self.assertIn("FMath::Clamp(ParryWindowSeconds, 0.05f, 0.3f)", guard)
        self.assertIn("FMath::Clamp(ParryCooldownSeconds, 0.3f, 2.f)", guard)
        self.assertIn("ParryWindowEndsAt = -1.f;", guard)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("const bool bPerfectParry = !bIncomingDamageDodgeOnly && bGuarding && bHasIncomingDamageSource && bFrontAttack", damage)
        self.assertIn("&& Now <= ParryWindowEndsAt && Now <= NextParryAt;", damage)
        self.assertIn("const bool bFrontAttack = !bHasIncomingDamageSource", damage)
        self.assertLess(damage.index("const bool bFrontAttack ="), damage.index("const bool bPerfectParry ="))
        self.assertIn("const float RequiredGuardCost = bPerfectParry ? 0.f :", damage)
        self.assertIn("HitGuardCost * MoonfallOmniattack::GuardCostScale(GuardAngle);", damage)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_guard_and_parry_share_stamina_without_spending_spell_mana(self):
        self.assertIn("float GuardStaminaCost = 8.f;", self.hero_h)
        self.assertIn("float PerfectParryStaminaReward = 12.f;", self.hero_h)
        guard = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        self.assertIn("!FMath::IsFinite(GuardStaminaCost)", guard)
        self.assertIn("Stamina < GuardStaminaCost", guard)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("Stamina >= RequiredGuardCost", damage)
        self.assertIn("const float RequiredGuardCost = bPerfectParry ? 0.f :", damage)
        self.assertIn("HitGuardCost * MoonfallOmniattack::GuardCostScale(GuardAngle);", damage)
        self.assertIn("const bool bPerfectParry = !bIncomingDamageDodgeOnly && bGuarding && bHasIncomingDamageSource && bFrontAttack", damage)
        self.assertIn("&& Now <= ParryWindowEndsAt && Now <= NextParryAt;", damage)
        self.assertIn("float GuardImpactStaminaScale = 0.15f;", self.hero_h)
        self.assertIn("FMath::IsFinite(GuardImpactStaminaScale)", damage)
        self.assertIn("ArmoredDamage * FMath::Min(GuardImpactStaminaScale, 1.f)", damage)
        self.assertIn("const float HitGuardCost =", damage)
        self.assertLess(damage.index("const float HitGuardCost ="), damage.index("const float RequiredGuardCost ="))
        self.assertLess(damage.index("Stamina >= RequiredGuardCost"), damage.index("Stamina = FMath::Clamp(Stamina - RequiredGuardCost"))
        self.assertLess(damage.index("const bool bPerfectParry"), damage.index("Stamina >= RequiredGuardCost"))
        self.assertIn("Stamina = FMath::Clamp(Stamina - RequiredGuardCost, 0.f, MaxStamina)", damage)
        self.assertIn("StaminaRegenStartsAt = FMath::Max(FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : Now, Now + 0.8f);", damage)
        self.assertIn("FMath::IsFinite(PerfectParryStaminaReward)", damage)
        self.assertIn("Stamina + PerfectParryStaminaReward", damage)
        self.assertIn("if (Stamina < GuardStaminaCost && bGuarding)", damage)
        self.assertIn("Insufficient stamina breaks guard", damage)
        self.assertNotIn("Mana -=", damage)
        self.assertNotIn("Mana = FMath::Min", damage)

    def test_blueprint_walk_speed_is_baseline_for_guard_and_sprint(self):
        begin_play = self.hero_cpp.split("void AMoonfallHeroPawn::BeginPlay()", 1)[1].split(
            "void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[0]
        self.assertIn("Super::BeginPlay();", begin_play)
        self.assertIn("const float AuthoredWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;", begin_play)
        self.assertIn("FMath::IsFinite(AuthoredWalkSpeed) && AuthoredWalkSpeed > 0.f", begin_play)
        self.assertIn("NormalWalkSpeed = FMath::IsFinite(AuthoredWalkSpeed)", begin_play)
        self.assertIn("GetCharacterMovement()->MaxWalkSpeed = NormalWalkSpeed;", begin_play)
        self.assertLess(begin_play.index("Super::BeginPlay();"), begin_play.index("AuthoredWalkSpeed"))
        self.assertNotIn("NormalWalkSpeed = 600.f;", begin_play)

    def test_guard_move_penalty_applies_and_cancels_immediately(self):
        start = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        end = self.hero_cpp.split("void AMoonfallHeroPawn::EndGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::BeginSprint()", 1)[0]
        self.assertIn("FMath::Clamp(GuardMoveSpeedMultiplier, 0.2f, 1.f)", start)
        self.assertIn("GetCharacterMovement()->MaxWalkSpeed = GetEffectiveWalkSpeed() * GuardMultiplier;", start)
        self.assertIn("if (bWasGuarding && GetCharacterMovement())", end)
        self.assertIn("GetCharacterMovement()->MaxWalkSpeed = GetEffectiveWalkSpeed();", end)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_perfect_parry_avoids_impact_stamina_cost(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("const float RequiredGuardCost = bPerfectParry ? 0.f :", damage)
        self.assertIn("HitGuardCost * MoonfallOmniattack::GuardCostScale(GuardAngle);", damage)
        self.assertIn("Stamina = FMath::Clamp(Stamina - RequiredGuardCost, 0.f, MaxStamina);", damage)
        self.assertIn("if (bPerfectParry) {", damage)
        self.assertIn("Stamina + PerfectParryStaminaReward", damage)
        self.assertIn("const float HitGuardCost =", damage)
        self.assertIn("if (Stamina < GuardStaminaCost && bGuarding)", damage)
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("Stamina - GuardDrain * StaminaDelta", tick)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_guard_fatigue_drains_stamina_and_breaks_safely(self):
        self.assertIn("float GuardStaminaDrainPerSecond = 6.f;", self.hero_h)
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("bGuarding && !bOptionsOpen && Health > 0.f && GetWorld()", tick)
        self.assertIn("FMath::IsFinite(GuardStaminaDrainPerSecond)", tick)
        self.assertIn("!FMath::IsFinite(Stamina) || !FMath::IsFinite(MaxStamina)", tick)
        self.assertIn("|| MaxStamina <= 0.f || !FMath::IsFinite(GuardStaminaCost)", tick)
        self.assertIn("GuardStaminaCost < 0.f)) {", tick)
        self.assertLess(tick.index("GuardStaminaCost < 0.f)) {"), tick.index("Stamina - GuardDrain * StaminaDelta"))
        self.assertIn("BreakGuard();", tick)
        self.assertIn("FMath::Clamp(GuardStaminaDrainPerSecond, 0.f, 30.f)", tick)
        self.assertIn("Stamina - GuardDrain * StaminaDelta", tick)
        self.assertIn("StaminaRegenStartsAt = FMath::Max(", tick)
        self.assertIn("GuardStaminaCost > 0.f && Stamina < GuardStaminaCost", tick)
        self.assertIn("BreakGuard();", tick)
        self.assertLess(tick.index("Stamina - GuardDrain * StaminaDelta"),
                        tick.rindex("BreakGuard();"))
        self.assertLess(tick.index("BreakGuard();"), tick.index("if (IsValid(GetCharacterMovement())) {"))
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_guard_stance_stops_stamina_regen_and_release_delays_it(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("!bSprinting && !bGuarding && GetWorld()", tick)
        end_guard = self.hero_cpp.split("void AMoonfallHeroPawn::EndGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::BeginSprint()", 1)[0]
        self.assertIn("const bool bWasGuarding = bGuarding;", end_guard)
        self.assertIn("if (bWasGuarding && GetWorld())", end_guard)
        self.assertIn("FMath::Max(FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : GetWorld()->GetTimeSeconds(), GetWorld()->GetTimeSeconds() + 0.4f)", end_guard)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_twelve_hit_posture_milestones_only_affect_combo_target_once(self):
        self.assertIn("TWeakObjectPtr<AMoonfallEnemy> LastHitComboTarget;", self.hero_h)
        self.assertIn("float HitComboFourthHitPosture = 12.f;", self.hero_h)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("LastHitComboTarget.IsValid() && LastHitComboTarget.Get() == Enemy", cast)
        self.assertIn("const bool bComboAlive = bSameTarget &&", cast)
        self.assertIn("LastHitComboTarget = Enemy;", cast)
        self.assertIn("HitComboStage > IncomingStage", cast)
        self.assertIn("HitComboStage == 4 || HitComboStage == 8 || HitComboStage == 12", cast)
        self.assertIn("if (bNewPostureMilestone && Enemy->Health > 0.f", cast)
        self.assertIn("FMath::Clamp(HitComboFourthHitPosture, 0.f, 30.f)", cast)
        self.assertIn("Enemy->ApplyPostureDamage(", cast)
        self.assertLess(cast.index("if (ActualSpellDamage > 0.f) {"),
                        cast.index("HitComboStage == 4 || HitComboStage == 8 || HitComboStage == 12"))
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("LastHitComboTarget.Reset();", damage)
        self.assertNotIn("FinisherShockwave", self.hero_h)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_optional_twelve_slot_combo_animation_montages(self):
        self.assertIn("TArray<TObjectPtr<UAnimMontage>> ComboMontages;", self.hero_h)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("ComboMontages.IsValidIndex(HitComboStage - 1)", cast)
        self.assertIn("ComboMontages[HitComboStage - 1].Get()", cast)
        self.assertIn("Anim->Montage_Play(Montage, 1.f);", cast)
        self.assertIn("Enemy->Health > 0.f && !bReduceMotion", cast)
        self.assertLess(cast.index("const float HealthBeforeSpell = Enemy->Health;"),
                        cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"))
        self.assertLess(cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"),
                        cast.index("if (TargetUsable() && Enemy->Health > 0.f && !bReduceMotion"))
        self.assertLess(cast.index("if (ActualSpellDamage > 0.f) {"),
                        cast.index("Anim->Montage_Play(Montage, 1.f);"))
        self.assertLess(cast.index("Anim->Montage_Play(Montage, 1.f);"),
                        cast.index("OnSuccessfulHitCombo(ResolvedComboStage, Hand == 0);"))

    def test_combo_milestone_reaction_cues_are_bounded(self):
        self.assertIn("void RegisterComboMilestone(int32 Stage);", self.enemy_h)
        self.assertIn("void OnComboMilestone(int32 Stage);", self.enemy_h)
        reaction = self.enemy_cpp.split("void AMoonfallEnemy::RegisterComboMilestone(int32 Stage)", 1)[1].split(
            "void AMoonfallEnemy::TakeSpellDamage", 1)[0]
        self.assertIn("Stage != 4 && Stage != 8 && Stage != 12", reaction)
        self.assertIn("Health <= 0.f", reaction)
        self.assertIn("if (!bBoss && Now >= PostureBrokenUntil)", reaction)
        self.assertIn("Stage == 12 ? 0.24f : (Stage == 8 ? 0.18f : 0.12f)", reaction)
        self.assertIn("FMath::IsFinite(HitReactionEndsAt)", reaction)
        self.assertIn("Now + FlinchSeconds", reaction)
        self.assertNotIn("Now + 0.5f", reaction)
        self.assertIn("OnComboMilestone(Stage);", reaction)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("if (TargetUsable() && bNewPostureMilestone && Enemy->Health > 0.f)", cast)
        self.assertIn("Enemy->RegisterComboMilestone(HitComboStage);", cast)

    def test_fourth_hit_has_full_damage_bonus_and_expiring_combo_clears(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("HitComboMultiplier = 1.f + ComboStepBonus * FMath::Clamp(EffectiveIncomingStage, 0, 3);", cast)
        self.assertNotIn("FMath::Max(0, IncomingStage - 1)", cast)
        self.assertIn("IncomingStage = bComboAlive ? FMath::Clamp(HitComboStage, 0, 12) : 0;", cast)
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertIn("ComboNow - LastSuccessfulHitAt > ComboWindow", tick)
        self.assertIn("!IsValid(ComboTarget)", tick)
        self.assertIn("ComboTarget->Health <= 0.f", tick)
        self.assertIn("Health <= 0.f || bOptionsOpen", tick)
        self.assertIn("HitComboStage = 0;", tick)
        self.assertIn("LastHitComboTarget.Reset();", tick)
        self.assertIn("LastSuccessfulHitAt = -100.f;", tick)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_ordinary_enemy_attack_coordination_is_bounded_and_keeps_bosses_independent(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn('#include "EngineUtils.h"', self.enemy_cpp)
        self.assertIn("if (!bBoss && !bSanctuaryPractice && (!bElite || bDungeonRole)) {", tick)
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32", tick)
        self.assertIn("++ScannedActors;", tick)
        self.assertLess(tick.index("++ScannedActors;"), tick.index("if (!IsValid(Other)"))
        self.assertIn("ConsideredAllies < 32", tick)
        self.assertIn("Other->WindupEndsAt > Now", tick)
        self.assertIn("FVector::DistSquared2D(", tick)
        self.assertIn("FMath::Square(550.f)", tick)
        self.assertIn("if (++NearbyWindingAllies >= 2) break;", tick)
        self.assertIn("NextAttackAt = Now + SlotDelay;", tick)
        self.assertIn("MoonfallPackTactics::AttackSlotDelay(FMath::Max(NearbyWindingAllies,bParentWinding?1:0),GetUniqueID())", tick)
        self.assertIn("MoonfallPackTactics::ShouldYieldAttackSlot(NearbyWindingAllies)", tick)
        self.assertLess(tick.index("if (!bBoss && !bSanctuaryPractice && (!bElite || bDungeonRole)) {"),
                        tick.index("const int32 PatternCount ="))
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)

    def test_dungeon_attack_coordination_is_isolated_by_owner(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        scope = tick.split("// Small-pack coordination:", 1)[1].split(
            "// Alternate quick strikes", 1)[0]
        for guard in ('static const FName DungeonEncounterTag(TEXT("MoonfallDungeonEncounter"));',
                      'const bool bDungeonRole = ActorHasTag(DungeonEncounterTag);',
                      'const bool bOtherDungeonMember = Other->ActorHasTag(DungeonEncounterTag);',
                      '!bDungeonMember || !bOtherDungeonMember',
                      '!IsValid(GetOwner())', 'Other->GetOwner() != GetOwner()'):
            self.assertIn(guard, scope)
        self.assertLess(scope.index("Other->GetOwner() != GetOwner()"),
                        scope.index("++ConsideredAllies;"))
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32", scope)
        self.assertIn("if (!bBoss && !bSanctuaryPractice && (!bElite || bDungeonRole))", scope)
        self.assertIn("(Other->bElite && !bDungeonRole)", scope)
        self.assertIn("Other->DungeonChamberIndex != DungeonChamberIndex", scope)

    def test_dungeon_attack_coordination_does_not_cross_chambers(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        combat = layout.split("bool AMoonfallDungeonLayout::StartCombatChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        scope = self.enemy_cpp.split("// Small-pack coordination:", 1)[1].split(
            "// Alternate quick strikes", 1)[0]
        self.assertIn("int32 DungeonChamberIndex = -1;", self.enemy_h)
        self.assertIn("Enemy->DungeonChamberIndex = ChamberIndex;", combat)
        self.assertLess(combat.index("Enemy->DungeonChamberIndex = ChamberIndex;"),
                        combat.index("Enemy->FinishSpawning(SpawnTransform);"))
        self.assertIn("DungeonChamberIndex < 0", scope)
        self.assertIn("Other->DungeonChamberIndex != DungeonChamberIndex", scope)
        self.assertLess(scope.index("Other->GetOwner() != GetOwner()"),
                        scope.index("Other->DungeonChamberIndex != DungeonChamberIndex"))
        self.assertLess(scope.index("Other->DungeonChamberIndex != DungeonChamberIndex"),
                        scope.index("++ConsideredAllies;"))
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32", scope)

    def test_attack_coordination_ignores_destroying_and_nonfinite_allies(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        scope = tick.split("// Small-pack coordination:", 1)[1].split(
            "// Alternate quick strikes", 1)[0]
        for guard in ("Other->IsActorBeingDestroyed()",
                      "!FMath::IsFinite(Other->Health)", "Other->Health <= 0.f",
                      "!Other->HasLiveEncounterParent()"):
            self.assertIn(guard, scope)
            self.assertLess(scope.index(guard), scope.index("++ConsideredAllies;"))
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32", scope)
        self.assertLess(scope.index("++ScannedActors;"),
                        scope.index("Other->IsActorBeingDestroyed()"))

    def test_attack_coordination_rejects_nonfinite_ally_windup_times(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        scope = tick.split("// Small-pack coordination:", 1)[1].split(
            "// Alternate quick strikes", 1)[0]
        self.assertIn("FMath::IsFinite(Other->WindupEndsAt) && Other->WindupEndsAt > Now", scope)
        self.assertIn("FVector::DistSquared2D(AllyPosition,PackOrigin)", scope)
        self.assertIn("if (++NearbyWindingAllies >= 2) break;", scope)
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32", scope)
        self.assertLess(scope.index("FMath::IsFinite(Other->WindupEndsAt)"),
                        scope.index("if (++NearbyWindingAllies >= 2) break;"))

    def test_attack_coordination_filters_distant_allies_before_budget(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        scope = tick.split("// Small-pack coordination:", 1)[1].split(
            "// Alternate quick strikes", 1)[0]
        self.assertIn("const double AllyDistanceSquared=FVector::DistSquared2D(", scope)
        self.assertIn("!FMath::IsFinite(AllyDistanceSquared)", scope)
        self.assertIn("AllyDistanceSquared >= FMath::Square(550.0)", scope)
        self.assertLess(scope.index("AllyDistanceSquared >= FMath::Square(550.0)"),
                        scope.index("++ConsideredAllies;"))
        self.assertLess(scope.index("Other->DungeonChamberIndex != DungeonChamberIndex"),
                        scope.index("AllyDistanceSquared >= FMath::Square(550.0)"))
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32", scope)
        self.assertIn("if (++NearbyWindingAllies >= 2) break;", scope)

    def test_enemy_recovers_own_corrupt_windup_without_instant_hit(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        guard = tick.split("if (!FMath::IsFinite(WindupEndsAt)) {", 1)[1].split("\n }", 1)[0]
        for reset in ("CancelDivineSignature();", "WindupEndsAt = -1.f;",
                      "BossWarningEndTime = -1.f;", "bComboSecondHitPending = false;",
                      "bComboSecondHitActive = false;",
                      "LockedAttackDirection = FVector::ZeroVector;",
                      "CachedWaypoint = FVector::ZeroVector;",
                      "NextPathRefreshAt = 0.f;",
                      "Now + 0.35f"):
            self.assertIn(reset, guard)
        self.assertLess(tick.index("if (!FMath::IsFinite(WindupEndsAt)) {"),
                        tick.index("const bool Staggered = Now < HitReactionEndsAt;"))
        self.assertNotIn("ApplyMoonfallDamageFrom(", guard)

    def test_wounded_elite_retreat_is_brief_cooldown_gated_and_collision_safe(self):
        self.assertIn("float TacticalRetreatUntil = -1.f;", self.enemy_h)
        self.assertIn("float NextTacticalRetreatAt = 0.f;", self.enemy_h)
        self.assertIn("bElite && !bBoss && ActualDamage > 0.f && Health > 0.f", self.enemy_cpp)
        self.assertIn("Health / MaxHealthAtSpawn <= 0.3f", self.enemy_cpp)
        self.assertIn("Now >= NextTacticalRetreatAt", self.enemy_cpp)
        self.assertIn("TacticalRetreatUntil = Now + 2.f;", self.enemy_cpp)
        self.assertIn("NextTacticalRetreatAt = Now + 8.f;", self.enemy_cpp)
        self.assertIn("TacticalReengageUntil = TacticalRetreatUntil + 1.5f;", self.enemy_cpp)
        self.assertIn("bRetreatFlankLeft = !bRetreatFlankLeft;", self.enemy_cpp)
        self.assertIn("Now >= TacticalRetreatUntil && Now < TacticalReengageUntil", self.enemy_cpp)
        self.assertIn("FlankSign = bRetreatFlankLeft ? -1.f : 1.f;", self.enemy_cpp)
        self.assertIn("const float ChaseMultiplier = (bTacticalReengage ? 1.2f : 1.f) * (bCanSeeHero?Personality.Chase:1.f);", self.enemy_cpp)
        self.assertIn("FMath::Min(2400.f,SafeChaseSpeed * ChaseMultiplier) * SafeAIDelta * Chill", self.enemy_cpp)
        self.assertIn("NextAttackAt = FMath::Max(NextAttackAt, TacticalRetreatUntil + 0.25f);", self.enemy_cpp)
        self.assertIn("if (bElite && !bBoss && Now < TacticalRetreatUntil", self.enemy_cpp)
        self.assertIn("Now >= HitReactionEndsAt && Now >= PostureBrokenUntil", self.enemy_cpp)
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertLess(tick.index("if (bElite && !bBoss && Now < TacticalRetreatUntil"),
                        tick.index("&& Distance < 2200.f && !bDivineRangedCastReady)"))
        self.assertIn("const float RetreatStep = 200.f * SafeAIDelta;", self.enemy_cpp)
        self.assertIn("AddActorWorldOffset(RetreatDirection * RetreatStep, true, &RetreatHit);", self.enemy_cpp)
        self.assertEqual(self.enemy_cpp.count("Nav->FindPathToLocationSynchronously("), 1)

    def test_elites_and_late_bosses_strafe_only_during_attack_recovery(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("&& (bRangedCombatRole || bElite || (bBoss && BossPhase >= 2 ) || (bCanSeeHero && Personality.Strafe>1.f))", tick)
        self.assertIn("WindupEndsAt < 0.f && Now < NextAttackAt", tick)
        self.assertIn("Now >= HitReactionEndsAt && Now >= PostureBrokenUntil", tick)
        self.assertIn("(bRangedCombatRole || Distance > AttackRange * 0.45f) && Distance > 1.f", tick)
        self.assertIn('const bool bOrdinaryRanged=bRangedCombatRole&&!bBoss&&!bElite&&!bSanctuaryPractice\n       &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));', tick)
        self.assertIn("const float StrafeSpeed = bOrdinaryRanged\n       ? MoonfallPackTactics::RangedStrafeSpeed(bCasterCombatRole,Distance)\n       : (bRangedCombatRole ? 45.f : (bBoss ? 95.f : (bDungeonPackLeader ? 100.f : 70.f)));", tick)
        self.assertIn("const float StrafeSign = bOrdinaryRanged\n       ? MoonfallPackTactics::RangedStrafeSign(GetUniqueID(),AttackSequence)\n       : ((AttackSequence % 2 == 0) ? -1.f : 1.f);", tick)
        self.assertIn("StrafeSpeed * Personality.Strafe * SafeAIDelta * Chill;", tick)
        self.assertIn("AddActorWorldOffset(StrafeStep, true, &StrafeHit);", tick)
        self.assertLess(tick.index("AddActorWorldOffset(StrafeStep, true, &StrafeHit);"),
                        tick.index("if ((bBoss || bCanSeeHero) && WindupEndsAt < 0.f && Now >= NextAttackAt) {"))
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)

    def test_wall_obstacle_escape_is_swept_time_bounded_and_does_not_add_nav_solves(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("float NextObstacleSidestepAt = 0.f;", self.enemy_h)
        self.assertIn("int32 ObstacleSidestepCount = 0;", self.enemy_h)
        self.assertIn("if (Hit.bBlockingHit && Now >= NextObstacleSidestepAt", tick)
        self.assertIn("SafeAIDelta > 0.f && !Direction.IsNearlyZero()", tick)
        self.assertIn("NextObstacleSidestepAt = Now + 0.6f;", tick)
        self.assertIn("++ObstacleSidestepCount;", tick)
        self.assertIn("FVector::VectorPlaneProject(Direction.GetSafeNormal2D(), Hit.Normal)", tick)
        self.assertIn("const float EscapeDistance = FMath::Min(80.f,", tick)
        self.assertIn("FMath::Max(SafeChaseSpeed * SafeAIDelta, SafeChaseSpeed * 0.2f)", tick)
        self.assertIn("AddActorWorldOffset(Side * EscapeDistance, true, &EscapeHit);", tick)
        self.assertIn("bool bReverseCombatWallSlide = false;", self.enemy_h)
        self.assertIn("if (bReverseCombatWallSlide) Side *= -1.f;", tick)
        self.assertIn("const FVector EscapeStart = GetActorLocation();", tick)
        self.assertIn("const bool bEscapeMadeProgress = FVector::DistSquared2D(EscapeStart, GetActorLocation())", tick)
        self.assertIn("bReverseCombatWallSlide = bSidestepClearedObstacle ? false : !bReverseCombatWallSlide;", tick)
        self.assertIn("else if (!Hit.bBlockingHit)", tick)
        self.assertIn("bool bSidestepClearedObstacle = false;", tick)
        self.assertIn("bSidestepClearedObstacle = !EscapeHit.bBlockingHit && bEscapeMadeProgress;", tick)
        self.assertIn("if (Hit.bBlockingHit && Now >= NextBlockedRepathAt)", tick)
        retry = tick.split("if (Hit.bBlockingHit && Now >= NextBlockedRepathAt)", 1)[1].split(
            "} else if (Distance <= EffectiveAttackRange", 1)[0]
        self.assertIn("NextBlockedRepathAt = Now + 0.5f;", retry)
        self.assertIn("if (!bSidestepClearedObstacle) {", retry)
        self.assertLess(retry.index("if (!bSidestepClearedObstacle) {"),
                        retry.index("NextPathRefreshAt = 0.f;"))
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)
        self.assertEqual(tick.count("Nav->ProjectPointToNavigation("), 1)

    def test_enemy_hit_wakes_distant_ai_without_extra_nav_queries(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(float Amount) {", 1)[1].split(
            "void AMoonfallEnemy::BeginFinisherDefeat(", 1)[0]
        nearby = damage.split("FVector::DistSquared2D(GetActorLocation(), Attacker->GetActorLocation())", 1)[1].split(
            "\n   }", 1)[0]
        self.assertIn("CachedWaypoint = FVector::ZeroVector;", nearby)
        self.assertIn("NextPathRefreshAt = 0.f;", nearby)
        self.assertIn("if (PrimaryActorTick.TickInterval > 0.1f)", nearby)
        self.assertIn("SetActorTickInterval(0.1f);", nearby)
        self.assertNotIn("FindPathToLocationSynchronously(", nearby)

    def test_lost_sight_investigation_repaths_once_and_stops_at_last_seen_location(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("const bool bWasVisible = bCanSeeHero;", tick)
        self.assertIn("if (bCanSeeHero != bWasVisible)", tick)
        self.assertIn("CachedWaypoint = FVector::ZeroVector;", tick)
        self.assertIn("NextPathRefreshAt = 0.f;", tick)
        self.assertIn("FVector::DistSquared2D(EnemyPosition, LastKnownHeroPosition) <= FMath::Square(85.f)", tick)
        self.assertIn("LastSawHeroAt = -100.f;", tick)
        self.assertLess(tick.index("LastSawHeroAt = -100.f;"), tick.index("if ((Distance > EffectiveAttackRange || (!bBoss && !bCanSeeHero) || bRangedNeedsReposition)"))
        self.assertEqual(tick.count("Nav->ProjectPointToNavigation("), 1)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)

    def test_divine_callbacks_observe_cleared_active_state(self):
        cpp = self.enemy_cpp
        helper = cpp.split("void AMoonfallEnemy::CancelDivineSignature() {", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (!bDivineSignatureActive) return;", helper)
        self.assertIn("const FName InterruptedMove = ActiveDivineMoveId;", helper)
        self.assertLess(helper.index("bDivineSignatureActive = false;"),
                        helper.index("OnDivineAttackInterrupted(InterruptedMove);"))
        self.assertLess(helper.index("ActiveDivineMoveId = NAME_None;"),
                        helper.index("OnDivineAttackInterrupted(InterruptedMove);"))
        # Six existing cancellation paths plus recovery from a corrupt windup.
        self.assertEqual(cpp.count("CancelDivineSignature();"), 7)
        impact = cpp.split("const FName ResolvedMove = ActiveDivineMoveId;", 1)[1]
        self.assertLess(impact.index("bDivineSignatureActive = false;"),
                        impact.index("OnDivineAttackResolved(ResolvedMove, ResolvedCenter, bWithinDivineMarker);"))
        self.assertLess(impact.index("ActiveDivineMoveId = NAME_None;"),
                        impact.index("OnDivineAttackResolved(ResolvedMove, ResolvedCenter, bWithinDivineMarker);"))

    def test_divine_death_cancels_pending_cast_before_defeat_event(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(", 1)[1]
        start = damage.index("if (Health <= 0.0f) {")
        end = damage.index("OnEnemyDefeated(", start)
        death = damage[start:end]
        self.assertIn("CancelDivineSignature();", death)
        self.assertIn("CancelDivineSignature();", death)
        self.assertIn("bDivineSignatureActive = false;", self.enemy_cpp)
        self.assertIn("ActiveDivineMoveId = NAME_None;", self.enemy_cpp)
        self.assertIn("WindupEndsAt = -1.f;", death)
        self.assertIn("BossWarningEndTime = -1.f;", death)
        self.assertIn("bComboSecondHitPending = false;", death)
        self.assertIn("bComboSecondHitActive = false;", death)
        self.assertLess(death.index("CancelDivineSignature();"), death.index("SetActorEnableCollision(false)"))

    def test_divine_telegraph_event_observes_committed_cast_clock(self):
        enemy = self.enemy_cpp
        start = enemy.index("const auto Move=PlannedDivineMove")
        end = enemy.index("OnDivineAttackTelegraphed(", start) + len("OnDivineAttackTelegraphed(") + 120
        cast = enemy[start:end]
        self.assertIn("WindupEndsAt = Now + CurrentWindup;", cast)
        self.assertIn("if (bBoss) BossWarningEndTime = WindupEndsAt;", cast)
        self.assertIn("if (bDivineSignatureActive) {", cast)
        self.assertIn("OnDivineAttackTelegraphed(ActiveDivineMoveId, DivineSignatureCenter, DivineSignatureRadius, CurrentWindup);", cast)
        self.assertLess(cast.index("WindupEndsAt = Now + CurrentWindup;"),
                        cast.index("OnDivineAttackTelegraphed("))
        self.assertLess(cast.index("BossWarningEndTime = WindupEndsAt;"),
                        cast.index("OnDivineAttackTelegraphed("))
        self.assertLess(cast.index("LockedAttackDirection = Difference.GetSafeNormal2D();"),
                        cast.index("OnDivineAttackTelegraphed("))

    def test_divine_animation_callbacks_and_interruption_cleanup(self):
        self.assertIn("void OnDivineAttackTelegraphed(FName MoveId, FVector TargetCenter, float Radius, float WarningSeconds);", self.enemy_h)
        self.assertIn("void OnDivineAttackResolved(FName MoveId, FVector TargetCenter, bool bHeroInsideMarker);", self.enemy_h)
        self.assertIn("void OnDivineAttackInterrupted(FName MoveId);", self.enemy_h)
        self.assertIn("FName ActiveDivineMoveId = NAME_None;", self.enemy_h)
        profiles = (ROOT / "MoonfallDivineAbilities.h").read_text(encoding="utf-8")
        for move in ("VoidCollapse", "VoidJudgment", "EclipseMark", "EclipsePulse",
                     "GraveNeedle", "SoulHarvest", "CrimsonEclipse", "ReapersProcession"):
            self.assertIn('{"' + move + '",', profiles)
        self.assertIn("ActiveDivineMoveId=FName(UTF8_TO_TCHAR(Move.Id));", self.enemy_cpp)
        self.assertIn("OnDivineAttackTelegraphed(ActiveDivineMoveId, DivineSignatureCenter, DivineSignatureRadius, CurrentWindup);", self.enemy_cpp)
        self.assertIn("OnDivineAttackResolved(ResolvedMove, ResolvedCenter, bWithinDivineMarker);", self.enemy_cpp)
        self.assertIn("OnDivineAttackInterrupted(InterruptedMove);", self.enemy_cpp)
        self.assertIn("bDivineSignatureActive = false;", self.enemy_cpp)
        self.assertIn("ActiveDivineMoveId = NAME_None;", self.enemy_cpp)
        self.assertLess(self.enemy_cpp.index("OnDivineAttackResolved("), self.enemy_cpp.index("if (bWithinDivineMarker || bWithinBasicAttack)"))

    def test_divine_ranged_cast_requires_throttled_clear_line_of_sight(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("float NextDivineCastSightAt = 0.f;", self.enemy_h)
        self.assertIn("bool bDivineCastLineClear = false;", self.enemy_h)
        self.assertIn("const bool bDivineRangedCastCandidate = bDivineSignatureDue", tick)
        self.assertIn("if (bDivineRangedCastCandidate && Now >= NextDivineCastSightAt)", tick)
        self.assertIn("NextDivineCastSightAt = Now + 0.5f;", tick)
        self.assertIn("SCENE_QUERY_STAT(MoonfallDivineCastSight)", tick)
        self.assertIn("DivineSightParams.AddIgnoredActor(this);", tick)
        self.assertIn("DivineSightHit.GetActor() == Hero;", tick)
        self.assertIn("const bool bDivineRangedCastReady = bDivineRangedCastCandidate && bDivineCastLineClear;", tick)
        self.assertLess(tick.index("bDivineRangedCastReady = bDivineRangedCastCandidate && bDivineCastLineClear;"),
                        tick.index("&& Distance < 2200.f && !bDivineRangedCastReady)"))
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)
        self.assertEqual(tick.count("Nav->ProjectPointToNavigation("), 1)

    def test_divine_phase_transitions_open_with_readable_signature(self):
        enemy = self.enemy_cpp
        self.assertIn("void OnDivinePhaseEntered(FName BossId, int32 NewPhase, float RecoverySeconds);", self.enemy_h)
        self.assertIn("const bool bDivinePhase = MoonfallDivineAbilities::EncounterIdentity(", enemy)
        self.assertIn("!= MoonfallDivineAbilities::God::None;", enemy)
        self.assertIn("const int32 NewDivineInterval = MoonfallBossPhase::SignatureInterval(BossPhase);", enemy)
        self.assertIn("AttackSequence = bDivinePhase ? NewDivineInterval - 1 : 0;", enemy)
        self.assertIn("NextAttackAt = MoonfallBossPhase::RecoveryDeadline(Now,NextAttackAt,PostureBrokenUntil);", enemy)
        self.assertIn("if (bDivinePhase && Health>0.f) OnDivinePhaseEntered(DivineBossId, BossPhase, MoonfallBossPhase::TransitionSeconds);", enemy)
        phase = enemy.split("if (NewPhase > BossPhase) {", 1)[1].split("OnBossPhaseChanged(BossPhase);", 1)[0]
        self.assertLess(phase.index("CancelDivineSignature();"), phase.index("AttackSequence = bDivinePhase"))
        self.assertLess(phase.index("NextAttackAt = MoonfallBossPhase::RecoveryDeadline("), phase.index("AttackSequence = bDivinePhase"))
        self.assertIn("DivineSignatureCastCount = 0;", phase)
        self.assertIn("DivineSignatureInnerRadius = 0.f;", phase)
        self.assertIn("AttackSequence % DivineSignatureInterval == DivineSignatureInterval - 1;", enemy)
        self.assertIn("AttackSequence%DivineSignatureInterval==0)", enemy)

    def test_divine_spell_frequency_escalates_by_phase_without_changing_warnings(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("const int32 DivineSignatureInterval = MoonfallBossPhase::SignatureInterval(BossPhase);", tick)
        self.assertIn("AttackSequence % DivineSignatureInterval == DivineSignatureInterval - 1;", tick)
        self.assertIn("AttackSequence%DivineSignatureInterval==0)", tick)
        self.assertEqual(tick.count("const int32 DivineSignatureInterval"), 1)
        policy = (ROOT / "MoonfallBossPhasePolicy.h").read_text(encoding="utf-8")
        self.assertIn("return Phase>=3?2:Phase==2?3:4;", policy)
        self.assertIn("CurrentWindup=bCommittedRelicSurge?Surge.Warning:Move.Windup;", tick)
        self.assertIn("MoonfallDivineAbilities::Select(DivineGod,BossPhase,PlannedDivineIndex)", tick)
        profiles = (ROOT / "MoonfallDivineAbilities.h").read_text(encoding="utf-8")
        self.assertIn("Resolved%PoolCount(Phase)", profiles)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)

    def test_divine_signatures_can_cast_at_range_without_ranged_melee(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("const bool bDivineSignatureDue = bBoss", tick)
        self.assertIn("const auto DivineGod=bBoss&&!DivineBossId.IsNone()?MoonfallDivineAbilities::EncounterIdentity(", tick)
        self.assertIn("DivineGod!=MoonfallDivineAbilities::God::None", tick)
        self.assertIn("AttackSequence % DivineSignatureInterval == DivineSignatureInterval - 1;", tick)
        self.assertIn("const bool bDivineRangedCastCandidate = bDivineSignatureDue", tick)
        self.assertIn("Distance > AttackRange && Distance <= 750.f", tick)
        self.assertIn("&& Distance < 2200.f && !bDivineRangedCastReady)", tick)
        self.assertIn("} else if (Distance <= EffectiveAttackRange || bDivineRangedCastReady) {", tick)
        self.assertIn("if (!bDivineRangedCastReady", tick)
        self.assertIn("if(bBoss&&DivineGod!=MoonfallDivineAbilities::God::None&&AttackSequence%DivineSignatureInterval==0)", tick)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)
        self.assertEqual(tick.count("Nav->ProjectPointToNavigation("), 1)

    def test_divine_alternation_only_advances_after_completed_cast(self):
        enemy = self.enemy_cpp
        impact = enemy.split("const FName ResolvedMove = ActiveDivineMoveId;", 1)[1]
        selection = enemy.split("const auto Move=PlannedDivineMove", 1)[1]
        self.assertIn("DivineSignatureCastCount = FMath::Min(DivineSignatureCastCount + 1, 100000);", impact)
        self.assertLess(impact.index("DivineSignatureCastCount = FMath::Min("),
                        impact.index("OnDivineAttackResolved("))
        self.assertIn("CommittedDivineIndex=PlannedDivineIndex;", selection)
        self.assertIn("MoonfallDivineAbilities::CommitForGod(", impact)
        self.assertIn("MoonfallDivineAbilities::PlanForGod(DivineGod,DivineRotation,BossPhase,GetUniqueID(),DivineSignatureCastCount)", enemy)
        self.assertNotIn("++DivineSignatureCastCount;", selection)
        interruption = enemy.split("void AMoonfallEnemy::CancelDivineSignature() {", 1)[1].split("void AMoonfallEnemy::ApplyPostureDamage(", 1)[0]
        self.assertNotIn("DivineSignatureCastCount + 1", interruption)
        self.assertIn("DivineSignatureCastCount = 0;", enemy)

    def test_phase_three_divine_attacks_alternate_locked_mark_geometries(self):
        enemy = self.enemy_cpp
        profiles = (ROOT / "MoonfallDivineAbilities.h").read_text(encoding="utf-8")
        for field in ("DivineSignatureShape", "DivineSignatureForward", "DivineSignatureInnerRadius",
                      "int32 DivineSignatureCastCount = 0;"):
            self.assertIn(field, self.enemy_h)
        for token in ("DivineSignatureCenter=Move.CasterCentered?GetActorLocation():HeroPosition;",
                      "DivineSignatureRadius=Move.Outer;", "DivineSignatureInnerRadius=Move.Inner;",
                      "DivineSignatureShape=Move.Geometry;", "DivineSignatureForward=(HeroPosition-GetActorLocation()).GetSafeNormal2D();",
                      "MoonfallDivineAbilities::HitLocal(DivineSignatureShape,",
                      "MoonfallDivineAbilities::Rectangles(DivineSignatureShape,DivineSignatureRadius,DivineSignatureInnerRadius)",
                      "DivineSignatureCastCount = 0;"):
            self.assertIn(token, enemy)
        self.assertIn("Resolved%PoolCount(Phase)", profiles)
        self.assertIn('{"VoidCollapse","VOID COLLAPSE",true,440', profiles)
        self.assertIn('{"EclipseMark","ECLIPSE MARK",false,350', profiles)
        self.assertEqual(enemy.count("Nav->FindPathToLocationSynchronously("), 1)


    def test_divine_signature_attacks_are_unique_telegraphed_and_dodgeable(self):
        enemy = self.enemy_cpp
        self.assertIn("bool bDivineSignatureActive = false;", self.enemy_h)
        self.assertIn("FVector DivineSignatureCenter = FVector::ZeroVector;", self.enemy_h)
        self.assertIn("float DivineSignatureRadius = 0.f;", self.enemy_h)
        self.assertIn("MoonfallDivineAbilities::EncounterIdentity(", enemy)
        self.assertIn("AttackSequence%DivineSignatureInterval==0", enemy)
        self.assertIn("DivineSignatureCenter=Move.CasterCentered?GetActorLocation():HeroPosition;", enemy)
        self.assertIn("DivineSignatureRadius=Move.Outer;", enemy)
        self.assertIn("CurrentWindup=bCommittedRelicSurge?Surge.Warning:Move.Windup;", enemy)
        self.assertIn("MoonfallDivineAbilities::HitLocal(DivineSignatureShape,", enemy)
        self.assertIn("const bool bWithinBasicAttack = !bDivineSignatureActive", enemy)
        self.assertIn("if (bWithinDivineMarker || bWithinBasicAttack)", enemy)
        profiles = (ROOT / "MoonfallDivineAbilities.h").read_text(encoding="utf-8")
        self.assertIn('"VOID JUDGMENT"', profiles)
        self.assertIn('"ECLIPSE PULSE"', profiles)
        self.assertIn("if (!bDivineSignatureActive && bComboFollowUp", enemy)
        self.assertIn("Hero->ApplyMoonfallDamageFromMeasured(", enemy)
        self.assertIn("Hero->TryRewardPerfectDodge()", enemy)

    def test_divine_arena_presets_are_individual_and_use_static_cover(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        header = (ROOT / "MoonfallArena.h").read_text(encoding="utf-8")
        self.assertIn("FName FeaturedDivineBossId = NAME_None;", header)
        self.assertIn('FeaturedDivineBossId == FName(TEXT("z_void_reaper"))', arena)
        self.assertIn('FeaturedDivineBossId == FName(TEXT("nyra_eclipse_queen"))', arena)
        self.assertIn("const bool bSingleDivineEncounter = bZEncounter || bNyraEncounter || bDomEncounter;", arena)
        self.assertIn('FeaturedDivineBossId == FName(TEXT("heaven_hell_ascendant"))', arena)
        self.assertIn('Enemy->Tags.AddUnique(FName(TEXT("MoonfallDomEncounter")))', arena)
        self.assertIn("ArenaRosterCount(EnemyCount,bDomEncounter,HasAuthority())", arena)
        self.assertIn("GetActorTransform().TransformPosition(FVector(0.f,0.f,100.f))", arena)
        self.assertIn("if(bDomEncounter&&Position.ContainsNaN())continue;", arena)
        self.assertIn('MoonfallDivineAbilities::EncounterIdentity(', self.enemy_cpp)
        self.assertIn('ActorHasTag(FName(TEXT("MoonfallDomEncounter")))', self.enemy_cpp)
        self.assertIn("if (bSingleDivineEncounter) {", arena)
        self.assertIn("const float CoverOffset = bDomEncounter ? 1050.f : (bZEncounter ? 850.f : 700.f);", arena)
        self.assertIn("const FVector CoverScale = bDomEncounter ? FVector(1.8f,1.8f,4.2f)", arena)
        self.assertIn("(bZEncounter ? FVector(1.8f,1.8f,3.2f) : FVector(1.3f,2.4f,3.2f))", arena)
        self.assertIn("LocalAlternates[]={FVector(0,550,100),FVector(0,-550,100),", arena)
        self.assertIn("FVector(550,0,100),FVector(-550,0,100)", arena)
        self.assertIn("OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,", arena)
        self.assertIn("if(!bFound){UE_LOG", arena)
        self.assertIn("CanAttemptDomSpawn(EnemyCount,HasAuthority(),bDomSpawnCommitted,DomSpawnAttempts)", arena)
        self.assertIn("ClearTimer(DomSpawnRetryTimer)", arena)
        self.assertIn("SetTimer(DomSpawnRetryTimer,this,&AMoonfallArena::RetryDomSpawn,2.f,false)", arena)
        self.assertLess(arena.index("bDomSpawnCommitted=true;"), arena.index("FinishSpawningActor(Enemy, SpawnTransform)"))
        self.assertLess(arena.index("Enemy->OnDestroyed.AddUniqueDynamic"), arena.index("FinishSpawningActor(Enemy, SpawnTransform)"))
        self.assertIn("Arena->NotifyDomDefeated(this)", self.enemy_cpp)
        self.assertIn("!Enemy->IsConfirmedDivineDefeat()", arena)
        self.assertIn("DuelAfterRemoval(DomStatus,false)", arena)
        self.assertIn("bDomEncounter ? ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding", arena)
        self.assertIn('TEXT("DomArenaIdentity")', arena)
        self.assertIn("Sign->SetCanEverAffectNavigation(false)", arena)
        self.assertIn("const bool bNamedGodSlot = bSingleDivineEncounter && i == Count - 1;", arena)
        self.assertIn("const bool bLegacyGodSlot = !bSingleDivineEncounter && Count >= 5", arena)
        self.assertIn("const bool bZ = bNamedGodSlot ? bZEncounter : i == Count - 2;", arena)
        self.assertIn("else if (!bSingleDivineEncounter && Count == 4", arena)
        # Four combat pillars are distinct from Dom's two walkable annex blocks.
        divine_cover = arena.split("if (bSingleDivineEncounter) {", 1)[1].split(
            "if(bDomEncounter){", 1
        )[0]
        self.assertEqual(divine_cover.count("CreateBlock(FVector("), 4)
        self.assertEqual(divine_cover.count("CoverScale);"), 4)
        annex = arena.split("// Connected service annex outside the east combat wall.", 1)[1].split(
            "// Static text identifies", 1
        )[0]
        self.assertEqual(annex.count("CreateBlock(FVector("), 2)
        self.assertIn("CreateBlock(FVector(2250.f,0.f,-60.f),FVector(15.f,25.f,1.f))", annex)
        self.assertIn("CreateBlock(FVector(2250.f,-1650.f,-20.f),FVector(5.f,9.f,.4f))", annex)
        self.assertIn("DuelResidentX(Local.X,bDomEncounter)", arena)
        self.assertLess(arena.index("Person->SocialRole = FName(Resident.Role)"),
                        arena.index("Person->FinishSpawning(ResidentTransform)"))
        self.assertNotIn("PrimaryActorTick.bCanEverTick = true", arena)
        self.assertLess(arena.index("Enemy->DivineBossId ="), arena.index("FinishSpawningActor(Enemy, SpawnTransform)"))

    def test_unreal_divine_bosses_are_distinct_nonplayable_world_actors(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        self.assertIn("FName DivineBossId = NAME_None;", self.enemy_h)
        self.assertIn("FText DivineBossTitle;", self.enemy_h)
        self.assertIn("FName DivineBossRegion = NAME_None;", self.enemy_h)
        self.assertIn("!bSingleDivineEncounter && Count >= 5", arena)
        self.assertIn('TEXT("z_void_reaper")', arena)
        self.assertIn('TEXT("nyra_eclipse_queen")', arena)
        self.assertIn('TEXT("Z, Void Reaper")', arena)
        self.assertIn('TEXT("Nyra, Eclipse Queen")', arena)
        self.assertIn('TEXT("ShatteredRuins")', arena)
        self.assertIn('TEXT("EclipseCitadel")', arena)
        self.assertIn('TEXT("DivineWorldBoss")', arena)
        self.assertLess(arena.index("Enemy->bBoss = true;"),
                        arena.index("FinishSpawningActor(Enemy, SpawnTransform)"))
        # Role identities belong to boss actors, not the controllable pawn.
        self.assertNotIn("DivineBossId", self.hero_h)

    def test_enemy_sight_memory_does_not_track_through_walls(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("float NextSightCheckAt = 0.f;", self.enemy_h)
        self.assertIn("float LastSawHeroAt = -100.f;", self.enemy_h)
        self.assertIn("FVector LastKnownHeroPosition = FVector::ZeroVector;", self.enemy_h)
        self.assertIn("if (!bBoss && Now >= NextSightCheckAt)", tick)
        self.assertIn("NextSightCheckAt = Now + SightInterval", tick)
        self.assertIn("const float SightInterval = !bFastPerception && Distance > 1200.f ? 0.7f : 0.45f;", tick)
        self.assertIn("SCENE_QUERY_STAT(MoonfallEnemyPerception)", tick)
        self.assertIn("PerceptionParams.AddIgnoredActor(this);", tick)
        self.assertIn("const FVector EnemySightPoint = EnemyPosition + FVector(0.f, 0.f, 60.f);", tick)
        self.assertIn("const FVector HeroSightPoint = HeroPosition + FVector(0.f, 0.f, 60.f);", tick)
        self.assertIn("PerceptionHit, EnemySightPoint, HeroSightPoint, ECC_Visibility, PerceptionParams)", tick)
        self.assertIn("PerceptionHit.GetActor() != Hero", tick)
        self.assertIn("LastKnownHeroPosition = HeroPosition;", tick)
        self.assertIn('ActorHasTag(FName(TEXT("DungeonScout")))', tick)
        self.assertIn('ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")))', tick)
        self.assertIn("const float LastSeenGrace = bDungeonScout ? 4.f : 2.5f;", tick)
        self.assertIn("Now - LastSawHeroAt <= LastSeenGrace", tick)
        self.assertIn("if (!bHasRecentSight)", tick)
        self.assertIn("DungeonHomePosition = GetActorLocation();", self.enemy_cpp)
        self.assertIn("DungeonHomePosition = FVector::ZeroVector;", self.enemy_h)
        self.assertIn("ActorHasTag(FName(TEXT(\"MoonfallDungeonEncounter\"))", tick)
        self.assertIn("const auto ReturnToDungeonPost = [&]()", tick)
        self.assertIn("const double HomeDistanceSq = ToHome.SizeSquared();", tick)
        self.assertIn("HomeDistanceSq <= FMath::Square(85.0)", tick)
        self.assertIn("const float HomeDistance = static_cast<float>(FMath::Sqrt(HomeDistanceSq));", tick)
        self.assertLess(tick.index("HomeDistanceSq <= FMath::Square(85.0)"),
                        tick.index("FMath::Sqrt(HomeDistanceSq)"))
        self.assertIn("const bool bDungeonSimulationMember = ActorHasTag(DungeonSimulationTag);", tick)
        self.assertIn("|| !bDungeonSimulationMember", tick)
        self.assertIn("AddActorWorldOffset(ReturnDirection * Step, true, &ReturnHit);", tick)
        self.assertIn("if (ReturnHit.bBlockingHit && Now >= NextObstacleSidestepAt)", tick)
        self.assertIn("NextObstacleSidestepAt = Now + 0.6f;", tick)
        self.assertIn("FVector::VectorPlaneProject(ReturnDirection, ReturnHit.Normal)", tick)
        self.assertIn("if (!Side.Normalize())", tick)
        self.assertIn("const float SidestepDistance = FMath::Min(80.f,", tick)
        self.assertIn("FMath::Max(Step, SafeReturnSpeed * 0.6f * 0.35f)", tick)
        self.assertIn("AddActorWorldOffset(Side * SidestepDistance, true, &SidestepHit);", tick)
        self.assertIn("const float ReturnDelta = FMath::IsFinite(DeltaSeconds)", tick)
        self.assertIn("if (!bBoss && (Now - LastSawHeroAt > 4.f))", tick)
        self.assertEqual(tick.count("ReturnToDungeonPost();"), 3)
        self.assertLess(tick.index("ReturnToDungeonPost();"), tick.index("if (!bHasRecentSight)"))
        self.assertIn("float InvestigationEndsAt = -1.f;", self.enemy_h)
        self.assertIn("float SearchTravelEndsAt = -1.f;", self.enemy_h)
        self.assertIn("InvestigationEndsAt = -1.f;", tick)
        self.assertIn("InvestigationEndsAt = Now + (bDungeonScout ? 2.f : 1.2f);", tick)
        self.assertIn("SearchTravelEndsAt = Now + (bScout ? 11.f : 8.f);", tick)
        self.assertIn("if (bWasVisible && !bCanSeeHero)", tick)
        self.assertIn("if (Now >= InvestigationEndsAt)", tick)
        self.assertIn("|| (!bCanSeeHero && InvestigationEndsAt > Now)", tick)
        self.assertIn("|| (!bCanSeeHero && SearchTravelEndsAt > Now)", tick)
        self.assertIn("SearchTravelEndsAt = -1.f;", tick)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)
        self.assertIn("(!bBoss && !bCanSeeHero)", tick)
        self.assertIn("(!bBoss && !bCanSeeHero) ? LastKnownHeroPosition", tick)
        self.assertIn("if ((bBoss || bCanSeeHero) && WindupEndsAt < 0.f", tick)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)

    def test_dungeon_scout_only_marks_regular_chamber_member_and_retains_last_seen(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        combat = layout.split("bool AMoonfallDungeonLayout::StartCombatChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertIn("if (CombatRole==MoonfallPackTactics::CombatRole::Scout && Count > 1)", combat)
        self.assertNotIn("if (!bEliteEncounter && Index == 0 && Count > 1)", combat)
        self.assertLess(combat.index("if (CombatRole==MoonfallPackTactics::CombatRole::Scout && Count > 1)"),
                        combat.index("++Spawned;"))
        self.assertIn('Enemy->Tags.AddUnique(FName(TEXT("DungeonScout")));', combat)
        self.assertLess(combat.index('Enemy->Tags.AddUnique(FName(TEXT("DungeonScout")));'),
                        combat.index("Enemy->FinishSpawning(SpawnTransform);"))
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("LastKnownHeroPosition = HeroPosition;", tick)
        self.assertIn("const float LastSeenGrace = bDungeonScout ? 4.f : 2.5f;", tick)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)
        self.assertEqual(tick.count("Nav->ProjectPointToNavigation("), 1)

    def test_enemy_formation_lanes_spread_pursuit_without_more_nav_lookups(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("Distance > EffectiveAttackRange * 2.f && Distance < 900.f", tick)
        self.assertIn("const uint32 LaneActorId = GetUniqueID();", tick)
        self.assertIn("FlankSign = MoonfallPackTactics::ApproachLaneSign(LaneActorId);", tick)
        self.assertIn("FlankDistance = MoonfallPackTactics::ApproachLaneDistance(LaneActorId);", tick)
        self.assertIn("if (BossPhase >= 2)", tick)
        self.assertIn("FlankDistance = 175.f;", tick)
        self.assertIn("FlankDistance = 125.f;", tick)
        self.assertIn("Target += Side.GetSafeNormal() * FMath::Min(220.f,FlankDistance*Personality.Flank) * FlankSign;", tick)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)
        self.assertEqual(tick.count("Nav->ProjectPointToNavigation("), 1)
        self.assertIn("const FVector ChaseDirection = Direction.GetSafeNormal();", tick)
        self.assertIn("AddActorWorldOffset(ChaseDirection * ChaseStep, true, &Hit)", tick)

    def test_dungeon_scout_wide_flank_keeps_visibility_and_path_budget(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        movement = tick.split("// Give different ordinary enemies stable approach lanes", 1)[1].split(
            "// Solve paths only when the cache expires", 1)[0]
        self.assertIn("else if ((bBoss || bCanSeeHero) && Distance > EffectiveAttackRange * 2.f", movement)
        self.assertIn("} else if (bDungeonScout) {", movement)
        self.assertIn("FlankSign = GetUniqueID() % 2u == 0u ? -1.f : 1.f;", movement)
        self.assertIn("FlankDistance = 185.f;", movement)
        self.assertLess(movement.index("} else if (bElite) {"),
                        movement.index("} else if (bDungeonScout) {"))
        self.assertLess(movement.index("} else if (bDungeonScout) {"),
                        movement.index("} else {"))
        self.assertIn("Target += Side.GetSafeNormal() * FMath::Min(220.f,FlankDistance*Personality.Flank) * FlankSign;", movement)
        self.assertEqual(tick.count("Nav->FindPathToLocationSynchronously("), 1)
        self.assertEqual(tick.count("Nav->ProjectPointToNavigation("), 1)
        self.assertIn("const FVector ChaseDirection = Direction.GetSafeNormal();", tick)
        self.assertIn("AddActorWorldOffset(ChaseDirection * ChaseStep, true, &Hit)", tick)

    def test_boss_basic_attack_patterns_randomize_without_immediate_repeats(self):
        self.assertIn("int32 LastBossAttackPattern = -1;", self.enemy_h)
        self.assertIn("const int32 PatternCount = (bElite || (bBoss && BossPhase >= 2)) ? 4 : 3;", self.enemy_cpp)
        self.assertIn("int32 Pattern = AttackSequence++ % PatternCount;", self.enemy_cpp)
        self.assertIn("if (bBoss) {", self.enemy_cpp)
        self.assertIn("MoonfallBossPhase::BasicChoices(BossBasicBag,PatternCount,LastBossAttackPattern)", self.enemy_cpp)
        self.assertIn("MoonfallBossPhase::ChooseBasic(BossChoices,static_cast<unsigned>(FMath::RandRange(0,11)))", self.enemy_cpp)
        self.assertIn("MoonfallBossPhase::CommitBasic(BossBasicBag,Pattern);", self.enemy_cpp)
        self.assertIn("LastBossAttackPattern=Pattern;", self.enemy_cpp)
        policy = (ROOT / "MoonfallBossPhasePolicy.h").read_text(encoding="utf-8")
        self.assertIn("Choices&=~(1u<<Last);", policy)
        self.assertIn("Bag.Remaining&=~(1u<<Pattern);", policy)
        commit = self.enemy_cpp.split("// Only the actual basic attack consumes its bag entry", 1)[1].split("// Snapshot weakness", 1)[0]
        self.assertIn("!bDivineSignatureActive&&BossSpecialMove==0&&ActiveGuardianFootprint<0", commit)
        self.assertIn("!bRangedCombatRole&&!bSanctuaryPractice", commit)
        self.assertIn("if (bBoss && BossPhase >= 2 && AttackSequence % 7 == 0)", self.enemy_cpp)
        self.assertIn("LockedAttackDirection = Difference.GetSafeNormal2D();", self.enemy_cpp)

    def test_twelve_stage_attack_combo_requires_real_hits_and_has_bounded_damage(self):
        self.assertIn("float HitComboWindowSeconds = 2.f;", self.hero_h)
        self.assertIn("float HitComboDamagePerStage = 0.04f;", self.hero_h)
        self.assertIn("int32 HitComboStage = 0;", self.hero_h)
        self.assertIn("float LastSuccessfulHitAt = -100.f;", self.hero_h)
        self.assertIn("void OnSuccessfulHitCombo(int32 Stage, bool bLeftHand);", self.hero_h)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("Time - LastSuccessfulHitAt <= ComboWindow", cast)
        self.assertIn("LastHitComboTarget.IsValid() && LastHitComboTarget.Get() == Enemy", cast)
        self.assertIn("const bool bComboAlive = bSameTarget &&", cast)
        self.assertIn("FMath::Clamp(HitComboWindowSeconds, 0.5f, 4.f)", cast)
        self.assertIn("FMath::Clamp(HitComboDamagePerStage, 0.f, 0.12f)", cast)
        self.assertIn("HitComboMultiplier = 1.f + ComboStepBonus", cast)
        self.assertIn("* CounterMultiplier * MomentumBonus * HitComboMultiplier", cast)
        self.assertIn("(1.f + GetMasteryBonus()) * (1.f + GetVersatilityBonus())", cast)
        self.assertIn("if (ActualSpellDamage > 0.f) {", cast)
        self.assertIn("HitComboStage = bComboAlive ? (IncomingStage >= 12 ? 1 : IncomingStage + 1) : 1;", cast)
        self.assertIn("const int32 EffectiveIncomingStage = IncomingStage == 12 ? 0 : IncomingStage;", cast)
        self.assertIn("FMath::Clamp(EffectiveIncomingStage, 0, 3)", cast)
        self.assertIn("LastSuccessfulHitAt = Time;", cast)
        self.assertIn("ResolvedComboStage = HitComboStage;", cast)
        self.assertIn("if (ResolvedComboStage > 0) OnSuccessfulHitCombo(ResolvedComboStage, Hand == 0);", cast)
        for committed in ("Mana -= Costs[School] * Multiplier;", "LastCastTime[Hand] = Time;",
                          "if (bDualCast) LastCastTime[1] = Time;"):
            self.assertLess(cast.index(committed), cast.index("OnSuccessfulHitCombo(ResolvedComboStage, Hand == 0);"))
        self.assertLess(cast.index("const float ActualSpellDamage ="),
                        cast.index("OnSuccessfulHitCombo(ResolvedComboStage, Hand == 0);"))
        self.assertLess(cast.index("if (School == 3 && Health >= MaxHealth) return false;"),
                        cast.index("const float HitComboMultiplier"))
        injury = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("if (DamageTaken > 0.f) {", injury)
        self.assertIn("HitComboStage = 0;", injury)
        self.assertIn("LastSuccessfulHitAt = -100.f;", injury)
        self.assertNotIn("FinisherShockwave", self.hero_cpp)

    def test_perfect_parry_counterspell_is_time_limited_and_consumed_on_hit(self):
        self.assertIn("float ParryCounterWindowSeconds = 2.f;", self.hero_h)
        self.assertIn("float ParryCounterDamageMultiplier = 1.25f;", self.hero_h)
        self.assertIn("float ParryCounterUntil = -1.f;", self.hero_h)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("ParryCounterUntil = Now + FMath::Clamp(ParryCounterWindowSeconds, 0.f, 5.f)", damage)
        self.assertIn("if (DamageTaken > 0.f) {", damage)
        self.assertLess(damage.index("const float DamageTaken = PreviousHealth - Health;"),
                        damage.index("if (DamageTaken > 0.f) {",))
        self.assertLess(damage.index("if (DamageTaken > 0.f) {",),
                        damage.index("if (Health <= 0.f) {", damage.index("if (DamageTaken > 0.f) {")))
        defeat = damage.split("if (Health <= 0.f) {", 1)[1]
        for token in ("CloseResidentContext();", "WaterVerticalIntent = 0;", "DrowningExposureSeconds = 0.f;",
                      "WaterTonicRemaining = 0.f;", "StopJumping();", "EndSprint();", "EndGuard();"):
            self.assertIn(token, defeat)
        self.assertLess(defeat.index("CloseResidentContext();"), defeat.index("WaterVerticalIntent = 0;"))
        break_guard = self.hero_cpp.split("void AMoonfallHeroPawn::BreakGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::BeginGuard()", 1)[0]
        self.assertIn("ParryCounterUntil = -1.f;", break_guard)
        self.assertLess(break_guard.index("ParryCounterUntil = -1.f;"),
                        break_guard.index("OnGuardBroken();"))
        self.assertIn("FMath::IsFinite(ParryCounterWindowSeconds)", damage)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("Time <= ParryCounterUntil", cast)
        self.assertIn("FMath::Clamp(ParryCounterDamageMultiplier, 1.f, 2.f)", cast)
        self.assertIn("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));", cast)
        self.assertIn("* CounterMultiplier * MomentumBonus * HitComboMultiplier", cast)
        self.assertIn("(1.f + GetMasteryBonus()) * (1.f + GetVersatilityBonus())", cast)
        self.assertIn("if (bCounterReady && ActualSpellDamage > 0.f)", cast)
        self.assertIn("ParryCounterUntil = -1.f;", cast)
        self.assertLess(cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"),
                        cast.index("if (bCounterReady && ActualSpellDamage > 0.f)"))
        self.assertLess(cast.index("if (!IsValid(Enemy) || Enemy->Health <= 0.f) return false;"),
                        cast.index("const bool bCounterReady"))
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_spell_school_posture_weights_are_bounded_and_require_real_hits(self):
        self.assertIn("float OffensiveSpellPostureMultiplier = 1.f;", self.hero_h)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("SchoolPostureWeights[6] = {0.8f, 0.65f, 1.35f, 0.f, 1.15f, 0.9f}", cast)
        self.assertIn("MoonfallAttributes::WeaponTierSpellBonus(ValidEquippedTier(OwnedWeaponCode, 0))", cast)
        self.assertIn("? FMath::Clamp(HealthBeforeSpell - Enemy->Health, 0.f, HealthBeforeSpell) : 0.f;", cast)
        self.assertIn("ActualSpellDamage > 0.f && Enemy->Health > 0.f", cast)
        self.assertIn("FMath::IsFinite(OffensiveSpellPostureMultiplier)", cast)
        self.assertIn("FMath::Clamp(OffensiveSpellPostureMultiplier, 0.f, 3.f)", cast)
        self.assertIn("FMath::IsFinite(ExtraPosture) && ExtraPosture > 0.f", cast)
        self.assertIn("Enemy->ApplyPostureDamage(FMath::Min(ExtraPosture, 100.f));", cast)
        self.assertLess(cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"),
                        cast.index("const float ActualSpellDamage ="))
        self.assertLess(cast.index("const float ActualSpellDamage ="),
                        cast.index("Enemy->ApplyPostureDamage(FMath::Min(ExtraPosture, 100.f));"))
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_melee_callbacks_revalidate_actors_before_followups(self):
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split("void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        caster = "if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;"
        target = "!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health)"
        for callback, next_operation in (
            ("Enemy->TakeMeleeDamage(MoonfallAttributes::MeleeHitDamage(", "const float Dealt"),
            ("Enemy->ApplyPostureDamage(FMath::Clamp(ParryCounterPostureDamage, 0.f, 100.f));", "Enemy->ApplyPostureDamage(Dealt * Attack.PostureScale"),
            ("Enemy->ApplyPostureDamage(Dealt * Attack.PostureScale * (1.f+SkillMasteryBonus(MoonfallSkillMastery::Skill::Strength))", "const float Window"),
            ("Enemy->ApplyPostureDamage(FMath::Clamp(HitComboFourthHitPosture, 0.f, 30.f));", "Enemy->RegisterComboMilestone("),
        ):
            section = melee.split(callback, 1)[1].split(next_operation, 1)[0]
            self.assertIn(caster, section)
            self.assertIn(target, section)

    def test_defeat_rewards_revalidate_actors_after_callbacks(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(", 1)[1].split("\nvoid AMoonfallEnemy::", 1)[0]
        guard = "if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;"
        self.assertTrue(damage.split("OnEnemyDefeated(bLastHitWasShatter);", 1)[1].lstrip().startswith(guard))
        for callback, next_operation in (
            ("Hero->RegisterFinisherKill(", "const bool bSanctuaryPracticeReward"),
            ("Hero->AwardExperience(MoonfallQuestXP::EnemyReward(", "Hero->AwardEnemyCoins("),
        ):
            section = damage.split(callback, 1)[1].split(next_operation, 1)[0]
            self.assertIn("!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()", section)
            self.assertIn("!IsValid(Hero) || Hero->IsActorBeingDestroyed()", section)

    def test_enemy_damage_callbacks_stop_after_actor_teardown(self):
        damage = self.enemy_cpp.split("void AMoonfallEnemy::TakeSpellDamage(", 1)[1].split("\nvoid AMoonfallEnemy::", 1)[0]
        guard = "if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;"
        for callback in ("OnShatterFinisher(ActualDamage);",
                         "ApplyPostureDamage(ActualDamage * FMath::Clamp(SpellPostureScale, 0.f, 2.f));",
                         "OnBossPhaseChanged(BossPhase);",
                         "OnDivinePhaseEntered(DivineBossId, BossPhase, MoonfallBossPhase::TransitionSeconds);",
                         "OnHitFeedback(ActualDamage, Health);"):
            with self.subTest(callback=callback):
                self.assertTrue(damage.split(callback, 1)[1].lstrip().startswith(guard))

    def test_spell_callbacks_revalidate_destroyed_targets_before_followups(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        damage = cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));")
        valid = cast.index("const auto TargetUsable = [Enemy]()")
        self.assertLess(damage, valid)
        self.assertIn("IsValid(Enemy) && !Enemy->IsActorBeingDestroyed() && FMath::IsFinite(Enemy->Health)", cast)
        self.assertIn("const float ActualSpellDamage = TargetUsable()", cast)
        for condition in ("TargetUsable() && bNewPostureMilestone",
                          "TargetUsable() && Enemy->Health > 0.f && !bReduceMotion",
                          "TargetUsable() && ActualSpellDamage > 0.f",
                          "TargetUsable() && Enemy->Health > 0.f && FMath::IsFinite(ParryCounterPostureDamage)"):
            self.assertLess(valid, cast.index(condition))
        self.assertIn("if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;", cast)
        self.assertLess(cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"),
                        cast.index("Mana -= Costs[School] * Multiplier;"))

    def test_counterspell_posture_pressure_requires_real_spell_damage(self):
        self.assertIn("float ParryCounterPostureDamage = 15.f;", self.hero_h)
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("const float SpellDamage =", cast)
        self.assertIn("!FMath::IsFinite(SpellDamage) || SpellDamage <= 0.f", cast)
        self.assertIn("const float HealthBeforeSpell = Enemy->Health;", cast)
        self.assertIn("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));", cast)
        self.assertIn("if (bCounterReady && ActualSpellDamage > 0.f)", cast)
        self.assertIn("Enemy->Health > 0.f && FMath::IsFinite(ParryCounterPostureDamage)", cast)
        self.assertIn("Enemy->ApplyPostureDamage(FMath::Clamp(ParryCounterPostureDamage, 0.f, 100.f));", cast)
        self.assertIn("ParryCounterUntil = -1.f;", cast)
        self.assertLess(cast.index("!FMath::IsFinite(SpellDamage)"), cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"))
        self.assertLess(cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"), cast.index("if (bCounterReady && ActualSpellDamage > 0.f)"))
        self.assertLess(cast.index("Enemy->ApplyPostureDamage("), cast.index("ParryCounterUntil = -1.f;"))
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_dodge_immunity_cannot_overlap_new_guard_parry(self):
        guard = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        self.assertIn("GetWorld()->GetTimeSeconds() < DamageImmunityUntil", guard)
        self.assertLess(guard.index("GetWorld()->GetTimeSeconds() < DamageImmunityUntil"),
                        guard.index("bGuarding = true;"))
        self.assertLess(guard.index("GetWorld()->GetTimeSeconds() < DamageImmunityUntil"),
                        guard.index("ParryWindowEndsAt = Now +"))
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()", 1)[0]
        self.assertIn("DamageImmunityUntil = Now + 0.24f;", dodge)
        self.assertIn("EndGuard();", dodge)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)

    def test_guard_break_cooldown_without_hud_warning(self):
        self.assertIn("float GuardBrokenUntil = 0.f;", self.hero_h)
        self.assertIn("float GuardBreakRecoverySeconds = 1.0f;", self.hero_h)
        self.assertIn("void OnGuardBroken();", self.hero_h)
        self.assertIn("void AMoonfallHeroPawn::BreakGuard()", self.hero_cpp)
        guard_break = self.hero_cpp.split("void AMoonfallHeroPawn::BreakGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::BeginGuard()", 1)[0]
        self.assertIn("if (!bGuarding || !GetWorld()) return;", guard_break)
        self.assertIn("EndGuard();", guard_break)
        self.assertIn("FMath::IsFinite(GuardBreakRecoverySeconds)", guard_break)
        self.assertIn("FMath::Clamp(GuardBreakRecoverySeconds, 0.f, 3.f) : 1.f;", guard_break)
        self.assertIn("GuardBrokenUntil = GetWorld()->GetTimeSeconds() + RecoverySeconds;", guard_break)
        self.assertIn("OnGuardBroken();", guard_break)
        guard_start = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split(
            "void AMoonfallHeroPawn::EndGuard()", 1)[0]
        self.assertIn("GetWorld()->GetTimeSeconds() < GuardBrokenUntil", guard_start)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("if (Stamina < GuardStaminaCost && bGuarding)", damage)
        self.assertIn("Insufficient stamina breaks guard without granting free damage reduction.", damage)
        self.assertIn("bConfirmedGuardBreak=true;\n   BreakGuard();",damage)
        self.assertIn("BreakGuard();", damage)
        self.assertNotIn('TEXT("GUARD BROKEN")', self.hud)
        self.assertNotIn("Hero->GuardBrokenUntil", self.hud)

    def test_guard_and_parry_are_bounded_and_input_driven(self):
        self.assertIn('BindAction(TEXT("Guard"), IE_Pressed', self.hero_cpp)
        self.assertIn('BindAction(TEXT("Guard"), IE_Released', self.hero_cpp)
        self.assertIn('void AMoonfallHeroPawn::BeginGuard()', self.hero_cpp)
        self.assertIn('void AMoonfallHeroPawn::EndGuard()', self.hero_cpp)
        self.assertIn("NextParryAt = Now + FMath::Clamp(ParryCooldownSeconds, 0.3f, 2.f);", self.hero_cpp)
        self.assertIn("Stamina < GuardStaminaCost) return;", self.hero_cpp)
        self.assertIn("if (Health <= 0.f) {", self.hero_cpp)
        self.assertIn("bAtlasOpen = false;", self.hero_cpp)
        self.assertIn("AtlasDiscoveredShrineLocations.Reset();", self.hero_cpp)
        self.assertIn("AtlasDiscoveredShrineNames.Reset();", self.hero_cpp)
        self.assertIn("ParryWindowEndsAt = -1.f", self.hero_cpp)
        self.assertIn("DamageAfterGuard *= 0.4f", self.hero_cpp)
        self.assertIn("Stamina = FMath::Clamp(Stamina - RequiredGuardCost, 0.f, MaxStamina)", self.hero_cpp)
        self.assertNotIn("Mana -= 4.f", self.hero_cpp)
        self.assertIn("if (Stamina < GuardStaminaCost && bGuarding)", self.hero_cpp)
        self.assertIn("OnGuardImpact(ArmoredDamage - DamageAfterGuard, bPerfectParry)", self.hero_cpp)
        self.assertIn('void AMoonfallHeroPawn::OpenOptions() {', self.hero_cpp)

    def test_directional_melee_uses_locked_windup_facing(self):
        self.assertIn("FVector LockedAttackDirection = FVector::ZeroVector;", self.enemy_h)
        self.assertEqual(self.enemy_cpp.count("LockedAttackDirection = Difference.GetSafeNormal2D();"), 1)
        self.assertEqual(self.enemy_cpp.count("LockedAttackDirection = FollowUpDifference.GetSafeNormal2D();"), 1)
        continuation = self.enemy_cpp.split("// Synchronous damage/presentation callbacks can replace the player,", 1)[1].split("// Keep the enemy committed to a telegraphed strike", 1)[0]
        for token in ("!HasLiveEncounterParent()", "Hero->GetWorld()!=GetWorld()", "!Hero->IsPlayerControlled()",
                      "UGameplayStatics::GetPlayerPawn(this,0)!=Hero", "CachedHero.Get()!=Hero",
                      "GetWorld()->IsPaused()", "CanContinueCombo(ResolvedOpenerPhase,BossPhase,Now",
                      "HitReactionEndsAt,PostureBrokenUntil,WindupEndsAt,BossPhaseMessageUntil"):
            self.assertIn(token, continuation)
        followup = continuation.split("// The follow-up has its own tell and can be dodged or interrupted.", 1)[1].split("} else {", 1)[0]
        self.assertIn("const FVector FollowUpDifference = Hero->GetActorLocation() - GetActorLocation();", followup)
        invalid = followup.split("if (FollowUpDifference.ContainsNaN())", 1)[1].split("}", 1)[0]
        for reset in ("bComboSecondHitPending = false;", "bComboSecondHitActive = false;", "return;"):
            self.assertIn(reset, invalid)
        self.assertLess(continuation.index("CanContinueCombo("), continuation.index("LockedAttackDirection = FollowUpDifference.GetSafeNormal2D();"))
        self.assertLess(followup.index("FollowUpDifference.ContainsNaN()"), followup.index("LockedAttackDirection = FollowUpDifference.GetSafeNormal2D();"))
        self.assertLess(followup.index("LockedAttackDirection = FollowUpDifference.GetSafeNormal2D();"), followup.index("BossWarningEndTime = WindupEndsAt;"))
        self.assertIn("const bool bSpinningSweep = bBoss && BossSpecialMove == 4;", self.enemy_cpp)
        self.assertIn("const bool bWithinAttackArc", self.enemy_cpp)
        self.assertIn("bWithinAttackArc && Distance <= AttackRange * CurrentAttackRangeMultiplier;", self.enemy_cpp)
        self.assertIn("if (bWithinDivineMarker || bWithinBasicAttack)", self.enemy_cpp)

    def test_enemy_attacks_cannot_go_through_cover(self):
        self.assertIn("SightParams.AddIgnoredActor(this)", self.enemy_cpp)
        self.assertIn("LineTraceSingleByChannel(", self.enemy_cpp)
        self.assertIn("if (!bBlocked)", self.enemy_cpp)

    def test_hero_damage_respects_dodge_immunity(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount) {", 1)[1].split("\n}", 1)[0]
        self.assertIn("GetWorld()->GetTimeSeconds() < DamageImmunityUntil", damage)
        self.assertLess(damage.index("DamageImmunityUntil"), damage.index("Health = FMath::Max"))

    def test_player_and_enemy_health_are_clamped_to_zero(self):
        self.assertIn("Health = FMath::Max(0.f, Health - DamageAfterGuard)", self.hero_cpp)
        self.assertIn("const float ArmoredDamage = bApplyingDrowningDamage ? Amount : Amount *", self.hero_cpp)
        self.assertIn("Health = FMath::Max(0.0f, Health -", self.enemy_cpp)

    def test_enemy_level_scaling_is_spawn_only(self):
        begin = self.enemy_cpp.split("void AMoonfallEnemy::BeginPlay() {", 1)[1].split("\n}", 1)[0]
        self.assertIn("SpawnBalanceLevel = bSanctuaryPracticeAtSpawn ? 1", begin)
        self.assertIn("IsValid(Player) ? FMath::Clamp(Player->Level, 1, 100) : 1", begin)
        self.assertIn("MoonfallAttributes::EnemyHealthScaleBps(SpawnBalanceLevel,bElite||bBoss)", begin)
        self.assertIn("MoonfallAttributes::EnemyDamageScaleBps(SpawnBalanceLevel)", begin)
        self.assertIn("Health = FMath::Clamp(BaseHealth, 1.f, 100000.f) * HPScale", begin)
        self.assertIn("AttackDamage = FMath::Clamp(BaseDamage, 1.f, 10000.f) * DamageScale", begin)

    def test_offensive_spell_requires_live_target(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (!IsValid(Enemy) || Enemy->Health <= 0.f) return false", cast)
        self.assertLess(cast.index("Enemy->Health <= 0.f"), cast.index("Enemy->TakeSpellDamage"))

    def test_healing_at_full_health_costs_no_mana(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (School == 3 && Health >= MaxHealth) return false", cast)
        self.assertLess(cast.index("Health >= MaxHealth"), cast.index("Mana -= Costs[School] * Multiplier"))

    def test_spell_multiplier_validated_before_cast(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertIn("!FMath::IsFinite(Multiplier)", cast)
        self.assertIn("Multiplier <= 0.f", cast)
        self.assertLess(cast.index("!FMath::IsFinite(Multiplier)"), cast.index("Mana -= Costs[School] * Multiplier"))

    def test_hostile_spell_rejects_nonfinite_enemy_health_before_mutation(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertIn("if (!IsValid(Enemy) || Enemy->Health <= 0.f) return false;", cast)
        self.assertIn("!FMath::IsFinite(Enemy->Health)", cast)
        self.assertIn("!FMath::IsFinite(Enemy->GetMaxHealthAtSpawn())", cast)
        self.assertIn("Enemy->GetMaxHealthAtSpawn() <= 0.f", cast)
        self.assertLess(cast.index("!FMath::IsFinite(Enemy->Health)"),
                        cast.index("Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));"))
        self.assertLess(cast.index("!FMath::IsFinite(Enemy->Health)"),
                        cast.index("Mana -= Costs[School] * Multiplier;"))
        self.assertLess(cast.index("!FMath::IsFinite(Enemy->Health)"),
                        cast.index("HitComboStage = bComboAlive"))

    def test_spell_resource_values_validated(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertIn("!FMath::IsFinite(Mana)", cast)
        self.assertIn("!FMath::IsFinite(SpellPowerMultiplier)", cast)
        self.assertIn("SpellPowerMultiplier <= 0.f", cast)
        self.assertLess(cast.index("!FMath::IsFinite(Mana)"), cast.index("Mana -= Costs[School] * Multiplier"))

    def test_dual_cast_checks_both_spell_indices(self):
        dual = self.hero_cpp.split("void AMoonfallHeroPawn::CastBoth()", 1)[1].split("\n}", 1)[0]
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertLess(dual.index("LeftSpell != RightSpell"), dual.index("TryCast(LeftSpell, 0, 2.f)"))
        # A shared valid school and equality to both equipped spells prove both indices.
        bounds = "School < 0 || School >= 6 || Hand < 0 || Hand > 1"
        both = "if (bDualCast && (LeftSpell != School || RightSpell != School"
        self.assertLess(cast.index(bounds), cast.index("Costs[School]"))
        self.assertLess(cast.index(bounds), cast.index("Cooldowns[School]"))
        self.assertLess(cast.index("const bool bDualCast = Hand == 0 && Multiplier == 2.f;"), cast.index(both))
        self.assertLess(cast.index(both), cast.index("Enemy->TakeSpellDamage("))
        self.assertLess(cast.index(both), cast.index("Mana -= Costs[School] * Multiplier;"))

    def test_spell_cast_validates_health_state(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "!FMath::IsFinite(MaxHealth)", "MaxHealth <= 0.f"):
            self.assertIn(guard, cast)
            self.assertLess(cast.index(guard), cast.index("Mana -= Costs[School] * Multiplier"))

    def test_spell_cast_validates_maximum_mana(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertIn("!FMath::IsFinite(MaxMana)", cast)
        self.assertIn("MaxMana <= 0.f", cast)
        self.assertLess(cast.index("MaxMana <= 0.f"), cast.index("Mana -= Costs[School] * Multiplier"))

    def test_spell_cast_rejects_overcap_health(self):
        cast = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertIn("Health > MaxHealth", cast)
        self.assertLess(cast.index("Health > MaxHealth"), cast.index("Mana -= Costs[School] * Multiplier"))

    def test_dodge_and_blocked_hit_checks_retained(self):
        self.assertIn("GetSafeNormal2D()", self.enemy_cpp)
        self.assertIn("LineTraceSingleByChannel", self.enemy_cpp)
        self.assertIn("ApplyMoonfallDamage", self.enemy_cpp)


    def test_read_only_gear_advisor_port_from_conflicted_pr_899(self):
        self.assertIn("int32 GetEquipmentUpgradeScore(int32 InventoryIndex) const;", self.hero_h)
        self.assertIn("int32 GetRecommendedEquipmentIndex() const;", self.hero_h)
        score = self.hero_cpp.split(
            "int32 AMoonfallHeroPawn::GetEquipmentUpgradeScore(int32 InventoryIndex) const", 1
        )[1].split("int32 AMoonfallHeroPawn::GetRecommendedEquipmentIndex() const", 1)[0]
        recommendation = self.hero_cpp.split(
            "int32 AMoonfallHeroPawn::GetRecommendedEquipmentIndex() const", 1
        )[1].split("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[0]
        for contract in ("InventoryItemCodes.IsValidIndex(InventoryIndex)",
                         "ReadOwnedEquipmentLoadout(*this)",
                         "MoonfallEquipmentLayout::CandidateImprovement(InventoryItemCodes[InventoryIndex], EquippedCodes,"):
            self.assertIn(contract, score)
        for preview in (score, recommendation):
            self.assertIn("MoonfallEquipmentLayout::FLoadout EquippedCodes", preview)
            self.assertIn("MoonfallEquipmentLayout::ActiveSlotCount", preview)
            self.assertNotIn("Health <=", preview)
            self.assertNotIn("IsFinite(Health)", preview)
        self.assertIn("MoonfallEquipmentLayout::FCandidateAdvisor Advisor(EquippedCodes,MoonfallEquipmentLayout::ActiveSlotCount);", recommendation)
        self.assertIn("Advisor.Improvement(InventoryItemCodes[Index])", recommendation)
        self.assertLess(recommendation.index("FCandidateAdvisor Advisor"), recommendation.index("for (int32 Index"))
        self.assertNotIn("CandidateImprovement(InventoryItemCodes[Index]", recommendation)
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        self.assertIn("return FCandidateAdvisor(Worn,ActiveSlots).Improvement(Candidate);", policy)
        self.assertLess(recommendation.index("ReadOwnedEquipmentLoadout(*this)"), recommendation.index("for (int32 Index"))
        self.assertNotIn("GetEquipmentUpgradeScore(Index)", recommendation)
        self.assertNotIn("InventoryItemCodes.Contains(", recommendation)
        self.assertIn("Improvement > BestImprovement", recommendation)
        self.assertIn("return INDEX_NONE;", recommendation)
        for forbidden in ("EquipInventoryItem(", "SaveWorldProgress(", "InventoryItemCodes.Add(",
                          "InventoryItemCodes.Remove", "InventoryItemCodes.Sort("):
            self.assertNotIn(forbidden, score + recommendation)


    def test_inventory_advisor_is_read_only_and_scans_selected_row_only(self):
        bag = self.hud.split("if (Hero->bInventoryOpen)", 1)[1].split(
            "// Nearest living boss", 1)[0]
        self.assertIn("const bool bAdvisorHasSelection = Hero->InventoryItemCodes.IsValidIndex(Selected);", bag)
        self.assertIn("CachedAdvisorScore = bAdvisorHasSelection ? Hero->GetEquipmentUpgradeScore(Selected) : 0", bag)
        self.assertIn("if (bRefreshAdvisor) {", bag)
        self.assertIn("const double AdvisorNow = FPlatformTime::Seconds();", bag)
        self.assertIn("FMath::IsFinite(AdvisorNow) && AdvisorNow >= 0.0", bag)
        self.assertIn("!bAdvisorClockValid || !bAdvisorScoreCached", bag)
        self.assertIn("AdvisorNow < AdvisorScoreUpdatedAt", bag)
        self.assertIn("AdvisorNow - AdvisorScoreUpdatedAt >= 0.25", bag)
        self.assertIn("bAdvisorScoreCached = bAdvisorClockValid;", bag)
        for field in ("CachedAdvisorCount != Count", "CachedAdvisorSelected != Selected",
                      "CachedAdvisorSelectedCode != AdvisorCode",
                      "CachedAdvisorWeapon != Hero->EquippedWeaponCode",
                      "CachedAdvisorArmor != Hero->EquippedArmorCode",
                      "CachedAdvisorAccessory != Hero->EquippedAccessoryCode",
                      "CachedAdvisorLoadoutHash != AdvisorLoadoutHash",
                      "CachedAdvisorInventoryRevision != AdvisorInventoryRevision"):
            self.assertIn(field, bag)
        hud_header = (ROOT / "MoonfallCombatHUD.h").read_text(encoding="utf-8")
        self.assertIn("double AdvisorScoreUpdatedAt = -1.0;", hud_header)
        self.assertIn("bool bAdvisorScoreCached = false;", hud_header)
        self.assertIn("TWeakObjectPtr<const AMoonfallHeroPawn> CachedAdvisorHero;", hud_header)
        self.assertIn("CachedAdvisorHero.Get() != Hero", bag)
        self.assertIn("CachedAdvisorHero = Hero;", bag)
        self.assertIn("Hero->GetEquipmentInventoryRevision()", bag)
        self.assertIn("CachedAdvisorInventoryRevision = AdvisorInventoryRevision;", bag)
        self.assertIn("uint32 CachedAdvisorInventoryRevision = 0;", hud_header)
        self.assertIn("GetEquipmentInventoryRevision() const { return EquipmentInventoryRevision; }", self.hero_h)
        self.assertIn("GEAR: EMPTY BAG", bag)
        self.assertIn("GEAR: UPGRADE (+%d)", bag)
        self.assertIn("GEAR: NO UPGRADE", bag)
        self.assertIn("const bool bCompactAdvisor = PanelWidth < 550.f;", bag)
        self.assertIn("if (!Hero->bInventoryOpen || Hero->bCharacterStatsOpen) bAdvisorScoreCached = false;", self.hud)
        self.assertIn("if (!IsValid(Hero)) { bAdvisorScoreCached = false; ReleaseCharacterPreview();return; }", self.hud)
        self.assertIn("int32 CachedAdvisorScore = 0;", hud_header)
        self.assertIn("GEAR ADVISOR: selected gear is an upgrade", bag)
        self.assertIn("GEAR ADVISOR: selected gear is not an upgrade", bag)
        self.assertIn("bCompactAdvisor ? TEXT(\"GEAR: EMPTY BAG\") : TEXT(\"GEAR ADVISOR: find equipment to compare\")", bag)
        self.assertIn("Top + PanelHeight - 50.f", bag)
        self.assertIn("if (PanelHeight >= 420.f)", bag)
        self.assertIn("const float HelpOffset = PanelHeight >= 500.f ? 270.f : 230.f;", bag)
        self.assertIn("Top + PanelHeight - HelpOffset + 20.f", bag)
        self.assertNotIn("Top + PanelHeight - 51.f", bag)
        self.assertNotIn("Top + PanelHeight - 68.f", bag)
        self.assertNotIn("GetRecommendedEquipmentIndex(", bag)
        advisor = bag.split("// Cache the read-only selected-row score.", 1)[1].split(
            'DrawText(TEXT("LT: equip best', 1)[0]
        for action in ("EquipInventoryItem(", "EquipBestInventoryUpgrades(", "SaveWorldProgress(",
                       "InventoryItemCodes.Add(", "InventoryItemCodes.RemoveAt("):
            self.assertNotIn(action, advisor)


    def test_mainline_dungeon_entrance_has_no_unmerged_quest_dependency(self):
        entrance_h = (ROOT / "MoonfallDungeonEntrance.h").read_text(encoding="utf-8")
        entrance_cpp = (ROOT / "MoonfallDungeonEntrance.cpp").read_text(encoding="utf-8")
        self.assertIn("class MOONFALLUNREAL_API AMoonfallDungeonEntrance", entrance_h)
        self.assertIn("void OnEntranceVisited(AMoonfallHeroPawn* Hero, int32 Zone, int32 Dungeon);", entrance_h)
        self.assertIn("PrimaryActorTick.bCanEverTick = false;", entrance_cpp)
        self.assertIn("SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap)", entrance_cpp)
        self.assertIn("ZoneIndex >= 6 || DungeonIndex < 0 || DungeonIndex >= 5", entrance_cpp)
        self.assertIn("Hero->IsPlayerControlled()", entrance_cpp)
        self.assertIn("!FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f", entrance_cpp)
        self.assertIn("if (bVisitedThisSession || !bEntranceEnabled || GetDungeonEntranceKey() == INDEX_NONE) return;", entrance_cpp)
        self.assertIn("int32 GetDungeonEntranceKey() const;", entrance_h)
        self.assertIn("return ZoneIndex * 5 + DungeonIndex;", entrance_cpp)
        self.assertIn("return INDEX_NONE;", entrance_cpp)
        self.assertIn("void SetEntranceEnabled(bool bEnabled);", entrance_h)
        self.assertIn("SetEntranceEnabled(bEntranceEnabled);", entrance_cpp)
        self.assertIn("bEntranceEnabled && !bVisitedThisSession && GetDungeonEntranceKey() != INDEX_NONE", entrance_cpp)
        self.assertIn("DiscoveryTrigger->SetGenerateOverlapEvents(false);", entrance_cpp)
        self.assertLess(entrance_cpp.index("bVisitedThisSession = true;"),
                        entrance_cpp.index("OnEntranceVisited(Hero, ZoneIndex, DungeonIndex);"))
        self.assertIn("Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)", entrance_cpp)
        self.assertIn("Hero->HasDiscoveredDungeon(ZoneIndex, DungeonIndex)", entrance_cpp)
        self.assertIn("if (!bAlreadyDiscovered)", entrance_cpp)
        self.assertLess(entrance_cpp.index("Hero->DiscoverDungeonEntrance("),
                        entrance_cpp.index("bVisitedThisSession = true;"))
        self.assertNotIn("SaveWorldProgress(", entrance_cpp)
        self.assertNotIn("AddExperience(", entrance_cpp)


    def test_v8_dungeon_ledger_preserves_old_saves_and_rejects_bad_bits(self):
        save_h = (ROOT / "MoonfallPersistentSave.h").read_text(encoding="utf-8")
        self.assertIn("UPROPERTY() int32 Version = 17;", save_h)
        self.assertIn("UPROPERTY() int32 DiscoveredDungeonMask = 0;", save_h)
        self.assertIn("Version > MaxEquipmentSaveVersion", self.hero_cpp)
        self.assertIn("Save->Version >= 8 ? Save->DiscoveredDungeonMask : 0", self.hero_cpp)
        self.assertIn("Save->DiscoveredDungeonMask = DiscoveredDungeonMask;", self.hero_cpp)
        self.assertIn("Save->Version >= 8 &&", self.hero_cpp)
        self.assertIn("~((1u << 30) - 1u)", self.hero_cpp)
        self.assertIn("bPersistentSaveWritesBlocked = true;", self.hero_cpp)

    def test_dungeon_discovery_does_not_reward_failed_saves(self):
        discovery = self.hero_cpp.split(
            "bool AMoonfallHeroPawn::DiscoverDungeonEntrance(int32 Zone, int32 Dungeon)", 1
        )[1].split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[0]
        for guard in ("Zone < 0 || Zone >= 6", "Dungeon < 0 || Dungeon >= 5",
                      "bPersistentSaveWritesBlocked", "HasDiscoveredDungeon(Zone, Dungeon)"):
            self.assertIn(guard, discovery)
        self.assertIn("DiscoveredDungeonMask = PreviousMask;", discovery)
        self.assertLess(discovery.index("if (!SaveWorldProgress())"),
                        discovery.index("OnDungeonDiscovered(Zone, Dungeon);"))
        self.assertNotIn("Experience +=", discovery)
        self.assertIn("MoonfallQuestXP::PreviewDungeonDiscovery(Level, Experience, ExperienceToNextLevel)", discovery)
        self.assertLess(discovery.index("Experience = Reward.RemainingXP;"), discovery.index("if (!SaveWorldProgress())"))
        for rollback in ("Level = PreviousLevel", "Experience = PreviousXP", "ExperienceToNextLevel = PreviousNextXP",
                         "MaxHealth = PreviousMaxHealth", "Health = PreviousHealth", "Mana = PreviousMana",
                         "SpellPowerMultiplier = PreviousSpellPower"):
            self.assertIn(rollback, discovery.split("if (!SaveWorldProgress())", 1)[1])
        self.assertLess(discovery.index("if (!SaveWorldProgress())"), discovery.index("OnHealthChanged(Health, MaxHealth);"))
        self.assertIn("return true;", discovery)
        self.assertIn("GetDiscoveredDungeonCount(int32 Zone) const", self.hero_cpp)


    def test_zone_charting_is_exactly_fifth_saved_discovery(self):
        self.assertIn("int32 GetNextUnchartedDungeonZone() const;", self.hero_h)
        self.assertIn("int32 GetTotalDiscoveredDungeons() const;", self.hero_h)
        self.assertIn("void OnDungeonZoneCharted(int32 Zone);", self.hero_h)
        section = self.hero_cpp.split(
            "bool AMoonfallHeroPawn::DiscoverDungeonEntrance(int32 Zone, int32 Dungeon)", 1
        )[1].split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[0]
        self.assertIn("GetDiscoveredDungeonCount(Zone) == 4", section)
        self.assertIn("if (bCompletesZone) OnDungeonZoneCharted(Zone);", section)
        self.assertLess(section.index("if (!SaveWorldProgress())"),
                        section.index("OnDungeonZoneCharted(Zone);"))
        next_zone = self.hero_cpp.split(
            "int32 AMoonfallHeroPawn::GetNextUnchartedDungeonZone() const", 1
        )[1].split("int32 AMoonfallHeroPawn::GetTotalDiscoveredDungeons() const", 1)[0]
        self.assertIn("GetDiscoveredDungeonCount(Zone) < 5", next_zone)
        self.assertIn("return INDEX_NONE;", next_zone)

    def test_character_page_shows_30_dungeon_exploration_progress(self):
        page = self.hud.split("if (Hero->bCharacterStatsOpen) {", 1)[1].split(
            "// Identical button rectangle", 1)[0]
        self.assertIn("DUNGEON CAMPAIGN", page)
        self.assertIn("Bosses %d / 30  |  Zones cleared %d / 6  |  Entries %d / 30", page)
        self.assertIn("Hero->GetTotalDefeatedDungeonBosses()", page)
        self.assertIn("Hero->GetClearedDungeonZoneCount()", page)
        self.assertIn("Hero->GetTotalDiscoveredDungeons()", page)
        self.assertIn("const float StatsRowHeight = FMath::Clamp(", page)
        self.assertIn('TEXT("EQUIPPED GEAR | %d SLOTS")', page)
        self.assertIn("const float StartY = Top + 123.f;", page)
        self.assertIn("Equipment power: %d", page)


    def test_main_based_dungeon_layout_has_connected_colliding_rooms(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("class MOONFALLUNREAL_API AMoonfallDungeonLayout", layout_h)
        self.assertIn("static constexpr int32 ChamberCount = 14;", layout_h)
        self.assertIn("PrimaryActorTick.bCanEverTick = false;", layout)
        self.assertIn("Floors->ClearInstances();", layout)
        self.assertIn("Walls->ClearInstances();", layout)
        self.assertIn("Chamber < ChamberCount", layout)
        self.assertIn("Chamber < ChamberCount; ++Chamber", layout)
        self.assertIn("Chamber < ChamberCount; ++Chamber", layout)
        self.assertIn("FVector(ChamberLength / 100.f, ChamberWidth / 100.f, 0.4f)", layout)
        self.assertIn("for (int32 Chamber = 1; Chamber < ChamberCount; ++Chamber)", layout)
        self.assertIn("FVector(X, Side * 315.f, 150.f)", layout)
        self.assertIn("Walls->SetCollisionResponseToAllChannels(ECR_Block);", layout)
        self.assertIn("Floors->SetCollisionResponseToAllChannels(ECR_Block);", layout)
        self.assertNotIn("UGameplayStatics::OpenLevel", layout)
        self.assertNotIn("Tick(", layout)
        self.assertNotIn("SpawnActor<", layout.split("void AMoonfallDungeonLayout::OnConstruction(", 1)[1].split("void AMoonfallDungeonLayout::BeginPlay()", 1)[0])

    def test_dungeon_layout_guards_persistence_and_once_only_final_event(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("ZoneIndex < 0 || ZoneIndex >= 6", layout)
        self.assertIn("DungeonIndex < 0 || DungeonIndex >= 5", layout)
        self.assertIn("Hero->IsPlayerControlled()", layout)
        self.assertIn("!FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f", layout)
        self.assertIn("Hero->HasDiscoveredDungeon(ZoneIndex, DungeonIndex)", layout)
        self.assertIn("Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)", layout)
        final = layout.split("void AMoonfallDungeonLayout::HandleFinalChamber(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if(bFinalChamberNotified)return;", final)
        self.assertIn("TGuardValue<bool> FinalGuard(bResolvingFinalChamber,true);", final)
        self.assertIn("!ActiveFinalBoss.IsValid() && !StartFinalBossChamber(Hero)", final)
        self.assertIn("&& !Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)) return;", final)
        self.assertLess(final.index("bFinalChamberNotified = true;"),
                        final.index("OnFinalChamberEntered(Hero);"))
        self.assertNotIn("FinalChamberTrigger->SetGenerateOverlapEvents(false);", final)
        self.assertNotIn("SaveWorldProgress(", layout)
        self.assertNotIn("GiveExperience(", layout)


    def test_seeded_dungeon_chamber_types_and_nonblocking_hazard_preview(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("int32 GetEffectiveLayoutSeed() const;", layout_h)
        self.assertIn("int32 GetRandomizedHazardChamber(int32 HazardIndex) const;", layout_h)
        query = layout.split("int32 AMoonfallDungeonLayout::GetRandomizedHazardChamber(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (HazardIndex < 0 || HazardIndex >= 3) return INDEX_NONE;", query)
        self.assertIn("BuildHazardChambers(Chambers);", query)
        self.assertIn("return Chambers[HazardIndex];", query)
        self.assertIn("bRandomizeChambers ? LayoutRandom.FRandRange(-55.f, 55.f) : 0.f", layout)
        self.assertIn("FVector(X + Offset + OffsetJitter, Side * 335.f, 150.f)", layout)
        self.assertIn("int32 GetChamberType(int32 ChamberIndex) const;", layout_h)
        self.assertIn("void OnChamberEntered(AMoonfallHeroPawn* Hero, int32 ChamberIndex, int32 ChamberType);", layout_h)
        self.assertIn("TArray<TObjectPtr<UBoxComponent>> ChamberTriggers;", layout_h)
        self.assertIn("return RoomRandom.RandRange(1, 4);", layout)
        self.assertIn("FRandomStream Stream(GetEffectiveLayoutSeed());", layout)
        self.assertIn("Swap(Candidates[Index], Candidates[Choice]);", layout)
        self.assertIn("const int32 Choice = Stream.RandRange(Index, 11);", layout)
        self.assertIn("HazardPlates->SetCollisionEnabled(ECollisionEnabled::NoCollision);", layout)
        self.assertIn("HazardPlates->ClearInstances();", layout)
        self.assertIn("FVector(Chamber * ChamberLength, Side, 8.f)", layout)
        self.assertIn("return 6;", layout)
        self.assertIn("return 0;", layout)

    def test_dungeon_shrine_restores_health_and_mana_once_per_entry(self):
        h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        cpp = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("float ShrineManaRestore = 35.f;", h)
        self.assertIn("float ShrineHealthRestore = 35.f;", h)
        reward = cpp.split("bool AMoonfallDungeonLayout::RestoreChamberVitals(", 1)[1].split("\n}", 1)[0]
        for guard in ("GetChamberType(ChamberIndex) != 3", "!FMath::IsFinite(ShrineManaRestore)",
                      "!FMath::IsFinite(Hero->Mana)", "!FMath::IsFinite(Hero->MaxMana)",
                      "!FMath::IsFinite(ShrineHealthRestore)", "!FMath::IsFinite(Hero->MaxHealth)",
                      "Hero->MaxHealth < Hero->Health",
                      "Hero->IsActorBeingDestroyed()", "Hero->bTalentWebOpen"):
            self.assertIn(guard, reward)
        self.assertIn("const double ManaGain = static_cast<double>(Hero->MaxMana)", reward)
        self.assertIn("static_cast<double>(FMath::Clamp(ShrineManaRestore, 0.f, 100.f)) / 100.0", reward)
        self.assertIn("const double RestoredMana = static_cast<double>(Hero->Mana) + ManaGain;", reward)
        self.assertIn('DisplayName="Shrine Mana Restore (%)"', h)
        self.assertIn("Hero->Mana = static_cast<float>(FMath::Clamp(Restored", reward)
        self.assertIn("const double HealthGain = static_cast<double>(Hero->MaxHealth)", reward)
        self.assertIn("static_cast<double>(FMath::Clamp(ShrineHealthRestore, 0.f, 100.f)) / 100.0", reward)
        self.assertIn("const double RestoredHealth = static_cast<double>(Hero->Health) + HealthGain;", reward)
        self.assertIn('DisplayName="Shrine Health Restore (%)"', h)
        self.assertIn("Hero->Health = static_cast<float>(FMath::Clamp(RestoredHealth", reward)
        self.assertNotIn("Hero->Stamina =", reward)
        chamber = cpp.split("void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[1].split("\n}", 1)[0]
        self.assertLess(chamber.index("if ((EnteredChambersMask & Bit) != 0u)"), chamber.index("RestoreChamberVitals("))
        self.assertLess(chamber.index("RestoreChamberVitals("), chamber.index("EnteredChambersMask |= Bit;"))
        self.assertLess(chamber.index("EnteredChambersMask |= Bit;"), chamber.index("OnShrineActivated("))
        self.assertLess(chamber.index("EnteredChambersMask |= Bit;"), chamber.index("Hero->OnHealthChanged("))
        self.assertLess(chamber.index("Hero->DiscoverDungeonEntrance("), chamber.index("RestoreChamberVitals("))

    def test_dungeon_room_event_requires_safe_save_and_fires_once(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        overlap = layout.split("void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleHazardOverlap(", 1)[0]
        self.assertIn("Hero->IsPlayerControlled()", overlap)
        self.assertIn("Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)", overlap)
        self.assertIn("if ((EnteredChambersMask & Bit) != 0u) {", overlap)
        self.assertLess(overlap.index("&& !Hero->DiscoverDungeonEntrance("),
                        overlap.index("EnteredChambersMask |= Bit;"))
        self.assertLess(overlap.index("EnteredChambersMask |= Bit;"),
                        overlap.index("OnChamberEntered(Hero, ChamberIndex, ChamberType);"))
        self.assertNotIn("ApplyMoonfallDamage(", overlap)
        self.assertNotIn("SpawnActor", overlap)


    def test_dungeon_side_traps_are_avoidable_and_cooldown_bounded(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        for name in ("HazardTriggerA", "HazardTriggerB", "HazardTriggerC"):
            self.assertIn("UBoxComponent* " + name + ";", layout_h)
            self.assertIn('TEXT("' + name + '")', layout)
        self.assertIn("FVector(90.f, 90.f, 110.f)", layout)
        self.assertIn("const float Side = LayoutRandom.RandRange(0, 1) == 0 ? -315.f : 315.f;", layout)
        self.assertIn("FVector(1.8f, 1.8f, 0.1f)", layout)
        self.assertIn("Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);", layout)
        self.assertIn("AMoonfallDungeonLayout::HandleHazardOverlap", layout)
        self.assertIn("float HazardDamage = 12.f;", layout_h)
        self.assertIn("float HazardCooldownSeconds = 2.f;", layout_h)
        hazard = layout.split("void AMoonfallDungeonLayout::HandleHazardOverlap(", 1)[1].split(
            "bool AMoonfallDungeonLayout::StartCombatChamber(", 1)[0]
        self.assertIn("Hero->IsPlayerControlled()", hazard)
        self.assertIn("!FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f", hazard)
        self.assertIn("!FMath::IsFinite(HazardDamage) || HazardDamage <= 0.f", hazard)
        self.assertIn("!FMath::IsFinite(HazardCooldownSeconds)", hazard)
        self.assertIn("!FMath::IsFinite(Now) || Now < 0.f", hazard)
        self.assertIn("float LastHazardObservedTime = -1.f;", layout_h)
        self.assertIn("const bool bClockRewound = FMath::IsFinite(LastHazardObservedTime)", hazard)
        self.assertIn("Now < LastHazardObservedTime;", hazard)
        self.assertIn("LastHazardObservedTime = Now;", hazard)
        self.assertIn("const float Remaining = NextHazardDamageAt - Now;", hazard)
        self.assertIn("!bClockRewound && FMath::IsFinite(Remaining)", hazard)
        self.assertIn("Remaining > 0.f && Remaining <= 20.f", hazard)
        self.assertLess(hazard.index("Now < LastHazardObservedTime;"),
                        hazard.index("LastHazardObservedTime = Now;"))
        self.assertLess(hazard.index("LastHazardObservedTime = Now;"),
                        hazard.index("if (!bClockRewound &&"))
        self.assertIn("if (!FMath::IsFinite(Next) || Next <= Now) return;", hazard)
        self.assertLess(hazard.index("const float Remaining ="), hazard.index("NextHazardDamageAt = Next;"))
        self.assertLess(hazard.index("NextHazardDamageAt = Next;"), hazard.index("Hero->ApplyMoonfallDamage("))
        self.assertIn("FMath::Clamp(HazardCooldownSeconds, 0.5f, 20.f)", hazard)
        self.assertIn("Hero->ApplyMoonfallDamage(FMath::Clamp(HazardDamage, 0.f, 100.f));", hazard)
        self.assertLess(hazard.index("Hero->DiscoverDungeonEntrance("),
                        hazard.index("Hero->ApplyMoonfallDamage("))
        self.assertNotIn("GetWorld()->SpawnActor", hazard)


    def test_rejected_deferred_dungeon_enemy_is_not_counted(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        combat = layout.split("bool AMoonfallDungeonLayout::StartCombatChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        for guard in ("Enemy->FinishSpawning(SpawnTransform);",
                      "if (!IsValid(Enemy)) continue;",
                      "Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f",
                      "Enemy->Destroy();", "++Spawned;"):
            self.assertIn(guard, combat)
        self.assertLess(combat.index("Enemy->FinishSpawning(SpawnTransform);"),
                        combat.index("Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health)"))
        self.assertLess(combat.index("Enemy->Destroy();"), combat.index("++Spawned;"))

    def test_dungeon_bonus_rejects_invalid_health_and_preserves_atomic_retry(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        bonus = layout.split("bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", 1)[1].split(
            "int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel(", 1)[0]
        self.assertIn("if (!IsValid(Enemy)) continue;", bonus)
        self.assertIn("!FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f", bonus)
        self.assertIn("Enemy->IsActorBeingDestroyed()", bonus)
        self.assertIn("Enemy->Destroy();", bonus)
        self.assertLess(bonus.index("Enemy->FinishSpawning(SpawnTransform);"),
                        bonus.index("!FMath::IsFinite(Enemy->Health)"))
        self.assertLess(bonus.index("!FMath::IsFinite(Enemy->Health)"),
                        bonus.index("GroupActors.Add(Enemy);"))
        self.assertIn("if (!bAllSpawned || GroupActors.Num() != GroupSize)", bonus)
        self.assertLess(bonus.index("if (!bAllSpawned || GroupActors.Num() != GroupSize)"),
                        bonus.index("SpawnedBonusGroupsMask |= GroupBit;"))

    def test_dungeon_bonus_roll_plans_only_three_bounded_groups(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        plan = layout.split("void AMoonfallDungeonLayout::PlanBonusEncounter()", 1)[1].split(
            "bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", 1)[0]
        self.assertIn("if (bBonusEncounterRolled) return;", plan)
        self.assertIn("FRandomStream BonusRandom(GetEffectiveLayoutSeed() ^ 0x237B51);", plan)
        self.assertIn("BonusRandom.FRand() < 0.25f", plan)
        self.assertIn("Group < 3", plan)
        self.assertIn("BonusRandom.RandRange(5, 11)", plan)
        self.assertNotIn("SpawnActor", plan)
        self.assertIn("PlanBonusEncounter();", layout)
        self.assertIn("int32 GetBonusGroupSize(int32 GroupIndex) const;", layout_h)
        self.assertIn("int32 GetBonusGroupChamber(int32 GroupIndex) const;", layout_h)
        self.assertIn("int32 BonusGroupChambers[3] = {INDEX_NONE, INDEX_NONE, INDEX_NONE};", layout_h)
        self.assertIn("for (const int32 PreferredType : {4, 3, 2, 1})", plan)
        self.assertIn("GetChamberType(Chamber) == PreferredType", plan)
        self.assertIn("FRandomStream PlacementRandom(GetEffectiveLayoutSeed() ^ 0x6D92F1);", plan)
        self.assertIn("PlacementRandom.RandRange(Index, Candidates.Num() - 1)", plan)
        self.assertIn("Candidates.Swap(Index, SwapWith);", plan)
        self.assertIn("if (Assigned >= 3) break;", plan)
        self.assertLess(plan.index("PlacementRandom.RandRange("), plan.index("BonusGroupChambers[Assigned++]"))
        self.assertIn("BonusGroupChambers[Assigned++] = Chamber;", plan)
        self.assertIn("Assigned < 3", plan)
        self.assertIn("return bBonusEncounterActive && GroupIndex >= 0 && GroupIndex < 3", layout)
        self.assertNotIn("SpawnActor", plan)
        self.assertIn("OnBonusEncounterPlanned(bool bTriggered", layout_h)
        self.assertIn("return bBonusEncounterActive && GroupIndex >= 0 && GroupIndex < 3", layout)

    def test_bonus_groups_spawn_only_in_assigned_rooms_with_atomic_rollback(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        bonus = layout.split("bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", 1)[1].split(
            "int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel(", 1)[0]
        chamber = layout.split("void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleHazardOverlap(", 1)[0]
        self.assertIn("uint8 SpawnedBonusGroupsMask = 0;", layout_h)
        self.assertIn("const int32 GroupSize = BonusGroupSizes[Group];", bonus)
        self.assertIn("GroupSize < 5 || GroupSize > 11", bonus)
        self.assertIn("BonusGroupChambers[Candidate] == ChamberIndex", bonus)
        self.assertIn("(SpawnedBonusGroupsMask & GroupBit) != 0u", bonus)
        self.assertIn("for (TActorIterator<AMoonfallEnemy> It(World); It; ++It)", bonus)
        self.assertIn("It->GetOwner() == this && It->bBoss", bonus)
        self.assertIn("FMath::IsFinite(It->Health) && It->Health > 0.f", bonus)
        self.assertLess(bonus.index("It->GetOwner() == this && It->bBoss"),
                        bonus.index("SpawnActorDeferred<AMoonfallEnemy>"))
        self.assertIn("const int32 Column = Member / 2;", bonus)
        self.assertIn("(static_cast<float>(Column) - 2.5f) * 120.f", bonus)
        self.assertIn("(Member % 2 == 0) ? -240.f : 240.f", bonus)
        self.assertNotIn("const int32 Row = Member / 4;", bonus)
        self.assertIn("OverlapBlockingTestByChannel", bonus)
        self.assertIn("for (int32 Attempt = 0; Attempt < 3; ++Attempt)", bonus)
        self.assertIn("const float RetryX = Attempt == 0 ? 0.f : (Attempt == 1 ? 45.f : -45.f);", bonus)
        self.assertIn("ChamberIndex * ChamberLength + X + RetryX, Y, 110.f", bonus)
        self.assertIn("if (!bSpawnedMember)", bonus)
        self.assertIn("GroupActors.Add(Enemy);", bonus)
        self.assertLess(bonus.index("bSpawnedMember = true;"), bonus.index("break;", bonus.index("bSpawnedMember = true;")))
        self.assertLess(bonus.index("if (!bSpawnedMember)"), bonus.index("if (!bAllSpawned || GroupActors.Num() != GroupSize)"))
        self.assertIn("SpawnActorDeferred<AMoonfallEnemy>", bonus)
        self.assertIn("Enemy->EncounterLevelOverride = Level;", bonus)
        self.assertIn("Enemy->DungeonChamberIndex = ChamberIndex;", bonus)
        self.assertIn("if (!bAllSpawned || GroupActors.Num() != GroupSize)", bonus)
        self.assertIn("if (IsValid(Enemy)) Enemy->Destroy();", bonus)
        self.assertLess(bonus.index("GroupActors.Num() != GroupSize"),
                        bonus.index("SpawnedBonusGroupsMask |= GroupBit;"))
        self.assertIn("OnBonusGroupSpawned(Group, ChamberIndex, GroupSize);", bonus)
        self.assertLess(chamber.index("if ((EnteredChambersMask & Bit) != 0u) {"),
                        chamber.index("TrySpawnBonusGroup(Hero, ChamberIndex);"))
        self.assertNotIn("MaxLiveWorldEnemies", bonus)

    def test_dungeon_first_entry_level_lock_is_isolated_from_world_mobs(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("int32 LockedEncounterLevel = 0;", layout_h)
        self.assertIn("int32 GetOrLockEncounterLevel(const AMoonfallHeroPawn* Hero);", layout_h)
        helper = layout.split("int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleEntrance(", 1)[0]
        self.assertIn("if (LockedEncounterLevel <= 0", helper)
        self.assertIn("Hero->IsPlayerControlled()", helper)
        self.assertIn('int32 MinimumDungeonLevel = 1;', layout_h)
        self.assertIn('int32 MaximumDungeonLevel = 100;', layout_h)
        self.assertIn('UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Difficulty")', layout_h)
        self.assertIn("const int32 MinLevel = FMath::Clamp(MinimumDungeonLevel, 1, 100);", helper)
        self.assertIn("const int32 MaxLevel = FMath::Clamp(MaximumDungeonLevel, MinLevel, 100);", helper)
        self.assertIn("LockedEncounterLevel = FMath::Clamp(Hero->Level, MinLevel, MaxLevel);", helper)
        entrance = layout.split("void AMoonfallDungeonLayout::HandleEntrance(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleFinalChamber(", 1)[0]
        self.assertIn("GetOrLockEncounterLevel(Hero);", entrance)
        chamber = layout.split("bool AMoonfallDungeonLayout::StartCombatChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertIn("const int32 EncounterLevel = GetOrLockEncounterLevel(Hero);", chamber)
        self.assertIn("Enemy->EncounterLevelOverride = EncounterLevel;", chamber)
        self.assertLess(chamber.index("Enemy->EncounterLevelOverride = EncounterLevel;"),
                        chamber.index("Enemy->FinishSpawning(SpawnTransform);"))
        self.assertIn("int32 EncounterLevelOverride = 0;", self.enemy_h)
        self.assertIn("EncounterLevelOverride > 0 ? FMath::Clamp(EncounterLevelOverride, 1, 100)", self.enemy_cpp)
        self.assertIn("bSanctuaryPracticeAtSpawn ? 1", self.enemy_cpp)

    def test_dungeon_combat_spawns_existing_enemies_only_on_entry(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("int32 EnemiesPerCombatChamber = 6;", layout_h)
        self.assertIn('meta=(ClampMin="5", ClampMax="6")', layout_h)
        self.assertIn("int32 SpawnedEncounterCount = 0;", layout_h)
        self.assertIn("bool StartCombatChamber(AMoonfallHeroPawn* Hero, int32 ChamberIndex);", layout_h)
        self.assertIn("void OnChamberEncounterSpawned(AMoonfallHeroPawn* Hero, int32 ChamberIndex,", layout_h)
        chamber = layout.split("void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleHazardOverlap(", 1)[0]
        self.assertIn("ChamberType == 1 && !StartCombatChamber(Hero, ChamberIndex)", chamber)
        self.assertLess(chamber.index("StartCombatChamber(Hero, ChamberIndex)"),
                        chamber.index("EnteredChambersMask |= Bit;"))
        combat = layout.split("bool AMoonfallDungeonLayout::StartCombatChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertIn("GetChamberType(ChamberIndex) != 1", combat)
        self.assertIn("const int32 MaxDungeonEncounterSpawns = (ChamberCount - 2) * 6;", combat)
        self.assertIn("MaxDungeonEncounterSpawns - SpawnedEncounterCount", combat)
        self.assertNotIn("MaxLiveWorldEnemies", combat)
        self.assertNotIn("PerformanceSpawnBudget", combat)
        self.assertNotIn("GetWorld()->GetDeltaSeconds()", combat)
        self.assertIn("if (Remaining < Requested) return false;", combat)
        self.assertIn("const int32 Count = Requested;", combat)
        self.assertIn("EncounterRandom.RandRange(5, FMath::Clamp(EnemiesPerCombatChamber, 5, 6))", combat)
        self.assertIn("if (Remaining == 0) return false;", combat)
        self.assertNotIn("if (Remaining == 0) return true;", combat)
        self.assertIn("EncounterRandom.RandRange(5, FMath::Clamp(EnemiesPerCombatChamber, 5, 6))", combat)
        self.assertIn("const bool bEliteEncounter = EncounterRandom.RandRange(0, 4) == 0;", combat)
        self.assertIn("const int32 Requested = bEliteEncounter ? 1", combat)
        self.assertIn("for (int32 Attempt = 0; Attempt < 3; ++Attempt)", combat)
        self.assertIn("const float RetryX = Attempt == 0 ? 0.f : (Attempt == 1 ? 70.f : -70.f);", combat)
        self.assertIn("const float RetrySide = Attempt == 0 ? 0.f : (Attempt == 1 ? -70.f : 70.f);", combat)
        self.assertIn("Side + RetrySide, 100.f", combat)
        self.assertIn("break; // Successful slot: never produce more than Count enemies.", combat)
        self.assertLess(combat.index("for (int32 Attempt = 0; Attempt < 3; ++Attempt)"),
                        combat.index("SpawnActorDeferred<AMoonfallEnemy>"))
        self.assertLess(combat.index("++Spawned;"),
                        combat.index("break; // Successful slot: never produce more than Count enemies."))
        self.assertIn("const float Side = (Index % 2 == 0) ? -200.f : 200.f;", combat)
        self.assertIn("const float OffsetX = (Index / 2 - 1) * 275.f", combat)
        self.assertIn("SpawnActorDeferred<AMoonfallEnemy>", combat)
        self.assertIn("AdjustIfPossibleButDontSpawnIfColliding", combat)
        self.assertIn("Enemy->bElite = bEliteEncounter;", combat)
        self.assertIn("Enemy->bBoss = false;", combat)
        self.assertLess(combat.index("Enemy->bElite = bEliteEncounter;"),
                        combat.index("Enemy->FinishSpawning(SpawnTransform);"))
        self.assertIn("if (Remaining < Requested) return false;", combat)
        self.assertIn("const int32 Count = Requested;", combat)
        self.assertIn("TArray<AMoonfallEnemy*, TInlineAllocator<6>> SpawnedActors;", combat)
        self.assertNotIn("SpawnedActors.Reserve(Count);", combat)
        self.assertIn("bool bAllSurvived = Spawned == Count;", combat)
        self.assertIn("Enemy->GetOwner() != this", combat)
        self.assertLess(combat.index("if (!bAllSurvived)"), combat.index("SpawnedEncounterCount += Spawned;"))
        self.assertIn("SpawnedActors.Add(Enemy);", combat)
        self.assertIn("if (!bAllSurvived) {", combat)
        self.assertIn("if (IsValid(Enemy)) Enemy->Destroy();", combat)
        self.assertIn("SpawnedEncounterCount += Spawned;", combat)
        self.assertLess(combat.index("if (!bAllSurvived) {"),
                        combat.index("SpawnedEncounterCount += Spawned;"))
        self.assertLess(combat.index("for (AMoonfallEnemy* Enemy : SpawnedActors)"),
                        combat.index("return false;", combat.index("if (!bAllSurvived) {")))
        self.assertNotIn("const int32 Count = FMath::Min(Remaining, Requested);", combat)
        self.assertNotIn("UGameplayStatics::OpenLevel", combat)


    def test_v9_dungeon_treasure_save_and_atomic_pickup(self):
        saved = (ROOT / "MoonfallPersistentSave.h").read_text(encoding="utf-8")
        loot = (ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("TArray<int32> DungeonTreasureStates;", saved)
        self.assertIn("Save->DungeonTreasureStates = DungeonTreasureStates;", self.hero_cpp)
        self.assertIn("Save->Version >= 9", self.hero_cpp)
        self.assertIn("DungeonTreasureStates.Num() > 420", self.hero_cpp)
        self.assertIn("DungeonTreasureStates = Previous;", self.hero_cpp)
        self.assertIn("DungeonTreasureStates[DungeonTreasureKey] = -1;", self.hero_cpp)
        self.assertIn("DungeonTreasureStates[DungeonTreasureKey] = PreviousTreasureState;", self.hero_cpp)
        self.assertIn("Hero->CollectDungeonTreasureCode(ItemCode, RewardZone, RewardDungeon, RewardChamber)", loot)
        self.assertIn("GetOrCreateDungeonTreasureCode(", layout)
        self.assertIn("Hero->GetDungeonTreasureState(ZoneIndex, DungeonIndex, ChamberIndex) == -1", layout)
        self.assertIn("SpawnedTreasure[ChamberIndex].IsValid()", layout)
        self.assertIn("Loot->InitializeDungeonReward(ZoneIndex, DungeonIndex, ChamberIndex);", layout)
        self.assertIn("if (ChamberType == 2 && !SpawnTreasureChamber(Hero, ChamberIndex)) return;", layout)
        self.assertIn("const int32 Rarity = Stream.RandRange(2, 5);", self.hero_cpp)


    def test_full_six_zone_dungeon_network_integrated_in_continuous_world(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text(encoding="utf-8")
        mode_h = (ROOT / "MoonfallUnrealGameMode.h").read_text(encoding="utf-8")
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        arena_h = (ROOT / "MoonfallArena.h").read_text(encoding="utf-8")
        self.assertIn('#include "MoonfallDungeonLayout.h"', mode)
        self.assertIn('GetWorld()->SpawnActor<AMoonfallArena>', mode)
        self.assertIn('SpawnActorDeferred<AMoonfallDungeonLayout>', mode)
        self.assertIn('static constexpr int32 DungeonZoneCount = 6;', mode_h)
        self.assertIn('static constexpr int32 DungeonsPerZone = 5;', mode_h)
        self.assertIn('static constexpr int32 TotalDungeons = DungeonZoneCount * DungeonsPerZone;', mode_h)
        self.assertIn('static constexpr float DungeonLaneSpacing = 1350.f;', mode_h)
        self.assertIn('ZoneIndex * DungeonsPerZone + DungeonIndex', mode)
        self.assertIn('Slot / DungeonsPerZone', mode)
        self.assertIn('Slot % DungeonsPerZone', mode)
        self.assertIn('NextDungeonSlot < TotalDungeons', mode)
        self.assertIn('constexpr int32 MaxLayoutsPerBatch = 8;', mode)
        self.assertIn('int32 DungeonLayoutsPerBatch = 2;', mode_h)
        self.assertIn('int32 ReadyDungeonCount = 0;', mode_h)
        self.assertIn('OnDungeonWorldReady(int32 ReadyCount);', mode_h)
        self.assertIn('++ReadyDungeonCount;', mode)
        self.assertIn('OnDungeonWorldReady(ReadyDungeonCount);', mode)
        self.assertIn('only %d/%d layouts ready', mode)
        self.assertIn('GetWorldTimerManager().SetTimer(', mode)
        self.assertIn('GetWorldTimerManager().ClearTimer(DungeonSpawnTimer);', mode)
        self.assertIn('ReadyDungeonSlots.SetNumZeroed(TotalDungeons);', mode)
        self.assertIn('TActorIterator<AMoonfallDungeonLayout>', mode)
        self.assertLess(mode.index('TActorIterator<AMoonfallDungeonLayout>'),
                        mode.index('SpawnActorDeferred<AMoonfallDungeonLayout>'))
        self.assertIn('Layout->ZoneIndex = Zone;', mode)
        self.assertIn('Layout->DungeonIndex = DungeonIndex;', mode)
        self.assertIn('Layout->bRandomizeChambers = true;', mode)
        self.assertLess(mode.index('Layout->DungeonIndex = DungeonIndex;'),
                        mode.index('Layout->FinishSpawning(DungeonTransform);'))
        self.assertIn('FVector(X, -3100.f, 0.f)', mode)
        self.assertIn('FRotator(0.f, -90.f, 0.f)', mode)
        self.assertNotIn('OpenLevel(', mode)
        self.assertIn('CreateBlock(FVector(-850,-1500,200),FVector(13,1,5));', arena)
        self.assertIn('CreateBlock(FVector(850,-1500,200),FVector(13,1,5));', arena)
        self.assertIn('CreateBlock(FVector(0,-2000,-20),FVector(5,10,0.4f));', arena)
        self.assertNotIn('CreateBlock(FVector(0,-1500,200),FVector(30,1,5));', arena)
        self.assertIn('UInstancedStaticMeshComponent* DungeonRoad;', arena_h)
        self.assertIn('TArray<TObjectPtr<UTextRenderComponent>> DungeonZoneSigns;', arena_h)
        self.assertIn('for (int32 Zone = 0; Zone < 6; ++Zone)', arena)
        self.assertIn('DungeonZoneSigns.Add(Sign);', arena)
        self.assertIn('Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);', arena)
        self.assertIn('DungeonRoad->SetCollisionResponseToAllChannels(ECR_Block);', arena)
        self.assertIn('for (int32 Slot = 0; Slot < 30; ++Slot)', arena)
        self.assertIn('FVector(X, -2500.f, -20.f), FVector(13.5f, 9.f, 0.4f)', arena)
        self.assertIn('DungeonRoad->AddInstance(', arena)
        # Check that the 30 adjacent physical lanes do not intersect and that
        # the public road overlaps each chamber's front edge.
        xs = [(slot - 14.5) * 1350 for slot in range(30)]
        assert len(set(xs)) == 30
        for left, right in zip(xs, xs[1:]):
            self.assertGreaterEqual(right - left, 900 + 400)
            self.assertLessEqual(right - left, 2 * 675)
        self.assertLessEqual(abs(xs[0]) + 675, 21000)
        road_min_y, road_max_y = -2500 - 450, -2500 + 450
        dungeon_floor_min_y, dungeon_floor_max_y = -3100 - 600, -3100 + 600
        bridge_min_y, bridge_max_y = -2000 - 500, -2000 + 500
        self.assertGreater(min(road_max_y, dungeon_floor_max_y) -
                           max(road_min_y, dungeon_floor_min_y), 100)
        self.assertGreater(min(road_max_y, bridge_max_y) -
                           max(road_min_y, bridge_min_y), 100)
        # Preserve the original divine encounters, residents, and shrines.
        for token in ('AMoonfallCheckpointShrine', 'AMoonfallWorldNPC',
                      'FeaturedDivineBossId', 'FName(TEXT("z_void_reaper"))',
                      'FName(TEXT("nyra_eclipse_queen"))'):
            self.assertIn(token, arena)


    def test_native_unreal_dungeon_automation_suite_is_present(self):
        native = (ROOT / "MoonfallDungeonWorldTests.cpp").read_text(encoding="utf-8")
        self.assertIn("#if WITH_DEV_AUTOMATION_TESTS", native)
        self.assertIn("Moonfall.Dungeons.All30EntranceLocations", native)
        self.assertIn("Moonfall.Dungeons.SeededRoomArchetypes", native)
        self.assertIn("EAutomationTestFlags::EditorContext", native)
        self.assertIn("GetDefault<AMoonfallUnrealGameMode>()", native)
        self.assertIn("GetDefault<AMoonfallDungeonLayout>()", native)
        self.assertIn("for (int32 Zone = 0; Zone < 6; ++Zone)", native)
        self.assertIn("for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon)", native)
        self.assertIn('Locations.Num(), 30', native)
        self.assertIn('Hazards, 3', native)
        self.assertIn('Dungeon 5 rejected', native)
        self.assertIn('Zone 6 rejected', native)
        self.assertIn('return !HasAnyErrors();', native)
        self.assertNotIn("World->SpawnActor", native)


    def test_dynamic_nav_invokers_and_dungeon_map_retrofit_are_guarded(self):
        engine = (ROOT.parents[1] / "Config" / "DefaultEngine.ini").read_text(encoding="utf-8")
        creator = (ROOT.parents[1] / "Build" / "Create-StartupLevel.py").read_text(encoding="utf-8")
        retrofit = (ROOT.parents[1] / "Build" / "Upgrade-DungeonNavigation.py").read_text(encoding="utf-8")
        self.assertIn("bGenerateNavigationOnlyAroundNavigationInvokers=True", engine)
        self.assertIn("RuntimeGeneration=Dynamic", engine)
        self.assertIn("UNavigationInvokerComponent* DungeonNavigationInvoker;", self.hero_h)
        self.assertIn('#include "NavigationInvokerComponent.h"', self.hero_cpp)
        self.assertIn("CreateDefaultSubobject<UNavigationInvokerComponent>", self.hero_cpp)
        self.assertIn("SetGenerationRadii(3000.f, 5000.f)", self.hero_cpp)
        self.assertIn("Moonfall_DungeonWorld_NavBounds", creator)
        self.assertIn("unreal.Vector(0.0, -10000.0, 100.0)", creator)
        self.assertIn("unreal.Vector(225.0, 115.0, 6.0)", creator)
        self.assertIn("Create-StartupLevel.py", (ROOT.parents[1] / "Build" / "Build-Windows.ps1").read_text(encoding="utf-8"))
        self.assertIn("upgrade_existing_map_navigation()", retrofit)
        self.assertIn("if matching:", retrofit)
        self.assertIn("shutil.copy2(level_file, backup)", retrofit)
        self.assertLess(retrofit.index("shutil.copy2(level_file, backup)"),
                        retrofit.index("nav = actors.spawn_actor_from_class("))
        self.assertIn("nav.get_actor_bounds(False)", retrofit)
        self.assertIn("actors.destroy_actor(nav)", retrofit)
        self.assertLess(retrofit.index("nav.get_actor_bounds(False)"),
                        retrofit.index("save_current_level()"))
        self.assertNotIn("new_level(", retrofit)
        self.assertNotIn("remove(", retrofit)
        self.assertIn("return", retrofit)


    def test_native_dungeon_readme_matches_required_test_runner(self):
        readme = (ROOT.parents[1] / "README.md").read_text(encoding="utf-8")
        section = readme.split("## Native UE5.4 dungeon verification", 1)[1].split(
            "The **new startup map generator**", 1)[0]
        runner = (ROOT.parents[1] / "Build" / "Test-DungeonNative.ps1").read_text(encoding="utf-8")
        self.assertIn("Test-DungeonNative.ps1", section)
        self.assertIn("compile", section.lower())
        self.assertIn("There is no `-SkipBuild` option.", section)
        expected = [
            "Moonfall.Dungeons.All30EntranceLocations",
            "Moonfall.Dungeons.SeededRoomArchetypes",
            "Moonfall.Dungeons.BossVictoryLedgerDefaults",
            "Moonfall.Dungeons.BossVictorySaveRoundTrip",
            "Moonfall.Controls.CurrentInputContract",
            "Moonfall.Quests.ResidentSaveRoundTrip",
            "Moonfall.Dungeons.EquipmentSaveRoundTrip",
            "Moonfall.World.CelestialSaveRoundTrip",
            "Moonfall.Equipment.ShieldBoundary",
            "Moonfall.Equipment.ShieldSaveMigration",
        ]
        # Check the actual PowerShell $required array, not merely names that
        # might occur in comments, unrelated strings or example commands.
        required_array = runner.split("$required = @(", 1)[1].split("\n)", 1)[0]
        runner_names = [
            value.strip().rstrip(",").strip("'").strip('"')
            for value in required_array.splitlines()
            if value.strip() and not value.strip().startswith("#")
        ]
        import re
        readme_names = re.findall(r"^\s*\d+\. `(Moonfall\.[A-Za-z0-9_.]+)`\s*$", section, re.MULTILINE)
        self.assertEqual(runner_names, expected)
        self.assertEqual(readme_names, expected)
        workflow = (ROOT.parents[2] / ".github" / "workflows" / "windows-unreal-preflight.yml").read_text(encoding="utf-8")
        workflow_array = workflow.split("$requiredTests = @(", 1)[1].split(")", 1)[0]
        self.assertEqual(re.findall(r"'(Moonfall\.[A-Za-z0-9_.]+)'", workflow_array), expected)
        self.assertIn("all ten required tests passed", workflow)
        self.assertIn("EditorExitCode=0", section)
        self.assertIn("AnyNativeTestFailed=False", section)
        self.assertIn("compile_on_self_hosted=true", section)
        self.assertIn("moonfall-unreal-native-dungeon-test-evidence", section)
        self.assertNotIn("Use `-SkipBuild`", section)
        self.assertNotIn("$SkipBuild", runner)

    def test_windows_native_unreal_runner_fails_closed_on_missing_results(self):
        script = (ROOT.parents[1] / "Build" / "Test-DungeonNative.ps1").read_text(encoding="utf-8")
        self.assertIn("Test-UnrealEngineVersion.ps1", script)
        self.assertIn("Build-Windows.ps1", script)
        self.assertIn("-CompileOnly", script)
        self.assertNotIn("$SkipBuild", script)
        self.assertIn("if (-not $?) { throw 'Native UE5 Win64 compilation command failed.' }", script)
        self.assertIn("if ($LASTEXITCODE -ne 0)", script)
        self.assertLess(script.index("Build-Windows.ps1"),
                        script.index("& $editor $project"))
        self.assertIn("UnrealEditor-Cmd.exe", script)
        self.assertIn("Moonfall.Dungeons.All30EntranceLocations", script)
        self.assertIn("Moonfall.Dungeons.SeededRoomArchetypes", script)
        self.assertIn("-ExecCmds=Automation RunTests Moonfall; Quit", script)
        self.assertIn("-TestExit=Automation Test Queue Empty", script)
        self.assertIn("Read-NativeAutomationResults.ps1", script)
        parser = (ROOT.parents[1] / "Build" / "Read-NativeAutomationResults.ps1").read_text(encoding="utf-8")
        for token in ("Test Completed", "Passed", "Path=", "$counts[$name] -eq 1", "AnyNativeTestFailed"):
            self.assertIn(token, parser)
        self.assertIn("Moonfall-Dungeon-TestResult.txt", script)
        self.assertIn("$editorExit -ne 0", script)
        self.assertIn("$results.Values -contains $false", script)
        self.assertIn("MOONFALL_NATIVE_DUNGEON_TESTS_PASS", script)
        self.assertLess(script.index("if (Test-Path -LiteralPath $log)"),
                        script.index("& $editor $project"))
        self.assertLess(script.index("Remove-Item -LiteralPath $report -Force"),
                        script.index("if ([string]::IsNullOrWhiteSpace($UnrealRoot))"))
        self.assertLess(script.index("Remove-Item -LiteralPath $log -Force"),
                        script.index("Build-Windows.ps1"))
        self.assertLess(script.index("Assert-NativeAutomationReport.ps1"),
                        script.index("MOONFALL_NATIVE_DUNGEON_TESTS_PASS"))
        self.assertNotIn("merge_pull_request", script)


    def test_self_hosted_ue54_workflow_runs_and_preserves_dungeon_evidence(self):
        # Source CI proves wiring only. This is not equivalent to a real
        # self-hosted Windows Unreal Editor compile or dungeon test run.
        workflow = (ROOT.parents[2] / ".github" / "workflows" /
                    "windows-unreal-preflight.yml").read_text(encoding="utf-8")
        self.assertIn("runs-on: [self-hosted, Windows, X64, unreal-5-4]", workflow)
        self.assertIn("name: Run real UE5.4 dungeon automation tests", workflow)
        self.assertIn("Test-DungeonNative.ps1 -UnrealRoot $env:UE54_ROOT", workflow)
        self.assertIn("name: Preserve native dungeon test evidence", workflow)
        self.assertIn("Moonfall.Controls.CurrentInputContract", workflow)
        self.assertIn("Moonfall.Quests.ResidentSaveRoundTrip", workflow)
        self.assertIn("Moonfall.Dungeons.EquipmentSaveRoundTrip", workflow)
        quest_native = (ROOT / "MoonfallQuestNativeTests.cpp").read_text(encoding="utf-8")
        for token in ("Moonfall.Quests.ResidentSaveRoundTrip", "Hero->SupportsResidentContract(Id)", "UGameplayStatics::SaveGameToMemory(Original,Bytes)", "UGameplayStatics::LoadGameFromMemory(Bytes)", "J::MaxTracked", "J::MaxActive"):
            self.assertIn(token, quest_native)
        native = (ROOT / "MoonfallInputNativeTests.cpp").read_text(encoding="utf-8")
        for token in ("GetDefault<UInputSettings>()", "GetActionMappings()", "GetAxisMappings()", "RequireExclusiveAction", "MovementScales", "Moonfall.Controls.CurrentInputContract"):
            self.assertIn(token, native)
        self.assertIn("moonfall-unreal-native-dungeon-test-evidence", workflow)
        self.assertIn("Moonfall-Dungeon-TestResult.txt", workflow)
        self.assertIn("Moonfall-Dungeon-UE54.log", workflow)
        self.assertIn("MoonfallNative-${{ github.run_id }}-${{ github.run_attempt }}", workflow)
        self.assertIn("-ReportDirectory $env:MOONFALL_NATIVE_REPORT_DIRECTORY", workflow)
        self.assertIn("NativeAutomation-Provenance.txt", workflow)
        self.assertIn("Assert-NativeAutomationReport.ps1 -Lines $contents -Required $requiredTests", workflow)
        report_validator = (ROOT.parents[1] / "Build" / "Assert-NativeAutomationReport.ps1").read_text(encoding="utf-8")
        for token in ("$seen.Add($key)", "$value -cne $expected[$key]", "$seen.Contains($key)", "EditorExitCode", "AnyNativeTestFailed"):
            self.assertIn(token, report_validator)
        self.assertIn("Get-FileHash -LiteralPath $report -Algorithm SHA256", workflow)
        self.assertIn("Get-FileHash -LiteralPath $log -Algorithm SHA256", workflow)
        self.assertIn("$actual -cne $env:GITHUB_SHA", workflow)
        self.assertNotIn("MoonfallUnrealLocalBuild/DungeonAutomation/Moonfall-Dungeon-TestResult.txt", workflow)
        self.assertIn("EditorExitCode=0", workflow)
        self.assertIn("AnyNativeTestFailed=False", workflow)
        for name in ("All30EntranceLocations", "SeededRoomArchetypes",
                     "BossVictoryLedgerDefaults", "BossVictorySaveRoundTrip"):
            self.assertIn("Moonfall.Dungeons." + name, workflow)
        self.assertLess(workflow.index("name: Compile Moonfall Unreal Editor"),
                        workflow.index("name: Run real UE5.4 dungeon automation tests"))
        self.assertLess(workflow.index("name: Run real UE5.4 dungeon automation tests"),
                        workflow.index("name: Preserve native dungeon test evidence"))
        self.assertIn("if: always()", workflow)

    def test_world_startup_map_isolation_preserves_default_behaviour(self):
        header = (ROOT / "MoonfallUnrealGameMode.h").read_text(encoding="utf-8")
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text(encoding="utf-8")
        start = mode.split("void AMoonfallUnrealGameMode::BeginPlay()", 1)[1].split("void AMoonfallUnrealGameMode::EndPlay(", 1)[0]
        for flag in ("bSpawnLegacyArena", "bGenerateDungeonWorld", "bEnableLivingWorldPulse"):
            self.assertIn(f"bool {flag} = true;", header)
        arena = start.split("if (bSpawnLegacyArena) {", 1)[1].split("\n }", 1)[0]
        self.assertIn("GetWorld()->SpawnActor<AMoonfallArena>", arena)
        self.assertEqual(start.count("GetWorld()->SpawnActor<AMoonfallArena>"), 1)
        self.assertIn("if (bEnableLivingWorldPulse)\n  GetWorldTimerManager().SetTimer(LivingWorldPulseTimer", start)
        self.assertIn("if (bDungeonStartupStopped || !GetWorld() || IsActorBeingDestroyed()) return;", start)
        self.assertLess(start.index("if (!bGenerateDungeonWorld) return;"), start.index("SpawnDungeonBatch();"))

    def test_resident_quest_reward_preview_respects_contract_state(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("const bool bQuestRewardVisible=!bNoContract && Quest<2 && !Hero->bResidentMoralMenu && !Hero->bResidentCompanionMenu && !Hero->bResidentMerchantMenu;", hud)
        self.assertIn("MoonfallQuestXP::Preview(ContractCost,Hero->Level", hud)
        self.assertIn("else if (bQuestRewardVisible&&!bRecipeDetail&&!bFormulaBrowser)", hud)
        self.assertIn("else if(bFormulaBrowser&&bFormulaLearned)", hud)
        self.assertIn("const bool bWorkshopCombatLocked=bIslandTrader&&RecipePage!=-1&&Hero->IsRecentlyInCombatForAmbientAI();", hud)
        self.assertIn("const bool bRecipeReady=DetailQuote.Ready()&&!bWorkshopCombatLocked;", hud)
        self.assertIn("BatchOption>0&&(bWorkshopCombatLocked||BatchOption>DetailQuote.Available)", hud)
        self.assertIn("const int32 Limit=MoonfallOceanCrafting::EmptyStorageBatchLimit(RecipePage);", hud)
        self.assertIn('Names[Row]=Count>Limit?FString::Printf(TEXT("x%d | max x%d"),Count,Limit):', hud)
        self.assertIn('if(bWorkshopCombatLocked)Summary=TEXT("Cannot craft in combat");', hud)
        self.assertIn("FormulaQuote.Ready()&&!bWorkshopCombatLocked?", hud)
        self.assertIn("!IsRecentlyInCombatForAmbientAI()&&Preview->CraftOceanRecipeBatch(OceanRecipePage,Count)", self.hero_cpp)
        self.assertIn("MAX LEVEL", hud)
        self.assertIn("Confirm spending %d salvage | +%d XP", self.hero_cpp)
        self.assertIn("Complete! +%d XP | Level %d", self.hero_cpp)
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::CompleteResidentQuest(", 1)[1].split("\n}", 1)[0]
        self.assertIn("Resident->bAmbientVisitor", body)
        self.assertIn("GetFactionReputation(Resident->FactionId) <= -50", body)
        self.assertIn("Reward.NextLevelXP", body)

    def test_dungeon_transactions_and_respawn_reject_invalid_state(self):
        hero = self.hero_cpp
        treasure = hero.split("int32 AMoonfallHeroPawn::GetOrCreateDungeonTreasureCode(", 1)[1].split("bool AMoonfallHeroPawn::HasDefeatedDungeonBoss(", 1)[0]
        victory = hero.split("bool AMoonfallHeroPawn::MarkDungeonBossDefeated(", 1)[1].split("bool AMoonfallHeroPawn::HasDiscoveredDungeon(", 1)[0]
        discovery = hero.split("bool AMoonfallHeroPawn::DiscoverDungeonEntrance(", 1)[1].split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[0]
        for guard in ("!GetWorld()", "IsActorBeingDestroyed()", "Level < 1", "Level > 100", "ValidMoonfallItemCode(DungeonTreasureStates[Key])"):
            self.assertLess(treasure.index(guard), treasure.index("DungeonTreasureStates.SetNumZeroed(420)"))
        for guard in ("!FMath::IsFinite(Health)", "Salvage < 0", "Salvage > 100000000", "DungeonLayout->IsActorBeingDestroyed()", "DefeatedBoss->IsActorBeingDestroyed()"):
            self.assertLess(victory.index(guard), victory.index("DefeatedDungeonBossMask |="))
        self.assertLess(discovery.index("IsActorBeingDestroyed()"), discovery.index("DiscoveredDungeonMask |="))
        start = hero.split("bool RestoreMoonfallPlayerStart(", 1)[1].split("bool AMoonfallHeroPawn::HasDiscoveredShrine", 1)[0]
        for guard in ("Start->IsActorBeingDestroyed()", "Start->GetActorLocation().ContainsNaN()", "Start->GetActorRotation().ContainsNaN()"):
            self.assertLess(start.index(guard), start.index("Hero->TeleportTo("))
        self.assertIn("InitialSpawnTransform.ContainsNaN()", start)
        respawn = hero.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1].split("// One unified roster.", 1)[0]
        self.assertLess(respawn.index("bWorldProgressLoadInProgress"), respawn.index("LoadWorldProgress()"))
        for guard in ("!FMath::IsFinite(MaxHealth)", "!FMath::IsFinite(MaxMana)", "!FMath::IsFinite(MaxStamina)"):
            self.assertLess(respawn.index(guard), respawn.index("TeleportTo("))
        self.assertLess(respawn.index("!FMath::IsFinite(DamageImmunityUntil)"), respawn.index("DamageImmunityUntil = FMath::Max("))
        direction = hero.split("bool AMoonfallHeroPawn::ApplyDirectionalSwordDamageFrom(", 1)[1].split("bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom(", 1)[0]
        self.assertLess(direction.index("TGuardValue<int32> AngleGuard"), direction.index("return ApplyMoonfallDamageFrom("))

    def test_save_writer_rejects_corrupt_progression_before_snapshot(self):
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        for guard in ("MaxHealth<=0.f", "Health>MaxHealth", "Level<1", "Level>100",
                      "Experience<0", "Experience>1000000", "ExperienceToNextLevel!=100+(Level-1)*55",
                      "Salvage<0", "Salvage>100000000", "RaceId<0", "RaceId>11",
                      "LeftSpell<0", "LeftSpell>100", "RightSpell<0", "RightSpell>5"):
            self.assertLess(save.index(guard), save.index("RevealAtlasAtWorldLocation()"))
            self.assertLess(save.index(guard), save.index("CreateSaveGameObject("))

    def test_resident_quest_transactions_validate_world_and_progression(self):
        accept = self.hero_cpp.split("bool AMoonfallHeroPawn::AcceptResidentQuest(", 1)[1].split("bool AMoonfallHeroPawn::CompleteResidentQuest(", 1)[0]
        complete = self.hero_cpp.split("bool AMoonfallHeroPawn::CompleteResidentQuest(", 1)[1].split("\n}", 1)[0]
        for body, mutation in ((accept, "ResidentQuestStates.Add(ResidentId, 1)"), (complete, "Salvage -= Cost;")):
            for guard in ("!HasAuthority()", "!GetWorld()", "IsActorBeingDestroyed()", "!bWorldProgressInitialized", "bWorldProgressLoadInProgress", "bPersistentSaveWritesBlocked", "!FMath::IsFinite(Health)"):
                self.assertLess(body.index(guard), body.index(mutation))
        self.assertLess(accept.index("ExistingState && *ExistingState != 0"), accept.index("ResidentQuestStates.Add(ResidentId, 1)"))
        for panel in ("bAtlasOpen", "bTalentWebOpen", "bInventoryOpen", "bOptionsOpen"):
            self.assertLess(accept.index(panel), accept.index("ResidentQuestStates.Add(ResidentId, 1)"))
        rollback = accept.split("if (!SaveWorldProgress())", 1)[1]
        self.assertIn("if (bHadZeroState) ResidentQuestStates.Add(ResidentId, 0);", rollback)
        self.assertIn("else ResidentQuestStates.Remove(ResidentId);", rollback)
        for guard in ("ExperienceToNextLevel != 100 + (Level - 1) * 55", "Salvage < 0", "Salvage > 100000000", "Resident->GetWorld() != GetWorld()", "Resident->IsActorBeingDestroyed()"):
            self.assertLess(complete.index(guard), complete.index("Salvage -= Cost;"))

    def test_resident_quest_preserves_exact_relationship_ledger_on_rollback(self):
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::CompleteResidentQuest(", 1)[1].split("\n}", 1)[0]
        for guard in ("ResidentBonds.Find(Id)", "FactionReputation.Find(Faction)",
                      "bHadBond=StoredBond!=nullptr", "bHadRep=StoredRep!=nullptr",
                      "PreviousBond<-100||PreviousBond>100||PreviousRep<-100||PreviousRep>100"):
            self.assertLess(body.index(guard), body.index("Salvage -= Cost;"))
        rollback = body.split("if (!SaveWorldProgress()) {", 1)[1].split("return false;", 1)[0]
        for restore in ("WalletCopper=PreviousWallet;", "if (!bHadBond) ResidentBonds.Remove(Id);",
                        "else ResidentBonds.Add(Id, PreviousBond);",
                        "if (!bHadRep) FactionReputation.Remove(Faction);",
                        "else FactionReputation.Add(Faction, PreviousRep);"):
            self.assertIn(restore, rollback)

    def test_resident_quest_xp_is_committed_with_contract_and_rolls_back(self):
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::CompleteResidentQuest(", 1)[1].split("\n}", 1)[0]
        self.assertEqual(body.count("SaveWorldProgress()"), 1)
        self.assertIn("MoonfallQuestXP::Preview(Cost, Level, Experience, ExperienceToNextLevel)", body)
        self.assertLess(body.index("Experience = Reward.RemainingXP"), body.index("SaveWorldProgress()"))
        self.assertLess(body.index("ResidentQuestStates.Add(Id, 2)"), body.index("SaveWorldProgress()"))
        rollback = body.split("if (!SaveWorldProgress()) {", 1)[1].split("return false;", 1)[0]
        for restore in ("Level = PreviousLevel", "Experience = PreviousXP", "ExperienceToNextLevel = PreviousNextXP", "MaxHealth = PreviousMaxHealth", "Health = PreviousHealth", "Mana = PreviousMana", "SpellPowerMultiplier = PreviousSpellPower", "Salvage = PreviousSalvage", "ResidentQuestStates.Add(Id, 1)"):
            self.assertIn(restore, rollback)
        self.assertLess(body.index("SaveWorldProgress()"), body.index("OnHealthChanged(Health, MaxHealth)"))
        self.assertNotIn("AwardExperience(", body)

    def test_dungeon_world_ignores_tearing_down_authored_actors(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text(encoding="utf-8")
        startup = mode.split("void AMoonfallUnrealGameMode::BeginPlay()", 1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()", 1)[0]
        arena = startup.split("for (TActorIterator<AMoonfallArena>", 1)[1].split(
            "if (!bHasArena)", 1)[0]
        self.assertIn("IsValid(*It) && !It->IsActorBeingDestroyed()", arena)
        # The validity and teardown guard must run before treating an authored
        # arena as present, or a dying arena can suppress the fallback spawn.
        self.assertLess(arena.index("IsValid(*It) && !It->IsActorBeingDestroyed()"),
                        arena.index("bHasArena = true;"))
        # Disabling generated dungeons must still leave authored content alone.
        self.assertLess(startup.index("if (!bGenerateDungeonWorld) return;"),
                        startup.index("for (TActorIterator<AMoonfallDungeonLayout>"))
        dungeon = startup.split("for (TActorIterator<AMoonfallDungeonLayout>", 1)[1].split(
            "NextDungeonSlot = 0;", 1)[0]
        self.assertIn("if (!IsValid(*It) || It->IsActorBeingDestroyed()) continue;", dungeon)
        self.assertLess(dungeon.index("It->IsActorBeingDestroyed()"),
                        dungeon.index("ReadyDungeonSlots[Slot] = 1;"))
        self.assertIn("if (!ReadyDungeonSlots[Slot])", dungeon)
        # The normal deferred spawning path already avoids counting destroyed layouts.
        spawning = mode.split("void AMoonfallUnrealGameMode::SpawnDungeonBatch()", 1)[1]
        self.assertIn("if (IsValid(Layout) && !Layout->IsActorBeingDestroyed())", spawning)
        self.assertIn("if (Layout->ZoneIndex == Zone && Layout->DungeonIndex == DungeonIndex)", spawning)
        self.assertLess(spawning.index("if (Layout->ZoneIndex == Zone && Layout->DungeonIndex == DungeonIndex)"),
                        spawning.index("SetDungeonSlotReady(Slot, true);", spawning.index("Layout->FinishSpawning(DungeonTransform);")))
        self.assertIn("Layout->Destroy();", spawning)
        self.assertLess(spawning.index("if (!IsValid(Layout) || Layout->IsActorBeingDestroyed())"),
                        spawning.index("Layout->ZoneIndex = Zone;"))

    def test_dungeon_startup_retries_failed_slots_once_on_later_pass(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text(encoding="utf-8")
        header = (ROOT / "MoonfallUnrealGameMode.h").read_text(encoding="utf-8")
        batch = mode.split("void AMoonfallUnrealGameMode::SpawnDungeonBatch()", 1)[1]
        self.assertIn("TArray<int32> FailedDungeonSlots;", header)
        self.assertIn("FailedDungeonSlots.Reset();", mode)
        self.assertIn("const bool bRetryPass = NextDungeonSlot >= TotalDungeons;", batch)
        self.assertIn("bRetryPass ? FailedDungeonSlots[NextFailedDungeonRetry++] : NextDungeonSlot++", batch)
        self.assertEqual(batch.count("if (MoonfallDungeonStartup::CanQueueRetry(Slot, bRetryPass)) FailedDungeonSlots.AddUnique(Slot);"), 3)
        self.assertIn("Processed < BatchLimit", batch)
        self.assertIn("MoonfallDungeonStartup::ClampBatch(DungeonLayoutsPerBatch)", batch)
        self.assertIn("MoonfallDungeonStartup::ClampBudget(DungeonBatchBudgetMs)", batch)
        self.assertIn("if (Processed > 0)", batch)
        self.assertIn("MoonfallDungeonStartup::CanProcess(Processed, BatchLimit, ElapsedMs, BudgetMs)) break;", batch)
        self.assertLess(batch.index("MoonfallDungeonStartup::CanProcess("), batch.index("const int32 Slot ="))
        self.assertLess(batch.index("Layout->FinishSpawning(DungeonTransform);"),
                        batch.index("if (bDungeonStartupStopped || !GetWorld()) return;"))
        self.assertIn("while (!bDungeonStartupStopped && GetWorld()", batch)
        self.assertIn("bDungeonStartupStopped = true;", mode)
        self.assertIn("if (!bDungeonStartupNotified && !bDungeonStartupStopped && GetWorld())", batch)
        self.assertEqual(mode.count("SetTimer(DungeonSpawnTimer, this,"), 1)
        self.assertIn("&AMoonfallUnrealGameMode::SpawnDungeonBatch, 0.1f, false);", batch)
        self.assertNotIn("&AMoonfallUnrealGameMode::SpawnDungeonBatch, 0.1f, true);", mode)
        self.assertLess(batch.index("OnDungeonWorldReady(ReadyDungeonCount);"),
                        batch.index("SetTimer(DungeonSpawnTimer, this,"))
        self.assertIn("OnDungeonWorldReady(ReadyDungeonCount);\n  return;", batch)
        self.assertIn("SetDungeonSlotReady(Slot, true);", batch)
        self.assertLess(batch.index("if (bExisting)"), batch.index("SpawnActorDeferred<AMoonfallDungeonLayout>"))
        self.assertIn("SetDungeonSlotReady(Slot, false);", batch)
        self.assertIn("AuditLiveDungeonSlots(true);", batch)
        self.assertIn("bDungeonRecoveryAuditComplete = false;", mode)
        self.assertIn("&& !bDungeonRecoveryAuditComplete)", batch)
        self.assertEqual(batch.count("bDungeonRecoveryAuditComplete = true;"), 1)
        self.assertEqual(batch.count("AuditLiveDungeonSlots(true);"), 2)
        recovery = batch.split("&& !bDungeonRecoveryAuditComplete)", 1)[1]
        self.assertLess(recovery.index("bDungeonRecoveryAuditComplete = true;"),
                        recovery.index("AuditLiveDungeonSlots(true);"))
        self.assertNotIn("FailedDungeonSlots.Reset()", batch)
        self.assertIn("bool bAuditedThisBatch = false;", batch)
        self.assertEqual(batch.count("bAuditedThisBatch = true;"), 2)
        self.assertIn("if (!bAuditedThisBatch) {", recovery)
        self.assertIn("if (!bAuditedThisBatch) AuditLiveDungeonSlots(false);", batch)
        # No world mutation may invalidate a snapshot before it is reused.
        audit_tail = batch.split("bool bAuditedThisBatch = false;", 1)[1].split(
            "OnDungeonWorldReady(ReadyDungeonCount);", 1)[0]
        self.assertNotIn("SpawnActor", audit_tail)
        self.assertNotIn("FinishSpawning", audit_tail)
        self.assertNotIn("->Destroy()", audit_tail)
        self.assertIn("AuditLiveDungeonSlots(false);", batch)
        self.assertLess(batch.index("AuditLiveDungeonSlots(false);"), batch.index("OnDungeonWorldReady(ReadyDungeonCount);"))
        self.assertLess(batch.index("bDungeonStartupNotified = true;"), batch.index("OnDungeonWorldReady(ReadyDungeonCount);"))
        audit = mode.split("void AMoonfallUnrealGameMode::AuditLiveDungeonSlots(", 1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()", 1)[0]
        self.assertIn("LiveSlots[It->ZoneIndex * DungeonsPerZone + It->DungeonIndex] = 1;", audit)
        self.assertIn("ReadyDungeonSlots = MoveTemp(LiveSlots);", audit)
        self.assertIn("if (ReadyDungeonSlots[Slot]) ++ReadyDungeonCount;", audit)
        ledger = mode.split("void AMoonfallUnrealGameMode::SetDungeonSlotReady(", 1)[1].split(
            "void AMoonfallUnrealGameMode::AuditLiveDungeonSlots(", 1)[0]
        self.assertIn("if (!ReadyDungeonSlots.IsValidIndex(Slot)) return;", ledger)
        self.assertIn("if (bWasReady == bReady) return;", ledger)
        self.assertLess(ledger.index("if (bWasReady == bReady) return;"),
                        ledger.index("ReadyDungeonCount = MoonfallDungeonStartup::ReadyCount"))
        self.assertIn("ReadyDungeonSlots[Slot] = bReady ? 1 : 0;", ledger)
        self.assertIn("ReadyDungeonCount, bWasReady, bReady", ledger)
        self.assertNotIn("++ReadyDungeonCount;", batch)
        self.assertIn("else if (bQueueMissing) FailedDungeonSlots.AddUnique(Slot);", audit)
        self.assertIn("It->IsActorBeingDestroyed()", audit)
        self.assertLess(batch.index("NextFailedDungeonRetry >= FailedDungeonSlots.Num()"),
                        batch.index("OnDungeonWorldReady(ReadyDungeonCount);"))
        teardown = mode.split("void AMoonfallUnrealGameMode::EndPlay(", 1)[1].split("\n}", 1)[0]
        for timer in ("DungeonSpawnTimer", "LivingWorldPulseTimer", "FollowerPulseTimer"):
            self.assertLess(teardown.index("ClearTimer(" + timer + ")"),
                            teardown.index("Super::EndPlay(EndPlayReason);"))

    def test_dungeon_world_distance_culling_preserves_walkable_collision(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        self.assertIn("Floors->SetCullDistances(24000, 34000);", layout)
        self.assertIn("Walls->SetCullDistances(18000, 28000);", layout)
        self.assertIn("HazardPlates->SetCullDistances(12000, 22000);", layout)
        self.assertIn("DungeonRoad->SetCullDistances(24000, 34000);", arena)
        for component in ("Floors", "Walls"):
            self.assertIn(component + "->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);", layout)
            self.assertIn(component + "->SetCollisionResponseToAllChannels(ECR_Block);", layout)
        self.assertIn("DungeonRoad->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);", arena)
        self.assertIn("DungeonRoad->SetCollisionResponseToAllChannels(ECR_Block);", arena)
        self.assertIn("HazardPlates->SetCollisionEnabled(ECollisionEnabled::NoCollision);", layout)
        self.assertNotIn("SetActorHiddenInGame(true)", layout)
        self.assertNotIn("SetGenerateOverlapEvents(false);", layout.split(
            "void AMoonfallDungeonLayout::OnConstruction(", 1)[1].split(
            "void AMoonfallDungeonLayout::BeginPlay()", 1)[0])
        for text in (layout, arena):
            self.assertNotIn("SetActorEnableCollision(false);", text)


    def test_final_dungeon_room_spawns_one_generic_boss_after_durable_discovery(self):
        layout_h = (ROOT / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        final = layout.split("void AMoonfallDungeonLayout::HandleFinalChamber(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[0]
        boss = layout.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[1]
        self.assertIn("bool StartFinalBossChamber(AMoonfallHeroPawn* Hero);", layout_h)
        self.assertIn("void OnDungeonBossSpawned(AMoonfallHeroPawn* Hero, int32 Zone, int32 Dungeon);", layout_h)
        self.assertIn("if(bFinalChamberNotified)return;", final)
        self.assertIn("!ActiveFinalBoss.IsValid() && !StartFinalBossChamber(Hero)", final)
        self.assertLess(final.index("Hero->DiscoverDungeonEntrance("),
                        final.index("&& !StartFinalBossChamber(Hero)) return;"))
        self.assertLess(final.index("&& !StartFinalBossChamber(Hero)) return;"),
                        final.index("if(bFinalChamberNotified)return;"))
        self.assertLess(final.index("bFinalChamberNotified = true;"),
                        final.index("OnFinalChamberEntered(Hero);"))
        self.assertNotIn("MaxLiveWorldEnemies", boss)
        self.assertNotIn("PerformanceSpawnBudget", boss)
        self.assertIn("Bosses are not withheld by the regular-room performance spawn budget.", boss)
        self.assertIn("ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding", boss)
        self.assertIn("Boss->bElite = true;", boss)
        self.assertIn("Boss->bBoss = true;", boss)
        self.assertIn("Boss->Health = Style.Health * RankScale;", boss)
        self.assertIn("Boss->AttackDamage = Style.Damage * (1.f + 0.07f * DungeonIndex);", boss)
        self.assertIn("Boss->RaceId = (ZoneIndex * 5 + DungeonIndex) % 12;", boss)
        self.assertIn('Boss->Tags.AddUnique(FName(TEXT("MoonfallDungeonBoss")));', boss)
        self.assertLess(boss.index("Boss->bBoss = true;"),
                        boss.index("Boss->FinishSpawning(SpawnTransform);"))
        self.assertLess(boss.index("Boss->FinishSpawning(SpawnTransform);"),
                        boss.index("OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);"))
        self.assertNotIn("z_void_reaper", boss)
        self.assertNotIn("nyra_eclipse_queen", boss)
        self.assertNotIn("SaveWorldProgress(", boss)


    def test_v10_boss_victory_is_saved_on_kill_and_preserves_legacy_saves(self):
        save_h = (ROOT / "MoonfallPersistentSave.h").read_text(encoding="utf-8")
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        enemy = (ROOT / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        self.assertIn("UPROPERTY() int32 Version = 17;", save_h)
        self.assertIn("UPROPERTY() int32 DefeatedDungeonBossMask = 0;", save_h)
        self.assertIn("int32 DefeatedDungeonBossMask = 0;", self.hero_h)
        self.assertIn("HasDefeatedDungeonBoss(int32 Zone, int32 Dungeon) const;", self.hero_h)
        self.assertIn("MarkDungeonBossDefeated(AMoonfallEnemy* DefeatedBoss);", self.hero_h)
        # Permanent victories must only be committed by native kill handling.
        marker = self.hero_h.split("bool MarkDungeonBossDefeated(", 1)[0]
        declaration_prefix = marker.splitlines()[-3:]
        self.assertFalse(any("UFUNCTION(" in line for line in declaration_prefix))
        self.assertIn("Internal kill-path API only", self.hero_h)
        self.assertIn("Save->Version < 1 || Save->Version > MaxEquipmentSaveVersion", self.hero_cpp)
        self.assertIn("Save->Version >= 10 ? Save->DefeatedDungeonBossMask : 0;", self.hero_cpp)
        self.assertIn("Save->DefeatedDungeonBossMask = DefeatedDungeonBossMask;", self.hero_cpp)
        self.assertIn("~static_cast<uint32>(Save->DiscoveredDungeonMask)", self.hero_cpp)
        self.assertIn("~static_cast<uint32>(DiscoveredDungeonMask)", self.hero_cpp)
        marker = self.hero_cpp.split("bool AMoonfallHeroPawn::MarkDungeonBossDefeated(", 1)[1].split(
            "bool AMoonfallHeroPawn::HasDiscoveredDungeon(", 1)[0]
        self.assertIn("!HasDiscoveredDungeon(Zone, Dungeon)", marker)
        self.assertIn("HasDefeatedDungeonBoss(Zone, Dungeon)", marker)
        self.assertIn("IsValid(DefeatedBoss)", marker)
        self.assertIn("DefeatedBoss->GetWorld() != GetWorld()", marker)
        self.assertIn("DefeatedBoss->Health > 0.f", marker)
        self.assertIn("DefeatedBoss->Tags.Contains(FName(TEXT(", marker)
        self.assertIn("Cast<AMoonfallDungeonLayout>(DefeatedBoss->GetOwner())", marker)
        self.assertLess(marker.index("IsValid(DefeatedBoss)"),
                        marker.index("DefeatedDungeonBossMask |="))
        self.assertIn("bWorldProgressLoadInProgress", marker)
        self.assertIn("bPersistentSaveWritesBlocked", marker)
        self.assertLess(marker.index("DefeatedDungeonBossMask |="),
                        marker.index("if (!SaveWorldProgress())"))
        self.assertLess(marker.index("if (!SaveWorldProgress())"),
                        marker.index("DefeatedDungeonBossMask = PreviousMask;"))
        final = layout.split("void AMoonfallDungeonLayout::HandleFinalChamber(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[0]
        self.assertIn("Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)", final)
        boss = layout.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[1]
        self.assertLess(boss.index("Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)"),
                        boss.index("SpawnActorDeferred<AMoonfallEnemy>"))
        death = enemy.split("if (Health <= 0.0f) {", 1)[1].split(
            "void AMoonfallEnemy::BeginFinisherDefeat(", 1)[0]
        self.assertIn('Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))', death)
        self.assertIn("LivingHero->MarkDungeonBossDefeated(this);", death)
        self.assertIn("LivingHero->MarkDungeonBossDefeated(this);", death)
        self.assertNotIn("MarkDungeonBossDefeated(", final)
        self.assertNotIn("MarkDungeonBossDefeated(", boss)
        self.assertIn("Hero->SpawnGroundEquipmentDrop(bElite, bBoss, GetActorLocation());", death)
        # Blueprint spawn callbacks can destroy their actor synchronously.
        # The final room must stay retryable when that happens.
        self.assertIn("Boss->OnDungeonBossIdentityReady(", boss)
        self.assertIn("OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);", boss)
        # A successful return is only permitted after the boss survives both
        # synchronous Blueprint callbacks, including finite positive health.
        identity = boss.index("Boss->OnDungeonBossIdentityReady(")
        callback = boss.index("OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);", identity)
        successful_return = boss.index("return true;", callback)
        for fragment in (boss[identity:callback], boss[callback:successful_return]):
            self.assertIn("if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) return false;", fragment)
            self.assertIn("!FMath::IsFinite(Boss->Health) || Boss->Health <= 0.f", fragment)
            self.assertIn("Boss->Destroy();", fragment)
            self.assertIn("return false;", fragment)
        self.assertLess(callback, successful_return)
        self.assertIn("for (int32 Attempt = 0; Attempt < 3; ++Attempt)", boss)
        self.assertIn("const float BossOffsetX = Attempt == 1 ? -160.f : 0.f;", boss)
        self.assertIn("const float BossOffsetY = Attempt == 2 ? -160.f : 0.f;", boss)
        self.assertIn("if (!IsValid(Boss)) continue;", boss)
        self.assertIn("if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) continue;", boss)
        self.assertIn("return false; // All collision-safe spawn positions were unavailable.", boss)
        self.assertLess(boss.index("for (int32 Attempt = 0; Attempt < 3; ++Attempt)"),
                        boss.index("SpawnActorDeferred<AMoonfallEnemy>"))
        self.assertLess(
            boss.index("Boss->OnDungeonBossIdentityReady("),
            boss.index("if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) return false;",
                       boss.index("Boss->OnDungeonBossIdentityReady("))
        )
        self.assertLess(
            boss.index("if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) return false;",
                       boss.index("Boss->OnDungeonBossIdentityReady(")),
            boss.index("OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);")
        )
        self.assertIn("&& !StartFinalBossChamber(Hero)) return;", final)
        self.assertLess(final.index("&& !StartFinalBossChamber(Hero)) return;"),
                        final.index("bFinalChamberNotified = true;"))


    def test_v10_native_dungeon_runner_requires_boss_ledger_check(self):
        # CI source contracts ensure the real Editor test runner cannot
        # silently omit the native V10 boss ledger scenario.
        source = (ROOT / "MoonfallDungeonWorldTests.cpp").read_text(encoding="utf-8")
        runner = (ROOT.parents[1] / "Build" / "Test-DungeonNative.ps1").read_text(encoding="utf-8")
        name = "Moonfall.Dungeons.BossVictoryLedgerDefaults"
        self.assertIn(name, source)
        self.assertIn(name, runner)
        self.assertIn('Save->Version, 17', source)
        self.assertIn('Save->DefeatedDungeonBossMask, 0', source)
        self.assertIn('Hero->GetTotalDefeatedDungeonBosses()', source)
        self.assertIn('Hero->HasDefeatedDungeonBoss(-1, 0)', source)
        self.assertIn('Hero->HasDefeatedDungeonBoss(6, 0)', source)
        self.assertIn('Hero->HasDefeatedDungeonBoss(0, -1)', source)
        self.assertIn('Hero->HasDefeatedDungeonBoss(0, 5)', source)

    def test_native_boss_victories_survive_memory_save_round_trip(self):
        # This checks test registration and intended coverage; a real UE5.4
        # Editor run must still execute the native serialization scenario.
        source = (ROOT / "MoonfallDungeonWorldTests.cpp").read_text(encoding="utf-8")
        runner = (ROOT.parents[1] / "Build" / "Test-DungeonNative.ps1").read_text(encoding="utf-8")
        name = "Moonfall.Dungeons.BossVictorySaveRoundTrip"
        self.assertIn(name, source)
        self.assertIn(name, runner)
        self.assertIn("UGameplayStatics::SaveGameToMemory(Original, Bytes)", source)
        self.assertIn("UGameplayStatics::LoadGameFromMemory(Bytes)", source)
        self.assertIn("1u << 29", source)
        self.assertIn("for (int32 Slot = 0; Slot < 30; ++Slot)", source)
        self.assertIn("const uint32 VictoryBit = 1u << Slot;", source)
        self.assertIn("Bytes.Reset();", source)
        self.assertIn("OneVictory->DiscoveredDungeonMask", source)
        self.assertIn("OneVictory->DefeatedDungeonBossMask", source)
        self.assertIn("Restored->DiscoveredDungeonMask", source)
        self.assertIn("Restored->DefeatedDungeonBossMask", source)
        self.assertIn("Restored->Salvage, 4321", source)
        self.assertIn("Restored->Level, 17", source)
        self.assertIn("const uint32 AllDungeons = (1u << 30) - 1u;", source)
        self.assertIn("0x15555555u, 0x2AAAAAAAu, AllDungeons", source)
        self.assertIn("for (const uint32 VictoryMask : Scenarios)", source)
        self.assertIn("Pattern->DefeatedDungeonBossMask", source)
        self.assertIn("Original->Version = 9;", source)
        self.assertIn("Original->DefeatedDungeonBossMask = 0;", source)
        self.assertIn("Legacy->Version, 9", source)
        self.assertIn("Legacy->DiscoveredDungeonMask", source)
        self.assertIn("Legacy->DefeatedDungeonBossMask, 0", source)
        self.assertIn("Legacy->Salvage, 9876", source)
        self.assertIn("Legacy->Level, 23", source)
        self.assertIn("all ten required native tests explicitly passed", runner)
        self.assertIn("Moonfall.Dungeons.EquipmentSaveRoundTrip", source)
        for token in ("Serialize malformed equipment fixture",
                      "Deserialize malformed equipment fixture",
                      "Serialized rejection leaves previous output unchanged",
                      "Serialized V19 missing ring copy rejected",
                      "Serialized V19 wrong slot rejected",
                      "Serialized V19 mirror mismatch rejected",
                      "Serialized V19 truncated record rejected",
                      "Serialized V19 oversized record rejected",
                      "Serialized V20 future schema rejected"):
            self.assertIn(token, source)
        self.assertIn("Moonfall.Dungeons.EquipmentSaveRoundTrip", runner)
        self.assertIn("CheckUpgrade(AllCodes,17)||!CheckUpgrade(Middle,18)", source)
        self.assertIn("RoundTrip(NewSlots,19,true)", source)
        self.assertIn("Migrated loadout remains fully owned in V19", source)

    def test_v10_dungeon_completion_rewards_are_exactly_once_and_atomic(self):
        header = (ROOT / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
        cpp = self.hero_cpp
        for token in ("GetDefeatedDungeonBossCount(int32 Zone) const;",
                      "GetTotalDefeatedDungeonBosses() const;",
                      "GetClearedDungeonZoneCount() const;",
                      "OnDungeonBossVictory(int32 Zone, int32 Dungeon, int32 SalvageEarned);",
                      "OnDungeonZoneCleared(int32 Zone);", "OnAllDungeonsCleared();"):
            self.assertIn(token, header)
        block = cpp.split("bool AMoonfallHeroPawn::MarkDungeonBossDefeated(", 1)[1].split(
            "bool AMoonfallHeroPawn::HasDiscoveredDungeon(", 1)[0]
        for token in ("HasDefeatedDungeonBoss(Zone, Dungeon)", "GetDefeatedDungeonBossCount(Zone) == 4",
                      "GetTotalDefeatedDungeonBosses() == 29",
                      "20 + Zone * 5 + Dungeon * 2", "bCompletesZone ? 100 : 0",
                      "bCompletesWorld ? 500 : 0", "MaxSalvage = 100000000",
                      "const int32 PreviousSalvage = Salvage;", "Salvage = PreviousSalvage;",
                      "DefeatedDungeonBossMask = PreviousMask;", "OnDungeonZoneCleared(Zone);",
                      "OnAllDungeonsCleared();"):
            self.assertIn(token, block)
        self.assertLess(block.index("DefeatedDungeonBossMask |="), block.index("if (!SaveWorldProgress())"))
        self.assertLess(block.index("Salvage = SafeSalvage + SalvageEarned;"),
                        block.index("if (!SaveWorldProgress())"))
        self.assertLess(block.index("if (!SaveWorldProgress())"),
                        block.index("OnDungeonBossVictory(Zone, Dungeon, SalvageEarned);"))
        self.assertLess(block.index("OnDungeonBossVictory(Zone, Dungeon, SalvageEarned);"),
                        block.index("if (bCompletesZone) OnDungeonZoneCleared(Zone);"))
        self.assertNotIn("AwardExperience(", block)
        self.assertNotIn("SpawnGroundEquipmentDrop(", block)


    def test_thirty_ranked_bosses_have_six_distinct_combat_styles(self):
        layout = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        enemy_h = (ROOT / "MoonfallEnemy.h").read_text(encoding="utf-8")
        boss = layout.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[1]
        for name in ("Ashen Warden", "Thorn Sentinel", "Frostbound Colossus",
                     "Tempest Stalker", "Forged Juggernaut", "Eclipse Harbinger"):
            self.assertIn('TEXT("' + name + '")', boss)
        for family in ("Ashen", "Verdant", "Glacial", "Storm", "Foundry", "Eclipse"):
            self.assertIn('TEXT("' + family + '")', boss)
        self.assertIn("static const FDungeonBossStyle Styles[6]", boss)
        self.assertIn("const FDungeonBossStyle& Style = Styles[ZoneIndex];", boss)
        self.assertIn("const int32 Rank = DungeonIndex + 1;", boss)
        self.assertIn("1.f + 0.12f * DungeonIndex", boss)
        self.assertIn("Boss->Health = Style.Health * RankScale;", boss)
        self.assertIn("Boss->AttackDamage = Style.Damage * (1.f + 0.07f * DungeonIndex);", boss)
        self.assertIn("Boss->AttackRange = Style.AttackRange;", boss)
        self.assertIn("Boss->AttackCooldown = Style.AttackCooldown;", boss)
        self.assertIn("Boss->MaxPosture = Style.Posture * RankScale;", boss)
        self.assertIn("Boss->DungeonBossFamily = FName(Style.Family);", boss)
        self.assertIn("Boss->DungeonBossTitle = FText::FromString(", boss)
        self.assertIn("Boss->DungeonBossRank = Rank;", boss)
        self.assertIn("OnDungeonBossIdentityReady(", boss)
        self.assertLess(boss.index("Boss->DungeonBossRank = Rank;"),
                        boss.index("Boss->FinishSpawning(SpawnTransform);"))
        self.assertLess(boss.index("Boss->FinishSpawning(SpawnTransform);"),
                        boss.index("Boss->OnDungeonBossIdentityReady("))
        for field in ("FName DungeonBossFamily", "FText DungeonBossTitle",
                      "int32 DungeonBossRank"):
            self.assertIn(field, enemy_h)
        self.assertNotIn("DivineBossId =", boss)
        self.assertNotIn("DivineBossTitle =", boss)


    def test_six_regional_dungeon_bosses_prioritize_distinct_existing_specials(self):
        enemy = (ROOT / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        header = (ROOT / "MoonfallEnemy.h").read_text(encoding="utf-8")
        attack = enemy.split("   BossSpecialMove = bBoss && BossPhase >= 2", 1)[1].split(
            "   // Later-phase bosses alternate fast opener", 1)[0]
        self.assertIn('bBoss && !DungeonBossFamily.IsNone()', attack)
        self.assertIn('Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))', attack)
        self.assertIn("bRegionalBoss && BossPhase >= 2", attack)
        self.assertIn("AttackSequence % (BossPhase >= 3 ? 3 : 4) == 0", attack)
        for family in ("Ashen", "Verdant", "Glacial", "Storm", "Foundry", "Eclipse"):
            self.assertIn('DungeonBossFamily == FName(TEXT("' + family + '"))', attack)
        for code in ("BossSpecialMove = 1;", "BossSpecialMove = 2;",
                     "BossSpecialMove = 3;", "BossSpecialMove = 4;", "BossSpecialMove = 5;"):
            self.assertIn(code, attack)
        self.assertIn("void OnDungeonBossAttackTelegraphed(FName FamilyId, FName MoveId, float WarningSeconds);", header)
        telegraph = enemy.split("   if (bDivineSignatureActive) {\n    OnDivineAttackTelegraphed(", 1)[1]
        self.assertIn("} else if (bRegionalBoss && BossSpecialMove >= 1 && BossSpecialMove <= 5)", telegraph)
        self.assertIn("OnDungeonBossAttackTelegraphed(DungeonBossFamily, SpecialId, CurrentWindup);", telegraph)
        for move in ("MoonCleave", "EclipseSlam", "DashStrike", "SpinningSweep", "SkyfallSlam"):
            self.assertIn('FName(TEXT("' + move + '"))', telegraph)
        self.assertLess(enemy.index("WindupEndsAt = Now + CurrentWindup;"),
                        enemy.index("OnDungeonBossAttackTelegraphed(DungeonBossFamily, SpecialId, CurrentWindup);"))
        self.assertNotIn("DivineBossId =", attack)
        self.assertNotIn("DivineBossTitle =", attack)


    def test_native_hud_shows_ranked_boss_name_phase_countdown_and_saved_campaign(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("Boss->DungeonBossTitle.ToString()", hud)
        self.assertIn("Boss->DungeonBossRank >= 1", hud)
        self.assertIn("Boss->DungeonBossRank <= 5", hud)
        self.assertIn("Boss->DungeonBossFamily.IsNone()", hud)
        self.assertIn("REGIONAL BOSS  |  RANK %d / 5", hud)
        self.assertIn("PHASE %d / %d", hud)
        self.assertIn("PhaseCount=MoonfallDivineAbilities::FormCount(TransformationGod)", hud)
        self.assertIn("Phase<=PhaseCount", hud)
        self.assertIn("MoonfallDivineAbilities::FormName(TransformationGod,Boss->BossPhase)", hud)
        self.assertIn("Boss->BossMaxHealth", hud)
        self.assertIn("Boss->BossWarningEndTime - GetWorld()->GetTimeSeconds()", hud)
        self.assertIn("FMath::IsFinite(WarningRemaining) && WarningRemaining > 0.f", hud)
        self.assertIn('TEXT("%s  |  %.1fs  |  %s")', hud)
        self.assertIn("FLinearColor(1.f,0.35f,0.30f)", hud)
        self.assertIn("FLinearColor(0.35f,0.75f,1.f)", hud)
        self.assertNotIn("RED - DODGE ONLY", hud)
        self.assertNotIn("BLUE - PARRY / DODGE", hud)
        self.assertIn("GUARD / PARRY / DODGE", hud)
        self.assertIn("Boss->DungeonBossAttackLabel.ToString()", hud)
        self.assertIn("Boss->DungeonBossAttackWarningDuration", hud)
        self.assertIn("Seconds / Boss->DungeonBossAttackWarningDuration", hud)
        self.assertIn("Hero->BossWarningScale", hud)
        self.assertIn("Hero->GetTotalDefeatedDungeonBosses()", hud)
        self.assertIn("Hero->GetClearedDungeonZoneCount()", hud)
        self.assertIn("Hero->GetTotalDiscoveredDungeons()", hud)
        self.assertLess(hud.index("if (Hero->bInventoryOpen)"),
                        hud.index("const bool bRegionalBoss = Boss->bBoss"))
        self.assertNotIn("SetHealth(", hud)
        self.assertNotIn("MarkDungeonBossDefeated(", hud)


    def test_regional_attack_labels_match_actual_warning_and_combo_windups(self):
        enemy_h = (ROOT / "MoonfallEnemy.h").read_text(encoding="utf-8")
        enemy = (ROOT / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("FText DungeonBossAttackLabel;", enemy_h)
        self.assertIn("float DungeonBossAttackWarningDuration = 0.f;", enemy_h)
        for label in ("MOON CLEAVE", "HEAVY SLAM", "DASH STRIKE",
                      "SPINNING SWEEP", "SKYFALL SLAM", "QUICK STRIKE",
                      "POWER STRIKE", "WIDE SWEEP", "CRUSH ATTACK",
                      "COMBO FOLLOW-UP"):
            self.assertIn('TEXT("' + label + '")', enemy)
        self.assertIn("DungeonBossAttackLabel = FText::FromString(AttackLabel);", enemy)
        self.assertIn('DungeonBossAttackLabel = FText::FromString(TEXT("COMBO FOLLOW-UP"));', enemy)
        self.assertIn("DungeonBossAttackWarningDuration = FMath::Clamp(CurrentWindup, 0.1f, 5.f);", enemy)
        self.assertIn("Seconds / Boss->DungeonBossAttackWarningDuration", hud)
        self.assertIn("FMath::IsFinite(Boss->DungeonBossAttackWarningDuration)", hud)
        self.assertIn("FMath::Clamp(WarningRemaining, 0.f, 10.f)", hud)
        self.assertIn("Boss->BossWarningEndTime - GetWorld()->GetTimeSeconds()", hud)
        self.assertNotIn("TakeSpellDamage(", hud)
        self.assertNotIn("MarkDungeonBossDefeated(", hud)


    def test_phantom_blade_and_wukong_style_cues_obey_real_combat_rules(self):
        hero = self.hero_cpp
        hero_h = (ROOT / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
        enemy = (ROOT / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        enemy_h = (ROOT / "MoonfallEnemy.h").read_text(encoding="utf-8")
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("bool ApplyMoonfallDodgeOnlyDamageFrom(float Amount, const FVector& SourceLocation);", hero_h)
        self.assertIn("bool bIncomingDamageDodgeOnly = false;", hero_h)
        dodge = hero.split("bool AMoonfallHeroPawn::ApplyMoonfallDodgeOnlyDamageFrom(", 1)[1].split(
            "bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom(", 1)[0]
        self.assertLess(dodge.index("TGuardValue<bool> DodgeOnlyGuard(bIncomingDamageDodgeOnly, true);"),
                        dodge.index("ApplyMoonfallDamageFrom(Amount, SourceLocation)"))
        damage = hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::", 1)[0]
        self.assertIn("!bIncomingDamageDodgeOnly && bGuarding", damage)
        self.assertIn("!bIncomingDamageDodgeOnly && bGuarding && bFrontAttack", damage)
        self.assertIn("GetWorld()->GetTimeSeconds() < DamageImmunityUntil", damage)
        self.assertIn("bool bDungeonBossAttackDodgeOnly = false;", enemy_h)
        self.assertIn("bDungeonBossAttackDodgeOnly = BossSpecialMove == 2", enemy)
        self.assertIn("BossSpecialMove == 3 || BossSpecialMove == 5;", enemy)
        self.assertIn("bDungeonBossAttackDodgeOnly = false;", enemy)
        self.assertIn("Hero->ApplyMoonfallDodgeOnlyDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ActualDamage)", enemy)
        self.assertRegex(enemy, r"Hero->ApplyMoonfallDamageFromMeasured\(EffectiveAttackDamage, GetActorLocation\(\), ActualDamage,bRelicContact(?:,RelicProfile(?:,&GuardFeedback)?)?\)")
        self.assertIn("bRegionalCue&&bDungeonBossAttackDodgeOnly", enemy)
        self.assertIn("AquaticTarget->GetActiveDefenseCue(WorldTime)", hud)
        self.assertIn("Boss->GetActiveDefenseCue(WorldTime)", hud)
        self.assertIn("WindupEndsAt<=Now", enemy)
        cue = enemy.split("int32 AMoonfallEnemy::GetActiveDefenseCue(float Now) const", 1)[1].split("void AMoonfallEnemy::RefreshAttackTellMarker", 1)[0]
        self.assertIn("!bBoss&&!bPractice&&!bRanged&&bElite", cue)
        self.assertIn("bRegionalCue&&!bComboSecondHitActive", cue)
        self.assertIn("bSupportCastCommitted||bCompanionAttackCommitted", cue)
        self.assertIn("MoonfallAttackTellVisual::DefenseCue(", enemy)
        self.assertIn("const bool bRedDodge = Defense==MoonfallAttackTellVisual::EDefenseCue::Red;", hud)
        self.assertIn("const bool bBlueParry =", hud)
        for cue in ("RED - DODGE ONLY", "BLUE - PARRY / DODGE",
                    "IMPACT SOON", "IMPACT IMMINENT"):
            self.assertNotIn(cue, hud)
        self.assertIn("if(bRedDodge) HudRect(CueColor,X-13.f,Y+51.f,5.f,22.f);", hud)
        self.assertIn("if(bRedDodge || bBlueParry) HudRect", hud)
        self.assertIn("GUARD / PARRY / DODGE", hud)
        self.assertNotIn("if (Seconds <= 0.3f)", hud)
        self.assertIn("Hero->bReduceMotion", hud)
        self.assertIn("Boss->BossWarningEndTime - GetWorld()->GetTimeSeconds()", hud)

    def test_character_cosmetic_header_buttons_share_geometry_and_guard_input(self):
        self.assertIn("PanelWidth < 360.f || (Slot != 3 && Slot != 10)", self.hero_h)
        self.assertIn("PanelWidth < 600.f ? 80.f : 106.f", self.hero_h)
        self.assertIn("Bounds.Max.X-Bounds.Min.X", self.hud)
        self.assertIn("Hero->GetEquipmentAppearanceSnapshot(AppearanceStates)", self.hud)
        snapshot = self.hero_cpp.split("void AMoonfallHeroPawn::GetEquipmentAppearanceSnapshot(", 1)[1].split(
            "bool AMoonfallHeroPawn::CanAccessEquipmentAppearance()", 1)[0]
        for guard in ("CanAccessEquipmentAppearance()", "GetValidatedEquipmentCodes(Codes)",
                      "OutStates.IsValidIndex(Slot)", "MatchesEquipmentVisualFit(Entry)",
                      "MatchesEquipmentVisualEntryCode(Entry, Codes[Slot])", "AccumulateAppearanceState(OutStates[Slot], Entry.bAppearanceEnabled)"):
            self.assertIn(guard, snapshot)
        self.assertEqual(snapshot.count("GetValidatedEquipmentCodes(Codes)"), 1)
        self.assertNotIn("SetVisibility", snapshot)
        self.assertIn("GetAppearanceHeaderButton(Left,Top,PanelWidth,Slot,Bounds)", self.hud)
        self.assertIn("if (Appearance==State::Unavailable) continue;", self.hud)
        self.assertIn("if (ActivePage==0)", self.hud)
        click = self.hero_cpp.split("// Only the visible Stats & Gear header", 1)[1].split(
            "// Match all three HUD tabs.", 1)[0]
        for guard in ("!bCharacterRacePageOpen", "!bCharacterRepPageOpen",
                      "!bCharacterProfessionsPageOpen", "Bounds.IsInside(FVector2D(MouseX,MouseY))",
                      "Appearance!=State::Unavailable"):
            self.assertIn(guard, click)
        self.assertIn("GetAppearanceHeaderButton(PanelL,PanelT,PanelW,Slot,Bounds)", click)
        self.assertIn("SetEquipmentSlotAppearanceEnabled(Slot,Appearance!=State::Enabled)", click)
        self.assertNotIn("SaveWorldProgress", click)
        for function, end, slot in (("ControllerLeftShoulder", "ControllerRightShoulder", 3),
                                    ("ControllerRightShoulder", "ControllerLootOrSalvage", 10)):
            route = self.hero_cpp.split("void AMoonfallHeroPawn::" + function + "()", 1)[1].split(
                "void AMoonfallHeroPawn::" + end + "()", 1)[0]
            for guard in ("bInventoryOpen && bCharacterStatsOpen && !bSpellBookOpen",
                          "!bCharacterRacePageOpen", "!bCharacterRepPageOpen",
                          "!bCharacterProfessionsPageOpen", "Appearance!=EMoonfallEquipmentAppearanceState::Unavailable"):
                self.assertIn(guard, route)
            toggle = f"SetEquipmentSlotAppearanceEnabled({slot},Appearance!=EMoonfallEquipmentAppearanceState::Enabled)"
            self.assertIn(toggle, route)
            self.assertLess(route.index("Health <= 0.f"), route.index(toggle))
        self.assertIn("LB: head  RB: back", self.hud)

    def test_equipment_power_on_character_sheet_is_safe_and_read_only(self):
        # The source contract is not a native Unreal Editor runtime test.
        for declaration in ("GetItemPower(int32 ItemCode) const",
                            "GetEquipmentPower() const"):
            self.assertIn(declaration, self.hero_h)
            self.assertIn(declaration, self.hero_cpp)
        item = self.hero_cpp.split(
            "int32 AMoonfallHeroPawn::GetItemPower(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetEquipmentPower(", 1)[0]
        score = self.hero_cpp.split(
            "int32 AMoonfallHeroPawn::GetEquipmentPower(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetItemPowerDelta(", 1)[0]
        for expression in ("DecodeEquippedItem(ItemCode, Slot, Trait, Rarity, Tier)",
                           "Tier * 100 + Rarity * 10 + (Trait > 0 ? 1 : 0)",
                           "if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount) return 0;"):
            self.assertIn(expression, item)
        self.assertIn("Slot<MoonfallEquipmentLayout::ActiveSlotCount", score)
        self.assertIn("RefreshValidatedEquipmentSnapshot();", score)
        self.assertIn("GetItemPower(Codes[Slot])", score)
        self.assertNotIn("GetItemPower(GetEquipmentSlotCode(Slot))", score)
        self.assertNotIn("EquippedWeaponCode", score)
        self.assertNotIn("InventoryItemCodes.Contains(", score)
        self.assertIn("Hero->GetEquipmentPower()", self.hud)
        self.assertIn("Hero->GetItemPower(Hero->GetEquipmentSlotCode(0))", self.hud)
        self.assertNotIn("SaveWorldProgress()", item + score)


    def test_inventory_power_and_projected_set_preview_are_read_only(self):
        for declaration in ("GetItemPowerDelta(int32 ItemCode) const",
                            "GetProjectedSetPieceCount(int32 Affix, int32 CandidateCode) const"):
            self.assertIn(declaration, self.hero_h)
            self.assertIn(declaration, self.hero_cpp)
        delta = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetItemPowerDelta(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetProjectedSetPieceCount(", 1)[0]
        projected = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetProjectedSetPieceCount(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetSetPieceCount(", 1)[0]
        for code in (delta, projected):
            self.assertIn("InventoryItemCodes.Contains(", code)
            self.assertNotIn("EquipInventoryItem(", code)
            self.assertNotIn("SaveWorldProgress(", code)
        self.assertIn("CandidatePower - GetItemPower(GetEquipmentSlotCode(Slot))", delta)
        self.assertNotIn("EquippedWeaponCode", delta)
        self.assertIn("DecodeEquippedItem(", projected)
        self.assertIn("GetSetPieceCount(Affix)", projected)
        self.assertIn("const int32 CurrentCode = GetEquipmentSlotCode(Slot);", projected)
        self.assertIn("PreviousRarity >= 1", projected)
        self.assertIn("0, MoonfallEquipmentLayout::ActiveSlotCount", projected)
        self.assertNotIn("EquippedWeaponCode", projected)
        self.assertIn("CandidateRarity >= 1", projected)
        self.assertIn("Hero->GetItemPower(SelectedCode)-Hero->GetItemPower(CompareCode)", self.hud)
        self.assertIn("Hero->GetProjectedSetPieceCount(Trait,SelectedCode)", self.hud)
        self.assertIn("CachedSetPreviewRevision!=SetRevision", self.hud)
        self.assertIn("CachedSetPreviewLoadout!=SetLoadout", self.hud)
        self.assertIn("SET PREVIEW:", self.hud)
        self.assertIn("PowerCompareLine", self.hud)


    def test_legendary_perks_require_owned_canonical_gear_and_respect_caps(self):
        self.assertIn("HasLegendaryPerk(int32 Slot) const", self.hero_h)
        fn = self.hero_cpp.split("bool AMoonfallHeroPawn::HasLegendaryPerk(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetSetPieceCount(", 1)[0]
        self.assertIn("const int32 Code = GetEquipmentSlotCode(Slot);", fn)
        self.assertNotIn("EquippedWeaponCode", fn)
        self.assertNotIn("InventoryItemCodes.Contains(", fn)
        self.assertIn("DecodeEquippedItem(Code, Slot, Trait, Rarity, Tier)", fn)
        self.assertIn("Rarity == 5", fn)
        self.assertNotIn("SaveWorldProgress(", fn)
        self.assertIn("MoonfallAttributes::CriticalMultiplier(bCriticalSpell,bCriticalSpell&&HasLegendaryPerk(0))", self.hero_cpp)
        self.assertIn("MoonfallAttributes::LegendaryHasteBonus(HasLegendaryPerk(2))", self.hero_cpp)
        self.assertIn("GetSetPieceCount(2), HasLegendaryPerk(1), ShieldProtection);", self.hero_cpp)
        armor_policy = (ROOT / "MoonfallAttributes.h").read_text(encoding="utf-8").split("constexpr float EquipmentMitigation(",1)[1].split("\n }",1)[0]
        self.assertIn("LegendaryArmorBonus(Legendary)", armor_policy)
        self.assertIn("MoonfallAttributes::CriticalMultiplier(true,true)", self.hud)
        self.assertIn("MoonfallAttributes::LegendaryArmorBonus(true)*100.f", self.hud)
        self.assertIn("MoonfallAttributes::LegendaryHasteBonus(true)*100.f", self.hud)
        self.assertIn("FMath::Min(MoonfallAttributes::EquipmentArmorCeiling", self.hero_cpp)
        self.assertIn("0.f, 0.20f", self.hero_cpp)
        self.assertIn("LEGENDARY EQUIPMENT PERKS", self.hud)
        for slot in range(3):
            self.assertIn(f"Hero->HasLegendaryPerk({slot})", self.hud)

    def test_race_profile_lists_keep_playable_and_family_filters(self):
        import re
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        impl = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static TArray<FMoonfallRaceProfile> GetPlayableRaceProfiles();", header)
        self.assertIn("static TArray<FMoonfallRaceProfile> GetRaceProfilesByFamily(FName Family);", header)
        self.assertIn("UMoonfallRaceLibrary::GetPlayableRaceProfiles()", impl)
        self.assertIn("UMoonfallRaceLibrary::GetRaceProfilesByFamily(FName Family)", impl)
        playable = impl.split("UMoonfallRaceLibrary::GetPlayableRaceProfiles()", 1)[1].split(
            "UMoonfallRaceLibrary::GetRaceProfilesByFamily(", 1)[0]
        family = impl.split("UMoonfallRaceLibrary::GetRaceProfilesByFamily(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("GetPlayableRaceIds()", playable)
        self.assertIn("FindRaceProfile(RaceId, Profile) && Profile.bPlayableCandidate", playable)
        self.assertIn("if (Family.IsNone()) return Result;", family)
        self.assertIn("GetRaceIdsByFamily(Family)", family)
        self.assertIn("FindRaceProfile(RaceId, Profile) && Profile.Family == Family", family)
        self.assertEqual(len(re.findall(r'^\s*\{TEXT\("([a-z_]+)"\),', impl, re.MULTILINE)), 30)
        self.assertNotIn("SaveGame", playable + family)
        self.assertNotIn("SpawnActor", playable + family)

    def test_blueprint_race_selection_preview_is_read_only_and_fails_closed(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("struct FMoonfallRaceStatPreview", header)
        self.assertIn("static TArray<FName> GetRaceFamilies();", header)
        self.assertIn("static bool FindPlayableRaceProfile(FName RaceId, FMoonfallRaceProfile& Profile);", header)
        self.assertIn("static bool PreviewPlayableRaceStats(FName RaceId, float BaseVitality, float BasePower,", header)
        families = code.split("UMoonfallRaceLibrary::GetRaceFamilies()", 1)[1].split(
            "UMoonfallRaceLibrary::FindPlayableRaceProfile(", 1)[0]
        self.assertIn("if (!Result.Contains(Family))", families)
        select = code.split("UMoonfallRaceLibrary::FindPlayableRaceProfile(", 1)[1].split(
            "UMoonfallRaceLibrary::PreviewPlayableRaceStats(", 1)[0]
        self.assertIn("!Profile.bPlayableCandidate", select)
        self.assertIn("Profile = FMoonfallRaceProfile();", select)
        preview = code.split("UMoonfallRaceLibrary::PreviewPlayableRaceStats(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("Preview = FMoonfallRaceStatPreview();", preview)
        self.assertIn("FindPlayableRaceProfile(RaceId, Profile)", preview)
        for stat in ("Vitality", "Power", "Speed"):
            self.assertIn("FMath::IsFinite(Base" + stat + ")", preview)
            self.assertIn("Base" + stat + " < 0.f", preview)
            self.assertIn("FMath::IsFinite(" + stat + ")", preview)
            self.assertIn("Preview." + stat + " = " + stat + ";", preview)
        self.assertNotIn("SaveGame", families + select + preview)
        self.assertNotIn("SpawnActor", families + select + preview)

    def test_race_comparison_is_read_only_and_failure_atomic(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("struct FMoonfallRaceStatComparison", header)
        self.assertIn("static TArray<FMoonfallRaceProfile> GetPlayableRaceProfilesByFamily(FName Family);", header)
        self.assertIn("static bool ComparePlayableRaceStats(FName CurrentRaceId, FName CandidateRaceId,", header)
        filt = code.split("UMoonfallRaceLibrary::GetPlayableRaceProfilesByFamily(", 1)[1].split(
            "UMoonfallRaceLibrary::ComparePlayableRaceStats(", 1)[0]
        self.assertIn("if (Family.IsNone()) return Result;", filt)
        self.assertIn("GetRaceProfilesByFamily(Family)", filt)
        self.assertIn("if (Profile.bPlayableCandidate)", filt)
        comparison = code.split("UMoonfallRaceLibrary::ComparePlayableRaceStats(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("Comparison = FMoonfallRaceStatComparison();", comparison)
        self.assertIn("PreviewPlayableRaceStats(CurrentRaceId,", comparison)
        self.assertIn("PreviewPlayableRaceStats(CandidateRaceId,", comparison)
        for stat in ("Vitality", "Power", "Speed"):
            self.assertIn("Candidate." + stat + " - Current." + stat, comparison)
            self.assertIn("FMath::IsFinite(Delta" + stat + ")", comparison)
            self.assertIn("Comparison.Delta." + stat + " = Delta" + stat + ";", comparison)
        self.assertLess(comparison.index("FMath::IsFinite(DeltaSpeed)"),
                        comparison.index("Comparison.Current = Current;"))
        self.assertNotIn("SaveGame", comparison + filt)
        self.assertNotIn("SpawnActor", comparison + filt)

    def test_playable_race_selection_entries_batch_is_ordered_and_atomic(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("struct FMoonfallRaceSelectionEntry", header)
        self.assertIn("FMoonfallRaceProfile Profile;", header)
        self.assertIn("FMoonfallRaceStatPreview Stats;", header)
        self.assertIn("static bool BuildPlayableRaceSelectionEntries(float BaseVitality, float BasePower,", header)
        batch = code.split("UMoonfallRaceLibrary::BuildPlayableRaceSelectionEntries(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("Entries.Reset();", batch)
        self.assertIn("GetPlayableRaceProfiles()", batch)
        self.assertIn("if (!Family.IsNone() && Profile.Family != Family)", batch)
        self.assertIn("Entry.Profile = Profile;", batch)
        self.assertIn("PreviewPlayableRaceStats(Profile.RaceId, BaseVitality, BasePower,", batch)
        self.assertIn("TArray<FMoonfallRaceSelectionEntry> Built;", batch)
        self.assertIn("Entries = MoveTemp(Built);", batch)
        self.assertLess(batch.index("Entries.Reset();"), batch.index("TArray<FMoonfallRaceSelectionEntry> Built;"))
        self.assertLess(batch.index("if (!PreviewPlayableRaceStats("), batch.index("Entries = MoveTemp(Built);"))
        for stat in ("Vitality", "Power", "Speed"):
            self.assertIn("!FMath::IsFinite(Base" + stat + ")", batch)
            self.assertIn("Base" + stat + " < 0.f", batch)
        self.assertNotIn("SaveGame", batch)
        self.assertNotIn("SpawnActor", batch)

    def test_race_catalog_values_and_playable_families_are_consistent(self):
        import math
        import re
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        self.assertIn("static TArray<FName> GetPlayableRaceFamilies();", header)
        family_fn = code.split("UMoonfallRaceLibrary::GetPlayableRaceFamilies()", 1)[1].split(
            "UMoonfallRaceLibrary::FindPlayableRaceProfile(", 1)[0]
        self.assertIn("if (!Row.bPlayable) continue;", family_fn)
        self.assertIn("if (!Result.Contains(Family))", family_fn)
        self.assertIn("Result.Add(Family);", family_fn)
        pattern = (
            r'^\s*\{TEXT\("([a-z_]+)"\),\s*TEXT\("([^"]+)"\),\s*'
            r'TEXT\("([A-Za-z]+)"\),\s*(true|false),\s*'
            r'([0-9.]+)f,\s*([0-9.]+)f,\s*([0-9.]+)f\},'
        )
        rows = re.findall(pattern, code, re.MULTILINE)
        self.assertEqual(len(rows), 30, "Every race must have a parseable stat row")
        self.assertEqual(len({row[0] for row in rows}), 30)
        playable = [row for row in rows if row[3] == "true"]
        self.assertGreater(len(playable), 0)
        self.assertLess(len(playable), 30)
        families = {row[2] for row in rows}
        self.assertTrue({row[2] for row in playable}.issubset(families))
        for race_id, display_name, family, _, vitality, power, speed in rows:
            self.assertTrue(display_name and family, race_id)
            for value in (vitality, power, speed):
                number = float(value)
                self.assertTrue(math.isfinite(number) and 0.0 < number <= 3.0, race_id)
        human = next(row for row in rows if row[0] == "human")
        self.assertEqual(human[3:], ("true", "1.", "1.", "1."))

    def test_playable_race_navigation_wraps_and_ignores_unplayable_races(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool GetAdjacentPlayableRaceId(FName CurrentRaceId, FName Family,", header)
        nav = code.split("UMoonfallRaceLibrary::GetAdjacentPlayableRaceId(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("NextRaceId = NAME_None;", nav)
        self.assertIn("if (!Row.bPlayable || (!Family.IsNone() && FName(Row.Family) != Family))", nav)
        self.assertIn("if (Candidates.IsEmpty())", nav)
        self.assertIn("Candidates.IndexOfByKey(CurrentRaceId)", nav)
        self.assertIn("Index == INDEX_NONE", nav)
        self.assertIn("(Index + 1) % Candidates.Num()", nav)
        self.assertIn("(Index + Candidates.Num() - 1) % Candidates.Num()", nav)
        self.assertIn("NextRaceId = Candidates[NextIndex];", nav)
        self.assertNotIn("SaveGame", nav)
        self.assertNotIn("SpawnActor", nav)

    def test_playable_race_family_tab_navigation_wraps_without_mutation(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool GetAdjacentPlayableRaceFamily(FName CurrentFamily, bool bForward,", header)
        nav = code.split("UMoonfallRaceLibrary::GetAdjacentPlayableRaceFamily(", 1)[1].split(
            "UMoonfallRaceLibrary::FindPlayableRaceProfile(", 1)[0]
        self.assertIn("NextFamily = NAME_None;", nav)
        self.assertIn("GetPlayableRaceFamilies()", nav)
        self.assertIn("if (Families.IsEmpty())", nav)
        self.assertIn("Families.IndexOfByKey(CurrentFamily)", nav)
        self.assertIn("Index == INDEX_NONE", nav)
        self.assertIn("(Index + 1) % Families.Num()", nav)
        self.assertIn("(Index + Families.Num() - 1) % Families.Num()", nav)
        self.assertIn("NextFamily = Families[NextIndex];", nav)
        self.assertNotIn("SaveGame", nav)
        self.assertNotIn("SpawnActor", nav)

    def test_family_switch_keeps_valid_playable_race_or_selects_first(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool ResolvePlayableRaceForFamily(FName CurrentRaceId, FName Family,", header)
        fn = code.split("UMoonfallRaceLibrary::ResolvePlayableRaceForFamily(", 1)[1].split(
            "UMoonfallRaceLibrary::FindPlayableRaceProfile(", 1)[0]
        self.assertIn("ResolvedRaceId = NAME_None;", fn)
        self.assertIn("FindPlayableRaceProfile(CurrentRaceId, Current)", fn)
        self.assertIn("(Family.IsNone() || Current.Family == Family)", fn)
        self.assertIn("ResolvedRaceId = Current.RaceId;", fn)
        self.assertIn("if (!Row.bPlayable || (!Family.IsNone() && FName(Row.Family) != Family))", fn)
        self.assertIn("ResolvedRaceId = FName(Row.Id);", fn)
        self.assertIn("return false;", fn)
        self.assertNotIn("SaveGame", fn)
        self.assertNotIn("SpawnActor", fn)

    def test_adjacent_family_and_race_navigation_are_atomic(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        impl = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool GetAdjacentPlayableRaceFamilySelection(", header)
        fn = impl.split("UMoonfallRaceLibrary::GetAdjacentPlayableRaceFamilySelection(", 1)[1].split(
            "UMoonfallRaceLibrary::FindPlayableRaceProfile(", 1)[0]
        self.assertIn("NextFamily = NAME_None;", fn)
        self.assertIn("NextRaceId = NAME_None;", fn)
        self.assertIn("GetAdjacentPlayableRaceFamily(CurrentFamily, bForward, CandidateFamily)", fn)
        self.assertIn("ResolvePlayableRaceForFamily(CurrentRaceId, CandidateFamily, CandidateRace)", fn)
        self.assertLess(fn.index("ResolvePlayableRaceForFamily("), fn.index("NextFamily = CandidateFamily;"))
        self.assertLess(fn.index("NextFamily = CandidateFamily;"), fn.index("NextRaceId = CandidateRace;"))
        self.assertNotIn("SaveGame", fn)
        self.assertNotIn("SpawnActor", fn)

    def test_playable_race_position_is_one_based_and_filtered(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        impl = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool GetPlayableRaceSelectionPosition(FName RaceId, FName Family,", header)
        fn = impl.split("UMoonfallRaceLibrary::GetPlayableRaceSelectionPosition(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("Position = 0;", fn)
        self.assertIn("Total = 0;", fn)
        self.assertIn("if (!Row.bPlayable || (!Family.IsNone() && FName(Row.Family) != Family))", fn)
        self.assertIn("++CandidateCount;", fn)
        self.assertIn("if (RaceId == FName(Row.Id))", fn)
        self.assertIn("FoundPosition = CandidateCount;", fn)
        self.assertIn("if (FoundPosition == 0)", fn)
        self.assertLess(fn.index("if (FoundPosition == 0)"), fn.index("Position = FoundPosition;"))
        self.assertIn("Total = CandidateCount;", fn)
        self.assertNotIn("SaveGame", fn)
        self.assertNotIn("SpawnActor", fn)

    def test_playable_family_position_counts_only_available_tabs(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool GetPlayableRaceFamilyPosition(FName Family, int32& Position,", header)
        fn = code.split("UMoonfallRaceLibrary::GetPlayableRaceFamilyPosition(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("Position = 0;", fn)
        self.assertIn("Total = 0;", fn)
        self.assertIn("GetPlayableRaceFamilies()", fn)
        self.assertIn("Families.IndexOfByKey(Family)", fn)
        self.assertIn("if (FoundIndex == INDEX_NONE)", fn)
        self.assertLess(fn.index("if (FoundIndex == INDEX_NONE)"), fn.index("Position = FoundIndex + 1;"))
        self.assertIn("Total = Families.Num();", fn)
        self.assertNotIn("SaveGame", fn)
        self.assertNotIn("SpawnActor", fn)

    def test_race_selector_documents_keyboard_and_controller_only(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        self.assertIn("keyboard and controller", header)
        self.assertNotIn("single-switch", header.lower())
        self.assertNotIn("switch-accessible", header.lower())

    def test_race_selection_snapshot_consistent_and_failure_atomic(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        impl = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("struct FMoonfallRaceSelectionState", header)
        for name in ("RaceId", "Family", "Profile", "Stats", "RacePosition",
                     "RaceTotal", "FamilyPosition", "FamilyTotal"):
            self.assertIn(name, header)
        self.assertIn("static bool BuildPlayableRaceSelectionState(", header)
        fn = impl.split("UMoonfallRaceLibrary::BuildPlayableRaceSelectionState(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("State = FMoonfallRaceSelectionState();", fn)
        self.assertIn("FMoonfallRaceSelectionState Candidate;", fn)
        self.assertIn("ResolvePlayableRaceForFamily(CurrentRaceId, Family, Candidate.RaceId)", fn)
        self.assertIn("FindPlayableRaceProfile(Candidate.RaceId, Candidate.Profile)", fn)
        self.assertIn("PreviewPlayableRaceStats(Candidate.RaceId, BaseVitality, BasePower,", fn)
        self.assertIn("GetPlayableRaceSelectionPosition(Candidate.RaceId, Family,", fn)
        self.assertIn("if (!Family.IsNone()", fn)
        self.assertIn("GetPlayableRaceFamilyPosition(Family, Candidate.FamilyPosition,", fn)
        self.assertIn("State = MoveTemp(Candidate);", fn)
        self.assertLess(fn.index("GetPlayableRaceFamilyPosition("),
                        fn.index("State = MoveTemp(Candidate);"))
        self.assertNotIn("SaveGame", fn)
        self.assertNotIn("SpawnActor", fn)

    def test_keyboard_controller_race_step_returns_consistent_snapshot(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool StepPlayableRaceSelectionState(", header)
        step = code.split("UMoonfallRaceLibrary::StepPlayableRaceSelectionState(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("State = FMoonfallRaceSelectionState();", step)
        self.assertIn("GetAdjacentPlayableRaceId(CurrentRaceId, Family, bForward, NextRaceId)", step)
        self.assertIn("BuildPlayableRaceSelectionState(NextRaceId, Family, BaseVitality,", step)
        self.assertIn("if (Candidate.RaceId != NextRaceId)", step)
        self.assertIn("State = MoveTemp(Candidate);", step)
        self.assertLess(step.index("if (Candidate.RaceId != NextRaceId)"),
                        step.index("State = MoveTemp(Candidate);"))
        self.assertNotIn("SaveGame", step)
        self.assertNotIn("SpawnActor", step)
        self.assertNotIn("single-switch", header.lower())

    def test_keyboard_controller_family_step_returns_matching_snapshot(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool StepPlayableRaceFamilySelectionState(", header)
        step = code.split("UMoonfallRaceLibrary::StepPlayableRaceFamilySelectionState(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("State = FMoonfallRaceSelectionState();", step)
        self.assertIn("GetAdjacentPlayableRaceFamilySelection(CurrentRaceId, CurrentFamily,", step)
        self.assertIn("BuildPlayableRaceSelectionState(NextRaceId, NextFamily, BaseVitality,", step)
        self.assertIn("Candidate.Family != NextFamily || Candidate.RaceId != NextRaceId", step)
        self.assertIn("State = MoveTemp(Candidate);", step)
        self.assertLess(step.index("Candidate.Family != NextFamily"), step.index("State = MoveTemp(Candidate);"))
        self.assertNotIn("SaveGame", step)
        self.assertNotIn("SpawnActor", step)
        self.assertNotIn("single-switch", header.lower())

    def test_keyboard_controller_position_selection_validates_grid_index(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool SelectPlayableRaceAtPosition(", header)
        fn = code.split("UMoonfallRaceLibrary::SelectPlayableRaceAtPosition(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("State = FMoonfallRaceSelectionState();", fn)
        self.assertIn("if (Position <= 0)", fn)
        self.assertIn("if (!Row.bPlayable || (!Family.IsNone() && FName(Row.Family) != Family))", fn)
        self.assertIn("++CurrentPosition;", fn)
        self.assertIn("if (CurrentPosition != Position)", fn)
        self.assertIn("BuildPlayableRaceSelectionState(FName(Row.Id), Family, BaseVitality,", fn)
        self.assertIn("Candidate.RaceId != FName(Row.Id) || Candidate.RacePosition != Position", fn)
        self.assertIn("State = MoveTemp(Candidate);", fn)
        self.assertLess(fn.index("Candidate.RaceId != FName(Row.Id)"), fn.index("State = MoveTemp(Candidate);"))
        self.assertNotIn("SaveGame", fn)
        self.assertNotIn("SpawnActor", fn)
        self.assertNotIn("single-switch", header.lower())

    def test_race_grid_pagination_bounds_and_atomic_outputs(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        impl = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool BuildPlayableRaceGridPage(", header)
        page = impl.split("UMoonfallRaceLibrary::BuildPlayableRaceGridPage(", 1)[1].split(
            "UMoonfallRaceLibrary::MovePlayableRaceGridSelection(", 1)[0]
        self.assertIn("Entries.Reset();", page)
        self.assertIn("TotalPages = 0;", page)
        self.assertIn("Columns > 12", page)
        self.assertIn("Rows > 6", page)
        self.assertIn("PageIndex < 0", page)
        self.assertIn("BuildPlayableRaceSelectionEntries(BaseVitality, BasePower, BaseSpeed,", page)
        self.assertIn("if (PageIndex >= CandidatePages)", page)
        self.assertIn("Page.Reserve(Last - First);", page)
        self.assertIn("Entries = MoveTemp(Page);", page)
        self.assertIn("TotalPages = CandidatePages;", page)
        self.assertLess(page.index("if (PageIndex >= CandidatePages)"),
                        page.index("Entries = MoveTemp(Page);"))

    def test_race_grid_dpad_navigation_handles_partial_rows_and_invalid_axes(self):
        header = (ROOT / "MoonfallRaceLibrary.h").read_text(encoding="utf-8")
        impl = (ROOT / "MoonfallRaceLibrary.cpp").read_text(encoding="utf-8")
        self.assertIn("static bool MovePlayableRaceGridSelection(", header)
        grid = impl.split("UMoonfallRaceLibrary::MovePlayableRaceGridSelection(", 1)[1].split(
            "UMoonfallRaceLibrary::FindRaceProfile(", 1)[0]
        self.assertIn("State = FMoonfallRaceSelectionState();", grid)
        self.assertIn("Columns < 1 || Columns > 12", grid)
        self.assertIn("(Horizontal != 0 && Vertical != 0)", grid)
        self.assertIn("(Horizontal == 0 && Vertical == 0)", grid)
        self.assertIn("GetPlayableRaceProfilesByFamily(Family)", grid)
        self.assertIn("CurrentIndex != INDEX_NONE", grid)
        self.assertIn("(CurrentIndex + Horizontal + Profiles.Num()) % Profiles.Num()", grid)
        self.assertIn("CurrentIndex / Columns", grid)
        self.assertIn("CurrentIndex % Columns", grid)
        self.assertIn("FMath::Clamp(CurrentRow + Vertical, 0, LastRow)", grid)
        self.assertIn("FMath::Min(NextRow * Columns + CurrentColumn, Profiles.Num() - 1)", grid)
        self.assertIn("BuildPlayableRaceSelectionState(Profiles[NextIndex].RaceId, Family,", grid)
        self.assertIn("State = MoveTemp(Candidate);", grid)
        self.assertNotIn("SaveGame", grid)
        self.assertNotIn("SpawnActor", grid)
        self.assertNotIn("single-switch", header.lower())

    def test_wow_inspired_original_moonfall_character_creation_umg(self):
        root = ROOT / "MoonfallCharacterCreationWidget"
        header = root.with_suffix(".h").read_text(encoding="utf-8")
        code = root.with_suffix(".cpp").read_text(encoding="utf-8")
        build = (ROOT / "MoonfallUnreal.Build.cs").read_text(encoding="utf-8")
        for dependency in ('"UMG"', '"Slate"', '"SlateCore"'):
            self.assertIn(dependency, build)
        self.assertIn("class MOONFALLUNREAL_API UMoonfallCharacterCreationWidget", header)
        self.assertIn("class MOONFALLUNREAL_API UMoonfallRaceChoiceButton", header)
        self.assertIn("void SetPreviewTexture(UTexture2D* ExistingMoonfallTexture);", header)
        self.assertIn("virtual FReply NativeOnKeyDown(", header)
        for section in ("CHOOSE YOUR RACE", "CHOOSE YOUR HERO", "RACE DETAILS"):
            self.assertIn(section, code)
        self.assertIn("WidgetTree->RootWidget = Frame;", code)
        self.assertIn("Frame->SetBrushColor(", code)
        self.assertIn("Label->SetColorAndOpacity(", code)
        self.assertIn("WidgetTree->ConstructWidget<UScrollBox>()", code)
        self.assertIn("WidgetTree->ConstructWidget<UMoonfallRaceChoiceButton>()", code)
        self.assertIn("Choice->OnRaceActivated.AddDynamic(this,", code)
        self.assertIn("UMoonfallRaceLibrary::GetPlayableRaceProfilesByFamily(CurrentFamily)", code)
        self.assertIn("UMoonfallRaceLibrary::BuildPlayableRaceSelectionState(", code)
        self.assertIn("UMoonfallRaceLibrary::StepPlayableRaceSelectionState(", code)
        self.assertIn("UMoonfallRaceLibrary::StepPlayableRaceFamilySelectionState(", code)
        self.assertIn("PreviewImage->SetBrushFromTexture(PreviewTexture);", code)
        # Keyboard arrows are now exclusive to movement. The race chooser
        # uses PageUp/PageDown while controller D-pad navigation is retained.
        for key in ("EKeys::PageUp", "EKeys::PageDown",
                    "EKeys::Gamepad_DPad_Left", "EKeys::Gamepad_DPad_Right",
                    "EKeys::Gamepad_DPad_Up", "EKeys::Gamepad_DPad_Down"):
            self.assertIn(key, code)
        self.assertNotIn("single-switch", header.lower() + code.lower())
        self.assertNotIn("SaveGame", code)
        self.assertNotIn("SpawnActor", code)
        self.assertNotIn("blizzard", code.lower())
        self.assertNotIn("alliance", code.lower())
        self.assertNotIn("horde", code.lower())

    def test_race_selector_preview_and_confirmation_use_game_hooks(self):
        header = (ROOT / "MoonfallCharacterCreationWidget.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        self.assertIn("FMoonfallRaceSelectionConfirmed OnRaceConfirmed;", header)
        self.assertIn("void OnRacePreviewRequested(FName RaceId);", header)
        self.assertIn("void HandleConfirmRace();", header)
        self.assertIn("OnRaceConfirmed.Broadcast(Selection.RaceId);", code)
        self.assertIn("OnRacePreviewRequested(Next.RaceId);", code)
        self.assertIn("bRaceChanged = Selection.RaceId != Next.RaceId", code)
        self.assertIn('TEXT("REVIEW ANCESTRY")', code)
        self.assertIn('TEXT("SAVE PERMANENT ANCESTRY")', code)
        self.assertIn('TEXT("SAVE CHARACTER")', code)
        self.assertIn("if(bExistingProfile)SavedAncestryId=Hero->RaceId;", code)
        self.assertIn("if(bExistingProfile)return;", code)
        self.assertIn("EKeys::Enter", code)
        self.assertIn("EKeys::Gamepad_FaceButton_Bottom", code)
        # Keep the prior Selection intact until refresh compares it to the new race.
        for function in ("SelectRace", "AdvanceRace", "AdvanceFamily"):
            segment = code.split("void UMoonfallCharacterCreationWidget::" + function + "(", 1)[1].split(
                "RefreshSelection();", 1)[0]
            self.assertNotIn("Selection = Next;", segment)
        self.assertNotIn("SaveGame", code)
        self.assertNotIn("SpawnActor", code)

    def test_character_creation_mouse_preview_drag_zoom_and_list_scroll(self):
        header = (ROOT / "MoonfallCharacterCreationWidget.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        self.assertIn("void OnPreviewRotateRequested(float DeltaYaw);", header)
        self.assertIn("void OnPreviewZoomRequested(float ZoomSteps);", header)
        for hook in ("NativeOnMouseButtonDown", "NativeOnMouseButtonUp",
                     "NativeOnMouseMove", "NativeOnMouseWheel"):
            self.assertIn(hook, header)
            self.assertIn("UMoonfallCharacterCreationWidget::" + hook + "(", code)
        self.assertIn("GetCachedGeometry().IsUnderLocation(ScreenPosition)", code)
        self.assertIn("bDraggingPreview = true;", code)
        self.assertIn("CaptureMouse(TakeWidget())", code)
        self.assertIn("bDraggingPreview = false;", code)
        self.assertIn("ReleaseMouseCapture()", code)
        self.assertIn("InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton)", code)
        self.assertIn("GetCursorDelta().X", code)
        self.assertIn("FMath::IsFinite(DeltaX)", code)
        self.assertIn("OnPreviewRotateRequested(", code)
        self.assertIn("GetWheelDelta()", code)
        self.assertIn("FMath::IsFinite(WheelDelta)", code)
        self.assertIn("OnPreviewZoomRequested(", code)
        self.assertIn("Super::NativeOnMouseWheel(InGeometry, InMouseEvent)", code)
        self.assertIn("ESlateVisibility::HitTestInvisible", code)
        self.assertNotIn("single-switch", header.lower() + code.lower())
        self.assertNotIn("SaveGame", code)
        self.assertNotIn("SpawnActor", code)

    def test_dedicated_preview_rig_has_safe_rotation_zoom_and_reset(self):
        header = (ROOT / "MoonfallCharacterCreationWidget.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        self.assertIn("void BindPreviewRig(USceneComponent* PreviewPivot, USpringArmComponent* PreviewArm);", header)
        self.assertIn("void ResetPreviewView();", header)
        self.assertIn("TWeakObjectPtr<USceneComponent> PreviewRotationPivot;", header)
        self.assertIn("TWeakObjectPtr<USpringArmComponent> PreviewZoomArm;", header)
        for name in ("BindPreviewRig", "RotatePreview", "ZoomPreview", "ResetPreviewView"):
            self.assertIn("UMoonfallCharacterCreationWidget::" + name + "(", code)
        self.assertIn("InitialPreviewRotation = PreviewRotationPivot->GetRelativeRotation();", code)
        self.assertIn("InitialPreviewArmLength = PreviewZoomArm->TargetArmLength;", code)
        self.assertIn("PreviewRotationPivot->AddLocalRotation(FRotator(0.f, DeltaYaw, 0.f));", code)
        self.assertIn("FMath::Clamp(Distance - ZoomSteps * 40.f, 125.f, FMath::Max(650.f,InitialPreviewArmLength))", code)
        self.assertIn("ZoomSteps = FMath::Clamp(ZoomSteps, -1.f, 1.f);", code)
        self.assertIn("if (!FMath::IsFinite(Distance))", code)
        self.assertIn("PreviewRotationPivot->SetRelativeRotation(InitialPreviewRotation);", code)
        self.assertIn("PreviewZoomArm->TargetArmLength = InitialPreviewArmLength;", code)
        self.assertIn("OnPreviewRotateRequested(DeltaYaw);", code)
        self.assertIn("OnPreviewZoomRequested(ZoomSteps);", code)
        self.assertIn("RotatePreview(DeltaX * 0.35f);", code)
        self.assertIn("ZoomPreview(WheelDelta);", code)
        self.assertIn('TEXT("RESET VIEW")', code)
        self.assertIn("HandleResetPreview()", code)
        self.assertNotIn("SaveGame", code)
        self.assertNotIn("SpawnActor", code)
        self.assertNotIn("single-switch", header.lower() + code.lower())

    def test_native_character_preview_actor_is_no_tick_and_asset_safe(self):
        header = (ROOT / "MoonfallCharacterPreviewActor.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallCharacterPreviewActor.cpp").read_text(encoding="utf-8")
        self.assertIn("class MOONFALLUNREAL_API AMoonfallCharacterPreviewActor", header)
        self.assertIn("TObjectPtr<USkeletalMeshComponent> CharacterMesh;", header)
        self.assertIn("TObjectPtr<USpringArmComponent> CameraArm;", header)
        self.assertIn("TObjectPtr<USceneCaptureComponent2D> Capture;", header)
        self.assertIn("TObjectPtr<UTextureRenderTarget2D> PreviewRenderTarget;", header)
        self.assertIn("PrimaryActorTick.bCanEverTick = false;", code)
        self.assertIn("CharacterMesh->SetupAttachment(RotationPivot);", code)
        self.assertIn("CameraArm->SetupAttachment(StageRoot);", code)
        self.assertIn("Capture->SetupAttachment(CameraArm, USpringArmComponent::SocketName);", code)
        self.assertIn("Capture->bCaptureEveryFrame = false;", code)
        self.assertIn("Capture->bCaptureOnMovement = false;", code)
        self.assertIn("Capture->TextureTarget = InRenderTarget;", code)
        self.assertIn("Capture->CaptureScene();", code)
        self.assertNotIn("SpawnActor", code)
        self.assertNotIn("SaveGame", code)
        # Only the guarded, empty custom preview can adopt an existing body.
        before, custom = code.split("bool AMoonfallCharacterPreviewActor::BindEmptyCustomPlayerBody(", 1)
        bind, after = custom.split("bool AMoonfallCharacterPreviewActor::RefreshCustomPlayerPhysique(", 1)
        self.assertNotIn("SetSkeletalMesh(", before + after)
        self.assertEqual(bind.count("SetSkeletalMesh("), 1)
        assignment = bind.index("CharacterMesh->SetSkeletalMesh(Body,true)")
        for guard in ("!Hero->HasCustomPlayerPhysique()", "!Hero->HasPlayerPhysiqueVisuals()",
                      "CharacterMesh==Hero->GetMesh()", "Moonfall.CustomPlayerPreview",
                      "IsValid(CharacterMesh->GetSkeletalMeshAsset())",
                      "CharacterMesh->GetAnimInstance()", "if(!IsValid(Body))return false;"):
            self.assertIn(guard, bind[:assignment])
        self.assertIn("CharacterMesh->GetSkeletalMeshAsset()!=Body", bind[assignment:])
        self.assertIn("Hero->ApplyPlayerPhysiqueToPreview(CharacterMesh)", bind[assignment:])
        self.assertIn("&& !BindEmptyCustomPlayerBody(Hero)".replace("&& ", "&&"), after)

    def test_character_widget_binds_preview_render_target_and_refreshes_it(self):
        header = (ROOT / "MoonfallCharacterCreationWidget.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        self.assertIn("void BindPreviewActor(AMoonfallCharacterPreviewActor* PreviewActor);", header)
        self.assertIn("void SetPreviewRenderTarget(UTextureRenderTarget2D* ExistingTarget);", header)
        self.assertIn("TWeakObjectPtr<AMoonfallCharacterPreviewActor> BoundPreviewActor;", header)
        self.assertIn("Brush.SetResourceObject(PreviewTarget);", code)
        self.assertIn("PreviewImage->SetBrush(Brush);", code)
        self.assertIn("PreviewActor->GetPreviewPivot()", code)
        self.assertIn("PreviewActor->GetPreviewArm()", code)
        self.assertIn("PreviewActor->SetPreviewRenderTarget(PreviewActor->GetPreviewRenderTarget());", code)
        self.assertIn("SetPreviewRenderTarget(PreviewActor->GetPreviewRenderTarget());", code)
        # Verify each interaction, not the number of duplicated render calls.
        for method, next_method in (
            ("RotatePreview(", "ZoomPreview("),
            ("ZoomPreview(", "ResetPreviewView("),
            ("ResetPreviewView()", "RefreshRaceList()"),
        ):
            section = code.split("void UMoonfallCharacterCreationWidget::" + method, 1)[1].split(
                "void UMoonfallCharacterCreationWidget::" + next_method, 1)[0]
            self.assertIn("RefreshBoundCustomPhysique();", section, method)
        refresh = code.split("void UMoonfallCharacterCreationWidget::RefreshBoundCustomPhysique()", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::BindPreviewRig(", 1)[0]
        # Both custom sculpt and preset paths require a valid isolated preview.
        self.assertIn("BoundPreviewActor.IsValid()&&(bCustomSculpt?", refresh)
        self.assertIn("BoundPreviewActor->PreviewBodySculpt(ConfirmationHero.Get()", refresh)
        self.assertIn("BoundPreviewActor->PreviewPhysiquePreset(ConfirmationHero.Get()", refresh)
        self.assertIn("if(BoundPreviewActor.IsValid())BoundPreviewActor->RefreshPreview();", refresh)
        actor = (ROOT / "MoonfallCharacterPreviewActor.cpp").read_text(encoding="utf-8")
        custom = actor.split("bool AMoonfallCharacterPreviewActor::RefreshCustomPlayerPhysique(", 1)[1]
        self.assertIn("Hero->ApplyPlayerPhysiqueToPreview(CharacterMesh)", custom)
        self.assertIn("RefreshPreview();", custom)
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        preview = hero.split("bool AMoonfallHeroPawn::ApplyPlayerPhysiqueToPreview(", 1)[1].split(
            "void AMoonfallHeroPawn::RefreshPlayerPhysique()", 1)[0]
        self.assertIn("!HasPlayerPhysiqueVisuals()", preview)
        readiness = hero.split("bool AMoonfallHeroPawn::HasPlayerPhysiqueVisuals()", 1)[1].split(
            "bool AMoonfallHeroPawn::IsCompatibleCustomPlayerPhysiqueBody(", 1)[0]
        self.assertIn("!HasCustomPlayerPhysique()", readiness)
        self.assertIn("MF_PlayerConditioning", readiness)
        self.assertIn('Moonfall.CustomPlayerPreview', preview)
        self.assertIn("Preview==GetMesh()", preview)
        self.assertIn("Preview->GetSkeletalMeshAsset()!=GetMesh()->GetSkeletalMeshAsset()", preview)
        self.assertIn("ApplyPhysiqueMorphs(Preview,true);", preview)
        self.assertNotIn("single-switch", header.lower() + code.lower())
        self.assertNotIn("SaveGame", code)
        self.assertNotIn("SpawnActor", code)

    def test_preview_asset_swap_clears_stale_brush_and_preserves_preconstruct_bind(self):
        code = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        self.assertIn("PreviewImage->SetDesiredSizeOverride(FVector2D(480.f, 600.f));", code)
        self.assertIn("SetAnchorsInViewport(FAnchors(0.f,0.f,1.f,1.f));", code)
        self.assertIn("SetDesiredSizeInViewport(FVector2D::ZeroVector);", code)
        self.assertIn("PreviewScale->SetStretch(EStretch::ScaleToFit);", code)
        self.assertIn("PreviewWidth.Value=0.50f;", code)
        self.assertIn('ConfirmButton=RowButton(FooterActions,TEXT("REVIEW ANCESTRY"));', code)
        build = code.split("void UMoonfallCharacterCreationWidget::BuildLayout()", 1)[1].split(
            "bool UMoonfallCharacterCreationWidget::InitializeSelection(", 1)[0]
        self.assertIn("if (PreviewTarget)", build)
        self.assertIn("SetPreviewRenderTarget(PreviewTarget);", build)
        self.assertIn("SetPreviewTexture(PreviewTexture);", build)
        portrait = code.split("void UMoonfallCharacterCreationWidget::SetPreviewTexture(", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::SetPreviewRenderTarget(", 1)[0]
        render = code.split("void UMoonfallCharacterCreationWidget::SetPreviewRenderTarget(", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::BindPreviewActor(", 1)[0]
        self.assertIn("PreviewTarget = nullptr;", portrait)
        self.assertIn("PreviewTexture = nullptr;", render)
        self.assertIn("PreviewImage->SetBrush(FSlateBrush());", portrait)
        self.assertIn("PreviewImage->SetBrush(FSlateBrush());", render)
        self.assertIn("Character preview is configured by the game", render)
        bind = code.split("void UMoonfallCharacterCreationWidget::BindPreviewActor(", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::BindPreviewRig(", 1)[0]
        self.assertIn("bDraggingPreview = false;", bind)
        self.assertIn("BoundPreviewActor.Reset();", bind)
        self.assertIn("BindPreviewRig(nullptr, nullptr);", bind)
        self.assertIn("SetPreviewRenderTarget(nullptr);", bind)
        self.assertLess(bind.index("BoundPreviewActor.Reset();"), bind.index("BoundPreviewActor = PreviewActor;"))
        self.assertLess(bind.index("if (!IsValid(PreviewActor))"), bind.index("BoundPreviewActor = PreviewActor;"))
        self.assertLess(bind.index("BindPreviewRig(PreviewActor->GetPreviewPivot()"),
                        bind.index("BoundPreviewActor = PreviewActor;"))
        custom = code.split("void UMoonfallCharacterCreationWidget::BindPreviewRig(", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::RotatePreview(", 1)[0]
        self.assertIn("BoundPreviewActor.Reset();", custom)

        self.assertNotIn("SaveGame", bind)
        self.assertNotIn("SpawnActor", bind)

    def test_race_menu_keeps_scroll_position_and_releases_lost_mouse_capture(self):
        header = (ROOT / "MoonfallCharacterCreationWidget.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        self.assertIn("virtual void NativeOnMouseCaptureLost(", header)
        self.assertIn("bool bRaceListInitialized = false;", header)
        self.assertIn("FName LastRenderedFamily = NAME_None;", header)
        list_fn = code.split("void UMoonfallCharacterCreationWidget::RefreshRaceList()", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::RefreshSelection()", 1)[0]
        self.assertIn("LastRenderedFamily == CurrentFamily", list_fn)
        self.assertIn("RaceList->GetScrollOffset()", list_fn)
        self.assertIn("RaceList->ClearChildren();", list_fn)
        self.assertIn("RaceList->SetScrollOffset(PreviousScrollOffset);", list_fn)
        self.assertIn("LastRenderedFamily = CurrentFamily;", list_fn)
        self.assertIn("bRaceListInitialized = true;", list_fn)
        capture_fn = code.split("UMoonfallCharacterCreationWidget::NativeOnMouseCaptureLost(", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::HandleResetPreview()", 1)[0]
        self.assertIn("bDraggingPreview = false;", capture_fn)
        self.assertIn("Super::NativeOnMouseCaptureLost(CaptureLostEvent);", capture_fn)
        self.assertNotIn("SaveGame", list_fn + capture_fn)

    def test_race_selection_keeps_existing_buttons_for_focus_and_scroll(self):
        header = (ROOT / "MoonfallCharacterCreationWidget.h").read_text(encoding="utf-8")
        code = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        self.assertIn("TMap<FName, TObjectPtr<UTextBlock>> RaceChoiceLabels;", header)
        listing = code.split("void UMoonfallCharacterCreationWidget::RefreshRaceList()", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::RefreshSelection()", 1)[0]
        self.assertIn("if (!bSameFamily || RaceChoiceLabels.Num() != Profiles.Num())", listing)
        self.assertIn("RaceChoiceLabels.Reset();", listing)
        self.assertIn("RaceChoiceLabels.Add(Profile.RaceId, Label);", listing)
        self.assertIn("RaceChoiceLabels.Find(Profile.RaceId)", listing)
        self.assertIn("(*Label)->SetText(", listing)
        self.assertIn("RaceList->GetScrollOffset()", listing)
        self.assertIn("RaceList->SetScrollOffset(PreviousScrollOffset);", listing)
        self.assertLess(listing.index("RaceList->ClearChildren();"),
                        listing.index("RaceChoiceLabels.Add(Profile.RaceId, Label);"))
        self.assertLess(listing.index("RaceChoiceLabels.Add(Profile.RaceId, Label);"),
                        listing.index("RaceChoiceLabels.Find(Profile.RaceId)"))
        self.assertNotIn("SaveGame", listing)
        self.assertNotIn("SpawnActor", listing)

    def test_character_creation_accessible_navigation_and_mouse_preview(self):
        widget = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        for required in (
            "Choice->SetContentPadding(FMargin(12.f, 12.f))",
            "ChoiceFont.Size = 20",
            'TEXT("[SELECTED] ")',
            "Key == EKeys::Gamepad_LeftShoulder",
            "Key == EKeys::Gamepad_RightShoulder",
            "NativeOnMouseWheel(",
            "ZoomPreview(WheelDelta);",
            "Key == EKeys::Gamepad_RightTrigger",
            "Key == EKeys::Gamepad_LeftTrigger",
            "Key == EKeys::R",
            "Key == EKeys::Gamepad_FaceButton_Top",
            "ResetPreviewView(); return FReply::Handled();",
            "RaceList->SetScrollOffset(PreviousScrollOffset)",
            "OnRaceConfirmed.Broadcast(Selection.RaceId)",
        ):
            self.assertIn(required, widget)
        # PageUp/PageDown now select races only; keyboard movement arrows
        # must not navigate this UI or change preview/source artwork.
        self.assertIn("Key == EKeys::PageUp", widget)
        self.assertIn("Key == EKeys::PageDown", widget)
        for arrow in ("Up", "Down", "Left", "Right"):
            self.assertNotIn("Key == EKeys::" + arrow + " ||", widget)
        self.assertNotIn("SetSkeletalMesh(", widget)
        self.assertNotIn("SaveGameToSlot(", widget)


    def test_late_bound_character_preview_requests_selected_race(self):
        widget = (ROOT / "MoonfallCharacterCreationWidget.cpp").read_text(encoding="utf-8")
        bind = widget.split("void UMoonfallCharacterCreationWidget::BindPreviewActor(", 1)[1].split(
            "void UMoonfallCharacterCreationWidget::BindPreviewRig(", 1
        )[0]
        self.assertIn("if (!IsValid(PreviewActor))", bind)
        self.assertIn("BoundPreviewActor = PreviewActor;", bind)
        self.assertIn("if (!Selection.RaceId.IsNone())", bind)
        self.assertIn("OnRacePreviewRequested(Selection.RaceId);", bind)
        self.assertLess(
            bind.index("SetPreviewRenderTarget(PreviewActor->GetPreviewRenderTarget());"),
            bind.index("OnRacePreviewRequested(Selection.RaceId);"),
        )


    def test_starting_sanctuary_has_nonticking_control_and_route_guides(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        arena_h = (ROOT / "MoonfallArena.h").read_text(encoding="utf-8")
        markers = arena.split("const FStarterSign Signs[] = {", 1)[1].split(
            "// Two forgiving practice opponents", 1
        )[0]
        self.assertIn("SanctuaryGuideSigns", arena_h)
        self.assertIn("if (bEnableStartingSanctuary) {", arena)
        for sign in ("SanctuaryWelcome", "SanctuaryGuide", "SanctuaryControls", "SanctuaryPractice", "SanctuaryExit"):
            self.assertIn('TEXT("' + sign + '")', markers)
        self.assertEqual(markers.count("FVector("), 5)
        self.assertIn("RIGHT-CLICK TO TALK", markers)
        self.assertIn("LEFT CLICK: ATTACK", markers)
        self.assertIn("B: INVENTORY", markers)
        self.assertIn("C: CHARACTER", markers)
        self.assertIn("J: ATLAS", markers)
        self.assertIn("ESC: SETTINGS", markers)
        self.assertIn("ALL SIX REGIONS", markers)
        self.assertIn("Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);", arena)
        self.assertIn("Sign->SetGenerateOverlapEvents(false);", arena)
        self.assertIn("SanctuaryGuideSigns.Add(Sign);", arena)
        self.assertNotIn("PrimaryActorTick.bCanEverTick = true;", arena)

    def test_quest_tracker_targets_only_discovered_unbeaten_bosses(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        tracker = hud.split("// World-wide quest tracker,", 1)[1].split(
            "// Compact circular resource HUD", 1
        )[0]
        self.assertIn("int32 NextBossZone = INDEX_NONE;", tracker)
        self.assertIn("int32 NextBossDungeon = INDEX_NONE;", tracker)
        self.assertIn("Zone < 6 && NextBossZone == INDEX_NONE", tracker)
        self.assertIn("Dungeon < 5", tracker)
        self.assertIn("Hero->HasDiscoveredDungeon(Zone, Dungeon)", tracker)
        self.assertIn("!Hero->HasDefeatedDungeonBoss(Zone, Dungeon)", tracker)
        self.assertIn("NextBossZone = Zone;", tracker)
        self.assertIn("NextBossDungeon = Dungeon;", tracker)
        self.assertIn("Next boss: %s, Dungeon %d", tracker)
        self.assertIn("Defeat boss: %s, Dungeon %d", tracker)
        self.assertIn("NextBossZone * 5 + NextBossDungeon + 1", tracker)
        self.assertIn("RegionNames[NextBossZone]", tracker)
        self.assertIn("NextBossZone != INDEX_NONE", tracker)
        self.assertIn("Hero->GetNextUnchartedDungeonZone()", tracker)
        self.assertNotIn("TActorIterator", tracker)
        self.assertNotIn("GetAllActorsOfClass", tracker)

    def test_global_world_quest_tracker_shows_real_dungeon_progress(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        tracker = hud.split("// World-wide quest tracker,", 1)[1].split(
            "// Compact circular resource HUD", 1
        )[0]
        self.assertIn("Hero->GetTotalDiscoveredDungeons()", tracker)
        self.assertIn("Hero->GetTotalDefeatedDungeonBosses()", tracker)
        self.assertIn("Hero->GetClearedDungeonZoneCount()", tracker)
        self.assertIn("Hero->GetNextUnchartedDungeonZone()", tracker)
        self.assertIn("bSanctuaryObjective", tracker)
        self.assertIn("bCanShowQuestTracker", tracker)
        self.assertIn("HudViewport.Height >= 520.f", tracker)
        self.assertIn("WORLD QUEST TRACKER", tracker)
        self.assertIn("All 30 dungeon bosses defeated", tracker)
        self.assertIn("FOUND %d/30  |  BOSSES %d/30  |  REGIONS %d/6", tracker)
        self.assertIn("static_cast<float>(Discovered) / 30.f", tracker)
        self.assertIn("static_cast<float>(Cleared) / 30.f", tracker)
        self.assertIn("J: atlas", tracker)
        self.assertNotIn("GetAllActorsOfClass", tracker)
        self.assertNotIn("TActorIterator", tracker)
        self.assertNotIn("OpenLevel", tracker)

    def test_sanctuary_hud_objectives_and_global_damage_culling(self):
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        hero_h = (ROOT / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
        helper = self.hero_cpp.split("bool AMoonfallHeroPawn::IsNearStartingSanctuary() const {", 1)[1].split(
            "void AMoonfallHeroPawn::TryPlaceNewCharacterAtSanctuary()", 1
        )[0]
        self.assertIn("bool IsNearStartingSanctuary() const;", hero_h)
        self.assertIn("void CacheStartingSanctuaryAnchor();", hero_h)
        self.assertIn("FVector StartingSanctuaryAnchor = FVector::ZeroVector;", hero_h)
        cache = self.hero_cpp.split("void AMoonfallHeroPawn::CacheStartingSanctuaryAnchor() {", 1)[1].split(
            "bool AMoonfallHeroPawn::IsNearStartingSanctuary()", 1
        )[0]
        self.assertIn("Arena->GetStartingSanctuaryLocation()", cache)
        self.assertIn("bHasStartingSanctuaryAnchor = true;", cache)
        begin = self.hero_cpp.split("void AMoonfallHeroPawn::BeginPlay() {", 1)[1].split(
            "void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1
        )[0]
        self.assertIn("CacheStartingSanctuaryAnchor();", begin)
        self.assertIn("&AMoonfallHeroPawn::CacheStartingSanctuaryAnchor", begin)

        self.assertIn("!bHasStartingSanctuaryAnchor", helper)
        self.assertNotIn("bStartingSanctuaryPlaced", helper)
        self.assertIn("FVector::DistSquared2D(", helper)
        self.assertIn("FMath::Square(1450.f)", helper)
        guide = hud.split("// World-wide quest tracker,", 1)[1].split(
            "// Compact circular resource HUD", 1
        )[0]
        self.assertIn("Hero->IsNearStartingSanctuary()", guide)
        self.assertIn('Hero->HasDiscoveredShrine(FName(TEXT("sanctuary_firstlight")))', guide)
        self.assertIn('Hero->GetResidentQuestState(FName(TEXT("CrossroadsGuide")))', guide)
        self.assertIn("FIRST STEPS", guide)
        self.assertIn("constexpr int32 GuideSalvageCost = 10;", guide)
        self.assertIn("Hero->Salvage >= GuideSalvageCost", guide)
        self.assertIn("Find gear; salvage it in B", guide)
        self.assertIn("Return to the Guide with 10 salvage", guide)
        self.assertIn("Practice north, then take the south gate", guide)
        self.assertNotIn("Train to the north; then turn in", guide)

        self.assertIn("HudViewport.Width >= 760.f", guide)
        self.assertIn("HudViewport.Height >= 520.f", guide)
        draw_damage = hud.split("int32 VisibleDamageNumbers = 0;", 1)[1]
        self.assertIn("VisibleDamageNumbers < 32", draw_damage)
        # Distance culling happens in the shared enemy pass, before any
        # nearby damage candidates are rendered. This saves a second world scan.
        scan = hud.split("TArray<const AMoonfallEnemy*, TInlineAllocator<64>> NearbyDamageEnemies;", 1)[1].split(
            "if (Boss && BossDistanceSq", 1
        )[0]
        self.assertIn("bHeroLocationValid && It", scan)
        self.assertIn("DistSq > FMath::Square(6000.f)", scan)
        self.assertLess(scan.index("DistSq > FMath::Square(6000.f)"), scan.index("NearbyDamageEnemies.Add(E)"))
        self.assertIn("DistSq >= FMath::Square(3000.f)", scan)
        self.assertLess(scan.index("NearbyDamageEnemies.Add(E)"), scan.index("!FMath::IsFinite(E->Health)"))
        self.assertNotIn("DistSq <= FMath::Square(6000.f)", scan)
        self.assertIn("for (const AMoonfallEnemy* Enemy : NearbyDamageEnemies)", draw_damage)
        self.assertNotIn("GetAllActorsOfClass", guide)

    def test_sanctuary_training_rewards_and_level_scaling_are_isolated(self):
        enemy = self.enemy_cpp
        begin = enemy.split("void AMoonfallEnemy::BeginPlay() {", 1)[1].split(
            "void AMoonfallEnemy::CancelDivineSignature()", 1
        )[0]
        self.assertIn('const bool bSanctuaryPracticeAtSpawn = ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));', begin)
        self.assertIn("SpawnBalanceLevel = bSanctuaryPracticeAtSpawn ? 1", begin)
        self.assertIn("(bBoss || bSanctuaryPracticeAtSpawn) ? 1.f", begin)
        self.assertIn("Health = FMath::Clamp(BaseHealth", begin)
        defeated = enemy.split("Hero->RegisterFinisherKill(", 1)[1].split(
            "// Visible until the queued finisher", 1
        )[0]
        self.assertIn('const bool bSanctuaryPracticeReward = ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));', defeated)
        self.assertIn("Hero->AwardExperience(5);", defeated)
        self.assertIn("} else {", defeated)
        self.assertIn("Hero->SpawnGroundEquipmentDrop(bElite, bBoss, GetActorLocation());", defeated)
        self.assertLess(defeated.index("if (bSanctuaryPracticeReward)"),
                        defeated.index("Hero->SpawnGroundEquipmentDrop("))

    def test_sanctuary_training_sentries_are_low_threat_and_range_gated(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        enemy = self.enemy_cpp
        section = arena.split("// Two forgiving practice opponents", 1)[1].split(
            "for (const FStarterSign& Entry : Signs)", 1
        )[0]
        self.assertIn("PracticeIndex < 2", section)
        self.assertIn("FVector(-790.f, 4380.f, 60.f)", section)
        self.assertIn("FVector(790.f, 4380.f, 60.f)", section)
        self.assertIn("PracticeEnemy->bBoss = false;", section)
        self.assertIn("PracticeEnemy->bElite = false;", section)
        self.assertIn("PracticeEnemy->Health = 35.f;", section)
        self.assertIn("PracticeEnemy->AttackDamage = 2.f;", section)
        self.assertIn("PracticeEnemy->ChaseSpeed = 0.f;", section)
        self.assertIn('FName(TEXT("MoonfallSanctuaryPractice"))', section)
        self.assertIn("AdjustIfPossibleButDontSpawnIfColliding", section)
        self.assertLess(section.index("PracticeEnemy->AttackDamage = 2.f;"),
                        section.index("PracticeEnemy->FinishSpawning(PracticeTransform);"))
        self.assertIn('static const FName PracticeSimulationTag(TEXT("MoonfallSanctuaryPractice"));', enemy)
        self.assertIn('const bool bSanctuaryPractice = ActorHasTag(PracticeSimulationTag);', enemy)
        self.assertIn("if (bSanctuaryPractice && Distance > 450.f)", enemy)
        self.assertIn("if (!bSanctuaryPractice && !StrafeStep.IsNearlyZero())", enemy)

    def test_sanctuary_placements_follow_rotated_authored_arena(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        self.assertIn(
            "GetActorTransform().TransformPosition(FVector(0.f, 3500.f, 120.f))", arena
        )
        self.assertIn(
            "GetActorTransform().TransformPosition(Placement.Offset)", arena
        )
        self.assertIn(
            'FCString::Strcmp(Placement.Id, TEXT("sanctuary_firstlight")) == 0',
            arena,
        )
        self.assertIn("GetActorLocation() + Placement.Offset;", arena)
        self.assertIn(
            "GetActorTransform().TransformPosition(FVector(260.f, 3320.f, 60.f))",
            arena,
        )
        self.assertIn(
            "GetActorLocation() + FVector(-350.f, 650.f, 60.f)", arena
        )
        self.assertIn(
            "GetActorTransform().TransformPosition(StarterPracticeOffsets[PracticeIndex])",
            arena,
        )
        self.assertIn("Sign->SetRelativeLocation(Entry.Position)", arena)

    def test_world_signs_set_position_before_registering(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        zones = arena.split('FName(*FString::Printf(TEXT("DungeonZoneSign_%d"), Zone + 1))', 1)[1].split(
            'DungeonZoneSigns.Add(Sign);', 1)[0]
        guide = arena.split('for (const FStarterSign& Entry : Signs)', 1)[1].split(
            'if (!GetWorld()) return;', 1)[0]
        camp = arena.split('TEXT("RegionalWaystationSign_%d")', 1)[1].split(
            'RegionalWaystationSigns.Add(Sign);', 1)[0]
        road = arena.split('TEXT("RegionalRoadGuideSign_%d")', 1)[1].split(
            'RegionalWaystationSigns.Add(RoadGuide);', 1)[0]
        self.assertIn('Sign->SetRelativeLocation(FVector(ZoneCenterX, -2500.f, 120.f));', zones)
        self.assertIn('Sign->SetRelativeLocation(Entry.Position);', guide)
        self.assertIn('Sign->SetRelativeLocation(FVector(ZoneCenterX, -1590.f, 155.f));', camp)
        self.assertIn('RoadGuide->SetRelativeLocation(FVector(ZoneCenterX, -2150.f, 170.f));', road)
        for section, component in ((zones, 'Sign'), (guide, 'Sign'), (camp, 'Sign'), (road, 'RoadGuide')):
            register = component + '->RegisterComponent();'
            self.assertEqual(section.count(register), 1)
            for setup in ('SetRelativeLocation(', 'SetTextRenderColor(', 'SetCollisionEnabled(', 'SetCanEverAffectNavigation(false)'):
                self.assertLess(section.index(component + '->' + setup),
                                section.index(register))

    def test_arena_blocks_reuse_loaded_mesh_and_register_once(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        block = arena.split("void AMoonfallArena::CreateBlock(", 1)[1].split(
            "FVector AMoonfallArena::GetStartingSanctuaryLocation()", 1
        )[0]
        self.assertIn("DungeonRoad->GetStaticMesh()", block)
        self.assertIn("if (!Cube)", block)
        self.assertIn("Block->SetStaticMesh(Cube);", block)
        self.assertIn("Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);", block)
        self.assertIn("Block->SetCollisionResponseToAllChannels(ECR_Block);", block)
        self.assertEqual(block.count("Block->RegisterComponent();"), 1)
        self.assertLess(block.index("Block->SetStaticMesh(Cube);"),
                        block.index("Block->RegisterComponent();"))
        self.assertLess(block.index("Block->SetRelativeScale3D(Scale);"),
                        block.index("Block->RegisterComponent();"))
        self.assertLess(block.index("Block->SetCollisionEnabled("),
                        block.index("Block->RegisterComponent();"))
        self.assertNotIn("LoadObject<UStaticMesh>", block)

    def test_starting_sanctuary_is_continuous_and_new_save_only(self):
        arena = (ROOT / "MoonfallArena.cpp").read_text(encoding="utf-8")
        arena_h = (ROOT / "MoonfallArena.h").read_text(encoding="utf-8")
        begin = self.hero_cpp.split("void AMoonfallHeroPawn::BeginPlay() {", 1)[1].split(
            "void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1
        )[0]
        self.assertIn("bool bEnableStartingSanctuary = true;", arena_h)
        self.assertIn("GetStartingSanctuaryLocation() const", arena_h)
        self.assertIn("FVector(0.f, 3500.f, 120.f)", arena)
        # Every walkable floor connects: old arena ends at Y=1500, bridge
        # spans Y=1350..2350, Sanctuary begins at Y=2350.
        self.assertIn("CreateBlock(FVector(0,1850,-20),FVector(5,10,0.4f));", arena)
        self.assertIn("CreateBlock(FVector(0,3500,-60),FVector(24,23,1));", arena)
        self.assertIn("CreateBlock(FVector(-850,1500,200),FVector(13,1,5));", arena)
        self.assertIn("CreateBlock(FVector(850,1500,200),FVector(13,1,5));", arena)
        # Enabled: split gate to sanctuary. Disabled: restore the original
        # full north wall so no player can walk into unloaded terrain.
        enabled = arena.split("if (bEnableStartingSanctuary) {", 1)[1].split(
            "} else {", 1
        )[0]
        self.assertIn("CreateBlock(FVector(-850,1500,200),FVector(13,1,5));", enabled)
        self.assertIn("CreateBlock(FVector(850,1500,200),FVector(13,1,5));", enabled)
        self.assertNotIn("CreateBlock(FVector(0,1500,200),FVector(30,1,5));", enabled)
        self.assertIn(
            "} else {\n  // Avoid an exit into empty world space when the sanctuary is disabled.\n"
            "  CreateBlock(FVector(0,1500,200),FVector(30,1,5));",
            arena,
        )
        self.assertIn('TEXT("sanctuary_firstlight")', arena)
        self.assertIn('TEXT("CrossroadsGuide")', arena)
        self.assertIn("const bool bLoadedWorldProgress = LoadWorldProgress();", begin)
        self.assertIn("!UGameplayStatics::DoesSaveGameExist(MoonfallWorldSlot(), 0)", begin)
        self.assertIn("!bPersistentSaveWritesBlocked", begin)
        self.assertIn("TryPlaceNewCharacterAtSanctuary();", begin)
        self.assertIn("SetTimerForNextTick(", begin)
        self.assertIn("&AMoonfallHeroPawn::TryPlaceNewCharacterAtSanctuary", begin)
        helper = self.hero_cpp.split(
            "void AMoonfallHeroPawn::TryPlaceNewCharacterAtSanctuary() {", 1
        )[1].split("void AMoonfallHeroPawn::BeginPlay()", 1)[0]
        self.assertIn("bStartingSanctuaryPlaced", self.hero_h)
        self.assertIn("if (bStartingSanctuaryPlaced", helper)
        self.assertIn("UGameplayStatics::DoesSaveGameExist(MoonfallWorldSlot(), 0)", helper)
        self.assertIn("bPersistentSaveWritesBlocked", helper)
        self.assertIn("Arena->bEnableStartingSanctuary", helper)
        self.assertIn("Arena->GetStartingSanctuaryLocation()", helper)
        self.assertIn("TeleportTo(Start, GetActorRotation(), false, false)", helper)
        self.assertIn("RespawnCheckpointLocation = GetActorLocation();", helper)
        self.assertIn("bStartingSanctuaryPlaced = true;", helper)
        self.assertLess(begin.index("LoadWorldProgress();"),
                        begin.index("TryPlaceNewCharacterAtSanctuary();"))
        self.assertNotIn("UGameplayStatics::OpenLevel", arena)
        self.assertNotIn("UGameplayStatics::OpenLevel", begin)


    def test_packaged_unreal_executable_requires_win64_pe_header(self):
        script = (ROOT.parents[1] / "Build" / "Build-Windows.ps1").read_text(encoding="utf-8")
        validation = (ROOT.parents[1] / "Build" / "Assert-Win64Executable.ps1").read_text(encoding="utf-8")
        for expected in (
            "[IO.File]::OpenRead", "$stream.Length -lt 128",
            "$reader.ReadUInt16() -ne 0x5A4D", "$stream.Position = 0x3C",
            "$peOffset -lt 0x40", "$peOffset -gt $stream.Length - 26",
            "$reader.ReadUInt32() -ne 0x00004550", "$reader.ReadUInt16() -ne 0x8664",
            "$stream.Position = $peOffset + 24", "$reader.ReadUInt16() -ne 0x20B",
            "$reader.Dispose()", "$stream.Dispose()",
        ):
            self.assertIn(expected, validation)
        start = script.index("Assert-Win64Executable.ps1")
        self.assertIn("-Executable $game.FullName", script[start:])
        self.assertLess(script.index("Find-PackagedGame.ps1"), start)
        self.assertLess(start, script.index("Building self-contained Windows launcher"))


    def test_build_center_streams_incremental_logs_without_unbounded_poll_reads(self):
        center = (ROOT.parents[1] / "Build" / "Build-Center.ps1").read_text(encoding="utf-8")
        poll = center.split("$timer.Add_Tick({", 1)[1].split("$form.Add_FormClosing({", 1)[0]
        self.assertIn("$stream.Position = $offset", poll)
        self.assertIn("$buffer = [byte[]]::new(65536)", poll)
        self.assertIn("$bytesRead = $stream.Read($buffer, 0, $buffer.Length)", poll)
        self.assertIn("$decoder.GetChars($buffer, 0, $bytesRead", poll)
        self.assertIn("[IO.FileShare]::ReadWrite", poll)
        self.assertIn("if ($stream.Length -lt $offset)", poll)
        self.assertIn("$decoder.Reset()", poll)
        self.assertIn("if ($logs.TextLength -gt 240000)", poll)
        self.assertIn("if ($outPending -or $errPending) { return }", poll)
        self.assertLess(poll.index("if ($outPending -or $errPending) { return }"),
                        poll.index("$timer.Stop()"))
        self.assertNotIn("[IO.File]::ReadAllText($path)", poll)
        self.assertIn("$script:outDecoder.Reset()", center)
        self.assertIn("$script:errDecoder.Reset()", center)
        self.assertIn("$script:seenOut = [long]0", center)
        self.assertIn("$script:seenErr = [long]0", center)


    def test_trusted_unreal_compile_workflow_proves_both_native_targets(self):
        workflow = (ROOT.parents[2] / ".github" / "workflows" /
                    "unreal-compile-windows.yml").read_text(encoding="utf-8")
        build = (ROOT.parents[1] / "Build" /
                 "Build-Windows.ps1").read_text(encoding="utf-8")
        self.assertIn("on:\n  workflow_dispatch:", workflow)
        self.assertIn("runs-on: [self-hosted, Windows, X64, unreal-5-4]", workflow)
        self.assertIn("persist-credentials: false", workflow)
        self.assertIn("Compile Unreal Editor and Game Win64 Development targets", workflow)
        self.assertIn("Build-Windows.ps1 -UnrealRoot $env:UE54_ROOT -CompileOnly", workflow)
        self.assertIn('& $build MoonfallUnrealEditor Win64 Development', build)
        self.assertIn('& $build MoonfallUnreal Win64 Development', build)
        self.assertIn('if ($LASTEXITCODE -ne 0)', build)
        self.assertIn("NativeCompile-Evidence.txt", workflow)
        self.assertIn('Native compile evidence directory already exists', workflow)
        self.assertLess(workflow.index('Native compile checkout does not match requested revision'), workflow.index('Compile Unreal Editor and Game Win64 Development targets'))
        self.assertLess(workflow.index('Native compile checkout changed during build'), workflow.index('Set-Content -LiteralPath $evidence'))
        self.assertEqual(workflow.count('$actual -cne $env:GITHUB_SHA'), 2)
        self.assertIn('Actual checked-out commit: $actual', workflow)
        self.assertIn('Run: $env:GITHUB_RUN_ID', workflow)
        self.assertIn('Attempt: $env:GITHUB_RUN_ATTEMPT', workflow)
        self.assertIn('Commit: $env:GITHUB_SHA', workflow)
        self.assertIn('Runner: $env:RUNNER_NAME', workflow)
        self.assertIn('Targets: MoonfallUnrealEditor Win64 Development; MoonfallUnreal Win64 Development', workflow)
        self.assertIn('Scope: compile only; packaging, game launch and gameplay NOT tested', workflow)
        self.assertIn('name: MoonfallUnreal-Native-Compile-Evidence', workflow)
        self.assertIn('if-no-files-found: error', workflow)
        self.assertLess(workflow.index("if ($LASTEXITCODE -ne 0) { throw"),
                        workflow.index("Set-Content -LiteralPath $evidence"))
        self.assertLess(workflow.index("Set-Content -LiteralPath $evidence"),
                        workflow.index("Preserve native Editor and Game compile proof"))
        # Compiler success evidence must survive a later runtime test failure.
        self.assertLess(workflow.index("Preserve native Editor and Game compile proof"),
                        workflow.index("Execute actual UE Editor Gothic Raven ferry component test"))
        self.assertIn('MoonfallUnrealCompile-$env:GITHUB_RUN_ID-$env:GITHUB_RUN_ATTEMPT', workflow)
        self.assertIn('MoonfallUnrealCompile-${{ github.run_id }}-${{ github.run_attempt }}/NativeCompile-Evidence.txt', workflow)
        self.assertIn('MoonfallUnrealCompile-${{ github.run_id }}-${{ github.run_attempt }}/EditorBuild-Transcript.txt', workflow)


    def test_windows_installer_requires_real_nonempty_cooked_content_archives(self):
        build = (ROOT.parents[1] / "Build" / "Build-Windows.ps1").read_text(encoding="utf-8")
        validator = (ROOT.parents[1] / "Build" / "Assert-CookedContent.ps1").read_text(encoding="utf-8")
        for expected in (
            "MoonfallUnreal/Content/Paks",
            "Test-Path -LiteralPath $pakDirectory -PathType Container",
            "Get-ChildItem -LiteralPath $pakDirectory -Recurse -File -Filter '*.pak'",
            "Get-ChildItem -LiteralPath $pakDirectory -Recurse -File -Filter '*.utoc'",
            "[IO.Path]::ChangeExtension($indexFile.FullName, '.ucas')",
            "Where-Object { $_.Length -gt 0 }",
            "if ($pakFiles.Count -eq 0 -and -not $hasIoStorePair)",
        ):
            self.assertIn(expected, validator)
        self.assertIn("Assert-CookedContent.ps1", build)
        self.assertLess(build.index("Assert-CookedContent.ps1"),
                        build.index("Write-Host 'Building NSIS Windows installer...'"))
        self.assertNotIn("Get-ChildItem (Join-Path $gameRoot 'MoonfallUnreal') -Recurse -File", build)


    def test_dungeon_bonus_elite_leader_uses_existing_spawn_slot_and_swept_strafe(self):
        dungeon = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        spawn = dungeon.split("bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", 1)[1].split(
            "int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel", 1)[0]
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        self.assertIn("Enemy->bElite = Group > 0 && Member == GroupSize - 1;", spawn)
        self.assertIn('else if (CombatRole==MoonfallPackTactics::CombatRole::PackLeader)', spawn)
        self.assertIn('RoleForEncounterSlot(Member,Enemy->bElite)', spawn)
        self.assertIn('Enemy->Tags.AddUnique(FName(TEXT("DungeonPackLeader")));', spawn)
        self.assertLess(spawn.index('Tags.AddUnique(FName(TEXT("DungeonPackLeader")))'),
                        spawn.index("Enemy->FinishSpawning(SpawnTransform);"))
        self.assertIn('ActorHasTag(FName(TEXT("MoonfallDungeonBonus")))', tick)
        self.assertIn('ActorHasTag(FName(TEXT("DungeonPackLeader")))', tick)
        self.assertIn("const bool bDungeonPackLeader = bElite", tick)
        self.assertIn('const bool bOrdinaryRanged=bRangedCombatRole&&!bBoss&&!bElite&&!bSanctuaryPractice\n       &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));', tick)
        self.assertIn("const float StrafeSpeed = bOrdinaryRanged\n       ? MoonfallPackTactics::RangedStrafeSpeed(bCasterCombatRole,Distance)\n       : (bRangedCombatRole ? 45.f : (bBoss ? 95.f : (bDungeonPackLeader ? 100.f : 70.f)));", tick)
        self.assertIn("const float StrafeSign = bOrdinaryRanged\n       ? MoonfallPackTactics::RangedStrafeSign(GetUniqueID(),AttackSequence)\n       : ((AttackSequence % 2 == 0) ? -1.f : 1.f);", tick)
        self.assertIn("AddActorWorldOffset(StrafeStep, true, &StrafeHit);", tick)
        self.assertIn("if (!bSanctuaryPractice && !StrafeStep.IsNearlyZero())", tick)
        self.assertIn("if (!bAllSpawned || GroupActors.Num() != GroupSize)", spawn)
        self.assertIn("SpawnedBonusGroupsMask |= GroupBit;", spawn)
        self.assertLess(spawn.index("if (!bAllSpawned || GroupActors.Num() != GroupSize)"),
                        spawn.index("SpawnedBonusGroupsMask |= GroupBit;"))


    def test_damage_feedback_measures_only_current_impact(self):
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split("void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertLess(damage.index("OnGuardImpact("), damage.index("const float PreviousHealth = Health;"))
        self.assertIn("const float PreviousHealth = Health;\n Health = FMath::Max(0.f, Health - DamageAfterGuard);", damage)
        self.assertLess(damage.index("const float PreviousHealth = Health;"), damage.index("const float DamageTaken = PreviousHealth - Health;"))

    def test_directional_damage_scopes_callback_context(self):
        hit = self.hero_cpp.split("bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom(", 1)[1].split("void AMoonfallHeroPawn::ApplyMoonfallDamage(", 1)[0]
        for guard in ("SourceLocation.ContainsNaN()", "TGuardValue<bool> ParryResultGuard(bLastIncomingHitParried, false)", "TGuardValue<FVector> SourceGuard(IncomingDamageSource, SourceLocation)", "TGuardValue<bool> HasSourceGuard(bHasIncomingDamageSource, true)"):
            self.assertLess(hit.index(guard), hit.index("ApplyMoonfallDamage(Amount)"))
        self.assertIn("return bLastIncomingHitParried;", hit)

    def test_world_zoom_rejects_npc_focus_and_scroll_is_bounded(self):
        for method in ("ZoomCameraIn", "ZoomCameraOut"):
            with self.subTest(method=method):
                body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method + "()", 1)[1].split("\nvoid AMoonfallHeroPawn::", 1)[0]
                world_guard = "if (!FMath::IsFinite(Health) || IsActorBeingDestroyed() || bResidentContextOpen || FocusedResident.IsValid()) return;"
                self.assertLess(body.index(world_guard), body.index("CameraDistance ="))
                self.assertLess(body.index("if (bAtlasOpen)"), body.index(world_guard))
                if method == "ZoomCameraOut":
                    self.assertLess(body.index("InventoryViewStart = FMath::Clamp(InventoryViewStart, 0, MaxStart)"), body.index("InventoryViewStart + 1"))

    def test_camera_axes_reject_stale_focus_and_invalid_hero(self):
        for method, axis in (("Turn", "Yaw"), ("LookUp", "Pitch")):
            with self.subTest(method=method):
                body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method + "(float Value)", 1)[1].split("\nvoid AMoonfallHeroPawn::", 1)[0]
                for guard in ("!FMath::IsFinite(Health)", "FocusedResident.IsValid()", "IsActorBeingDestroyed()", "FMath::IsFinite(Value)"):
                    self.assertLess(body.index(guard), body.index("AddController" + axis + "Input(Value)"))

    def test_movement_input_rejects_save_transitions_and_jump_subpanels(self):
        for method, action in (("TryJump", "Jump();"), ("MoveForward", "AddMovementInput("),
                               ("MoveRight", "AddMovementInput("), ("Turn", "AddControllerYawInput("),
                               ("LookUp", "AddControllerPitchInput(")):
            body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method + "(", 1)[1].split(
                "\nvoid AMoonfallHeroPawn::", 1)[0]
            for guard in ("!GetWorld()", "bWorldProgressLoadInProgress", "bWorldProgressSaveInProgress",
                          "bCharacterStatsOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                          "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen"):
                self.assertLess(body.index(guard), body.index(action), method)
            if method == "TryJump":
                self.assertLess(body.index("bCharacterProfessionsPageOpen"), body.index("ChooseResidentContextAction("))

    def test_movement_axes_validate_health_actor_and_rotation(self):
        for method, next_method in (("MoveForward", "MoveRight"), ("MoveRight", "Turn")):
            with self.subTest(method=method):
                body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method + "(float Value)", 1)[1].split("void AMoonfallHeroPawn::" + next_method + "(", 1)[0]
                for guard in ("!FMath::IsFinite(Health)", "IsActorBeingDestroyed()", "Yaw.ContainsNaN()", "!FMath::IsFinite(Value)"):
                    self.assertLess(body.index(guard), body.index("AddMovementInput("))

    def test_movement_and_guard_reject_stale_npc_focus_and_invalid_actor(self):
        for method, next_method, mutation in (
            ("TryJump()", "MoveForward(", "Jump();"),
            ("BeginSprint()", "EndSprint()", "bSprintHeld = true;"),
            ("BeginGuard()", "EndGuard()", "bGuarding = true;"),
        ):
            with self.subTest(method=method):
                body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method, 1)[1].split("void AMoonfallHeroPawn::" + next_method, 1)[0]
                for guard in ("FocusedResident.IsValid()", "IsActorBeingDestroyed()", "!FMath::IsFinite(Health)"):
                    self.assertLess(body.index(guard), body.index(mutation))

    def test_xp_award_validates_ledger_and_resources(self):
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardExperience(", 1)[1].split("int32 AMoonfallHeroPawn::RollEquipmentCode(", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "!FMath::IsFinite(MaxHealth)", "!FMath::IsFinite(Mana)", "!FMath::IsFinite(MaxMana)", "Level < 1", "Experience < 0", "Experience > 1000000", "ExperienceToNextLevel != 100 + (Level - 1) * 55"):
            self.assertLess(award.index(guard), award.index("Experience = FMath::Min("))

    def test_shrine_loot_ferry_art_stays_separate_from_gameplay(self):
        shrine = (ROOT / "MoonfallCheckpointShrine.cpp").read_text(encoding="utf-8")
        loot = (ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8")
        ferry = (ROOT / "MoonfallNorthGothicFerryActor.cpp").read_text(encoding="utf-8")
        crown = shrine.split("ShrineCrownArt = CreateDefaultSubobject", 1)[1].split("ShrineBase->SetRelativeScale3D", 1)[0]
        for token in ("ECollisionEnabled::NoCollision", "SetGenerateOverlapEvents(false)",
                      "SetCastShadow(false)", "SetCanEverAffectNavigation(false)", "I<8;++I"):
            self.assertIn(token, crown)
        self.assertEqual(crown.count("ShrineCrownArt->AddInstance("), 2)
        self.assertIn("PickupDetailA->SetRelativeScale3D(FVector(0.52f,0.11f,0.08f))", loot)
        self.assertIn("PickupDetailA->SetRelativeRotation(FRotator(0.f,0.f,-24.f))", loot)
        self.assertIn("PickupDetailB->SetRelativeRotation(FRotator(0.f,0.f,30.f))", loot)
        tracery = ferry.split("// Original raven-wing tracery", 1)[1].split("// Main mast", 1)[0]
        self.assertIn("Side*330.f", tracery)
        self.assertIn("I<5;++I", tracery)
        self.assertNotIn("CrimsonSails", tracery)
        self.assertNotIn("PassengerDeck", tracery)

    def test_enemy_heraldry_is_native_visual_only_and_preserves_authored_heroes(self):
        enemy = (ROOT / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        art = enemy.split("// Native regional bosses and elites receive", 1)[1].split("// Scale only at spawn", 1)[0]
        for token in ("GetClass()==AMoonfallEnemy::StaticClass()", "DivineBossId.IsNone()", "MoonfallDungeonBoss",
                      "MoonfallSanctuaryPractice", "/Engine/BasicShapes/Sphere.Sphere",
                      "Crest->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "Crest->SetCollisionResponseToAllChannels(ECR_Ignore)",
                      "Crest->SetGenerateOverlapEvents(false)", "Crest->SetCastShadow(false)",
                      "Crest->SetCanEverAffectNavigation(false)", "FMath::Clamp(DungeonBossRank,1,5)",
                      "Crest->SetCullDistances(4500,6500)"):
            self.assertIn(token, art)
        self.assertIn("RaceId>=0 && RaceId<MoonfallRaces::Count", art)
        self.assertIn("RaceOrnaments[MoonfallRaces::Count]", art)
        self.assertIn("RaceOrnaments[RaceId]", art)
        for name in ("Human:", "High Elf:", "Wood Elf:", "Dwarf:", "Halfling:",
                     "Orc:", "Goblin:", "Troll:", "Entkin:", "Shadowborn:",
                     "Moonborn:", "Draconid:"):
            self.assertIn(name, art)
        self.assertNotIn("Body->SetStaticMesh", art)
        self.assertNotIn("Health =", art)
        self.assertNotIn("SetTimer", art)

    def test_talent_menu_guards_load_and_clears_confirmation_before_callbacks(self):
        toggle = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleTalentWeb()", 1)[1].split("\n}", 1)[0]
        for guard in ("!GetWorld()", "IsActorBeingDestroyed()", "bWorldProgressLoadInProgress"):
            self.assertLess(toggle.index(guard), toggle.index("bTalentWebOpen=true;"))
        self.assertIn("(bInventoryOpen && (!bCharacterStatsOpen || bSpellBookOpen))", toggle)
        self.assertLess(toggle.index("if (bInventoryOpen) { ToggleInventory(); if (bInventoryOpen) return; }"), toggle.index("bTalentWebOpen=true;"))
        spend = self.hero_cpp.split("void AMoonfallHeroPawn::TalentSpendSelected()", 1)[1].split("\n}", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "bWorldProgressLoadInProgress",
                      "bPersistentSaveWritesBlocked"):
            for action in ("RespecTalentPoints();", "SpendTalentPoint(TalentWebSelected);"):
                self.assertLess(spend.index(guard), spend.index(action))
        self.assertLess(spend.index("if (bTalentRespecArmed)"), spend.index("bTalentRespecArmed=false;"))
        self.assertLess(spend.index("bTalentRespecArmed=false;"), spend.index("RespecTalentPoints();"))
        self.assertIn("RespecTalentPoints();\n  return;", spend)
        request = self.hero_cpp.split("void AMoonfallHeroPawn::TalentConfirmRespec()", 1)[1].split("\n}", 1)[0]
        self.assertIn("bTalentRespecArmed=!bTalentRespecArmed;", request)
        self.assertNotIn("RespecTalentPoints();", request)
        self.assertNotIn("TalentRespecArmUntil", self.hero_cpp)

    def test_dungeon_deferred_creation_guards_teardown_and_invalid_transform(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text(encoding="utf-8")
        batch = mode.split("void AMoonfallUnrealGameMode::SpawnDungeonBatch()", 1)[1]
        self.assertLess(batch.index("IsActorBeingDestroyed()"), batch.index("SpawnActorDeferred"))
        self.assertLess(batch.index("DungeonTransform.ContainsNaN()"), batch.index("SpawnActorDeferred"))
        deferred = batch.split("SpawnActorDeferred<AMoonfallDungeonLayout>", 1)[1]
        guard = deferred.index("if (bDungeonStartupStopped || !GetWorld() || IsActorBeingDestroyed())")
        self.assertLess(guard, deferred.index("Layout->ZoneIndex = Zone;"))
        self.assertLess(deferred.index("Layout->Destroy();", guard), deferred.index("Layout->FinishSpawning("))

    def test_equipment_mutations_reject_load_and_talent_transactions(self):
        for name in ("EquipInventoryItemWithPreviousTier", "SalvageInventoryItem",
                     "UpgradeInventoryItem", "ReforgeInventoryItemAffix",
                     "AscendInventoryItemRarity", "ForgeInventoryItemLevels",
                     "EquipBestInventoryUpgrades"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            entry = body.split("{", 1)[1]
            if entry.lstrip().startswith("if(!HasAlignedInventoryInstances())return false;"):
                entry = entry.split(";", 1)[1]
            entry = entry.split(";", 1)[0]
            for guard in ("!GetWorld()", "IsActorBeingDestroyed()", "bWorldProgressLoadInProgress",
                          "bTalentAllocationInProgress", "bPersistentSaveWritesBlocked"):
                self.assertIn(guard, entry, name)
        equip = self.hero_cpp.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        self.assertLess(equip.rindex("RefreshEquipmentTier();"),
                        equip.index("ReadyRightHandWeapon();"))
        self.assertIn("int32 DefeatedEquipmentSelection[24] = {};", self.hero_h)
        extra = equip.split("if (SlotIndex >= MoonfallEquipmentLayout::LegacySlotCount)", 1)[1].split("int32* EquippedTier", 1)[0]
        self.assertIn("ExtraEquippedCodes[SlotIndex-MoonfallEquipmentLayout::LegacySlotCount]", extra)
        self.assertIn("if (ExtraCode == Code) {", extra)
        self.assertIn("WornRuneInstanceIds[SlotIndex]==GetBagItemInstanceId(InventoryIndex)", extra)
        self.assertIn("BindWornRuneInstance(SlotIndex,InventoryIndex);", extra)
        self.assertIn("DefeatedEquipmentSelection[SlotIndex] = Code;", extra)
        self.assertIn("ExtraCode = Code;", extra)
        self.assertNotIn("MaxHealth", extra)
        self.assertLess(equip.index("MoonfallEquipmentLayout::CanOperateFull("), equip.index("ExtraCode = Code;"))
        refresh = self.hero_cpp.split("void AMoonfallHeroPawn::RefreshEquipmentTier()", 1)[1].split("\n}", 1)[0]
        self.assertIn("Slot<MoonfallEquipmentLayout::ActiveSlotCount", refresh)
        self.assertIn("FMath::Max(EquipmentTier,ValidEquippedTier(Codes[Slot],Slot))", refresh)

    def test_hand_loadout_rejects_unsafe_world_and_menu_transitions(self):
        for name in ("ReadyRightHandSpell", "ReadyRightHandWeapon",
                     "EquipRightHandFavorite", "EquipSpellBookSelection"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            entry = body.split("{", 1)[1].split(";", 1)[0]
            for guard in ("!GetWorld()", "IsActorBeingDestroyed()", "bWorldProgressLoadInProgress",
                          "bTalentAllocationInProgress", "bEquipmentCraftInProgress",
                          "bTalentWebOpen", "FocusedResident.IsValid()"):
                self.assertIn(guard, entry, name)

    def test_batch_forging_revalidates_the_original_item_code(self):
        body = self.hero_cpp.split("int32 AMoonfallHeroPawn::ForgeInventoryItemLevels(", 1)[1].split("\n}", 1)[0]
        self.assertLess(body.index("const int32 InitialCode = InventoryItemCodes[InventoryIndex];"),
                        body.index("for (int32 Step = 0; Step < Limit; ++Step)"))
        self.assertLess(body.index("!ValidMoonfallItemCode(InitialCode)"),
                        body.index("if (!UpgradeInventoryItem(InventoryIndex)) break;"))
        self.assertLess(body.index("InventoryItemCodes[InventoryIndex] != InitialCode + Upgraded"),
                        body.index("if (!UpgradeInventoryItem(InventoryIndex)) break;"))
        loop = body.split("for (int32 Step = 0; Step < Limit; ++Step)", 1)[1]
        for guard in ("!IsValid(this)", "IsActorBeingDestroyed()", "!GetWorld()",
                      "bWorldProgressLoadInProgress", "bPersistentSaveWritesBlocked",
                      "bTalentAllocationInProgress", "bEquipmentCraftInProgress",
                      "!bInventoryOpen", "bTalentWebOpen", "bAtlasOpen",
                      "FocusedResident.IsValid()", "!FMath::IsFinite(Health)", "Health <= 0.f"):
            self.assertLess(loop.index(guard), loop.index("!InventoryItemCodes.IsValidIndex(InventoryIndex)"))

    def test_combat_entry_rejects_unsafe_transitions_and_trace_geometry(self):
        for name in ("TryCast", "MeleeAttack", "Dodge", "BeginGuard"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            entry = body.split("{", 1)[1].split(";", 1)[0]
            for guard in ("IsActorBeingDestroyed()", "bWorldProgressLoadInProgress",
                          "bEquipmentCraftInProgress", "bTalentAllocationInProgress"):
                self.assertIn(guard, entry, name)
        spell = self.hero_cpp.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("\n}", 1)[0]
        self.assertLess(spell.index("Origin.ContainsNaN() || End.ContainsNaN()"),
                        spell.index("LineTraceSingleByChannel("))
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split("\n}", 1)[0]
        self.assertLess(melee.index("Facing.ContainsNaN()"), melee.index("SweepSingleByChannel("))

    def test_saved_level_restores_spell_power_without_replaying_xp(self):
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split("\n}", 1)[0]
        formula = "SpellPowerMultiplier = MoonfallAttributes::LevelSpellPowerMultiplier(Level);"
        self.assertEqual(self.hero_cpp.count(formula), 4)
        self.assertLess(load.index("Level = FMath::Clamp(Save->Level, 1, 100);"), load.index(formula))
        self.assertLess(load.index(formula), load.index("OnHealthChanged(Health, MaxHealth);"))
        self.assertNotIn("AwardExperience(", load)
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardExperience(", 1)[1].split("\n}", 1)[0]
        self.assertIn(formula, award)

    def test_xp_award_publishes_only_committed_progression(self):
        award = self.hero_cpp.split("void AMoonfallHeroPawn::AwardExperience(", 1)[1].split("int32 AMoonfallHeroPawn::RollEquipmentCode(", 1)[0]
        for guard in ("!GetWorld()", "IsActorBeingDestroyed()", "bWorldProgressLoadInProgress"):
            self.assertLess(award.index(guard), award.index("Experience = FMath::Min("))
        self.assertEqual(award.count("OnHealthChanged("), 1)
        self.assertLess(award.index("if (Level >= 100) Experience = 0;"),
                        award.index("if (Level != PreviousLevel) OnHealthChanged(Health, MaxHealth);"))

    def test_loot_initialization_checks_spawn_liveness_and_pickup_state(self):
        for name in ("RegisterPersistentEquipmentDrops", "RestorePendingWorldEquipmentDrops", "SpawnGroundEquipmentDrop"):
            method = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            spawned = method.split("SpawnActor<AMoonfallGroundLoot>", 1)[1]
            self.assertLess(spawned.index("if (!IsValid(Loot) || Loot->IsActorBeingDestroyed()) continue;"),
                            spawned.index("Loot->InitializeLoot("))
            if name != "SpawnGroundEquipmentDrop":
                self.assertLess(spawned.index("if (!IsValid(Loot) || Loot->IsActorBeingDestroyed()) continue;"),
                                spawned.index("Loot->SetPersistentDropId("))
        register = self.hero_cpp.split("AMoonfallHeroPawn::RegisterPersistentEquipmentDrops(", 1)[1].split("\n}", 1)[0]
        self.assertLess(register.index("bWorldProgressLoadInProgress"), register.index("PendingWorldLoot.Append("))
        pickup = self.hero_cpp.split("AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[1].split("\n}", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "bWorldProgressLoadInProgress",
                      "bPersistentSaveWritesBlocked", "bCharacterStatsOpen", "FocusedResident.IsValid()"):
            self.assertLess(pickup.index(guard), pickup.index("TActorIterator<AMoonfallGroundLoot>"))

    def test_loot_transaction_rejects_active_save_and_subpanels(self):
        for method, mutation in (
            ("CollectPersistedGroundEquipmentCode", "PendingWorldLoot.RemoveAt("),
            ("CollectGroundEquipmentCodeImpl", "InventoryItemCodes.Add("),
            ("RegisterPersistentEquipmentDrops", "PendingWorldLoot.Append("),
        ):
            body = self.hero_cpp.split("bool AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            self.assertLess(body.index("bWorldProgressSaveInProgress"), body.index(mutation))
            if method == "CollectGroundEquipmentCodeImpl":
                for panel in ("bCharacterRacePageOpen", "bCharacterRepPageOpen",
                              "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen"):
                    self.assertLess(body.index(panel), body.index(mutation))

    def test_ground_loot_spawn_validates_state_and_coordinates(self):
        spawn = self.hero_cpp.split("void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(", 1)[1].split("void AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "IsActorBeingDestroyed()", "bWorldProgressLoadInProgress", "Origin.ContainsNaN()", "Origin.SizeSquared() >= 1.0e14f", "LevelId.IsNone()"):
            self.assertLess(spawn.index(guard), spawn.index("RollEquipmentCode("))
        for guard in ("Record.Location.ContainsNaN()", "Record.Location.SizeSquared() >= 1.0e14f"):
            self.assertLess(spawn.index(guard), spawn.index("Drops.Add(Record)"))
        self.assertLess(spawn.index("Drops.Add(Record)"), spawn.index("RegisterPersistentEquipmentDrops(Drops,static_cast<int32>(Reward))"))

    def test_scripted_equipment_grants_roll_back_on_failed_save(self):
        grant = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split("bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[0]
        for field in ("LootAffix", "LootSlot", "LootRarity", "LootTier", "LootUpgrade"):
            self.assertLess(grant.index("Old" + field + " = Last" + field), grant.index("RollEquipmentCode("))
        self.assertLess(grant.index("OldSelection = InventorySelection"), grant.index("InventoryItemCodes.Add(ItemCode)"))
        self.assertLess(grant.index("InventoryItemCodes.Add(ItemCode)"), grant.index("if (!SaveWorldProgress())"))
        rollback = grant.split("if (!SaveWorldProgress())", 1)[1].split("return;", 1)[0]
        self.assertIn("InventoryItemCodes.RemoveAt(AddedIndex);", rollback)
        self.assertIn("InventorySelection = OldSelection;", rollback)
        for field in ("LootAffix", "LootSlot", "LootRarity", "LootTier", "LootUpgrade"):
            self.assertIn("Last" + field + " = Old" + field + ";", rollback)
        self.assertLess(grant.index("if (!SaveWorldProgress())"), grant.index("SecondsSinceLastWorldSave = 0.f;"))

    def test_scripted_loot_rejects_invalid_reward_state(self):
        grant = self.hero_cpp.split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[1].split("bool AMoonfallHeroPawn::CollectGroundEquipmentCode(", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "Health <= 0.f", "!GetWorld()", "IsActorBeingDestroyed()", "!bWorldProgressInitialized", "bWorldProgressLoadInProgress", "bPersistentSaveWritesBlocked"):
            self.assertLess(grant.index(guard), grant.index("RollEquipmentCode("))
        roll = self.hero_cpp.split("int32 AMoonfallHeroPawn::RollEquipmentCode(", 1)[1].split("void AMoonfallHeroPawn::AwardEquipmentDrop(", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "Level < 1", "Level > 100"):
            self.assertLess(roll.index(guard), roll.index("FMath::RandRange("))

    def test_authoritative_loot_and_save_reject_invalid_hero_state(self):
        collect = self.hero_cpp.split("bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl(", 1)[1].split("bool AMoonfallHeroPawn::RegisterPersistentEquipmentDrops", 1)[0]
        for guard in ("!FMath::IsFinite(Health)", "!GetWorld()", "IsActorBeingDestroyed()", "bWorldProgressLoadInProgress", "bPersistentSaveWritesBlocked", "bTalentWebOpen", "bAtlasOpen", "bInventoryOpen", "bOptionsOpen", "bResidentContextOpen"):
            self.assertLess(collect.index(guard), collect.index("InventoryItemCodes.Add(ItemCode)"))
        persisted = self.hero_cpp.split("bool AMoonfallHeroPawn::CollectPersistedGroundEquipmentCode(", 1)[1].split("bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl(", 1)[0]
        self.assertLess(persisted.index("!GetWorld()"), persisted.index("UGameplayStatics::GetCurrentLevelName"))
        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        self.assertLess(save.index("!FMath::IsFinite(Health)"), save.index("UGameplayStatics::CreateSaveGameObject"))
        shrine = self.hero_cpp.split("bool AMoonfallHeroPawn::DiscoverShrine(", 1)[1].split("int32 AMoonfallHeroPawn::GetDungeonTreasureState", 1)[0]
        self.assertLess(shrine.index("!GetWorld()"), shrine.index("GetWorld()->LineTraceTestByChannel"))
        self.assertLess(shrine.index("!FMath::IsFinite(Health)"), shrine.index("DiscoveredShrineIds.Add("))

    def test_shrine_rest_authority_visibility_and_spawn_rotation(self):
        discover = self.hero_cpp.split("bool AMoonfallHeroPawn::DiscoverShrine(", 1)[1].split("\n}", 1)[0]
        self.assertLess(discover.index("!IsValid(Capsule) || GetActorQuat().ContainsNaN()"),
                        discover.index("OverlapBlockingTestByChannel("))
        rest = self.hero_cpp.split("void AMoonfallHeroPawn::RestAtDiscoveredPreviewShrine(", 1)[1].split("\n}", 1)[0]
        for guard in ("!HasAuthority()", "RestSight.AddIgnoredActor(this)",
                      "RestSight.AddIgnoredActor(Shrine)", "LineTraceTestByChannel(PlayerPos"):
            self.assertLess(rest.index(guard), rest.index("Health = MaxHealth;"))
        self.assertLess(rest.index("LineTraceTestByChannel(PlayerPos"), rest.index("Mana = MaxMana;"))

    def test_dungeon_and_loot_modal_gates_include_talent_web(self):
        dungeon = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        for name in ("TrySpawnBonusGroup", "HandleEntrance", "HandleFinalChamber", "HandleChamberOverlap", "HandleHazardOverlap", "StartCombatChamber", "SpawnTreasureChamber", "StartFinalBossChamber"):
            body = dungeon.split("AMoonfallDungeonLayout::" + name + "(", 1)[1].split("\n}", 1)[0]
            with self.subTest(method=name):
                for guard in ("bOptionsOpen", "bInventoryOpen", "bAtlasOpen", "bTalentWebOpen", "bCharacterStatsOpen", "bResidentContextOpen"):
                    self.assertIn("Hero->" + guard, body)
                    self.assertLess(body.index("Hero->" + guard), body.index("return", body.index("Hero->" + guard)))
        for filename, method, commit in (
            ("MoonfallDungeonEntrance.cpp", "OnEntranceOverlap(", "DiscoverDungeonEntrance("),
            ("MoonfallGroundLoot.cpp", "TryCollect()", "CollectDungeonTreasureCode("),
        ):
            body = (ROOT / filename).read_text(encoding="utf-8").split("::" + method, 1)[1]
            self.assertLess(body.index("Hero->bTalentWebOpen"), body.index(commit))

    def test_dungeon_standard_and_final_room_triggers_wait_for_closed_menus(self):
        dungeon = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        bonus = dungeon.split("bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", 1)[1].split(
            "int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel", 1)[0]
        chamber = dungeon.split("void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleHazardOverlap(", 1)[0]
        final = dungeon.split("void AMoonfallDungeonLayout::HandleFinalChamber(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[0]
        menu_guards = (
            "Hero->bOptionsOpen", "Hero->bInventoryOpen",
            "Hero->bCharacterStatsOpen", "Hero->bResidentContextOpen"
        )
        for guard in menu_guards:
            self.assertIn(guard, bonus)
            self.assertIn(guard, chamber)
            self.assertIn(guard, final)
            self.assertLess(chamber.index(guard), chamber.index("TrySpawnBonusGroup(Hero, ChamberIndex);"))
            self.assertLess(final.index(guard), final.index("StartFinalBossChamber(Hero)"))
        self.assertLess(chamber.index("EnteredChambersMask |= Bit;"),
                        chamber.rindex("TrySpawnBonusGroup(Hero, ChamberIndex);"))
        self.assertIn("if (ChamberType == 1 && !StartCombatChamber(Hero, ChamberIndex)) return;", chamber)
        self.assertIn("if (ChamberType == 2 && !SpawnTreasureChamber(Hero, ChamberIndex)) return;", chamber)
        self.assertIn("if (!Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)", final)


    def test_dungeon_primary_room_spawns_before_bonus_pack_on_first_entry(self):
        dungeon = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        chamber = dungeon.split("void AMoonfallDungeonLayout::HandleChamberOverlap(", 1)[1].split(
            "void AMoonfallDungeonLayout::HandleHazardOverlap(", 1)[0]
        self.assertIn("if ((EnteredChambersMask & Bit) != 0u) {", chamber)
        self.assertEqual(chamber.count("TrySpawnBonusGroup(Hero, ChamberIndex);"), 2)
        self.assertLess(chamber.index("if ((EnteredChambersMask & Bit) != 0u) {"),
                        chamber.index("TrySpawnBonusGroup(Hero, ChamberIndex);"))
        self.assertLess(chamber.index("StartCombatChamber(Hero, ChamberIndex)"),
                        chamber.index("EnteredChambersMask |= Bit;"))
        self.assertLess(chamber.index("SpawnTreasureChamber(Hero, ChamberIndex)"),
                        chamber.index("EnteredChambersMask |= Bit;"))
        self.assertLess(chamber.index("OnChamberEntered(Hero, ChamberIndex, ChamberType);"),
                        chamber.rindex("TrySpawnBonusGroup(Hero, ChamberIndex);"))


    def test_dungeon_boss_blueprint_callbacks_cannot_complete_invalid_spawn(self):
        dungeon = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        boss = dungeon.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[1]
        after_identity = boss.split("Boss->OnDungeonBossIdentityReady(", 1)[1].split(
            "OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);", 1)[0]
        after_encounter = boss.split("OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);", 1)[1]
        invalid_health = "if (!FMath::IsFinite(Boss->Health) || Boss->Health <= 0.f)"
        actor_invalid = "if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) return false;"
        for stage in (after_identity, after_encounter):
            self.assertIn(actor_invalid, stage)
            self.assertIn(invalid_health, stage)
            self.assertLess(stage.index(actor_invalid), stage.index(invalid_health))
            self.assertIn("if(!LiveContext()){if(IsValid(Boss)&&!Boss->IsActorBeingDestroyed())Boss->Destroy();return false;}", stage)
            health_branch = stage.split(invalid_health, 1)[1].split("\n }", 1)[0]
            self.assertLess(health_branch.index("Boss->Destroy();"), health_branch.index("return false;"))
        self.assertLess(after_encounter.index(invalid_health), after_encounter.index("return true;"))
        self.assertIn("return false; // All collision-safe spawn positions were unavailable.", boss)

    def test_dungeon_final_boss_uses_first_entry_level_before_beginplay(self):
        dungeon = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        boss = dungeon.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[1]
        enemy_begin = self.enemy_cpp.split("void AMoonfallEnemy::BeginPlay()", 1)[1].split(
            "void AMoonfallEnemy::", 1)[0]
        self.assertIn("const int32 EncounterLevel = GetOrLockEncounterLevel(Hero);", boss)
        self.assertIn("if (EncounterLevel <= 0) return false;", boss)
        self.assertIn("Boss->EncounterLevelOverride = EncounterLevel;", boss)
        self.assertLess(boss.index("Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)"),
                        boss.index("const int32 EncounterLevel = GetOrLockEncounterLevel(Hero);"))
        self.assertLess(boss.index("Boss->EncounterLevelOverride = EncounterLevel;"),
                        boss.index("Boss->FinishSpawning(SpawnTransform);"))
        self.assertIn("EncounterLevelOverride > 0", enemy_begin)
        self.assertIn("FMath::Clamp(EncounterLevelOverride, 1, 100)", enemy_begin)
        self.assertIn("Boss->bBoss = true;", boss)
        self.assertIn("Boss->DungeonBossFamily = FName(Style.Family);", boss)

    def test_modal_spell_shortcuts_preserve_combat_buffers(self):
        guard = "if (bInventoryOpen || bResidentContextOpen || FocusedResident.IsValid()) return;"
        for action in ("CastLeft", "CastRight", "CastBoth"):
            with self.subTest(action=action):
                body = self.hero_cpp.split("void AMoonfallHeroPawn::" + action + "()", 1)[1].split("\n}", 1)[0]
                self.assertLess(body.index(guard), body.index("DodgeBuffer.Clear();"))
                self.assertLess(body.index(guard), body.index("SwordBuffer.Clear();"))
                self.assertLess(body.index(guard), body.index("TryCast("))

    def test_combat_shortcuts_and_buffer_reject_subpanels_and_save_transitions(self):
        guards = ("bWorldProgressSaveInProgress", "bWorldProgressLoadInProgress",
                  "bCharacterStatsOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                  "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen")
        for action in ("CastLeft", "CastRight", "CastBoth", "RightHandAction"):
            body = self.hero_cpp.split("void AMoonfallHeroPawn::" + action + "()", 1)[1].split("\n}", 1)[0]
            for guard in guards:
                self.assertLess(body.index(guard), body.index("SwordBuffer.Clear();"), action)
                if action == "RightHandAction":
                    self.assertLess(body.index(guard), body.index("SwordBuffer.Queue("))
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split("\n}", 1)[0]
        for guard in guards:
            self.assertLess(melee.index(guard), melee.index("Stamina = FMath::Clamp(Stamina - Cost"))
        pending = self.hero_cpp.split("const bool bCanDispatchBufferedMelee", 1)[1].split("SwordBuffer.Consume(", 1)[0]
        for guard in guards:
            self.assertIn("!" + guard, pending)

    def test_atlas_modal_blocks_remaining_combat_and_world_mouse_input(self):
        def method_body(name):
            return self.hero_cpp.split(f"void AMoonfallHeroPawn::{name}(", 1)[1].split("\n}", 1)[0]

        guarded = {
            "CastBoth": "if (bOptionsOpen || bAtlasOpen) return;",
            "BeginGuard": "bOptionsOpen || bInventoryOpen || bAtlasOpen || Health <= 0.f",
            "BeginSprint": "if (bOptionsOpen || bInventoryOpen || bAtlasOpen || Health <= 0.f || bResidentContextOpen) return;",
            "Dodge": "bOptionsOpen || bInventoryOpen || bAtlasOpen || FocusedResident.IsValid()",
        }
        for method, guard in guarded.items():
            with self.subTest(method=method):
                body = method_body(method)
                self.assertIn(guard, body)
                self.assertLess(body.index(guard), body.index("return;"))

        right = method_body("CastRightMouse")
        self.assertLess(right.index("if (bAtlasOpen) return;"), right.index("if (bInventoryOpen) {"))
        self.assertIn("bOptionsOpen || bInventoryOpen || bAtlasOpen || !GetWorld()", right)
        left = method_body("ResidentContextMouseClick")
        self.assertLess(left.index("if (bAtlasOpen) {"), left.index("if (bOptionsOpen) {"))


    def test_atlas_mouse_controls_match_drawn_ui_and_block_combat(self):
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        click = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("if (bAtlasOpen) {", click)
        self.assertLess(click.index("if (bAtlasOpen) {"), click.index("if (bOptionsOpen) {"))
        self.assertIn("GetViewportSize(ViewW, ViewH)", click)
        self.assertIn("PC->bShowMouseCursor && PC->GetMousePosition(MouseX, MouseY)", click)
        self.assertIn("FMath::IsFinite(MouseX) && FMath::IsFinite(MouseY)", click)
        self.assertIn("ToggleAtlas();", click)
        self.assertIn("AtlasSelectedRegion = Zone;", click)
        self.assertIn("AtlasSelectedRegion = Slot / 5;", click)
        self.assertIn("AtlasPanY = FMath::Clamp(WorldY, -12000.f, 12000.f);", click)
        self.assertIn("const float CloseX = PanelL + PanelW - 42.f;", click)
        self.assertIn("const float AtlasCloseX = Left + Width - 42.f;", atlas)
        self.assertNotIn('DrawText(TEXT("ME")', atlas)
        self.assertNotIn("const float CenterX = CloseX - 68.f;", click)
        self.assertNotIn("ME: center on hero", atlas)
        self.assertIn("const float MapH = FMath::Max(74.f, PanelH - 141.f);", click)
        self.assertIn("const float MapHeight = FMath::Max(74.f, Height - 141.f);", atlas)
        self.assertIn("const float RowGap = FMath::Clamp((PanelH - 145.f) / 6.f, 24.f, 78.f);", click)
        self.assertIn("const float AtlasRowGap = FMath::Clamp((Height - 145.f) / 6.f, 24.f, 78.f);", atlas)
        self.assertLess(click.index("// Clicks outside Atlas controls must never cast"),
                        click.index("if (bOptionsOpen) {"))
        self.assertIn("const bool bCompactAtlasRows = AtlasRowGap < 55.f;", atlas)
        self.assertIn("if (!bCompactAtlasRows) {", atlas)

        interaction = self.hero_cpp.split("void AMoonfallHeroPawn::OpenFocusedResidentContext()", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("if (bOptionsOpen || bInventoryOpen || bAtlasOpen) { OptionsUp(); return; }", interaction)
        self.assertLess(interaction.index("bAtlasOpen"), interaction.index("GetNearestResidentNPC()"))
        pickup = self.hero_cpp.split("void AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("bOptionsOpen || bInventoryOpen || bAtlasOpen || !GetWorld()", pickup)
        toggle = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleAtlas()", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("Health <= 0.f || !FMath::IsFinite(Health) || bOptionsOpen", toggle)



    def test_v12_atlas_geographic_fog_is_bounded_persistent_and_legacy_safe(self):
        save_h = (ROOT / "MoonfallPersistentSave.h").read_text(encoding="utf-8")
        self.assertIn("UPROPERTY() int32 Version = 17;", save_h)
        self.assertIn("UPROPERTY() TArray<int64> ExploredZoneFogMasks;", save_h)
        self.assertIn("TArray<int64> ExploredZoneFogMasks;", self.hero_h)
        self.assertIn("bool HasExploredAtlasCell(int32 Zone, int32 Column, int32 Row) const;", self.hero_h)
        self.assertIn("void RevealAtlasAtWorldLocation();", self.hero_h)

        getter = self.hero_cpp.split(
            "bool AMoonfallHeroPawn::HasExploredAtlasCell(", 1)[1].split(
            "void AMoonfallHeroPawn::RevealAtlasAtWorldLocation()", 1)[0]
        reveal = self.hero_cpp.split(
            "void AMoonfallHeroPawn::RevealAtlasAtWorldLocation()", 1)[1].split(
            "bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[0]
        self.assertIn("Zone < 0 || Zone >= 6 || Column < 0 || Column >= 8 || Row < 0 || Row >= 7", getter)
        self.assertIn("ExploredZoneFogMasks.Num() != 6", getter)
        self.assertIn("(1ULL << CellBit)", getter)
        self.assertIn("bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked", reveal)
        for bound in ("Position.X < -20250.f", "Position.X > 20250.f",
                      "Position.Y < -12000.f", "Position.Y > 12000.f"):
            self.assertIn(bound, reveal)
        self.assertIn("ExploredZoneFogMasks.Init(0, 6);", reveal)
        self.assertIn("ExploredZoneFogMasks[Zone] |= (1LL << (Row * 8 + Column));", reveal)
        self.assertNotIn("SaveGameToSlot(", reveal)

        save = self.hero_cpp.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1]
        self.assertIn("ExploredZoneFogMasks.Num() != 6", save)
        self.assertIn("const uint64 AllowedFogBits = (1ULL << 56) - 1ULL;", save)
        self.assertIn("Save->ExploredZoneFogMasks = ExploredZoneFogMasks;", save)
        self.assertLess(save.index("ExploredZoneFogMasks.Num() != 6"),
                        save.index("Save->ExploredZoneFogMasks = ExploredZoneFogMasks;"))
        self.assertIn("Save->Version < 1 || Save->Version > MaxEquipmentSaveVersion", load)
        self.assertIn("constexpr int32 MaxEquipmentSaveVersion", load)
        self.assertLess(load.index("Save->Version > MaxEquipmentSaveVersion"), load.index("TryRestoreFlexibleFullLoadout("))
        self.assertIn("if (Save->Version >= 12) {", load)
        self.assertIn("if (Save->ExploredZoneFogMasks.Num() != 6)", load)
        self.assertIn("bPersistentSaveWritesBlocked = true;", load)
        self.assertLess(load.index("if (Save->Version >= 12) {"),
                        load.index("bWorldProgressLoadInProgress = true;"))
        self.assertIn("ExploredZoneFogMasks = Save->Version >= 12 ? Save->ExploredZoneFogMasks : TArray<int64>();", load)

        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        self.assertLess(tick.index("RevealAtlasAtWorldLocation();"),
                        tick.index("SecondsSinceLastWorldSave += SafeTimerDelta;"))
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        self.assertIn("if (!Hero->HasExploredAtlasCell(Zone, Column, Row)) continue;", atlas)
        self.assertIn("const float FogCellW = 6750.f / 8.f;", atlas)
        self.assertIn("const float FogCellH = 24000.f / 7.f;", atlas)
        self.assertIn("const float CellLeft = FMath::Max(MapLeft, ProjectX(CellMinX));", atlas)
        self.assertIn("const float CellBottom = FMath::Min(MapTop + MapHeight, ProjectY(CellMinY));", atlas)
        self.assertNotIn('DrawText(TEXT("ME")', atlas)


    def test_atlas_shrine_markers_are_discovery_gated_and_cached_at_open(self):
        atlas_toggle = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleAtlas()", 1)[1].split(
            "void AMoonfallHeroPawn::ToggleInventory()", 1)[0]
        atlas_draw = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        self.assertIn("TArray<FVector> AtlasDiscoveredShrineLocations;", self.hero_h)
        self.assertIn("FVector AtlasActiveRespawnShrineLocation", self.hero_h)
        self.assertIn("bool bAtlasHasActiveRespawnShrineLocation", self.hero_h)
        self.assertIn("AtlasDiscoveredShrineLocations.Reset();", atlas_toggle)
        self.assertIn("bAtlasHasActiveRespawnShrineLocation = false;", atlas_toggle)
        self.assertIn("TActorIterator<AMoonfallCheckpointShrine> It(GetWorld())", atlas_toggle)
        self.assertIn("!HasDiscoveredShrine(Shrine->ShrineId)", atlas_toggle)
        self.assertIn("SeenShrineIds.Contains(Shrine->ShrineId)", atlas_toggle)
        self.assertIn("AtlasDiscoveredShrineLocations.Num() >= 64", atlas_toggle)
        self.assertIn("ActiveShrineId == Shrine->ShrineId", atlas_toggle)
        self.assertIn("IsCurrentRespawnLocation(Shrine->GetRespawnLocation())", atlas_toggle)
        self.assertLess(atlas_toggle.index("if (!bAtlasOpen) {"),
                        atlas_toggle.index("TActorIterator<AMoonfallCheckpointShrine>"))
        self.assertIn("for (const FVector& ShrinePos : Hero->AtlasDiscoveredShrineLocations)", atlas_draw)
        self.assertIn("Hero->bAtlasHasActiveRespawnShrineLocation", atlas_draw)
        self.assertIn("Hero->AtlasActiveRespawnShrineLocation", atlas_draw)
        self.assertIn("ProjectX(ShrinePos.X)", atlas_draw)
        self.assertIn("ProjectY(ShrinePos.Y)", atlas_draw)
        self.assertIn("ShrineX < MapLeft", atlas_draw)
        self.assertIn("ShrineY < MapTop", atlas_draw)
        self.assertNotIn("TActorIterator<AMoonfallCheckpointShrine>", atlas_draw)
        self.assertNotIn('DrawText(TEXT("ME")', atlas_draw)


    def test_pb_dw_inspired_atlas_ink_wash_stays_explored_only_and_mouse_aligned(self):
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        click = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split(
            "\n}", 1)[0]

        # The enlarged illustrated chart must share exact layout expressions with input.
        self.assertIn("const float Width = FMath::Min(900.f, AtlasViewport.Width - 24.f);", atlas)
        self.assertIn("const float PanelW = FMath::Min(900.f, AtlasViewport.Width - 24.f);", click)
        self.assertIn("const float Height = FMath::Min(650.f, AtlasViewport.Height - 24.f);", atlas)
        self.assertIn("const float PanelH = FMath::Min(650.f, AtlasViewport.Height - 24.f);", click)
        self.assertIn("const float AtlasSidebarWidth = FMath::Clamp(Width * 0.27f, 132.f, 238.f);", atlas)
        self.assertIn("const float SidebarWidth = FMath::Clamp(PanelW * 0.27f, 132.f, 238.f);", click)
        self.assertIn("const float MapLeft = Left + AtlasSidebarWidth + 19.f;", atlas)
        self.assertIn("const float MapL = PanelL + SidebarWidth + 19.f;", click)
        self.assertIn("const float MapWidth = FMath::Max(40.f, Width - AtlasSidebarWidth - 36.f);", atlas)
        self.assertIn("const float MapW = FMath::Max(40.f, PanelW - SidebarWidth - 36.f);", click)
        self.assertIn("const float MapTop = Top + 105.f;", atlas)
        self.assertIn("const float MapT = PanelT + 105.f;", click)
        self.assertIn("const float MapHeight = FMath::Max(74.f, Height - 141.f);", atlas)
        self.assertIn("const float MapH = FMath::Max(74.f, PanelH - 141.f);", click)
        self.assertIn("const float Y = Top + 110.f + Zone * AtlasRowGap;", atlas)
        self.assertIn("const float RowY = PanelT + 110.f + Zone * RowGap;", click)
        self.assertIn("MouseX <= PanelL + SidebarWidth - 9.f", click)
        self.assertIn("AtlasSelectedRegion = Zone;", click)
        self.assertNotIn("ME: center on hero", atlas)
        self.assertNotIn('DrawText(TEXT("ME")', atlas)

        # The brush/contour pass must never reveal unexplored geography.
        guard = "if (!Hero->HasExploredAtlasCell(Zone, Column, Row)) continue;"
        self.assertIn(guard, atlas)
        self.assertIn("static const FLinearColor AtlasZoneInk[6]", atlas)
        self.assertIn("const float InkVariation = 0.84f", atlas)
        self.assertIn("for (int32 EtchLine = 1; EtchLine <= 3; ++EtchLine)", atlas)
        self.assertLess(atlas.index(guard), atlas.index("AtlasZoneInk[Zone] * InkVariation"))
        self.assertIn("const float CellLeft = FMath::Max(MapLeft, ProjectX(CellMinX));", atlas)
        self.assertIn("const float CellBottom = FMath::Min(MapTop + MapHeight, ProjectY(CellMinY));", atlas)
        self.assertIn("for (int32 Column = 0; Column < 8; ++Column)", atlas)
        self.assertIn("for (int32 Row = 0; Row < 7; ++Row)", atlas)
        self.assertIn("for (int32 Zone = 0; Zone < 6; ++Zone)", atlas)
        self.assertNotIn("TActorIterator", atlas)
        self.assertIn("Gold: hero / goal | cyan: shrine | violet: respawn", atlas)


    def test_atlas_known_dungeon_wayfinding_only_uses_discovered_objectives(self):
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        target = atlas.split("// Map wayfinding: mark only the nearest known", 1)[1].split(
            "for (int32 Slot = 0; Slot < 30; ++Slot)", 1)[0]
        for guard in (
            "const bool bValidHeroXY = FMath::IsFinite(HeroPosition.X) && FMath::IsFinite(HeroPosition.Y);",
            "if (bValidHeroXY) {",
            "!Hero->HasDiscoveredDungeon(Selected, Dungeon)",
            "Hero->HasDefeatedDungeonBoss(Selected, Dungeon)",
            "FMath::IsFinite(DistanceSq)",
        ):
            self.assertIn(guard, target)
        self.assertIn("const int32 Slot = Selected * 5 + Dungeon;", target)
        self.assertIn("HeroPosition.Y + 2500.f", target)
        self.assertNotIn("GetAllActorsOfClass", target)
        self.assertIn("if (Slot == NearestKnownDungeonSlot)", atlas)
        self.assertIn("if (!bFound && !bCleared) continue;", atlas)
        self.assertLess(atlas.index("if (!bFound && !bCleared) continue;"),
                        atlas.index("if (Slot == NearestKnownDungeonSlot)"))
        self.assertIn("FMath::Sqrt(NearestKnownDungeonDistanceSq) * 0.01f", atlas)
        self.assertIn("m straight line", atlas)
        self.assertIn("No discovered, uncleared dungeon in selected region", atlas)
        self.assertIn('DrawText(TEXT("N")', atlas)
        self.assertNotIn('DrawText(TEXT("ME")', atlas)


    def test_atlas_hover_tooltips_are_discovery_safe_optional_and_clipped(self):
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        self.assertIn("AtlasPC->bShowMouseCursor && AtlasPC->GetMousePosition(AtlasPointerX, AtlasPointerY)", atlas)
        self.assertIn("FMath::IsFinite(AtlasPointerX) && FMath::IsFinite(AtlasPointerY)", atlas)
        self.assertIn("bAtlasPointerInsideMap = AtlasPointerX >= MapLeft", atlas)
        self.assertIn("int32 HoveredDungeonSlot = INDEX_NONE;", atlas)
        self.assertIn("bool bHoveredShrine = false;", atlas)
        self.assertIn("if (!bFound && !bCleared) continue;", atlas)
        self.assertLess(atlas.index("if (!bFound && !bCleared) continue;"),
                        atlas.index("HoveredDungeonSlot = Slot;"))
        self.assertIn("for (const FVector& ShrinePos : Hero->AtlasDiscoveredShrineLocations)", atlas)
        self.assertIn("bHoveredActiveRespawn = bActiveRespawn;", atlas)
        self.assertLess(atlas.index("const bool bActiveRespawn ="),
                        atlas.index("bHoveredActiveRespawn = bActiveRespawn;"))
        self.assertIn(
            "bAtlasPointerInsideMap && !bChroniclePointer", atlas
        )
        self.assertIn("MapWidth >= 150.f && MapHeight >= 95.f", atlas)
        self.assertIn(
            "MoonfallChronicleUI::HitCard(ChronicleCard, AtlasPointerX, AtlasPointerY)",
            atlas,
        )
        self.assertIn("(bHoveredShrine || HoveredDungeonSlot != INDEX_NONE)", atlas)
        self.assertIn("const float TooltipX = FMath::Clamp(", atlas)
        self.assertIn("const float TooltipY = FMath::Clamp(", atlas)
        self.assertIn("MapLeft + MapWidth - TooltipW - 4.f", atlas)
        self.assertIn("MapTop + MapHeight - TooltipH - 4.f", atlas)
        self.assertIn("HasDefeatedDungeonBoss(", atlas)
        self.assertIn('TEXT("Permanent discovery")', atlas)
        self.assertIn('TEXT("Boss defeated")', atlas)
        self.assertIn('TEXT("Boss pending")', atlas)
        self.assertIn("Hero->GetDungeonTreasureState(HoveredDungeonSlot/5,HoveredDungeonSlot%5,Chamber)", atlas)
        self.assertIn("MoonfallWorldQuest::KnownTreasure(TreasureStates,12)", atlas)
        self.assertIn('TEXT(" | Loot left: %d")', atlas)
        self.assertIn('TEXT(" | Loot taken: %d")', atlas)
        self.assertLess(atlas.index("HoveredDungeonSlot = Slot;"),
                        atlas.index("Hero->GetDungeonTreasureState(HoveredDungeonSlot/5"))
        self.assertNotIn("GetOrCreateDungeonTreasureCode", atlas)
        self.assertNotIn("TActorIterator", atlas)
        self.assertNotIn('DrawText(TEXT("ME")', atlas)


    def test_atlas_preview_mastery_keeps_danger_and_compact_layout(self):
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1]
        rows = atlas.split("const float AtlasSidebarWidth", 1)[1].split(
            "// Read-only worldwide Chronicle progress", 1)[0]
        self.assertIn("DrawText(ExplorationLabel,", rows)
        preview = rows.split("if (AtlasRowGap >= 72.f && AtlasSidebarWidth >= 175.f)", 1)[1]
        self.assertIn("Hero->GetRegionMasteryOrbCount(Zone)", preview)
        self.assertIn("Hero->GetCompletedMasteryTrails(Zone)", preview)
        self.assertIn("Orbs>=0 && Orbs<=MoonfallSkillMastery::RouteOrbsPerRegion", preview)
        self.assertIn("Trails>=0 && Trails<=MoonfallSkillMastery::TrailsPerRegion", preview)
        self.assertIn('TEXT("ORBS %d/%d | TRAILS %d/%d")', preview)
        self.assertNotIn("TryCollect", preview)

    def test_atlas_all_known_places_have_original_names_without_fog_leaks(self):
        import re
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        catalog = atlas.split("static const TCHAR* AtlasDungeonTitles[30] = {", 1)[1].split("};", 1)[0]
        names = re.findall(r'TEXT\("([^"]+)"\)', catalog)
        self.assertEqual(len(names), 30)
        self.assertEqual(len(set(names)), 30)
        self.assertIn("Emberfall Crypt", names)
        self.assertIn("Eclipse Throne", names)
        self.assertIn("static_assert(UE_ARRAY_COUNT(AtlasDungeonTitles) == 30", atlas)
        self.assertIn("DrawText(FString(AtlasRegions[Selected])", atlas)
        self.assertIn("FString(AtlasDungeonTitles[HoveredDungeonSlot])", atlas)
        self.assertIn("AtlasDungeonTitles[NearestKnownDungeonSlot]", atlas)
        self.assertIn("HoveredShrineTitle = ShrineTitle;", atlas)
        self.assertIn("const FString ShrineTitle = Hero->AtlasDiscoveredShrineNames.IsValidIndex(AtlasShrineIndex)", atlas)
        self.assertIn("FString HoveredShrineTitle;", atlas)
        self.assertIn("bool bNamedRoadRevealed = false;", atlas)
        self.assertIn('DrawText(TEXT("DUNGEON ROAD")', atlas)
        self.assertIn('DrawText(TEXT("YOU")', atlas)
        self.assertLess(atlas.index("if (!bFound && !bCleared) continue;"),
                        atlas.index("HoveredDungeonSlot = Slot;"))
        self.assertIn("if (bHoveredShrine)", atlas)
        self.assertIn("if (NearestKnownDungeonSlot != INDEX_NONE)", atlas)
        self.assertNotIn('DrawText(TEXT("ME")', atlas)
        self.assertIn("TArray<FString> AtlasDiscoveredShrineNames;", self.hero_h)
        self.assertIn("AtlasDiscoveredShrineNames.Reset();", self.hero_cpp)
        self.assertIn("const FString ShrineTitle = Shrine->GetMapDisplayName();", self.hero_cpp)
        self.assertIn("AtlasDiscoveredShrineNames.Add(ShrineTitle.Left(36));", self.hero_cpp)
        self.assertIn("!HasDiscoveredShrine(Shrine->ShrineId)", self.hero_cpp)
        shrine_h = (ROOT / "MoonfallCheckpointShrine.h").read_text(encoding="utf-8")
        shrine_cpp = (ROOT / "MoonfallCheckpointShrine.cpp").read_text(encoding="utf-8")
        self.assertIn("FText MapDisplayName;", shrine_h)
        self.assertIn("FString GetMapDisplayName() const;", shrine_h)
        self.assertIn("FString AMoonfallCheckpointShrine::GetMapDisplayName() const", shrine_cpp)
        for expected in ("Firstlight Shrine", "Crossroads West Shrine",
                         "Crimson Path Shrine", "Moonlit Path Shrine"):
            self.assertIn(expected, shrine_cpp)
        self.assertIn("ShrineLabel->SetText(FText::FromString(GetMapDisplayName()", shrine_cpp)
        self.assertIn('TEXT("ACTIVE RESPAWN SHRINE")', shrine_cpp)
        self.assertIn('TEXT("UNDISCOVERED SHRINE")', shrine_cpp)


    def test_atlas_projection_and_naming_hardening_handles_small_or_invalid_views(self):
        atlas = self.hud.split("if (Hero->bAtlasOpen) {", 1)[1].split(
            "if (Hero->bOptionsOpen)", 1)[0]
        click = self.hero_cpp.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split(
            "\n}", 1)[0]
        toggle = self.hero_cpp.split("void AMoonfallHeroPawn::ToggleAtlas()", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("if (AtlasViewport.Width < 300.f || AtlasViewport.Height < 240.f)", atlas)
        self.assertIn("if (ViewW >= 300 && ViewH >= 240 && PC->bShowMouseCursor", click)
        self.assertIn("FMath::IsFinite(AtlasZoom) ? AtlasZoom : 1.f", toggle)
        self.assertIn("FMath::IsFinite(AtlasPanY) ? AtlasPanY : -2500.f", toggle)
        self.assertIn("FMath::IsFinite(Hero->AtlasZoom) ? Hero->AtlasZoom : 1.f", atlas)
        self.assertIn("FMath::IsFinite(Hero->AtlasPanY) ? Hero->AtlasPanY : -2500.f", atlas)
        self.assertIn("const float VisibleHalfSpan = 21000.f / SafeAtlasZoom;", atlas)
        self.assertIn("const float VisibleHalfY = 6500.f / SafeAtlasZoom;", atlas)
        self.assertIn("(WorldY - SafeAtlasPanY)", atlas)
        self.assertIn("const float SafeAtlasPanY = FMath::Clamp(FMath::IsFinite(AtlasPanY)", click)
        self.assertIn("const float WorldY = SafeAtlasPanY +", click)
        for name in ("ZoomCameraIn", "ZoomCameraOut", "OptionsLeft", "OptionsRight"):
            method = self.hero_cpp.split(f"void AMoonfallHeroPawn::{name}()", 1)[1].split(
                "\n}", 1)[0]
            expected = "FMath::IsFinite(AtlasZoom)" if "Zoom" in name else "FMath::IsFinite(AtlasPanY)"
            self.assertIn(expected, method)
        hero_marker = atlas.split("if (bValidHeroXY) {\n   const float HeroX =", 1)[1].split(
            "// Hover cards are purely informational", 1)[0]
        self.assertIn("HeroX >= MapLeft + 4.f && HeroX <= MapLeft + MapWidth - 4.f", hero_marker)
        self.assertIn("HeroY >= MapTop + 4.f && HeroY <= MapTop + MapHeight - 4.f", hero_marker)
        self.assertLess(hero_marker.index("HeroX >= MapLeft + 4.f"), hero_marker.index('DrawText(TEXT("YOU")'))
        self.assertIn("const int32 TooltipNameChars = TooltipW < 200.f ? 20 : 29;", atlas)
        self.assertIn("HoveredShrineTitle.Left(TooltipNameChars)", atlas)
        self.assertIn("FString(AtlasDungeonTitles[HoveredDungeonSlot]).Left(TooltipNameChars)", atlas)
        self.assertIn("const FString GoalName = FString(AtlasDungeonTitles[NearestKnownDungeonSlot])", atlas)
        self.assertIn('TEXT("D%02d | %d m direct")', atlas)
        self.assertNotIn('DrawText(TEXT("ME")', atlas)


    def test_atlas_menu_blocks_player_but_not_enemy_attacks_and_death_closes_modal(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        enemy_tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        enemy_guard = enemy_tick.split(
            "// The hostile world stays live while any player menu is open:", 1)[1].split(
            "// A corrupt nonfinite windup", 1)[0]
        self.assertIn("!Hero->IsPlayerControlled()", enemy_guard)
        self.assertIn("Hero->Health <= 0.f", enemy_guard)
        for menu in ("bOptionsOpen", "bInventoryOpen", "bAtlasOpen",
                     "bCharacterStatsOpen", "bTalentWebOpen",
                     "bResidentContextOpen", "FocusedResident.IsValid()"):
            self.assertNotIn("Hero->" + menu, enemy_guard)
        for cancel in ("CancelDivineSignature();", "WindupEndsAt = -1.f;",
                       "BossWarningEndTime = -1.f;", "bComboSecondHitPending = false;",
                       "bComboSecondHitActive = false;", "NextAttackAt = FMath::Max("):
            self.assertIn(cancel, enemy_guard)
        self.assertLess(enemy_tick.index("Hero->Health <= 0.f"),
                        enemy_tick.index("if (WindupEndsAt > 0.f && Now >= WindupEndsAt)"))
        self.assertIn("&& !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bResidentContextOpen) {", tick)
        self.assertIn("else AutoLootElapsed = 0.f;", tick)
        self.assertIn("Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || !IsValid(ComboTarget)", tick)
        self.assertIn("(bOptionsOpen || bInventoryOpen || bAtlasOpen) && FMath::IsFinite(MenuRecoveryMultiplier)", tick)
        self.assertIn("(bOptionsOpen || bInventoryOpen || bAtlasOpen) && Health > 0.f", tick)
        self.assertIn("!bOptionsOpen && !bInventoryOpen && !bAtlasOpen && FMath::IsFinite(Health) && Health > 0.f", tick)
        self.assertIn("&& !bSprinting && !bGuarding && GetWorld()", tick)
        damage = self.hero_cpp.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        self.assertIn("bAtlasOpen = false;", damage)
        self.assertIn("AtlasDiscoveredShrineLocations.Reset();", damage)
        self.assertIn("AtlasDiscoveredShrineNames.Reset();", damage)
        self.assertIn("bAtlasHasActiveRespawnShrineLocation = false;", damage)
        self.assertLess(damage.index("bAtlasOpen = false;"),
                        damage.index("PC->bShowMouseCursor = false;"))
        self.assertNotIn("SaveWorldProgress();", enemy_guard)

        dungeon = (ROOT / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        for entry, stop in (
            ("bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", "int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel"),
            ("void AMoonfallDungeonLayout::HandleFinalChamber(", "void AMoonfallDungeonLayout::HandleChamberOverlap("),
            ("void AMoonfallDungeonLayout::HandleChamberOverlap(", "void AMoonfallDungeonLayout::HandleHazardOverlap("),
            ("void AMoonfallDungeonLayout::HandleHazardOverlap(", "bool AMoonfallDungeonLayout::StartCombatChamber("),
            ("bool AMoonfallDungeonLayout::StartCombatChamber(", "bool AMoonfallDungeonLayout::SpawnTreasureChamber("),
            ("bool AMoonfallDungeonLayout::StartFinalBossChamber(", "static const FDungeonBossStyle Styles[6]"),
        ):
            with self.subTest(entry=entry):
                method = dungeon.split(entry, 1)[1].split(stop, 1)[0]
                self.assertIn("Hero->bAtlasOpen", method)
        entrance = (ROOT / "MoonfallDungeonEntrance.cpp").read_text(encoding="utf-8")
        overlap = entrance.split("void AMoonfallDungeonEntrance::OnEntranceOverlap(", 1)[1]
        self.assertIn("Hero->bAtlasOpen", overlap)
        loot = (ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8")
        collect = loot.split("bool AMoonfallGroundLoot::TryCollect()", 1)[1]
        self.assertIn("!FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f", collect)
        self.assertIn("Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen", collect)
        self.assertLess(collect.index("Hero->bAtlasOpen"),
                        collect.index("if(!IsReachableFrom(Hero))return false;"))

    def test_v19_editor_equipment_preview_is_isolated(self):
        policy = (ROOT / "MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        build = (ROOT / "MoonfallUnreal.Build.cs").read_text(encoding="utf-8")
        self.assertIn("#define MOONFALL_V19_EDITOR_PREVIEW 0", policy)
        self.assertIn("ActiveSlotCount=bV19EditorPreview?FullSlotCount:SlotCount", policy)
        self.assertIn("Target.Type == TargetType.Editor", build)
        self.assertIn('GetEnvironmentVariable("MOONFALL_V19_EDITOR_PREVIEW") == "1"', build)
        slot = self.hero_cpp.split("const FString& AMoonfallHeroPawn::MoonfallWorldSlot() const", 1)[1].split("AMoonfallHeroPawn::AMoonfallHeroPawn()", 1)[0]
        preview = slot.split("if(MoonfallEquipmentLayout::bV19EditorPreview){", 1)[1].split("\n }", 1)[0]
        for name in ("Campaign", "Mastery", "Custom", "CustomMastery", "Pilot", "PilotMastery"):
            self.assertIn('TEXT("MoonfallV19Editor'+name+'WorldV1")', preview)
        for result in ("GearPilotMastery:GearPilot", "GearCustomMastery:GearCustom", "GearMastery:GearCampaign"):
            self.assertIn(result, preview)
        self.assertIn("static_assert(!MoonfallEquipmentLayout::bV19EditorPreview||WITH_EDITOR", self.hero_cpp)
        self.assertIn("EquipmentSaveVersion==17||(WITH_EDITOR&&MoonfallEquipmentLayout::bV19EditorPreview&&EquipmentSaveVersion==19)", self.hero_cpp)


    def test_divine_animation_snapshot_exclusive_layers_and_viewer_guards(self):
        self.assertIn("enum class EMoonfallDivinePoseStage", self.enemy_h)
        self.assertIn("FMoonfallDivinePoseSnapshot GetDivinePoseSnapshot", self.enemy_h)
        snapshot = self.enemy_cpp.split("AMoonfallEnemy::GetDivinePoseSnapshot(", 1)[1].split("\n}", 1)[0]
        for guard in ("bReduceMotion", "NM_DedicatedServer", "Health<=0.f",
                      "Viewer->IsPlayerControlled()", "Viewer->IsActorBeingDestroyed()",
                      "Viewer->bReduceMotion", "God::None"):
            self.assertIn(guard, snapshot)
        phase = snapshot.index("if(IsDivinePhaseTransition(Now))")
        combat = snapshot.index("Result.Combat=GetDivineCombatPose(false)")
        recovery = snapshot.index("Result.Recovery=GetDivineRecoveryPose(false)")
        self.assertLess(phase, combat)
        self.assertLess(combat, recovery)
        self.assertIn("return Result;", snapshot[phase:combat])
        self.assertIn("return Result;", snapshot[combat:recovery])
        for name in ("GetDivineBodyPose", "GetDivineCombatPose", "GetDivineRecoveryPose"):
            method = self.enemy_cpp.split("AMoonfallEnemy::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("Viewer->IsPlayerControlled()", method)
            self.assertIn("Viewer->IsActorBeingDestroyed()", method)
        attack = self.enemy_cpp.split("AMoonfallEnemy::GetDivineCombatPose(", 1)[1].split("\n}", 1)[0]
        self.assertLess(attack.index("OwnedMove(God,Move)"), attack.index("Result.MoveId=MoveId"))
        self.assertLess(attack.index("WindupEndsAt-Now>CurrentWindup"), attack.index("Result.MoveId=MoveId"))
        reset = self.enemy_cpp.split("const bool bTargetChanged =", 1)[1].split("WindupEndsAt = -1.f;", 1)[0]
        self.assertLess(reset.index("CancelDivineSignature();"), reset.index("ClearDivineRecoveryPose();"))


    def test_divine_native_animation_instance_is_opt_in_and_fail_closed(self):
        header = (ROOT / "MoonfallDivineAnimInstance.h").read_text(encoding="utf-8")
        cpp = (ROOT / "MoonfallDivineAnimInstance.cpp").read_text(encoding="utf-8")
        rig = (ROOT / "MoonfallActorRigComponent.cpp").read_text(encoding="utf-8")
        self.assertIn("public UAnimInstance", header)
        self.assertIn("FMoonfallDivinePoseSnapshot DivinePose;", header)
        update = cpp.split("::NativeUpdateAnimation(", 1)[1].split("\n}", 1)[0]
        clear = update.index("DivinePose = FMoonfallDivinePoseSnapshot{};")
        sample = update.index("DivinePose = Enemy->GetDivinePoseSnapshot(false);")
        self.assertLess(update.index("IsInGameThread()"), clear)
        self.assertLess(clear, sample)
        for guard in ("Mesh->GetAnimInstance() != this", "IsCurrentRigMesh(Mesh)",
                      "IsActorBeingDestroyed()", "FMath::IsFinite(DeltaSeconds)"):
            self.assertLess(update.index(guard), sample)
        for mutation in ("SetSkeletalMesh", "SetAnimationMode", "SetAnimInstanceClass",
                         "PlayRigCue", "Montage_Play", "RefreshRig", "SetActorLocation"):
            self.assertNotIn(mutation, cpp)
        identity = rig.split("::IsCurrentRigMesh(", 1)[1].split("\n}", 1)[0]
        self.assertIn("GetCurrentRig() == Mesh", identity)
        for name in ("GetDivineBodyPose", "GetDivineCombatPose", "GetDivineRecoveryPose",
                     "GetDivinePoseSnapshot"):
            method = self.enemy_cpp.split("AMoonfallEnemy::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertLess(method.index("IsInGameThread()"), method.index("GetWorld()"))
        for name in ("NativeInitializeAnimation", "NativeUninitializeAnimation"):
            lifecycle = cpp.split("::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("DivinePose = FMoonfallDivinePoseSnapshot{};", lifecycle)


    def test_divine_wing_combat_choreography_respects_priority_and_opt_in(self):
        wing = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivineWings(", 1)[1].split(
            "void AMoonfallEnemy::RefreshDivineTrails(", 1)[0]
        self.assertIn('TEXT("MoonfallDivineWingPreview")', wing)
        self.assertIn('TEXT("MoonfallDivineCombatPosePreview")', wing)
        self.assertIn("bCombatChoreography&&!bTransition", wing)
        self.assertIn("*RenderSnapshot:FMoonfallDivinePoseSnapshot{}", wing)
        self.assertNotIn("GetDivinePoseSnapshot(", wing)
        self.assertIn("bTransition?Choreography.Span:", wing)
        self.assertIn("bTransition?Choreography.Fold:", wing)
        self.assertIn("bCombatChoreography?CombatWings.Energy:", wing)
        self.assertIn("!bCast&&!bRecovering", wing)
        self.assertIn("RefreshDivineFeathers(true,bReduceMotion,Step)", wing)
        self.assertNotIn("SetActorLocation", wing)
        self.assertNotIn("SetActorRotation", wing)


    def test_divine_crown_combat_choreography_is_private_and_accessible(self):
        crown = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivineOrnament(", 1)[1].split("\n}", 1)[0]
        for guard in ("PoseViewer->IsPlayerControlled()", "PoseViewer->IsActorBeingDestroyed()",
                      "PoseViewer->bReduceMotion", "bCombatChoreography&&!bTransition"):
            self.assertIn(guard, crown)
        self.assertIn("*RenderSnapshot:FMoonfallDivinePoseSnapshot{}", crown)
        self.assertIn("bStaticPose=!RenderSnapshot", crown)
        self.assertNotIn("GetDivinePoseSnapshot(", crown)
        self.assertIn("bTransition?CrownPose.CrownScale:CombatCrown.Scale", crown)
        self.assertIn("bFlameEnabled&&!bStaticPose?1.f:0.f", crown)
        self.assertIn("DivineOrnament->GetMaterial(0)==DivineCrownGlow.Get())ApplyCrownSignals", crown)
        self.assertIn("ApplyCrownSignals(Aura);", crown)
        self.assertNotIn("SetActorScale3D", crown)
        self.assertNotIn("SetActorLocation", crown)


    def test_divine_particle_choreography_shares_one_sample_and_preserves_budget(self):
        tick = self.enemy_cpp.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        sample = tick.split("FMoonfallDivinePoseSnapshot RenderSnapshot;", 1)[1].split(
            "// Periodic effects", 1)[0]
        self.assertEqual(sample.count("GetDivinePoseSnapshot(false)"), 1)
        self.assertIn("bTransition?FMoonfallDivinePoseSnapshot{}:RenderSnapshot", sample)
        self.assertIn("RefreshDivineOrnament(&RenderSnapshot)", sample)
        self.assertIn("RefreshDivineWings(true,SafeAIDelta,Hero->bReduceMotion,&RenderSnapshot)", sample)
        self.assertLess(tick.index("const bool bTargetChanged"), tick.index("RenderSnapshot=GetDivinePoseSnapshot(false)"))
        self.assertIn("RefreshDivineOrnament(); // Null snapshot forces static presentation.", tick)
        self.assertIn("!Hero->bReduceMotion", sample)
        self.assertIn("RefreshDivineEmbers(true,Hero->bReduceMotion,&ParticleMotion)", sample)
        self.assertIn("RefreshDivineTrails(true,Hero->bReduceMotion,&ParticleMotion)", sample)
        for name in ("Trails", "Embers"):
            method = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivine" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("!bReduceMotion", method)
            self.assertIn("->IsRegistered()", method)
            self.assertIn("GetInstanceCount()!=Count", method)
            self.assertIn("ECollisionEnabled::NoCollision", method)
            self.assertNotIn("SetActorLocation", method)
            self.assertNotIn("GetDivinePoseSnapshot", method)


    def test_divine_ornament_registration_and_hidden_glow_cleanup(self):
        for method, component in (("InitializeDivineOrnament", "DivineOrnament"), ("InitializeDivineWings", "Wing")):
            source = self.enemy_cpp.split("void AMoonfallEnemy::" + method + "(", 1)[1].split("\n}", 1)[0]
            self.assertLess(source.index(component + "->RegisterComponent()"), source.index(component + "->IsRegistered()"))
            self.assertIn(component + "->DestroyComponent()", source)
        wings = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivineWings(", 1)[1].split("\n}", 1)[0]
        hidden = wings.split("if(!bVisible){", 1)[1].split("RefreshDivineFeathers(false,true,0.f);return;", 1)[0]
        for parameter in ("SignatureActive", "TransitionActive"):
            self.assertIn('FName(TEXT("' + parameter + '")),0.f', hidden)
        crown = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivineOrnament(", 1)[1].split("\n}", 1)[0]
        self.assertIn("!DivineOrnament->IsRegistered()", crown)
        hidden = crown.split("if(!bVisible){", 1)[1].split("return;", 1)[0]
        self.assertIn("DivineOrnament->GetMaterial(0)==DivineCrownGlow.Get()", hidden)
        for parameter in ("SignatureActive", "TransitionActive", "FlameMotion"):
            self.assertIn(parameter, hidden)


    def test_divine_preview_resource_failures_preserve_owned_meshes_and_budget(self):
        feathers = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivineFeathers(", 1)[1].split("\n}", 1)[0]
        self.assertIn("DivineWings->IsRegistered()&&DivineRightWing->IsRegistered()", feathers)
        self.assertIn("if(!Feather->IsRegistered()){Feather->DestroyComponent();break;}", feathers)
        ownership = feathers.index("Never replace an externally changed wing mesh")
        self.assertLess(ownership, feathers.index("DivineWings->SetStaticMesh(DivineCoreWingL.Get())"))
        self.assertIn("DivineWings->GetStaticMesh()!=DivineFullWingL.Get()", feathers)
        self.assertIn("DivineRightWing->GetStaticMesh()!=DivineFullWingR.Get()", feathers)
        for name in ("Trails", "Embers"):
            component = "Divine" + name
            method = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivine" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("DivineOrnament->IsRegistered()", method)
            self.assertLess(method.index("if(b" + component + "CreationFailed)return;"), method.index("NewObject<"))
            self.assertIn("b" + component + "CreationFailed=true;", method)
            self.assertIn(component + "->DestroyComponent();", method)
            self.assertIn("if(" + component + "->GetInstanceCount()!=Count){", method)
            self.assertIn(component + "->ClearInstances();b" + component + "CreationFailed=true;return;", method)
            self.assertIn("if(!bShow||b" + component + "CreationFailed||", method)


    def test_divine_split_wing_registration_failure_hides_both_sides(self):
        wings = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivineWings(", 1)[1].split("\n}", 1)[0]
        guard = wings.split("const bool bVisible=", 1)[0]
        self.assertIn("DivineRightWing!=nullptr&&(!IsValid(DivineRightWing)||!DivineRightWing->IsRegistered())", guard)
        self.assertIn("DivineWings->SetVisibility(false)", guard)
        self.assertIn("DivineRightWing->SetVisibility(false)", guard)
        self.assertIn("DisplayedDivineWingPhase=0", guard)
        self.assertIn("RefreshDivineFeathers(false,true,0.f)", guard)


    def test_divine_feathers_capture_original_mesh_before_external_replacement(self):
        init = self.enemy_cpp.split("void AMoonfallEnemy::InitializeDivineWings(", 1)[1].split("\n}", 1)[0]
        feather = self.enemy_cpp.split("void AMoonfallEnemy::RefreshDivineFeathers(", 1)[1].split("\n}", 1)[0]
        self.assertIn("DivineFullWingL=Left;DivineFullWingR=Right;", init)
        self.assertIn("UStaticMesh* Full[2]={DivineFullWingL.Get(),DivineFullWingR.Get()};", feather)
        guard = "DivineWings->GetStaticMesh()!=Full[0]||DivineRightWing->GetStaticMesh()!=Full[1]"
        self.assertLess(feather.index(guard), feather.index("NewObject<"))
        self.assertNotIn("DivineFullWingL=Full[0]", feather)
        self.assertNotIn("DivineFullWingR=Full[1]", feather)


    def test_aaa_buffered_combat_intent_keeps_loadout_and_modal_ownership(self):
        queue = self.hero_cpp.split("void AMoonfallHeroPawn::RightHandAction()", 1)[1].split("\n}", 1)[0]
        self.assertLess(queue.index("SwordBuffer.Queue("), queue.index("BufferedSwordWeaponCode=GetEquipmentSlotCode(0)"))
        self.assertIn("BufferedSwordWeaponStyle=static_cast<int32>(GetEquippedWeaponMoveset())", queue)
        pending = self.hero_cpp.split("const bool bCanDispatchBufferedMelee", 1)[1].split("SwordBuffer.Consume(", 1)[0]
        self.assertIn("BufferedSwordWeaponCode==GetEquipmentSlotCode(0)", pending)
        self.assertIn("BufferedSwordWeaponStyle==static_cast<int32>(GetEquippedWeaponMoveset())", pending)
        self.assertIn("BufferedSwordWeaponInstance=WornRuneInstanceIds[0]", queue)
        self.assertIn("BufferedSwordWeaponInstance==WornRuneInstanceIds[0]", pending)
        for guard in ("HasAuthority()", "!GetWorld()->IsPaused()", "!bRespawnInProgress"):
            self.assertIn(guard, pending)
        self.assertIn("!bResolvingCombatAction", pending)
        dodge = self.hero_cpp.split("void AMoonfallHeroPawn::Dodge()", 1)[1].split("\n}", 1)[0]
        replay = self.hero_cpp.split("const bool bCanDodge = GetWorld()", 1)[1].split("DodgeBuffer.Consume(", 1)[0]
        for flag in ("bWorldProgressSaveInProgress", "bWorldProgressLoadInProgress", "bEquipmentCraftInProgress",
                     "bTalentAllocationInProgress", "bCharacterStatsOpen", "bCharacterRacePageOpen",
                     "bCharacterRepPageOpen", "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen"):
            self.assertLess(dodge.index(flag), dodge.index("DodgeBuffer.Queue("))
            self.assertIn("!" + flag, replay)
        self.assertIn("!GetCharacterMovement()->IsSwimming()", replay)
        self.assertIn("!bResolvingCombatAction", replay)
        self.assertIn("!IsActorBeingDestroyed()", replay)


    def test_aaa_combat_input_is_invalidated_on_movement_and_weapon_transitions(self):
        water = self.hero_cpp.split("if(bWasSwimming!=bWaterSwimming){", 1)[1].split("}", 1)[0]
        self.assertIn("SwordBuffer.Clear();", water)
        self.assertIn("DodgeBuffer.Clear();", water)
        self.assertIn("BufferedDodgeDirection = FVector::ZeroVector;", water)
        equip = self.hero_cpp.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        same = equip.split("if (*EquippedCode == Code && *EquippedTier == Tier && *EquippedAffix == Affix)", 1)[1].split("return WornRuneInstanceIds[SlotIndex]>0;", 1)[0]
        self.assertLess(same.index("if(SlotIndex==0)SwordBuffer.Clear();"), same.index("BindWornRuneInstance("))
        changed = equip.split("*EquippedCode = Code;", 1)[1]
        self.assertLess(changed.index("if(SlotIndex==0)SwordBuffer.Clear();"), changed.index("BindWornRuneInstance("))


    def test_aaa_accepted_defensive_input_has_dispatch_priority(self):
        tick = self.hero_cpp.split("// Replay one deliberately buffered dodge", 1)[1].split(
            "// Keep one save slot forever", 1)[0]
        guard = tick.split("const bool bCanDodge", 1)[1].split("DodgeBuffer.Consume(", 1)[0]
        for condition in ("DodgeCooldown>0.f", "MaxStamina>0.f", "Stamina>=DodgeStaminaCost",
                          "DodgeLaunchSpeed>0.f"):
            self.assertIn(condition, guard)
        consumed = tick.split("DodgeBuffer.Consume(", 1)[1].split("Dodge();", 1)[0]
        self.assertIn("SwordBuffer.Clear();", consumed)
        pending = tick.split("const bool bCanDispatchBufferedMelee", 1)[1].split("SwordBuffer.Consume(", 1)[0]
        self.assertIn("!DodgeBuffer.HasPending()", pending)
        queue = self.hero_cpp.split("void AMoonfallHeroPawn::RightHandAction()", 1)[1].split("\n}", 1)[0]
        self.assertLess(queue.index("DodgeBuffer.RetainForRecovery(CombatNow, FMath::Max(NextDodgeAt, DamageImmunityUntil))"), queue.index("SwordBuffer.Queue("))
        melee = self.hero_cpp.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split("\n}", 1)[0]
        self.assertLess(melee.index("DodgeBuffer.RetainForRecovery(Now, FMath::Max(NextDodgeAt, DamageImmunityUntil))"), melee.index("Stamina = FMath::Clamp(Stamina - Cost"))


    def test_aaa_combat_input_does_not_cross_controller_or_checkpoint_ownership(self):
        for method, boundary in (("PossessedBy", "Super::PossessedBy(NewController)"),
                                 ("UnPossessed", "Super::UnPossessed()")):
            body = self.hero_cpp.split("void AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for reset in ("SwordBuffer.Clear();", "DodgeBuffer.Clear();",
                          "BufferedDodgeDirection = FVector::ZeroVector;"):
                self.assertLess(body.index(reset), body.index(boundary))
        self.assertIn("virtual void UnPossessed() override;", self.hero_h)
        restore = self.hero_cpp.split("bWorldProgressLoadInProgress = true;\n // A synchronous checkpoint restore", 1)[1].split("TeleportTo(SavedCheckpoint", 1)[0]
        for reset in ("SwordBuffer.Clear();", "DodgeBuffer.Clear();",
                      "BufferedDodgeDirection = FVector::ZeroVector;"):
            self.assertIn(reset, restore)


    def test_aaa_teleport_discards_combat_intent_but_preserves_navigation_probes(self):
        body = self.hero_cpp.split("bool AMoonfallHeroPawn::TeleportTo(", 1)[1].split("\n}", 1)[0]
        probe = "if(bIsATest)return Super::TeleportTo(DestLocation,DestRotation,bIsATest,bNoCheck);"
        self.assertIn(probe, body)
        real = body.split(probe, 1)[1]
        for reset in ("SwordBuffer.Clear();", "DodgeBuffer.Clear();",
                      "BufferedDodgeDirection = FVector::ZeroVector;"):
            self.assertLess(real.index(reset), real.index("return Super::TeleportTo("))
        self.assertLess(real.index("TGuardValue<bool> CombatActionGuard(bResolvingCombatAction, true);"),
                        real.index("return Super::TeleportTo("))


    def test_aaa_defense_and_loadout_transitions_reject_stale_intent(self):
        flags = ("bWorldProgressSaveInProgress", "bCharacterStatsOpen",
                 "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                 "bCharacterProfessionsPageOpen", "bSpellBookOpen", "bQuestLogOpen")
        for method, mutation in (("BeginGuard", "bGuarding = true;"),
                                 ("TryRewardPerfectDodge", "LastPerfectDodgeRewardAt = Now;")):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for flag in flags:
                self.assertLess(body.index(flag), body.index(mutation))
        guard = self.hero_cpp.split("void AMoonfallHeroPawn::BeginGuard()", 1)[1].split("\n}", 1)[0]
        self.assertLess(guard.index("bResolvingCombatAction"), guard.index("EndSprint();"))
        for method in ("ReadyRightHandSpell", "ReadyRightHandWeapon"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
            for reset in ("SwordBuffer.Clear();", "DodgeBuffer.Clear();",
                          "BufferedDodgeDirection = FVector::ZeroVector;"):
                self.assertLess(body.index(reset), body.index("OnRightHandLoadoutChanged("))


    def test_aaa_spell_loadout_owns_callbacks_and_clears_left_hand_intent(self):
        for name in ("ReadyRightHandSpell", "ReadyRightHandWeapon",
                     "EquipSpellBookSelection", "EquipRightHandFavorite"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("bResolvingCombatAction", body.split(";", 1)[0])
            if name.startswith("Ready"):
                self.assertLess(body.index("TGuardValue<bool> LoadoutCallbackGuard"),
                                body.index("OnRightHandLoadoutChanged("))
        book = self.hero_cpp.split("bool AMoonfallHeroPawn::EquipSpellBookSelection(", 1)[1].split("\n}", 1)[0]
        for start, end in (("if(bLeftHand){", "LeftSpell=School"),
                           ("if (bLeftHand) {", "LeftSpell = SpellBookSelection")):
            before = book.split(start, 1)[1].split(end, 1)[0]
            for reset in ("SwordBuffer.Clear();", "DodgeBuffer.Clear();",
                          "BufferedDodgeDirection = FVector::ZeroVector;"):
                self.assertIn(reset, before)


    def test_core_respawn_blocks_recursive_and_partial_restore_callbacks(self):
        respawn = self.hero_cpp.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1].split("\n}", 1)[0]
        entry = respawn.split(";", 1)[0]
        for flag in ("bRespawnInProgress", "bWorldProgressSaveInProgress",
                     "bWorldProgressLoadInProgress", "bResolvingCombatAction",
                     "bEquipmentCraftInProgress", "bTalentAllocationInProgress",
                     "bEquipBestInProgress", "bMerchantSaleInProgress"):
            self.assertIn(flag, entry)
        self.assertIn("bool bRespawnInProgress = false;", self.hero_h)
        self.assertLess(respawn.index("TGuardValue<bool> RespawnGuard"),
                        respawn.index("ReleaseBackpackPointer();"))
        for reset in ("SwordBuffer.Clear();", "DodgeBuffer.Clear();",
                      "BufferedDodgeDirection = FVector::ZeroVector;"):
            self.assertLess(respawn.index(reset), respawn.index("LoadWorldProgress()"))
        fallback = respawn.split("if (bWorldProgressInitialized || !LoadWorldProgress())", 1)[1]
        for callback in ("TeleportTo(RespawnCheckpointLocation", "RestoreSafeSpawnLocation()",
                         "OnHealthChanged(Health, MaxHealth);"):
            self.assertLess(fallback.index("TGuardValue<bool> FallbackRestoreGuard"),
                            fallback.index(callback))


    def test_core_save_restore_revalidates_lifetime_after_external_callbacks(self):
        load = self.hero_cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[0]
        self.assertIn("bResolvingCombatAction", load.split(";", 1)[0])
        self.assertLess(load.index("TGuardValue<bool> RestoreGuard"), load.index("TeleportTo(SavedCheckpoint"))
        fallback = load.split("if (!TeleportTo(SavedCheckpoint", 1)[1].split("ResolvedCheckpoint = GetActorLocation();", 1)[0]
        guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return false;"
        self.assertGreaterEqual(fallback.count(guard), 2)
        self.assertLess(load.index("ResolvedCheckpoint.ContainsNaN()"), load.index("RespawnCheckpointLocation = ResolvedCheckpoint;"))
        final = load.split("OnHealthChanged(Health, MaxHealth);", 1)[1]
        self.assertLess(final.index("IsActorBeingDestroyed()"), final.index("bWorldProgressLoadInProgress = false;"))


    def test_core_memory_checkpoint_revalidates_after_relocation(self):
        respawn = self.hero_cpp.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1].split("\n}", 1)[0]
        self.assertLess(respawn.index("GetActorRotation().ContainsNaN()"), respawn.index("RespawnGuard"))
        fallback = respawn.split("bool bFoundSafeRespawn", 1)[1]
        guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;"
        self.assertLess(fallback.index(guard), fallback.index("RestoreSafeSpawnLocation()"))
        after = fallback.split("bFoundSafeRespawn = RestoreSafeSpawnLocation();", 1)[1]
        self.assertLess(after.index(guard), after.index("FallbackLocation=GetActorLocation()"))
        self.assertLess(after.index("FallbackLocation.ContainsNaN()"), after.index("RespawnCheckpointLocation = FallbackLocation;"))
        self.assertLess(after.index("RestoredLocation.ContainsNaN()"), after.index("Health = FMath::Max(1.f, MaxHealth);"))


    def test_core_tick_validates_lifetime_and_bounds_defeat_timer(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split("\n}", 1)[0]
        guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;"
        for callback in ("Super::Tick(DeltaSeconds);", "RefreshEquipmentVisuals();", "UpdateNativeFinisher(DeltaSeconds);"):
            self.assertIn(callback + "\n", tick)
            self.assertIn(guard, tick.split(callback, 1)[1].lstrip().split("\n", 1)[0])
        defeat = tick.split("// Give players unlimited time to select equipment while defeated.", 1)[1]
        self.assertLess(defeat.index("!FMath::IsFinite(DefeatElapsedSeconds)"), defeat.index("DefeatElapsedSeconds=FMath::Min(3.f"))
        self.assertLess(defeat.index("DefeatElapsedSeconds=FMath::Min(3.f"), defeat.index("RespawnAtCheckpoint();"))
        self.assertIn(guard, defeat.split("RespawnAtCheckpoint();", 1)[1].split("UpdateNativeFinisher", 1)[0])


    def test_core_equipment_tier_reads_cached_snapshot_without_array_copy(self):
        getter = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetValidatedEquippedTier(int32 Slot) const", 1)[1].split("\n}", 1)[0]
        self.assertIn("RefreshValidatedEquipmentSnapshot();", getter)
        self.assertIn("ValidEquippedTier(CachedValidatedEquipmentCodes[Slot],Slot)", getter)
        self.assertNotIn("TArray<int32>", getter)
        refresh = self.hero_cpp.split("void AMoonfallHeroPawn::RefreshValidatedEquipmentSnapshot() const", 1)[1].split("\n}", 1)[0]
        for key in ("CachedValidatedInventoryRevision==EquipmentInventoryRevision",
                    "CachedValidatedBagCount==InventoryItemCodes.Num()",
                    "CachedValidatedLoadoutFingerprint==Fingerprint",
                    "*Owned>=*Required"):
            self.assertIn(key, refresh)
        self.assertIn("CachedValidatedEquipmentCodes.Init(0,MoonfallEquipmentLayout::FullSlotCount)", refresh)
        wrapper = self.hero_cpp.split("void AMoonfallHeroPawn::GetValidatedEquipmentCodes(TArray<int32>& OutCodes) const", 1)[1].split("\n}", 1)[0]
        self.assertLess(wrapper.index("RefreshValidatedEquipmentSnapshot();"), wrapper.index("OutCodes=CachedValidatedEquipmentCodes;"))


    def test_core_nine_slot_and_expanded_tiers_share_ownership_snapshot(self):
        getter = self.hero_cpp.split("int32 AMoonfallHeroPawn::GetValidatedEquippedTier(int32 Slot) const", 1)[1].split("\n}", 1)[0]
        self.assertIn("RefreshValidatedEquipmentSnapshot();", getter)
        self.assertNotIn("InventoryItemCodes.Contains", getter)
        self.assertNotIn("ActiveSlotCount>MoonfallEquipmentLayout::SlotCount", getter)
        refresh = self.hero_cpp.split("void AMoonfallHeroPawn::RefreshValidatedEquipmentSnapshot() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("ValidEquippedTier(Code,Slot)>0", refresh)
        self.assertIn("ValidEquippedTier(Code,Slot)<=0", refresh)
        self.assertIn("*Owned>=*Required", refresh)
        decoder = self.hero_cpp.split("bool DecodeEquippedItem(", 1)[1].split("\n}", 1)[0]
        self.assertIn("MoonfallEquipmentLayout::ValidFullItem(Code, ExpectedSlot)", decoder)
        self.assertIn("MoonfallEquipmentLayout::CanWearFullItem(Code,ExpectedSlot", decoder)


    def test_core_read_only_stats_reuse_validated_equipment_storage(self):
        for name in ("GetSetPieceCount", "GetPrimaryAttributes", "GetExtraAffixBonus",
                     "GetWaterTraversalBonuses", "GetNativeRingBonuses"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("RefreshValidatedEquipmentSnapshot();", body)
            self.assertIn("=CachedValidatedEquipmentCodes;", body)
            self.assertNotIn("GetValidatedEquipmentCodes(", body)
        sets = self.hero_cpp.split("AMoonfallHeroPawn::GetSetPieceCount(", 1)[1].split("\n}", 1)[0]
        self.assertIn("Trait==Affix&&Rarity>=1", sets)
        self.assertNotIn("GetEquipmentSlotCode(Slot)", sets)


    def test_core_equipment_scoring_and_secondary_stats_reuse_snapshots(self):
        for name in ("RefreshEquipmentTier", "GetEquipmentPower", "GetMasteryBonus"):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("RefreshValidatedEquipmentSnapshot();", body)
            self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes;", body)
            self.assertNotIn("GetValidatedEquipmentCodes(", body)
            self.assertNotIn("GetValidatedEquippedTier(", body)
        for name, trait in (("GetMasteryBonus", 1), ("GetHasteBonus", 3), ("GetVersatilityBonus", 2)):
            body = self.hero_cpp.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertEqual(body.count(f"GetSetPieceCount({trait})"), 1)
            self.assertIn(f"FourPieceSetBps({trait},SetPieces)", body)


    def test_core_water_frame_reuses_geometry_and_exact_eye_sample(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split("\n}", 1)[0]
        water = tick.split("const bool bWasSwimming", 1)[1].split("const float BreathScale", 1)[0]
        self.assertEqual(water.count("GetComponentsBoundingBox(true)"), 1)
        self.assertEqual(water.count("GetPawnViewLocation()"), 1)
        self.assertIn("WaterVolumeBounds.GetExtent()", water)
        self.assertIn("const FVector& Eye=WaterEyePosition;", water)
        self.assertIn("Pocket->ContainsEye(Eye)", water)
        self.assertIn("GetPhysicsVolume()==SampledWaterVolume.Get()", water)
        self.assertIn("Volume==SampledWaterVolume.Get()", water)


    def test_core_air_pocket_queries_reuse_scratch_without_retaining_results(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split("\n}", 1)[0]
        water = tick.split("bInsideAirPocket = false;", 1)[1].split("RefreshAirPocketGuide();", 1)[0]
        for name, query in (("AirPocketActorScratch", "GetOverlappingActors(AirPocketActorScratch"),
                            ("AirPocketOverlapScratch", "OverlapMultiByObjectType(AirPocketOverlapScratch")):
            self.assertIn(name, self.hero_h)
            self.assertLess(water.index(name + ".Reset();"), water.index(query))
            self.assertIn(name + ".Reset();", water.split(query, 1)[1])
            self.assertIn(name + ".Empty();", water)
        self.assertIn("Pocket->ContainsEye(Eye)", water)
        self.assertIn("NearbyAirPocketCandidates.AddUnique(TWeakObjectPtr<AMoonfallAirPocket>(Pocket))", water)
        self.assertNotIn("TArray<AActor*> Pockets;", water)
        self.assertNotIn("TArray<FOverlapResult> Hits;", water)


    def test_core_water_preview_lookup_shared_by_discovery_and_current(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split("\n}", 1)[0]
        water = tick.split("// Resolve the dedicated preview once", 1)[1].split("const float BreathScale", 1)[0]
        self.assertEqual(water.count('UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("DeepWatersPreview")'), 1)
        self.assertEqual(water.count("GetAuthGameMode<AMoonfallNorthPreviewGameMode>()"), 1)
        self.assertIn("TWeakObjectPtr<UWorld> WaterPreviewWorld;", water)
        self.assertIn("IsLocallyControlled() && WaterPreviewMode.IsValid()", water)
        self.assertIn("WaterPreviewWorld.Get()==GetWorld() && WaterPreviewMode.IsValid()", water)
        self.assertIn("GetPhysicsVolume()==SampledWaterVolume.Get()", water)
        self.assertIn("!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()", water)


    def test_core_loot_revalidates_after_callbacks(self):
        pickup = self.hero_cpp.split("void AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[1].split("\n}", 1)[0]
        grotto = pickup.split("for (const auto& Candidate : ChestCandidates)", 1)[1].split("Chest->TryClaim", 1)[0]
        ground = pickup.split("for (const FPickupCandidate& Candidate : NearbyLoot)", 1)[1].split("Loot->TryCollect", 1)[0]
        self.assertIn("TArray<TWeakObjectPtr<AMoonfallGrottoTreasure>", pickup)
        self.assertIn("GetWorld()!=ClaimWorld.Get()", grotto)
        self.assertIn("GetWorld()!=PickupWorld", ground)
        for dispatch in (grotto, ground):
            for guard in ("!IsValid(this)", "IsActorBeingDestroyed()", "!HasAuthority()",
                          "bWorldProgressLoadInProgress", "bWorldProgressSaveInProgress",
                          "FocusedResident.IsValid()", "bInventoryOpen", "bSpellBookOpen",
                          "bQuestLogOpen", "bCharacterProfessionsPageOpen"):
                self.assertIn(guard, dispatch)
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split("\n}", 1)[0]
        self.assertIn("PickupNearestGroundLoot();\n   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;", tick)


    def test_core_recovery_skips_idle_calculations_and_guards_callbacks(self):
        tick = self.hero_cpp.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split("\n}", 1)[0]
        mana = tick.split("// Mana regenerates during gameplay", 1)[1].split("const int32 OwnedAccessoryCode", 1)[0]
        self.assertIn("Mana < MaxMana", mana)
        self.assertIn("SafeRecoveryDelta>0.f", mana)
        stamina = tick.split("// Stamina powers dodges", 1)[1]
        self.assertLess(stamina.index("Stamina<MaxStamina && StaminaDelta>0.f"), stamina.index("GetResolve()"))
        guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;"
        dialogue = tick.split("// Dialogue focus and modal state must agree.", 1)[1].split("if(PendingVaultCode", 1)[0]
        self.assertEqual(dialogue.count("CloseResidentContext();"), 2)
        self.assertEqual(dialogue.count(guard), 2)
        self.assertIn("Resident->GetWorld()!=GetWorld()", dialogue)
        self.assertIn("!FMath::IsFinite(Health)", dialogue)
        self.assertIn("Dodge();\n   " + guard, tick)
        self.assertIn("OnHealthChanged(Health, MaxHealth);\n   " + guard, tick)


    def test_core_air_guide_reuses_scratch_and_validates_targets(self):
        guide = self.hero_cpp.split("void AMoonfallHeroPawn::RefreshAirPocketGuide()", 1)[1].split("\n}", 1)[0]
        query = "OverlapMultiByObjectType(AirPocketOverlapScratch"
        self.assertLess(guide.index("AirPocketOverlapScratch.Reset();"), guide.index(query))
        self.assertIn("AirPocketOverlapScratch.Reset();", guide.split(query, 1)[1])
        self.assertIn("TArray<FGuideCandidate,TInlineAllocator<8>>", guide)
        self.assertIn("TWeakObjectPtr<AMoonfallAirPocket> Pocket;", guide)
        self.assertIn("Pocket->GetWorld()!=World", guide)
        self.assertIn("GetPhysicsVolume()!=Volume", guide)
        self.assertIn("MoonfallWaterRules::GuidePriority(Edge,Pocket==PreviousGuide)", guide)
        self.assertIn("FMath::Min(Candidates.Num(),8)", guide)
        self.assertLess(guide.index("Candidates.Sort("), guide.index("LineTraceSingleByChannel"))
        self.assertIn("!Candidate.Pocket.IsValid()", guide)

    def test_runecrafting_candidate_navigation_reuses_learned_rank_snapshot(self):
        known = self.hero_cpp.split("bool AMoonfallHeroPawn::IsRuneFormulaKnownAtRank(", 1)[1].split("int32 AMoonfallHeroPawn::GetRecoveredRuneFormulaCount(", 1)[0]
        self.assertIn("Required<=0||Required>LearnedRankLimit", known)
        self.assertIn("DungeonTreasureStates[Key]==-1", known)
        self.assertNotIn("GetRunecraftingRecipeRankLimit()", known)
        for start, end in (("StepRunePanelChoice", "StepRunePanelSocket"),
                           ("StepRunePanelSocket", "ToggleRuneForgeMode"),
                           ("SetRunePanelMode", "OpenRunePrerequisite"),
                           ("OpenRunePrerequisite", "GetRunePanelActionBlocker")):
            method = self.hero_cpp.split("AMoonfallHeroPawn::"+start+"(", 1)[1].split("AMoonfallHeroPawn::"+end+"(", 1)[0]
            self.assertIn("[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);}", method)
            self.assertNotIn("[this](int Id){return IsRuneFormulaKnown(Id);}", method)
        craft = self.hero_cpp.split("bool AMoonfallHeroPawn::CraftGeneratedRuneFormula(", 1)[1].split("bool AMoonfallHeroPawn::ChangeBagRune(", 1)[0]
        self.assertIn("!IsRuneFormulaKnown(FormulaId)", craft)


if __name__ == "__main__":
    unittest.main()
