#include "MoonfallSfxSubsystem.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"
#include "MoonfallLivingSimulation.h"

namespace {
constexpr int32 MaxStartsPerWindow=16;
constexpr double WindowSeconds=1.0;
constexpr double CueInterval=.075;
constexpr double HearRange=3200.0;
const TCHAR* const CueNames[]={
 TEXT("SwordSwing"),TEXT("MeleeHit"),TEXT("SpellHit"),TEXT("EnemyDefeat"),
 TEXT("Dodge"),TEXT("HeroHurt"),TEXT("Guard"),TEXT("Parry"),
 TEXT("Cast0"),TEXT("Cast1"),TEXT("Cast2"),TEXT("Cast3"),TEXT("Cast4"),TEXT("Cast5"),
 TEXT("FishCast"),TEXT("FishBite"),TEXT("FishReel"),TEXT("FishCatch"),
 TEXT("InnDrinkSpill"),TEXT("InnFoodSpill"),TEXT("InnClean"),
 TEXT("EnemyTell"),
 TEXT("BossTell"),
 TEXT("BossPhase"),
 TEXT("DivineRelease"),
 TEXT("AquaticTell"),
 TEXT("AquaticAttack"),
 TEXT("WaterEnter"),
 TEXT("WaterExit"),
 TEXT("WaterDive"),
 TEXT("WaterSurface"),
 TEXT("ShrineActivate"),
 TEXT("ForgeWork"),
 TEXT("KitchenWork"),
 TEXT("TavernServe"),
 TEXT("TavernEat"),
 TEXT("TavernDrink"),
 TEXT("StepGeneric"),
 TEXT("StepStone"),
 TEXT("StepWood"),
 TEXT("StepGrass"),
 TEXT("StepSand"),
 TEXT("StepSnow"),
 TEXT("StepMetal"),
 TEXT("AmbAshen"),
 TEXT("AmbForest"),
 TEXT("AmbHollow"),
 TEXT("AmbFoundry"),
 TEXT("AmbFrost"),
 TEXT("AmbEclipse"),
 TEXT("AmbRain"),
 TEXT("AmbStorm"),
 TEXT("AmbSnow"),
 TEXT("AmbAsh"),
 TEXT("AmbUnderwater"),
 TEXT("DungeonEntry"),
 TEXT("DungeonChamber"),
 TEXT("MusicAshen"),
 TEXT("MusicForest"),
 TEXT("MusicHollow"),
 TEXT("MusicFoundry"),
 TEXT("MusicFrost"),
 TEXT("MusicEclipse"),
 TEXT("MusicSanctuary"),
 TEXT("MusicCombat"),
 TEXT("MusicBoss")
};
bool KnownCue(FName Cue){
 for(const TCHAR* Name:CueNames)if(Cue==FName(Name))return true;
 return false;
}
}

void UMoonfallSfxSubsystem::OnWorldBeginPlay(UWorld& InWorld){
 Super::OnWorldBeginPlay(InWorld);
 if(!InWorld.IsGameWorld()||InWorld.GetNetMode()==NM_DedicatedServer)return;
 float SavedVolume=1.f;
 if(GConfig)GConfig->GetFloat(TEXT("Moonfall.Audio"),TEXT("SfxVolume"),SavedVolume,GGameUserSettingsIni);
 SetSfxVolume(SavedVolume);
 // Load once, before combat. Missing optional imported assets remain silent.
 for(const TCHAR* Name:CueNames){
  const FString Path=FString::Printf(TEXT("/Game/MoonfallAudio/SFX/%s.%s"),Name,Name);
  if(USoundBase* Sound=LoadObject<USoundBase>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet))
   Bank.Add(FName(Name),Sound);
 }
 SpatialAttenuation=NewObject<USoundAttenuation>(this);
 SpatialAttenuation->Attenuation.bAttenuate=true;
 SpatialAttenuation->Attenuation.bSpatialize=true;
 SpatialAttenuation->Attenuation.AttenuationShapeExtents=FVector(150.0,0.0,0.0);
 SpatialAttenuation->Attenuation.FalloffDistance=3000.f;
}
void UMoonfallSfxSubsystem::Deinitialize(){
 StopAmbience();
 Bank.Reset();LastCueAt.Reset();SpatialAttenuation=nullptr;
 WindowStart=-1.0;WindowCount=0;
 Super::Deinitialize();
}
void UMoonfallSfxSubsystem::SetSfxVolume(float Volume){
 if(!IsInGameThread()||!FMath::IsFinite(Volume))return;
 SfxVolume=FMath::Clamp(Volume,0.f,1.f);
 if(SfxVolume<=0.f)StopAmbience();
 else{
  if(IsValid(RegionAmbience.Get()))RegionAmbience->SetVolumeMultiplier(.20f*SfxVolume);
  if(IsValid(WeatherAmbience.Get()))WeatherAmbience->SetVolumeMultiplier(.16f*SfxVolume);
 }
}
void UMoonfallSfxSubsystem::Emit(const AActor* Source,FName Cue,const FVector& Position,bool bLocal2D,USoundBase* Override){
 if(!IsInGameThread()||!IsValid(Source)||Source->IsActorBeingDestroyed()||!Source->GetWorld())return;
 if(auto* Audio=Source->GetWorld()->GetSubsystem<UMoonfallSfxSubsystem>())
  Audio->Play(Source,Cue,Position,bLocal2D,Override);
}
void UMoonfallSfxSubsystem::Play(const AActor* Source,FName Cue,const FVector& Position,bool bLocal2D,USoundBase* Override){
 UWorld* World=GetWorld();
 if(!World||!World->IsGameWorld()||World->GetNetMode()==NM_DedicatedServer
    ||!KnownCue(Cue)||Position.ContainsNaN()||SfxVolume<=0.f)return;
 const APawn* Listener=UGameplayStatics::GetPlayerPawn(World,0);
 if(!IsValid(Listener)||!Listener->IsLocallyControlled()||Listener->GetActorLocation().ContainsNaN())return;
 if(bLocal2D&&Source!=Listener)return;
 if(!bLocal2D&&(!IsValid(SpatialAttenuation.Get())||FVector::DistSquared(Listener->GetActorLocation(),Position)>FMath::Square(HearRange)))return;
 USoundBase* Sound=Override;
 if(!IsValid(Sound)){
  const auto* Entry=Bank.Find(Cue);
  Sound=Entry?Entry->Get():nullptr;
 }
 if(!IsValid(Sound))return;
 const double Now=World->GetTimeSeconds();
 if(!FMath::IsFinite(Now))return;
 if(WindowStart<0.0||Now<WindowStart){WindowStart=Now;WindowCount=0;LastCueAt.Reset();}
 else if(Now-WindowStart>=WindowSeconds){WindowStart=Now;WindowCount=0;}
 if(WindowCount>=MaxStartsPerWindow)return;
 if(const double* Previous=LastCueAt.Find(Cue))
  if(Now>=*Previous&&Now-*Previous<CueInterval)return;
 LastCueAt.Add(Cue,Now);++WindowCount;
 if(bLocal2D)UGameplayStatics::PlaySound2D(World,Sound,SfxVolume);
 else UGameplayStatics::PlaySoundAtLocation(World,Sound,Position,FRotator::ZeroRotator,SfxVolume,1.f,0.f,SpatialAttenuation.Get());
}

void UMoonfallSfxSubsystem::StopAmbience(){
 if(IsValid(RegionAmbience.Get()))RegionAmbience->Stop();
 if(IsValid(WeatherAmbience.Get()))WeatherAmbience->Stop();
 RegionAmbience=nullptr;WeatherAmbience=nullptr;
 RegionAmbienceCue=NAME_None;WeatherAmbienceCue=NAME_None;
 AmbienceListener.Reset();NextAmbienceRefresh=-1.0;
}
void UMoonfallSfxSubsystem::UpdateAmbienceLayer(TObjectPtr<UAudioComponent>& Layer,FName& Current,FName Desired,float Gain){
 if(Current!=Desired){
  if(IsValid(Layer.Get()))Layer->Stop();
  Layer=nullptr;Current=Desired;
 }
 if(Desired.IsNone()||(IsValid(Layer.Get())&&Layer->IsPlaying()))return;
 if(IsValid(Layer.Get())){Layer->Stop();Layer=nullptr;}
 const auto* Entry=Bank.Find(Desired);
 if(!Entry||!IsValid(Entry->Get()))return;
 // One active component per layer. Finite prototype beds can repeat;
 // imported looping assets can remain playing without being restarted.
 Layer=UGameplayStatics::SpawnSound2D(GetWorld(),Entry->Get(),Gain*SfxVolume,1.f,0.f,nullptr,false,true);
}
void UMoonfallSfxSubsystem::RefreshAmbience(APawn* Listener,bool bSubmerged,bool bEnabled){
 UWorld* World=GetWorld();
 if(!IsInGameThread()||!World||World->GetNetMode()==NM_DedicatedServer)return;
 if(!bEnabled||World->IsPaused()||SfxVolume<=0.f||!IsValid(Listener)
    ||!Listener->IsLocallyControlled()||Listener!=UGameplayStatics::GetPlayerPawn(World,0)
    ||Listener->GetActorLocation().ContainsNaN()){
  if(IsValid(RegionAmbience.Get())||IsValid(WeatherAmbience.Get())||!RegionAmbienceCue.IsNone()||!WeatherAmbienceCue.IsNone())StopAmbience();
  return;
 }
 if(AmbienceListener.Get()!=Listener){StopAmbience();AmbienceListener=Listener;}
 const double Now=World->GetTimeSeconds();
 if(!FMath::IsFinite(Now)){StopAmbience();return;}
 if(Now<NextAmbienceRefresh&&NextAmbienceRefresh-Now<=.5)return;
 NextAmbienceRefresh=Now+.5;
 const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(Listener->GetActorLocation().X);
 static const FName Regions[]={FName(TEXT("AmbAshen")),FName(TEXT("AmbForest")),FName(TEXT("AmbHollow")),
  FName(TEXT("AmbFoundry")),FName(TEXT("AmbFrost")),FName(TEXT("AmbEclipse"))};
 const FName RegionCue=bSubmerged?FName(TEXT("AmbUnderwater")):
  Region>=0&&Region<UE_ARRAY_COUNT(Regions)?Regions[Region]:NAME_None;
 FName WeatherCue=NAME_None;
 if(!bSubmerged&&Region>=0&&Region<UE_ARRAY_COUNT(Regions)){
  using namespace MoonfallLivingSimulation;
  switch(WeatherFor(Region,Phase(Now,360.f))){
   case EWeather::Rain:WeatherCue=FName(TEXT("AmbRain"));break;
   case EWeather::Storm:WeatherCue=FName(TEXT("AmbStorm"));break;
   case EWeather::Snow:WeatherCue=FName(TEXT("AmbSnow"));break;
   case EWeather::Ash:WeatherCue=FName(TEXT("AmbAsh"));break;
   default:break;
  }
 }
 UpdateAmbienceLayer(RegionAmbience,RegionAmbienceCue,RegionCue,.20f);
 UpdateAmbienceLayer(WeatherAmbience,WeatherAmbienceCue,WeatherCue,.16f);
}
