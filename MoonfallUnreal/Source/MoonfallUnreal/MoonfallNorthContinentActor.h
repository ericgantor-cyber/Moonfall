#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallDragonPopulationState.h"
#include "TimerManager.h"
#include "MoonfallNorthContinentActor.generated.h"
class USceneComponent;
class UInstancedStaticMeshComponent;
class UTextRenderComponent;
class AMoonfallEnemy;
class AMoonfallWorldNPC;

// Optional editor-placeable one-piece connected Northern Expanse greybox.
// Optional dragon actors spawn only in the isolated preview game mode.
// No travel teleporters, level streaming or campaign save changes.
// Place in a separate authored UE5 test map, away from the legacy arena.
UCLASS()
class MOONFALLUNREAL_API AMoonfallNorthContinentActor : public AActor {
 GENERATED_BODY()
public:
 AMoonfallNorthContinentActor();
 virtual void OnConstruction(const FTransform& Transform) override;
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 // Preview-only lair pads and encounters, off by default for existing maps.
 UPROPERTY(EditAnywhere, Category="Moonfall|Dragon Preview")
 bool bEnableDragonLairs=false;
 // Separate Hellforge encounter sandbox; never changes the campaign or Northern map.
 UPROPERTY(EditAnywhere, Category="Moonfall|Dragon Preview")
 bool bHellforgePreview=false;
 UPROPERTY(VisibleAnywhere, Category="Moonfall|Dragon Preview")
 TObjectPtr<UInstancedStaticMeshComponent> DragonLairFloors;
 UPROPERTY(VisibleAnywhere, Category="Moonfall|Dragon Preview")
 TObjectPtr<UInstancedStaticMeshComponent> DragonLairRuins;
 UPROPERTY(VisibleAnywhere, Category="Moonfall|Dragon Preview")
 TArray<TObjectPtr<UTextRenderComponent>> DragonLairSigns;
 UPROPERTY(Transient)
 TArray<TObjectPtr<AMoonfallEnemy>> PreviewDragons;
 UPROPERTY(Transient)
 TArray<TObjectPtr<AMoonfallWorldNPC>> PreviewDragonWardens;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> ProvincePads;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> ProvinceRoads;
 // Decorative only. Distinct province landmarks must not block roads/navmesh.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> ProvinceLandmarks;
 // Nine optional nonblocking biome surface overlays, each individually tinted.
 // They never replace or change the existing collision-enabled roads/pads.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TArray<TObjectPtr<UInstancedStaticMeshComponent>> BiomeSurfaceOverlays;

 // Turn off to compare the original greybox or if authored materials replace it.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableBiomeSurfacePreview=true;
 // One nonblocking region/hub sign per province, generated in editor.
 // Names identify built locations, never hidden quest or divine lore.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TArray<TObjectPtr<UTextRenderComponent>> ProvinceSigns;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableRoadDirections=true;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TArray<TObjectPtr<UTextRenderComponent>> RoadDirectionSigns;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Northern Expanse")
 FVector GetProvinceCenterWorldLocation(int32 ProvinceIndex) const;
 void RecordPopulationDragonDefeat(AMoonfallEnemy* Enemy);
private:
 void UpdatePopulationDragons();
 FMoonfallDragonPopulationState PopulationState;
 FTimerHandle PopulationTimer;
 UPROPERTY(Transient) TArray<TObjectPtr<AMoonfallEnemy>> PopulationDragons;
 bool bPopulationWaitForDeparture[10]={};
};
