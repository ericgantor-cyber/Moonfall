#include "MoonfallNorthWeatherActor.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallNorthWeatherPreview.h"
#include "MoonfallNorthPrecipitation.h"
#include "MoonfallNorthAmbientEvents.h"
#include "MoonfallNorthFootstepPolicy.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MoonfallNorthWeatherRange.h"
#include "MoonfallNorthContinentActor.h"
#include "MoonfallNorthContinentLayout.h"
#include "MoonfallNorthProvinceWeather.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"
#include "CollisionQueryParams.h"

AMoonfallNorthWeatherActor::AMoonfallNorthWeatherActor() {
 PrimaryActorTick.bCanEverTick=false;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("WeatherRoot")));
 AmbienceA=CreateDefaultSubobject<UAudioComponent>(TEXT("RegionalAmbienceA"));
 AmbienceB=CreateDefaultSubobject<UAudioComponent>(TEXT("RegionalAmbienceB"));
 AmbientEventAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("RegionalAmbientEvent"));
 FootstepAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("RegionalFootsteps"));
 InteriorLoopAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("InteriorAmbience"));
 InteriorCueAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("InteriorActivity"));
 for(auto* Audio:{AmbienceA.Get(),AmbienceB.Get(),AmbientEventAudio.Get(),FootstepAudio.Get(),InteriorLoopAudio.Get(),InteriorCueAudio.Get()}){
  Audio->SetupAttachment(GetRootComponent());
  Audio->SetAutoActivate(false);
  Audio->bAllowSpatialization=false;
 }
 WeatherLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("ClimateAccent"));
 WeatherLight->SetupAttachment(GetRootComponent());
 WeatherLight->SetRelativeLocation(FVector(0.f,0.f,350.f));
 WeatherLight->SetAttenuationRadius(650.f);
 WeatherLight->SetIntensity(0.f);
 WeatherLight->SetVisibility(false);
 WeatherLight->SetCastShadows(false);
 WeatherText=CreateDefaultSubobject<UTextRenderComponent>(TEXT("WeatherLabel"));
 WeatherText->SetupAttachment(GetRootComponent());
 WeatherText->SetRelativeLocation(FVector(0.f,0.f,160.f));
 WeatherText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
 WeatherText->SetWorldSize(55.f);
 WeatherText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 WeatherText->SetGenerateOverlapEvents(false);
 WeatherText->SetVisibility(false);
 WeatherParticles=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WeatherParticles"));
 WeatherParticles->SetupAttachment(GetRootComponent());
 WeatherParticles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 WeatherParticles->SetGenerateOverlapEvents(false);
 WeatherParticles->SetCastShadow(false);
 WeatherParticles->SetCanEverAffectNavigation(false);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(Cube.Succeeded()) WeatherParticles->SetStaticMesh(Cube.Object);
}
void AMoonfallNorthWeatherActor::OnConstruction(const FTransform& Transform) {
 Super::OnConstruction(Transform);
 RefreshWeatherPreview();
}
void AMoonfallNorthWeatherActor::BeginPlay() {
 Super::BeginPlay();
 WeatherStep=0;
 ParticleStep=0;
 bWeatherRuntimeInitialized=true;
 SetWeatherPreviewEnabled(bEnableWeatherPreview);
}
void AMoonfallNorthWeatherActor::EndPlay(const EEndPlayReason::Type Reason) {
 GetWorldTimerManager().ClearTimer(WeatherTimer);
 GetWorldTimerManager().ClearTimer(ProximityTimer);
 bWeatherRuntimeInitialized=false;
 bWeatherActive=false;
 DeactivateWeatherPreview();
 Super::EndPlay(Reason);
}
void AMoonfallNorthWeatherActor::SetWeatherPreviewEnabled(bool bEnabled) {
 bEnableWeatherPreview=bEnabled;
 if(!bWeatherRuntimeInitialized) {
  RefreshWeatherPreview();
  return;
 }
 // Reset both timers when toggled, even if an earlier preview was active.
 GetWorldTimerManager().ClearTimer(WeatherTimer);
 GetWorldTimerManager().ClearTimer(ProximityTimer);
 bWeatherActive=false;
 DeactivateWeatherPreview();
 if(!bEnabled || (!bFollowPlayerProvince && !MoonfallNorth::ValidZone(ProvinceIndex))) return;
 CheckWeatherProximity();
 // The 5Hz animation is enabled only near the local player; 1Hz monitoring
 // does not manipulate global weather, cameras or player controls.
 GetWorldTimerManager().SetTimer(ProximityTimer,this,
   &AMoonfallNorthWeatherActor::CheckWeatherProximity,1.0f,true);
}
void AMoonfallNorthWeatherActor::SetWeatherProvinceIndex(int32 NewProvinceIndex) {
 ProvinceIndex=NewProvinceIndex;
 WeatherStep=0;
 ParticleStep=0;
 if(bWeatherRuntimeInitialized) SetWeatherPreviewEnabled(bEnableWeatherPreview);
 else RefreshWeatherPreview();
}
void AMoonfallNorthWeatherActor::DeactivateWeatherPreview() {
 StopRegionalAmbience();
 ResetInteriorAcoustics();
 StopInteriorSoundscape();
 ResetFootsteps();
 if(IsValid(AmbientEventAudio))AmbientEventAudio->Stop();
 if(IsValid(WeatherLight)) WeatherLight->SetVisibility(false);
 if(IsValid(WeatherText)) WeatherText->SetVisibility(false);
 if(IsValid(WeatherParticles)) WeatherParticles->ClearInstances();
}
void AMoonfallNorthWeatherActor::CheckWeatherProximity() {
 if(!bEnableWeatherPreview ||
    (!bFollowPlayerProvince && !MoonfallNorth::ValidZone(ProvinceIndex))) {
  bWeatherActive=false;
  GetWorldTimerManager().ClearTimer(WeatherTimer);
  GetWorldTimerManager().ClearTimer(ProximityTimer);
  DeactivateWeatherPreview();
  return;
 }
 const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
 if(bFollowPlayerProvince) {
  // Resolve once: no per-second world-wide actor search and no new actors.
  if(!bContinentLookupAttempted) {
   bContinentLookupAttempted=true;
   NorthernContinent=Cast<AMoonfallNorthContinentActor>(
     UGameplayStatics::GetActorOfClass(this,AMoonfallNorthContinentActor::StaticClass()));
  }
  const AMoonfallNorthContinentActor* Continent=NorthernContinent.Get();
  int32 ClosestProvince=INDEX_NONE;
  if(IsValid(Player) && IsValid(Continent)) {
   // Use continent-local coordinates: translated/rotated/scale-adjusted
   // editor greybox actors must not select the wrong province.
   const FVector LocalPosition=Continent->GetActorTransform()
     .InverseTransformPosition(Player->GetActorLocation());
   if(FMath::IsFinite(LocalPosition.X) && FMath::IsFinite(LocalPosition.Y)
      && FMath::Abs(LocalPosition.X)<1000000.0
      && FMath::Abs(LocalPosition.Y)<1000000.0) {
    ClosestProvince=MoonfallNorth::ChooseWeatherProvince(
      FMath::RoundToInt(LocalPosition.X),
      FMath::RoundToInt(LocalPosition.Y),bWeatherActive?ProvinceIndex:-1);
   }
  }
  if(ClosestProvince!=INDEX_NONE && IsValid(Player)) {
   // Effects are local to the player, never collision-enabled.
   SetActorLocation(Player->GetActorLocation());
   if(ProvinceIndex!=ClosestProvince) {
    if(IsValid(AmbientEventAudio))AmbientEventAudio->Stop();
    ProvinceIndex=ClosestProvince;
    WeatherStep=0;
    ParticleStep=0;
    if(bWeatherActive) RefreshWeatherPreview();
   }
  } else {
   if(bWeatherActive) {
    bWeatherActive=false;
    GetWorldTimerManager().ClearTimer(WeatherTimer);
    DeactivateWeatherPreview();
   }
   return;
  }
 }
 // Hysteresis prevents timer/mesh thrashing when the player moves
 // repeatedly across the activation boundary. Recover invalid editor data.
 const float Radius=FMath::IsFinite(WeatherActivationRadiusCm)
   ? FMath::Clamp(WeatherActivationRadiusCm,800.f,8000.f) : 2500.f;
 const bool bShouldActivate=IsValid(Player) &&
   MoonfallNorth::WithinWeatherRange(bWeatherActive,
     static_cast<float>(FVector::DistSquared(
       Player->GetActorLocation(),GetActorLocation())),Radius);
 if(bShouldActivate)DetectInteriorAudio();
 if(bShouldActivate==bWeatherActive){if(bWeatherActive)RefreshRegionalAmbience();return;}
 bWeatherActive=bShouldActivate;
 if(bWeatherActive) {
  RefreshWeatherPreview();
  GetWorldTimerManager().SetTimer(WeatherTimer,this,
    &AMoonfallNorthWeatherActor::AdvanceWeatherPreview,0.2f,true);
 } else {
  GetWorldTimerManager().ClearTimer(WeatherTimer);
  DeactivateWeatherPreview();
 }
}
void AMoonfallNorthWeatherActor::AdvanceWeatherPreview() {
 if(!bWeatherActive || !bEnableWeatherPreview ||
    !MoonfallNorth::ValidZone(ProvinceIndex)) return;
 if(bFollowPlayerProvince){
  const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
  if(!IsValid(Player)){CheckWeatherProximity();return;}
  SetActorLocation(Player->GetActorLocation());
 }
 ParticleStep=(ParticleStep+1)%MoonfallNorth::PrecipitationSteps;
 AdvanceInteriorAcoustics();
 AdvanceCombatDucking();
 AdvanceInteriorSoundscape();
 AdvanceAmbientEvent();
 AdvanceFootsteps();
 // Animate precipitation at 5Hz, but only update light/text every 2s.
 // Text creation and light color/intensity changes are not needed each step.
 if(ParticleStep%10==0) {
  WeatherStep=(WeatherStep+1)%MoonfallNorth::WeatherPreviewSteps;
  RefreshWeatherPreview();
 } else {
  RefreshWeatherParticles();
 }
}
void AMoonfallNorthWeatherActor::RefreshWeatherPreview() {
 RefreshRegionalAmbience();
 if(!IsValid(WeatherLight) || !IsValid(WeatherText) || !IsValid(WeatherParticles)) return;
 const auto* Climate=MoonfallNorth::ClimateFor(ProvinceIndex);
 if(!bEnableWeatherPreview || !Climate || (bWeatherRuntimeInitialized && !bWeatherActive)) {
  WeatherLight->SetVisibility(false);
  WeatherText->SetVisibility(false);
  WeatherParticles->ClearInstances();
  return;
 }
 const FColor Color(Climate->Red,Climate->Green,Climate->Blue);
 WeatherLight->SetLightColor(Color);
 WeatherLight->SetIntensity(static_cast<float>(
   MoonfallNorth::PreviewBrightness(ProvinceIndex,WeatherStep)));
 WeatherLight->SetVisibility(true);
 WeatherText->SetText(FText::FromString(UTF8_TO_TCHAR(Climate->Name)));
 WeatherText->SetTextRenderColor(Color);
 WeatherText->SetVisibility(bShowWeatherLabel);
 RefreshWeatherParticles();
}
void AMoonfallNorthWeatherActor::StopRegionalAmbience(){
 if(IsValid(AmbienceA))AmbienceA->Stop();
 if(IsValid(AmbienceB))AmbienceB->Stop();
 ActiveAmbienceProvince=INDEX_NONE;
}
void AMoonfallNorthWeatherActor::RefreshRegionalAmbience(){
 if(!bWeatherRuntimeInitialized||!bWeatherActive||!bEnableWeatherPreview||
    !bEnableRegionalAmbience||!RegionalAmbience.IsValidIndex(ProvinceIndex)||
    !IsValid(AmbienceA)||!IsValid(AmbienceB)||!IsValid(RegionalAmbience[ProvinceIndex])){
  if(ActiveAmbienceProvince!=INDEX_NONE||(IsValid(AmbienceA)&&AmbienceA->IsPlaying())||(IsValid(AmbienceB)&&AmbienceB->IsPlaying()))StopRegionalAmbience();
  return;
 }
 const float Volume=AmbientVolume();
 if(Volume<=0.f){if(ActiveAmbienceProvince!=INDEX_NONE)StopRegionalAmbience();return;}
 if(ActiveAmbienceProvince==ProvinceIndex){
  auto* Active=bAmbienceUsesA?AmbienceA.Get():AmbienceB.Get();
  if(Active->IsPlaying()&&Active->GetSound()==RegionalAmbience[ProvinceIndex].Get()){Active->SetVolumeMultiplier(Volume);return;}
 }
 auto* Next=bAmbienceUsesA?AmbienceB.Get():AmbienceA.Get();
 auto* Previous=bAmbienceUsesA?AmbienceA.Get():AmbienceB.Get();
 Next->Stop();
 Next->SetSound(RegionalAmbience[ProvinceIndex].Get());
 Next->SetVolumeMultiplier(Volume);
 Next->FadeIn(0.8f,1.f);
 if(Previous->IsPlaying())Previous->FadeOut(0.8f,0.f);
 bAmbienceUsesA=!bAmbienceUsesA;
 ActiveAmbienceProvince=ProvinceIndex;
}
void AMoonfallNorthWeatherActor::AdvanceAmbientEvent(){
 if(!IsValid(AmbientEventAudio))return;
 const float Volume=AmbientVolume();
 if(!bEnableAmbientEvents||!bEnableRegionalAmbience||!bWeatherActive||Volume<=0.f){
  if(AmbientEventAudio->IsPlaying())AmbientEventAudio->Stop();
  return;
 }
 if(AmbientEventAudio->IsPlaying())return;
 const int Cue=static_cast<int>(MoonfallNorth::AmbientCueAt(ProvinceIndex,ParticleStep,bEnableWeatherFronts));
 if(!RegionalAmbientEvents.IsValidIndex(Cue))return;
 USoundBase* Sound=RegionalAmbientEvents[Cue].Get();
 if(!IsValid(Sound)||Sound->IsLooping()||!FMath::IsFinite(Sound->GetDuration())||Sound->GetDuration()<=0.f||Sound->GetDuration()>10.f)return;
 AmbientEventAudio->SetSound(Sound);
 AmbientEventAudio->SetVolumeMultiplier(Volume*.65f);
 AmbientEventAudio->Play();
}
float AMoonfallNorthWeatherActor::AmbientVolume() const{
 const float Base=FMath::IsFinite(RegionalAmbienceVolume)?FMath::Clamp(RegionalAmbienceVolume,0.f,1.f):0.f;
 return Base*InteriorCurrent.GainPercent/100.f*CombatDuckPercent/100.f;
}
void AMoonfallNorthWeatherActor::ResetInteriorAcoustics(){
 InteriorTarget=MoonfallNorth::EInteriorAudio::Outside;
 CombatDuckPercent=100;
 InteriorCurrent=MoonfallNorth::InteriorAudio(InteriorTarget);
 for(auto* Audio:{AmbienceA.Get(),AmbienceB.Get(),AmbientEventAudio.Get()})
  if(IsValid(Audio))Audio->SetLowPassFilterEnabled(false);
}
void AMoonfallNorthWeatherActor::DetectInteriorAudio(){
 InteriorTarget=MoonfallNorth::EInteriorAudio::Outside;
 if(!bEnableInteriorAudio||!bFollowPlayerProvince||!GetWorld())return;
 const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
 if(!IsValid(Player))return;
 const FVector Start=Player->GetActorLocation()+FVector(0,0,60);
 if(Start.ContainsNaN())return;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallInteriorAudio),false,this);
 Params.AddIgnoredActor(Player);
 FHitResult Hit;
 if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+FVector(0,0,1200),ECC_Visibility,Params))return;
 const auto* Actor=Hit.GetActor();
 const auto* Component=Hit.GetComponent();
 const auto Tagged=[Actor,Component](FName Tag){
  return (IsValid(Actor)&&Actor->ActorHasTag(Tag))||(IsValid(Component)&&Component->ComponentHasTag(Tag));
 };
 if(Tagged(TEXT("MoonfallDungeonAudioRoof")))InteriorTarget=MoonfallNorth::EInteriorAudio::Dungeon;
 else if(Tagged(TEXT("MoonfallTavernAudioRoof")))InteriorTarget=MoonfallNorth::EInteriorAudio::Tavern;
}
void AMoonfallNorthWeatherActor::AdvanceInteriorAcoustics(){
 if(!bEnableInteriorAudio)InteriorTarget=MoonfallNorth::EInteriorAudio::Outside;
 const auto Next=MoonfallNorth::AdvanceInteriorAudio(InteriorCurrent,InteriorTarget);
 if(Next.GainPercent==InteriorCurrent.GainPercent&&Next.LowPassHz==InteriorCurrent.LowPassHz)return;
 InteriorCurrent=Next;
 const float Volume=AmbientVolume();
 for(auto* Audio:{AmbienceA.Get(),AmbienceB.Get(),AmbientEventAudio.Get()}){
  if(!IsValid(Audio))continue;
  Audio->SetLowPassFilterFrequency(static_cast<float>(Next.LowPassHz));
  Audio->SetLowPassFilterEnabled(Next.LowPassHz<20000);
  Audio->SetVolumeMultiplier(Audio==AmbientEventAudio.Get()?Volume*.65f:Volume);
 }
}
void AMoonfallNorthWeatherActor::AdvanceCombatDucking(){
 const auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 const bool bCombat=bEnableCombatDucking&&IsValid(Hero)&&Hero->IsRecentlyInCombatForAmbientAI();
 const int Next=MoonfallNorth::CombatDuck(CombatDuckPercent,bCombat);
 if(Next==CombatDuckPercent)return;
 CombatDuckPercent=Next;
 const float Volume=AmbientVolume();
 for(auto* Audio:{AmbienceA.Get(),AmbienceB.Get(),AmbientEventAudio.Get()}){
  if(!IsValid(Audio))continue;
  Audio->SetVolumeMultiplier(Audio==AmbientEventAudio.Get()?Volume*.65f:Volume);
 }
}
void AMoonfallNorthWeatherActor::StopInteriorSoundscape(){
 if(IsValid(InteriorLoopAudio))InteriorLoopAudio->Stop();
 if(IsValid(InteriorCueAudio))InteriorCueAudio->Stop();
 PlayingInterior=MoonfallNorth::EInteriorAudio::Outside;
 InteriorEventStep=0;
}
void AMoonfallNorthWeatherActor::AdvanceInteriorSoundscape(){
 using namespace MoonfallNorth;
 const float Volume=(FMath::IsFinite(RegionalAmbienceVolume)?FMath::Clamp(RegionalAmbienceVolume,0.f,1.f):0.f)*CombatDuckPercent/100.f;
 const int Index=InteriorLoopIndex(InteriorTarget);
 if(!bWeatherActive||!bEnableRegionalAmbience||!bEnableInteriorAudio||!bEnableInteriorSoundscapes||
    Volume<=0.f||Index<0||!IsValid(InteriorLoopAudio)||!IsValid(InteriorCueAudio)){
  if(PlayingInterior!=EInteriorAudio::Outside)StopInteriorSoundscape();
  return;
 }
 if(PlayingInterior!=InteriorTarget){
  StopInteriorSoundscape();
  PlayingInterior=InteriorTarget;
 }
 USoundBase* Loop=InteriorLoops.IsValidIndex(Index)?InteriorLoops[Index].Get():nullptr;
 if(IsValid(Loop)&&Loop->IsLooping()){
  if(!InteriorLoopAudio->IsPlaying()||InteriorLoopAudio->GetSound()!=Loop){
   InteriorLoopAudio->Stop();
   InteriorLoopAudio->SetSound(Loop);
   InteriorLoopAudio->SetVolumeMultiplier(Volume*.65f);
   InteriorLoopAudio->FadeIn(.6f,1.f);
  }else InteriorLoopAudio->SetVolumeMultiplier(Volume*.65f);
 }else if(InteriorLoopAudio->IsPlaying())InteriorLoopAudio->Stop();
 InteriorEventStep=(InteriorEventStep+1)%3600;
 if(InteriorCueAudio->IsPlaying()){InteriorCueAudio->SetVolumeMultiplier(Volume*.45f);return;}
 const int Cue=InteriorCueIndex(PlayingInterior,InteriorEventStep);
 if(!InteriorCues.IsValidIndex(Cue))return;
 USoundBase* Sound=InteriorCues[Cue].Get();
 if(!IsValid(Sound)||Sound->IsLooping()||!FMath::IsFinite(Sound->GetDuration())||Sound->GetDuration()<=0.f||Sound->GetDuration()>8.f)return;
 InteriorCueAudio->SetSound(Sound);
 InteriorCueAudio->SetVolumeMultiplier(Volume*.45f);
 InteriorCueAudio->Play();
}
void AMoonfallNorthWeatherActor::ResetFootsteps(){
 LastFootstepPawn.Reset();
 FootstepCarry=0;
 if(IsValid(FootstepAudio))FootstepAudio->Stop();
}
void AMoonfallNorthWeatherActor::AdvanceFootsteps(){
 if(!bEnableFootsteps||!bEnableRegionalAmbience||!bFollowPlayerProvince||!bWeatherActive||!IsValid(FootstepAudio)){
  ResetFootsteps();return;
 }
 const float Volume=FMath::IsFinite(RegionalAmbienceVolume)?FMath::Clamp(RegionalAmbienceVolume,0.f,1.f):0.f;
 auto* Player=Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this,0));
 auto* Continent=NorthernContinent.Get();
 if(Volume<=0.f||!IsValid(Player)||!IsValid(Continent)||!IsValid(Player->GetCharacterMovement())){
  ResetFootsteps();return;
 }
 const FVector Current=Player->GetActorLocation();
 const auto Local=Continent->GetActorTransform().InverseTransformPosition(Current);
 if(Current.ContainsNaN()||Local.ContainsNaN()||FMath::Abs(Local.X)>1000000.0||FMath::Abs(Local.Y)>1000000.0){
  ResetFootsteps();return;
 }
 if(LastFootstepPawn.Get()!=Player){
  ResetFootsteps();LastFootstepPawn=Player;LastFootstepLocation=Current;return;
 }
 const double Distance=FVector::Dist2D(Current,LastFootstepLocation);
 const double Vertical=FMath::Abs(Current.Z-LastFootstepLocation.Z);
 LastFootstepLocation=Current;
 const auto* Move=Player->GetCharacterMovement();
 const bool Grounded=Move->IsMovingOnGround()&&Move->Velocity.SizeSquared2D()>100.f&&Vertical<120.0;
 const auto Result=MoonfallNorth::AdvanceFootstep(FootstepCarry,
   FMath::IsFinite(Distance)&&Distance<=240.0?FMath::RoundToInt(Distance):241,Grounded);
 FootstepCarry=Result.Carry;
 if(!Result.Play||FootstepAudio->IsPlaying())return;
 const int Surface=MoonfallNorth::FootstepSurface(ProvinceIndex,
   MoonfallNorth::OnFootstepRoad(FMath::RoundToInt(Local.X),FMath::RoundToInt(Local.Y)));
 if(!RegionalFootsteps.IsValidIndex(Surface))return;
 auto* Sound=RegionalFootsteps[Surface].Get();
 if(!IsValid(Sound)||Sound->IsLooping()||!FMath::IsFinite(Sound->GetDuration())||Sound->GetDuration()<=0.f||Sound->GetDuration()>0.8f)return;
 FootstepAudio->SetSound(Sound);
 FootstepAudio->SetVolumeMultiplier(Volume*.8f);
 FootstepAudio->Play();
}
void AMoonfallNorthWeatherActor::RefreshWeatherParticles() {
 if(!IsValid(WeatherParticles)) return;
 if(!bEnableWeatherPreview || !MoonfallNorth::ValidZone(ProvinceIndex)
     || (bWeatherRuntimeInitialized && !bWeatherActive)
     || !WeatherParticles->GetStaticMesh()) {
  WeatherParticles->ClearInstances();
  return;
 }
 const auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr;
 const int Quality=Settings?Settings->GetVisualEffectQuality():3;
 const bool bLeaves=bEnableAutumnLeaves&&ProvinceIndex==1;
 const int32 BaseCount=bLeaves?MoonfallNorth::AutumnLeafBudget(Quality):MoonfallNorth::ClimatePrecipitationBudget(ProvinceIndex,Quality);
 // Quantize intensity changes to the existing two-second refresh cadence,
 // so small fluctuations do not rebuild the instance array every 200ms.
 const int FrontStep=(ParticleStep/10)*10;
 const int32 Count=bEnableWeatherFronts?
   (BaseCount*MoonfallNorth::WeatherFrontPercent(ProvinceIndex,FrontStep)+99)/100:BaseCount;
 if(Count==0){if(WeatherParticles->GetInstanceCount()>0)WeatherParticles->ClearInstances();return;}
 const bool bInitialBuild =
   WeatherParticles->GetInstanceCount()!=Count;
 if(bInitialBuild) WeatherParticles->ClearInstances();
 TArray<FTransform> Transforms;
 Transforms.Reserve(Count);
 for(int32 Slot=0;Slot<Count;++Slot) {
  const auto P=bLeaves?MoonfallNorth::AutumnLeafAt(Slot,ParticleStep):MoonfallNorth::PrecipitationAt(ProvinceIndex,Slot,ParticleStep);
  const FVector Center(static_cast<float>(P.Xcm),static_cast<float>(P.Ycm),
    static_cast<float>(P.Zcm));
  const FVector Scale(static_cast<float>(P.HalfWidthCm)/50.f,
    static_cast<float>(P.HalfDepthCm)/50.f,
    static_cast<float>(P.HalfHeightCm)/50.f);
  const FTransform InstanceTransform(FRotator(static_cast<float>(P.TiltDegrees),0.f,0.f),Center,Scale);
  Transforms.Add(InstanceTransform);
 }
 // Submit the bounded local-space instances as one update, avoiding
 // per-instance render updates and navigation bookkeeping.
 if(bInitialBuild) WeatherParticles->AddInstances(Transforms,false,false,false);
 else WeatherParticles->BatchUpdateInstancesTransforms(0,Transforms,false,true,true);
}
