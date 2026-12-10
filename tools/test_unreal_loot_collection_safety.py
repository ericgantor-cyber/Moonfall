"""Source-contract tests for safe world loot initialization and pickup."""
from pathlib import Path
import unittest
SOURCE = (Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" /
          "MoonfallUnreal" / "MoonfallGroundLoot.cpp")
class GroundLootCollectionSafety(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8")
    def test_reject_invalid_uncollectable_actors(self):
        body = self.source.split("void AMoonfallGroundLoot::InitializeLoot(", 1)[1].split(
            "void AMoonfallGroundLoot::InitializeDungeonReward(", 1)[0]
        for token in ("ItemCode != 0 || bCollected || IsActorBeingDestroyed()",
                      "MoonfallEquipmentLayout::CanOperateFull(InItemCode,",
                      "MoonfallEquipmentLayout::EInventoryOperation::Equip", "Destroy();"):
            self.assertIn(token, body)
        self.assertLess(body.index("CanOperateFull(InItemCode,"), body.index("Destroy();"))
        self.assertLess(body.index("Destroy();"), body.index("ItemCode = InItemCode;"))
        policy = SOURCE.with_name("MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        for token in ("Tier<1||Tier>25", "Rarity<0||Rarity>5", "EncodeFullItem(Slot,Trait,Rarity,Tier)!=Code"):
            self.assertIn(token, policy)
    def test_world_drop_guid_is_valid_and_write_once(self):
        body = self.source.split("void AMoonfallGroundLoot::SetPersistentDropId(", 1)[1].split(
            "void AMoonfallGroundLoot::InitializeDungeonReward(", 1)[0]
        for token in ("!InId.IsValid()", "bCollected || IsActorBeingDestroyed()",
                      "ItemCode != 0", "PersistentDropId.IsValid()",
                      "RewardZone != INDEX_NONE", "RewardDungeon != INDEX_NONE",
                      "RewardChamber != INDEX_NONE", "PersistentDropId = InId;"):
            self.assertIn(token, body)
            if token != "PersistentDropId = InId;":
                self.assertLess(body.index(token), body.index("PersistentDropId = InId;"))
        header = (SOURCE.parent / "MoonfallGroundLoot.h").read_text(encoding="utf-8")
        self.assertIn("void SetPersistentDropId(const FGuid& InId);", header)
        self.assertNotIn("PersistentDropId = InId;", header)
    def test_dungeon_reward_identity_is_write_once(self):
        body = self.source.split("void AMoonfallGroundLoot::InitializeDungeonReward(", 1)[1].split(
            "bool AMoonfallGroundLoot::TryCollect()", 1)[0]
        for token in ("bCollected || IsActorBeingDestroyed()", "RewardZone != INDEX_NONE",
                      "RewardDungeon != INDEX_NONE", "RewardChamber != INDEX_NONE",
                      "PersistentDropId.IsValid()", "ItemCode <= 0",
                      "RewardZone = Zone;", "RewardDungeon = Dungeon;",
                      "RewardChamber = Chamber;"):
            self.assertIn(token, body)
        self.assertLess(body.index("RewardZone != INDEX_NONE"), body.index("RewardZone = Zone;"))
        self.assertLess(body.index("PersistentDropId.IsValid()"), body.index("RewardZone = Zone;"))
    def test_dungeon_spawn_checks_reward_identity_before_registration(self):
        header = (SOURCE.parent / "MoonfallGroundLoot.h").read_text(encoding="utf-8")
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        treasure = layout.split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[0]
        for token in ("HasDungeonRewardIdentity(int32 Zone, int32 Dungeon, int32 Chamber) const",
                      "RewardZone == Zone", "RewardDungeon == Dungeon",
                      "RewardChamber == Chamber", "!PersistentDropId.IsValid()"):
            self.assertIn(token, header)
        for token in ("Loot->InitializeDungeonReward(ZoneIndex, DungeonIndex, ChamberIndex);",
                      "if (!Loot->HasDungeonRewardIdentity(ZoneIndex, DungeonIndex, ChamberIndex)) {",
                      "Loot->Destroy();", "return false;",
                      "SpawnedTreasure[ChamberIndex] = Loot;"):
            self.assertIn(token, treasure)
        self.assertLess(treasure.index("Loot->InitializeDungeonReward("),
                        treasure.index("if (!Loot->HasDungeonRewardIdentity("))
        self.assertLess(treasure.index("if (!Loot->HasDungeonRewardIdentity("),
                        treasure.index("SpawnedTreasure[ChamberIndex] = Loot;"))

    def test_world_drop_restore_validates_identity_and_item_before_presence(self):
        hero = (SOURCE.parent / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        restore = hero.split("void AMoonfallHeroPawn::RestorePendingWorldEquipmentDrops()", 1)[1].split(
            "void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(", 1)[0]
        for token in ("Record.ItemCode == Loot->GetItemCode()",
                      "MatchingRecord == INDEX_NONE", "Loot->IsActorBeingDestroyed()",
                      "Loot->GetPersistentDropId() != Record.DropId",
                      "Loot->GetItemCode() != Record.ItemCode",
                      "Present.Add(Record.DropId);"):
            self.assertIn(token, restore)
        self.assertLess(restore.index("MatchingRecord == INDEX_NONE"),
                        restore.index("Present.Add(Id);"))
        self.assertLess(restore.index("Loot->GetItemCode() != Record.ItemCode"),
                        restore.index("Present.Add(Record.DropId);"))
        creation = hero.split("bool AMoonfallHeroPawn::", 1)
        self.assertGreaterEqual(hero.count("Loot->GetPersistentDropId() != Record.DropId"), 2)
        self.assertGreaterEqual(hero.count("Loot->GetItemCode() != Record.ItemCode"), 2)

    def test_pickup_proximity_visibility_and_persistent_saves(self):
        body = self.source.split("bool AMoonfallGroundLoot::TryCollect()", 1)[1]
        reach = self.source.split("bool AMoonfallGroundLoot::IsReachableFrom(", 1)[1].split(
            "bool AMoonfallGroundLoot::TryCollect()",1)[0]
        for token in ("HeroPosition.ContainsNaN()", "LootPosition.ContainsNaN()",
                      "if(!MoonfallLootPickup::TryReachDistance(Delta.X,Delta.Y,Delta.Z,DistanceSq))return false;",
                      "LineTraceSingleByChannel", "ECC_Visibility"):
            self.assertIn(token, reach)
        for token in ("if(!IsReachableFrom(Hero))return false;",
                      "CollectPersistedGroundEquipmentCode", "CollectDungeonTreasureCode",
                      "if (!bSaved) return false;", "bCollected = true",
                      "bCollected || ItemCode <= 0 || IsActorBeingDestroyed()"):
            self.assertIn(token, body)
        self.assertLess(body.index("IsReachableFrom(Hero)"), body.index("if (!bSaved)"))
        self.assertLess(body.index("if (!bSaved)"), body.index("if(!IsValid(this)||IsActorBeingDestroyed())return true;"))
        self.assertLess(body.index("if (!bSaved)"), body.index("bCollected = true"))
    def test_pickup_authority_and_modal_guards(self):
        body = self.source.split("bool AMoonfallGroundLoot::TryCollect()", 1)[1]
        for token in ("bCollectionInProgress", "!HasAuthority()", "GetWorld()->IsPaused()",
                      "!Hero->HasAuthority()", "Hero->bQuestLogOpen", "Hero->bSpellBookOpen",
                      "Hero->bCharacterProfessionsPageOpen"):
            self.assertIn(token, body)
        hero = (SOURCE.parent / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        pickup = hero.split("void AMoonfallHeroPawn::PickupNearestGroundLoot()", 1)[1].split(
            "void AMoonfallHeroPawn::SetAutoLootEnabled", 1)[0]
        for token in ("TWeakObjectPtr<AMoonfallGroundLoot>", "NearbyLoot.Sort", "MoonfallLootPickup::Before",
                      "!HasBagRoom()", "Candidate.Loot.Get()"):
            self.assertIn(token, pickup)
        self.assertLess(pickup.index("NearbyLoot.Sort"), pickup.index("for (const FPickupCandidate& Candidate : NearbyLoot)"))
        collection = pickup.split("for (const FPickupCandidate& Candidate : NearbyLoot)",1)[1]
        self.assertIn("Candidate.Loot.Get()",collection)
        guard = "if (!bWorldProgressInitialized || GetWorld()->IsPaused() || !HasBagRoom()) return;"
        self.assertIn(guard, pickup)
        self.assertLess(pickup.index("Chest->TryClaim"), pickup.index(guard))
        self.assertLess(pickup.index(guard), pickup.index("TActorIterator<AMoonfallGroundLoot>"))
        self.assertIn("MoonfallLootPickup::PrioritizeQuality(bAutoLootDispatch,", pickup)
        self.assertIn("MoonfallLootPickup::QualityBefore", pickup)
        self.assertLess(pickup.index("NearbyLoot.RemoveAll("),pickup.index("const bool bQualityPriority"))
        self.assertIn("!Loot->IsReachableFrom(this)",pickup)
        self.assertLess(pickup.index("PrioritizeQuality(bAutoLootDispatch,Room,NearbyLoot.Num())"),
                        pickup.index("NearbyLoot.RemoveAll("))
    def test_pickup_scan_reentry_and_lifecycle(self):
        header = SOURCE.with_name("MoonfallHeroPawn.h").read_text(encoding="utf-8")
        hero = SOURCE.with_name("MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        pickup = hero.split("void AMoonfallHeroPawn::PickupNearestGroundLoot()",1)[1].split(
            "void AMoonfallHeroPawn::SetAutoLootEnabled",1)[0]
        self.assertIn("bool bLootPickupInProgress = false;",header)
        guard = pickup.index("TGuardValue<bool> PickupGuard(bLootPickupInProgress,true)")
        self.assertLess(pickup.index("if(bLootPickupInProgress)return;"),guard)
        epoch = pickup.index("const uint32 PickupEpoch=GetCombatLifecycleEpoch();")
        self.assertLess(guard,epoch)
        for marker, action in (("for (const auto& Candidate : ChestCandidates)", "Chest->TryClaim"),
                               ("for (const FPickupCandidate& Candidate : NearbyLoot)", "Loot->TryCollect")):
            loop = pickup[pickup.index(marker):]
            self.assertLess(loop.index("!IsCombatLifecycleCurrent(PickupEpoch)"),loop.index(action))
        self.assertLess(epoch,pickup.index("GetOverlappingActors"))
        self.assertLess(epoch,pickup.index("TActorIterator<AMoonfallGroundLoot>"))

    def test_confirmed_pickup_feedback_follows_save(self):
        hero = (SOURCE.parent / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        body = hero.split("bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl(", 1)[1].split(
            "bool AMoonfallHeroPawn::RegisterPersistentEquipmentDrops(", 1)[0]
        self.assertIn("GetWorld()->IsPaused()",body)
        self.assertLess(body.index("if (!SaveWorldProgress())"), body.index("LastCollectedEquipmentCode=ItemCode"))
        self.assertIn("return false;", body.split("if (!SaveWorldProgress())",1)[1].split("LastCollectedEquipmentCode",1)[0])
        self.assertIn("FullCandidateImprovement(ItemCode,Worn,",body)
        self.assertIn("CandidateImprovement(ItemCode,",body)
        hud = (SOURCE.parent / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("PickupAge<=6.f",hud)
        self.assertIn("Collected: %s %s%s T%d%s",hud)

    def test_loot_notice_preserves_item_identity_and_validates_latest_gear(self):
        hud = (SOURCE.parent / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        start = hud.index("const TCHAR* LootTraits[]")
        notice = hud[start:hud.index('if (!bCompactScreen) HudText(TEXT("ESC', start)]
        for token in ("EncodeFullItem(", "Hero->LastLootSlot,Hero->LastLootAffix,Hero->LastLootRarity,Hero->LastLootTier",
                      "LatestGear.IsValid()", "LatestGear.Slot<MoonfallEquipmentLayout::ActiveSlotCount",
                      "LootTraits[Collected.Trait]", "LootTraits[LatestGear.Trait]",
                      "Potential upgrade", "Latest gear: %s %s%s T%d",
                      "Pickup+=FString::Printf", "Recipe #%d"):
            self.assertIn(token, notice)
        self.assertLess(notice.index("Collected: %s %s%s T%d%s"), notice.index("Pickup+=FString::Printf"))
        self.assertNotIn("Last drop:", notice)
        self.assertNotIn("Upgrade +%d", notice)
        self.assertNotIn("Hero->InventoryItemCodes.Num() > 0", notice)
    def test_underwater_claim_is_player_owned_and_callback_safe(self):
        source=(SOURCE.parent / "MoonfallGrottoTreasure.cpp").read_text(encoding="utf-8")
        claim=source.split("bool AMoonfallGrottoTreasure::TryClaim(",1)[1].split(
            "void AMoonfallGrottoTreasure::ScheduleResourceRestore(",1)[0]
        self.assertIn("UGameplayStatics::GetPlayerPawn(this,0)!=Hero",claim)
        self.assertIn("bResolvingClaim || bResourceDepleted",claim)
        self.assertLess(claim.index("TGuardValue<bool> ClaimGuard"),claim.index("Mode->CollectOceanResource("))
        self.assertLess(claim.index("DepletedResourceIndex=ClaimedResource"),claim.index("SetActorEnableCollision(false)"))
        self.assertIn("if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;",claim)
        restore=source.split("void AMoonfallGrottoTreasure::RestoreResource()",1)[1].split(
            "void AMoonfallGrottoTreasure::EndPlay(",1)[0]
        self.assertIn("TGuardValue<bool> RestoreGuard",restore)
        mode=(SOURCE.parent / "MoonfallNorthPreviewGameMode.h").read_text(encoding="utf-8")
        collect=mode.split("bool CollectOceanResource(",1)[1].split("int32 GetFieldKitStock(",1)[0]
        self.assertNotIn("renewal %.0fs",collect)
        self.assertNotIn("%.0fs renewal",collect)
        self.assertIn('TEXT("%s used")',collect)
        self.assertIn("Workshop.PlanFieldKit(Material,General,Specialty,bMastered)",collect)
        self.assertIn("NextWorkshop.UseFieldKit(Kit)",collect)

if __name__ == "__main__":
    unittest.main()
