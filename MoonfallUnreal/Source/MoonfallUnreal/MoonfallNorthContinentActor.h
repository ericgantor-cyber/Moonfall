#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallNorthContinentActor.generated.h"
class USceneComponent;
class UInstancedStaticMeshComponent;
class UTextRenderComponent;
class UProceduralMeshComponent;

// Optional editor-placeable one-piece connected Northern Expanse greybox.
// No combat actors, travel teleporters, level streaming or save changes.
// Place in a separate authored UE5 test map, away from the legacy arena.
UCLASS()
class MOONFALLUNREAL_API AMoonfallNorthContinentActor : public AActor {
 GENERATED_BODY()
public:
 AMoonfallNorthContinentActor();
 virtual void OnConstruction(const FTransform& Transform) override;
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
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableReferenceScenery=false;
 // Decorative relief only: existing walkable pads and roads remain flat.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableReferenceRelief=false;
 // Opt-in shallow walkable terrain for the two reference provinces.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableReferenceTerrain=false;
 // Quadruple the footprint without increasing triangle count.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bExpandReferenceTerrain=false;
 // Extend expanded terrain and connecting strips to all nine provinces.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableAllProvinceTerrain=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UProceduralMeshComponent> ReferenceTerrain;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> CoastalReliefPreview;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> WoodlandReliefPreview;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> CoastalRockPreview;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> AutumnTreePreview;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> AutumnCanopyPreview;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> CoastalScrubPreview;
 // Independent material/mesh groups for provinces 2 through 8.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TArray<TObjectPtr<UInstancedStaticMeshComponent>> RegionalSceneryPreview;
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
};
