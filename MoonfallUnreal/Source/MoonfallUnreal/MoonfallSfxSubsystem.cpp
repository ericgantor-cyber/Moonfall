#include "MoonfallSfxSubsystem.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/ReverbEffect.h"
#include "Components/AudioComponent.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallDungeonLayout.h"

namespace {
constexpr int32 MaxStartsPerWindow=16;
constexpr double WindowSeconds=1.0;
constexpr double CueInterval=.075;
constexpr double HearRange=3200.0;
constexpr double BossMusicLeaseSeconds=8.0;
constexpr int32 MaxBossMusicSources=16;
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
 TEXT("MusicBoss"), TEXT("AmbDungeon"), TEXT("MusicDungeon"),
 TEXT("AquaticBite"),
 TEXT("AquaticRam"),
 TEXT("AquaticShock"),
 TEXT("AquaticLunge"),
 TEXT("AquaticRazor"),
 TEXT("AquaticCrush"),
 TEXT("RangedTell"),
 TEXT("CasterTell"),
 TEXT("WardTell"),
 TEXT("HealTell"),
 TEXT("DragonRoar"),
 TEXT("DragonBreath"),
 TEXT("DragonWingbeat"),
 TEXT("DragonTakeoff"),
 TEXT("DragonLand"),
 TEXT("DragonBite"),
 TEXT("DragonFeed"),
 TEXT("DragonDefeat"),
 TEXT("DragonRoarFire"),
 TEXT("DragonBreathFire"),
 TEXT("DragonRoarFrost"),
 TEXT("DragonBreathFrost"),
 TEXT("DragonRoarStorm"),
 TEXT("DragonBreathStorm"),
 TEXT("DragonRoarVoid"),
 TEXT("DragonBreathVoid"),
 TEXT("DragonRoarCelestial"),
 TEXT("DragonBreathCelestial"),
 TEXT("DragonRoarNature"),
 TEXT("DragonBreathNature"),
 TEXT("DragonRoarStone"),
 TEXT("DragonBreathStone"),
 TEXT("DragonRoarWater"),
 TEXT("DragonBreathWater"),
 TEXT("NpcPrepare"),
 TEXT("NpcLinen"),
 TEXT("NpcWelcome"),
 TEXT("NpcRead"),
 TEXT("NpcHandcraft"),
 TEXT("NpcGarden"),
 TEXT("NpcMusic"),
 TEXT("NpcTrade"),
 TEXT("NpcSocial"),
 TEXT("PlayerMeal"),
 TEXT("PlayerDrink"),
 TEXT("PlayerRest"),
 TEXT("CraftSuccess"),
 TEXT("LevelUp"),
 TEXT("QuestComplete"),
 TEXT("EquipSuccess")
};
// Reserve headroom for combat warnings and player feedback. No gameplay dependency.
int32 CuePriority(FName Cue){
 static const FName Critical[]={FName(TEXT("BossTell")),FName(TEXT("BossPhase")),FName(TEXT("DivineRelease")),
  FName(TEXT("EnemyTell")),FName(TEXT("RangedTell")),FName(TEXT("CasterTell")),FName(TEXT("WardTell")),
  FName(TEXT("HealTell")),FName(TEXT("AquaticTell")),FName(TEXT("HeroHurt")),FName(TEXT("DragonRoar")),
  FName(TEXT("DragonBreath")),FName(TEXT("Parry")),FName(TEXT("LevelUp")),FName(TEXT("QuestComplete"))};
 for(const FName Name:Critical)if(Cue==Name)return 2;
 const FString Id=Cue.ToString();
 if(Id.StartsWith(TEXT("Npc"))||Id.StartsWith(TEXT("Step"))||Id.StartsWith(TEXT("Tavern"))
    ||Id.StartsWith(TEXT("Inn"))||Cue==FName(TEXT("ForgeWork"))||Cue==FName(TEXT("KitchenWork"))
    ||Cue==FName(TEXT("DragonWingbeat"))||Cue==FName(TEXT("DragonFeed")))return 0;
 return 1;
}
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
 float SavedAmbience=1.f,SavedMusic=1.f,SavedMaster=1.f,SavedDialogue=1.f;
 if(GConfig){
  GConfig->GetFloat(TEXT("Moonfall.Audio"),TEXT("AmbienceVolume"),SavedAmbience,GGameUserSettingsIni);
  GConfig->GetFloat(TEXT("Moonfall.Audio"),TEXT("MusicVolume"),SavedMusic,GGameUserSettingsIni);
  GConfig->GetFloat(TEXT("Moonfall.Audio"),TEXT("MasterVolume"),SavedMaster,GGameUserSettingsIni);
  GConfig->GetFloat(TEXT("Moonfall.Audio"),TEXT("DialogueVolume"),SavedDialogue,GGameUserSettingsIni);
 }
 SetAmbienceVolume(SavedAmbience);SetMusicVolume(SavedMusic);SetMasterVolume(SavedMaster);SetDialogueVolume(SavedDialogue);
 // Load once, before combat. Missing optional imported assets remain silent during ordinary play.
 for(const TCHAR* Name:CueNames){
  const FString Path=FString::Printf(TEXT("/Game/MoonfallAudio/SFX/%s.%s"),Name,Name);
  if(USoundBase* Sound=LoadObject<USoundBase>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet))
   Bank.Add(FName(Name),Sound);
 }
 const int32 Expected=UE_ARRAY_COUNT(CueNames);
 const int32 Loaded=Bank.Num();
 if(Loaded!=Expected)UE_LOG(LogTemp,Warning,TEXT("Moonfall audio bank incomplete: %d/%d"),Loaded,Expected);
 else UE_LOG(LogTemp,Display,TEXT("Moonfall audio bank ready: %d/%d"),Loaded,Expected);
 // Explicit diagnostic only; ordinary gameplay does not write an audit file.
 FString ReceiptPath;
 if(FParse::Value(FCommandLine::Get(),TEXT("MoonfallAudioAudit="),ReceiptPath)
    &&!ReceiptPath.IsEmpty()&&!FPaths::IsRelative(ReceiptPath)
    &&FPaths::GetExtension(ReceiptPath).Equals(TEXT("json"),ESearchCase::IgnoreCase)){
  const FString Receipt=FString::Printf(TEXT("{\"expected\":%d,\"loaded\":%d}"),Expected,Loaded);
  if(!FFileHelper::SaveStringToFile(Receipt,*ReceiptPath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
   UE_LOG(LogTemp,Warning,TEXT("Moonfall audio audit receipt could not be written"));
 }
 SpatialAttenuation=NewObject<USoundAttenuation>(this);
 SpatialAttenuation->Attenuation.bAttenuate=true;
 SpatialAttenuation->Attenuation.bSpatialize=true;
 SpatialAttenuation->Attenuation.AttenuationShapeExtents=FVector(150.0,0.0,0.0);
 SpatialAttenuation->Attenuation.FalloffDistance=3000.f;
 auto& Attenuation=SpatialAttenuation->Attenuation;
 Attenuation.bEnableOcclusion=true;
 Attenuation.OcclusionTraceChannel=ECC_Visibility;
 Attenuation.OcclusionLowPassFilterFrequency=1800.f;
 Attenuation.OcclusionVolumeAttenuation=.55f;
 Attenuation.OcclusionInterpolationTime=.22f;
 Attenuation.bEnableReverbSend=true;
 Attenuation.ReverbSendMethod=EReverbSendMethod::Linear;
 Attenuation.ReverbDistanceMin=150.f;
 Attenuation.ReverbDistanceMax=3000.f;
 Attenuation.ReverbWetLevelMin=.18f;
 Attenuation.ReverbWetLevelMax=.40f;
 DungeonReverb=NewObject<UReverbEffect>(this);
 DungeonReverb->DecayTime=2.6f;DungeonReverb->Gain=.32f;
 DungeonReverb->GainHF=.66f;DungeonReverb->DecayHFRatio=.72f;
 DungeonReverb->Density=.90f;DungeonReverb->Diffusion=.85f;
 UnderwaterReverb=NewObject<UReverbEffect>(this);
 UnderwaterReverb->DecayTime=1.2f;UnderwaterReverb->Gain=.18f;
 UnderwaterReverb->GainHF=.12f;UnderwaterReverb->DecayHFRatio=.35f;
 UnderwaterReverb->Density=.80f;UnderwaterReverb->Diffusion=.95f;
}
void UMoonfallSfxSubsystem::Deinitialize(){
 ClearDialogue();StopAmbience();
 for(const auto& Entry:ActiveSfx)if(auto* Voice=Entry.Component.Get())Voice->Stop();
 ActiveSfx.Reset();AcousticDungeons.Reset();
 Bank.Reset();LastCueAt.Reset();RecentCriticalCues.Reset();BossMusicLeases.Reset();SpatialAttenuation=nullptr;
 DungeonReverb=nullptr;UnderwaterReverb=nullptr;
 LastBudgetTime=-1.0;RecentStarts.Reset();
 Super::Deinitialize();
}
void UMoonfallSfxSubsystem::SetSfxVolume(float Volume){
 if(!IsInGameThread()||!FMath::IsFinite(Volume))return;
 SfxVolume=FMath::Clamp(Volume,0.f,1.f);
 RefreshSfxGains();
}
void UMoonfallSfxSubsystem::RefreshSfxGains(){
 ActiveSfx.RemoveAll([](const FActiveSfxVoice& Entry){return !Entry.Component.IsValid()||!Entry.Component->IsPlaying();});
 for(const auto& Entry:ActiveSfx)if(auto* Voice=Entry.Component.Get())Voice->SetVolumeMultiplier(MasterVolume*SfxVolume*DialogueSfxGain(Entry.Priority));
}
void UMoonfallSfxSubsystem::SetMasterVolume(float Volume){
 if(!IsInGameThread()||!FMath::IsFinite(Volume))return;
 MasterVolume=FMath::Clamp(Volume,0.f,1.f);
 RefreshSfxGains();SetAmbienceVolume(AmbienceVolume);SetMusicVolume(MusicVolume);SetDialogueVolume(DialogueVolume);RefreshReverb();
}
void UMoonfallSfxSubsystem::RefreshDialogueMix(){
 const bool bDesired=IsValid(DialogueVoice.Get())&&DialogueVoice->IsPlaying()
    &&DialogueListener.IsValid()&&DialogueSpeaker.IsValid()&&DialogueVolume*MasterVolume>0.f;
 if(bDesired==bDialogueMixActive)return;
 bDialogueMixActive=bDesired;
 RefreshSfxGains();
 SetAmbienceVolume(AmbienceVolume);
 SetMusicVolume(MusicVolume);
}
bool UMoonfallSfxSubsystem::IsDialogueExpired(double AudioNow) const{
 return !FMath::IsFinite(AudioNow)||DialogueStartedAt<0.0
    ||AudioNow<DialogueStartedAt||AudioNow>=DialogueDeadline;
}
void UMoonfallSfxSubsystem::DetachDialogueVoice(){
 UAudioComponent* Previous=DialogueVoice.Get();
 // Detach before Stop: stopping can dispatch a completion callback.
 DialogueStartedAt=-1.0;DialogueDeadline=-1.0;
 DialogueVoice=nullptr;DialogueListener.Reset();DialogueSpeaker.Reset();
 if(IsValid(Previous)){
  Previous->OnAudioFinishedNative.RemoveAll(this);
  Previous->Stop();
 }
}
void UMoonfallSfxSubsystem::ClearDialogue(){
 DetachDialogueVoice();
 RefreshDialogueMix();
}
void UMoonfallSfxSubsystem::OnDialogueFinished(UAudioComponent* FinishedVoice){
 // A late completion must never clear a newer line. Auto-destroy owns the finished component.
 if(!IsInGameThread()||!FinishedVoice||FinishedVoice!=DialogueVoice.Get())return;
 DialogueStartedAt=-1.0;DialogueDeadline=-1.0;
 DialogueVoice=nullptr;DialogueListener.Reset();DialogueSpeaker.Reset();
 RefreshDialogueMix();
}
void UMoonfallSfxSubsystem::StopDialogue(APawn* Listener){
 if(IsInGameThread()&&DialogueListener.Get()==Listener)ClearDialogue();
}
void UMoonfallSfxSubsystem::SetDialogueVolume(float Volume){
 if(!IsInGameThread()||!FMath::IsFinite(Volume))return;
 DialogueVolume=FMath::Clamp(Volume,0.f,1.f);
 if(IsValid(DialogueVoice.Get()))DialogueVoice->SetVolumeMultiplier(DialogueVolume*MasterVolume);
 RefreshDialogueMix();
}
void UMoonfallSfxSubsystem::PlayDialogue(APawn* Listener,AActor* Speaker,USoundBase* Recording){
 UWorld* World=GetWorld();
 if(!IsInGameThread()||!World||World->GetNetMode()==NM_DedicatedServer
    ||!IsValid(Listener)||!Listener->IsLocallyControlled()||Listener!=UGameplayStatics::GetPlayerPawn(World,0)
    ||Listener->GetWorld()!=World)return;
 // Replace the voice without briefly restoring the background mix between lines.
 // Unrecorded or muted replies still end the old line and restore normal gains.
 DetachDialogueVoice();
 if(!IsValid(Speaker)||Speaker->IsActorBeingDestroyed()||Speaker->GetWorld()!=World
    ||!IsValid(Recording)||Recording->IsLooping()||DialogueVolume*MasterVolume<=0.f){
  RefreshDialogueMix();return;
 }
 // Use the undilated audio clock, which stops while the world is paused.
 constexpr double MaxDialogueSeconds=300.0;
 constexpr double CompletionGraceSeconds=5.0;
 const double AudioNow=World->GetAudioTimeSeconds();
 const double Duration=Recording->GetDuration();
 if(!FMath::IsFinite(AudioNow)||AudioNow<0.0){
  RefreshDialogueMix();return;
 }
 const double WatchdogSeconds=FMath::IsFinite(Duration)&&Duration>0.0
    ?FMath::Min(Duration+CompletionGraceSeconds,MaxDialogueSeconds):MaxDialogueSeconds;
 DialogueVoice=UGameplayStatics::CreateSound2D(World,Recording,DialogueVolume*MasterVolume,1.f,0.f,nullptr,false,true);
 if(IsValid(DialogueVoice.Get())){
  DialogueListener=Listener;DialogueSpeaker=Speaker;
  DialogueStartedAt=AudioNow;DialogueDeadline=AudioNow+WatchdogSeconds;
  DialogueVoice->OnAudioFinishedNative.AddUObject(this,&UMoonfallSfxSubsystem::OnDialogueFinished);
  DialogueVoice->Play();
 }
 RefreshDialogueMix();
}
void UMoonfallSfxSubsystem::StopManagedLayer(TObjectPtr<UAudioComponent>& Layer,TObjectPtr<UAudioComponent>& Retiring,FName& Current){
 if(IsValid(Layer.Get()))Layer->Stop();
 if(IsValid(Retiring.Get()))Retiring->Stop();
 Layer=nullptr;Retiring=nullptr;Current=NAME_None;
}
void UMoonfallSfxSubsystem::SetAmbienceVolume(float Volume){
 if(!IsInGameThread()||!FMath::IsFinite(Volume))return;
 AmbienceVolume=FMath::Clamp(Volume,0.f,1.f);
 if(AmbienceVolume*MasterVolume<=0.f){
  StopManagedLayer(RegionAmbience,RetiringRegionAmbience,RegionAmbienceCue);
  StopManagedLayer(WeatherAmbience,RetiringWeatherAmbience,WeatherAmbienceCue);
  return;
 }
 if(RegionAmbienceCue.IsNone())NextAmbienceRefresh=-1.0;
 if(IsValid(RegionAmbience.Get()))RegionAmbience->SetVolumeMultiplier(.20f*AmbienceVolume*MasterVolume*DialogueAmbienceGain());
 if(IsValid(WeatherAmbience.Get()))WeatherAmbience->SetVolumeMultiplier(.16f*AmbienceVolume*MasterVolume*DialogueAmbienceGain());
 if(IsValid(RetiringRegionAmbience.Get()))RetiringRegionAmbience->SetVolumeMultiplier(.20f*AmbienceVolume*MasterVolume*DialogueAmbienceGain());
 if(IsValid(RetiringWeatherAmbience.Get()))RetiringWeatherAmbience->SetVolumeMultiplier(.16f*AmbienceVolume*MasterVolume*DialogueAmbienceGain());
}
void UMoonfallSfxSubsystem::SetMusicVolume(float Volume){
 if(!IsInGameThread()||!FMath::IsFinite(Volume))return;
 MusicVolume=FMath::Clamp(Volume,0.f,1.f);
 if(MusicVolume*MasterVolume<=0.f){
  StopManagedLayer(MusicLayer,RetiringMusic,MusicCue);
  return;
 }
 if(MusicCue.IsNone())NextAmbienceRefresh=-1.0;
 if(IsValid(MusicLayer.Get()))MusicLayer->SetVolumeMultiplier(.30f*MusicVolume*MasterVolume*DialogueMusicGain());
 if(IsValid(RetiringMusic.Get()))RetiringMusic->SetVolumeMultiplier(.30f*MusicVolume*MasterVolume*DialogueMusicGain());
}
void UMoonfallSfxSubsystem::EmitDragonEvent(AActor* Dragon,FName Cue){
 if(!IsInGameThread()||!IsValid(Dragon)||Dragon->IsActorBeingDestroyed()||!GetWorld()
    ||Dragon->GetWorld()!=GetWorld()||GetWorld()->GetNetMode()==NM_DedicatedServer)return;
 static const FName Allowed[]={FName(TEXT("DragonRoar")),FName(TEXT("DragonBreath")),
  FName(TEXT("DragonWingbeat")),FName(TEXT("DragonTakeoff")),FName(TEXT("DragonLand")),
  FName(TEXT("DragonBite")),FName(TEXT("DragonFeed")),FName(TEXT("DragonDefeat"))};
 for(const FName Name:Allowed)if(Cue==Name){Emit(Dragon,Cue,Dragon->GetActorLocation());return;}
}
void UMoonfallSfxSubsystem::EmitDragonVariantEvent(AActor* Dragon,FName Cue,int32 Family,int32 Identity){
 if(!IsInGameThread()||!IsValid(Dragon)||Dragon->IsActorBeingDestroyed()||!GetWorld()
    ||Dragon->GetWorld()!=GetWorld()||GetWorld()->GetNetMode()==NM_DedicatedServer)return;
 static const FName Allowed[]={FName(TEXT("DragonRoar")),FName(TEXT("DragonBreath")),
  FName(TEXT("DragonWingbeat")),FName(TEXT("DragonTakeoff")),FName(TEXT("DragonLand")),
  FName(TEXT("DragonBite")),FName(TEXT("DragonFeed")),FName(TEXT("DragonDefeat"))};
 bool bAllowed=false;for(const FName Name:Allowed)if(Cue==Name){bAllowed=true;break;}
 if(!bAllowed)return;
 static const TCHAR* Families[]={TEXT("Fire"),TEXT("Frost"),TEXT("Storm"),TEXT("Void"),
  TEXT("Celestial"),TEXT("Nature"),TEXT("Stone"),TEXT("Water")};
 USoundBase* Variant=nullptr;
 if(Family>=0&&Family<UE_ARRAY_COUNT(Families)&&(Cue==Allowed[0]||Cue==Allowed[1])){
  const FName Key(*FString::Printf(TEXT("%s%s"),*Cue.ToString(),Families[Family]));
  if(const auto* Entry=Bank.Find(Key))Variant=Entry->Get();
 }
 // Stable individual pitch, no random state or gameplay mutation. Keep base
 // cue for shared rate limits and priority; a missing variant falls back.
 const float Pitch=Identity>=0?.88f+float(uint32(Identity)%25u)*.01f:1.f;
 TrackBossMusic(Dragon,Cue,Dragon->GetActorLocation());
 Play(Dragon,Cue,Dragon->GetActorLocation(),false,Variant,Pitch);
}
void UMoonfallSfxSubsystem::PruneBossMusic(double Now){
 for(auto It=BossMusicLeases.CreateIterator();It;++It){
  const AActor* Boss=It.Key().Get();
  if(!FMath::IsFinite(Now)||!IsValid(Boss)||Boss->IsActorBeingDestroyed()
     ||!FMath::IsFinite(It.Value())||Now>It.Value()||Now<It.Value()-BossMusicLeaseSeconds)
   It.RemoveCurrent();
 }
}
bool UMoonfallSfxSubsystem::HasActiveBossMusic(double Now,const FVector& ListenerPosition){
 PruneBossMusic(Now);
 for(const auto& Lease:BossMusicLeases){
  const AActor* Boss=Lease.Key.Get();
  if(IsValid(Boss)&&!Boss->GetActorLocation().ContainsNaN()
     &&FVector::DistSquared(Boss->GetActorLocation(),ListenerPosition)<=FMath::Square(HearRange))return true;
 }
 return false;
}
void UMoonfallSfxSubsystem::TrackBossMusic(const AActor* Source,FName Cue,const FVector& Position){
 UWorld* World=GetWorld();
 if(!IsValid(Source)||!World||World->GetNetMode()==NM_DedicatedServer)return;
 const TWeakObjectPtr<AActor> Key(const_cast<AActor*>(Source));
 if(Cue==FName(TEXT("EnemyDefeat"))||Cue==FName(TEXT("DragonDefeat"))){
  BossMusicLeases.Remove(Key);return;
 }
 if(Cue!=FName(TEXT("BossTell"))&&Cue!=FName(TEXT("BossPhase"))&&Cue!=FName(TEXT("DivineRelease"))
    &&Cue!=FName(TEXT("DragonRoar"))&&Cue!=FName(TEXT("DragonBreath")))return;
 const auto* Listener=UGameplayStatics::GetPlayerPawn(World,0);
 const double Now=World->GetTimeSeconds();
 if(!IsValid(Listener)||!Listener->IsLocallyControlled()||!FMath::IsFinite(Now)
    ||Position.ContainsNaN()||Listener->GetActorLocation().ContainsNaN()
    ||FVector::DistSquared(Position,Listener->GetActorLocation())>FMath::Square(HearRange))return;
 PruneBossMusic(Now);
 if(!BossMusicLeases.Contains(Key)&&BossMusicLeases.Num()>=MaxBossMusicSources){
  // Evict the oldest lease first; the newest nearby warning remains audible.
  TWeakObjectPtr<AActor> Oldest;
  double OldestExpiry=TNumericLimits<double>::Max();
  for(const auto& Lease:BossMusicLeases)if(Lease.Value<OldestExpiry){
   Oldest=Lease.Key;OldestExpiry=Lease.Value;
  }
  BossMusicLeases.Remove(Oldest);
 }
 BossMusicLeases.Add(Key,Now+BossMusicLeaseSeconds);
}
void UMoonfallSfxSubsystem::Emit(const AActor* Source,FName Cue,const FVector& Position,bool bLocal2D,USoundBase* Override){
 if(!IsInGameThread()||!IsValid(Source)||Source->IsActorBeingDestroyed()||!Source->GetWorld())return;
 if(auto* Audio=Source->GetWorld()->GetSubsystem<UMoonfallSfxSubsystem>()){
  Audio->TrackBossMusic(Source,Cue,Position);
  Audio->Play(Source,Cue,Position,bLocal2D,Override);
 }
}
bool UMoonfallSfxSubsystem::ReserveCriticalVoice(){
 // Prefer the oldest lowest-priority voice. Never interrupt another critical warning.
 int32 Victim=INDEX_NONE;
 int32 LowestPriority=2;
 for(int32 Index=0;Index<ActiveSfx.Num();++Index){
  if(ActiveSfx[Index].Priority<LowestPriority){
   LowestPriority=ActiveSfx[Index].Priority;
   Victim=Index;
   if(LowestPriority==0)break;
  }
 }
 if(Victim==INDEX_NONE)return false;
 const auto Component=ActiveSfx[Victim].Component;
 ActiveSfx.RemoveAt(Victim);
 if(auto* Voice=Component.Get())Voice->Stop();
 return true;
}
void UMoonfallSfxSubsystem::Play(const AActor* Source,FName Cue,const FVector& Position,bool bLocal2D,USoundBase* Override,float Pitch){
 UWorld* World=GetWorld();
 if(!World||!World->IsGameWorld()||World->GetNetMode()==NM_DedicatedServer
    ||!IsValid(Source)||Source->IsActorBeingDestroyed()||Source->GetWorld()!=World
    ||!KnownCue(Cue)||Position.ContainsNaN()||SfxVolume<=0.f||MasterVolume<=0.f)return;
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
 if(LastBudgetTime<0.0||Now<LastBudgetTime){
  RecentStarts.Reset();LastCueAt.Reset();RecentCriticalCues.Reset();
 }
 LastBudgetTime=Now;
 // At most 16 successful starts are retained. Rejected requests do not consume budget.
 RecentStarts.RemoveAll([Now](double StartedAt){return Now-StartedAt>=WindowSeconds;});
 const int32 WindowCount=RecentStarts.Num();
 if(WindowCount>=MaxStartsPerWindow)return;
 const int32 Priority=CuePriority(Cue);
 const int32 StartLimit=Priority==2?MaxStartsPerWindow:Priority==1?12:8;
 if(WindowCount>=StartLimit)return;
 const bool bCritical=Priority==2;
 if(bCritical){
  // Keep only the short dedupe horizon within the rolling start budget.
  RecentCriticalCues.RemoveAll([Now](const FRecentCriticalCue& Entry){
   return !Entry.Source.IsValid()||Now<Entry.StartedAt||Now-Entry.StartedAt>=CueInterval;
  });
  for(const auto& Entry:RecentCriticalCues)
   if(Entry.Source.Get()==Source&&Entry.Cue==Cue)return;
 }else if(const double* Previous=LastCueAt.Find(Cue)){
  if(Now>=*Previous&&Now-*Previous<CueInterval)return;
 }
 RefreshSfxGains();
 if(ActiveSfx.Num()>=32&&(!bCritical||!ReserveCriticalVoice()))return;
 const int32 VoiceLimit=Priority==2?32:Priority==1?28:20;
 if(ActiveSfx.Num()>=VoiceLimit)return;
 const float Gain=SfxVolume*MasterVolume*DialogueSfxGain(Priority);
 const float SafePitch=FMath::IsFinite(Pitch)?FMath::Clamp(Pitch,.75f,1.25f):1.f;
 UAudioComponent* Voice=bLocal2D?UGameplayStatics::SpawnSound2D(World,Sound,Gain,SafePitch):
  UGameplayStatics::SpawnSoundAtLocation(World,Sound,Position,FRotator::ZeroRotator,Gain,SafePitch,0.f,SpatialAttenuation.Get());
 if(IsValid(Voice)){
  ApplySfxFilter(Voice,bLocal2D);
  ActiveSfx.Add(FActiveSfxVoice{TWeakObjectPtr<UAudioComponent>(Voice),Priority,bLocal2D});
  if(bCritical){
   if(RecentCriticalCues.Num()>=MaxStartsPerWindow)RecentCriticalCues.RemoveAt(0);
   RecentCriticalCues.Add(FRecentCriticalCue{TWeakObjectPtr<AActor>(const_cast<AActor*>(Source)),Cue,Now});
  }else LastCueAt.Add(Cue,Now);
  RecentStarts.Add(Now);
 }
}

void UMoonfallSfxSubsystem::RegisterDungeon(AMoonfallDungeonLayout* Dungeon){
 if(!IsInGameThread()||!IsValid(Dungeon)||!GetWorld()||Dungeon->GetWorld()!=GetWorld()||GetWorld()->GetNetMode()==NM_DedicatedServer)return;
 AcousticDungeons.RemoveAll([](const auto& Entry){return !Entry.IsValid();});
 if(AcousticDungeons.Num()<64)AcousticDungeons.AddUnique(TWeakObjectPtr<AMoonfallDungeonLayout>(Dungeon));
}
void UMoonfallSfxSubsystem::UnregisterDungeon(AMoonfallDungeonLayout* Dungeon){
 AcousticDungeons.RemoveAll([Dungeon](const auto& Entry){return !Entry.IsValid()||Entry.Get()==Dungeon;});
}
bool UMoonfallSfxSubsystem::IsDungeonInterior(const FVector& Position) const{
 if(Position.ContainsNaN())return false;
 for(const auto& Entry:AcousticDungeons){
  const auto* Dungeon=Entry.Get();
  if(!IsValid(Dungeon)||Dungeon->IsActorBeingDestroyed())continue;
  const FVector Local=Dungeon->GetActorTransform().InverseTransformPosition(Position);
  if(Local.ContainsNaN())continue;
  // Chamber floors extend half a chamber beyond the end centers.
  // Leave entrance apron outside the enclosed acoustic zone.
  if(Local.X>=260.0&&Local.X<=(AMoonfallDungeonLayout::ChamberCount-.5)*AMoonfallDungeonLayout::ChamberLength
     &&FMath::Abs(Local.Y)<AMoonfallDungeonLayout::ChamberWidth*.5-20.0
     &&Local.Z>=-40.0&&Local.Z<=300.0)return true;
 }
 return false;
}
void UMoonfallSfxSubsystem::ApplySfxFilter(UAudioComponent* Voice,bool bLocal2D) const{
 if(!IsValid(Voice))return;
 // World acoustics affect spatial sounds, not direct player feedback.
 const bool bFiltered=!bLocal2D&&(bListenerSubmerged||bListenerInDungeon);
 Voice->SetLowPassFilterEnabled(bFiltered);
 if(bFiltered)Voice->SetLowPassFilterFrequency(bListenerSubmerged?950.f:7800.f);
}
void UMoonfallSfxSubsystem::UpdateSfxFilters(){
 for(const auto& Entry:ActiveSfx)ApplySfxFilter(Entry.Component.Get(),Entry.bLocal2D);
}
void UMoonfallSfxSubsystem::ClearReverb(){
 if(ActiveReverbMode!=0&&GetWorld())
  UGameplayStatics::DeactivateReverbEffect(GetWorld(),FName(TEXT("Moonfall.ListenerAcoustics")));
 ActiveReverbMode=0;
}
void UMoonfallSfxSubsystem::RefreshReverb(){
 UWorld* World=GetWorld();
 if(!World||World->GetNetMode()==NM_DedicatedServer)return;
 const int32 Desired=MasterVolume<=0.f?0:bListenerSubmerged?2:bListenerInDungeon?1:0;
 if(Desired==ActiveReverbMode)return;
 if(Desired==0){ClearReverb();return;}
 UReverbEffect* Effect=Desired==2?UnderwaterReverb.Get():DungeonReverb.Get();
 if(!IsValid(Effect)){ClearReverb();return;}
 UGameplayStatics::ActivateReverbEffect(World,Effect,FName(TEXT("Moonfall.ListenerAcoustics")),10.f,.55f,.35f);
 ActiveReverbMode=Desired;
}
void UMoonfallSfxSubsystem::StopAmbience(){
 ClearReverb();
 if(IsValid(RegionAmbience.Get()))RegionAmbience->Stop();
 if(IsValid(WeatherAmbience.Get()))WeatherAmbience->Stop();
 if(IsValid(RetiringRegionAmbience.Get()))RetiringRegionAmbience->Stop();
 if(IsValid(RetiringWeatherAmbience.Get()))RetiringWeatherAmbience->Stop();
 RetiringRegionAmbience=nullptr;RetiringWeatherAmbience=nullptr;
 if(IsValid(MusicLayer.Get()))MusicLayer->Stop();
 if(IsValid(RetiringMusic.Get()))RetiringMusic->Stop();
 RetiringMusic=nullptr;MusicLayer=nullptr;MusicCue=NAME_None;
 RegionAmbience=nullptr;WeatherAmbience=nullptr;
 RegionAmbienceCue=NAME_None;WeatherAmbienceCue=NAME_None;
 AmbienceListener.Reset();NextAmbienceRefresh=-1.0;
 bListenerInDungeon=false;bListenerSubmerged=false;UpdateSfxFilters();
}
void UMoonfallSfxSubsystem::UpdateAmbienceLayer(TObjectPtr<UAudioComponent>& Layer,TObjectPtr<UAudioComponent>& Retiring,FName& Current,FName Desired,float Gain,float ChannelVolume){
 constexpr float AmbienceFadeSeconds=.8f;
 // Muting is immediate; no old layers survive a zero-volume update.
 if(ChannelVolume<=0.f){
  if(IsValid(Layer.Get()))Layer->Stop();
  if(IsValid(Retiring.Get()))Retiring->Stop();
  Layer=nullptr;Retiring=nullptr;Current=NAME_None;return;
 }
 if(IsValid(Retiring.Get())&&!Retiring->IsPlaying())Retiring=nullptr;
 const bool bChanged=Current!=Desired;
 if(bChanged){
  // Only one outgoing voice per layer even when crossing boundaries rapidly.
  if(IsValid(Retiring.Get()))Retiring->Stop();
  Retiring=nullptr;
  if(IsValid(Layer.Get())&&Layer->IsPlaying()){
   Retiring=Layer;
   Retiring->FadeOut(AmbienceFadeSeconds,0.f);
  }
  Layer=nullptr;Current=Desired;
 }
 if(Desired.IsNone()||(IsValid(Layer.Get())&&Layer->IsPlaying()))return;
 if(IsValid(Layer.Get())){Layer->Stop();Layer=nullptr;}
 const auto* Entry=Bank.Find(Desired);
 if(!Entry||!IsValid(Entry->Get()))return;
 // Finite prototype beds can repeat; looping beds stay active.
 Layer=UGameplayStatics::CreateSound2D(GetWorld(),Entry->Get(),Gain*ChannelVolume,1.f,0.f,nullptr,false,true);
 if(IsValid(Layer.Get())){
  if(bChanged)Layer->FadeIn(AmbienceFadeSeconds,1.f);
  else Layer->Play();
 }
}
void UMoonfallSfxSubsystem::UpdateMusicLayer(FName Desired){
 constexpr float FadeSeconds=.65f;
 const float Gain=.30f*MusicVolume*MasterVolume*DialogueMusicGain();
 if(Gain<=0.f){
  StopManagedLayer(MusicLayer,RetiringMusic,MusicCue);
  return;
 }
 if(IsValid(RetiringMusic.Get())&&!RetiringMusic->IsPlaying())RetiringMusic=nullptr;
 if(MusicCue!=Desired){
  // Exactly one retiring component; rapid changes cannot pile up voices.
  if(IsValid(RetiringMusic.Get()))RetiringMusic->Stop();
  RetiringMusic=nullptr;
  if(IsValid(MusicLayer.Get())&&MusicLayer->IsPlaying()){
   RetiringMusic=MusicLayer;
   RetiringMusic->FadeOut(FadeSeconds,0.f);
  }
  MusicLayer=nullptr;MusicCue=Desired;
 }
 if(Desired.IsNone()||(IsValid(MusicLayer.Get())&&MusicLayer->IsPlaying()))return;
 const auto* Entry=Bank.Find(Desired);
 if(!Entry||!IsValid(Entry->Get()))return;
 MusicLayer=UGameplayStatics::CreateSound2D(GetWorld(),Entry->Get(),Gain,1.f,0.f,nullptr,false,true);
 if(IsValid(MusicLayer.Get()))MusicLayer->FadeIn(FadeSeconds,1.f);
}
void UMoonfallSfxSubsystem::RefreshAmbience(APawn* Listener,bool bSubmerged,bool bEnabled,bool bCombat,bool bSanctuary){
 UWorld* World=GetWorld();
 if(!IsInGameThread()||!World||World->GetNetMode()==NM_DedicatedServer)return;
 if(!bEnabled||World->IsPaused()||!IsValid(Listener)
    ||!Listener->IsLocallyControlled()||Listener!=UGameplayStatics::GetPlayerPawn(World,0)
    ||Listener->GetActorLocation().ContainsNaN()){
  if(IsValid(RegionAmbience.Get())||IsValid(WeatherAmbience.Get())||IsValid(RetiringRegionAmbience.Get())||IsValid(RetiringWeatherAmbience.Get())||!RegionAmbienceCue.IsNone()||!WeatherAmbienceCue.IsNone()||!MusicCue.IsNone()||ActiveReverbMode!=0||IsValid(RetiringMusic.Get())||bListenerInDungeon||bListenerSubmerged)StopAmbience();
  if(!IsValid(DialogueVoice.Get())||!bEnabled||!IsValid(Listener)||!Listener->IsLocallyControlled()
     ||Listener!=UGameplayStatics::GetPlayerPawn(World,0)||DialogueListener.Get()!=Listener
     ||!DialogueSpeaker.IsValid())ClearDialogue();
  return;
 }
 if(AmbienceListener.Get()!=Listener){StopAmbience();AmbienceListener=Listener;}
 const double Now=World->GetTimeSeconds();
 if(!FMath::IsFinite(Now)){ClearDialogue();StopAmbience();return;}
 if(IsValid(DialogueVoice.Get())&&IsDialogueExpired(World->GetAudioTimeSeconds()))ClearDialogue();
 // Water entry/exit is an explicit state transition; do not delay it by the ambient poll interval.
 const bool bWaterTransition=bSubmerged!=bListenerSubmerged;
 if(!bWaterTransition&&Now<NextAmbienceRefresh&&NextAmbienceRefresh-Now<=.5)return;
 NextAmbienceRefresh=Now+.5;
 if(!IsValid(DialogueVoice.Get())||!DialogueVoice->IsPlaying()||DialogueListener.Get()!=Listener||!DialogueSpeaker.IsValid()||!bEnabled)ClearDialogue();
 else RefreshDialogueMix();
 const bool bDungeon=IsDungeonInterior(Listener->GetActorLocation());
 if(bDungeon!=bListenerInDungeon||bSubmerged!=bListenerSubmerged){bListenerInDungeon=bDungeon;bListenerSubmerged=bSubmerged;UpdateSfxFilters();RefreshReverb();}
 const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(Listener->GetActorLocation().X);
 static const FName Regions[]={FName(TEXT("AmbAshen")),FName(TEXT("AmbForest")),FName(TEXT("AmbHollow")),
  FName(TEXT("AmbFoundry")),FName(TEXT("AmbFrost")),FName(TEXT("AmbEclipse"))};
 const FName RegionCue=bSubmerged?FName(TEXT("AmbUnderwater")):bDungeon?FName(TEXT("AmbDungeon")):
  Region>=0&&Region<UE_ARRAY_COUNT(Regions)?Regions[Region]:NAME_None;
 FName WeatherCue=NAME_None;
 if(!bSubmerged&&!bDungeon&&Region>=0&&Region<UE_ARRAY_COUNT(Regions)){
  using namespace MoonfallLivingSimulation;
  switch(WeatherFor(Region,Phase(Now,360.f))){
   case EWeather::Rain:WeatherCue=FName(TEXT("AmbRain"));break;
   case EWeather::Storm:WeatherCue=FName(TEXT("AmbStorm"));break;
   case EWeather::Snow:WeatherCue=FName(TEXT("AmbSnow"));break;
   case EWeather::Ash:WeatherCue=FName(TEXT("AmbAsh"));break;
   default:break;
  }
 }
 UpdateAmbienceLayer(RegionAmbience,RetiringRegionAmbience,RegionAmbienceCue,RegionCue,.20f,AmbienceVolume*MasterVolume*DialogueAmbienceGain());
 UpdateAmbienceLayer(WeatherAmbience,RetiringWeatherAmbience,WeatherAmbienceCue,WeatherCue,.16f,AmbienceVolume*MasterVolume*DialogueAmbienceGain());
 static const FName MusicRegions[]={FName(TEXT("MusicAshen")),FName(TEXT("MusicForest")),FName(TEXT("MusicHollow")),
  FName(TEXT("MusicFoundry")),FName(TEXT("MusicFrost")),FName(TEXT("MusicEclipse"))};
 const bool bBossActive=HasActiveBossMusic(Now,Listener->GetActorLocation());
 const FName DesiredMusic=bBossActive?FName(TEXT("MusicBoss")):bCombat?FName(TEXT("MusicCombat")):
  bDungeon?FName(TEXT("MusicDungeon")):bSanctuary?FName(TEXT("MusicSanctuary")):Region>=0&&Region<UE_ARRAY_COUNT(MusicRegions)?MusicRegions[Region]:NAME_None;
 UpdateMusicLayer(DesiredMusic);
}
