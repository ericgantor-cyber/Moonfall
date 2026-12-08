"""UE5 dungeon encounter liveness regression checks (no Unreal runtime required)."""
import unittest
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal"
SOURCE = (SRC / "MoonfallDungeonLayout.cpp").read_text(encoding="utf-8")

class DungeonSpawnLiveness(unittest.TestCase):
    def test_construction_preallocates_authored_geometry_and_keeps_trigger_queries(self):
        code = SOURCE.split("void AMoonfallDungeonLayout::OnConstruction(", 1)[1].split(
            "void AMoonfallDungeonLayout::BeginPlay()", 1)[0]
        for component, batch, count, nav in (
                ("Floors", "FloorBatch", "ChamberCount", "true"),
                ("Walls", "WallBatch", "6 * ChamberCount + 2 * (ChamberCount - 1) + 1", "true"),
                ("HazardPlates", "HazardBatch", "3", "false"),
                ("WallCrownArt", "CrownBatch", "2 * ChamberCount", "false")):
            reserve = batch + ".Reserve(" + count + ")"
            submit = component + "->AddInstances(" + batch + ",false,false," + nav + ");"
            self.assertLess(code.index(component + "->ClearInstances();"), code.index(reserve))
            self.assertLess(code.index(reserve), code.index(batch + ".Add("))
            self.assertLess(code.index(batch + ".Add("), code.index(submit))
            self.assertEqual(code.count(component + "->AddInstances("), 1)
            self.assertNotIn(component + "->AddInstance(", code)
        constructor = SOURCE.split("int32 AMoonfallDungeonLayout::GetEffectiveLayoutSeed", 1)[0]
        for component in ("EntranceTrigger", "FinalChamberTrigger", "Trigger"):
            self.assertIn(component + "->SetGenerateOverlapEvents(true);", constructor)
            self.assertIn(component + "->SetCanEverAffectNavigation(false);", constructor)
        for component in ("Floors", "Walls"):
            self.assertIn(component + "->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);", constructor)
        self.assertIn("HazardPlates->SetCanEverAffectNavigation(false);", constructor)

    def test_bonus_spawn_does_not_count_invalid_or_dead_actors(self):
        code = SOURCE.split("bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", 1)[1].split(
            "int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel(", 1)[0]
        self.assertIn("Enemy->FinishSpawning(SpawnTransform);", code)
        self.assertIn("if (!IsValid(Enemy)) continue;", code)
        self.assertIn("Enemy->IsActorBeingDestroyed()", code)
        self.assertIn("!FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f", code)
        self.assertLess(code.index("Enemy->FinishSpawning(SpawnTransform);"),
                        code.index("!FMath::IsFinite(Enemy->Health)"))
        self.assertLess(code.index("Enemy->Destroy();", code.index("Enemy->FinishSpawning(SpawnTransform);")),
                        code.index("GroupActors.Add(Enemy);"))
        self.assertIn("if (!bAllSpawned || GroupActors.Num() != GroupSize)", code)
        self.assertIn("for (AMoonfallEnemy* Enemy : GroupActors)", code)
        self.assertLess(code.index("GroupActors.Num() != GroupSize"),
                        code.index("SpawnedBonusGroupsMask |= GroupBit;"))

    def test_boss_callback_does_not_consume_encounter_when_dead(self):
        code = SOURCE.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::TrySpawnBonusGroup(", 1)[0]
        begin = code.index("Boss->OnDungeonBossIdentityReady(")
        announce = code.index("OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);")
        finish = code.index("return true;", announce)
        identity = code[begin:announce]
        callback = code[announce:finish]
        for stage in (identity, callback):
            self.assertIn("!IsValid(Boss) || Boss->IsActorBeingDestroyed()", stage)
            self.assertIn("!FMath::IsFinite(Boss->Health) || Boss->Health <= 0.f", stage)
            self.assertIn("Boss->Destroy();", stage)
        self.assertLess(identity.index("!FMath::IsFinite(Boss->Health)"),
                        len(identity))
        self.assertIn("return false;", callback)

    def test_final_room_reentry_recovers_missing_boss_without_duplicate_notifications(self):
        room=SOURCE.split("void AMoonfallDungeonLayout::HandleFinalChamber(",1)[1].split(
            "bool AMoonfallDungeonLayout::RestoreChamberVitals(",1)[0]
        self.assertIn("TGuardValue<bool> FinalGuard",room)
        self.assertIn("!ActiveFinalBoss.IsValid() && !StartFinalBossChamber(Hero)",room)
        self.assertIn("!Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)",room)
        self.assertIn("OtherComp!=Hero->GetCapsuleComponent()",room)
        self.assertNotIn("SetGenerateOverlapEvents(false)",room)
        self.assertLess(room.index("if(bFinalChamberNotified)return;"),room.index("OnFinalChamberEntered(Hero)"))
        boss=SOURCE.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(",1)[1]
        self.assertIn("ActiveFinalBoss.IsValid()",boss)
        self.assertGreaterEqual(boss.count("!LiveContext()"),5)
        self.assertLess(boss.index("BossMinions.Num()!=2"),boss.index("ActiveFinalBoss=Boss"))
        self.assertIn("Boss->GetOwner()!=this",boss)

    def test_entire_regular_group_is_revalidated_before_commit(self):
        code = SOURCE.split("bool AMoonfallDungeonLayout::StartCombatChamber(", 1)[1].split(
            "bool AMoonfallDungeonLayout::SpawnTreasureChamber(", 1)[0]
        self.assertIn("TArray<AMoonfallEnemy*, TInlineAllocator<6>> SpawnedActors;", code)
        check = code.split("bool bAllSurvived = Spawned == Count;", 1)[1]
        validation, commit = check.split("if (!bAllSurvived)", 1)
        for guard in ("!IsValid(Enemy)", "Enemy->IsActorBeingDestroyed()",
                      "Enemy->GetOwner() != this", "!FMath::IsFinite(Enemy->Health)",
                      "Enemy->Health <= 0.f", "bAllSurvived = false;"):
            self.assertIn(guard, validation)
        self.assertLess(commit.index("Enemy->Destroy();"), commit.index("return false;"))
        self.assertLess(commit.index("return false;"), commit.index("SpawnedEncounterCount += Spawned;"))

    def test_interior_treasure_recovery_uses_saved_claim_and_one_shot_room_event(self):
        room=SOURCE.split("void AMoonfallDungeonLayout::HandleChamberOverlap(",1)[1].split(
            "void AMoonfallDungeonLayout::HandleHazardOverlap(",1)[0]
        self.assertIn("bResolvingInteriorChamber || !HasAuthority()",room)
        self.assertIn("OtherComp!=Hero->GetCapsuleComponent()",room)
        self.assertLess(room.index("TGuardValue<bool> InteriorGuard"),room.index("Hero->DiscoverDungeonEntrance("))
        retry=room.split("if ((EnteredChambersMask & Bit) != 0u) {",1)[1].split("const int32 ChamberType",1)[0]
        self.assertIn("!SpawnedTreasure[ChamberIndex].IsValid()",retry)
        self.assertIn("GetDungeonTreasureState(ZoneIndex,DungeonIndex,ChamberIndex)>0",retry)
        self.assertIn("!SpawnTreasureChamber(Hero,ChamberIndex)",retry)
        self.assertNotIn("OnChamberEntered(Hero",retry)
        self.assertNotIn("EnteredChambersMask |=",retry)
        self.assertEqual(room.count("OnChamberEntered(Hero, ChamberIndex, ChamberType);"),1)
        treasure=SOURCE.split("bool AMoonfallDungeonLayout::SpawnTreasureChamber(",1)[1].split(
            "bool AMoonfallDungeonLayout::StartFinalBossChamber(",1)[0]
        self.assertLess(treasure.index("GetOrCreateDungeonTreasureCode("),treasure.index("SpawnActor<AMoonfallGroundLoot>"))
        self.assertLess(treasure.index("if (Code <= 0)"),treasure.index("SpawnActor<AMoonfallGroundLoot>"))
        self.assertIn("Existing->GetItemCode()==Code",treasure)
        self.assertIn("Existing->HasDungeonRewardIdentity(",treasure)
        self.assertLess(treasure.index("SpawnedTreasure[ChamberIndex] = Loot;"),treasure.index("OnDungeonTreasureSpawned("))
        self.assertIn("if(!LiveContext())return false;",treasure)
        self.assertIn("GetDungeonTreasureState(ZoneIndex,DungeonIndex,ChamberIndex)==-1",treasure)

    def test_authored_counts_saves_and_boss_identity_remain(self):
        for line in ("GroupSize < 5 || GroupSize > 11", "GetOrLockEncounterLevel(Hero)",
                     "bool bAllSurvived = Spawned == Count;", "if (!bAllSurvived)",
                     "SpawnedEncounterCount += Spawned",
                     "if (Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)) return true;",
                     "Boss->DungeonBossTitle = FText::FromString(",
                     "SpawnedBonusGroupsMask |= GroupBit;"):
            self.assertIn(line, SOURCE)
        self.assertNotIn("GetAttackWarningRemaining(", SOURCE)
        self.assertNotIn("GUARD / PARRY / DODGE", SOURCE)

if __name__ == "__main__":
    unittest.main()
