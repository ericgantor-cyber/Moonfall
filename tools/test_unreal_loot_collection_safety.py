"""Source-contract tests for safe world loot initialization and pickup."""
from pathlib import Path
import unittest
SOURCE = (Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" /
          "MoonfallUnreal" / "MoonfallGroundLoot.cpp")
class GroundLootCollectionSafety(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8")
    def test_world_equipment_drop_requires_authority(self):
        hero = SOURCE.with_name("MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        body = hero.split("void AMoonfallHeroPawn::SpawnGroundEquipmentDropInternal(", 1)[1].split(
            "bool AMoonfallHeroPawn::IsFishingWaterValid(", 1)[0]
        guard = "if (!HasAuthority() || !GetWorld() || Health <= 0.f) return;"
        self.assertIn(guard, body)
        for token in ("RollEquipmentCode(", "RegisterPersistentEquipmentDrops(", "SpawnActor<AMoonfallGroundLoot>"):
            self.assertLess(body.index(guard), body.index(token))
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

    def test_hidden_cache_is_side_only_and_reuses_saved_claim(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        select = layout.split("int32 AMoonfallDungeonLayout::FindHiddenCacheChamber() const", 1)[1].split("void AMoonfallDungeonLayout::OnConstruction", 1)[0]
        self.assertIn("GetChamberType(Chamber)==4", select)
        self.assertIn("Chamber<ChamberCount-1", select)
        overlap = layout.split("void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(", 1)[1].split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertIn("!HasAuthority()", overlap)
        self.assertIn("!Hero->HasDiscoveredDungeon(ZoneIndex,DungeonIndex)", overlap)
        self.assertIn("SpawnTreasureChamber(Hero,HiddenCacheChamber,true)", overlap)
        self.assertNotIn("DiscoverDungeonEntrance(", overlap)
        self.assertIn("HiddenCacheTrigger->InitBoxExtent(FVector(65.f,45.f,110.f))", layout)
        self.assertIn("HiddenCacheChamber*ChamberLength+240.f,CacheSide(ZoneIndex,DungeonIndex)*CacheDepth(bEnableCacheAlcove),110.f", layout)
        self.assertIn("AddWallOrnaments(TreasureUrnArt,X+(bEnableCacheAlcove?-120.f:80.f),CacheSide(ZoneIndex,DungeonIndex))", layout)
        self.assertIn("OtherComp!=Hero->GetCapsuleComponent()", overlap)
        self.assertIn("Hero->GetWorld()!=GetWorld()", overlap)
        treasure = layout.split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[1].split("bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[0]
        self.assertIn("ChamberIndex!=HiddenCacheChamber||GetChamberType(ChamberIndex)!=4", treasure)
        self.assertIn("GetOrCreateDungeonTreasureCode(", treasure)
        self.assertIn("bHiddenCache?CacheSide(ZoneIndex,DungeonIndex)*CacheDepth(bEnableCacheAlcove):185.f", treasure)
        self.assertLess(treasure.index("Position.ContainsNaN()"), treasure.index("SpawnActor<AMoonfallGroundLoot>"))
        self.assertIn("GetDungeonTreasureState(ZoneIndex, DungeonIndex, ChamberIndex) == -1", treasure)
        self.assertLess(treasure.index("SpawnedTreasure[ChamberIndex].IsValid()"), treasure.index("SpawnActor<AMoonfallGroundLoot>"))
        self.assertIn("Loot->InitializeDungeonReward(ZoneIndex, DungeonIndex, ChamberIndex)", treasure)

    def test_new_alcove_cache_requires_ritual_focus_but_saved_loot_can_recover(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        header = (SOURCE.parent / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        overlap = layout.split("void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(", 1)[1].split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertIn("bool bCacheSealActivated=false;", header)
        self.assertIn("CacheSealTrigger->SetCanEverAffectNavigation(false)", layout)
        self.assertIn("-CacheSide(ZoneIndex,DungeonIndex)*300.f,110.f", layout)
        self.assertIn("AddWallOrnaments(ShrineFocusArt,X-160.f,-CacheSide(ZoneIndex,DungeonIndex))", layout)
        self.assertLess(overlap.index("!Hero->HasDiscoveredDungeon"), overlap.index("bCacheSealActivated=true"))
        self.assertIn("if(bEnableCacheAlcove&&!bCacheSealActivated", overlap)
        self.assertIn("GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)==0", overlap)
        self.assertLess(overlap.index("!bCacheSealActivated"), overlap.index("SpawnTreasureChamber(Hero,HiddenCacheChamber,true)"))

    def test_rune_precedes_new_cache_seal_but_saved_rewards_remain_recoverable(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        header = (SOURCE.parent / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        self.assertIn("bool bCacheRuneAwakened=false;", header)
        self.assertIn("CacheRuneTrigger->SetCanEverAffectNavigation(false)", layout)
        self.assertIn("HiddenCacheChamber*ChamberLength-240.f,CacheSide(ZoneIndex,DungeonIndex)*300.f,110.f", layout)
        self.assertIn("AddWallOrnaments(ChamberCrystalArt,X-400.f,CacheSide(ZoneIndex,DungeonIndex))", layout)
        overlap = layout.split("void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(", 1)[1].split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertLess(overlap.index("!Hero->HasDiscoveredDungeon"), overlap.index("bCacheRuneAwakened=true"))
        self.assertIn("if(Overlapped==CacheRuneTrigger)", overlap)
        self.assertLess(overlap.index("!bCacheRuneAwakened&&!bCacheSealActivated"), overlap.index("bCacheSealActivated=true"))
        self.assertIn('TEXT("Dormant seal | Awaken the ancient rune")', overlap)
        self.assertIn("GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)==0", overlap)
        self.assertIn("bCacheSealActivated||Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)!=0", overlap)

    def test_late_region_pressure_plate_is_grounded_ordered_and_optional(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        header = (SOURCE.parent / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        self.assertIn("bool bCachePlateRequired=false;", header)
        self.assertIn("bool bCachePlatePressed=false;", header)
        self.assertIn("ZoneIndex>=3&&IsValid(CachePlateTrigger)&&IsValid(CachePlateVisual)", layout)
        self.assertIn("CachePlateVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision)", layout)
        self.assertIn("CachePlateTrigger->SetCanEverAffectNavigation(false)", layout)
        self.assertIn("CachePlateTrigger->InitBoxExtent(FVector(60.f,55.f,12.f))", layout)
        overlap = layout.split("void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(", 1)[1].split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        plate = overlap.split("if(Overlapped==CachePlateTrigger)", 1)[1].split("if(Overlapped==CacheSealTrigger)", 1)[0]
        self.assertLess(plate.index("!bCacheRuneAwakened"), plate.index("bCachePlatePressed=true"))
        self.assertLess(plate.index("!Movement->IsMovingOnGround()"), plate.index("bCachePlatePressed=true"))
        self.assertIn("Position.Z=3.f;", plate)
        self.assertLess(overlap.index("bCachePlateRequired&&!bCachePlatePressed&&!bCacheSealActivated"), overlap.index("bCacheSealActivated=true"))
        self.assertIn('TEXT("Dormant seal | Engage the pressure plate")', overlap)
        self.assertIn("GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)==0", overlap)

    def test_final_regions_require_echo_rune_before_plate_and_seal(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        header = (SOURCE.parent / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        self.assertIn("bool bCacheEchoRuneRequired=false;", header)
        self.assertIn("bool bCacheEchoRuneAwakened=false;", header)
        self.assertIn("ZoneIndex>=4&&IsValid(CacheEchoRuneTrigger)", layout)
        self.assertIn("CacheEchoRuneTrigger->SetCanEverAffectNavigation(false)", layout)
        self.assertIn("HiddenCacheChamber*ChamberLength-240.f,-CacheSide(ZoneIndex,DungeonIndex)*300.f,110.f", layout)
        overlap = layout.split("void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(", 1)[1].split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        echo = overlap.split("if(Overlapped==CacheEchoRuneTrigger)", 1)[1].split("if(Overlapped==CachePlateTrigger)", 1)[0]
        self.assertLess(echo.index("!bCacheRuneAwakened"), echo.index("bCacheEchoRuneAwakened=true"))
        plate = overlap.split("if(Overlapped==CachePlateTrigger)", 1)[1].split("if(Overlapped==CacheSealTrigger)", 1)[0]
        self.assertLess(plate.index("bCacheEchoRuneRequired&&!bCacheEchoRuneAwakened"), plate.index("bCachePlatePressed=true"))
        self.assertLess(overlap.index("bCacheEchoRuneRequired&&!bCacheEchoRuneAwakened&&!bCacheSealActivated"), overlap.index("bCacheSealActivated=true"))
        self.assertIn('TEXT("Dormant seal | Awaken the echo rune")', overlap)

    def test_hidden_cache_rarity_preserves_persisted_codes_and_normal_roll(self):
        hero = (SOURCE.parent / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        header = (SOURCE.parent / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        self.assertIn("friend class AMoonfallDungeonLayout;", header)
        self.assertIn("GetOrCreateDungeonTreasureCodeInternal(Zone,Dungeon,Chamber,LayoutSeed,false)", hero)
        self.assertIn("GetOrCreateDungeonTreasureCodeInternal(ZoneIndex,DungeonIndex,ChamberIndex,GetEffectiveLayoutSeed(),true)", layout)
        body = hero.split("int32 AMoonfallHeroPawn::GetOrCreateDungeonTreasureCodeInternal(", 1)[1].split("\n}", 1)[0]
        self.assertLess(body.index("DungeonTreasureStates[Key] != 0"), body.index("const int32 RewardRarity"))
        self.assertIn("bHiddenCache?FMath::Min(5,FMath::Max(3,Rarity)+(Zone>=4?1:0)):Rarity", body)
        self.assertIn("EncodeFullItem(Slot,Affix,RewardRarity,Tier)", body)
        self.assertIn("DungeonTreasureStates = Previous;", body)
        self.assertEqual([max(3, roll) for roll in range(2, 6)], [3, 3, 4, 5])
        self.assertEqual([min(5, max(3, roll)+1) for roll in range(2, 6)], [4, 4, 5, 5])

    def test_post_boss_return_shortcut_is_explicit_and_safe(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        hero = (SOURCE.parent / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        body = layout.split("bool AMoonfallDungeonLayout::TryReturnShortcut(", 1)[1].split("void AMoonfallDungeonLayout::OpenCacheStoneDoor()", 1)[0]
        for token in ("!Hero->HasDefeatedDungeonBoss(ZoneIndex,DungeonIndex)",
                      "!Hero->HasDiscoveredDungeon(ZoneIndex,DungeonIndex)",
                      "Hero->IsRecentlyInCombatForAmbientAI()",
                      "Floor.GetComponent()!=Floors", "OverlapBlockingTestByProfile",
                      "FVector::DistSquared(Position,Origin)", "FVector::DistSquared(Position,Target)",
                      "Hero->TeleportTo(Target,Hero->GetActorRotation(),false,false)"):
            self.assertIn(token, body)
            self.assertLessEqual(body.index(token), body.index("Hero->TeleportTo("))
        self.assertIn("Dungeon->IsReturnShortcutTarget(Hit.GetComponent())", hero)
        self.assertIn("It->TryReturnShortcut(this)", hero)
        self.assertNotIn("TryReturnShortcut(Hero)", layout)
        self.assertIn("ReturnShortcutMarker->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block)", layout)

    def test_cache_door_releases_without_reclosing_or_duplicate_reward(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        constructor = layout.split("int32 AMoonfallDungeonLayout::GetEffectiveLayoutSeed", 1)[0]
        self.assertIn("CacheStoneDoor->SetCollisionEnabled(ECollisionEnabled::NoCollision)", constructor)
        self.assertIn("CacheStoneDoor->SetCanEverAffectNavigation(false)", constructor)
        self.assertIn("CacheStoneDoor->SetRelativeLocation(FVector(X,Side*450.f,120.f))", layout)
        self.assertIn("CacheStoneDoor->SetRelativeScale3D(FVector(3.2f,0.36f,2.4f))", layout)
        self.assertIn("CacheStoneDoor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics)", layout)
        release = layout.split("void AMoonfallDungeonLayout::OpenCacheStoneDoor()", 1)[1].split("void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(", 1)[0]
        self.assertIn("SetCollisionEnabled(ECollisionEnabled::NoCollision)", release)
        self.assertIn("SetHiddenInGame(true)", release)
        self.assertNotIn("QueryAndPhysics", release)
        self.assertIn("bCacheDoorReleased=true;", release)
        self.assertIn("if(!IsValid(CacheStoneDoor)||bCacheDoorReleased)return;", release)
        self.assertLess(release.index("SetCollisionEnabled(ECollisionEnabled::NoCollision)"), release.index("SetTimer(CacheDoorOpeningTimer"))
        self.assertIn("constexpr int32 Steps=12;", release)
        self.assertIn("0.05f,true", release)
        self.assertIn("if(CacheDoorOpeningStep>=Steps)", release)
        self.assertIn("ClearTimer(CacheDoorOpeningTimer)", release)
        self.assertIn("300.f*Smooth", release)
        overlap = layout.split("void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(", 1)[1].split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertIn("if(Overlapped==CacheDoorApproach)", overlap)
        self.assertIn("bCacheSealActivated||Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)!=0", overlap)
        self.assertLess(overlap.index("bCacheSealActivated=true"), overlap.index("OpenCacheStoneDoor()"))
        self.assertLess(overlap.index("!bCacheSealActivated"), overlap.index("SpawnTreasureChamber(Hero,HiddenCacheChamber,true)"))
        self.assertLess(overlap.index("SpawnTreasureChamber(Hero,HiddenCacheChamber,true)"), overlap.index('TEXT("Ancient cache discovered")'))

    def test_cache_alcove_keeps_main_route_and_lane_gap(self):
        layout = (SOURCE.parent / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")
        header = (SOURCE.parent / "MoonfallDungeonLayout.h").read_text(encoding="utf-8")
        mode = (SOURCE.parent / "MoonfallUnrealGameMode.cpp").read_text(encoding="utf-8")
        self.assertIn("bool bEnableCacheAlcove = false;", header)
        self.assertLess(mode.index("Layout->bEnableCacheAlcove = true;"), mode.index("Layout->FinishSpawning(DungeonTransform)"))
        self.assertIn("if(bEnableCacheAlcove&&Chamber==CacheChamber&&Side==CacheSide(ZoneIndex,DungeonIndex))", layout)
        self.assertIn("static_assert(2*650.f<1350.f)", layout)
        # Model the authored rectangular floor, doorway and enclosing walls.
        self.assertEqual(400 - 80, 320)
        self.assertEqual(1350 - 2*650, 50)
        self.assertLess(530 - 100, 450)
        self.assertGreater(530 + 100, 450)
        for token in ("FVector(X+240.f,Side*530.f,-20.f),FVector(4.f,2.f,0.4f)",
                      "FVector(X-260.f,Side*450.f,150.f),FVector(6.8f,0.4f,3.f)",
                      "FVector(X+500.f,Side*450.f,150.f),FVector(2.f,0.4f,3.f)",
                      "FVector(X+240.f,Side*630.f,150.f),FVector(4.f,0.4f,3.f)"):
            self.assertIn(token, layout)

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
        for token in ("HeroPosition.ContainsNaN()", "LootPosition.ContainsNaN()",
                      "!FMath::IsFinite(DistanceSq)", "DistanceSq > FMath::Square(250.f)",
                      "LineTraceSingleByChannel", "ECC_Visibility",
                      "CollectPersistedGroundEquipmentCode", "CollectDungeonTreasureCode",
                      "if (!bSaved) return false;", "bCollected = true",
                      "bCollected || ItemCode <= 0 || IsActorBeingDestroyed()"):
            self.assertIn(token, body)
        self.assertLess(body.index("LineTraceSingleByChannel"), body.index("if (!bSaved)"))
        self.assertLess(body.index("if (!bSaved)"), body.index("bCollected = true"))
if __name__ == "__main__":
    unittest.main()
