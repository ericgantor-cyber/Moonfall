"""UE5 melee and enemy-flinch regression contracts (source checks, not a native UE5 playtest)."""
from pathlib import Path
import unittest

SRC = Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal"


class CombatIntegrityTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        cls.header = (SRC / "MoonfallHeroPawn.h").read_text()
        cls.enemy = (SRC / "MoonfallEnemy.cpp").read_text()

    def test_injury_interrupts_buffer_only_for_actual_health_loss(self):
        damage = self.hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0]
        before, injury = damage.split("const float DamageTaken = PreviousHealth - Health;", 1)
        self.assertNotIn("SwordBuffer.Clear();", before)  # Parries and blocks retain follow-up.
        self.assertIn("DamageAfterGuard = 0.f;", before)
        injury = injury.split("if (Health <= 0.f) {", 1)[0]
        self.assertIn("if (DamageTaken > 0.f) {", injury)
        self.assertIn("SwordBuffer.Clear();", injury)
        self.assertLess(injury.index("if (DamageTaken > 0.f) {"), injury.index("SwordBuffer.Clear();"))
        self.assertLess(injury.index("SwordBuffer.Clear();"), injury.index("HitComboStage = 0;"))

    def test_right_hand_weapon_swap_clears_pending_attacks(self):
        weapon = self.hero.split("void AMoonfallHeroPawn::ReadyRightHandWeapon()", 1)[1].split(
            "void AMoonfallHeroPawn::ToggleSpellBookShortcut()", 1)[0]
        self.assertLess(weapon.index("SwordBuffer.Clear();"),
                        weapon.index("bRightHandSpellReadied = false;"))
        self.assertIn("OnRightHandLoadoutChanged(false, RightSpell);", weapon)

    def test_misses_and_absorbed_hits_really_reset_combo(self):
        self.assertIn("void ResetMeleeHitCombo();", self.header)
        reset = self.hero.split("void AMoonfallHeroPawn::ResetMeleeHitCombo()", 1)[1].split(
            "void AMoonfallHeroPawn::MeleeAttack()", 1)[0]
        for statement in ("HitComboStage = 0;", "LastHitComboTarget.Reset();",
                          "LastSuccessfulHitAt = -100.f;"):
            self.assertIn(statement, reset)
        melee = self.hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        miss = melee.split("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {", 1)[1].split("\n }", 1)[0]
        invalid = melee.split("if (!FMath::IsFinite(Damage) || Damage <= 0.f) {", 1)[1].split("\n }", 1)[0]
        for branch in (miss, invalid):
            self.assertIn("ResetMeleeHitCombo();", branch)
            self.assertIn("OnMeleeSwing(CurrentSwordAngle, false);", branch)
        self.assertIn("if (bConnected) {", melee)
        absorbed = melee.split("} else {\n  // Fully absorbed strikes cannot retain a powered combo.", 1)[1]
        self.assertIn("ResetMeleeHitCombo();", absorbed)
        self.assertLess(melee.index("Stamina = FMath::Clamp(Stamina - Cost"),
                        melee.index("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {"))
        self.assertIn("OnSuccessfulHitCombo(HitComboStage, false);", melee)

    def test_cancelled_enemy_attacks_hide_warning_before_next_tick(self):
        enemy = self.enemy
        posture = enemy.split("void AMoonfallEnemy::ApplyPostureDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::RegisterComboMilestone", 1)[0]
        retreat = enemy.split("TacticalRetreatUntil = Now + 2.f;", 1)[1].split(
            "if (bShatterFinisher && ActualDamage > 0.f)", 1)[0]
        death = enemy.split("if (Health <= 0.0f) {", 1)[1].split(
            "SetActorTickEnabled(false);", 1)[0]
        for state, block in (("posture", posture), ("retreat", retreat), ("fatal", death)):
            with self.subTest(state=state):
                self.assertIn("WindupEndsAt = -1.f;", block)
                self.assertIn("AttackTellMarker->SetVisibility(false);", block)
                self.assertIn("IsValid(AttackTellMarker) && AttackTellMarker->IsVisible()", block)
                self.assertLess(block.index("WindupEndsAt = -1.f;"),
                                block.index("AttackTellMarker->SetVisibility(false);"))
        # Death turns off actor Tick, so marker cleanup cannot be deferred.
        self.assertIn("SetActorTickEnabled(false);", enemy)
        self.assertLess(death.index("AttackTellMarker->SetVisibility(false);"),
                        death.index("SetActorEnableCollision(false);"))

    def test_nonboss_hit_interrupts_active_windup_without_pathfinding(self):
        damage = self.enemy.split("void AMoonfallEnemy::TakeSpellDamage(float Amount)", 1)[1].split(
            "void AMoonfallEnemy::", 1)[0]
        self.assertIn("if (!bBoss) HitReactionEndsAt = FMath::Max(HitReactionEndsAt, LastHitTime + 0.22f);", damage)
        interrupt = damage.split("if (!bBoss && ActualDamage > 0.f && Health > 0.f", 1)[1].split(
            "if (Health <= 0.0f) {", 1)[0]
        for value in ("FMath::IsFinite(Now)", "WindupEndsAt > Now", "WindupEndsAt = -1.f;",
                      "BossWarningEndTime = -1.f;", "bComboSecondHitPending = false;",
                      "bComboSecondHitActive = false;", "LockedAttackDirection = FVector::ZeroVector;",
                      "Now + 0.35f", "AttackTellMarker->SetVisibility(false);"):
            self.assertIn(value, interrupt)
        self.assertLess(damage.index("if (!bBoss && ActualDamage > 0.f && Health > 0.f"),
                        damage.index("if (Health <= 0.0f) {"))
        for costly in ("TActorIterator<", "LineTrace", "Sweep"):
            self.assertNotIn(costly, interrupt)


    def test_runtime_modal_isolation_and_safe_recovery(self):
        tick = self.hero.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)", 1)[1].split(
            "void AMoonfallHeroPawn::SetupPlayerInputComponent", 1)[0]
        audit = tick.split("const bool bGameplay=", 1)[1].split("PerformanceAudit.Observe", 1)[0]
        sprint = tick.split("const bool bCanSprint =", 1)[1].split("if (bCanSprint", 1)[0]
        combo = tick.split("// Expire the visible combo stage", 1)[1].split("// Bounded camera impulse", 1)[0]
        for modal in ("bTalentWebOpen", "bResidentContextOpen", "FocusedResident.IsValid()",
                      "bCharacterStatsOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                      "bSpellBookOpen", "bQuestLogOpen"):
            self.assertIn(modal, audit)
            self.assertIn(modal, sprint)
            self.assertIn(modal, combo)
        for signature, end, commit in (
            ("void AMoonfallHeroPawn::MeleeAttack()", "void AMoonfallHeroPawn::BreakGuard()", "Stamina = FMath::Clamp(Stamina - Cost"),
            ("bool AMoonfallHeroPawn::TryCast(", "bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(", "Mana -= Costs[School] * Multiplier;"),
        ):
            action = self.hero.split(signature, 1)[1].split(end, 1)[0]
            for modal in ("bCharacterStatsOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                          "bSpellBookOpen", "bQuestLogOpen"):
                self.assertLess(action.index(modal), action.index(commit))
        self.assertIn("FMath::IsFinite(Health) && Health > 0.f && FMath::IsFinite(Mana)", tick)
        self.assertIn("FMath::IsFinite(Health) && Health > 0.f && !bSprinting", tick)
        for guard in ("FMath::IsFinite(RequestedSpeed)", "FMath::IsFinite(SprintAccelerationRate)",
                      "FMath::IsFinite(GetCharacterMovement()->MaxWalkSpeed)"):
            self.assertIn(guard, tick)
        self.assertNotIn("SetGamePaused(", tick)

    def test_xp_and_speed_reject_corrupted_inputs(self):
        xp = self.hero.split("void AMoonfallHeroPawn::AwardExperience(int32 Amount)", 1)[1].split(
            "int32 AMoonfallHeroPawn::RollEquipmentCode", 1)[0]
        for guard in ("Health > MaxHealth", "Mana < 0.f", "Mana > MaxMana"):
            self.assertLess(xp.index(guard), xp.index("Experience = FMath::Min"))
        speed = self.hero.split("float AMoonfallHeroPawn::GetEffectiveWalkSpeed() const", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetMight()", 1)[0]
        for guard in ("FMath::IsFinite(NormalWalkSpeed)", "FMath::IsFinite(Bonus)", "FMath::IsFinite(Speed)"):
            self.assertIn(guard, speed)


    def test_enemy_target_replacement_cancels_pending_attack(self):
        tick = self.enemy.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
        guard = tick.split("const bool bTargetChanged", 1)[1].split("// Reuse the existing AI update", 1)[0]
        for token in ("PreviousHero.Get() != Hero", "PreviousHero.IsStale()", "|| bTargetChanged",
                      "Hero->IsActorBeingDestroyed()", "Hero->GetActorLocation().ContainsNaN()",
                      "CancelDivineSignature();", "CommittedSwordAngle = -1;",
                      "WindupEndsAt = -1.f;", "BossWarningEndTime = -1.f;",
                      "bComboSecondHitPending = false;", "bComboSecondHitActive = false;",
                      "LockedCompanionTarget.Reset();", "bHasCachedNavigationWaypoint = false;",
                      "NextPathRefreshAt = 0.f;", "return;"):
            self.assertIn(token, guard)
        self.assertIn("!FMath::IsFinite(NextHeroCacheRefreshAt)", tick)
        self.assertIn("if (!FMath::IsFinite(NextAttackAt)) NextAttackAt = Now + 0.35f;", guard)
        for menu in ("bTalentWebOpen", "bInventoryOpen", "bAtlasOpen", "bOptionsOpen"):
            self.assertNotIn(menu, guard)


    def test_enemy_support_commitments_clear_on_interrupt(self):
        cancel = self.enemy.split("void AMoonfallEnemy::ClearCommittedSupportAction()", 1)[1].split(
            "void AMoonfallEnemy::ApplyPostureDamage", 1)[0]
        for token in ("bSupportCastCommitted=false;", "bSupportWardCommitted=false;",
                      "LockedSupportTarget.Reset();", "ClearCommittedSupportAction();"):
            self.assertIn(token, cancel)
        flinch = self.enemy.split("// Immediate ordinary-enemy flinch:", 1)[1].split(
            "if (Health <= 0.0f)", 1)[0]
        for token in ("ClearCommittedSupportAction();", "LockedCompanionTarget.Reset();",
                      "CommittedSwordAngle=-1;"):
            self.assertIn(token, flinch)

    def test_enemy_revalidates_combatants_after_callbacks(self):
        resolution = self.enemy.split("const auto CanContinueAttack=[&]()", 1)[1].split(
            "// Keep the enemy committed", 1)[0]
        for token in ("HasLiveEncounterParent()", "Hero->IsPlayerControlled()",
                      "Hero->GetWorld()==GetWorld()", "GetPlayerPawn(this,0)==Hero"):
            self.assertIn(token, resolution)
        for call in ("Hero->TryRewardPerfectDodge();", "OnPerfectDodged(DodgePressure);",
                     "OnPerfectParried(ParryStaggerSeconds);"):
            after = resolution.split(call, 1)[1]
            self.assertTrue(after.lstrip().startswith("if(!CanContinueAttack())return;"))
        followup = resolution.split("// The follow-up has its own tell", 1)[0]
        self.assertIn("if(!CanContinueAttack())", followup.rsplit("OnEnemyAttack();", 1)[1])

    def test_defeat_clears_pending_accessibility_and_modal_actions(self):
        defeat = self.hero.split("if (Health <= 0.f) {\n  ReleaseBackpackPointer();", 1)[1].split(
            "if (Health <= 0.f || !FMath::IsFinite(Health)", 1)[0]
        for token in ("CancelFishingWithFeedback();", "ClearMasterMenuFocus();",
                      "ControllerMoralityPressedAt=-1.0;", "bRuneSearchPress=false;",
                      "RunePrepBookmark.Clear();", "ResetStrongholdTravelSelection();",
                      "ConsumeMovementInputVector();", "ClearRingPointerDrag();"):
            self.assertIn(token, defeat)

    def test_inventory_remains_accessible_at_zero_health(self):
        inventory = self.hero.split("void AMoonfallHeroPawn::ToggleInventory()", 1)[1].split(
            "void AMoonfallHeroPawn::EquipSelectedInventoryItem()", 1)[0]
        self.assertLess(inventory.index("Health<0.f"), inventory.index("HandleMasterMenuShortcut"))
        self.assertNotIn("Health<=0.f", inventory.replace(" ", ""))
        self.assertIn("bResidentContextOpen||FocusedResident.IsValid()", inventory)
        self.assertIn("ConsumeMovementInputVector();", inventory)
        self.assertIn("bInventoryOpen = !bInventoryOpen;", inventory)
        self.assertIn("PC->bShowMouseCursor = bInventoryOpen;", inventory)

    def test_respawn_reentry_and_modal_input_are_guarded(self):
        respawn = self.hero.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1]
        self.assertLess(respawn.index("bRespawnInProgress"), respawn.index("LoadWorldProgress()"))
        self.assertLess(respawn.index("TGuardValue<bool> RespawnGuard"), respawn.index("LoadWorldProgress()"))
        for token in ("ConsumeMovementInputVector();", "ClearMasterMenuFocus();",
                      "ResetStrongholdTravelSelection();", "RunePrepBookmark.Clear();"):
            self.assertIn(token, respawn)

    def test_projectile_revalidates_before_damage(self):
        projectile = (SRC / "MoonfallEnemyProjectile.cpp").read_text().split(
            "void AMoonfallEnemyProjectile::ResolveHeroImpact", 1)[1]
        dodged = projectile.split("const bool bDodged=Hero->TryRewardPerfectDodge();", 1)[1].split(
            "if(bDodged)", 1)[0]
        for token in ("IsActorBeingDestroyed()", "Hero->IsPlayerControlled()", "!SourceAlive()"):
            self.assertIn(token, dodged)
        damage = projectile.split("Hero->ApplyMoonfallDamageFrom(Damage,ImpactPoint);", 1)[1]
        self.assertLess(damage.index("IsActorBeingDestroyed()"), damage.index("if(SourceAlive())"))

    def test_checkpoint_restore_guards_teleport_callbacks(self):
        load = self.hero.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split("\n}\n",1)[0]
        self.assertLess(load.index("TGuardValue<bool> LoadLifetimeGuard"), load.index("TeleportTo(SavedCheckpoint"))
        self.assertLess(load.index("if(!CanFinishRestore())return false;"), load.index("bPersistentSaveWritesBlocked = false;"))
        respawn = self.hero.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1]
        self.assertLess(respawn.index("TGuardValue<bool> FallbackLoadGuard"),respawn.index("TeleportTo(RespawnCheckpointLocation"))
        self.assertIn("GetWorld()!=FallbackWorld",respawn)

    def test_fast_travel_reentry_and_teleport_lifetime(self):
        travel = self.hero.split("bool AMoonfallHeroPawn::RequestStrongholdTravel()",1)[1].split(
            "void AMoonfallHeroPawn::ToggleAtlas()",1)[0]
        self.assertLess(travel.index("if(bStrongholdTravelInProgress||bRespawnInProgress)"),
                        travel.index("PendingStrongholdTravelZone=Zone"))
        self.assertLess(travel.index("TGuardValue<bool> TravelGuard"),travel.index("TeleportTo(Target"))
        after = travel.split("TeleportTo(Target,GetActorRotation(),false,false);",1)[1]
        self.assertLess(after.index("GetWorld()!=TravelWorld"),after.index("StopMovementImmediately()"))
        self.assertIn("if(bAtlasOpen&&!bOptionsOpen",after)
        self.assertIn("ConsumeMovementInputVector();",after)

    def test_swim_transition_revalidates_before_water_rewards_and_damage(self):
        tick=self.hero.split("void AMoonfallHeroPawn::Tick(float DeltaSeconds)",1)[1]
        swim=tick.split("OnSwimmingStateChanged(bWaterSwimming,bWaterSubmerged);",1)[1].split(
            "// Discover wrecks",1)[0]
        for token in ("GetWorld()!=SwimWorld","GetActorLocation()!=BeforeSwimEvent",
                      "GetCharacterMovement()->IsSwimming()", "WaterVerticalIntent=0;"):
            self.assertIn(token,swim)
        tonic=tick.split("MoonfallWaterRules::ShouldUseTonic",1)[0].rsplit("if (bPersistentSaveWritesBlocked",1)[1]
        self.assertIn("Health>0.f",tonic)
        drowning=tick.split("ApplyMoonfallDamage(MaxHealth * MoonfallWaterRules::DrowningHealthFraction);",1)[1].split(
            "const float SchoolScanNow",1)[0]
        self.assertIn("GetWorld()!=DrowningWorld",drowning)
        self.assertIn("Health<=0.f",drowning)

    def test_loot_identity_rolls_back_on_failed_pickup(self):
        collect=self.hero.split("bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl",1)[1].split(
            "bool AMoonfallHeroPawn::RegisterPersistentEquipmentDrops",1)[0]
        self.assertLess(collect.index("NextInventoryInstanceId>=MAX_int64"),collect.index("InventoryItemCodes.Add(ItemCode)"))
        self.assertEqual(collect.count("NextInventoryInstanceId=PreviousNextInstanceId;"),2)

    def test_restored_loot_uses_guarded_snapshot(self):
        restore=self.hero.split("void AMoonfallHeroPawn::RestorePendingWorldEquipmentDrops()",1)[1].split(
            "void AMoonfallHeroPawn::SpawnGroundEquipmentDrop",1)[0]
        self.assertLess(restore.index("TGuardValue<bool> RestoreLootGuard"),restore.index("Loot->Destroy();"))
        self.assertIn("const auto RestoreRecords=PendingWorldLoot;",restore)
        self.assertIn("if(!CanRestoreLoot())return;",restore)

    def test_enemy_retreat_clears_committed_attacks(self):
        retreat=self.enemy.split("TacticalRetreatUntil = Now + 2.f;",1)[1].split("OnShatterFinisher",1)[0]
        for token in ("ClearCommittedSupportAction();","LockedCompanionTarget.Reset();",
                      "CommittedSwordAngle=-1;","BossWarningEndTime=-1.f;"):
            self.assertIn(token,retreat)

    def test_defeat_rewards_revalidate_player_and_world(self):
        death=self.enemy.split("const auto CanRewardHero=[&]()",1)[1].split(
            "void AMoonfallEnemy::BeginFinisherDefeat",1)[0]
        for token in ("Hero->GetWorld()==RewardWorld","Hero->IsPlayerControlled()",
                      "GetPlayerPawn(this,0)==Hero","Hero->Health>0.f"):
            self.assertIn(token,death)
        self.assertGreaterEqual(death.count("if(!CanRewardHero())return;"),4)
        animation=self.enemy.split("void AMoonfallEnemy::TickDefeatAnimation",1)[1].split(
            "bool AMoonfallEnemy::HasLiveEncounterParent",1)[0]
        self.assertIn("DefeatAnimationOrigin.ContainsNaN()||Offset.ContainsNaN()",animation)
        self.assertIn("!IsValid(Body)",animation)

if __name__ == "__main__":
    unittest.main()
