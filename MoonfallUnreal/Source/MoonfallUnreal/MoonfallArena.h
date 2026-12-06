#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallDragonPopulationSubsystem.h"
#include "TimerManager.h"
#include "MoonfallArena.generated.h"
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UTextRenderComponent;
class UPointLightComponent;
class UDirectionalLightComponent;
class AMoonfallHeroPawn;
class AMoonfallEnemy;
class AMoonfallWorldNPC;
UCLASS()
class MOONFALLUNREAL_API AMoonfallArena : public AActor {
 GENERATED_BODY()
public:
 AMoonfallArena();
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 // The public 30-entrance road uses one instanced mesh instead of
 // thirty individually ticking mesh actors.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|World")
 UInstancedStaticMeshComponent* DungeonRoad;
 // Six connected regional stopovers, built with instancing and no Tick.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|World|Waystations")
 UInstancedStaticMeshComponent* RegionalWaystationFloors;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|World|Waystations")
 UInstancedStaticMeshComponent* RegionalWaystationRuins;
 UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> RegionalWaystationSigns;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|World|Waystations")
 bool bEnableRegionalWaystations = true;
 UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> DungeonZoneSigns;
 // Nonblocking starter directions share the same no-Tick text approach as zone signs.
 UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> SanctuaryGuideSigns;
 // Visual-only instanced gothic architecture: no additional collision or Tick.
 UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> SanctuaryGothicDetails;
 UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> SanctuaryMoonstoneDetails;
 UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> SanctuaryMoonLights;
 // Six distinct roadside landmarks plus localized weather lighting.
 UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> RegionLandmarkDetails;
 UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> RegionWeatherLights;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|World")
 bool bEnableRegionalLandmarks = true;
 // Existing four-second world pulse updates nearby settlement architecture.
 void UpdateWaystationWelfare(const AMoonfallHeroPawn* Hero);
 UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> WaystationWelfareSigns;
 int32 AppliedWaystationWelfare[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 int32 AppliedWaystationOutpost[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 void UpdateRegionWeather(float WorldTime,double CelestialTime=0.0);
 void UpdateCelestialGlobalLighting(double CelestialTime);
 // A unique movable directional light must also carry the MoonfallCelestial actor tag.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|World|Lighting")
 bool bEnableCelestialGlobalLighting = true;
 int32 LastRegionWeatherPhase = -1;
 int32 LastRegionalCelestialHour = -1;
 int32 AppliedRegionWeather[6] = {INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE};
 // Artist-facing opt-out. Doesn't affect the physical shrine or world routes.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Starting Zone")
 bool bEnableSanctuaryAtmosphere = true;
 // Keeps the new-player sanctuary on the same continuous world map.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Starting Zone")
 bool bEnableStartingSanctuary = true;
 FVector GetStartingSanctuaryLocation() const;
 // Optional dedicated adult Pip Hearthfoot character Blueprint; other residents remain native.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|World|Residents")
 TSubclassOf<AMoonfallWorldNPC> CrossroadsInnkeeperClass;
 // Per-resident visual classes allow unique innkeepers without replacing any shared NPC asset.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|World|Residents")
 TMap<FName,TSubclassOf<AMoonfallWorldNPC>> RegionalInnkeeperClasses;
 UPROPERTY(EditAnywhere, Category="Dungeon") int32 EnemyCount = 5;
 // NAME_None keeps the previous combined showcase. Select one god per arena
 // by setting this to z_void_reaper or nyra_eclipse_queen in the editor.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Divine") FName FeaturedDivineBossId = NAME_None;
 // Campaign-only regional dragon roosts; separate from preview hunt saves.
 UPROPERTY(EditAnywhere, Category="Moonfall|World|Dragons")
 bool bEnableCampaignDragonRoosts=true;
 UPROPERTY(VisibleAnywhere, Category="Moonfall|World|Dragons")
 TObjectPtr<UInstancedStaticMeshComponent> CampaignDragonFloors;
 UPROPERTY(Transient) TArray<TObjectPtr<AMoonfallEnemy>> CampaignDragons;
 UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> CampaignDragonSigns;
 void RecordCampaignDragonDefeat(AMoonfallEnemy* Enemy);
private:
 void BuildCampaignDragonRoosts();
 void UpdateCampaignDragonPopulation();
 FTimerHandle CampaignDragonTimer;
 bool bDragonWaitForDeparture[6]={};
 TWeakObjectPtr<UDirectionalLightComponent> CelestialDirectionalLight;
 bool bCelestialLightResolved=false;
 bool bCelestialLightApplied=false;
 int32 LastGlobalLightBucket=-1;
 float CelestialBaseIntensity=0.f;
 UPROPERTY() UStaticMesh* ProductionColumn = nullptr;
 UPROPERTY() UStaticMesh* ProductionShield = nullptr;
 UPROPERTY() UStaticMesh* ProductionLantern = nullptr;
 UPROPERTY() UStaticMesh* ProductionObelisk = nullptr;
 UPROPERTY() UStaticMesh* ProductionBrazier = nullptr;
 void CreateBlock(FVector Position, FVector Scale);
 void CreateSanctuaryAtmosphere();
 void CreateRegionalLandmarks();
};
