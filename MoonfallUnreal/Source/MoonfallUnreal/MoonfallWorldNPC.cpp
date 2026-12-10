#include "MoonfallWorldNPC.h"
#include "MoonfallResidentNames.h"
#include "MoonfallActorRigComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "MoonfallRaceCatalog.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallChampionLegacy.h"
#include "MoonfallDivineCouncil.h"
#include "MoonfallRegionalRecoveryPolicy.h"
#include "MoonfallNpcDecisionPolicy.h"
#include "MoonfallLivingWorldSubsystem.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallSettlementMoodPolicy.h"
#include "MoonfallQuestJournal.h"
#include "MoonfallChronicle.h"

AMoonfallWorldNPC::AMoonfallWorldNPC() {
 PrimaryActorTick.bCanEverTick = false;
 Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
 SetRootComponent(Body);
 CharacterRig = CreateDefaultSubobject<UMoonfallActorRigComponent>(TEXT("CharacterPresentationRig"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 if (Mesh.Succeeded()) Body->SetStaticMesh(Mesh.Object);
 Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Body->SetCollisionResponseToAllChannels(ECR_Ignore);
 Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
 DisplayName = FText::FromString(TEXT("Wayfarer"));
 Greeting = FText::FromString(TEXT("The road stretches on. Need directions?"));
}
namespace {
 bool IsMerchantServiceRole(FName Role) {
  return Role==FName(TEXT("Merchant"))||Role==FName(TEXT("Blacksmith"))
      ||Role==FName(TEXT("Innkeeper"));
 }
}
namespace {
 MoonfallNpcPolicy::DutyRole SpecialistRole(FName Role){
  using R=MoonfallNpcPolicy::DutyRole;
  if(Role==FName(TEXT("Cook"))||Role==FName(TEXT("Chef")))return R::Cook;
  if(Role==FName(TEXT("Maid"))||Role==FName(TEXT("Housekeeper")))return R::Maid;
  if(Role==FName(TEXT("Guest"))||Role==FName(TEXT("TavernGuest")))return R::Guest;
  if(Role==FName(TEXT("Scholar")))return R::Scholar;
  if(Role==FName(TEXT("Tinker")))return R::Tinker;
  if(Role==FName(TEXT("Elder")))return R::Elder;
  if(Role==FName(TEXT("QuestGiver")))return R::QuestGiver;
  if(Role==FName(TEXT("Farmer")))return R::Farmer;
  if(Role==FName(TEXT("Miner")))return R::Miner;
  if(Role==FName(TEXT("Fisher")))return R::Fisher;
  if(Role==FName(TEXT("Healer")))return R::Healer;
  return R::None;
 }
}
bool AMoonfallWorldNPC::AllowsAmbientRoutineContact() const {
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 return !bResidentDefeated&&!bAmbientVisitor&&!bCompanionDowned&&bUsePersonalityRoutines
     &&MoonfallNpcPolicy::FreshRoutine(Now,LastDailyRoutineAt)
     &&MoonfallLivingSimulation::ReactionFor(MoonfallLivingSimulation::ERole::Citizen,Now-LastDangerAt)
          ==MoonfallLivingSimulation::EAlertReaction::Normal
     &&MoonfallNpcPolicy::RoutineAllowsSocial(LivingIntent==TEXT("Resting"),LivingIntent==TEXT("Meal Break"),
         LivingIntent==TEXT("Seeking Shelter")||LivingIntent==TEXT("Staying Near Home"),
         LivingIntent==TEXT("Bathing"),LivingIntent==TEXT("Conversing"),LivingIntent==TEXT("Holding Position"));
}
bool AMoonfallWorldNPC::IsProtectedResident() const {
 bool bQuestContract=false;
 if(!ResidentId.IsNone()){
  for(const auto& Entry:MoonfallQuestJournal::Residents){
   if(ResidentId==FName(UTF8_TO_TCHAR(Entry.Id))){bQuestContract=true;break;}
  }
 }
 const bool bAttackableCaravan=bAmbientVisitor&&bSupplyCaravan&&ResidentId.IsNone();
 return MoonfallWorldPolicy::ProtectedResident(SocialRole==FName(TEXT("Merchant"))&&!bAttackableCaravan,
     bQuestContract,bEssentialQuestGiver||SocialRole==FName(TEXT("QuestGiver")),
     SocialRole==FName(TEXT("Blacksmith")),SocialRole==FName(TEXT("Innkeeper")));
}
float AMoonfallWorldNPC::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                                  AController* EventInstigator, AActor* DamageCauser) {
 // Check the current role before dispatching engine damage events.
 // This also covers runtime role changes and point/radial damage through AActor.
 if(IsProtectedResident())return 0.f;
 if(bResidentDefeated)return 0.f;
 return Super::TakeDamage(DamageAmount,DamageEvent,EventInstigator,DamageCauser);
}
void AMoonfallWorldNPC::RestoreRecordedResidentDeath(const AMoonfallHeroPawn* Hero) {
 if(!HasAuthority()||IsActorBeingDestroyed()||bResidentDefeated
    ||!IsValid(Hero)||!Hero->IsResidentDeathRecorded(this))return;
 bResidentDefeated=true;
 ResidentCombatHealth=0.f;
 SetActorEnableCollision(false);
 SetActorHiddenInGame(true);
 Destroy();
}
void AMoonfallWorldNPC::ApplyAuthoredFamilyName(){
 if(bAmbientVisitor||ResidentId.IsNone())return;
 const FTCHARToUTF8 Id(*ResidentId.ToString());
 const auto* Record=MoonfallResidentNames::Find(Id.Get());
 if(!Record)return;
 FamilyName=FText::FromString(UTF8_TO_TCHAR(Record->Surname));
 DisplayName=FText::FromString(UTF8_TO_TCHAR(Record->FullName));
}
void AMoonfallWorldNPC::BeginPlay() {
 Super::BeginPlay();
 AuthoredHomeLocation = GetActorLocation();
 if (!bAmbientVisitor) {
  if (UWorld* World=GetWorld())
   if (AMoonfallUnrealGameMode* Mode=World->GetAuthGameMode<AMoonfallUnrealGameMode>())
    Mode->RegisterLivingResident(this);
 }
}
void AMoonfallWorldNPC::EndPlay(const EEndPlayReason::Type EndPlayReason) {
 if (UWorld* World=GetWorld())
  if (AMoonfallUnrealGameMode* Mode=World->GetAuthGameMode<AMoonfallUnrealGameMode>())
   Mode->UnregisterLivingResident(this);
 Super::EndPlay(EndPlayReason);
}
bool AMoonfallWorldNPC::AdvanceFollowerToward(const FVector& Goal,float Now,float StopDistance,float MaxStep){
 UWorld* World=GetWorld();
 if(!HasAuthority()||!World||World->IsPaused()||IsActorBeingDestroyed()||Goal.ContainsNaN()||GetActorLocation().ContainsNaN()
     ||!FMath::IsFinite(Now)||Now<0.f||!FMath::IsFinite(StopDistance)||StopDistance<0.f
     ||!FMath::IsFinite(MaxStep)||MaxStep<=0.f||MaxStep>100.f)return false;
 const TWeakObjectPtr<UWorld> MovementWorld(World);
 const auto StillMoving=[&](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&MovementWorld.IsValid()
      &&GetWorld()==MovementWorld.Get()&&!MovementWorld->IsPaused();
 };
 const FVector Start=GetActorLocation();
 const double Distance=FVector::Dist2D(Start,Goal);
 const bool bSameFloor=FMath::Abs(Start.Z-Goal.Z)<=150.0;
 if(!FMath::IsFinite(Distance))return false;
 if(Distance<=StopDistance&&bSameFloor){bFollowerWaypointValid=false;FollowerBlockedSteps=0;FollowerLastStep=0.0;return true;}
 // A moving goal can invalidate a cached waypoint without bypassing the query cooldown.
 if(bFollowerWaypointValid&&(FollowerPathGoal.ContainsNaN()||
     FVector::DistSquared(Goal,FollowerPathGoal)>FMath::Square(120.0))){bFollowerWaypointValid=false;FollowerBlockedSteps=0;}
 // At most one synchronous nav query per second for the active follower.
 if(Now>=NextFollowerPathAt){
  NextFollowerPathAt=Now+1.f;bFollowerWaypointValid=false;
  if(auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld())){
   FNavLocation Projected;
   if(Nav->ProjectPointToNavigation(Goal,Projected)){
    auto* Path=Nav->FindPathToLocationSynchronously(GetWorld(),Start,Projected.Location,this);
    if(IsValid(Path)&&Path->IsValid()&&Path->PathPoints.Num()>1&&!Path->PathPoints[1].ContainsNaN()){
     FollowerWaypoint=Path->PathPoints[1];FollowerPathGoal=Goal;bFollowerWaypointValid=true;
    }
   }
  }
 }
 const FVector Target=bFollowerWaypointValid?FollowerWaypoint:Goal;
 FVector Step=Target-Start;Step.Z=0;
 if(Step.SizeSquared2D()<25.0){bFollowerWaypointValid=false;FollowerLastStep=0.0;return false;}
 // Try one bounded diagonal detour on a later pulse, never an extra trace
 // batch. Alternate sides after repeated obstructions; authored nav wins.
 const bool bDetour=!bFollowerWaypointValid&&bSameFloor&&FollowerBlockedSteps>=2;
 if(bDetour){
  const FVector Forward=Step.GetSafeNormal2D();
  const FVector Side(-Forward.Y,Forward.X,0);
  const double Sign=((FollowerBlockedSteps/2+static_cast<int32>(GetTypeHash(ResidentId)%2u))%2)?1.0:-1.0;
  Step=(Forward*0.5+Side*Sign).GetSafeNormal2D()*Step.Size2D();
 }
 const auto MarkBlocked=[&](){
  bFollowerWaypointValid=false;
  FollowerBlockedSteps=FollowerBlockedSteps>=7?2:FollowerBlockedSteps+1;
  FollowerLastStep=0.0;
 };
 const double Remaining=bSameFloor?FMath::Max(0.0,Distance-StopDistance):120.0;
 const double StepLimit=bAmbientVisitor&&bSupplyCaravan
     ?MoonfallWorldPolicy::RoadTravelStepBudget(Remaining,MaxStep)
     :MoonfallWorldPolicy::FollowerStepBudget(Remaining,FollowerLastStep,Now-FollowerLastMoveAt,MaxStep);
 if(!FMath::IsFinite(StepLimit)||StepLimit<=0.0||Step.ContainsNaN()){MarkBlocked();return false;}
 const FVector End=Start+Step.GetClampedToMaxSize2D(StepLimit);
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallFollowerMove),false,this);
 FHitResult Obstacle;
 if(GetWorld()->LineTraceSingleByChannel(Obstacle,Start+FVector(0,0,55),End+FVector(0,0,55),ECC_Visibility,Params)){
  MarkBlocked();return false;
 }
 FHitResult Ground,OldGround;
 if(!GetWorld()->LineTraceSingleByChannel(Ground,End+FVector(0,0,150),End-FVector(0,0,150),ECC_Visibility,Params)
     ||!GetWorld()->LineTraceSingleByChannel(OldGround,Start+FVector(0,0,150),Start-FVector(0,0,150),ECC_Visibility,Params)
     ||!Ground.bBlockingHit||!OldGround.bBlockingHit||Ground.ImpactPoint.ContainsNaN()
     ||OldGround.ImpactPoint.ContainsNaN()||Ground.ImpactNormal.ContainsNaN()
     ||Ground.ImpactNormal.Z<0.65||FMath::Abs(Ground.ImpactPoint.Z-OldGround.ImpactPoint.Z)>35.0){
  MarkBlocked();return false;
 }
 FVector Move=End-Start;Move.Z=Ground.ImpactPoint.Z-OldGround.ImpactPoint.Z;
 if(!StillMoving()||Move.ContainsNaN()||!GetActorLocation().Equals(Start,0.01))return false;
 AddActorWorldOffset(Move,true);
 if(!StillMoving())return false;
 const FVector ActualMove=GetActorLocation()-Start;
 if(ActualMove.ContainsNaN()||ActualMove.SizeSquared2D()>FMath::Square(StepLimit+1.0)
     ||FMath::Abs(ActualMove.Z)>36.0){MarkBlocked();return false;}
 if(!ActualMove.ContainsNaN()&&ActualMove.SizeSquared2D()>1.0){
  FollowerBlockedSteps=0;
  FollowerLastStep=FMath::Min(static_cast<double>(MaxStep),ActualMove.Size2D());FollowerLastMoveAt=Now;
  // Bound visible turns per existing 0.2-second follower pulse, including
  // wraparound at +/-180 degrees. No animation tick or asset dependency.
  const float CurrentYaw=static_cast<float>(GetActorRotation().Yaw);
  const float DesiredYaw=static_cast<float>(ActualMove.Rotation().Yaw);
  if(FMath::IsFinite(CurrentYaw)&&FMath::IsFinite(DesiredYaw))
   SetActorRotation(FRotator(0.f,FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f),0.f));
 }else MarkBlocked();
 if(!StillMoving())return false;
 const FVector Final=GetActorLocation();
 return !Final.ContainsNaN()&&FVector::Dist2D(Final,Goal)<=StopDistance&&FMath::Abs(Final.Z-Goal.Z)<=150.0;
}
bool AMoonfallWorldNPC::TrySafeFollowerCatchup(const AMoonfallHeroPawn* Hero){
 if(!HasAuthority()||!IsValid(Hero)||Hero->GetWorld()!=GetWorld()||!GetWorld()||bCompanionDowned
    ||!Hero->GetCharacterMovement()||!Hero->GetCharacterMovement()->IsMovingOnGround()
    ||Hero->IsRecentlyInCombatForAmbientAI())return false;
 const FVector Player=Hero->GetActorLocation();
 const FVector Forward=Hero->GetActorForwardVector().GetSafeNormal2D();
 if(Player.ContainsNaN()||Forward.ContainsNaN()||Forward.IsNearlyZero())return false;
 auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
 if(!Nav)return false;
 FVector Origin,Extent;GetActorBounds(true,Origin,Extent);
 if(Origin.ContainsNaN()||Extent.ContainsNaN()||Extent.X<=0||Extent.Y<=0||Extent.Z<=0||Extent.GetMax()>200)return false;
 const FVector Offset=Origin-GetActorLocation();
 const FVector Side(-Forward.Y,Forward.X,0);
 const FVector Candidates[]={Player-Forward*260.0,Player-Forward*220.0+Side*150.0,Player-Forward*220.0-Side*150.0};
 FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(MoonfallFollowerCatchup),false,this);
 GroundParams.AddIgnoredActor(Hero);
 FCollisionQueryParams OccupancyParams(SCENE_QUERY_STAT(MoonfallFollowerOccupancy),false,this);
 FCollisionObjectQueryParams Objects;
 Objects.AddObjectTypesToQuery(ECC_WorldStatic);Objects.AddObjectTypesToQuery(ECC_WorldDynamic);Objects.AddObjectTypesToQuery(ECC_Pawn);
 for(const FVector& Candidate:Candidates){
  FNavLocation Projected;
  if(!Nav->ProjectPointToNavigation(Candidate,Projected,FVector(100,100,150))||Projected.Location.ContainsNaN()
     ||FVector::DistSquared2D(Projected.Location,Player)>FMath::Square(400.0)
     ||FVector::DistSquared2D(Projected.Location,Player)<FMath::Square(150.0))continue;
  FHitResult Ground;
  if(!GetWorld()->LineTraceSingleByChannel(Ground,Projected.Location+FVector(0,0,100),
     Projected.Location-FVector(0,0,100),ECC_Visibility,GroundParams)||Ground.ImpactNormal.Z<0.7
     ||FMath::Abs(Ground.ImpactPoint.Z-Player.Z)>180.0)continue;
  const FVector Center=Ground.ImpactPoint+FVector(0,0,Extent.Z+8.0);
  const FVector Destination=Center-Offset;
  if(GetWorld()->OverlapAnyTestByObjectType(Center,FQuat::Identity,Objects,
       FCollisionShape::MakeBox(Extent+FVector(5,5,2)),OccupancyParams))continue;
  FHitResult Sight;
  if(GetWorld()->LineTraceSingleByChannel(Sight,Center,Player,ECC_Visibility,GroundParams))continue;
  if(!TeleportTo(Destination,GetActorRotation(),false,false))continue;
  bFollowerWaypointValid=false;bFollowerTravelFormation=false;FollowerBlockedSteps=0;FollowerLastStep=0.0;FollowerLastMoveAt=-1.f;NextFollowerPathAt=-1.f;LivingIntent=TEXT("Rejoining");
  return true;
 }
 return false;
}
int32 AMoonfallWorldNPC::GetLocalRegionalDanger() const
{
 if(bAmbientVisitor||!bUsePersonalityRoutines||!GetWorld()||IsActorBeingDestroyed()
    ||AuthoredHomeLocation.ContainsNaN()||AuthoredHomeLocation.Y>-1800.f
    ||SettlementId==FName(TEXT("Firstlight")))return -1;
 const auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>();
 const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X);
 const int32 Regional=IsValid(Mode)?Mode->GetRegionalDanger(Region):-1;
 if(Regional<0)return Regional;
 const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>();
 if(!Society)return Regional;
 return FMath::Max(FMath::Max(Regional,Society->GetRememberedDanger(ResidentId,Region)),
     Society->GetSharedDanger(ResidentId,AuthoredHomeLocation,Region));
}
void AMoonfallWorldNPC::WitnessNearbyDanger(float Now) {
 if (FMath::IsFinite(Now) && Now >= 0.f){
  LastDangerAt=Now;
  if(!bAmbientVisitor&&bUsePersonalityRoutines&&GetWorld()&&!ResidentId.IsNone()
      &&!AuthoredHomeLocation.ContainsNaN()&&AuthoredHomeLocation.Y<=-1800.f
      &&SettlementId!=FName(TEXT("Firstlight")))
   if(auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>())
    Society->RememberResidentDanger(ResidentId,MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X));
 }
}
int32 AMoonfallWorldNPC::ResolveSettlementWelfare(const AMoonfallHeroPawn* Hero) const {
 if(!IsValid(Hero)||Hero->GetWorld()!=GetWorld()||bAmbientVisitor
    ||!bUsePersonalityRoutines||SettlementId.IsNone()
    ||ActorHasTag(FName(TEXT("MoonfallIslandPreview"))))return 0;
 const int32 Local=Hero->GetSettlementWelfareScore(ResidentId);
 int32 Political=0;
 if(!AuthoredHomeLocation.ContainsNaN()
    &&MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask)))
  Political=Hero->GetRegionalPoliticalWelfare(MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X));
 return MoonfallSettlementMood::CombinedScore(Local,Political);
}
void AMoonfallWorldNPC::RefreshLocalWelfare(const AMoonfallHeroPawn* Hero,float Now){
 if(bAmbientVisitor||bResidentDefeated||!bUsePersonalityRoutines||!IsValid(Hero)
    ||Hero->GetWorld()!=GetWorld()||!FMath::IsFinite(Now))return;
 CachedChronicleRegime=0;
 if(!SettlementId.IsNone()&&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
    &&MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask)))
  CachedChronicleRegime=Hero->RecordedChronicleEnding;
 if(Now<NextLocalWelfareRefreshAt)return;
 NextLocalWelfareRefreshAt=Now+5.f;
 LocalWelfareScore=ResolveSettlementWelfare(Hero);
 if(GetNetMode()!=NM_DedicatedServer&&IsValid(CharacterRig)&&CharacterRig->bRigAvailable
    &&CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal){
  static const FName WelfareControl(TEXT("Environment.SettlementWelfare"));
  if(CharacterRig->MaterialScalars.Contains(WelfareControl))
   CharacterRig->SetRigMaterialScalar(WelfareControl,FMath::Clamp((LocalWelfareScore+5.f)/10.f,0.f,1.f));
 }
}
void AMoonfallWorldNPC::UpdateRoutinePresentation(FName Cue) {
 if(GetNetMode()==NM_DedicatedServer||!IsValid(CharacterRig)||!CharacterRig->bRigAvailable||!GetWorld()){
  LastRoutinePresentationCue=NAME_None;
  RequestedRoutinePresentationCue=NAME_None;
  NextRoutineCueAttemptAt=-1.0;
  return;
 }
 if(CharacterRig->VisualTier==EMoonfallRigVisualTier::Minimal)Cue=NAME_None;
 // Stop only our previous cosmetic cue when the desired activity changes.
 if(Cue!=RequestedRoutinePresentationCue){
  RequestedRoutinePresentationCue=Cue;
  NextRoutineCueAttemptAt=-1.0;
  const FName Previous=LastRoutinePresentationCue;
  LastRoutinePresentationCue=NAME_None;
  if(!Previous.IsNone())CharacterRig->StopPresentationCue(Previous);
 }
 if(Cue.IsNone()||!IsValid(this)||IsActorBeingDestroyed()||!IsValid(CharacterRig)||!GetWorld())return;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.0)return;
 // Existing world pulses only: throttle completed gestures, missing bindings
 // and busy-animation retries. Clock rollback permits a fresh attempt.
 if(Now<NextRoutineCueAttemptAt&&NextRoutineCueAttemptAt-Now<=12.0)return;
 NextRoutineCueAttemptAt=Now+4.0;
 // PlayPresentationCue returns true without restarting an active montage,
 // and refuses to interrupt gameplay or unrelated cosmetic montages.
 if(CharacterRig->HasPresentationCue(Cue)&&CharacterRig->PlayPresentationCue(Cue)){
  LastRoutinePresentationCue=Cue;
  NextRoutineCueAttemptAt=Now+12.0;
 }
}
bool AMoonfallWorldNPC::GetRecentRoutineMotion(FVector& LocalDisplacement,float& SecondsSinceStep) const {
 LocalDisplacement=FVector::ZeroVector;
 SecondsSinceStep=0.f;
 if(!IsInGameThread()||bResidentDefeated||bAmbientVisitor||bCompanionDowned||!bUsePersonalityRoutines
    ||IsActorBeingDestroyed()||!GetWorld()||LastRoutineMotionAt<0.0)return false;
 const double Age=GetWorld()->GetTimeSeconds()-LastRoutineMotionAt;
 if(!FMath::IsFinite(Age)||Age<0.0||Age>0.5||LastRoutineWorldDisplacement.ContainsNaN())return false;
 const double Yaw=GetActorRotation().Yaw;
 if(!FMath::IsFinite(Yaw))return false;
 const FVector Local=FRotator(0.0,Yaw,0.0).UnrotateVector(LastRoutineWorldDisplacement);
 if(Local.ContainsNaN()||Local.SizeSquared2D()<=1.0)return false;
 LocalDisplacement=Local;
 SecondsSinceStep=static_cast<float>(Age);
 return true;
}
void AMoonfallWorldNPC::AdvanceLivingRoutine(float Now, const FVector& HeroLocation,
                                               bool bInConversation, int32 HeroBond, bool bAllowLocalGuide, bool bHoldCompanion,double CelestialSeconds) {
 // Reset first: paused, obstructed and invalid updates never publish phantom motion.
 LastRoutineWorldDisplacement=FVector::ZeroVector;
 LastRoutineMotionAt=-1.0;
 UWorld* World=GetWorld();
 if (bResidentDefeated || bAmbientVisitor || !World || World->IsPaused() || IsActorBeingDestroyed() || !FMath::IsFinite(Now) || Now<0.f
     || AuthoredHomeLocation.ContainsNaN() || HeroLocation.ContainsNaN()
     || GetActorLocation().ContainsNaN())
  return;
 const TWeakObjectPtr<UWorld> RoutineWorld(World);
 const auto RoutineLive=[&](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&!bResidentDefeated
      &&!bAmbientVisitor&&RoutineWorld.IsValid()&&GetWorld()==RoutineWorld.Get()&&!RoutineWorld->IsPaused();
 };
 // Reuse the existing world pulse for authored rig budgets. Static-mesh
 // placeholder residents have no rig and require no presentation work.
 if (IsValid(CharacterRig) && CharacterRig->bRigAvailable)
  CharacterRig->UpdateVisualTierFromObserver(HeroLocation, bInConversation || bHoldCompanion);
 if(!RoutineLive())return;
 // Compact authored-home offsets: no teleport, path solve or NPC Tick.
 const unsigned DailyHash=GetTypeHash(ResidentId);
 const float DailyHour=MoonfallNpcPolicy::DailyHour(CelestialSeconds,Now);
 LastDailyRoutineAt=-1.f;
 LastDailyRoutineHour=DailyHour;
 const int Shift=MoonfallNpcPolicy::DailyShift(DailyHour,DailyHash);
 const auto Specialist=SpecialistRole(SocialRole);
 const bool bSpecialist=Specialist!=MoonfallNpcPolicy::DutyRole::None;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X);
 const auto Weather=MoonfallLivingSimulation::WeatherFor(Region,
      MoonfallLivingSimulation::Phase(Now,360.f));
 // Existing regional weather is a cosmetic input, not proof of outdoor
 // exposure. An authored material may combine it with shelter state.
 if (GetNetMode()!=NM_DedicatedServer && IsValid(CharacterRig) && CharacterRig->bRigAvailable
     && CharacterRig->VisualTier != EMoonfallRigVisualTier::Minimal)
 {
  static const FName WeatherControl(TEXT("WeatherWetness"));
  if (CharacterRig->MaterialScalars.Contains(WeatherControl))
  {
   using WeatherType = MoonfallLivingSimulation::EWeather;
   const float Wetness = Weather == WeatherType::Storm ? 1.f : (Weather == WeatherType::Rain ? 0.6f : 0.f);
   CharacterRig->SetRigMaterialScalar(WeatherControl, Wetness);
  }
 }
 if(!RoutineLive())return;
 const bool bGuard=SocialRole==FName(TEXT("Guard"));
 const auto Alert=MoonfallLivingSimulation::ReactionFor(
      bGuard?MoonfallLivingSimulation::ERole::Guard
            :MoonfallLivingSimulation::ERole::Citizen,Now-LastDangerAt);
 // Guards hold their assigned watch points during danger. Residents
 // seek their authored shelter/home rather than wandering into combat.
 const bool bSheltering=(MoonfallLivingSimulation::Severe(Weather) && !bGuard)
      || Alert==MoonfallLivingSimulation::EAlertReaction::SeekShelter;
 const bool bHoldPost=Alert==MoonfallLivingSimulation::EAlertReaction::HoldPost;
 using RegionRoutine=MoonfallLivingSimulation::ERegionalRoutine;
 using RegionRole=MoonfallLivingSimulation::ERole;
 const RegionRole Role=bGuard?RegionRole::Guard:IsMerchantServiceRole(SocialRole)?RegionRole::Merchant:
     SocialRole==FName(TEXT("Scout"))?RegionRole::Scout:RegionRole::Citizen;
 const int32 RawRegionalDanger=GetLocalRegionalDanger();
 RegionalConcernBand=MoonfallRegionalRecovery::Band(RawRegionalDanger,RegionalConcernBand);
 const int32 RoutineDanger=MoonfallRegionalRecovery::EffectiveDanger(RawRegionalDanger,RegionalConcernBand);
 const auto Regional=MoonfallLivingSimulation::RegionalRoutine(Role,RoutineDanger,
     !bInConversation&&!bHoldCompanion&&!bSheltering&&!bHoldPost&&!MoonfallLivingSimulation::Severe(Weather));
 const bool bWeatherPatrol=MoonfallLivingSimulation::WeatherGuardPatrol(Role,Weather,
     bUsePersonalityRoutines&&!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost);
 const bool bRegionalHome=Regional==RegionRoutine::ReturnHome;
 const bool bRegionalWatch=Regional==RegionRoutine::GuardWatch;
 const bool bRegimeWatch=bGuard&&bUsePersonalityRoutines
    &&MoonfallLivingSimulation::RegimeGuardWatch(CachedChronicleRegime,RoutineDanger,
       !bInConversation&&!bHoldCompanion&&!bSheltering&&!bHoldPost&&!MoonfallLivingSimulation::Severe(Weather));
 // Material state follows the existing routine; this is not a new AI decision.
 if (GetNetMode()!=NM_DedicatedServer && IsValid(CharacterRig) && CharacterRig->bRigAvailable
     && CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal)
 {
  static const FName AlertControl(TEXT("Environment.Alert"));
  static const FName ShelterControl(TEXT("Environment.SeekingShelter"));
  if (CharacterRig->MaterialScalars.Contains(AlertControl))
   CharacterRig->SetRigMaterialScalar(AlertControl,Alert==MoonfallLivingSimulation::EAlertReaction::Normal?0.f:1.f);
  if(!RoutineLive())return;
  if (IsValid(CharacterRig)&&CharacterRig->MaterialScalars.Contains(ShelterControl))
   CharacterRig->SetRigMaterialScalar(ShelterControl,bSheltering?1.f:0.f);
 }
 // Clear routine gestures before any urgent or conversational presentation.
 const bool bServicePresentation=Role==RegionRole::Merchant;
 const bool bCitizenPresentation=SocialRole==FName(TEXT("Citizen"));
 const bool bScoutPresentation=Role==RegionRole::Scout;
 const bool bRoutinePresentationAllowed=bUsePersonalityRoutines&&(bCitizenPresentation||bServicePresentation||bGuard||bScoutPresentation||bSpecialist)
     &&!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost
     &&Alert==MoonfallLivingSimulation::EAlertReaction::Normal&&Regional==RegionRoutine::Normal&&!bWeatherPatrol;
 if(!RoutineLive())return;
 if(!bRoutinePresentationAllowed)UpdateRoutinePresentation(NAME_None);
 if(!RoutineLive())return;
 // Optional one-shot reactions on changes in danger or regional storm state.
 // Do not repeat a montage every world pulse or interrupt dialogue/companions.
 if (!bInConversation && !bCompanionDowned && !bHoldCompanion
     && GetNetMode()!=NM_DedicatedServer && IsValid(CharacterRig)
     && CharacterRig->bRigAvailable && CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal)
 {
  static const FName AlarmCue(TEXT("Environment.Alarmed"));
  static const FName GuardCue(TEXT("Environment.Vigilant"));
  static const FName StormCue(TEXT("Environment.Storm"));
  const FName Cue=Alert==MoonfallLivingSimulation::EAlertReaction::SeekShelter ? AlarmCue
      : bHoldPost ? GuardCue : MoonfallLivingSimulation::Severe(Weather) ? StormCue : NAME_None;
  if (Cue!=LastEnvironmentPresentationCue)
  {
   LastEnvironmentPresentationCue=Cue;
   if (!Cue.IsNone() && CharacterRig->PresentationCues.Contains(Cue))
    CharacterRig->PlayPresentationCue(Cue);
  }
 }
 else
 {
  LastEnvironmentPresentationCue=NAME_None;
 }
 if(!RoutineLive())return;
 const bool bNearHero=MoonfallNpcPolicy::NearbyHero(
     FVector::DistSquared2D(HeroLocation,GetActorLocation()),
     HeroLocation.Z-GetActorLocation().Z);
 bool bRoutineHome=false;
 bool bBathRoutine=false;
 LivingIntent.Reset();
 bReviewingCombatReport=false;
 FMoonfallWorldRumor CrimeEvidence;
 bool bInvestigatingCrime=false;
 if(bGuard&&bUsePersonalityRoutines&&!bInConversation&&!bHoldCompanion){
  if(const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>())
   bInvestigatingCrime=Society->GetGuardCrimeEvidence(ResidentId,AuthoredHomeLocation,CrimeEvidence);
 }
 FMoonfallWorldRumor GuardReport;
 if (bUsePersonalityRoutines && bGuard && !bInConversation && !bHoldCompanion && Alert==MoonfallLivingSimulation::EAlertReaction::Normal) {
  if (const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>()) {
   bReviewingCombatReport=Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),GuardReport);
  }
 }
 if (bUsePersonalityRoutines) {
  using namespace MoonfallNpcPolicy;
  Input Context;
  // Use the same persistent clock as the world lighting and wait system.
  Context.hour=DailyHour;
  const bool bMerchant=IsMerchantServiceRole(SocialRole);
  const bool bScout=SocialRole==FName(TEXT("Scout"));
  Context.prioritizeHomeRoutine=!bMerchant&&!bScout&&!bGuard&&(SocialRole==FName(TEXT("Citizen"))||bSpecialist);
  Context.hour=ResidentHour(Context.hour,GetTypeHash(ResidentId),Context.prioritizeHomeRoutine);
  // Stable per-resident variation, independent of tick/frame or spawn order.
  const float Temperament=static_cast<float>(GetTypeHash(ResidentId)%101u)/100.f;
  Context.courage=bGuard?.95f:(bScout?.7f:.2f+Temperament*.4f);
  Context.aggression=bGuard?.7f:.1f;
  Context.sociability=bMerchant?.8f:.3f+Temperament*.5f;
  Context.diligence=bMerchant?.9f:.4f+Temperament*.5f;
  Context.canDefend=bGuard;
  Context.danger=Alert==MoonfallLivingSimulation::EAlertReaction::Normal?0.f:.7f;
  Context.storm=MoonfallLivingSimulation::Severe(Weather)&&!bGuard;
  Context.sheltered=false;
  Context.playerNearby=bNearHero;
  Context.trust=FMath::Clamp(HeroBond/100.f,-1.f,1.f);
  const Action Intent=Decide(Context);
  // Keep the existing quest roles and guard shift rotation intact. Intent
  // names report decisions, not unimplemented activities or combat.
  if (bInConversation) LivingIntent=TEXT("Conversing");
  else if (bHoldPost) LivingIntent=TEXT("On Alert");
  else if (bSheltering) LivingIntent=TEXT("Seeking Shelter");
  else if (bInvestigatingCrime) LivingIntent=TEXT("Investigating Crime");
  else if (bGuard) LivingIntent=bWeatherPatrol?TEXT("Weather Patrol"):bRegionalWatch?TEXT("Regional Watch"):bReviewingCombatReport?TEXT("Reviewing Reports"):bRegimeWatch?TEXT("Overseer Watch"):TEXT("On Duty");
  else if (bRegionalHome) { LivingIntent=TEXT("Staying Near Home"); bRoutineHome=true; }
  else if (Regional==RegionRoutine::CautiousWork) LivingIntent=TEXT("Cautious Work");
  else if (!bMerchant&&!bScout&&SocialRole==FName(TEXT("Citizen"))
       &&!bHoldCompanion&&MoonfallWorldPolicy::WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Distressed
       &&(Intent==Action::Socialize||Intent==Action::Idle)){
   LivingIntent=TEXT("Staying Near Home");bRoutineHome=true;
  }
  else if (!bMerchant&&!bScout&&SocialRole==FName(TEXT("Citizen"))
       &&!bHoldCompanion&&MoonfallWorldPolicy::WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Thriving
       &&Intent==Action::Idle) LivingIntent=TEXT("Socializing");
  else if(bCitizenPresentation&&bRoutinePresentationAllowed&&
          PrivateBathWindow(Context.hour,bAdultPrivateBathRoutine,bAuthoredPrivateBathHome,true,bNearHero)&&
          IsValid(CharacterRig)&&CharacterRig->bRigAvailable&&CharacterRig->HasPresentationCue(FName(TEXT("Routine.Bathe")))){
   LivingIntent=TEXT("Bathing");bRoutineHome=true;bBathRoutine=true;
  }
  else switch(Intent) {
   case Action::Sleep: LivingIntent=TEXT("Resting"); bRoutineHome=true; break;
   case Action::Eat: LivingIntent=TEXT("Meal Break"); bRoutineHome=true; break;
   case Action::Talk: LivingIntent=TEXT("Ready to Talk"); break;
   case Action::Socialize: LivingIntent=TEXT("Socializing"); break;
   case Action::Work: LivingIntent=TEXT("Working"); break;
   default: LivingIntent=TEXT("Idle"); break;
  }
  // Merchants/scouts retain their authored shifts so quest greetings do not
  // change. Ordinary residents return home when resting or on a meal break.
  if (bMerchant || bScout || bGuard || bInConversation) bRoutineHome=false;
 }
 LastDailyRoutineAt=Now;
 if(bHoldCompanion&&!bInConversation&&!bSheltering&&!bHoldPost
     &&Alert==MoonfallLivingSimulation::EAlertReaction::Normal){
  LivingIntent=TEXT("Holding Position");return;
 }
 const bool bGuide=MoonfallWorldPolicy::CanLocalGuide(HeroBond,0,
     FVector::DistSquared(HeroLocation,AuthoredHomeLocation),
     FVector::DistSquared(HeroLocation,GetActorLocation()),
     !bInConversation&&!bSheltering&&!bHoldPost&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal,
     bAllowLocalGuide&&Regional==RegionRoutine::Normal&&bUsePersonalityRoutines&&bAllowLocalScoutGuidance&&SocialRole==FName(TEXT("Scout")));
 FName RoutineCue=NAME_None;
 if(bRoutinePresentationAllowed){
  if(!bScoutPresentation&&LivingIntent==TEXT("Resting"))RoutineCue=FName(TEXT("Routine.Sleep"));
  else if(!bScoutPresentation&&LivingIntent==TEXT("Meal Break"))RoutineCue=FName(TEXT("Routine.Eat"));
  else if(bSpecialist&&(LivingIntent==TEXT("Working")||LivingIntent==TEXT("Idle")||LivingIntent==TEXT("Socializing"))){
   const auto Duty=MoonfallNpcPolicy::SpecialistDuty(Specialist,(unsigned(Shift)+DailyHash/4u)%2u!=0u);
   LivingIntent=UTF8_TO_TCHAR(Duty.Label);
   const FName Candidate(UTF8_TO_TCHAR(Duty.Cue));
   RoutineCue=FName(TEXT("Routine.Work"));
   if(IsValid(CharacterRig)&&CharacterRig->HasPresentationCue(Candidate))RoutineCue=Candidate;
  }
  else if(bServicePresentation){
   using namespace MoonfallNpcPolicy;
   const ServiceRole Service=SocialRole==FName(TEXT("Blacksmith"))?ServiceRole::Blacksmith:
      SocialRole==FName(TEXT("Innkeeper"))?ServiceRole::Innkeeper:ServiceRole::Merchant;
   const unsigned ServicePhase=static_cast<unsigned>(MoonfallLivingSimulation::Phase(Now,30.f));
   const unsigned ResidentHash=GetTypeHash(ResidentId);
   RoutineCue=FName(UTF8_TO_TCHAR(ServiceCue(Service,ServicePhase,ResidentHash)));
   // New service gestures are optional and never change shop availability.
   if(GetNetMode()!=NM_DedicatedServer&&IsValid(CharacterRig)&&CharacterRig->bRigAvailable
      &&CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal){
    const char* Variant=ServiceVariant(Service,ServicePhase,ResidentHash);
    if(*Variant){
     const FName Candidate(UTF8_TO_TCHAR(Variant));
     if(CharacterRig->HasPresentationCue(Candidate))RoutineCue=Candidate;
    }
   }
  }
  else if(bGuard){
   // No ordinary idle gesture while reviewing evidence or on elevated watch.
   if(LivingIntent==TEXT("On Duty"))RoutineCue=FName(TEXT("Routine.Guard.Watch"));
  }
  else if(bScoutPresentation){
   if(!bGuide&&(LivingIntent==TEXT("Working")||LivingIntent==TEXT("Idle")||LivingIntent==TEXT("Socializing")))
    RoutineCue=FName(TEXT("Routine.Scout.Survey"));
   else if(!bGuide&&LivingIntent==TEXT("Ready to Talk"))RoutineCue=FName(TEXT("Routine.Attentive"));
  }
  else if(bBathRoutine)RoutineCue=FName(TEXT("Routine.Bathe"));
  else if(LivingIntent==TEXT("Resting"))RoutineCue=FName(TEXT("Routine.Sleep"));
  else if(LivingIntent==TEXT("Meal Break"))RoutineCue=FName(TEXT("Routine.Eat"));
  else if(LivingIntent==TEXT("Working"))RoutineCue=FName(TEXT("Routine.Work"));
  else if(LivingIntent==TEXT("Socializing"))RoutineCue=FName(TEXT("Routine.Socialize"));
  else if(LivingIntent==TEXT("Idle"))RoutineCue=FName(TEXT("Routine.Idle"));
  else if(LivingIntent==TEXT("Ready to Talk"))RoutineCue=FName(TEXT("Routine.Attentive"));
  // Missing variants retain the original authored cue. Never alter the
  // movement decision, service role, meal/rest or emergency animation.
  if(!RoutineCue.IsNone()&&GetNetMode()!=NM_DedicatedServer&&IsValid(CharacterRig)
     &&CharacterRig->bRigAvailable&&CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal){
   using namespace MoonfallNpcPolicy;
   Gesture Type=Gesture::None;
   if(RoutineCue==FName(TEXT("Routine.Work")))Type=Gesture::Work;
   else if(RoutineCue==FName(TEXT("Routine.Socialize")))Type=Gesture::Socialize;
   else if(RoutineCue==FName(TEXT("Routine.Idle")))Type=Gesture::Idle;
   else if(RoutineCue==FName(TEXT("Routine.Attentive")))Type=Gesture::Attentive;
   else if(RoutineCue==FName(TEXT("Routine.Guard.Watch")))Type=Gesture::GuardWatch;
   else if(RoutineCue==FName(TEXT("Routine.Scout.Survey")))Type=Gesture::ScoutSurvey;
   const char* Variant=GestureVariant(Type,static_cast<unsigned>(MoonfallLivingSimulation::Phase(Now,60.f)),GetTypeHash(ResidentId));
   if(*Variant){
    const FName Candidate(UTF8_TO_TCHAR(Variant));
    if(CharacterRig->HasPresentationCue(Candidate))RoutineCue=Candidate;
   }
   // Prefer a compatible relationship-aware greeting only for an attentive
   // nearby resident, leaving ordinary gestures as the fallback.
   if(Type==Gesture::Attentive&&bNearHero){
    const char* Greeting=BondGreeting(HeroBond,static_cast<unsigned>(MoonfallLivingSimulation::Phase(Now,60.f)),GetTypeHash(ResidentId));
    if(*Greeting){
     const FName Candidate(UTF8_TO_TCHAR(Greeting));
     if(CharacterRig->HasPresentationCue(Candidate))RoutineCue=Candidate;
    }
   }
  }
 }
 if (MoonfallLivingSimulation::PauseResidentMotion(
      bInConversation,bNearHero,bSheltering||bRegionalHome||bRoutineHome,bHoldPost||bRegionalWatch) && !bGuide){
  const bool bAtBathHome=bBathRoutine&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)<=FMath::Square(1.0)
      &&FMath::Abs(GetActorLocation().Z-AuthoredHomeLocation.Z)<=10.0;
  UpdateRoutinePresentation(bRoutineHome&&!bAtBathHome?NAME_None:RoutineCue);
  return;
 }
 float Side=(bSheltering || bHoldPost || bRoutineHome)?0.f:(Shift==0?-65.f:(Shift==1?65.f:0.f));
 float Front=(bSheltering || bHoldPost || bRoutineHome)?0.f:(Shift==2?45.f:(Shift==3?-45.f:0.f));
 if(bRegionalHome||bRegionalWatch){Side=0.f;Front=0.f;}
 // Regional watch distributes defenders around authored homes. Reports may
 // redirect a sector, but never send a guard to the incident itself.
 if (bGuard && bUsePersonalityRoutines && (bReviewingCombatReport||bRegionalWatch||bRegimeWatch) && !bHoldPost
     && !bSheltering && !bInConversation && !bHoldCompanion && !bNearHero
     && (!MoonfallLivingSimulation::Severe(Weather)||bWeatherPatrol)) {
  const FVector Direction=GuardReport.Location-AuthoredHomeLocation;
  using MoonfallWorldPolicy::WatchPoint;
  auto Watch=MoonfallWorldPolicy::GuardWatchPoint(Direction.X,Direction.Y,GuardReport.Confidence,bReviewingCombatReport);
  if((bRegionalWatch||bRegimeWatch)&&Watch==WatchPoint::Unchanged)
   Watch=MoonfallWorldPolicy::RegionalWatchSector(GetTypeHash(ResidentId));
  switch (Watch) {
   case WatchPoint::West: Side=-65.f; Front=0.f; break;
   case WatchPoint::East: Side=65.f; Front=0.f; break;
   case WatchPoint::North: Side=0.f; Front=45.f; break;
   case WatchPoint::South: Side=0.f; Front=-45.f; break;
   default: break;
  }
 }
 // Keep storm and snow patrols within half the ordinary post envelope.
 Side=MoonfallLivingSimulation::WeatherGuardOffset(Side,bWeatherPatrol);
 Front=MoonfallLivingSimulation::WeatherGuardOffset(Front,bWeatherPatrol);
 FVector Target=AuthoredHomeLocation+FVector(Side,Front,0.f);
 // A verified incident can redirect a guard within the established home
 // patrol envelope, never toward the player's live position.
 if(bInvestigatingCrime&&!bHoldPost&&!bSheltering&&!bNearHero
     &&(!MoonfallLivingSimulation::Severe(Weather)||bWeatherPatrol)){
  FVector Direction=CrimeEvidence.Location-AuthoredHomeLocation;Direction.Z=0.f;
  // Authenticated reports may redirect a storm patrol, but not expand it.
  Target=AuthoredHomeLocation+Direction.GetClampedToMaxSize2D(65.f)
      *MoonfallLivingSimulation::WeatherGuardOffset(1.f,bWeatherPatrol);
 }
 if(bGuide){
  FVector Direction=HeroLocation-AuthoredHomeLocation;Direction.Z=0.f;
  const double Distance=Direction.Size2D();
  Target=AuthoredHomeLocation+Direction.GetSafeNormal2D()*FMath::Clamp(Distance-240.0,0.0,180.0);
  LivingIntent=TEXT("Guiding Nearby");
 }
 if(!RoutineLive()||Target.ContainsNaN()||GetActorLocation().ContainsNaN())return;
 if(!RoutineRetryTarget.Equals(Target,1.0)){RoutineRetryTarget=Target;RoutineBlockedPulses=0;}
 const auto BlockRoutine=[&](){RoutineBlockedPulses=MoonfallLivingSimulation::RoutineRetryCount(RoutineBlockedPulses);};
 FVector Step=Target-GetActorLocation();
 Step.Z=0.f;
 if (Step.SizeSquared2D() > FMath::Square(1.f)){
  const FVector BeforePresentation=GetActorLocation();
  UpdateRoutinePresentation(NAME_None);
  if(!RoutineLive()||!GetActorLocation().Equals(BeforePresentation,0.01))return;
  const float RoutineStep=MoonfallLivingSimulation::WeatherGuardStep(MoonfallLivingSimulation::RegionalRoutineStepLimit(Regional),bWeatherPatrol);
  const FVector SafeStep=Step.GetClampedToMaxSize2D(RoutineStep);
  // Only detour while there is enough room to make forward progress.
  const float RetryAngle=MoonfallLivingSimulation::RoutineRetryAngle(RoutineBlockedPulses,GetTypeHash(ResidentId));
  const FVector RetryStep=SafeStep.RotateAngleAxis(RetryAngle,FVector::UpVector);
  const FVector TravelStep=RetryAngle!=0.f&&Step.SizeSquared2D()>FMath::Square(12.0)
      &&FVector::DistSquared2D(GetActorLocation()+RetryStep,Target)<Step.SizeSquared2D()
      &&FVector::DistSquared2D(GetActorLocation()+RetryStep,AuthoredHomeLocation)
          <=FMath::Max(FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation),FMath::Square(200.0))
      ?RetryStep:SafeStep;
  const FVector MoveStart=GetActorLocation();
  FVector Move=SafeStep;
  if(bUsePersonalityRoutines||bSheltering||bHoldPost||bGuide||bRoutineHome||bRegionalHome||bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork||bReviewingCombatReport||bInvestigatingCrime||(bGuard&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)>FMath::Square(65.0))){
   // Validate ordinary personality routines and shelter/watch movement too.
   // Reuse the existing pulse and three-trace budget per moving resident.
   const FVector Start=GetActorLocation();
   const FVector End=Start+TravelStep;
   Move=TravelStep;
   FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallLocalGuide),false,this);
   FHitResult Hit;
   if(GetWorld()->LineTraceSingleByChannel(Hit,Start+FVector(0,0,55),End+FVector(0,0,55),ECC_Visibility,Params)){BlockRoutine();return;}
   if(!GetWorld()->LineTraceSingleByChannel(Hit,End+FVector(0,0,120),End-FVector(0,0,120),ECC_Visibility,Params)
       ||Hit.ImpactPoint.ContainsNaN()||Hit.ImpactNormal.ContainsNaN()
       ||!Hit.bBlockingHit||Hit.ImpactNormal.Z<0.7){BlockRoutine();return;}
   FHitResult ExistingGround;
   if(!GetWorld()->LineTraceSingleByChannel(ExistingGround,Start+FVector(0,0,120),Start-FVector(0,0,120),ECC_Visibility,Params)
       ||ExistingGround.ImpactPoint.ContainsNaN()||ExistingGround.ImpactNormal.ContainsNaN()
       ||ExistingGround.ImpactNormal.Z<0.7
       ||!ExistingGround.bBlockingHit||FMath::Abs(Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z)>10.0){BlockRoutine();return;}
   // Preserve authored ground clearance as residents cross gentle grades.
   Move.Z=Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z;
  }
  if(!RoutineLive()||Move.ContainsNaN()||!GetActorLocation().Equals(MoveStart,0.01))return;
  AddActorWorldOffset(Move,true);
  if(!RoutineLive())return;
  const FVector ActualMove=GetActorLocation()-MoveStart;
  if(ActualMove.ContainsNaN()||ActualMove.SizeSquared2D()>FMath::Square(RoutineStep+1.0)||FMath::Abs(ActualMove.Z)>11.0){BlockRoutine();return;}
  if(ActualMove.SizeSquared2D()>1.0&&FVector::DistSquared2D(GetActorLocation(),Target)<Step.SizeSquared2D())RoutineBlockedPulses=0;
  else BlockRoutine();
  if(bUsePersonalityRoutines&&!ActualMove.ContainsNaN()&&ActualMove.SizeSquared2D()>1.0){
   if(GetNetMode()!=NM_DedicatedServer&&GetWorld()){
    LastRoutineWorldDisplacement=ActualMove;
    LastRoutineMotionAt=GetWorld()->GetTimeSeconds();
   }
   FRotator Facing=GetActorRotation();
   const float CurrentYaw=static_cast<float>(Facing.Yaw);
   const float DesiredYaw=static_cast<float>(ActualMove.Rotation().Yaw);
   if(!Facing.ContainsNaN()&&FMath::IsFinite(DesiredYaw)){
    Facing.Yaw=FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f);
    SetActorRotation(Facing);
   }
  }
 } else {
  RoutineBlockedPulses=0;
  // Home-only gestures start after arrival, not during travel.
  const bool bAtHome=FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)<=FMath::Square(1.0)
      && FMath::Abs(GetActorLocation().Z-AuthoredHomeLocation.Z)<=10.0;
  UpdateRoutinePresentation(bRoutineHome&&!bAtHome?NAME_None:RoutineCue);
 }
}
int32 AMoonfallWorldNPC::GetBondWithHero(const AMoonfallHeroPawn* Hero) const {
 return IsValid(Hero) ? Hero->GetResidentBond(ResidentId) : 0;
}
bool AMoonfallWorldNPC::RewardResidentTrust(AMoonfallHeroPawn* Hero, int32 Points) {
 if (!IsValid(Hero) || ResidentId.IsNone() || Points <= 0 || Points > 10
     || !CanHeroInteract(Hero)) return false;
 // One introductory favor per resident; further bond progression belongs
 // to verified quest milestones, not an endlessly reusable conversation key.
 if (Hero->GetResidentBond(ResidentId) != 0) return false;
 return Hero->ChangeResidentBond(ResidentId, Points);
}
int32 AMoonfallWorldNPC::GetContractSalvageCost() const {
 if (bAmbientVisitor) return 0;
 return ResidentId == FName(TEXT("CrossroadsGuide")) ? 10
   : 10 + (MoonfallRaces::Validated(RaceId) % 4) * 5;
}
bool AMoonfallWorldNPC::CanHeroInteract(const AMoonfallHeroPawn* Hero) const {
 if(bAmbientVisitor&&bSupplyCaravan&&bCaravanRaided)return false;
 // Match the HUD and dialogue Tick: invalid range/health must not open a
 // hidden conversation, and only actors in the same live world may interact.
 if (bResidentDefeated || !IsValid(Hero) || !GetWorld() || GetWorld()->IsPaused() || Hero->GetWorld()!=GetWorld()
     || IsActorBeingDestroyed() || Hero->IsActorBeingDestroyed()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bInventoryOpen || Hero->bOptionsOpen || Hero->bAtlasOpen
     || Hero->bTalentWebOpen || !FMath::IsFinite(InteractRange)) return false;
 if(Hero->IsResidentDeathRecorded(this))return false;
 const FVector From = Hero->GetActorLocation();
 const FVector To = GetActorLocation();
 const float Range = FMath::Clamp(InteractRange, 50.f, 400.f);
 if (From.ContainsNaN() || To.ContainsNaN()
     || FVector::DistSquared(From, To) > FMath::Square(Range)) return false;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallNPCTalk), false);
 Params.AddIgnoredActor(Hero);
 FHitResult Hit;
 const bool bHit = GetWorld()->LineTraceSingleByChannel(
     Hit, From + FVector(0,0,55), To + FVector(0,0,55), ECC_Visibility, Params);
 return !bHit || Hit.GetActor() == this;
}
FString AMoonfallWorldNPC::GetRaceName() const { return FString(MoonfallRaces::Name(RaceId)); }
FString AMoonfallWorldNPC::GetCurrentActivity() const {
 // Weather-aware daily shifts: queried on demand, never on an NPC Tick.
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():0.f;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X);
 const auto Weather=MoonfallLivingSimulation::WeatherFor(
     Region,MoonfallLivingSimulation::Phase(Now,360.f));
 using ERole=MoonfallLivingSimulation::ERole;
 ERole Role=ERole::Citizen;
 if (SocialRole==FName(TEXT("Guard"))) Role=ERole::Guard;
 else if (IsMerchantServiceRole(SocialRole)) Role=ERole::Merchant;
 else if (SocialRole==FName(TEXT("Scout"))) Role=ERole::Scout;
 else if (SocialRole==FName(TEXT("Scholar"))) Role=ERole::Scholar;
 else if (SocialRole==FName(TEXT("Tinker"))) Role=ERole::Tinker;
 else if (SocialRole==FName(TEXT("Elder"))) Role=ERole::Elder;
 const bool bFreshRoutine=MoonfallNpcPolicy::FreshRoutine(Now,LastDailyRoutineAt);
 const int Shift=MoonfallNpcPolicy::DailyShift(
      bFreshRoutine?LastDailyRoutineHour:MoonfallNpcPolicy::DailyHour(-1.0,Now),GetTypeHash(ResidentId));
 const auto Alert=MoonfallLivingSimulation::ReactionFor(Role,Now-LastDangerAt);
 if(Role==ERole::Scout&&(LivingIntent==TEXT("Following")||LivingIntent==TEXT("Holding Position")||LivingIntent==TEXT("Passive")||LivingIntent==TEXT("Returning Home")||LivingIntent==TEXT("Moving to order")||LivingIntent==TEXT("Intercepting")||LivingIntent==TEXT("Flanking")||LivingIntent==TEXT("Withdrawing")||LivingIntent==TEXT("Downed")))return LivingIntent;
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&Role==ERole::Guard){
  if(LivingIntent==TEXT("Pursuing Suspect")||LivingIntent==TEXT("Confronting Suspect")){
   const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
   if(Mode&&Mode->HasGuardPursuitEvidence(this))return LivingIntent;
  }
 }
 if(Alert==MoonfallLivingSimulation::EAlertReaction::HoldPost) return TEXT("On Alert");
 if(Alert==MoonfallLivingSimulation::EAlertReaction::SeekShelter) return TEXT("Seeking Shelter");
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&Role==ERole::Guard){
  if(const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr){
   FMoonfallWorldRumor Evidence;
   if(Society->GetGuardCrimeEvidence(ResidentId,AuthoredHomeLocation,Evidence))return TEXT("Investigating Crime");
  }
 }
 const bool bRegionalIntent=LivingIntent==TEXT("Regional Watch")||
     LivingIntent==TEXT("Staying Near Home")||LivingIntent==TEXT("Cautious Work");
 const int32 RawDanger=GetLocalRegionalDanger();
 const int32 Band=MoonfallRegionalRecovery::Band(RawDanger,RegionalConcernBand);
 const auto Regional=MoonfallLivingSimulation::RegionalRoutine(Role,
     MoonfallRegionalRecovery::EffectiveDanger(RawDanger,Band),!MoonfallLivingSimulation::Severe(Weather));
 // Derive the label from the same recovery policy as movement; do not
 // report yesterday's high-alert activity after the danger tier changes.
 if(bRegionalIntent){
  using R=MoonfallLivingSimulation::ERegionalRoutine;
  switch(Regional){
   case R::GuardWatch:return TEXT("Regional Watch");
   case R::ReturnHome:return TEXT("Staying Near Home");
   case R::CautiousWork:return TEXT("Cautious Work");
   default:break;
  }
 }
 // Ordinary and specialist residents expose current activities in the existing HUD.
 // Fresh danger/weather and authored specialist roles take precedence.
 if (!bAmbientVisitor && bUsePersonalityRoutines && Role==ERole::Guard && bReviewingCombatReport) {
  if (const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr) {
   FMoonfallWorldRumor Report;
   if (Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),Report)) return TEXT("Reviewing Reports");
  }
 }
 if (!bAmbientVisitor&&bUsePersonalityRoutines&&Role==ERole::Guard
     &&LivingIntent==TEXT("Overseer Watch")
     &&MoonfallLivingSimulation::RegimeGuardWatch(CachedChronicleRegime,GetLocalRegionalDanger(),
       !MoonfallLivingSimulation::Severe(Weather)))return LivingIntent;
 if (!bAmbientVisitor && bUsePersonalityRoutines && Role==ERole::Scout
     && !MoonfallLivingSimulation::Severe(Weather) && (LivingIntent==TEXT("Guiding Nearby")||LivingIntent==TEXT("Holding Position"))) return LivingIntent;
 if (!bAmbientVisitor && bUsePersonalityRoutines && bFreshRoutine
     && (Role==ERole::Citizen||SpecialistRole(SocialRole)!=MoonfallNpcPolicy::DutyRole::None)
     && !MoonfallLivingSimulation::Severe(Weather) && !LivingIntent.IsEmpty() && !bRegionalIntent)
  return LivingIntent;
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&bFreshRoutine&&Role==ERole::Merchant
     &&!MoonfallLivingSimulation::Severe(Weather)
     &&(LivingIntent==TEXT("Resting")||LivingIntent==TEXT("Meal Break")||LivingIntent==TEXT("Conversing")))
  return LivingIntent;
 switch(MoonfallLivingSimulation::ActivityFor(Role,Shift,Weather)) {
 case MoonfallLivingSimulation::EActivity::Patrol:return TEXT("Patrolling");
 case MoonfallLivingSimulation::EActivity::Travel:return TEXT("Traveling");
 case MoonfallLivingSimulation::EActivity::Rest:return TEXT("Resting");
 case MoonfallLivingSimulation::EActivity::Shelter:return TEXT("Sheltering");
 case MoonfallLivingSimulation::EActivity::Work:
  return Role==ERole::Merchant?TEXT("Trading"):
     (Role==ERole::Guard?TEXT("Watching"):
     (Role==ERole::Scout?TEXT("Reporting"):
     (Role==ERole::Scholar?TEXT("Studying"):TEXT("Working"))));
 }
 return TEXT("Working");
}
bool AMoonfallWorldNPC::SharesRaceWith(const AMoonfallHeroPawn* Hero) const {
 return IsValid(Hero) && Hero->bRaceChosen
    && Hero->RaceId == MoonfallRaces::Validated(RaceId);
}
FString AMoonfallWorldNPC::GetSocialDisposition(const AMoonfallHeroPawn* Hero) const {
 const int32 Reputation = IsValid(Hero) ? Hero->GetFactionReputation(FactionId) : 0;
 if (Reputation <= -50) return TEXT("Hostile");
 if (Reputation <= -15) return TEXT("Wary");
 if (Reputation >= 50) return TEXT("Trusted");
 if (Reputation >= 15) return TEXT("Friendly");
 return TEXT("Neutral");
}
EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(const AMoonfallHeroPawn* Hero) const {
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 const bool bDanger=FMath::IsFinite(Now)&&Now>=LastDangerAt&&Now-LastDangerAt<85.f;
 bool bReport=false;
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&GetWorld()){
  if(const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>()){
   FMoonfallWorldRumor Report;
   bReport=Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),Report);
  }
 }
 const bool bGuard=SocialRole==FName(TEXT("Guard"));
 const auto SocialMood=MoonfallWorldPolicy::ResolveMood(GetBondWithHero(Hero),
     IsValid(Hero)?Hero->GetFactionReputation(FactionId):0,bDanger,bReport,bGuard);
 const auto Memory=IsValid(Hero)&&!bAmbientVisitor&&Hero->GetWorld()==GetWorld()
     ?MoonfallWorldPolicy::ResolveResidentMemory(Hero->GetResidentDialogueOutcome(ResidentId),Hero->HasResidentContractMemory(ResidentId))
     :MoonfallWorldPolicy::ResidentMemory::None;
 const auto BaseMood=MoonfallWorldPolicy::ApplyResidentMemoryMood(SocialMood,Memory);
 auto ResolvedMood=MoonfallWorldPolicy::ApplyMoralityMood(BaseMood,
     IsValid(Hero)?Hero->GetMoralityAlignment():0,bGuard);
 using MoonfallWorldPolicy::Mood;
 // The historical regime colors only otherwise calm reactions. Current
 // danger, reputation, memory, trust and alignment retain precedence.
 if(ResolvedMood==Mood::Calm&&IsValid(Hero)&&Hero->GetWorld()==GetWorld()
    &&!bAmbientVisitor&&bUsePersonalityRoutines&&!SettlementId.IsNone()
    &&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
    &&MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))){
  if(Hero->RecordedChronicleEnding==static_cast<int32>(MoonfallChronicle::Ending::Dawn))
   ResolvedMood=Mood::Warm;
  else if(Hero->RecordedChronicleEnding==static_cast<int32>(MoonfallChronicle::Ending::Dominion))
   ResolvedMood=bGuard?Mood::Vigilant:Mood::Wary;
 }
 // Local conditions color otherwise calm reactions only. Personal trust,
 // witnessed danger and the recorded regime retain their existing priority.
 ResolvedMood=MoonfallSettlementMood::Apply(ResolvedMood,ResolveSettlementWelfare(Hero),bGuard);
 switch(ResolvedMood){
  case Mood::Uneasy:return EMoonfallNpcMood::Uneasy;
  case Mood::Afraid:return EMoonfallNpcMood::Afraid;
  case Mood::Vigilant:return EMoonfallNpcMood::Vigilant;
  case Mood::Wary:return EMoonfallNpcMood::Wary;
  case Mood::Resentful:return EMoonfallNpcMood::Resentful;
  case Mood::Warm:return EMoonfallNpcMood::Warm;
  case Mood::Loyal:return EMoonfallNpcMood::Loyal;
  default:return EMoonfallNpcMood::Calm;
 }
}
bool AMoonfallWorldNPC::TryTalk(AMoonfallHeroPawn* Hero) {
 if (!CanHeroInteract(Hero)) return false;
 if(ActorHasTag(FName(TEXT("MoonfallDivineCouncil")))){
  const auto* Council=Cast<AMoonfallDivineCouncil>(GetOwner());
  if(!IsValid(Council))return false;
  const FText Line=Council->TalkToGod(this,Hero);
  if(Line.IsEmpty())return false;
  LastSpokenLine=Line;
  InteractionCount=FMath::Min(InteractionCount+1,1000000);
  OnDialogueStarted(Hero,LastSpokenLine);
  return true;
 }
 if (ActorHasTag(FName(TEXT("MoonfallIslandPreview")))) {
  auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  if (!IsValid(Preview) || Hero->bWaterSwimming) return false;
  if (ResidentId==FName(TEXT("MoonwatchTrader"))) {
   LastSpokenLine=FText::FromString(FString::Printf(TEXT("Breath tonic: %d credits. Carry up to three."),Preview->GetIslandTonicPrice()));
   OnDialogueStarted(Hero,LastSpokenLine);
   return true;
  }
  const int32 Id=ResidentId==FName(TEXT("MoonwatchWarden"))?0:
      ResidentId==FName(TEXT("MoonwatchCartographer"))?1:
      ResidentId==FName(TEXT("MoonwatchKeeper"))?2:-1;
  if (Id<0) return false;
  const int32 Result=Preview->TalkIslandQuest(Id);
  const TCHAR* Objective=Id==0?TEXT("Discover both shipwrecks"):
      Id==1?TEXT("Explore both caverns"):TEXT("Recover all six grotto treasures");
  LastSpokenLine=FText::FromString(Result==2?FString(TEXT("Contract complete. Moonwatch honors your discovery.")):
      Result==3?FString(TEXT("Your discovery is recorded. Thank you.")):
      FString::Printf(TEXT("%s (%d/%d), then return and speak to me."),Objective,
       Preview->GetIslandQuestProgress(Id),MoonfallIslandQuest::Required(Id)));
  InteractionCount=FMath::Min(InteractionCount+1,1000000);
  OnDialogueStarted(Hero,LastSpokenLine);
  return true;
 }
 InteractionCount = FMath::Min(InteractionCount + 1, 1000000);
 LastConversationMood=GetEmotionalState(Hero);
 // The existing custom greeting wins; default dialogue reflects ancestry.
 const FText Spoken = Greeting.EqualTo(FText::FromString(TEXT("The road stretches on. Need directions?")))
    ? FText::FromString(MoonfallRaces::Greeting(RaceId)) : Greeting;
 // Social reaction uses a stable disposition. Negative reputation changes
 // dialogue but does not magically turn a civilian into a hostile actor.
 FText Reaction = Spoken;
 const FString Disposition = GetSocialDisposition(Hero);
 // Shared ancestry earns recognition, not free reputation or blocked quests.
 if (Disposition == TEXT("Neutral") && SharesRaceWith(Hero))
  Reaction = FText::FromString(FString::Printf(
     TEXT("A fellow %s! %s"), MoonfallRaces::Name(RaceId), *Spoken.ToString()));
 if (Disposition == TEXT("Hostile")) Reaction = FText::FromString(TEXT("You are not welcome here."));
 else if (Disposition == TEXT("Wary")) Reaction = FText::FromString(TEXT("Speak carefully, stranger."));
 else if (Disposition == TEXT("Trusted")) Reaction = FText::FromString(TEXT("Welcome back, friend of our people."));
 // Citizens provide contextual opening lines without spawning dialogue actors.
 if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && IsMerchantServiceRole(SocialRole))
  Reaction = FText::FromString(TEXT("Browse my wares when the market opens."));
 else if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && SocialRole == FName(TEXT("Guard")))
  Reaction = FText::FromString(TEXT("Keep the peace inside our walls."));
 // Activity is determined only when interacted with; inhabitants never spam
 // navigation or world perception. Trust/hostility overrides daily routine.
 if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && IsMerchantServiceRole(SocialRole)
     && (GetCurrentActivity() == TEXT("Resting")
         || GetCurrentActivity() == TEXT("Sheltering")))
  Reaction = FText::FromString(TEXT("The stall is closed while I restock."));
 else if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && SocialRole == FName(TEXT("Scout"))
     && (GetCurrentActivity() == TEXT("Reporting")
         || GetCurrentActivity() == TEXT("Sheltering")))
  Reaction = FText::FromString(TEXT("The roads have changed. I am reporting what I saw."));
 // Individual trust changes the greeting without changing faction rank.
 // Negative bonds can come from quest consequences, not conversation farming.
 const int32 Bond = GetBondWithHero(Hero);
 if (Disposition != TEXT("Hostile") && Bond >= 60)
  Reaction = FText::FromString(FString::Printf(
    TEXT("My trusted companion, %s stands with you."), *DisplayName.ToString()));
 else if (Disposition != TEXT("Trusted") && Bond <= -60)
  Reaction = FText::FromString(TEXT("I remember what you did. Keep your distance."));
 // Modest social warmth or personal caution changes otherwise neutral
 // greetings, but never overrides authored contracts, explicit hostility,
 // ancestry recognition or strong bond dialogue.
 if(!bAmbientVisitor && bUsePersonalityRoutines && Disposition==TEXT("Neutral")
     && !SharesRaceWith(Hero) && Bond>-60 && Bond<60 && SocialRole==FName(TEXT("Citizen"))
     && Greeting.EqualTo(FText::FromString(TEXT("The road stretches on. Need directions?")))){
  if(LastConversationMood==EMoonfallNpcMood::Warm)
   Reaction=FText::FromString(TEXT("Good to see you again. How fares the road?"));
  else if(LastConversationMood==EMoonfallNpcMood::Wary)
   Reaction=FText::FromString(TEXT("I would rather keep our distance for now."));
 }
 // Friendly faction standing is meaningful even before the trusted tier.
 // Preserve authored greetings, ancestry, strong bonds and contract priority.
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Friendly")
     &&Bond>-60&&Bond<60){
  const TCHAR* Welcome=IsMerchantServiceRole(SocialRole)?TEXT(" Your good name is known among our traders."):
      SocialRole==FName(TEXT("Guard"))?TEXT(" You have earned the goodwill of our watch."):
      SocialRole==FName(TEXT("Scout"))?TEXT(" Our scouts speak well of you."):
      TEXT(" You are welcome among our people.");
  Reaction=FText::FromString(Reaction.ToString()+Welcome);
 }
 // Accepted one-time contracts have useful, contextual status.
 if (!bAmbientVisitor && Disposition != TEXT("Hostile")
     && Hero->SupportsResidentContract(ResidentId)
     && Hero->GetResidentQuestState(ResidentId) == 0) {
  // Firstlight residents can tell their authored story on first meeting
  // while retaining the existing one-time salvage contract acceptance.
  // All Crossroads and other NPC dialogue remains unchanged.
  const FString Offer = TEXT("I have a task for you. Select Accept in our conversation.");
  Reaction = SettlementId == FName(TEXT("Firstlight"))
    ? FText::FromString(Spoken.ToString() + TEXT(" ") + Offer)
    : FText::FromString(Offer);
 }
 else if (!bAmbientVisitor && Disposition != TEXT("Hostile") && Hero->GetResidentQuestState(ResidentId) == 1)
  Reaction = FText::FromString(FString::Printf(
    TEXT("Bring me %d salvage. Select Turn In when ready."), GetContractSalvageCost()));
 else if (!bAmbientVisitor && Disposition != TEXT("Hostile") && Hero->GetResidentQuestState(ResidentId) == 2)
  Reaction = FText::FromString(TEXT("Our people remember your help. Thank you."));
 // Short-lived witness memory never changes quests or faction reputation.
 bool bWarningSpoken=false;
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 if (FMath::IsFinite(Now) && Now>=LastDangerAt && Now-LastDangerAt<85.f
     && Disposition!=TEXT("Hostile")){
  bWarningSpoken=true;
  Reaction=FText::FromString(Reaction.ToString()
      + TEXT(" I heard fighting nearby. Stay alert."));
 }
 else if (!bAmbientVisitor && Disposition!=TEXT("Hostile") && bUsePersonalityRoutines) {
  if (const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr) {
   FMoonfallWorldRumor Report;
   if (Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),Report)) {
    bWarningSpoken=true;
    const TCHAR* Warning=SocialRole==FName(TEXT("Guard"))
        ? TEXT(" We have reports of fighting nearby. Nothing is confirmed yet.")
        : TEXT(" Someone mentioned fighting nearby. I cannot say for certain.");
    Reaction=FText::FromString(Reaction.ToString()+Warning);
   }
  }
 }
 // Personal history survives changing alignment and respawning. Actual
 // warnings and hostile dialogue retain precedence; no reputation is awarded.
 bool bMemorySpoken=false;
 if(!bWarningSpoken&&!bAmbientVisitor&&Disposition!=TEXT("Hostile")){
  using MoonfallWorldPolicy::ResidentMemory;
  const auto Memory=MoonfallWorldPolicy::ResolveResidentMemory(Hero->GetResidentDialogueOutcome(ResidentId),Hero->HasResidentContractMemory(ResidentId));
  const TCHAR* MemoryLine=nullptr;
  switch(Memory){
   case ResidentMemory::Supplies:MemoryLine=TEXT(" I remember the supplies you shared.");break;
   case ResidentMemory::EmergencyAid:MemoryLine=TEXT(" Your aid came when I needed it most.");break;
   case ResidentMemory::CommunityRelief:MemoryLine=TEXT(" Our community remembers your relief efforts.");break;
   case ResidentMemory::Threatened:MemoryLine=TEXT(" I have not forgotten your threat.");break;
   case ResidentMemory::ThreatenedButHelped:MemoryLine=TEXT(" You helped me, but I still remember your threat.");break;
   case ResidentMemory::Declined:MemoryLine=TEXT(" I remember that you chose not to intervene.");break;
   case ResidentMemory::ContractHelp:
    if(Hero->GetResidentQuestState(ResidentId)!=2)MemoryLine=TEXT(" I remember your help.");
    break;
   default:break;
  }
  if(MemoryLine){Reaction=FText::FromString(Reaction.ToString()+MemoryLine);bMemorySpoken=true;}
 }
 // Shared moral news is hearsay, not personal memory or criminal evidence.
 // Validate the origin's saved decision before acknowledging the report.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Neutral")){
  if(const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr){
   FMoonfallWorldRumor News;
   if(Society->GetRelayedMoralNews(ResidentId,News)){
    const int32 Outcome=Hero->GetResidentDialogueOutcome(News.Origin);
    if(Outcome>=0&&Outcome<=9){
     const int Weight=MoonfallWorldPolicy::ChoiceAlignmentWeight(static_cast<MoonfallWorldPolicy::MoralityChoice>(Outcome));
     const FString Id=News.RumorId.ToString();
     const bool bAid=Weight>0&&Id==FString(TEXT("MoralAid_"))+News.Origin.ToString();
     const bool bThreat=Weight<0&&Id==FString(TEXT("MoralThreat_"))+News.Origin.ToString();
     if(bAid||bThreat){
      bMemorySpoken=true;
      Reaction=FText::FromString(Reaction.ToString()+(bAid
       ?TEXT(" I heard you helped someone. Word travels.")
       :TEXT(" I heard someone was threatened. I hope the story is wrong.")));
     }
    }
   }
  }
 }
 // Local welfare is independent of the player's current moral appearance.
 // Reports and personal history remain the higher-priority conversation.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition!=TEXT("Hostile")){
  using MoonfallWorldPolicy::SettlementWelfare;
  const auto Welfare=MoonfallWorldPolicy::WelfareForDeeds(ResolveSettlementWelfare(Hero));
  const TCHAR* WelfareLine=nullptr;
  switch(Welfare){
   case SettlementWelfare::Distressed:WelfareLine=TEXT(" Our community is struggling after recent threats.");break;
   case SettlementWelfare::Strained:WelfareLine=TEXT(" People here are uneasy about what has happened.");break;
   case SettlementWelfare::Recovering:WelfareLine=TEXT(" Things are looking brighter for our community.");break;
   case SettlementWelfare::Thriving:WelfareLine=TEXT(" Our community has reason to celebrate the support it has received.");break;
   default:break;
  }
  if(WelfareLine){Reaction=FText::FromString(Reaction.ToString()+WelfareLine);bMemorySpoken=true;}
 }
 // Existing delegates retain their native roles and protected contracts.
 // The office address is an optional addition to the ordinary conversation.
 if(!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines
    &&Disposition!=TEXT("Hostile")&&!SettlementId.IsNone()
    &&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))){
  for(int32 Zone=0;Zone<MoonfallChronicle::ActCount;++Zone){
   if(ResidentId!=FName(UTF8_TO_TCHAR(MoonfallChronicle::RegionalDelegates[Zone].Id)))continue;
   if(const auto* Government=MoonfallChronicle::RegionalGovernment(Zone,Hero->RecordedChronicleEnding,
       static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))){
    Reaction=FText::FromString(Reaction.ToString()+TEXT(" ")+UTF8_TO_TCHAR(Government->Address));
    bMemorySpoken=true;
   }
   break;
  }
 }
 // Public aftermath is subordinate to immediate warnings and personal
 // history, and never replaces the existing quest instructions.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines
    &&Disposition!=TEXT("Hostile")&&!SettlementId.IsNone()){
  using MoonfallChronicle::ResidentAftermathRole;
  const auto Role=SocialRole==FName(TEXT("Guard"))?ResidentAftermathRole::Guard:
   IsMerchantServiceRole(SocialRole)?ResidentAftermathRole::Service:
   SocialRole==FName(TEXT("Scout"))?ResidentAftermathRole::Scout:ResidentAftermathRole::Citizen;
  if(const char* Line=MoonfallChronicle::ResidentAftermathLine(Hero->RecordedChronicleEnding,Role,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))){
   Reaction=FText::FromString(Reaction.ToString()+TEXT(" ")+UTF8_TO_TCHAR(Line));
   bMemorySpoken=true;
  }
 }
 // Champion hunt guidance and historical reactions do not replace contracts.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines
    &&Disposition!=TEXT("Hostile")&&!SettlementId.IsNone()&&SettlementId!=FName(TEXT("Firstlight"))
    &&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))&&!AuthoredHomeLocation.ContainsNaN()
    &&AuthoredHomeLocation.Y<=-1800.f&&Hero->IsCompanionPartyRestoreReady()){
  const int Region=MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X);
  const int Bit=MoonfallChampionLegacy::Bit(Region);
  const bool bWon=Bit&&(Hero->GetLunarChampionWonMask()&Bit);
  const bool bPaid=Bit&&(Hero->GetLunarChampionPaidMask()&Bit);
  if(bWon||(Bit&&MoonfallChampionLegacy::HuntReady(Hero->Level,Hero->GetDefeatedDungeonBossCount(Region),Hero->GetLunarChampionWonMask(),Region))){
   Reaction=FText::FromString(Reaction.ToString()+TEXT(" ")+UTF8_TO_TCHAR(MoonfallChampionLegacy::ResidentLine(Region,bWon,bPaid)));
   bMemorySpoken=true;
  }
 }
 // Market news is a read-only local observation, not a personal deed or
 // rumor. It never displaces danger warnings, remembered deeds, welfare
 // dialogue or a delegate's address, and never changes quest access.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines
    &&Disposition!=TEXT("Hostile")&&!SettlementId.IsNone()
    &&SettlementId!=FName(TEXT("Firstlight"))
    &&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
    &&!AuthoredHomeLocation.ContainsNaN()&&AuthoredHomeLocation.Y<=-1800.f){
  const auto* TradeMode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
  const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X);
  const int32 Danger=IsValid(TradeMode)?TradeMode->GetRegionalDanger(Region):-1;
  if(Danger>=0&&Danger<65&&Hero->IsCompanionPartyRestoreReady()){
   const int32 Government=MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))
      ?Hero->RecordedChronicleEnding:0;
   const auto Market=MoonfallLivingSimulation::MarketSupply(Region,Government,Danger,
       Government?Hero->RegionalTreatyMask:0,TradeMode->GetRegionalTradeStrain(Region));
   using MoonfallLivingSimulation::ESupply;
   const bool bService=IsMerchantServiceRole(SocialRole);
   const TCHAR* MarketLine=nullptr;
   if(Market==ESupply::Critical)
    MarketLine=bService?TEXT(" Essential stock is nearly gone. We need a relief shipment."):
        TEXT(" Supplies are running dangerously low. We are hoping a shipment reaches us.");
   else if(Market==ESupply::Scarce)
    MarketLine=bService?TEXT(" Stock is running short. The next shipment matters."):
        TEXT(" Supplies are scarce lately. We are making do.");
   else if(Market==ESupply::Connected&&bService)
    MarketLine=TEXT(" Our trade agreements keep supplies moving.");
   if(MarketLine){Reaction=FText::FromString(Reaction.ToString()+MarketLine);bMemorySpoken=true;}
  }
 }
 // Alignment acknowledgement supplements quest instructions; it never changes
 // their availability, witness records or the resident's actual allegiance.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Neutral")
    &&Bond>-15&&Bond<15){
  using MoonfallWorldPolicy::AlignmentTier;
  const auto Tier=MoonfallWorldPolicy::MoralityTier(Hero->GetMoralityAlignment());
  const TCHAR* AlignmentLine=nullptr;
  if(Tier==AlignmentTier::Demonic&&LastConversationMood==EMoonfallNpcMood::Afraid)
   AlignmentLine=TEXT(" Please, I want no trouble with you.");
  else if(Tier==AlignmentTier::Demonic&&LastConversationMood==EMoonfallNpcMood::Vigilant)
   AlignmentLine=TEXT(" I will be watching you.");
  else if(Tier==AlignmentTier::Corrupted&&LastConversationMood==EMoonfallNpcMood::Wary)
   AlignmentLine=TEXT(" Your presence makes me uneasy.");
  else if(Tier==AlignmentTier::Divine&&LastConversationMood==EMoonfallNpcMood::Warm)
   AlignmentLine=TEXT(" Your presence gives me hope.");
  else if(Tier==AlignmentTier::Virtuous&&LastConversationMood==EMoonfallNpcMood::Warm)
   AlignmentLine=TEXT(" It is good to see a kind face.");
  if(AlignmentLine)Reaction=FText::FromString(Reaction.ToString()+AlignmentLine);
 }
 // Only the actual recruited companion may speak about active party orders.
 // This is read-only dialogue: it cannot change stance, bond or health.
 const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
 const bool bActiveCompanion=!bAmbientVisitor&&IsValid(Mode)&&Mode->GetLocalCompanionForHero(Hero)==this;
 if(bActiveCompanion&&Disposition!=TEXT("Hostile")&&Bond>=60){
  const TCHAR* PartyLine=nullptr;
  if(bCompanionDowned)PartyLine=TEXT(" I need help before I can travel again.");
  else if(Mode->LocalCompanionStance==EMoonfallCompanionStance::Hold)PartyLine=TEXT(" I will hold this position until you give another order.");
  else if(Mode->LocalCompanionStance==EMoonfallCompanionStance::Passive)PartyLine=TEXT(" I will stay out of the fighting unless you change my orders.");
  else if(Mode->LocalCompanionStance==EMoonfallCompanionStance::Follow){
   PartyLine=Mode->LocalCompanionRole==EMoonfallCompanionRole::Protector?TEXT(" I will watch your flank as we travel."):
       Mode->LocalCompanionRole==EMoonfallCompanionRole::Striker?TEXT(" I am ready to support your next fight."):
       TEXT(" I am ready to travel with you.");
  }
  if(PartyLine)Reaction=FText::FromString(Reaction.ToString()+PartyLine);
  // A calm, following companion can comment on existing campaign progress.
  // These records describe the hero's achievements, not shared eyewitness memory.
  if(!bCompanionDowned&&Mode->LocalCompanionStance==EMoonfallCompanionStance::Follow
      &&!Hero->IsRecentlyInCombatForAmbientAI()){
   const int32 Victories=Hero->GetTotalDefeatedDungeonBosses();
   const int32 Discovered=Hero->GetTotalDiscoveredDungeons();
   const TCHAR* ProgressLine=nullptr;
   if(Victories==30)ProgressLine=TEXT(" You have defeated every mainland dungeon boss.");
   else if(Victories>=5&&Victories<30)ProgressLine=TEXT(" Your victories are making a difference across the mainland.");
   else if(Victories>0&&Victories<5)ProgressLine=TEXT(" You have already faced a dungeon boss and prevailed.");
   else if(Victories==0&&Discovered>=5&&Discovered<=30)ProgressLine=TEXT(" You have found several dungeon entrances. There is much left to explore.");
   if(ProgressLine)Reaction=FText::FromString(Reaction.ToString()+ProgressLine);
  }
 }
 const int32 RegionalDanger=GetLocalRegionalDanger();
 if(!bWarningSpoken&&!bMemorySpoken&&!bAmbientVisitor&&!bActiveCompanion&&Disposition!=TEXT("Hostile")&&RegionalDanger>=65&&RegionalDanger<=100){
  const TCHAR* RegionalWarning=SocialRole==FName(TEXT("Guard"))?TEXT(" The province is on alert. We are keeping close to our posts."):
      IsMerchantServiceRole(SocialRole)?TEXT(" Trade continues, but I am staying close to my stall."):
      SocialRole==FName(TEXT("Scout"))?TEXT(" The roads are dangerous. I am staying near the settlement."):
      TEXT(" The province is on alert. I am staying close to home.");
  Reaction=FText::FromString(Reaction.ToString()+RegionalWarning);
 }
 // Address a familiar character by their saved fictional first name.
 // Preserve authored quest/merchant lines, hostile reactions and all game state.
 if(!bAmbientVisitor&&Disposition!=TEXT("Hostile")&&Disposition!=TEXT("Wary")&&Bond>=15){
  const FString Name=Hero->GetSavedCharacterName(false);
  if(!Name.IsEmpty())Reaction=FText::FromString(Name+TEXT(", ")+Reaction.ToString());
 }
 LastSpokenLine = Reaction;
 // The established dialogue callback stays authoritative. Optional mood
 // montages are attempted only afterward, if the NPC and rig still exist.
 const TWeakObjectPtr<AMoonfallWorldNPC> Self(this);
 OnDialogueStarted(Hero, Reaction);
 if (Self.IsValid() && !Self->IsActorBeingDestroyed() && IsValid(Self->CharacterRig))
 {
  const auto* MoodEnum = StaticEnum<EMoonfallNpcMood>();
  const FName MoodCue(*FString::Printf(TEXT("Dialogue.%s"), *MoodEnum->GetNameStringByValue(static_cast<int64>(Self->LastConversationMood))));
  if (Self->CharacterRig->PresentationCues.Contains(MoodCue))
  {
   Self->CharacterRig->SetRigVisualTier(EMoonfallRigVisualTier::Full);
   Self->CharacterRig->PlayPresentationCue(MoodCue);
  }
 }
 return true;
}

bool AMoonfallWorldNPC::OfferResidentQuest(AMoonfallHeroPawn* Hero) {
 if (bAmbientVisitor || ResidentId.IsNone() || !CanHeroInteract(Hero)
     || Hero->GetFactionReputation(FactionId) <= -50) return false;
 return Hero->AcceptResidentQuest(ResidentId);
}
bool AMoonfallWorldNPC::TurnInResidentQuest(AMoonfallHeroPawn* Hero) {
 if (bAmbientVisitor || ResidentId.IsNone() || !CanHeroInteract(Hero)
     || Hero->GetFactionReputation(FactionId) <= -50) return false;
 return Hero->CompleteResidentQuest(this);
}
