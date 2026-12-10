#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallEliteTactics.h"
#include "MoonfallSpellBook.h"
#include "MoonfallBossPhasePolicy.h"
#include "MoonfallDivineAbilities.h"
#include "MoonfallEnemy.generated.h"

class UTexture2D;
class UStaticMeshComponent;
class UStaticMesh;
class UInstancedStaticMeshComponent;
class UMoonfallActorRigComponent;
class AMoonfallHeroPawn;
class AMoonfallWorldNPC;
class UMaterialInstanceDynamic;
namespace MoonfallDivineCombatVisual { struct ParticlePose; }

// Read-only, normalized additive weights for authored animation graphs.
USTRUCT(BlueprintType)
struct MOONFALLUNREAL_API FMoonfallDivineBodyPose
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Brace = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Lift = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Reach = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float HeadTilt = 0.f;
};

USTRUCT(BlueprintType)
struct MOONFALLUNREAL_API FMoonfallDivineCombatPose
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") FName MoveId = NAME_None;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Charge = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Brace = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Reach = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Sweep = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Lift = 0.f;
};

UENUM(BlueprintType)
enum class EMoonfallDivineVisualOutcome : uint8
{
 None, ResolvedInside, ResolvedOutside, Interrupted
};

USTRUCT(BlueprintType)
struct MOONFALLUNREAL_API FMoonfallDivineRecoveryPose
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") FName MoveId = NAME_None;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") EMoonfallDivineVisualOutcome Outcome = EMoonfallDivineVisualOutcome::None;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Release = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Settle = 0.f;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") float Recoil = 0.f;
};

// One mutually exclusive animation layer for game-thread graph snapshots.
UENUM(BlueprintType)
enum class EMoonfallDivinePoseStage : uint8
{
 Neutral, Transformation, Anticipation, Recovery
};

USTRUCT(BlueprintType)
struct MOONFALLUNREAL_API FMoonfallDivinePoseSnapshot
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") EMoonfallDivinePoseStage Stage = EMoonfallDivinePoseStage::Neutral;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") FMoonfallDivineBodyPose Body;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") FMoonfallDivineCombatPose Combat;
 UPROPERTY(BlueprintReadOnly, Category="Boss|Divine|Presentation") FMoonfallDivineRecoveryPose Recovery;
};

UCLASS()
class MOONFALLUNREAL_API AMoonfallEnemy : public AActor
{
 GENERATED_BODY()
public:
 AMoonfallEnemy();
 // Optional cosmetic-only rig; native collision and combat are unchanged.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Character|Presentation")
 TObjectPtr<UMoonfallActorRigComponent> CharacterRig;
 virtual void Tick(float DeltaSeconds) override;
 virtual void BeginPlay() override;
 // Dungeon encounter level captured on first entry. Zero preserves ordinary world scaling.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Encounter")
 int32 EncounterLevelOverride = 0;
 // Spawn identity, not a boss ID or a permanent kill record.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Lunar")
 FText LunarHorrorTitle;
 // Stable origin for signature attacks, even when crossing a region boundary.
 int32 LunarHorrorRegion=INDEX_NONE;
 bool HasNamedLunarIdentity() const;
 int32 GetActiveLunarSignature(float Now) const;
 // Only used by explicitly tagged aquatic preview encounters.
 UPROPERTY(EditInstanceOnly, Category="Combat|Aquatic", meta=(ClampMin="0",ClampMax="5"))
 int32 AquaticProfileId = 0;
 // Cheap read-only check for UI/rig queries between scheduled AI ticks.
 bool HasCurrentCombatTarget() const;
 float GetAquaticWarningRemaining(float Now) const;
 bool IsWithinAquaticWarningEnvelope(float Now,const FVector& Target) const;
 int32 GetAquaticPhase() const;
 int32 GetAquaticCommittedMove() const { return AquaticCommittedMove; }
 void ApplyAquaticFrost(float Now);
 void ApplyAquaticStorm(float Now);
 float GetMaxHealthAtSpawn() const { return MaxHealthAtSpawn; }
 // Only valid inside the authoritative periodic damage transaction.
 int32 GetPeriodicExecutionSchool() const {return bPeriodicDamageHit?PeriodicExecutionSchool:INDEX_NONE;}
 MoonfallSpellBook::FStatusSnapshot GetElementalStatus(float Now) const;
 UPROPERTY(EditAnywhere, Category="Combat") float ChaseSpeed = 180.f;
 // -1: automatic native spawn, 0: standard, 1: aggressive, 2: flanker, 3: cautious.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Tactics", meta=(ClampMin="-1", ClampMax="3"))
 int32 TacticalPersonality = -1;
 UPROPERTY(EditAnywhere, Category="Combat") float AttackDamage = 8.f;
 UPROPERTY(EditAnywhere, Category="Combat") float AttackRange = 145.f;
 UPROPERTY(EditAnywhere, Category="Combat") float AttackCooldown = 1.3f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Presentation")
 bool bEnableProceduralAttackTell = true;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Presentation")
 UStaticMeshComponent* AttackTellMarker = nullptr;
 // Read-only cue for authored weapon/body VFX: 0 neutral, 1 blue, 2 red.
 UFUNCTION(BlueprintPure, Category="Combat|Presentation")
 int32 GetActiveDefenseCue(float Now) const;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat") bool bElite = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat") bool bBoss = false;
 // Short-lived guard memory; only elite non-boss enemies use it.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Sword") int32 SwordGuardAngle = -1;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Sword") float SwordGuardUntil = -1.f;
 // Spawn-initialized only: isolates attack slots between chambers of one dungeon.
 // -1 means no known chamber and must not join dungeon coordination.
 int32 DungeonChamberIndex = -1;
 TWeakObjectPtr<AMoonfallEnemy> EncounterBoss;
 bool HasLiveEncounterParent() const;
 // Generic dungeon-boss presentation only. Never replaces divine boss IDs.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Boss")
 FName DungeonBossFamily = NAME_None;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Boss")
 FText DungeonBossTitle;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Boss")
 int32 DungeonBossRank = 0;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Boss")
 void OnDungeonBossIdentityReady(FName FamilyId, FText Title, int32 Rank);
 // Fires once when a regional special warning actually begins. A Blueprint
 // can play a clear icon, sound, animation or controller cue for this move.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Boss")
 void OnDungeonBossAttackTelegraphed(FName FamilyId, FName MoveId, float WarningSeconds);
 // Read-only native HUD warning. Updated only when an attack is committed;
 // the existing warning deadline determines when this label is visible.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Boss")
 FText DungeonBossAttackLabel;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Boss")
 float DungeonBossAttackWarningDuration = 0.f;
 // Red: dodge-only (cannot block/parry). Blue: standard parryable boss strike.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Boss")
 bool bDungeonBossAttackDodgeOnly = false;
 // Humanoid enemy ancestry, not a divine boss identity or visual asset.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Race", meta=(ClampMin="0", ClampMax="11")) int32 RaceId = 0;
 UFUNCTION(BlueprintPure, Category="Combat|Race") FString GetRaceName() const;

 // Neutral by default; encounter designers may opt into elemental affinities.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Elements", meta=(ClampMin="-2000", ClampMax="3000")) int32 FlameResistanceBps = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Elements", meta=(ClampMin="-2000", ClampMax="3000")) int32 FrostResistanceBps = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Elements", meta=(ClampMin="-2000", ClampMax="3000")) int32 ArcaneResistanceBps = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Elements", meta=(ClampMin="-2000", ClampMax="3000")) int32 StormResistanceBps = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Elements", meta=(ClampMin="-2000", ClampMax="3000")) int32 NatureResistanceBps = 0;
 // Transient combat state; no save schema changes or per-enemy timers.
 MoonfallSpellBook::FElementMark ElementMark;
 // Apply bounded recovery only to ordinary enemy reaction targets.
 void DelayElementalRecovery(float Now,float Seconds){
  if(bBoss||bElite||!FMath::IsFinite(Now)||Now<0.f||!FMath::IsFinite(Seconds)
     ||Seconds<=0.f||Seconds>0.65f||!FMath::IsFinite(Now+Seconds))return;
  NextAttackAt=FMath::Max(FMath::IsFinite(NextAttackAt)?NextAttackAt:Now,Now+Seconds);
 }
 MoonfallSpellBook::ReactionId LastElementReaction=MoonfallSpellBook::ReactionId::None;
 float LastElementReactionUntil=-1.f;
 MoonfallSpellBook::ReactionId GetRecentElementReaction(float Now) const {
  return FMath::IsFinite(Health)&&Health>0.f&&FMath::IsFinite(Now)&&Now>=0.f
    &&FMath::IsFinite(LastElementReactionUntil)&&LastElementReactionUntil>Now
    &&LastElementReactionUntil-Now<=1.501f
    ?LastElementReaction:MoonfallSpellBook::ReactionId::None;
 }
 MoonfallSpellBook::FDebuffs ElementDebuffs;
 MoonfallSpellBook::FPeriodicState ElementPeriodic;
 TWeakObjectPtr<AMoonfallHeroPawn> ElementPeriodicSource;
 // Called only for native deferred dungeon spawns before BeginPlay.
 void InitializeRegionalAffinity(int32 Zone){
  FlameResistanceBps=MoonfallSpellBook::RegionalResistance(Zone,0,bElite,bBoss);
  FrostResistanceBps=MoonfallSpellBook::RegionalResistance(Zone,1,bElite,bBoss);
  ArcaneResistanceBps=MoonfallSpellBook::RegionalResistance(Zone,2,bElite,bBoss);
  StormResistanceBps=MoonfallSpellBook::RegionalResistance(Zone,4,bElite,bBoss);
  NatureResistanceBps=MoonfallSpellBook::RegionalResistance(Zone,5,bElite,bBoss);
 }
 int32 ElementalResistanceBps(int32 School) const {
  switch(School){
   case 0:return FlameResistanceBps;
   case 1:return FrostResistanceBps;
   case 2:return ArcaneResistanceBps;
   case 4:return StormResistanceBps;
   case 5:return NatureResistanceBps;
   default:return 0;
  }
 }

 // Divine world bosses are NPC encounters, never playable hero identities.
 // The exact source artwork is intentionally not recreated or modified here.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Divine") FName DivineBossId = NAME_None;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Divine") FText DivineBossTitle;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Divine") FName DivineBossRegion = NAME_None;
 // Optional read-only relic presentation. Does not grant an inventory item.
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Presentation") FText GetDivineRelicName() const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Presentation") FText GetDivineRelicStage() const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Presentation") float GetDivineRelicEnergy() const;
 // Adult Morvella only: an authored, armor-compatible morph alias is required.
 UPROPERTY(EditDefaultsOnly, Category="Boss|Divine|Presentation", meta=(ClampMin="0.0", ClampMax="1.0"))
 float MorvellaFullerBustWeight=0.75f;
 UFUNCTION(BlueprintCallable, Category="Boss|Divine|Presentation") bool RefreshMorvellaBodyStyle();
 // All registered gods know one another, even across separate encounters.
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Lore") bool KnowsDivineGod(FName OtherGodId) const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Lore") FText GetDivineRecognitionLine(FName OtherGodId) const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Lore") FText GetDivinePhaseRecognitionLine() const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Lore") FText GetDivinePhaseLoreForHero(const AMoonfallHeroPawn* Hero) const;
 bool IsConfirmedDivineDefeat() const;
 // Approved portrait path for boss UI and encounter Blueprints; never a player selection.
 UFUNCTION(BlueprintPure, Category="Boss|Divine") TSoftObjectPtr<UTexture2D> GetDivinePortrait() const;
 // Read-only committed signature; never predict a move from the current phase.
 UFUNCTION(BlueprintPure, Category="Boss|Divine") FName GetActiveDivineMove(float Now) const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine") bool IsDivineRelicSurgeActive(float Now) const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine") bool IsDivinePhaseTransition(float Now) const;
 // Sample on the game thread; blend authored additive poses only.
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Presentation") FMoonfallDivineBodyPose GetDivineBodyPose(bool bReduceMotion) const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Presentation") FMoonfallDivineCombatPose GetDivineCombatPose(bool bReduceMotion) const;
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Presentation") FMoonfallDivineRecoveryPose GetDivineRecoveryPose(bool bReduceMotion) const;
 // Preferred single game-thread query; copy to the animation instance before worker-thread evaluation.
 UFUNCTION(BlueprintPure, Category="Boss|Divine|Presentation") FMoonfallDivinePoseSnapshot GetDivinePoseSnapshot(bool bReduceMotion) const;
 // Optional Blueprint animation/VFX callbacks. No artwork or animation asset generated.
 UFUNCTION(BlueprintImplementableEvent, Category="Boss|Divine") void OnDivineAttackTelegraphed(FName MoveId, FVector TargetCenter, float Radius, float WarningSeconds);
 UFUNCTION(BlueprintImplementableEvent, Category="Boss|Divine") void OnDivineAttackResolved(FName MoveId, FVector TargetCenter, bool bHeroInsideMarker);
 UFUNCTION(BlueprintImplementableEvent, Category="Boss|Divine") void OnDivineAttackInterrupted(FName MoveId);
 // Optional presentation hook: use the original god art in derived Blueprints.
 UFUNCTION(BlueprintImplementableEvent, Category="Boss|Divine") void OnDivinePhaseEntered(FName BossId, int32 NewPhase, float RecoverySeconds);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat") int32 BossPhase = 1;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss") float BossMaxHealth = 0.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss") float BossWarningEndTime = -1.f;
 UFUNCTION(BlueprintImplementableEvent, Category="Combat") void OnHitFeedback(float Damage, float RemainingHealth);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat") void OnEnemyAttack();
 // Cosmetic contact outcome, independent of attack commitment and damage.
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Presentation")
 void OnEnemyContactResolved(FName Outcome,FName AttackKind,float ActualDamage,FVector ImpactPoint);
 void PublishEnemyContact(FName Outcome,FName AttackKind,float ActualDamage,FVector ImpactPoint,bool bRelicContact=false,int32 RelicProfile=0,FName GuardFeedback=NAME_None);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Ranged")
 void OnRangedAttackTelegraphed(FVector AimPoint,float WarningSeconds,bool bSpellcaster);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Ranged")
 void OnRangedProjectileFired(FVector MuzzlePoint,FVector AimPoint,bool bSpellcaster);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Ranged")
 void OnRangedProjectileResolved(bool bParried,bool bPerfectDodge);
 // Optional presentation hooks; no authored art or new timer required.
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Support")
 void OnSupportHealTelegraphed(FVector TargetPosition,float WarningSeconds);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Support")
 void OnSupportHealResolved(float RestoredHealth);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Support")
 void OnSupportWardTelegraphed(FVector TargetPosition,float WarningSeconds);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Support")
 void OnSupportWardResolved(bool bApplied);
 void NotifyRangedProjectileCountered(bool bPerfectDodge);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat") void OnEnemyDefeated(bool bKillingBlowWasShatter);
 // Animation/VFX hook: fires once per successful perfect parry, not every tick.
 UFUNCTION(BlueprintImplementableEvent, Category="Combat") void OnPerfectParried(float StaggerSeconds);
 // Enemy posture is independent of health. Pressure from parries and spells
 // opens a brief vulnerability window when the meter fills.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="1.0")) float MaxPosture = 100.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Posture") float Posture = 0.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0")) float ParryPostureDamage = 40.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0", ClampMax="100.0")) float PerfectDodgePostureDamage = 18.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0", ClampMax="2.0")) float PerfectDodgeRecoverySeconds = 0.5f;
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Posture") void OnPerfectDodged(float PosturePressure);
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0")) float SpellPostureScale = 0.3f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0")) float PostureRecoveryPerSecond = 9.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="1.0", ClampMax="3.0")) float BrokenPostureDamageMultiplier = 1.35f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Posture") float PostureBrokenUntil = -1.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Posture") bool bPostureFinisherAvailable = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="1.0", ClampMax="4.0")) float PostureFinisherDamageMultiplier = 1.8f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0", ClampMax="6.0")) float BossPostureBreakRecoverySeconds = 2.5f;
 // Bosses adapt after each broken stance; hard caps prevent runaway scaling.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0", ClampMax="0.5")) float BossPostureGrowthPerBreak = 0.12f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="1.0", ClampMax="3.0")) float BossPostureGrowthCap = 1.75f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Posture", meta=(ClampMin="0.0", ClampMax="5.0")) float PosturePressureRecoveryDelaySeconds = 3.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Posture") int32 PostureBreakCount = 0;
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Posture") void OnShatterFinisher(float DamageDealt);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Posture") void OnPostureBroken(float VulnerabilitySeconds);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Posture") void OnPostureChanged(float CurrentPosture, float MaximumPosture);
 // Optional animation cue for earned hits 4/8/12; no new asset required.
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Combo") void OnComboMilestone(int32 Stage);
 void RegisterComboMilestone(int32 Stage);
 UFUNCTION(BlueprintCallable, Category="Combat|Posture") void ApplyPostureDamage(float Amount);
 UFUNCTION(BlueprintImplementableEvent, Category="Boss") void OnBossPhaseChanged(int32 NewPhase);
 // Returns only a live, nearby hero-directed elite windup.
 int32 GetDirectionalWindup(float Now, const FVector& HeroPosition) const;
private:
 // Blueprint combat notifications are synchronous; never resolve nested hits or breaks.
 bool bResolvingDamage = false;
 bool bArcaneDispelHit=false;
 bool bPeriodicDamageHit=false;
 int32 PeriodicExecutionSchool=INDEX_NONE;
 bool bResolvingPosture = false;
 int32 CommittedSwordAngle = -1;
 void RefreshAttackTellMarker(float Now, bool bReduceMotion);
 // Weak presentation-only batch; never rotates the collision root.
 TWeakObjectPtr<UInstancedStaticMeshComponent> LunarHorrorCrest;
 void RefreshLunarHorrorPose(float Now,bool bReduceMotion);
 int32 CommittedLunarSignature=0;
 int32 CommittedLunarStage=0;
 // Weakly retain the current hero for crowded-world AI ticks; never own the pawn.
 TWeakObjectPtr<AMoonfallHeroPawn> CachedHero;
 uint32 CachedHeroCombatEpoch=0;
 float NextHeroCacheRefreshAt = 0.f;
 // Cosmetic resource polling only; never gates combat or AI updates.
 double NextResourceVisualRefreshAt = 0.0;
 float MaxHealthAtSpawn = 0.f;
 int32 SpawnBalanceLevel = 1;
 float BossPhaseMessageUntil = 0.f;
 float NextAttackAt = 0.f;
 float NextPathRefreshAt = 0.f;
 float NextBlockedRepathAt = 0.f;
 // Ordinary enemies remember the last visible hero location for a short time.
 float NextSightCheckAt = 0.f;
 float LastSawHeroAt = -100.f;
 // Investigate briefly after reaching the hero's last seen position.
 float InvestigationEndsAt = -1.f;
 // Maximum time to reach the last known player location.
 float SearchTravelEndsAt = -1.f;
 bool bCanSeeHero = false;
 FVector LastKnownHeroPosition = FVector::ZeroVector;
 // Home position for persistent dungeon patrol behavior.
 FVector DungeonHomePosition = FVector::ZeroVector;
 // Cooldown limits wall-escape sweeps when several enemies crowd a doorway.
 float NextObstacleSidestepAt = 0.f;
 int32 ObstacleSidestepCount = 0;
 // Reverse an unsuccessful combat wall-slide on the next cooldown.
 bool bReverseCombatWallSlide = false;
 // Brief tactical withdrawal for wounded elites, with a long re-use cooldown.
 float TacticalRetreatUntil = -1.f;
 float TacticalReengageUntil = -1.f;
 float NextTacticalRetreatAt = 0.f;
 bool bRetreatFlankLeft = false;
 FVector CachedWaypoint = FVector::ZeroVector;
 // World origin (0,0,0) is a valid NavMesh waypoint, not a cache sentinel.
 bool bHasCachedNavigationWaypoint = false;
 // Retain a failed route until the existing cached path refresh retries it.
 // This prevents direct pursuit into walls when NavMesh cannot find a route.
 bool bNavigationRouteUnavailable = false;
 FVector LockedAttackDirection = FVector::ZeroVector;
 FVector LockedRangedAimPoint = FVector::ZeroVector;
 TWeakObjectPtr<AMoonfallEnemy> LockedSupportTarget;
 bool bSupportCastCommitted=false;
 int32 SupportAttemptsUsed=0;
 int32 SupportHealsReceived=0;
 bool bSupportWardCommitted=false;
 int32 SupportWardsReceived=0;
 float SupportWardUntil=-1.f;
 float WindupEndsAt = -1.f;
 int32 AquaticCommittedMove = 0;
 int32 AquaticAttackSequence = 0;
 int32 AquaticAuthoredSlot=-1;
 float AquaticFrostUntil=-1.f;
 float AquaticStormReadyAt=-1.f;
 float AquaticResolvedRecoveryUntil=-1.f;
 float AquaticLastSeenAt=-1.f;
 FVector AquaticLastSeenPosition=FVector::ZeroVector;
 TWeakObjectPtr<AMoonfallWorldNPC> RecentCompanionAttacker;
 float RecentCompanionAttackerAt=-1000.f;
 TWeakObjectPtr<AMoonfallWorldNPC> LockedCompanionTarget;
 bool bCompanionAttackCommitted=false;
 // -1 by default; authored tag selects one deterministic guardian footprint.
 int32 ActiveGuardianFootprint = -1;
 FVector GuardianOrigin = FVector::ZeroVector;
 FVector GuardianTarget = FVector::ZeroVector;
 float HitReactionEndsAt = -1.f;
 float NextSwordReactionAt = -1.f;
 float PostureRecoveryStartsAt = 0.f;
 float BasePostureAtSpawn = 100.f;
 float NextPostureBreakAllowedAt = 0.f;
 float DefeatAnimationStartedAt = -100.f;
 FVector DefeatAnimationOrigin = FVector::ZeroVector;
 FRotator DefeatBodyRotation = FRotator::ZeroRotator;
 FVector DefeatBodyLocation = FVector::ZeroVector;
 float DefeatReleaseAt = -1.f;
 FRotator DefeatReleaseRotation = FRotator::ZeroRotator;
 FVector DefeatReleaseLocation = FVector::ZeroVector;
 int32 DefeatAnimationStyle = 1;
 bool bDefeatAnimationShatter = false;
 bool bFinisherRewardClaimed = false;
 int32 DefeatExecutionWeapon = INDEX_NONE;
 void TickDefeatAnimation(float DeltaSeconds);
 // One bounded counter-sweep opportunity after a successful elite parry.
 MoonfallEliteTactics::DefenseMemory LearnedDefense;
 float AdaptiveSweepReadyUntil = -1.f;
 float NextAdaptiveSweepAllowedAt = 0.f;
 int32 AttackSequence = 0;
 // Random basic boss attacks cannot repeat immediately, even after phase changes.
 int32 LastBossAttackPattern = -1;
 int32 LastRegionalBossSpecial = 0;
 MoonfallBossPhase::FBasicBag BossBasicBag;
 bool bComboSecondHitPending = false;
 bool bComboSecondHitActive = false;
 int32 BossSpecialMove = 0;
 // Distinct, telegraphed divine signatures use the standard damage pipeline.
 void CancelDivineSignature();
 void ClearCommittedSupportAction();
 void ShowDivineFootprint();
 void ClearDivineFootprint();
 UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> DivineFootprintMesh;
 void InitializeDivineOrnament();
 void RefreshDivineOrnament(const FMoonfallDivinePoseSnapshot* RenderSnapshot=nullptr);
 void RefreshDivineEmbers(bool bActive,bool bReduceMotion,const MoonfallDivineCombatVisual::ParticlePose* Choreography=nullptr);
 void RefreshDivineTrails(bool bActive,bool bReduceMotion,const MoonfallDivineCombatVisual::ParticlePose* Choreography=nullptr);
 UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> DivineTrails;
 bool bDivineTrailsCreationFailed=false;
 UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> DivineEmbers;
 bool bDivineEmbersCreationFailed=false;
 void InitializeDivineWings();
 void RefreshDivineFeathers(bool bActive,bool bReduceMotion,float DeltaSeconds);
 UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DivineFeatherL;
 UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DivineFeatherR;
 UPROPERTY(Transient) TObjectPtr<UStaticMesh> DivineFullWingL;
 UPROPERTY(Transient) TObjectPtr<UStaticMesh> DivineFullWingR;
 UPROPERTY(Transient) TObjectPtr<UStaticMesh> DivineCoreWingL;
 UPROPERTY(Transient) TObjectPtr<UStaticMesh> DivineCoreWingR;
 bool bDivineFeatherLoadAttempted=false;
 float DivineFeatherAngle=0.f;
 float DivineFeatherVelocity=0.f;
 void RefreshDivineWings(bool bEncounterActive,float DeltaSeconds=0.f,bool bReduceMotion=true,const FMoonfallDivinePoseSnapshot* RenderSnapshot=nullptr);
 UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DivineWings;
 UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DivineRightWing;
 int32 DisplayedDivineWingPhase = 0;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DivineWingGlow;
 int32 DivineWingGlowPhase = 0;
 UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DivineOrnament;
 int32 DisplayedDivineOrnamentPhase = 0;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DivineCrownGlow;
 bool bLastCrownAuraEnabled=false;
 bool bLastCrownFlameEnabled=false;
 // Ranged cast sight is cached and throttled, not traced on every AI tick.
 float NextDivineCastSightAt = 0.f;
 bool bDivineCastLineClear = false;
 bool bDivineSignatureActive = false;
 FName ActiveDivineMoveId = NAME_None;
 FName LastDivineVisualMove = NAME_None;
 EMoonfallDivineVisualOutcome LastDivineVisualOutcome = EMoonfallDivineVisualOutcome::None;
 float LastDivineVisualAt = -1.f;
 bool bLastDivineVisualRelicSurge=false;
 void ClearDivineRecoveryPose();
 void RecordDivineRecoveryPose(FName Move, EMoonfallDivineVisualOutcome Outcome, bool bRelicSurge);
 int32 DivineSignatureCastCount = 0;
 bool bCommittedRelicSurge=false;
 MoonfallDivineAbilities::Rotation DivineRotation;
 int32 CommittedDivineIndex=-1;
 FVector DivineSignatureCenter = FVector::ZeroVector;
 float DivineSignatureRadius = 0.f;
 float DivineSignatureInnerRadius = 0.f;
 MoonfallDivineAbilities::Shape DivineSignatureShape=MoonfallDivineAbilities::Shape::Radial;
 FVector DivineSignatureForward=FVector::ForwardVector;
 float CurrentWindup = 0.5f;
 float CurrentAttackMultiplier = 1.f;
 float CurrentAttackRangeMultiplier = 1.f;
public:
 UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Body;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat") float LastHitAmount = 0.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat") float LastHitTime = -10.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat") bool bLastHitWasShatter = false;
 // Fixed-size history preserves quick successive hits without spawning actors.
 static constexpr int32 DamageHistorySize = 4;
 struct FRecentDamageHit {
  float Amount = 0.f;
  float Time = -10.f;
  bool bShatter = false;
  bool bKillingBlow = false;
 };
 FRecentDamageHit DamageHistory[DamageHistorySize];
 int32 NextDamageHistorySlot = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat") float Health = 80.f;
 UFUNCTION(BlueprintCallable, Category="Combat") void BeginFinisherDefeat(int32 Style);
 void ReleaseFinisherDefeat();
 bool TryClaimFinisherReward();
 void SetFinisherDefeatWeapon(int32 WeaponStyle);
 UFUNCTION(BlueprintCallable, Category="Combat") void TakeSpellDamage(float Amount);
 // Native arcane primary hit; legacy Blueprint and melee APIs remain unchanged.
 void TakeArcaneDispelDamage(float Amount);
 // Melee resolves through the same bounded health, boss-phase, posture and loot pipeline.
 UFUNCTION(BlueprintCallable, Category="Combat") void TakeMeleeDamage(float Amount);
 // Confirmed sword hits only; no damage, displacement or boss phase changes.
 void NotifySwordHitReaction(int32 Angle,float AppliedDamage,bool bSecondary,bool bFinisher,bool bReduceMotion);
 UFUNCTION(BlueprintImplementableEvent, Category="Combat|Presentation")
 void OnDirectionalSwordReaction(int32 Angle,float AppliedDamage,bool bSecondary,bool bFinisher);
 // Nonlethal companion support uses the existing damage resolution.
 bool TryCompanionSupportStrike(float Amount);
 void RememberCompanionAttacker(AMoonfallWorldNPC* Scout,float Now);
 bool HasRecentCompanionAggression(const AMoonfallWorldNPC* Scout,float Now) const;
};
