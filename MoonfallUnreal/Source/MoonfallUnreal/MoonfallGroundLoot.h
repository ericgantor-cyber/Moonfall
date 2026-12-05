#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoonfallGroundLoot.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UTextRenderComponent;

UCLASS()
class MOONFALLUNREAL_API AMoonfallGroundLoot : public AActor
{
 GENERATED_BODY()
public:
 AMoonfallGroundLoot();
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 void InitializeLoot(int32 InItemCode);
 // Validated dungeon coordinates bind pickup to the persisted V9 claim.
 void InitializeDungeonReward(int32 Zone, int32 Dungeon, int32 Chamber);
 // Verify that the write-once reward identity really belongs to this chamber.
 bool HasDungeonRewardIdentity(int32 Zone, int32 Dungeon, int32 Chamber) const {
  return ItemCode > 0 && !bCollected && !IsActorBeingDestroyed()
    && !PersistentDropId.IsValid() && RewardZone == Zone
    && RewardDungeon == Dungeon && RewardChamber == Chamber;
 }
 int32 GetItemCode() const { return ItemCode; }
 void SetPersistentDropId(const FGuid& InId);
 const FGuid& GetPersistentDropId() const { return PersistentDropId; }
 bool TryCollect();
private:
 UPROPERTY(VisibleAnywhere) USceneComponent* SceneRoot;
 UPROPERTY(VisibleAnywhere) UStaticMeshComponent* PickupMesh;
 // Optional imported production assets. Missing packages retain existing visuals.
 UPROPERTY() UStaticMesh* ProductionSword = nullptr;
 UPROPERTY() UStaticMesh* ProductionCuirass = nullptr;
 UPROPERTY() UStaticMesh* ProductionAmulet = nullptr;
 UPROPERTY() UStaticMesh* ProductionHelm = nullptr;
 UPROPERTY() UStaticMesh* ProductionShield = nullptr;
 // Distinct sword, cuirass and amulet silhouettes. Components are created once,
 // with no per-frame tick, extra loot actors, or gameplay collisions.
 UPROPERTY(VisibleAnywhere) UStaticMeshComponent* PickupDetailA;
 UPROPERTY(VisibleAnywhere) UStaticMeshComponent* PickupDetailB;
 UPROPERTY(VisibleAnywhere) UStaticMeshComponent* RarityBeacon;
 UPROPERTY(VisibleAnywhere) UTextRenderComponent* ItemLabel;
 UPROPERTY(VisibleAnywhere) int32 ItemCode = 0;
 int32 RewardZone = INDEX_NONE;
 int32 RewardDungeon = INDEX_NONE;
 int32 RewardChamber = INDEX_NONE;
 FGuid PersistentDropId;
 bool bCollected = false;
 FTimerHandle RevealTimer;
 double RevealStartedAt=-1.0;
 FVector RevealRest[3];
 void StartLootReveal();
 void AnimateLootReveal();
 void StopLootReveal();
};
