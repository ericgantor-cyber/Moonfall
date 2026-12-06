#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MoonfallSfxSubsystem.generated.h"

#define MOONFALL_DRAGON_AUDIO_VARIANTS 1

class USoundBase;
class USoundAttenuation;
class UReverbEffect;
class UAudioComponent;
class APawn;
class AMoonfallDungeonLayout;

// Presentation only: one bounded bank per game world, never a gameplay authority.
UCLASS()
class MOONFALLUNREAL_API UMoonfallSfxSubsystem : public UWorldSubsystem
{
 GENERATED_BODY()
public:
 virtual void OnWorldBeginPlay(UWorld& InWorld) override;
 virtual void Deinitialize() override;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Audio")
 void SetSfxVolume(float Volume);
 UFUNCTION(BlueprintPure, Category="Moonfall|Audio")
 float GetSfxVolume() const { return SfxVolume; }
 static void Emit(const AActor* Source,FName Cue,const FVector& Position,bool bLocal2D=false,USoundBase* Override=nullptr);
 // Presentation bridge for authored dragon animation notifies and AI events.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Audio|Dragon")
 void EmitDragonEvent(AActor* Dragon,FName Cue);
 void EmitDragonVariantEvent(AActor* Dragon,FName Cue,int32 Family,int32 Identity);
 // Local listener only; two managed layers, no ambient actor scan or timer.
 void RefreshAmbience(APawn* Listener,bool bSubmerged,bool bEnabled,bool bCombat,bool bSanctuary);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Audio") void SetAmbienceVolume(float Volume);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Audio") void SetMusicVolume(float Volume);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Audio") void SetMasterVolume(float Volume);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Audio") void SetDialogueVolume(float Volume);
 void PlayDialogue(APawn* Listener,AActor* Speaker,USoundBase* Recording);
 void StopDialogue(APawn* Listener);
 void RegisterDungeon(AMoonfallDungeonLayout* Dungeon);
 void UnregisterDungeon(AMoonfallDungeonLayout* Dungeon);
private:
 TArray<TWeakObjectPtr<AMoonfallDungeonLayout>> AcousticDungeons;
 bool bListenerInDungeon=false;
 bool bListenerSubmerged=false;
 bool IsDungeonInterior(const FVector& Position) const;
 void UpdateSfxFilters();
 void ApplySfxFilter(UAudioComponent* Voice,bool bLocal2D) const;
 void RefreshReverb();
 void ClearReverb();
 UPROPERTY(Transient) TObjectPtr<UReverbEffect> DungeonReverb;
 UPROPERTY(Transient) TObjectPtr<UReverbEffect> UnderwaterReverb;
 int32 ActiveReverbMode=0;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> RegionAmbience;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> WeatherAmbience;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> RetiringRegionAmbience;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> RetiringWeatherAmbience;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> MusicLayer;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> RetiringMusic;
 struct FActiveSfxVoice { TWeakObjectPtr<UAudioComponent> Component; int32 Priority; bool bLocal2D; };
 TArray<FActiveSfxVoice> ActiveSfx;
 bool ReserveCriticalVoice();
 float MasterVolume=1.f;
 float DialogueVolume=1.f;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> DialogueVoice;
 TWeakObjectPtr<APawn> DialogueListener;
 TWeakObjectPtr<AActor> DialogueSpeaker;
 double DialogueStartedAt=-1.0;
 double DialogueDeadline=-1.0;
 bool IsDialogueExpired(double AudioNow) const;
 void DetachDialogueVoice();
 void ClearDialogue();
 void OnDialogueFinished(UAudioComponent* FinishedVoice);
 bool bDialogueMixActive=false;
 void RefreshDialogueMix();
 float DialogueMusicGain() const { return bDialogueMixActive?.45f:1.f; }
 float DialogueAmbienceGain() const { return bDialogueMixActive?.60f:1.f; }
 float DialogueSfxGain(int32 Priority) const { return bDialogueMixActive&&Priority==0?.50f:1.f; }
 void RefreshSfxGains();
 void UpdateMusicLayer(FName Desired);
 void TrackBossMusic(const AActor* Source,FName Cue,const FVector& Position);
 FName MusicCue=NAME_None;
 // Bounded per-encounter leases; defeating one boss cannot silence another.
 TMap<TWeakObjectPtr<AActor>,double> BossMusicLeases;
 void PruneBossMusic(double Now);
 bool HasActiveBossMusic(double Now,const FVector& ListenerPosition);
 float AmbienceVolume=1.f;
 float MusicVolume=1.f;
 TWeakObjectPtr<APawn> AmbienceListener;
 FName RegionAmbienceCue=NAME_None;
 FName WeatherAmbienceCue=NAME_None;
 double NextAmbienceRefresh=-1.0;
 void StopAmbience();
 static void StopManagedLayer(TObjectPtr<UAudioComponent>& Layer,TObjectPtr<UAudioComponent>& Retiring,FName& Current);
 void UpdateAmbienceLayer(TObjectPtr<UAudioComponent>& Layer,TObjectPtr<UAudioComponent>& Retiring,FName& Current,FName Desired,float Gain,float ChannelVolume);
 UPROPERTY(Transient) TMap<FName,TObjectPtr<USoundBase>> Bank;
 UPROPERTY(Transient) TObjectPtr<USoundAttenuation> SpatialAttenuation;
 float SfxVolume=1.f;
 // Sliding start budget prevents double bursts at fixed-window boundaries.
 double LastBudgetTime=-1.0;
 TArray<double> RecentStarts;
 TMap<FName,double> LastCueAt;
 // Critical warnings deduplicate per actor, not across unrelated encounters.
 struct FRecentCriticalCue { TWeakObjectPtr<AActor> Source; FName Cue; double StartedAt; };
 TArray<FRecentCriticalCue> RecentCriticalCues;
 void Play(const AActor* Source,FName Cue,const FVector& Position,bool bLocal2D,USoundBase* Override,float Pitch=1.f);
};
