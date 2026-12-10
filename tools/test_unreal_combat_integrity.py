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

    def test_support_commitments_cancel_with_interrupted_attacks(self):
        clear = self.enemy.split("void AMoonfallEnemy::ClearCommittedSupportAction()", 1)[1].split(
            "void AMoonfallEnemy::CancelDivineSignature()", 1)[0]
        for state in ("bSupportCastCommitted=false;", "bSupportWardCommitted=false;", "LockedSupportTarget.Reset();"):
            self.assertIn(state, clear)
        divine = self.enemy.split("void AMoonfallEnemy::CancelDivineSignature()", 1)[1].split(
            "void AMoonfallEnemy::ApplyPostureDamage", 1)[0]
        self.assertLess(divine.index("ClearCommittedSupportAction();"), divine.index("if (!bDivineSignatureActive)"))
        retreat = self.enemy.split("TacticalRetreatUntil = Now + 2.f;", 1)[1].split("if (bShatterFinisher", 1)[0]
        flinch = self.enemy.split("// Immediate ordinary-enemy flinch", 1)[1].split("if (Health <= 0.0f)", 1)[0]
        for action in (retreat, flinch):
            self.assertLess(action.index("ClearCommittedSupportAction();"), action.index("WindupEndsAt = -1.f;"))
            self.assertIn("LockedCompanionTarget.Reset();", action)
            self.assertIn("CommittedSwordAngle=-1;", action)

    def test_posture_and_defeat_callbacks_revalidate_lifetime(self):
        posture = self.enemy.split("void AMoonfallEnemy::ApplyPostureDamage", 1)[1].split(
            "void AMoonfallEnemy::RegisterComboMilestone", 1)[0]
        guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;"
        self.assertTrue(posture.split("CancelDivineSignature();", 1)[1].lstrip().startswith(guard))
        self.assertTrue(posture.rsplit("OnPostureChanged(Posture, MaxPosture);", 1)[1].lstrip().startswith(guard))
        defeat = self.enemy.split("void AMoonfallEnemy::TickDefeatAnimation", 1)[1].split(
            "bool AMoonfallEnemy::HasLiveEncounterParent", 1)[0]
        self.assertNotIn("SetActorLocation(", defeat)
        self.assertNotIn("SetRelativeScale3D(", defeat)
        self.assertLess(defeat.index("(DefeatBodyLocation+Offset).ContainsNaN()"), defeat.index("Body->SetRelativeRotation(Pose);"))
        self.assertTrue(defeat.split("Body->SetRelativeRotation(Pose);", 1)[1].lstrip().startswith(
            "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!IsValid(Body))return;"))
        self.assertIn("Body->SetRelativeLocation(DefeatBodyLocation+Offset);", defeat)

    def test_resolved_enemy_attack_revalidates_after_callbacks(self):
        resolution = self.enemy.split("const auto CanContinueResolvedAttack=[&]()",1)[1].split(
            "// Keep the enemy committed to a telegraphed strike",1)[0]
        for token in ("ResolvedAttackWorld", "!ResolvedAttackWorld->IsPaused()", "HasLiveEncounterParent()",
                      "BossPhase==ResolvedOpenerPhase", "WindupEndsAt<0.f", "Hero->IsPlayerControlled()",
                      "CachedHero.Get()==Hero", "UGameplayStatics::GetPlayerPawn(this,0)==Hero"):
            self.assertIn(token, resolution)
        for call in ("Hero->TryRewardPerfectDodge();", "Hero->RegisterDodgeExecutionOpening(this);",
                     "ApplyPostureDamage(DodgePressure);", "OnPerfectDodged(DodgePressure);",
                     "Hero->ApplyMoonfallDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ActualDamage,bRelicContact,RelicProfile,&GuardFeedback));",
                     "ApplyPostureDamage(FMath::Max(0.f, ParryPostureDamage));",
                     "OnPerfectParried(ParryStaggerSeconds);", "OnEnemyAttack();"):
            self.assertTrue(resolution.split(call,1)[1].lstrip().startswith(
                "if(!CanContinueResolvedAttack())return;"), call)

    def test_melee_and_aquatic_contact_uses_measured_damage(self):
        for method, delegate in (("ApplyMoonfallDodgeOnlyDamageFromMeasured", "ApplyMoonfallDodgeOnlyDamageFrom"),
                                 ("ApplyDirectionalSwordDamageFromMeasured", "ApplyDirectionalSwordDamageFrom")):
            wrapper=self.hero.split("bool AMoonfallHeroPawn::"+method+"(",1)[1].split("\\n}",1)[0]
            self.assertIn("ActualDamage=0.f;",wrapper)
            self.assertIn("ResultGuard(PendingIncomingDamageResult,&ActualDamage)",wrapper)
            self.assertIn("return "+delegate+"(",wrapper)
        for label in ("Melee", "Aquatic"):
            contact=self.enemy.split('FName(TEXT("'+label+'")),Outcome==MoonfallAttackOutcome::EResult::Hit?ActualDamage:0.f',1)
            self.assertEqual(len(contact),2)
        self.assertIn("Classify(true,bParried,bPerfectDodge,ActualDamage)",self.enemy)
        self.assertIn("Classify(true,bParried,false,ActualDamage)",self.enemy)
        self.assertIn("else if(MoonfallAttackOutcome::MayPlayHitSound(Outcome))OnEnemyAttack();",self.enemy)
        self.assertIn("if(CanPublishAquaticContact()&&GetNetMode()!=NM_DedicatedServer",self.enemy)
        self.assertIn("ApplyMoonfallDodgeOnlyDamageFromMeasured(Move.Damage, Position, ActualDamage)",self.enemy)

    def test_unreached_attacks_publish_only_cosmetic_outcomes(self):
        aquatic=self.enemy.split("// Only a resolved out-of-envelope move is a miss.",1)[1].split(
            "return;",1)[0]
        self.assertIn('UnreachedOutcome(false,false)))),FName(TEXT("Aquatic")),0.f,Position',aquatic)
        self.assertNotIn("ApplyMoonfallDamage",aquatic)
        melee=self.enemy.split("} else if(CanContinueResolvedAttack()&&GetNetMode()!=NM_DedicatedServer&&!SightHit.ImpactPoint.ContainsNaN())",1)[1].split(
            "// Synchronous damage/presentation callbacks",1)[0]
        self.assertIn('UnreachedOutcome(true,true)))),FName(TEXT("Melee")),0.f,SightHit.ImpactPoint',melee)
        self.assertIn('UnreachedOutcome(false,false)))),FName(TEXT("Melee")),0.f,MissOrigin',melee)
        self.assertEqual(melee.count("if(!CanContinueResolvedAttack())return;"),2)
        self.assertNotIn("ApplyMoonfallDamage",melee)
        self.assertNotIn("OnEnemyAttack();",melee)

    def test_enemy_contact_audio_and_fx_share_one_local_budget(self):
        feedback=self.hero.split("void AMoonfallHeroPawn::TryPlayEnemyContactFeedback(",1)[1].split(
            "void AMoonfallHeroPawn::TryPlayPlayerMeleeFeedback(",1)[0]
        shared=self.hero.split("void AMoonfallHeroPawn::TryPlayCombatImpactSound(",1)[1].split(
            "void AMoonfallHeroPawn::TryPlayEnemyContactFeedback(",1)[0]
        for token in ("IsLocallyControlled()", "NM_DedicatedServer", "FMath::Square(2200.0)", "bReduceMotion"):
            self.assertIn(token,feedback)
        for token in ("EnemyImpactAttenuation.Get()", "EnemyImpactConcurrency.Get()",
                      "MayPlayPrioritizedImpactSound(Now,LastEnemyImpactSoundAt,LastImportantEnemyImpactSoundAt,bImportant)"):
            self.assertIn(token,shared)
        self.assertLess(shared.index("LastEnemyImpactSoundAt=Now;"),shared.index("PlaySoundAtLocation("))
        self.assertLess(shared.index("if(bImportant)LastImportantEnemyImpactSoundAt=Now;"),shared.index("PlaySoundAtLocation("))
        self.assertIn('const bool bImportant=Outcome==FName(TEXT("Hit"))||Outcome==FName(TEXT("Parry"))||Outcome==FName(TEXT("Dodge"))',feedback)
        self.assertIn('||Outcome==FName(TEXT("Guard"))||Outcome==FName(TEXT("GuardBreak"));',feedback)
        self.assertIn("TryPlayBoundedSpellFX(Effect->Get(),Point,MoonfallImpactFeedback::RelicContactScale(bRelicContact,",feedback)
        self.assertIn("FeedbackEpoch!=SpellFXEpoch",feedback)
        self.assertIn("const bool bRelicContact=bDivineSignatureActive&&bCommittedRelicSurge;",self.enemy)
        self.assertIn("HeroPosition,bRelicContact,RelicProfile,GuardFeedback);",self.enemy)
        self.assertIn("Viewer->TryPlayEnemyContactFeedback(Outcome,ImpactPoint,bRelicContact,RelicProfile,GuardFeedback);",self.enemy)
        self.assertIn("bImportant?EnemyImpactLifetime:EnemyAmbientImpactLifetime",feedback)
        self.assertNotIn("SpawnSystemAtLocation(",feedback)
        self.assertIn("if(bPublishingEnemyContactFeedback||",feedback)
        self.assertLess(feedback.index("TGuardValue<bool> FeedbackGuard"),feedback.index("TryPlayCombatImpactSound("))
        self.assertLess(feedback.index("TryPlayCombatImpactSound("),feedback.index("AllowEnemyImpactVisual("))
        self.assertLess(feedback.index("AllowEnemyImpactVisual("),feedback.index("EnemyImpactEffects.Find("))
        self.assertIn("UseRelicContactAudio(bRelicContact,bHit,bDefended)",feedback)
        self.assertIn('FString(TEXT("Relic."))+Outcome.ToString()',feedback)
        self.assertIn("Variant&&IsValid(Variant->Get())",feedback)
        self.assertIn("RelicFallbackPitch(bRelicContact,bHit,bDefended,bHasRelicVariant)",feedback)
        self.assertEqual(feedback.count("TryPlayCombatImpactSound("),1)
        self.assertIn("RelicProfileName(RelicProfile)",feedback)
        self.assertLess(feedback.index("EnemyImpactSounds.Find(RelicKey)"),feedback.index("EnemyImpactSounds.Find(IndividualKey)"))
        self.assertLess(feedback.index("EnemyImpactEffects.Find(Outcome)"),feedback.index("EnemyImpactEffects.Find(RelicKey)"))
        self.assertLess(feedback.index("EnemyImpactEffects.Find(RelicKey)"),feedback.index("EnemyImpactEffects.Find(IndividualKey)"))
        self.assertEqual(feedback.count("TryPlayBoundedSpellFX("),1)
        self.assertLess(feedback.index("EnemyImpactSounds.Find(Outcome)"),feedback.index("EnemyImpactSounds.Find(RelicKey)"))

        self.assertIn("FVector::DistSquared(GetActorLocation(),Point)",feedback)
        respawn=self.hero.split("// Presentation state is transient, including forced or failed respawns.",1)[1]
        self.assertLess(respawn.index("LastEnemyImpactSoundAt=-100.f;"),respawn.index("ClearActiveSpellFX();"))
        self.assertLess(respawn.index("LastImportantEnemyImpactSoundAt=-100.f;"),respawn.index("ClearActiveSpellFX();"))
        pool=self.hero.split("bool AMoonfallHeroPawn::TryPlayBoundedSpellFX(",1)[1].split(
            "void AMoonfallHeroPawn::ClearActiveSpellFX(",1)[0]
        self.assertLess(pool.index("ActiveSpellImpactFX.RemoveAtSwap(I);"),pool.index("AllowSharedImpactFX("))
        self.assertLess(pool.index("AllowSharedImpactFX("),pool.index("SpawnSystemAtLocation("))
        self.assertIn("if(Entry.bAmbientContact)++AmbientCount;",pool)
        self.assertIn("Entry.bAmbientContact=bAmbientContact;",pool)
        self.assertIn("GetWorld()!=SpawnWorld",pool)
        self.assertIn("FX->GetWorld()!=SpawnWorld",pool)
        self.assertIn("SpawnWorld->IsPaused()",pool)
        self.assertLess(pool.index("FX->GetWorld()!=SpawnWorld"),pool.index("SpawnWorld->GetTimerManager().SetTimer("))
        self.assertIn("SafeImpactLifetime(LifetimeSeconds)",pool)
        self.assertIn("}),CleanupDelay,false);",pool)
        publish=self.enemy.split("void AMoonfallEnemy::PublishEnemyContact(",1)[1].split(
            "void AMoonfallEnemy::TakeMeleeDamage",1)[0]
        self.assertLess(publish.index("OnEnemyContactResolved("),publish.index("Viewer->TryPlayEnemyContactFeedback("))
        self.assertIn("UGameplayStatics::GetPlayerPawn(this,0)!=Viewer.Get()",publish)
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        self.assertEqual(projectile.count("Viewer->TryPlayEnemyContactFeedback("),4)
        self.assertIn("ApplyMoonfallDamageFromMeasured(Damage,DamageSource,ActualDamage,false,0,&GuardFeedback)",projectile)
        self.assertIn("ImpactPoint,false,0,GuardFeedback);",projectile)
        self.assertIn("ApplyMoonfallDamageFromMeasured(Move.Damage, Position, ActualDamage,false,0,&GuardFeedback)",self.enemy)
        self.assertIn("Target,false,0,GuardFeedback);",self.enemy)
        self.assertIn('const FName FallbackOutcome=bUseGuard?Outcome:NAME_None;',feedback)
        self.assertLess(feedback.index("if(bUseGuard)Outcome=GuardFeedback;"),feedback.index("EnemyImpactSounds.Find(Outcome)"))
        self.assertIn("FName(TEXT(\"Cover\")),Hit.ImpactPoint",projectile)
        self.assertIn("FName(TEXT(\"Miss\")),EndPoint",projectile)

    def test_player_melee_native_cues_share_budget_and_use_measured_damage(self):
        player=self.hero.split("void AMoonfallHeroPawn::TryPlayPlayerMeleeFeedback(",1)[1].split(
            "bool AMoonfallHeroPawn::TryPlayPlayerSpellFeedback(",1)[0]
        for token in ("MeleeCue(Damage,Angle", "EMeleeCue::None", "TryPlayCombatImpactSound(",
                      "TryPlayBoundedSpellFX(", "bReduceMotion", "FeedbackEpoch!=SpellFXEpoch",
                      "PlayerMeleeImpactSounds.Find(Fallback)", "PlayerMeleeImpactEffects.Find(Fallback)"):
            self.assertIn(token,player)
        self.assertNotIn("PlaySoundAtLocation(",player)
        self.assertNotIn("SpawnSystemAtLocation(",player)
        self.assertIn("float CueDamage=bEmitSwordImpact?Dealt:0.f;",self.hero)
        self.assertIn("if(CueDamage<=0.f&&FMath::IsFinite(SideDealt))",self.hero)
        self.assertIn("ContactFeedbackEpoch==SpellFXEpoch&&CueDamage>0.f",self.hero)
        self.assertIn("TryPlayPlayerMeleeFeedback(Angle,ConfirmedPoint,Applied",self.hero)

    def test_spell_contact_variants_use_paid_actual_outcomes(self):
        cast=self.hero.split("bool AMoonfallHeroPawn::TryCast(",1)[1].split(
            "bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(",1)[0]
        self.assertLess(cast.index("Mana -= Costs[School] * Multiplier;"),cast.index("TryPlayPlayerSpellFeedback("))
        self.assertIn("ResolvedHealing=FMath::IsFinite(Health)",cast)
        self.assertIn("CastFeedbackEpoch==SpellFXEpoch",cast)
        self.assertIn("!bPlayedSpellVariant && ResolvedImpactDamage > 0.f",cast)
        self.assertEqual(cast.count("TryPlayPlayerSpellFeedback("),2)
        player=self.hero.split("bool AMoonfallHeroPawn::TryPlayPlayerSpellFeedback(",1)[1].split(
            "bool AMoonfallHeroPawn::TryPlayBoundedSpellFX(",1)[0]
        for token in ("SpellCue(School,Amount", "ESpellCue::None", "TryPlayCombatImpactSound(",
                      "TryPlayBoundedSpellFX(", "bReduceMotion", "FeedbackEpoch!=SpellFXEpoch",
                      "PlayerSpellContactSounds.Find(Fallback)", "PlayerSpellContactEffects.Find(Fallback)"):
            self.assertIn(token,player)
        self.assertNotIn("PlaySoundAtLocation(",player)
        self.assertNotIn("SpawnSystemAtLocation(",player)

    def test_execution_contact_shares_audio_and_vfx_budget(self):
        shared=self.hero.split("void AMoonfallHeroPawn::TryPlayCombatImpactSound(",1)[1].split(
            "void AMoonfallHeroPawn::TryPlayEnemyContactFeedback(",1)[0]
        self.assertIn("MayPlayExecutionImpactSound(Now,LastEnemyImpactSoundAt)",shared)
        self.assertIn("ValidImpactAudio(Volume,Pitch)",shared)
        self.assertIn("if(!bExecution&&!bHasMix)return;",shared)
        execution=self.hero.split("void AMoonfallHeroPawn::PlayExecutionImpactCue(",1)[1].split(
            "void AMoonfallHeroPawn::CancelExecutionPresentation(",1)[0]
        self.assertIn("if(bExecutionImpactPlayed)return;",execution)
        self.assertIn("FinisherImpactVolume,",execution)
        self.assertIn("TryPlayCombatImpactSound(Sound,ContactPoint,true",execution)
        self.assertIn("TryPlayBoundedSpellFX(Effect->Get(),ContactPoint",execution)
        self.assertIn("ContactFXEpoch!=SpellFXEpoch",execution)
        self.assertLess(execution.index("OnExecutionContact("),execution.index("TryPlayCombatImpactSound("))
        self.assertNotIn("PlaySoundAtLocation(",execution)
        self.assertNotIn("SpawnSystemAtLocation(",execution)

    def test_guard_feedback_is_confirmed_and_post_transaction(self):
        damage=self.hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)",1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()",1)[0]
        self.assertIn("ConfirmedBlocked=ArmoredDamage-DamageAfterGuard;",damage)
        self.assertEqual(damage.count("bConfirmedGuardBreak=true;"),2)
        self.assertIn("GuardCue(ConfirmedBlocked,bPerfectParry,bConfirmedGuardBreak)",damage)
        self.assertIn("DefensePoint,bRelicContact,RelicProfile);",damage)
        consume="bPendingIncomingRelicContact=false;"
        self.assertLess(damage.index("const bool bRelicContact=bPendingIncomingRelicContact;"),damage.index(consume))
        self.assertLess(damage.index(consume),damage.index("OnGuardImpact("))
        self.assertLess(damage.index("PendingIncomingRelicProfile=0;"),damage.index("OnGuardImpact("))
        self.assertLess(damage.index(consume),damage.index("BreakGuard();"))
        wrapper=self.hero.split("bool AMoonfallHeroPawn::ApplyMoonfallDamageFromMeasured(",1)[1].split("\n}",1)[0]
        self.assertIn("TGuardValue<bool> RelicGuard(bPendingIncomingRelicContact,bRelicContact);",wrapper)
        self.assertLess(wrapper.index("RelicGuard("),wrapper.index("return ApplyMoonfallDamageFrom("))
        self.assertIn("ActualDamage,bRelicContact,RelicProfile,&GuardFeedback));",self.enemy)
        self.assertIn("DefenseEpoch==SpellFXEpoch",damage)
        self.assertIn("IsCombatLifecycleCurrent(DefenseCombatEpoch)",damage)
        self.assertIn("Hero->IsCombatLifecycleCurrent(ResolvedCombatEpoch)",self.enemy)
        self.assertIn("Hero->IsCombatLifecycleCurrent(ContactEpoch)",self.enemy)
        self.assertIn("Viewer->IsCombatLifecycleCurrent(ContactEpoch)",self.enemy)
        self.assertIn("++CombatLifecycleEpoch;",self.hero)
        self.assertLess(damage.index("PendingIncomingGuardFeedback=nullptr;"),damage.index("OnGuardImpact("))
        self.assertIn("if(GuardFeedbackResult)*GuardFeedbackResult=FName(",damage)
        self.assertIn("else TryPlayEnemyContactFeedback(",damage)
        self.assertIn("ActualDamage,&GuardFeedback)",self.enemy)
        self.assertIn("const bool bUseGuard=",self.hero)
        self.assertIn('FallbackOutcome==FName(TEXT("Hit"))',self.hero)

        self.assertLess(damage.index("Health = FMath::Max(0.f, Health - DamageAfterGuard);"),
                        damage.index("TryPlayEnemyContactFeedback("))
        self.assertLess(damage.index("OnHealthChanged(Health, MaxHealth);"),
                        damage.index("TryPlayEnemyContactFeedback("))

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
        miss = melee.split("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld()\n     || !Enemy->HasLiveEncounterParent() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {", 1)[1].split("\n }", 1)[0]
        invalid = melee.split("if (!FMath::IsFinite(Damage) || Damage <= 0.f) {", 1)[1].split("\n }", 1)[0]
        for branch in (miss, invalid):
            self.assertIn("ResetMeleeHitCombo();", branch)
            self.assertIn("OnMeleeSwing(CurrentSwordAngle, false);", branch)
        self.assertIn("if (bConnected) {", melee)
        absorbed = melee.split("} else {\n  // Fully absorbed strikes cannot retain a powered combo.", 1)[1]
        self.assertIn("ResetMeleeHitCombo();", absorbed)
        self.assertLess(melee.index("Stamina = FMath::Clamp(Stamina - Cost"),
                        melee.index("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld()\n     || !Enemy->HasLiveEncounterParent() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {"))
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
        for state in ("bCharacterProfessionsPageOpen", "bWorldProgressLoadInProgress",
                      "bWorldProgressSaveInProgress"):
            self.assertIn(state, audit)
            self.assertIn(state, combo)
        for guard in ("ComboTarget->IsActorBeingDestroyed()", "ComboTarget->GetWorld()!=GetWorld()"):
            self.assertLess(combo.index("!IsValid(ComboTarget)"), combo.index(guard))
            self.assertLess(combo.index(guard), combo.index("ComboTarget->Health"))
        movement = tick.split("TickPlayerPhysique(SafeTimerDelta,bSprinting);", 1)[1]
        lifetime = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;"
        self.assertTrue(movement.lstrip().startswith(lifetime))
        for after in movement.split("BreakGuard();")[1:3]:
            self.assertTrue(after.lstrip().startswith(lifetime))
        self.assertIn("if (IsValid(GetCharacterMovement()))", movement)
        camera = tick.split("// Bounded camera impulse", 1)[1].split("// Mana regenerates", 1)[0]
        self.assertIn("const bool bHasCamera=IsValid(CameraBoom);", camera)
        self.assertIn("bHasCamera && FMath::IsFinite(CameraBoom->TargetArmLength)", camera)
        self.assertIn("if(bHasCamera)CameraBoom->TargetArmLength=CameraFrame.Distance;", camera)
        self.assertLess(camera.index("IsValid(CameraBoom)"), camera.index("CameraBoom->TargetArmLength"))
        self.assertLess(camera.index("if (bReduceMotion ||"), camera.index("AdvanceCamera("))
        self.assertIn("ImpactCameraOffset = 0.f;", camera.split("if (bReduceMotion ||", 1)[1].split("}", 1)[0])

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
        self.assertIn("Hero->GetWorld()!=GetWorld()", guard)
        self.assertIn("CachedHeroCombatEpoch!=TargetCombatEpoch",guard)
        self.assertIn("CachedHeroCombatEpoch=TargetCombatEpoch;",guard)
        self.assertIn("!Hero->IsCombatLifecycleCurrent(TargetCombatEpoch)",guard)
        self.assertLess(guard.index("WindupEndsAt=-1.f;"),guard.index("CancelDivineSignature();"))
        self.assertLess(guard.index("BossWarningEndTime=-1.f;"),guard.index("CancelDivineSignature();"))
        for state in ("LockedRangedAimPoint=FVector::ZeroVector;", "ActiveGuardianFootprint=-1;",
                      "AquaticResolvedRecoveryUntil=-1.f;"):
            self.assertIn(state,guard)
        self.assertIn("const uint32 ContactEpoch=TargetCombatEpoch;",tick)
        self.assertIn("const uint32 ResolvedCombatEpoch=TargetCombatEpoch;",tick)
        self.assertIn("CachedHeroCombatEpoch=IsValid(Player)?Player->GetCombatLifecycleEpoch():0;",self.enemy)
        self.assertLess(guard.index("!IsValid(Hero)"), guard.index("Hero->GetWorld()!=GetWorld()"))
        self.assertIn("if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()) return;", tick)
        self.assertIn("const auto VisualGod=bBoss&&bVisualEligible&&!DivineBossId.IsNone()", tick)
        self.assertIn(":MoonfallDivineAbilities::God::None;", tick)
        self.assertIn("!FMath::IsFinite(NextResourceVisualRefreshAt)", tick)
        self.assertIn("if (!FMath::IsFinite(NextAttackAt)) NextAttackAt = Now + 0.35f;", guard)
        for menu in ("bTalentWebOpen", "bInventoryOpen", "bAtlasOpen", "bOptionsOpen"):
            self.assertNotIn(menu, guard)


    def test_attack_warning_queries_reject_stale_target_lifecycle(self):
        live = self.enemy.split("bool AMoonfallEnemy::HasCurrentCombatTarget() const",1)[1].split("\n}",1)[0]
        for token in ("CachedHero.Get()", "Hero->GetWorld()==GetWorld()", "Hero->IsPlayerControlled()",
                      "Hero->IsCombatLifecycleCurrent(CachedHeroCombatEpoch)"):
            self.assertIn(token,live)
        for method in ("GetActiveDefenseCue", "GetAquaticWarningRemaining", "GetActiveDivineMove",
                       "GetDivineRecoveryPose", "GetDivinePoseSnapshot", "RefreshAttackTellMarker"):
            body=self.enemy.split("AMoonfallEnemy::"+method+"(",1)[1].split("\n}",1)[0]
            self.assertIn("HasCurrentCombatTarget()",body)
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("WarningRemaining > 0.f && Boss->HasCurrentCombatTarget()",hud)


    def test_dodge_revalidates_after_finisher_cancellation(self):
        dodge=self.hero.split("void AMoonfallHeroPawn::Dodge()",1)[1].split("\n}\n",1)[0]
        cancel=dodge.index("CancelExecutionPresentation();")
        spend=dodge.index("Stamina = FMath::Clamp(Stamina - DodgeStaminaCost")
        for capture in ("DodgeWorld=GetWorld()", "DodgeController=GetController()",
                        "DodgeEpoch=GetCombatLifecycleEpoch()"):
            self.assertLess(dodge.index(capture),cancel)
        after=dodge[cancel:spend]
        for guard in ("GetWorld()!=DodgeWorld.Get()", "GetController()!=DodgeController.Get()",
                      "!IsCombatLifecycleCurrent(DodgeEpoch)", "GetWorld()->IsPaused()",
                      "IsFinisherPresentationBlocked()", "GetCharacterMovement()->IsSwimming()",
                      "bWorldProgressSaveInProgress", "Stamina<DodgeStaminaCost",
                      "!FMath::IsFinite(DodgeCooldown)", "!FMath::IsFinite(DodgeLaunchSpeed)"):
            self.assertIn(guard,after)
        self.assertLess(spend,dodge.index("LaunchCharacter("))


if __name__ == "__main__":
    unittest.main()
