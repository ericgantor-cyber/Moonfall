#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoonfallNorthInteriorAudio.h"
#include "MoonfallNorthWeatherActor.generated.h"
class USceneComponent;
class APawn;
class UAudioComponent;
class USoundBase;
class UPointLightComponent;
class UTextRenderComponent;
class UInstancedStaticMeshComponent;
class AMoonfallNorthContinentActor;

// Optional placeable weather ambience demonstrator; small cube particles, no fog,
// damage, global postprocessing, save writes, god instances or player input.
UCLASS()
class MOONFALLUNREAL_API AMoonfallNorthWeatherActor : public AActor {
 GENERATED_BODY()
public:
 AMoonfallNorthWeatherActor();
 virtual void OnConstruction(const FTransform& Transform) override;
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse",
   meta=(ClampMin="0",ClampMax="8",UIMin="0",UIMax="8"))
 int32 ProvinceIndex=0;

 // Off by default to preserve existing UE5 maps and player experience.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 bool bEnableWeatherPreview=false;
 // Opt-in single-actor mode. Requires a placed Northern Continent actor;
 // only previews weather while player is inside the prototype continent.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 bool bFollowPlayerProvince=false;
 // Optional replacement for pine mist particles in Wolfsong Timberlands.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableAutumnLeaves=false;
 // Slow local weather intensity cycle, using the existing particle budget.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bEnableWeatherFronts=false;
 // Hide debug labels without disabling environmental ambience.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse")
 bool bShowWeatherLabel=true;
 // Optional authored looping ambience, one sound per province. Missing assets are silent.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 bool bEnableRegionalAmbience=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 bool bEnableCombatDucking=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 TArray<TObjectPtr<USoundBase>> RegionalAmbience;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio", meta=(ClampMin="0.0",ClampMax="1.0"))
 float RegionalAmbienceVolume=0.25f;
 // Optional non-looping wildlife and storm cue assets, indexed by EAmbientCue.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 bool bEnableAmbientEvents=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 TArray<TObjectPtr<USoundBase>> RegionalAmbientEvents;
 // Optional local movement audio; nine non-looping cues indexed by surface.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 bool bEnableFootsteps=false;
 // Optional shelter filtering. Only explicitly tagged blocking roofs count.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 bool bEnableInteriorAudio=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 bool bEnableInteriorSoundscapes=false;
 // Tavern crowd/fire, dungeon room tone; assets must loop.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 TArray<TObjectPtr<USoundBase>> InteriorLoops;
 // Tavern crockery/chatter/hearth, dungeon drip/echo; assets must not loop.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 TArray<TObjectPtr<USoundBase>> InteriorCues;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse|Audio")
 TArray<TObjectPtr<USoundBase>> RegionalFootsteps;

 // Maximum range of this local preview. Effects stop outside range.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Northern Expanse",
   meta=(ClampMin="800.0",ClampMax="8000.0",UIMin="800.0",UIMax="8000.0"))
 float WeatherActivationRadiusCm=2500.f;

 // Blueprint-safe runtime controls: restart or stop proximity/animation
 // timers immediately when weather settings change during a session.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Northern Expanse")
 void SetWeatherPreviewEnabled(bool bEnabled);

 UFUNCTION(BlueprintCallable, Category="Moonfall|Northern Expanse")
 void SetWeatherProvinceIndex(int32 NewProvinceIndex);


 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UPointLightComponent> WeatherLight;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UTextRenderComponent> WeatherText;
 // Maximum 48 noncolliding cube flakes/streaks, updated on one shared timer.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Northern Expanse")
 TObjectPtr<UInstancedStaticMeshComponent> WeatherParticles;
private:
 UPROPERTY(Transient)
 TObjectPtr<UAudioComponent> AmbienceA;
 UPROPERTY(Transient)
 TObjectPtr<UAudioComponent> AmbienceB;
 UPROPERTY(Transient)
 TObjectPtr<UAudioComponent> AmbientEventAudio;
 void AdvanceAmbientEvent();
 UPROPERTY(Transient)
 TObjectPtr<UAudioComponent> FootstepAudio;
 TWeakObjectPtr<APawn> LastFootstepPawn;
 FVector LastFootstepLocation=FVector::ZeroVector;
 int32 FootstepCarry=0;
 void ResetFootsteps();
 void AdvanceFootsteps();
 MoonfallNorth::EInteriorAudio InteriorTarget=MoonfallNorth::EInteriorAudio::Outside;
 MoonfallNorth::FInteriorAudio InteriorCurrent{100,20000};
 void DetectInteriorAudio();
 void AdvanceInteriorAcoustics();
 void ResetInteriorAcoustics();
 UPROPERTY(Transient)
 TObjectPtr<UAudioComponent> InteriorLoopAudio;
 UPROPERTY(Transient)
 TObjectPtr<UAudioComponent> InteriorCueAudio;
 int32 InteriorEventStep=0;
 MoonfallNorth::EInteriorAudio PlayingInterior=MoonfallNorth::EInteriorAudio::Outside;
 void AdvanceInteriorSoundscape();
 void StopInteriorSoundscape();
 float AmbientVolume() const;
 int32 CombatDuckPercent=100;
 void AdvanceCombatDucking();
 int32 ActiveAmbienceProvince=INDEX_NONE;
 bool bAmbienceUsesA=false;
 void RefreshRegionalAmbience();
 void StopRegionalAmbience();
 FTimerHandle WeatherTimer;
 FTimerHandle ProximityTimer;
 TWeakObjectPtr<AMoonfallNorthContinentActor> NorthernContinent;
 bool bContinentLookupAttempted=false;
 bool bWeatherActive=false;
 bool bWeatherRuntimeInitialized=false;
 void CheckWeatherProximity();
 void DeactivateWeatherPreview();
 int32 WeatherStep=0;
 int32 ParticleStep=0;
 void RefreshWeatherParticles();
 void RefreshWeatherPreview();
 void AdvanceWeatherPreview();
};
