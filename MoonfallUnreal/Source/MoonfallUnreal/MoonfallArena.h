#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoonfallDivineAbilities.h"
#include "MoonfallArena.generated.h"
class AMoonfallUnrealGameMode;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UTextRenderComponent;
class UPointLightComponent;
class UDirectionalLightComponent;
class AMoonfallHeroPawn;
class AMoonfallDivineCouncil;
class AMoonfallEnemy;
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
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|World|Waystations")
 UInstancedStaticMeshComponent* RegionalCivicConstruction;
 void UpdateCivicConstruction(const AMoonfallUnrealGameMode* Mode);
 int32 AppliedCivicConstruction[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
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
 UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> RegionalLunarFormations;
 int32 AppliedLunarFormationStages[6]={-1,-1,-1,-1,-1,-1};
 void RefreshLunarFormations(const int32* RegionalVictories,int32 VictoryCount);
 UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> RegionWeatherLights;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|World")
 bool bEnableRegionalLandmarks = true;
 // Existing four-second world pulse updates nearby settlement architecture.
 void UpdateWaystationWelfare(const AMoonfallHeroPawn* Hero);
 UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> WaystationWelfareSigns;
 int32 AppliedWaystationWelfare[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 int32 AppliedWaystationOutpost[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 int32 AppliedWaystationSupply[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 int32 AppliedWaystationCivic[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 int32 AppliedWaystationHouseholds[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 int32 AppliedWaystationCivicReserves[6]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
 void UpdateRegionWeather(float WorldTime,double CelestialTime=0.0,const int32* RegionalVictories=nullptr,int32 VictoryCount=0);
 void UpdateCelestialGlobalLighting(double CelestialTime);
 // A unique movable directional light must also carry the MoonfallCelestial actor tag.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|World|Lighting")
 bool bEnableCelestialGlobalLighting = true;
 int32 LastRegionWeatherPhase = -1;
 float AppliedLunarTintWeight[6]={-1.f,-1.f,-1.f,-1.f,-1.f,-1.f};
 int32 LastRegionalCelestialHour = -1;
 int32 AppliedRegionWeather[6] = {INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE};
 // Artist-facing opt-out. Doesn't affect the physical shrine or world routes.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Starting Zone")
 bool bEnableSanctuaryAtmosphere = true;
 // Keeps the new-player sanctuary on the same continuous world map.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Starting Zone")
 bool bEnableStartingSanctuary = true;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Divine Council") bool bEnableDivineCouncil=false;
 FVector GetStartingSanctuaryLocation() const;
 UPROPERTY(EditAnywhere, Category="Dungeon") int32 EnemyCount = 5;
 // NAME_None keeps the previous combined showcase. Select one god per arena
 // by setting this to z_void_reaper or nyra_eclipse_queen in the editor.
 // heaven_hell_ascendant selects Dom's authority-only solo duel; EnemyCount<=0 disables it.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Divine") FName FeaturedDivineBossId = NAME_None;
 // Read-only arena-local status, separate from persistent campaign history.
 UFUNCTION(BlueprintPure,Category="Moonfall|Divine") FText GetDomEncounterStatus() const;
 void NotifyDomDefeated(const AMoonfallEnemy* Enemy);
private:
 MoonfallDivineAbilities::DuelStatus DomStatus=MoonfallDivineAbilities::DuelStatus::Disabled;
 TWeakObjectPtr<AMoonfallEnemy> ActiveDom;
 UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> DomIdentitySign;
 void SetDomStatus(MoonfallDivineAbilities::DuelStatus Next);
 UFUNCTION() void OnDomDestroyed(AActor* DestroyedActor);
 FTimerHandle DomSpawnRetryTimer;
 int32 DomSpawnAttempts=0;
 bool bDomSpawnCommitted=false;
 void SpawnArenaRoster();
 void RetryDomSpawn();
 TWeakObjectPtr<AMoonfallDivineCouncil> DivineCouncil;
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
