#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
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
 void ApplyDamnationPhase(const AMoonfallEnemy* Boss,int32 Phase);
 void NotifyDamnationVictory(const AMoonfallEnemy* Boss);
 bool TalkDamnationDistrict(AMoonfallWorldNPC* Resident,AMoonfallHeroPawn* Hero,FText& Reply);
 void NotifyDamnationDistrictDefeat(const AMoonfallEnemy* Enemy);
 bool IsDamnationDistrictEvidenceAuthorized(int32 District,int32 Evidence) const;
 bool IsDamnationTreasureAuthorized(int32 District) const;
 bool CanBrokerDamnationAccord(const AMoonfallWorldNPC* Resident,const AMoonfallHeroPawn* Hero) const;
 bool ChooseDamnationAllegiance(AMoonfallWorldNPC* Resident,AMoonfallHeroPawn* Hero,int32 Choice);
 bool IsDamnationAllegianceAuthorized(int32 Choice) const;
 private:
 int32 AuthorizedDistrict=-1,AuthorizedEvidence=-1,AuthorizedTreasure=-1,AuthorizedAllegiance=0;
 public:
 // Optional authored same-world portal. No automatic campaign placement.
 UPROPERTY(EditInstanceOnly, Category="Dungeon|Divine") TObjectPtr<AActor> DamnationEntranceAnchor;
 UPROPERTY(EditInstanceOnly, Category="Dungeon|Divine") TObjectPtr<AActor> DamnationReturnAnchor;
 // Dedicated preview only; never replace an authored mainland portal.
 UPROPERTY(EditInstanceOnly, Category="Dungeon|Divine") bool bEnableDamnationForecourt=false;
 UPROPERTY(EditInstanceOnly, Category="Dungeon|Divine") bool bExpandDamnationDistricts=false;
 UFUNCTION(BlueprintPure, Category="Dungeon|Divine") bool GetDamnationPortalPoints(FVector& Entrance,FVector& ReturnPoint) const;
 UFUNCTION(BlueprintCallable, Category="Dungeon|Divine") bool TryEnterDamnation(AMoonfallHeroPawn* Hero);
 UFUNCTION(BlueprintCallable, Category="Dungeon|Divine") bool TryLeaveDamnation(AMoonfallHeroPawn* Hero);
 UFUNCTION(BlueprintCallable, Category="Dungeon|Divine") bool TryClaimDamnationLegendary(AMoonfallHeroPawn* Hero);
 UFUNCTION(BlueprintPure, Category="Dungeon|Divine") bool IsDamnationDefeated() const {return bDamnationDefeated;}
 UPROPERTY(EditAnywhere, Category="Dungeon") int32 EnemyCount = 5;
 // NAME_None keeps the previous combined showcase. Select one god per arena
 // by setting this to z_void_reaper, nyra_eclipse_queen or heaven_hell_ascendant in the editor.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Divine") FName FeaturedDivineBossId = NAME_None;
private:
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
 UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> DamnationLights;
 UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> DamnationStageSign;
 UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> DamnationScenery;
 bool bDamnationDefeated=false;
 void CreateDamnationScenery();
 void ApplyDamnationVictoryPresentation();
 bool TryDamnationTravel(AMoonfallHeroPawn* Hero,bool bExit);
 TWeakObjectPtr<AMoonfallEnemy> DamnationBoss;
 int32 DamnationPhase=0;
 void CreateDamnationRealm();
 void CreateDamnationForecourt();
 bool CreateDamnationDistricts();
 void PopulateDamnationDistricts();
 TWeakObjectPtr<AMoonfallWorldNPC> DistrictKeepers[3],DistrictWitnesses[3];
 TWeakObjectPtr<AMoonfallEnemy> DistrictGuardians[3];
 int32 DistrictDefeatedRuntime=0;
 bool bDamnationReliquariesReady=false;
 TWeakObjectPtr<AMoonfallWorldNPC> DistrictReliquaries[3];
 bool bDamnationForecourtReady=false;
 void CreateBlock(FVector Position, FVector Scale);
 void CreateSanctuaryAtmosphere();
 void CreateRegionalLandmarks();
};
