#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallDragonPopulationState.h"
#include "TimerManager.h"
#include "MoonfallIslandDragonRoost.generated.h"

class AMoonfallEnemy;
class UInstancedStaticMeshComponent;
class UTextRenderComponent;

// Dedicated dry-land encounter area for the expanded Deep Waters preview.
UCLASS()
class MOONFALLUNREAL_API AMoonfallIslandDragonRoost : public AActor {
 GENERATED_BODY()
public:
 AMoonfallIslandDragonRoost();
 virtual void OnConstruction(const FTransform& Transform) override;
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 void RecordDragonDefeat(AMoonfallEnemy* Enemy);
 UPROPERTY(VisibleAnywhere, Category="Moonfall|Dragons")
 TObjectPtr<UInstancedStaticMeshComponent> RoostFloors;
private:
 UPROPERTY() TObjectPtr<UTextRenderComponent> EntranceSign;
 UPROPERTY(Transient) TObjectPtr<AMoonfallEnemy> ActiveDragon;
 FMoonfallDragonPopulationState Population;
 FTimerHandle EncounterTimer;
 bool bWaitForDeparture=false;
 void UpdateEncounter();
};
