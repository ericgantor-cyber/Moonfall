#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoonfallDungeonLayout.generated.h"

class AMoonfallHeroPawn;
class AMoonfallGroundLoot;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;

// Authored, connected 14-room dungeon inside the continuous world.
// No ticking actors, scene transitions, automated enemies, or loot claims.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallDungeonLayout : public AActor
{
 GENERATED_BODY()
public:
 AMoonfallDungeonLayout();
 virtual void OnConstruction(const FTransform& Transform) override;
 virtual void BeginPlay() override;
 // Optional explicit return shortcut after the local boss has been defeated.
 bool IsReturnShortcutTarget(const UPrimitiveComponent* Component) const;
 bool TryReturnShortcut(AMoonfallHeroPawn* Hero);

 static constexpr int32 ChamberCount = 14;
 static constexpr float ChamberLength = 1200.f;
 static constexpr float ChamberWidth = 900.f;

 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Moonfall|Dungeon")
 int32 ZoneIndex = 0;
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Moonfall|Dungeon")
 int32 DungeonIndex = 0;
 // Per-dungeon difficulty bounds; defaults keep the current level scaling.
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|Difficulty",
   meta=(ClampMin="1", ClampMax="100"))
 int32 MinimumDungeonLevel = 1;
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|Difficulty",
   meta=(ClampMin="1", ClampMax="100"))
 int32 MaximumDungeonLevel = 100;
 // Readable from the dungeon HUD. Zero means nobody has entered yet.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Difficulty")
 int32 LockedEncounterLevel = 0;
 // Dungeon-only deterministic 25% bonus encounter roll. Exactly three
 // group sizes (5..11) are planned on success; no open-world bonus spawns.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Bonus")
 bool bBonusEncounterRolled = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Bonus")
 bool bBonusEncounterActive = false;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Bonus")
 int32 GetBonusGroupSize(int32 GroupIndex) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Bonus")
 int32 GetBonusGroupChamber(int32 GroupIndex) const;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Bonus")
 void OnBonusEncounterPlanned(bool bTriggered, int32 Group1Size, int32 Group2Size, int32 Group3Size);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Bonus")
 void OnBonusGroupSpawned(int32 GroupIndex, int32 ChamberIndex, int32 EnemyCount);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon")
 UInstancedStaticMeshComponent* Floors;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon")
 UInstancedStaticMeshComponent* Walls;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon")
 UBoxComponent* EntranceTrigger;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon")
 UBoxComponent* FinalChamberTrigger;

 // Index 0 entrance, 1 combat, 2 treasure, 3 shrine, 4 puzzle,
 // 5 hazard, 6 final boss. Interior triggers announce only; they do not
 // spawn enemies or grant loot automatically.
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|Rooms")
 int32 LayoutSeed = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Dungeon|Rooms")
 bool bRandomizeChambers = true;
 // Generated lanes have a verified design spacing; custom maps opt in explicitly.
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Moonfall|Dungeon|Rooms")
 bool bEnableCacheAlcove = false;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Rooms")
 int32 GetEffectiveLayoutSeed() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Randomizer")
 int32 GetRandomizedHazardChamber(int32 HazardIndex) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Rooms")
 int32 GetChamberType(int32 ChamberIndex) const;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Rooms")
 void OnChamberEntered(AMoonfallHeroPawn* Hero, int32 ChamberIndex, int32 ChamberType);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Rooms")
 TArray<TObjectPtr<UBoxComponent>> ChamberTriggers;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Rooms")
 UInstancedStaticMeshComponent* HazardPlates;
 // Optional visual-only wall crowns, separate from collision and hazard plates.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Art")
 UInstancedStaticMeshComponent* WallCrownArt;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Art")
 UInstancedStaticMeshComponent* ChamberCrystalArt;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Art")
 UInstancedStaticMeshComponent* BossTotemArt;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Art")
 UInstancedStaticMeshComponent* TreasureUrnArt;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Art")
 UInstancedStaticMeshComponent* ShrineFocusArt;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Dungeon|Art")
 bool bEnableWallCrownArt = true;

 // Spawn only upon entering combat chambers, never in startup waves.
 // Up to six regular enemies per combat room; elite encounters remain special.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Dungeon|Combat",
   meta=(ClampMin="5", ClampMax="6"))
 int32 EnemiesPerCombatChamber = 6;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Combat")
 void OnChamberEncounterSpawned(AMoonfallHeroPawn* Hero, int32 ChamberIndex,
   int32 SpawnedCount, bool bEliteEncounter);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Treasure")
 void OnDungeonTreasureSpawned(AMoonfallHeroPawn* Hero, int32 ChamberIndex, int32 ItemCode);
 // Shrine rooms restore a percentage of live maximum health and mana once
 // per dungeon actor lifetime. A value of 35 restores 35% of that resource.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Dungeon|Rewards",
   meta=(ClampMin="0.0", ClampMax="100.0", DisplayName="Shrine Mana Restore (%)"))
 float ShrineManaRestore = 35.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Dungeon|Rewards",
   meta=(ClampMin="0.0", ClampMax="100.0", DisplayName="Shrine Health Restore (%)"))
 float ShrineHealthRestore = 35.f;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Rewards")
 void OnShrineActivated(AMoonfallHeroPawn* Hero, int32 ChamberIndex);
 // Three pawn-only side-alcove traps. The 360-unit center route stays safe.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Hazards")
 UBoxComponent* HazardTriggerA;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Hazards")
 UBoxComponent* HazardTriggerB;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Hazards")
 UBoxComponent* HazardTriggerC;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Dungeon|Hazards",
   meta=(ClampMin="0.0", ClampMax="100.0"))
 float HazardDamage = 12.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Dungeon|Hazards",
   meta=(ClampMin="0.5", ClampMax="20.0"))
 float HazardCooldownSeconds = 2.f;

 // Entering the last chamber starts one native regional boss encounter.
 // Victory is handled by the existing enemy death/XP/ground-loot pipeline.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Boss")
 void OnDungeonBossSpawned(AMoonfallHeroPawn* Hero, int32 Zone, int32 Dungeon);
 // Final-room entry does not count as a kill and grants no reward.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon")
 void OnFinalChamberEntered(AMoonfallHeroPawn* Hero);

private:
 // One runtime snapshot per physical dungeon: later chambers keep first-entry difficulty.
 // This is session-local; it does not change the existing save format.
 int32 GetOrLockEncounterLevel(const AMoonfallHeroPawn* Hero);
 void PlanBonusEncounter();
 int32 BonusGroupSizes[3] = {0, 0, 0};
 int32 BonusGroupChambers[3] = {INDEX_NONE, INDEX_NONE, INDEX_NONE};
 // Each of the three one-shot groups can retry on a later room overlap if
 // collision blocks the full pack; retries never double-spawn a completed group.
 uint8 SpawnedBonusGroupsMask = 0;
 bool TrySpawnBonusGroup(AMoonfallHeroPawn* Hero, int32 ChamberIndex);
 float NextHazardDamageAt = -1.f;
 // Last valid overlap clock tracks backward time jumps.
 float LastHazardObservedTime = -1.f;
 UFUNCTION()
 void HandleHazardOverlap(UPrimitiveComponent* Overlapped, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult& SweepResult);
 uint16 EnteredChambersMask = 0;
 int32 SpawnedEncounterCount = 0;
 TWeakObjectPtr<AMoonfallGroundLoot> SpawnedTreasure[ChamberCount];
 bool SpawnTreasureChamber(AMoonfallHeroPawn* Hero, int32 ChamberIndex, bool bHiddenCache=false);
 // One optional side cache in an existing puzzle chamber; no new save slots.
 UPROPERTY()
 UBoxComponent* HiddenCacheTrigger=nullptr;
 UPROPERTY()
 UBoxComponent* CacheSealTrigger=nullptr;
 UPROPERTY()
 UBoxComponent* CacheRuneTrigger=nullptr;
 bool bCacheRuneAwakened=false;
 UPROPERTY()
 UBoxComponent* CacheEchoRuneTrigger=nullptr;
 bool bCacheEchoRuneRequired=false;
 bool bCacheEchoRuneAwakened=false;
 UPROPERTY()
 UBoxComponent* CachePlateTrigger=nullptr;
 UPROPERTY()
 UStaticMeshComponent* CachePlateVisual=nullptr;
 bool bCachePlateRequired=false;
 bool bCachePlatePressed=false;
 bool bCacheSealActivated=false;
 UPROPERTY()
 UStaticMeshComponent* CacheStoneDoor=nullptr;
 UPROPERTY()
 UBoxComponent* CacheDoorApproach=nullptr;
 void OpenCacheStoneDoor();
 UPROPERTY()
 UStaticMeshComponent* ReturnShortcutMarker=nullptr;
 void AdvanceCacheDoorOpening();
 FTimerHandle CacheDoorOpeningTimer;
 int32 CacheDoorOpeningStep=0;
 bool bCacheDoorReleased=false;
 FVector CacheDoorClosedLocation=FVector::ZeroVector;
 int32 HiddenCacheChamber=INDEX_NONE;
 int32 FindHiddenCacheChamber() const;
 UFUNCTION()
 void HandleHiddenCacheOverlap(UPrimitiveComponent* Overlapped, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult& SweepResult);
 bool RestoreChamberVitals(AMoonfallHeroPawn* Hero, int32 ChamberIndex);
 bool StartCombatChamber(AMoonfallHeroPawn* Hero, int32 ChamberIndex);
 bool StartFinalBossChamber(AMoonfallHeroPawn* Hero);
 bool bFinalChamberNotified = false;
 void BuildHazardChambers(int32 OutChambers[3]) const;
 UFUNCTION()
 void HandleChamberOverlap(UPrimitiveComponent* Overlapped, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult& SweepResult);
 UFUNCTION()
 void HandleEntrance(UPrimitiveComponent* Overlapped, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult& SweepResult);
 UFUNCTION()
 void HandleFinalChamber(UPrimitiveComponent* Overlapped, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult& SweepResult);
};
