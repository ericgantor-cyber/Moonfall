#pragma once
#include "CoreMinimal.h"
#include "Containers/ArrayView.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
class AMoonfallArena;
class AMoonfallWorldNPC;
class AMoonfallHeroPawn;
class AMoonfallEnemy;
#include "MoonfallSkillMastery.h"
#include "MoonfallLivingSimulation.h"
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
 int32 GetRegionalLunarCorruption(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World")
 int32 GetRegionalTradeStrain(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 int32 GetRegionalCivicDevelopment(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 int32 GetRegionalCivicReserves(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 int32 GetRegionalCivicHouseholdCapacity(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 int32 GetRegionalCivicHouseholds(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 TArray<FString> GetRegionalFamilyNames(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 TArray<FString> GetRegionalCivicLineages(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 int32 GetRegionalCivicGeneration(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 int32 GetRegionalCivicBusinesses(int32 Region) const;
 int32 GetCivicMarketLotKey(int32 Region,int32 Lot) const;
 FString GetCivicMarketLotLabel(int32 Region,int32 Lot) const;
 bool IsCivicMarketBroker(const AMoonfallWorldNPC* Resident,bool bRequireOpen=true) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 TArray<FString> GetRegionalCivicLivelihoods(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 int32 GetRegionalCivicBabies(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|World|Civic Growth")
 TArray<FString> GetRegionalCivicChildren(int32 Region) const;
 bool CaptureCivicGrowth(TArray<int32>& Records,TArray<int32>& FamilyHomes,TArray<int32>& Children,TArray<int32>& Lineages,TArray<int32>& Property) const;
 void RestoreCivicGrowth(const TArray<int32>& Records,const TArray<int32>& FamilyHomes,const TArray<int32>& Children,const TArray<int32>& Lineages,const TArray<int32>& Property,int32 Version,int64 SavedUtc,int64 NowUtc);
 void MarkCivicGrowthInitialized(){bCivicGrowthInitialized=true;}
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
 void NotifySupplyCaravanHit(const AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Trader);
 // Lifecycle registration keeps late-spawned and designer-placed residents
 // participating in the living world without rescanning the entire map.
 void RegisterLivingResident(AMoonfallWorldNPC* Resident);
 void UnregisterLivingResident(AMoonfallWorldNPC* Resident);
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
 void ResolveLunarIncursion(const AMoonfallEnemy* Enemy);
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
 int32 RegionalTradeStrain[DungeonZoneCount]{};
 int32 LastTradeRecoveryPhase=-1;
 // Fixed-size civic ledgers independent of pawn readiness; save via campaign checkpoint.
 bool bCivicGrowthInitialized=false;
 int32 RegionalCivicDevelopment[DungeonZoneCount]={20,20,20,20,20,20};
 int32 RegionalCivicReserves[DungeonZoneCount]={50,50,50,50,50,50};
 int32 RegionalCivicHouseholds[DungeonZoneCount]={4,4,4,4,4,4};
 MoonfallLivingSimulation::FCivicFamilies CivicFamilies=MoonfallLivingSimulation::SeedCivicFamilies(MoonfallLivingSimulation::FCivicNetwork{});
 int32 LastCivicGrowthPhase=-1;
 int32 RegionalBossVictories[DungeonZoneCount]{};
 // Transient snapshot of the restored profile; not a second save ledger.
 int32 RegionalLunarSeals=0;
 int32 RegionalLunarPaid=0;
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
 unsigned SocialPulsePhase = 0;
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
 TWeakObjectPtr<AMoonfallEnemy> ResolvedLunarIncursion;
 // World-pulse ownership prevents the sole active encounter despawning
 // during an open NPC conversation or an active nearby monster battle.
 float ActiveAmbientExpiresAt = -1.f;
 int32 ActiveSupplyRegion=INDEX_NONE;
 bool bActiveSupplyRelief=false;
 void ResolveFailedSupplyRoute();
 FVector ActiveSupplyDestination=FVector::ZeroVector;
 FVector ActiveSupplyVerifiedPosition=FVector::ZeroVector;
 TWeakObjectPtr<AMoonfallHeroPawn> SupplyEscortOwner;
 int32 SupplyEscortNearbySteps=0,SupplyEscortTotalSteps=0;
 float SupplyEscortLastNearbyAt=-1.f;
 float ActiveSupplyInitialDistance=0.f;
 int32 ActiveSupplyStalls=0;
 float NextAmbientEncounterAt = 120.f;
 int32 LastAmbientEventPhase = -1;
 int32 LastLunarIncursionCycle[DungeonZoneCount]={-1,-1,-1,-1,-1,-1};
 // Transient placement failure memory. No save fields or additional timers.
 int32 LastFailedRoadRegion=INDEX_NONE;
 int32 LastFailedRoadPhase=INDEX_NONE;
 float LastFailedRoadOffset=0.f;
};
