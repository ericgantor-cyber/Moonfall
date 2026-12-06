#pragma once
#include "CoreMinimal.h"
#include "Containers/ArrayView.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
class AMoonfallArena;
class AMoonfallWorldNPC;
class AMoonfallHeroPawn;
class AMoonfallEnemy;
class UStaticMesh;
class UStaticMeshComponent;
#include "MoonfallSkillMastery.h"
#include "MoonfallUnrealGameMode.generated.h"

UENUM(BlueprintType)
enum class EMoonfallCompanionStance : uint8 { Follow, Hold, Passive };
UENUM(BlueprintType)
enum class EMoonfallCompanionRole : uint8 { Balanced, Protector, Striker };

// Thirty physical dungeons in six world regions. Geometry is spawned in small
// time-sliced batches; the GameMode never polls each dungeon every frame.
UCLASS()
class MOONFALLUNREAL_API AMoonfallUnrealGameMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 AMoonfallUnrealGameMode();
 // World-local preview ledger; never shared across PIE worlds or campaigns.
 MoonfallSkillMastery::State MasterySessionLedger{};
 bool bMasteryLedgerRestored=false;
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

 static constexpr int32 DungeonZoneCount = 6;
 static constexpr int32 DungeonsPerZone = 5;
 static constexpr int32 TotalDungeons = DungeonZoneCount * DungeonsPerZone;
 static constexpr float DungeonLaneSpacing = 1350.f;

 // Independent opt-outs for authored maps; legacy startup remains default-on.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|World")
 bool bSpawnLegacyArena = true;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|World")
 bool bGenerateDungeonWorld = true;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|World")
 bool bEnableLivingWorldPulse = true;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|World")
 bool bEnableReactiveRegionalDanger = true;
 UFUNCTION(BlueprintPure, Category="Moonfall|World")
 int32 GetRegionalDanger(int32 Region) const;
 // Default remains two layouts per timer pulse. Designers may tune startup
 // throughput without removing the elapsed-time or hard slot ceiling.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|World", meta=(ClampMin="1", ClampMax="8"))
 int32 DungeonLayoutsPerBatch = 2;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|World", meta=(ClampMin="0.5", ClampMax="12.0"))
 float DungeonBatchBudgetMs = 4.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|World")
 int32 ReadyDungeonCount = 0;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|World")
 void OnDungeonWorldReady(int32 ReadyCount);
 // Allows the atlas/quest system to locate a specific dungeon without
 // scanning every spawned actor or changing the existing save format.
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|World")
 bool GetDungeonEntranceTransform(int32 ZoneIndex, int32 DungeonIndex,
    FTransform& OutTransform) const;
 // Read-only HUD hint from the single cached ambient event. Never scans
 // all actors and never changes any player quest or world-save state.
 FString GetNearbyAmbientEventHint(const FVector& HeroLocation) const;
 bool CanOfferSupplyEscort(const AMoonfallWorldNPC* Trader) const;
 bool AcceptSupplyEscort(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Trader);
 bool IsSupplyEscortActive(const AMoonfallWorldNPC* Trader) const;
 // Lifecycle registration keeps late-spawned and designer-placed residents
 // participating in the living world without rescanning the entire map.
 AMoonfallWorldNPC* FindInnPantry(FName ResidentId,FName SettlementId) const;
 void RegisterLivingResident(AMoonfallWorldNPC* Resident);
 void UnregisterLivingResident(AMoonfallWorldNPC* Resident);
 // Transient spill incidents: at most one per settlement, bounded globally.
 void RecordInnSpill(FName Settlement,const FVector& Position,bool bDrink);
 bool GetInnSpill(FName Settlement,FVector& Position,bool& bDrink) const;
 bool ClaimInnSpill(FName Settlement,AMoonfallWorldNPC* Maid);
 bool HasInnSpillClaim(FName Settlement,const AMoonfallWorldNPC* Maid) const;
 void ReleaseInnSpill(FName Settlement,const AMoonfallWorldNPC* Maid);
 bool BeginInnSpillCleanup(FName Settlement,const AMoonfallWorldNPC* Maid);
 bool CleanInnSpill(FName Settlement,const AMoonfallWorldNPC* Maid);
 // Called only after a confirmed player-caused resident death commits.
 void PublishResidentKillWitnesses(const AMoonfallHeroPawn* Hero,const AMoonfallWorldNPC* Victim);
 // World-local single-player status; no persistent bounty or morality coupling.
 int32 GetWantedSeconds(const AMoonfallHeroPawn* Hero) const;
 bool HasGuardPursuitEvidence(const AMoonfallWorldNPC* Guard) const;
 int32 GetGuardStrikeWarningSeconds(const AMoonfallHeroPawn* Hero) const;
 // Modal entry invalidates pending warnings without clearing wanted evidence.
 void CancelGuardWarningForModalEntry(const AMoonfallHeroPawn* Hero);
 // Explicit local recruitment; only one registered trusted scout per world.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool RecruitLocalCompanion(AMoonfallHeroPawn* Hero, AMoonfallWorldNPC* Resident);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool SetLocalCompanionStance(AMoonfallHeroPawn* Hero, EMoonfallCompanionStance Stance);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool SetLocalCompanionRole(AMoonfallHeroPawn* Hero, EMoonfallCompanionRole Role);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool TrainLocalCompanionTalent(AMoonfallHeroPawn* Hero,int32 Node);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool ResetLocalCompanionTalents(AMoonfallHeroPawn* Hero);
 uint32 GetLocalCompanionTraining() const { return LocalCompanionTraining; }
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Companion")
 EMoonfallCompanionRole LocalCompanionRole=EMoonfallCompanionRole::Balanced;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool DismissLocalCompanion(AMoonfallHeroPawn* Hero);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool OrderCompanionMove(AMoonfallHeroPawn* Hero,FVector Destination);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool ReviveLocalCompanion(AMoonfallHeroPawn* Hero);
 UFUNCTION(BlueprintPure, Category="Moonfall|Companion")
 AMoonfallWorldNPC* GetLocalCompanion() const;
 const AMoonfallWorldNPC* GetLocalCompanionForHero(const AMoonfallHeroPawn* Hero) const;
 // Internal hit-time support; does not attack enemies or grant immunity.
 float ConsumeLocalCompanionCover(AMoonfallHeroPawn* Hero,float Damage,const FVector& Source);
 void ReportCompanionThreat(AMoonfallHeroPawn* Hero,AMoonfallEnemy* Enemy,float Now);
 AMoonfallWorldNPC* SelectCompanionCounterTarget(AMoonfallHeroPawn* Hero,AMoonfallEnemy* Enemy,float Now,float Range) const;
 void ResolveCompanionCounterAttack(AMoonfallHeroPawn* Hero,AMoonfallEnemy* Enemy,
      AMoonfallWorldNPC* Target,const FVector& Direction,float Damage,float Range);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Companion")
 bool ActivateLocalCompanionAbility(AMoonfallHeroPawn* Hero);
 float GetCompanionAbilityRemaining() const;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Companion")
 EMoonfallCompanionStance LocalCompanionStance=EMoonfallCompanionStance::Passive;

private:
 FTimerHandle DungeonSpawnTimer;
 int32 NextDungeonSlot = 0;
 int32 NextFailedDungeonRetry = 0;
 TArray<int32> FailedDungeonSlots;
 bool bDungeonStartupAuditComplete = false;
 bool bDungeonRecoveryAuditComplete = false;
 bool bDungeonStartupNotified = false;
 bool bDungeonStartupStopped = false;
 void AuditLiveDungeonSlots(bool bQueueMissing);
 // Tracks each slot once across authored, generated and audited layouts.
 TArray<uint8> ReadyDungeonSlots;
 void SetDungeonSlotReady(int32 Slot, bool bReady);
 void SpawnDungeonBatch();
 // One 4-second simulation pulse, no NPC Tick and no per-frame world scan.
 void PulseLivingWorld();
 FTimerHandle LivingWorldPulseTimer;
 int32 RegionalPressure[DungeonZoneCount]{};
 int32 RegionalBossVictories[DungeonZoneCount]{};
 bool bRegionalDangerReady=false;
 FTimerHandle FollowerPulseTimer;
 void PulseFollower();
 void TryRestoreCompanionParty(AMoonfallHeroPawn* Hero);
 void AttachCompanionParty(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Resident,int32 Stance,float Health);
 void SyncCompanionVitals(AMoonfallHeroPawn* Hero);
 int64 CompanionAbilityReadyUtc=0;
 TWeakObjectPtr<AMoonfallWorldNPC> ReturningCompanion;
 FVector OrderedFollowerDestination=FVector::ZeroVector;
 bool bFollowerMoveOrdered=false;
 float FollowerSeparatedAt=-1.f;
 float NextFollowerCatchupAt=-1.f;
 bool bLivingResidentCacheInitialized = false;
 TWeakObjectPtr<AMoonfallArena> LivingArena;
 TArray<TWeakObjectPtr<AMoonfallWorldNPC>> LivingResidents;
 // Optional shared puddle mesh, loaded once. Missing assets leave AI intact.
 UPROPERTY(Transient) TObjectPtr<UStaticMesh> InnSpillVisualMesh;
 UStaticMeshComponent* CreateInnSpillVisual(const FVector& Position,bool bDrink);
 void PruneInnSpills(double Now);
 struct FInnSpillIncident {
  FVector Position=FVector::ZeroVector;
  double ExpiresAt=0.0;
  bool bDrink=false;
  TWeakObjectPtr<UStaticMeshComponent> Visual;
  TWeakObjectPtr<AMoonfallWorldNPC> Cleaner;
  double ClaimUntil=0.0;
  double BestDistanceSq=0.0;
  double CleaningStartedAt=-1.0;
  TWeakObjectPtr<AMoonfallWorldNPC> StalledCleaner;
  double StalledUntil=0.0;
 };
 TMap<FName,FInnSpillIncident> InnSpills;
 // Round-robin slices 20 nearby residents every four seconds. Registers
 // more than one settlement without unbounded per-pulse NPC updates.
 int32 NextResidentPulseIndex = 0;
 // Reuse the existing resident pulse; no additional timer or actor scan.
 TWeakObjectPtr<AMoonfallWorldNPC> LocalCompanion;
 TWeakObjectPtr<AMoonfallHeroPawn> CompanionOwner;
 uint32 LocalCompanionTraining=0;
 float LastCompanionCoverAt=-1000.f;
 float LastCompanionStrikeAt=-1000.f;
 float CompanionAbilityReadyAt=-1000.f;
 float CompanionAbilityEndsAt=-1000.f;
 EMoonfallCompanionRole CompanionAbilityRole=EMoonfallCompanionRole::Balanced;
 bool CanReceiveCompanionAttack(const AMoonfallHeroPawn* Hero,const AMoonfallWorldNPC* Scout) const;
 TWeakObjectPtr<AMoonfallEnemy> CompanionThreat;
 float CompanionThreatAt=-1000.f;
 double CompanionLearnedThreatAt=-1.0;
 int32 CompanionLearnedThreatCount=0;
 void TryLocalCompanionStrike(AMoonfallHeroPawn* Hero,float Now);
 bool IsLocalCompanionOwner(const AMoonfallHeroPawn* Hero) const;
 int32 SocialSpeakerCursor = 0;
 int32 LastSocialCombatPhase = -1;
 int32 NextResidentCrimeSerial = 0;
 struct FPendingCrimeReport {
  TWeakObjectPtr<AMoonfallWorldNPC> Witness;
  FName RumorId=NAME_None;
  TWeakObjectPtr<const AMoonfallHeroPawn> Suspect;
  // Remember only the last failed recipient. Alternate candidates without extra traces.
  TWeakObjectPtr<AMoonfallWorldNPC> LastBlockedGuard;
 };
 TWeakObjectPtr<const AMoonfallHeroPawn> WantedSuspect;
 double WantedUntil=0.0;
 void RecordWantedEvidence(const AMoonfallHeroPawn* Hero,double ExpiresAt);
 TMap<FName,double> GuardPursuitExpiry;
 void RecordGuardPursuitEvidence(const AMoonfallHeroPawn* Hero,const AMoonfallWorldNPC* Guard,double ExpiresAt);
 bool TryAdvanceWantedGuard(AMoonfallWorldNPC* Guard,const AMoonfallHeroPawn* Hero,bool& bPursuitBudgetUsed);
 TWeakObjectPtr<AMoonfallWorldNPC> WarnedGuard;
 double GuardWarningAt=-1.0;
 double LastGuardStrikeAt=-1000.0;
 bool ResolveGuardConfrontation(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Guard);
 TArray<FPendingCrimeReport,TInlineAllocator<32>> PendingCrimeReports;
 void ProcessResidentCrimeReport(const AMoonfallHeroPawn* Hero);
 void ShareNearbyResidentRumor(TArrayView<const TWeakObjectPtr<AMoonfallWorldNPC>> Candidates);
 TWeakObjectPtr<AActor> ActiveAmbientEncounter;
 // World-pulse ownership prevents the sole active encounter despawning
 // during an open NPC conversation or an active nearby monster battle.
 float ActiveAmbientExpiresAt = -1.f;
 int32 ActiveSupplyRegion=INDEX_NONE;
 FVector ActiveSupplyDestination=FVector::ZeroVector;
 FVector ActiveBardDestination=FVector::ZeroVector;
 FName ActiveBardInn=NAME_None;
 FVector ActiveBardDeparture=FVector::ZeroVector;
 float ActiveBardVisitUntil=-1.f;
 TWeakObjectPtr<AMoonfallHeroPawn> SupplyEscortOwner;
 int32 SupplyEscortNearbySteps=0,SupplyEscortTotalSteps=0;
 float SupplyEscortLastNearbyAt=-1.f;
 float ActiveSupplyInitialDistance=0.f;
 float NextAmbientEncounterAt = 120.f;
 int32 LastAmbientEventPhase = -1;
};
