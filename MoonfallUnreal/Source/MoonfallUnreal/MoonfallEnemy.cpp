#include "MoonfallSfxSubsystem.h"
#include "MoonfallEnemy.h"
#include "MoonfallDragonAudioBridge.h"
#include "MoonfallDragons.h"
#include "MoonfallBossPhasePolicy.h"
#include "MoonfallDragonProfiles.h"
#include "MoonfallDragonPopulation.h"
#include "MoonfallArena.h"
#include "MoonfallNorthContinentActor.h"
#include "MoonfallIslandDragonRoost.h"
#include "MoonfallDragonArt.h"
#include "MoonfallDragonTactics.h"
#include "MoonfallDragonBreath.h"
#include "MoonfallDragonFoodSource.h"
#include "MoonfallAIWaterSource.h"
#include "MoonfallAIFoodSource.h"
#include "MoonfallEnemyProjectile.h"
#include "MoonfallActorRigComponent.h"
#include "MoonfallAttributes.h"
#include "MoonfallQuestXP.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "MoonfallAquaticProfiles.h"
#include "MoonfallAquaticTactics.h"
#include "MoonfallAquaticArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallAttackTellVisual.h"
#include "MoonfallEliteTactics.h"
#include "MoonfallPackTactics.h"
#include "MoonfallOmniattack.h"
#include "MoonfallPracticeAI.h"
#include "MoonfallGuardianFootprint.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallDungeonLayout.h"
#include "MoonfallRaceCatalog.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "DrawDebugHelpers.h"
#include "CollisionQueryParams.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Misc/GuardValue.h"
#include "HAL/PlatformTime.h"
AMoonfallEnemy::AMoonfallEnemy() {
  Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
  SetRootComponent(Body);
  CharacterRig = CreateDefaultSubobject<UMoonfallActorRigComponent>(TEXT("CharacterPresentationRig"));
  static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  if (Sphere.Succeeded()) Body->SetStaticMesh(Sphere.Object);
  Body->SetCollisionProfileName(TEXT("BlockAll"));
  Body->SetRelativeScale3D(FVector(0.85f,0.85f,1.4f));
  // One non-colliding, render-only attack cue per enemy; preserve the collision root.
  AttackTellMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AttackTellMarker"));
  AttackTellMarker->SetupAttachment(Body);
  static ConstructorHelpers::FObjectFinder<UStaticMesh> TellCube(TEXT("/Engine/BasicShapes/Cube.Cube"));
  if (TellCube.Succeeded()) AttackTellMarker->SetStaticMesh(TellCube.Object);
  AttackTellMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  AttackTellMarker->SetCollisionResponseToAllChannels(ECR_Ignore);
  AttackTellMarker->SetGenerateOverlapEvents(false);
  AttackTellMarker->SetCastShadow(false);
  AttackTellMarker->SetVisibility(false);
  PrimaryActorTick.bCanEverTick = true;
  PrimaryActorTick.TickInterval = 0.1f;
}
int32 AMoonfallEnemy::GetDirectionalWindup(float Now, const FVector& HeroPosition) const {
 if (!bElite || bBoss || bCompanionAttackCommitted || IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f
     || !FMath::IsFinite(Now) || !FMath::IsFinite(WindupEndsAt) || WindupEndsAt <= Now
     || !FMath::IsFinite(AttackRange) || AttackRange <= 0.f
     || !FMath::IsFinite(CurrentAttackRangeMultiplier) || CurrentAttackRangeMultiplier <= 0.f
     || LockedAttackDirection.ContainsNaN() || HeroPosition.ContainsNaN() || !MoonfallOmniattack::ValidAngle(CommittedSwordAngle)) return -1;
 const FVector Delta = HeroPosition - GetActorLocation();
 const float Range = FMath::Clamp(AttackRange * CurrentAttackRangeMultiplier + 60.f, 0.f, 650.f);
 if (Delta.ContainsNaN() || Delta.SizeSquared() > FMath::Square(Range)) return -1;
 if (!Delta.IsNearlyZero() && FVector::DotProduct(LockedAttackDirection, Delta.GetSafeNormal2D())
      < (CurrentAttackRangeMultiplier > 1.2f ? -0.35f : 0.f)) return -1;
 return CommittedSwordAngle;
}
MoonfallSpellBook::FStatusSnapshot AMoonfallEnemy::GetElementalStatus(float Now) const {
 const bool Eligible=FMath::IsFinite(Health)&&Health>0.f&&!IsActorBeingDestroyed()
  &&!bBoss&&!bElite&&!ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
  &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
 return MoonfallSpellBook::StatusSnapshot(ElementDebuffs,ElementPeriodic,Now,Eligible,
    MoonfallPackTactics::WardActive(Now,SupportWardUntil),SupportWardUntil);
}

void AMoonfallEnemy::RefreshAttackTellMarker(float Now, bool bReduceMotion) {
 if (!IsValid(AttackTellMarker)) return;
 const bool bWindup = bEnableProceduralAttackTell && !bBoss
  && FMath::IsFinite(Now) && FMath::IsFinite(Health) && Health > 0.f
  && FMath::IsFinite(WindupEndsAt) && WindupEndsAt > Now
  && FMath::IsFinite(CurrentWindup) && CurrentWindup > 0.f
  && FMath::IsFinite(CurrentAttackMultiplier) && FMath::IsFinite(CurrentAttackRangeMultiplier);
 if (!bWindup) {
  if (AttackTellMarker->IsVisible()) AttackTellMarker->SetVisibility(false);
  return;
 }
 const auto Type = MoonfallAttackTellVisual::Select(
  false, CurrentAttackMultiplier, CurrentAttackRangeMultiplier);
 const auto Profile = MoonfallAttackTellVisual::Profile(Type);
 const float Progress = MoonfallAttackTellVisual::Progress(
  WindupEndsAt - Now, CurrentWindup, bReduceMotion);
 const float Growth = MoonfallAttackTellVisual::Growth(Progress);
 const FVector Scale(Profile.Width * Growth, Profile.Depth * Growth, Profile.Height * Growth);
 const FVector Location(0.f, 0.f, 107.f + (bReduceMotion ? 0.f : 14.f * Progress));
 const FRotator Rotation(0.f, bReduceMotion ? 0.f : Profile.YawDegrees * Progress, 0.f);
 if (!AttackTellMarker->GetRelativeScale3D().Equals(Scale, KINDA_SMALL_NUMBER))
  AttackTellMarker->SetRelativeScale3D(Scale);
 if (!AttackTellMarker->GetRelativeLocation().Equals(Location, KINDA_SMALL_NUMBER))
  AttackTellMarker->SetRelativeLocation(Location);
 if (!AttackTellMarker->GetRelativeRotation().Equals(Rotation, KINDA_SMALL_NUMBER))
  AttackTellMarker->SetRelativeRotation(Rotation);
 if (!AttackTellMarker->IsVisible()) AttackTellMarker->SetVisibility(true);
}
FString AMoonfallEnemy::GetRaceName() const { return FString(MoonfallRaces::Name(RaceId)); }
float AMoonfallEnemy::GetAquaticWarningRemaining(float Now) const {
 if (!ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))) || Health <= 0.f
     || !FMath::IsFinite(Health) || !FMath::IsFinite(Now) || !FMath::IsFinite(WindupEndsAt)) return 0.f;
 return FMath::Max(0.f, WindupEndsAt - Now);
}
int32 AMoonfallEnemy::GetAquaticPhase() const {
 return MoonfallAquatic::Phase(AquaticProfileId, MaxHealthAtSpawn > 0.f ? Health / MaxHealthAtSpawn : 1.f);
}
void AMoonfallEnemy::NotifyRangedProjectileCountered(bool bPerfectDodge)
{
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f)return;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now))return;
 const float Recovery=bPerfectDodge
   ?(FMath::IsFinite(PerfectDodgeRecoverySeconds)?FMath::Clamp(PerfectDodgeRecoverySeconds,0.f,2.f):0.5f)
   :0.75f;
 HitReactionEndsAt=FMath::Max(FMath::IsFinite(HitReactionEndsAt)?HitReactionEndsAt:Now,Now+Recovery);
 NextAttackAt=FMath::Max(FMath::IsFinite(NextAttackAt)?NextAttackAt:Now,HitReactionEndsAt+0.35f);
 WindupEndsAt=-1.f;
 BossWarningEndTime=-1.f;
 bComboSecondHitPending=false;
 bComboSecondHitActive=false;
 const float Pressure=bPerfectDodge
   ?(FMath::IsFinite(PerfectDodgePostureDamage)?FMath::Clamp(PerfectDodgePostureDamage,0.f,100.f):0.f)
   :(FMath::IsFinite(ParryPostureDamage)?FMath::Clamp(ParryPostureDamage,0.f,100.f):0.f);
 if(Pressure>0.f)ApplyPostureDamage(Pressure);
 if(!IsValid(this)||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f)return;
 if(bPerfectDodge)OnPerfectDodged(Pressure);
 else OnPerfectParried(Recovery);
}

void AMoonfallEnemy::BuildDragonPreviewArt() {
 // Native placeholder enemies only; authored skeletal meshes and divine art are untouched.
 if(GetClass()!=AMoonfallEnemy::StaticClass()||!DivineBossId.IsNone()||
    !MoonfallDragonArt::Look(DragonProfileId)||!IsValid(Body)||!Body->GetStaticMesh()||
    Body->GetStaticMesh()->GetPathName()!=TEXT("/Engine/BasicShapes/Sphere.Sphere")||
    !IsValid(AttackTellMarker)||!AttackTellMarker->GetStaticMesh()||GetNetMode()==NM_DedicatedServer)return;
 auto* Material=Body->CreateDynamicMaterialInstance(0);
 if(IsValid(Material)) {
  FLinearColor Original;
  const FName Color(TEXT("Color"));
  if(Material->GetVectorParameterValue(FMaterialParameterInfo(Color),Original))
   Material->SetVectorParameterValue(Color,MoonfallDragonArt::Tint(DragonProfileId));
 }
 auto Batch=[&](const TCHAR* Name,UStaticMesh* Mesh,const TArray<FTransform>& Parts,const FVector& Pivot) {
  auto* Component=NewObject<UInstancedStaticMeshComponent>(this,FName(Name));
  if(!IsValid(Component))return static_cast<UInstancedStaticMeshComponent*>(nullptr);
  Component->SetupAttachment(Body);
  Component->SetRelativeLocation(Pivot);
  Component->SetStaticMesh(Mesh);
  if(IsValid(Material))Component->SetMaterial(0,Material);
  Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Component->SetCollisionResponseToAllChannels(ECR_Ignore);
  Component->SetGenerateOverlapEvents(false);
  Component->SetCanEverAffectNavigation(false);
  Component->SetCastShadow(false);
  Component->SetCullDistances(3500,5500);
  AddInstanceComponent(Component);
  Component->RegisterComponent();
  for(const FTransform& Part:Parts)Component->AddInstance(Part);
  return Component;
 };
 Batch(TEXT("DragonPreviewAnatomy"),Body->GetStaticMesh(),MoonfallDragonArt::BodyParts(DragonProfileId),FVector::ZeroVector);
 Batch(TEXT("DragonPreviewHorns"),AttackTellMarker->GetStaticMesh(),MoonfallDragonArt::Horns(DragonProfileId),FVector::ZeroVector);
 DragonLeftWing=Batch(TEXT("DragonPreviewLeftWing"),Body->GetStaticMesh(),MoonfallDragonArt::WingParts(DragonProfileId,-1.f),FVector(15,-34,12));
 DragonRightWing=Batch(TEXT("DragonPreviewRightWing"),Body->GetStaticMesh(),MoonfallDragonArt::WingParts(DragonProfileId,1.f),FVector(15,34,12));
}
void AMoonfallEnemy::UpdateDragonPreviewArt(float Now,bool bReduceMotion) {
 if(!IsValid(DragonLeftWing)||!IsValid(DragonRightWing)||!FMath::IsFinite(Now))return;
 const float Roll=MoonfallDragonArt::WingRoll(static_cast<MoonfallDragons::EFlightMode>(DragonFlightMode),Now,bReduceMotion);
 const FRotator Left(0,0,-Roll),Right(0,0,Roll);
 if(!DragonLeftWing->GetRelativeRotation().Equals(Left,0.25f))DragonLeftWing->SetRelativeRotation(Left);
 if(!DragonRightWing->GetRelativeRotation().Equals(Right,0.25f))DragonRightWing->SetRelativeRotation(Right);
}

void AMoonfallEnemy::FinishDragonAbility(unsigned Family,float Now) {
 MoonfallDragonTactics::FFamilyRecovery Recovery{DragonFamilyReadyAt[0],DragonFamilyReadyAt[1],DragonFamilyReadyAt[2]};
 Recovery.Finish(DragonProfileId,DragonPopulationId,Family,Now);
 DragonFamilyReadyAt[0]=Recovery.BreathAt;
 DragonFamilyReadyAt[1]=Recovery.DiveAt;
 DragonFamilyReadyAt[2]=Recovery.PowerAt;
}

void AMoonfallEnemy::CancelDragonAttack() {
 if(!MoonfallDragons::Profile(DragonProfileId))return;
 const bool bWasDiving=bDragonDiveActive;
 if(GetWorld()){
  const float Now=GetWorld()->GetTimeSeconds();
  if(bWasDiving)FinishDragonAbility(MoonfallDragonTactics::FamilyDive,Now);
  if(DragonBreathPulses>0)FinishDragonAbility(MoonfallDragonTactics::FamilyBreath,Now);
 }
 bDragonDiveActive=false;
 DragonBreathPulses=0;
 DragonBreathNextAt=-1.f;DragonBreathEndsAt=-1.f;DragonDiveDeadline=-1.f;
 WindupEndsAt=-1.f;BossWarningEndTime=-1.f;
 if(bWasDiving) {
  DragonFlightMode=static_cast<int32>(MoonfallDragons::EFlightMode::Landing);
  DragonLandingGoal=DungeonHomePosition;
  DragonLandingCandidate=0;DragonLandingRetryAt=-1.f;
 }
 DragonBehavior=FText::FromString(UTF8_TO_TCHAR(MoonfallDragons::ModeName(static_cast<MoonfallDragons::EFlightMode>(DragonFlightMode))));
}

bool AMoonfallEnemy::IsEdibleWildlife() const {
 return MoonfallAINutrition::CanLeaveCarrion(
  ActorHasTag(FName(TEXT("MoonfallWildlife")))||ActorHasTag(FName(TEXT("MoonfallLivestock")))||ActorHasTag(FName(TEXT("MoonfallBeast"))),
  ActorHasTag(FName(TEXT("MoonfallProtected")))||DragonProfileId>=0||!DivineBossId.IsNone(),bBoss,bElite,
  ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))),ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice"))),
  ActorHasTag(FName(TEXT("MoonfallQuestTarget")))||ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")))||ActorHasTag(FName(TEXT("MoonfallDungeonBoss"))));
}
void AMoonfallEnemy::NoticePredator(AMoonfallEnemy* Predator,float Now){
 if(!HasAuthority()||!IsEdibleWildlife()||!ActorHasTag(FName(TEXT("MoonfallHuntPrey")))||!IsValid(Predator)||Predator->GetWorld()!=GetWorld()||Predator==this||!FMath::IsFinite(Now))return;
 if(!FMath::IsFinite(Health)||Health<=0.f||FVector::DistSquared2D(GetActorLocation(),Predator->GetActorLocation())>FMath::Square(400.f))return;
 if(auto* Prior=PerceivedPredator.Get()){
  if(Prior!=Predator&&Now<PredatorFleeUntil&&FVector::DistSquared2D(GetActorLocation(),Prior->GetActorLocation())<FVector::DistSquared2D(GetActorLocation(),Predator->GetActorLocation()))return;
 }
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallPreyNotice),false,this);
 Query.AddIgnoredActor(Predator);
 FHitResult Hit;
 if(GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Predator->GetActorLocation(),ECC_Visibility,Query))return;
 PerceivedPredator=Predator;PredatorFleeUntil=Now+4.f;
 if(PrimaryActorTick.TickInterval>.1f)SetActorTickInterval(.1f);
}
bool AMoonfallEnemy::AdvancePredatorEscape(float Now,float Delta,const FVector& HeroLocation,bool Staggered){
 auto* Predator=PerceivedPredator.Get();
 const FVector Start=GetActorLocation();
 if(!IsValid(Predator)||Predator->IsActorBeingDestroyed()||Predator->Health<=0.f||!Predator->bDragonHunting||Predator->DragonPrey.Get()!=this||
    !MoonfallAINutrition::CanFlee(Now,PredatorFleeUntil,float(FVector::Dist2D(Start,Predator->GetActorLocation())),float(FVector::Dist2D(Start,HeroLocation)),
     !IsEdibleWildlife()||!ActorHasTag(FName(TEXT("MoonfallHuntPrey")))||Now-LastNonPredationHitAt<15.f||Now-LastSawHeroAt<15.f,
     Staggered||Now<PostureBrokenUntil||MoonfallSpellBook::Frozen(ElementDebuffs,Now,true)||MoonfallSpellBook::BloodBound(ElementDebuffs,Now,MoonfallSpellBook::BloodBendingRace(RaceId)))){
  bFleeingPredator=false;PerceivedPredator.Reset();return false;
 }
 const FVector Threat=Predator->GetActorLocation();
 FVector Away=(Start-Threat).GetSafeNormal2D();
 if(Away.IsNearlyZero())Away=GetActorForwardVector().GetSafeNormal2D();
 if(Away.IsNearlyZero())return false;
 const bool bWoundedPrey=MaxHealthAtSpawn>0.f&&Health/MaxHealthAtSpawn<.35f;
 const float Step=MoonfallAINutrition::EscapeSpeed(ChaseSpeed,Delta,bWoundedPrey);
 bFleeingPredator=true;
 if(Step<=0.f)return true;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallPreyEscape),false,this);
 Query.AddIgnoredActor(Predator);
 FHitResult CurrentFloor;
 if(!GetWorld()->LineTraceSingleByChannel(CurrentFloor,Start,Start-FVector(0,0,180),ECC_Visibility,Query))return true;
 const double Clearance=Start.Z-CurrentFloor.ImpactPoint.Z;
 if(Clearance<20.0||Clearance>150.0)return true;
 const float Sign=GetUniqueID()%2u?1.f:-1.f;
 for(float Angle:{0.f,Sign*55.f,-Sign*55.f}){
  FVector Candidate=Start+Away.RotateAngleAxis(Angle,FVector::UpVector)*Step;
  FHitResult Floor;
  if(!GetWorld()->LineTraceSingleByChannel(Floor,Candidate+FVector(0,0,40),Candidate-FVector(0,0,180),ECC_Visibility,Query))continue;
  Candidate.Z=Floor.ImpactPoint.Z+Clearance;
  if(!MoonfallAINutrition::EscapeGround(float(Floor.ImpactNormal.Z),float(Candidate.Z-Start.Z),float(FVector::Dist2D(Candidate,DungeonHomePosition)),float(FVector::Dist2D(Start,Threat)),float(FVector::Dist2D(Candidate,Threat))))continue;
  FHitResult MoveHit;
  AddActorWorldOffset(Candidate-Start,true,&MoveHit);
  if(!GetActorLocation().Equals(Start,.001f)){SetActorRotation(FRotator(0,(GetActorLocation()-Start).Rotation().Yaw,0));break;}
 }
 return true;
}

void AMoonfallEnemy::ReleaseDragonPrey(){
 DragonPrey.Reset();bDragonHunting=false;DragonHuntEndsAt=-1.f;DragonHuntBiteAt=-1.f;
}
void AMoonfallEnemy::ReleaseDragonFood(){
 if(HasAuthority()){
  if(auto* Source=Cast<AMoonfallDragonFoodSource>(DragonFoodTarget.Get()))
   if(!Source->IsActorBeingDestroyed()&&Source->ActorHasTag(FName(TEXT("MoonfallCarrion")))&&Source->GetOwner()==this)Source->SetOwner(nullptr);
 }
 DragonFoodTarget.Reset();
}

void AMoonfallEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason) {
 if(HasAuthority()&&EndPlayReason==EEndPlayReason::Destroyed)
  if(AActor* Cache=DragonGeneratedFood.Get())if(IsValid(Cache)&&!Cache->IsActorBeingDestroyed())Cache->Destroy();
 DragonGeneratedFood.Reset();ReleaseDragonFood();ReleaseDragonPrey();PerceivedPredator.Reset();
 if(HasAuthority()&&EndPlayReason==EEndPlayReason::Destroyed)MoonfallAIFoodSource::Release(this,AIFoodPortion,bAIFoodGenerated);
 Super::EndPlay(EndPlayReason);
}

void AMoonfallEnemy::BeginPlay() {
 Super::BeginPlay();
 DungeonHomePosition = GetActorLocation();
 // Explicit authoring only. Never override legacy, divine, aquatic or dungeon boss identities.
 if (const auto* Dragon=MoonfallDragons::Profile(DragonProfileId)) {
  if (DivineBossId.IsNone() && DungeonBossFamily.IsNone()
      && !ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
      && !ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
      && !ActorHasTag(FName(TEXT("MoonfallDungeonBoss")))) {
   bBoss=true;
   bElite=false;
   Health=FMath::Max(400.f,Health);
   AttackDamage=FMath::Max(18.f,AttackDamage);
   EncounterLevelOverride=EncounterLevelOverride>0?EncounterLevelOverride:Dragon->SuggestedLevel;
   DragonTitle=FText::FromString(UTF8_TO_TCHAR(Dragon->Name));
   const auto Individual=MoonfallDragonPopulation::Get(DragonPopulationId);
   if(Individual.Id>=0&&Individual.Species==DragonProfileId)
    DragonTitle=FText::FromString(FString::Printf(TEXT("%s %s"),UTF8_TO_TCHAR(Dragon->Name),UTF8_TO_TCHAR(Individual.Title)));
   else DragonPopulationId=-1;
   BuildDragonPreviewArt();
  } else DragonProfileId=-1;
 } else DragonProfileId=-1;
 if (ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))) {
  // Fail closed if a preview actor is accidentally placed in the campaign.
  if (!GetWorld() || !GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()) {
   Destroy();
   return;
  }
  AquaticProfileId = MoonfallAquatic::SelectEncounter(AquaticProfileId, FMath::RandRange(0,99));
  const auto P = MoonfallAquatic::Profile(AquaticProfileId);
  Health = P.Health;
  AttackDamage = P.Damage;
  bBoss = false; // Aquatic phases use the isolated profile, not the land boss pipeline.
  bElite = false;
  // One instanced detail batch per creature, using the existing cue mesh.
  // Only preview actors receive this art. No additional collision or ticking.
  if (IsValid(Body) && IsValid(AttackTellMarker) && AttackTellMarker->GetStaticMesh()) {
   auto* Fins = NewObject<UInstancedStaticMeshComponent>(this,TEXT("AquaticFinArt"));
   if (IsValid(Fins)) {
    Fins->SetupAttachment(Body);
    Fins->SetStaticMesh(AttackTellMarker->GetStaticMesh());
    Fins->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fins->SetCollisionResponseToAllChannels(ECR_Ignore);
    Fins->SetGenerateOverlapEvents(false);
    Fins->SetCanEverAffectNavigation(false);
    Fins->SetCastShadow(false);
    Fins->SetCullDistances(3000,4500);
    AddInstanceComponent(Fins);
    Fins->RegisterComponent();
    for (const FTransform& Part : MoonfallAquaticArt::Fins(AquaticProfileId))
     Fins->AddInstance(Part);
   }
   // Use only a material parameter supported by the current body material.
   // Missing parameters fall back to the original mesh material.
   if (auto* Material = Body->CreateDynamicMaterialInstance(0)) {
    const FName ColorParameter(TEXT("Color"));
    FLinearColor ExistingColor;
    if (Material->GetVectorParameterValue(FMaterialParameterInfo(ColorParameter),ExistingColor)) {
     Material->SetVectorParameterValue(ColorParameter,MoonfallAquaticArt::Tint(AquaticProfileId));
     if (IsValid(Fins)) Fins->SetMaterial(0,Material);
    }
   }
  }
 }
 // Native regional bosses and elites receive one static engraved armor batch.
 // Ordinary native enemies receive two race ornaments in the same batch.
 // Never overlay authored Blueprint meshes, divine bosses, or practice sentries.
 const bool bRegionalArt = bBoss && DungeonBossRank>=1 && DungeonBossRank<=5
     && !DungeonBossFamily.IsNone() && ActorHasTag(FName(TEXT("MoonfallDungeonBoss")));
 const bool bEliteArt = bElite && !bBoss && !ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
 const bool bRaceArt = !bBoss && !bElite && !ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
     && RaceId>=0 && RaceId<MoonfallRaces::Count;
 if (GetClass()==AMoonfallEnemy::StaticClass() && DivineBossId.IsNone()
     && !ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
     && !ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
     && (bRegionalArt || bEliteArt || bRaceArt)
     && IsValid(Body) && Body->GetStaticMesh()
     && Body->GetStaticMesh()->GetPathName()==TEXT("/Engine/BasicShapes/Sphere.Sphere")
     && IsValid(AttackTellMarker) && AttackTellMarker->GetStaticMesh()) {
  UInstancedStaticMeshComponent* Crest=NewObject<UInstancedStaticMeshComponent>(this,TEXT("EnemyHeraldryArt"));
  if (IsValid(Crest)) {
   Crest->SetupAttachment(Body);
   Crest->SetStaticMesh(AttackTellMarker->GetStaticMesh());
   Crest->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Crest->SetCollisionResponseToAllChannels(ECR_Ignore);
   Crest->SetGenerateOverlapEvents(false);
   Crest->SetCastShadow(false);
   Crest->SetCanEverAffectNavigation(false);
   Crest->SetCullDistances(4500,6500);
   // Race-specific masks / pauldrons for primitive native enemies only.
   // Two small pieces per ordinary enemy, using stable existing race IDs.
   if (bRaceArt) {
    struct FRaceOrnament { float Width,Height,Roll; };
    static constexpr FRaceOrnament RaceOrnaments[MoonfallRaces::Count]={
     {.15f,.10f,0.f},   // Human: squared brow
     {.10f,.19f,28.f},  // High Elf: long tapered brow
     {.10f,.14f,48.f},  // Wood Elf: swept leaf shape
     {.21f,.09f,0.f},   // Dwarf: heavy metal plate
     {.12f,.08f,12.f},  // Halfling: rounded profile
     {.20f,.17f,35.f},  // Orc: angled tusk-like armor
     {.09f,.15f,55.f},  // Goblin: narrow angular profile
     {.13f,.22f,20.f},  // Troll: tall cheek guards
     {.17f,.21f,40.f},  // Entkin: bark-like ridges
     {.11f,.16f,60.f},  // Shadowborn: swept mask
     {.16f,.12f,30.f},  // Moonborn: lunar crest
     {.19f,.20f,45.f}   // Draconid: scaled brow
    };
    const auto& Shape=RaceOrnaments[RaceId];
    for (const float Side : {-1.f,1.f}) {
     Crest->AddInstance(FTransform(FRotator(0,0,Side*Shape.Roll),
       FVector(23.f,Side*25.f,30.f),FVector(.10f,Shape.Width,Shape.Height)));
    }
   } else {
   // Armor follows the scaled body without changing the collision root.
   for (const float Side : {-1.f,1.f}) {
    Crest->AddInstance(FTransform(FRotator(0,0,Side*24.f),
      FVector(0,Side*39.f,16.f),FVector(.34f,.23f,.14f)));
    Crest->AddInstance(FTransform(FRotator(0,0,Side*18.f),
      FVector(-9.f,Side*27.f,30.f),FVector(.23f,.12f,.24f)));
   }
   if (bRegionalArt) {
    // Rank-dependent crown silhouette, never a new attack tell or hitbox.
    const int32 Rank=FMath::Clamp(DungeonBossRank,1,5);
    for (int32 I=0;I<Rank;++I) {
     const float Y=(float(I)-float(Rank-1)*.5f)*10.f;
     Crest->AddInstance(FTransform(FRotator(0,45,0),
       FVector(-4.f,Y,45.f),FVector(.09f,.09f,.17f)));
    }
   }
   }
   AddInstanceComponent(Crest);
   Crest->RegisterComponent();
  }
 }
 // Scale only at spawn to avoid mid-fight HP spikes as the player levels.
 AMoonfallHeroPawn* Player = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
 CachedHero = Player;
 // Spread one-second possession refreshes across a crowd instead of making
 // every freshly spawned enemy query the player controller on the same frame.
 NextHeroCacheRefreshAt = GetWorld()->GetTimeSeconds() + 1.f
   + 0.05f * static_cast<float>(GetUniqueID() % 7u);
 // Practice sentries stay predictable for every character level, while
 // other enemies use the bounded encounter curve.
 const bool bSanctuaryPracticeAtSpawn = ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
 // Resolve native auto personalities once, after deferred spawn tags are set.
 // Authored Blueprint enemies retain neutral defaults unless explicitly tuned.
 const bool bPersonalityEligible=!bBoss&&!bElite&&!bSanctuaryPracticeAtSpawn
   &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
   &&!ActorHasTag(FName(TEXT("MoonfallEnemyRole_Ranged")))
   &&!ActorHasTag(FName(TEXT("MoonfallEnemyRole_Caster")));
 const int32 RequestedPersonality=TacticalPersonality==-1&&GetClass()!=AMoonfallEnemy::StaticClass()
   ?0:TacticalPersonality;
 TacticalPersonality=MoonfallPackTactics::SpawnPersonality(RequestedPersonality,
   bPersonalityEligible,ActorHasTag(FName(TEXT("DungeonScout"))),GetUniqueID());
 SpawnBalanceLevel = bSanctuaryPracticeAtSpawn ? 1
   : (EncounterLevelOverride > 0 ? FMath::Clamp(EncounterLevelOverride, 1, 100)
   : (IsValid(Player) ? FMath::Clamp(Player->Level, 1, 100) : 1));
 const float HPScale = MoonfallAttributes::EnemyHealthScaleBps(SpawnBalanceLevel,bElite||bBoss)*0.0001f;
 const float DamageScale = MoonfallAttributes::EnemyDamageScaleBps(SpawnBalanceLevel)*0.0001f;
 // Blueprint tuning must not overflow enemy vitality or damage at spawn.
 const float BaseHealth = FMath::IsFinite(Health) && Health > 0.f ? Health : 1.f;
 const float BaseDamage = FMath::IsFinite(AttackDamage) && AttackDamage > 0.f ? AttackDamage : 1.f;
 // Apply modest race identity to ordinary and elite foes only.
 // Preserve unique Z/Nyra and other authored boss tuning exactly.
 const float RaceHealth = (bBoss || bSanctuaryPracticeAtSpawn) ? 1.f : MoonfallRaces::HealthScale(RaceId);
 const float RaceDamage = (bBoss || bSanctuaryPracticeAtSpawn) ? 1.f : MoonfallRaces::DamageScale(RaceId);
 Health = FMath::Clamp(BaseHealth, 1.f, 100000.f) * HPScale * RaceHealth;
 AttackDamage = FMath::Clamp(BaseDamage, 1.f, 10000.f) * DamageScale * RaceDamage;
 MaxHealthAtSpawn = FMath::Max(1.f, Health);
 BossMaxHealth = bBoss ? MaxHealthAtSpawn : 0.f;
 // Bosses and elites require sustained pressure rather than a fixed three-parry break.
 const float PostureMultiplier = bBoss ? 1.8f : (bElite ? 1.25f : 1.f);
 MaxPosture = FMath::IsFinite(MaxPosture) && MaxPosture > 0.f
   ? FMath::Clamp(MaxPosture * PostureMultiplier, 1.f, 10000.f) : 100.f * PostureMultiplier;
 Posture = 0.f;
 BasePostureAtSpawn = MaxPosture;
}

FName AMoonfallEnemy::GetCommittedDivineAnimationMove() const {
 if(!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||DivineBossId.IsNone()||!bDivineSignatureActive||ActiveDivineMoveId.IsNone())return NAME_None;
 return ActiveDivineMoveId;
}
float AMoonfallEnemy::GetBossTransformationAlpha() const {
 if(!GetWorld()||!bBoss||BossPhase<2||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||!FMath::IsFinite(BossPhaseMessageUntil))return 0.f;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now>=BossPhaseMessageUntil)return 0.f;
 return static_cast<float>(FMath::Clamp(1.0-(BossPhaseMessageUntil-Now)/MoonfallBossPhase::TransitionSeconds,0.0,1.0));
}
float AMoonfallEnemy::GetAttackAnimationWarningAlpha() const {
 if(!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||!FMath::IsFinite(WindupEndsAt)||!FMath::IsFinite(CurrentWindup)||CurrentWindup<=0.f)return 0.f;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now>=WindupEndsAt)return 0.f;
 return static_cast<float>(FMath::Clamp(1.0-(WindupEndsAt-Now)/CurrentWindup,0.0,1.0));
}
void AMoonfallEnemy::CancelDivineSignature() {
 if (!bDivineSignatureActive) return;
 // Blueprint events are synchronous and may inspect this actor. Publish
 // inactive state first, then notify exactly once with the captured move.
 const FName InterruptedMove = ActiveDivineMoveId;
 bDivineSignatureActive = false;
 ActiveDivineMoveId = NAME_None;
 OnDivineAttackInterrupted(InterruptedMove);
}

void AMoonfallEnemy::ApplyPostureDamage(float Amount) {
 if (bResolvingPosture || !FMath::IsFinite(Health) || IsActorBeingDestroyed()) return;
 TGuardValue<bool> PostureGuard(bResolvingPosture, true);
 if (Health <= 0.f || !GetWorld() || !FMath::IsFinite(Amount) || Amount <= 0.f
     || !FMath::IsFinite(MaxPosture) || MaxPosture <= 0.f) return;
 const float Now = GetWorld()->GetTimeSeconds();
 // Reject invalid posture timers rather than accidentally breaking a boss for free.
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(PostureBrokenUntil)
     || !FMath::IsFinite(NextPostureBreakAllowedAt)) return;
 if (Now < PostureBrokenUntil || Now < NextPostureBreakAllowedAt) return;
 if (!FMath::IsFinite(Posture)) Posture = 0.f;
 Posture = FMath::Clamp(Posture + Amount, 0.f, MaxPosture);
 PostureRecoveryStartsAt = Now + (FMath::IsFinite(PosturePressureRecoveryDelaySeconds)
   ? FMath::Clamp(PosturePressureRecoveryDelaySeconds, 0.f, 5.f) : 3.f);
 OnPostureChanged(Posture, MaxPosture);
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if (!FMath::IsFinite(Posture) || !FMath::IsFinite(MaxPosture) || MaxPosture <= 0.f) return;
 if (Posture < MaxPosture) return;
 // Break interrupts current attacks and exposes the enemy for a finite window.
 Posture = 0.f;
 const float VulnerabilitySeconds = bBoss ? 1.5f : (bElite ? 2.f : 2.5f);
 PostureBrokenUntil = Now + VulnerabilitySeconds;
 CancelDivineSignature();
 bPostureFinisherAvailable = true;
 PostureBreakCount = FMath::Min(PostureBreakCount + 1, 100000);
 if (bBoss && FMath::IsFinite(BasePostureAtSpawn) && BasePostureAtSpawn > 0.f) {
  const float Growth = FMath::IsFinite(BossPostureGrowthPerBreak)
    ? FMath::Clamp(BossPostureGrowthPerBreak, 0.f, 0.5f) : 0.f;
  const float Cap = FMath::IsFinite(BossPostureGrowthCap)
    ? FMath::Clamp(BossPostureGrowthCap, 1.f, 3.f) : 1.f;
  MaxPosture = FMath::Min(10000.f, BasePostureAtSpawn
    * FMath::Min(Cap, 1.f + Growth * FMath::Min(PostureBreakCount, 100)));
 }
 // Bosses cannot be immediately chained into another posture break after recovery.
 if (bBoss && FMath::IsFinite(BossPostureBreakRecoverySeconds))
  NextPostureBreakAllowedAt = PostureBrokenUntil
    + FMath::Clamp(BossPostureBreakRecoverySeconds, 0.f, 6.f);
 if (!FMath::IsFinite(HitReactionEndsAt)) HitReactionEndsAt = Now;
 if (!FMath::IsFinite(NextAttackAt)) NextAttackAt = Now;
 HitReactionEndsAt = FMath::Max(HitReactionEndsAt, PostureBrokenUntil);
 bCompanionAttackCommitted = false;
 LockedCompanionTarget.Reset();
 CommittedSwordAngle = -1;
 LockedAttackDirection = FVector::ZeroVector;
 WindupEndsAt = -1.f;
 BossWarningEndTime = -1.f;
 // A posture break cancels the warning instantly, without waiting for Tick.
 if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
  AttackTellMarker->SetVisibility(false);
 bComboSecondHitPending = false;
 bComboSecondHitActive = false;
 NextAttackAt = FMath::Max(NextAttackAt, PostureBrokenUntil + 0.35f);
 const auto DragonOpening=MoonfallDragonTactics::PostureLanding(DragonProfileId,DragonPopulationId);
 if(DragonOpening.GroundHold>0.f){
  const bool bWasAirborne=DragonFlightMode!=static_cast<int32>(MoonfallDragons::EFlightMode::Grounded);
  CancelDragonAttack();
  if(bWasAirborne){
   // Cancel active damage immediately, then descend using normal swept flight.
   bDragonForcedLanding=true;
   DragonFlightMode=static_cast<int32>(MoonfallDragons::EFlightMode::Landing);
   DragonLandingGoal=DungeonHomePosition;
   DragonLandingCandidate=0;DragonLandingRetryAt=-1.f;
   DragonModeUntil=Now+3.f;
   DragonBehavior=FText::FromString(UTF8_TO_TCHAR(MoonfallDragons::ModeName(MoonfallDragons::EFlightMode::Landing)));
  }else{
   DragonGroundHoldUntil=FMath::Max(DragonGroundHoldUntil,PostureBrokenUntil+DragonOpening.GroundHold);
  }
 }
 bHasCachedNavigationWaypoint = false;
 CachedWaypoint = FVector::ZeroVector;
 OnPostureChanged(Posture, MaxPosture);
 OnPostureBroken(VulnerabilitySeconds);
}

void AMoonfallEnemy::RegisterComboMilestone(int32 Stage) {
 if (Stage != 4 && Stage != 8 && Stage != 12) return;
 if (!GetWorld() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(PostureBrokenUntil)) return;
 // Ordinary enemies flinch briefly. Bosses keep their existing attack
 // and posture-break rules instead of being repeatedly stun-locked.
 if (!bBoss && Now >= PostureBrokenUntil) {
  // Higher chain milestones are more readable, but never prolong an
  // ordinary hit reaction past a quarter-second from the current hit.
  const float FlinchSeconds = Stage == 12 ? 0.24f : (Stage == 8 ? 0.18f : 0.12f);
  const float PreviousReactionEnd = FMath::IsFinite(HitReactionEndsAt) ? HitReactionEndsAt : Now;
  HitReactionEndsAt = FMath::Max(PreviousReactionEnd, Now + FlinchSeconds);
 }
 OnComboMilestone(Stage);
}

void AMoonfallEnemy::RememberCompanionAttacker(AMoonfallWorldNPC* Scout,float Now){
 if(!HasAuthority()||!IsValid(Scout)||Scout->GetWorld()!=GetWorld()||bBoss||bElite||Health<=0.f
    ||ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))||!FMath::IsFinite(Now))return;
 RecentCompanionAttacker=Scout;RecentCompanionAttackerAt=Now;
}
bool AMoonfallEnemy::HasRecentCompanionAggression(const AMoonfallWorldNPC* Scout,float Now) const{
 return IsValid(Scout)&&RecentCompanionAttacker.Get()==Scout&&FMath::IsFinite(Now)
    &&Now>=RecentCompanionAttackerAt&&Now-RecentCompanionAttackerAt<=8.f;
}
bool AMoonfallEnemy::TryCompanionSupportStrike(float Amount){
 // The shared TakeSpellDamage path owns the guard. Acquiring it here
 // would suppress the companion's own legitimate melee damage.
 if (bResolvingDamage) return false;
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||bBoss||bElite
     ||!FMath::IsFinite(Amount)||Amount<=0.f||Amount>10.f
     ||!FMath::IsFinite(Health)||Health<=Amount||bPostureFinisherAvailable)return false;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(PostureBrokenUntil)||Now<PostureBrokenUntil)return false;
 const float Before=Health;
 TakeMeleeDamage(Amount);
 return Health<Before;
}
void AMoonfallEnemy::NotifySwordHitReaction(int32 Angle,float AppliedDamage,bool bSecondary,bool bFinisher,bool bReduceMotion) {
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!MoonfallOmniattack::ValidAngle(Angle)
     ||!FMath::IsFinite(AppliedDamage)||AppliedDamage<=0.f||!FMath::IsFinite(Health)||Health<=0.f)return;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now))return;
 if(FMath::IsFinite(NextSwordReactionAt)&&Now<NextSwordReactionAt)return;
 // Throttle directional reactions separately from ordinary hit feedback.
 NextSwordReactionAt=Now+0.55f;
 if(!bBoss&&!bElite&&FMath::IsFinite(PostureBrokenUntil)&&Now>=PostureBrokenUntil){
  const float Duration=MoonfallOmniattack::ReactionDuration(Angle,bSecondary,bFinisher);
  HitReactionEndsAt=FMath::Max(FMath::IsFinite(HitReactionEndsAt)?HitReactionEndsAt:Now,Now+Duration);
 }
 if(bReduceMotion||GetNetMode()==NM_DedicatedServer)return;
 // Boss/elite animations and posture-break montages remain authoritative.
 if(!bBoss&&!bElite&&Now>=PostureBrokenUntil&&IsValid(CharacterRig)){
  const FName Cue(UTF8_TO_TCHAR(MoonfallOmniattack::ReactionCue(Angle)));
  if(CharacterRig->HasPresentationCue(Cue))CharacterRig->PlayPresentationCue(Cue);
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 OnDirectionalSwordReaction(Angle,AppliedDamage,bSecondary,bFinisher);
}

void AMoonfallEnemy::TakeMeleeDamage(float Amount) {
 // Melee resolves health and loot through the shared path, but its attack
 // profile already applies directional posture pressure after confirmed damage.
 if(bResolvingDamage)return;
 TGuardValue<bool> MeleeGuard(bMeleeDamageHit,true);
 TakeSpellDamage(Amount);
}

void AMoonfallEnemy::TakeArcaneDispelDamage(float Amount) {
 if(bResolvingDamage)return;
 TGuardValue<bool> DispelGuard(bArcaneDispelHit,true);
 TakeSpellDamage(Amount);
}

void AMoonfallEnemy::TakeSpellDamage(float Amount) {
  if (bResolvingDamage) return;
  TGuardValue<bool> DamageGuard(bResolvingDamage, true);
  // Ignore invalid/no-op hits so they cannot trigger phase changes, feedback, or loot.
  if (!FMath::IsFinite(Amount) || Amount <= 0.f || Health <= 0.f) return;
  if (!FMath::IsFinite(Health) || !GetWorld() || IsActorBeingDestroyed()) return;
  if (!FMath::IsFinite(GetWorld()->GetTimeSeconds())) return;
  if (!FMath::IsFinite(MaxHealthAtSpawn)) MaxHealthAtSpawn = FMath::Max(1.f, Health);
  if (MaxHealthAtSpawn <= 0.f) MaxHealthAtSpawn = FMath::Max(1.f, Health);
  if (bBoss) BossMaxHealth = MaxHealthAtSpawn;
  if (Health <= 0.f) return;
  // Elites briefly brace against repeated hits, but the first strike retains
  // full impact and every hit still interrupts their attack windup.
  const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
  const bool bPostureExposed = !bPeriodicDamageHit && Now < PostureBrokenUntil;
  const float ExposureMultiplier = FMath::IsFinite(BrokenPostureDamageMultiplier)
    ? FMath::Clamp(BrokenPostureDamageMultiplier, 1.f, 3.f) : 1.f;
  const bool bShatterFinisher = bPostureExposed && bPostureFinisherAvailable;
  const float FinisherMultiplier = bShatterFinisher && FMath::IsFinite(PostureFinisherDamageMultiplier)
    ? FMath::Clamp(PostureFinisherDamageMultiplier, 1.f, 4.f) : 1.f;
  // A earned shatter finisher bypasses elite repeat-hit bracing, but normal
  // spells still respect it. Avoids undercutting the one-shot payoff.
  const float BracedDamage = bElite && Now < HitReactionEndsAt && !bShatterFinisher
    ? Amount * 0.75f : Amount;
  const float EffectiveDamage = BracedDamage
    * (bShatterFinisher ? FinisherMultiplier : (bPostureExposed ? ExposureMultiplier : 1.f));
  // Extreme finite Blueprint values can overflow once affixes and shatter multiply.
  // Do not consume the once-only shatter opening for invalid damage.
  if (!FMath::IsFinite(EffectiveDamage) || EffectiveDamage <= 0.f) return;
  const float HealthBeforeHit = Health;
  const bool bDispelWard=!bPeriodicDamageHit&&bArcaneDispelHit&&MoonfallPackTactics::CanDispelWard(2,Now,SupportWardUntil,!bBoss&&!bElite);
  const float WardAdjustedDamage=MoonfallPackTactics::WardDamage(EffectiveDamage,Now,SupportWardUntil,
      !bPeriodicDamageHit&&!bBoss&&!bElite&&!bPostureExposed&&!bDispelWard);
  Health = FMath::Max(0.0f, Health - FMath::Max(0.0f, WardAdjustedDamage));
  // Consume only on an actual health-changing hit; posture breaks bypass the ward.
  if(Health<HealthBeforeHit&&(bDispelWard||WardAdjustedDamage<EffectiveDamage))SupportWardUntil=-1.f;
  const float ActualDamage = HealthBeforeHit - Health;
  // Sub-precision hits must not consume a finisher or trigger hit reactions.
  if (ActualDamage <= 0.f) return;
  if(!bPeriodicDamageHit)UMoonfallSfxSubsystem::Emit(this,bMeleeDamageHit?FName(TEXT("MeleeHit")):FName(TEXT("SpellHit")),GetActorLocation());
  if(Health<=0.f&&!MoonfallDragons::Profile(DragonProfileId)&&!MoonfallLegacyDragons::UsesRecurringCombat(DragonProfileIndex,
      bBoss&&!DungeonBossFamily.IsNone()&&Tags.Contains(FName(TEXT("MoonfallDungeonBoss"))),!DivineBossId.IsNone()))
   UMoonfallSfxSubsystem::Emit(this,FName(TEXT("EnemyDefeat")),GetActorLocation());
  if(!bPredationDamage)LastNonPredationHitAt=Now;
  if (bShatterFinisher) bPostureFinisherAvailable = false;
  if (!bPeriodicDamageHit) {
  // Regional dragons react to direct damage without inventing a sighting.
  if(HasAuthority()&&Health>0.f&&GetWorld()){
   const float Alert=MoonfallDragonTactics::DamageAlertSeconds(DragonProfileId,DragonPopulationId);
   if(Alert>0.f&&FMath::IsFinite(Now)){
    DragonDamageAlertUntil=MoonfallDragonTactics::ExtendRecovery(DragonDamageAlertUntil,Now,Alert);
    if(PrimaryActorTick.TickInterval>.1f)SetActorTickInterval(.1f);
   }
  }
  // A struck ordinary enemy investigates its attacker briefly. This does not
  // reveal the hero forever or share omniscient positions with other enemies.
  if (!bBoss && ActualDamage > 0.f && GetWorld() && !bPredationDamage) {
   const AMoonfallHeroPawn* Attacker = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
   if (IsValid(Attacker) && Attacker->Health > 0.f
       && !Attacker->GetActorLocation().ContainsNaN()
       && FVector::DistSquared2D(GetActorLocation(), Attacker->GetActorLocation()) < FMath::Square(1800.f)) {
    LastSawHeroAt = Now;
    LastKnownHeroPosition = Attacker->GetActorLocation();
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
    NextPathRefreshAt = 0.f;
    // A distant mob may be ticking only once a second. A nearby hit should
    // wake its AI for responsive combat without an extra pathfinding scan.
    if (PrimaryActorTick.TickInterval > 0.1f)
     SetActorTickInterval(0.1f);
   }
  }
  // Wounded elites get a brief breathing-space maneuver, not an escape loop.
  // Bosses, dead enemies and enemies with broken posture never enter retreat.
  if (bElite && !bBoss && ActualDamage > 0.f && Health > 0.f
      && MaxHealthAtSpawn > 0.f && Health / MaxHealthAtSpawn <= 0.3f
      && FMath::IsFinite(Now) && Now >= NextTacticalRetreatAt
      && Now >= PostureBrokenUntil) {
   TacticalRetreatUntil = Now + 2.f;
   TacticalReengageUntil = TacticalRetreatUntil + 1.5f;
   NextTacticalRetreatAt = Now + 8.f;
   bRetreatFlankLeft = !bRetreatFlankLeft;
   NextAttackAt = FMath::Max(NextAttackAt, TacticalRetreatUntil + 0.25f);
   WindupEndsAt = -1.f;
   // Wounded elite retreats cancel the pending warning immediately.
   if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
    AttackTellMarker->SetVisibility(false);
   bComboSecondHitPending = false;
   bComboSecondHitActive = false;
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
  }
  if (bShatterFinisher && ActualDamage > 0.f)
    OnShatterFinisher(ActualDamage);
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
  // Offensive pressure builds posture, but an already broken enemy cannot
  // immediately be rebroken by damage dealt during its vulnerability window.
  if (!bMeleeDamageHit && ActualDamage > 0.f && Health > 0.f && FMath::IsFinite(SpellPostureScale)
      && SpellPostureScale > 0.f && !bPostureExposed)
    ApplyPostureDamage(ActualDamage * FMath::Clamp(SpellPostureScale, 0.f, 2.f));
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
  if (bBoss && Health > 0.f) {
   const bool bLegacyDragon=MoonfallLegacyDragons::UsesRecurringCombat(DragonProfileIndex,
     Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))&&!DungeonBossFamily.IsNone(),!DivineBossId.IsNone());
   const int32 NewPhase = DragonProfileId>=0 ? 1 : (bLegacyDragon?BossPhase:MoonfallBossPhase::Resolve(BossPhase,Health,MaxHealthAtSpawn));
   if (NewPhase > BossPhase) {
    BossPhase = NewPhase;
    WindupEndsAt = -1.f;
    BossWarningEndTime = -1.f;
    bCompanionAttackCommitted=false;
    LockedCompanionTarget.Reset();
    LockedAttackDirection=FVector::ZeroVector;
    CommittedSwordAngle=-1;
    bComboSecondHitPending=false;
    bComboSecondHitActive=false;
    if(IsValid(AttackTellMarker)&&AttackTellMarker->IsVisible())AttackTellMarker->SetVisibility(false);
    // Publish the cancelled attack and recovery before any Blueprint event.
    NextAttackAt = MoonfallBossPhase::RecoveryDeadline(Now,NextAttackAt,PostureBrokenUntil);
    BossPhaseMessageUntil = Now + MoonfallBossPhase::TransitionSeconds;
    if(IsValid(CharacterRig)&&CharacterRig->bRigAvailable)CharacterRig->SetAnimationState(EMoonfallAnimationState::Transform,Now);
    CancelDivineSignature();
    if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
    // A divine boss opens each escalated phase with its own signature
    // after the existing 1.5-second breathing window. The scheduler
    // tests the pre-increment attack sequence when deciding ranged casts.
    // Generic bosses keep their normal fresh-cycle opening.
    const bool bDivinePhase = DivineBossId == FName(TEXT("z_void_reaper"))
      || DivineBossId == FName(TEXT("nyra_eclipse_queen"));
    const int32 NewDivineInterval = MoonfallBossPhase::SignatureInterval(BossPhase);
    AttackSequence = bDivinePhase ? NewDivineInterval - 1 : 0;
    BossSpecialMove = 0;
    bDivineSignatureActive = false;
    bDivineAlternateGeometry = false;
    DivineSignatureCastCount = 0;
    bComboSecondHitPending = false;
    bComboSecondHitActive = false;
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
    UMoonfallSfxSubsystem::Emit(this,FName(TEXT("BossPhase")),GetActorLocation());
    OnBossPhaseChanged(BossPhase);
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
    if (bDivinePhase && Health>0.f) OnDivinePhaseEntered(DivineBossId, BossPhase, MoonfallBossPhase::TransitionSeconds);
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
   }
  }
  }
  if (!bPeriodicDamageHit) OnHitFeedback(ActualDamage, Health);
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
  // Hit feedback is now tracked by the HUD rather than persistent debug strings.
  LastHitAmount = ActualDamage;
  bLastHitWasShatter = bShatterFinisher && ActualDamage > 0.f;
  LastHitTime = GetWorld() ? GetWorld()->GetTimeSeconds() : -10.f;
  if (ActualDamage > 0.f && FMath::IsFinite(ActualDamage) && GetWorld()) {
   FRecentDamageHit& Entry = DamageHistory[NextDamageHistorySlot];
   Entry.Amount = ActualDamage;
   Entry.Time = LastHitTime;
   Entry.bShatter = bLastHitWasShatter;
   Entry.bKillingBlow = Health <= 0.f;
   NextDamageHistorySlot = (NextDamageHistorySlot + 1) % DamageHistorySize;
  }
  if (!bPeriodicDamageHit) {
  // Bosses absorb ordinary hits without repeated attack interruptions; phase changes still recover safely.
  // Normal enemies retain brief hit reactions to reward offensive pressure.
  if (!bBoss) HitReactionEndsAt = FMath::Max(HitReactionEndsAt, LastHitTime + 0.22f);
  // Immediate ordinary-enemy flinch: cancel live windups before the next
  // throttled AI tick. Bosses retain their normal phase/posture safeguards.
  if (!bBoss && ActualDamage > 0.f && Health > 0.f
      && FMath::IsFinite(Now) && WindupEndsAt > Now) {
   WindupEndsAt = -1.f;
   BossWarningEndTime = -1.f;
   bComboSecondHitPending = false;
   bComboSecondHitActive = false;
   LockedAttackDirection = FVector::ZeroVector;
   NextAttackAt = FMath::Max(
       FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
   if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
    AttackTellMarker->SetVisibility(false);
  }
  }
  if (Health <= 0.0f) {
   if(MoonfallDragons::Profile(DragonProfileId)||MoonfallLegacyDragons::UsesRecurringCombat(DragonProfileIndex,
      bBoss&&!DungeonBossFamily.IsNone()&&Tags.Contains(FName(TEXT("MoonfallDungeonBoss"))),!DivineBossId.IsNone()))
    MoonfallDragonAudio::Emit(this,FName(TEXT("DragonDefeat")),DragonProfileId,DragonPopulationId);
   ElementPeriodic={};
   ElementPeriodicSource.Reset();
   // Defeat cancels pending divine warnings before notifying VFX and death
   // animations. Never leave a danger marker active on a defeated god.
   CancelDivineSignature();
   CancelDragonAttack();
   WindupEndsAt = -1.f;
   BossWarningEndTime = -1.f;
   bComboSecondHitPending = false;
   bComboSecondHitActive = false;
   // Tick is disabled for queued corpses: hide the canceled warning NOW.
   if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
    AttackTellMarker->SetVisibility(false);
   // Disable combat immediately but retain the mesh for real native defeat
   // choreography. Tick handles only death visuals after Health reaches zero.
   SetActorEnableCollision(false);
   // Food is a separate ambient resource, never the corpse, loot or quest reward.
   // Create once at the authoritative defeat, not on streaming retirement.
   if(HasAuthority()&&!bCarrionCreated&&IsEdibleWildlife()){
    bCarrionCreated=true;
    const FVector OriginOfCarrion=GetActorLocation();
    FCollisionQueryParams CarrionQuery(SCENE_QUERY_STAT(MoonfallCarrion),false,this);
    FHitResult CarrionFloor;
    if(!OriginOfCarrion.ContainsNaN()&&GetWorld()->LineTraceSingleByChannel(CarrionFloor,OriginOfCarrion+FVector(0,0,60),OriginOfCarrion-FVector(0,0,180),ECC_Visibility,CarrionQuery)&&CarrionFloor.ImpactNormal.Z>=.7f){
     const FVector CarrionPosition=CarrionFloor.ImpactPoint+FVector(0,0,20.f);
     if(!GetWorld()->OverlapBlockingTestByChannel(CarrionPosition,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(20.f),CarrionQuery)){
      FActorSpawnParameters CarrionParams;CarrionParams.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
      if(auto* Carrion=GetWorld()->SpawnActor<AMoonfallDragonFoodSource>(CarrionPosition,FRotator::ZeroRotator,CarrionParams)){
       Carrion->ConfigureCarrion();Carrion->SetLifeSpan(120.f);
      }
     }
    }
   }
   MoonfallAIFoodSource::Release(this,AIFoodPortion,bAIFoodGenerated);
   ReleaseDragonFood();bAIFeeding=false;bAIUsingFoodSource=false;bDragonFeeding=false;bAIDrinking=false;
   // Wait for the hero's actual animation slot before playing the death
   // reaction; weak queue refs and a finite lifespan prevent stranded corpses.
   DefeatAnimationStartedAt = -100.f;
   DefeatAnimationOrigin = GetActorLocation();
   bDefeatAnimationShatter = bLastHitWasShatter;
   DefeatAnimationStyle = 1;
   // Queued corpses have no animation to update yet. A zero-interval tick
   // would otherwise run every frame for up to 9.5 seconds per corpse.
   // Lifespan timers and finisher callbacks work without actor Tick.
   SetActorTickEnabled(false);
   // Set the fallback BEFORE registering: an immediately played finisher
   // shortens it to 1.25 seconds and must not be overridden afterward.
   SetLifeSpan(9.5f);
   ReleaseDragonPrey();
   if(bPredationDamage){SetLifeSpan(1.25f);OnEnemyDefeated(false);return;}
   // This is the actual killing blow, not room entry or a corpse expiration.
   // Only enemies tagged by our own dungeon layout may affect its boss ledger.
   if (bBoss && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))) {
    if (AMoonfallHeroPawn* LivingHero = Cast<AMoonfallHeroPawn>(
        UGameplayStatics::GetPlayerPawn(this, 0))) {
     LivingHero->MarkDungeonBossDefeated(this);
    }
   }
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
   if(HasAuthority()&&ActorHasTag(FName(TEXT("MoonfallCampaignDragon"))))
    if(auto* Arena=Cast<AMoonfallArena>(GetOwner()))Arena->RecordCampaignDragonDefeat(this);
   if(ActorHasTag(FName(TEXT("MoonfallPopulationDragon")))) {
    if(HasAuthority()){
     if(auto* Continent=Cast<AMoonfallNorthContinentActor>(GetOwner()))Continent->RecordPopulationDragonDefeat(this);
     else if(auto* Roost=Cast<AMoonfallIslandDragonRoost>(GetOwner()))Roost->RecordDragonDefeat(this);
    }
    SetLifeSpan(1.25f);
    OnEnemyDefeated(bLastHitWasShatter);
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
    return;
   }
   // Preview dragons grant exactly one hunt receipt and no campaign loot.
   if (ActorHasTag(FName(TEXT("MoonfallDragonLairPreview")))) {
    if (HasAuthority()) {
     if (auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()) {
      Preview->DiscoverDragon(DragonProfileId);
      Preview->DefeatDragon(DragonProfileId);
     }
    }
    SetLifeSpan(1.25f);
    OnEnemyDefeated(bLastHitWasShatter);
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
    return;
   }
   OnEnemyDefeated(bLastHitWasShatter);
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
    // No campaign rewards or finisher movement from preview creatures.
    if (ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))) {
     SetLifeSpan(1.25f);
     return;
    }
   if (AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0))) {
    if (!IsValid(Hero) || Hero->IsActorBeingDestroyed()) return;
    DefeatAnimationStyle = FMath::Max(1, Hero->RegisterFinisherKill(bLastHitWasShatter, bBoss, GetActorLocation(), this));
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()
        || !IsValid(Hero) || Hero->IsActorBeingDestroyed()) return;
    const bool bSanctuaryPracticeReward = ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
    if (bSanctuaryPracticeReward) {
     // Practice grants a small one-time-kill reward per actor, not a full
     // regular-monster equipment drop on every level reload.
     Hero->AwardExperience(5);
    } else {
     Hero->AwardExperience(MoonfallQuestXP::EnemyReward(SpawnBalanceLevel,bElite,bBoss));
     if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()
         || !IsValid(Hero) || Hero->IsActorBeingDestroyed()) return;
     Hero->AwardEnemyCoins(SpawnBalanceLevel,bElite,bBoss);
     Hero->SpawnGroundEquipmentDrop(bElite, bBoss, GetActorLocation());
    }
   }
   // Visible until the queued finisher plays or the finite fallback expires.
  }
}

void AMoonfallEnemy::BeginFinisherDefeat(int32 Style)
{
 if (Health > 0.f || !GetWorld() || DefeatAnimationStartedAt >= 0.f) return;
 DefeatAnimationStyle = FMath::Clamp(Style, 1, 5);
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now)) return;
 DefeatAnimationOrigin = GetActorLocation();
 DefeatAnimationStartedAt = Now;
 // Only active defeat choreography needs every-frame mesh updates.
 SetActorTickInterval(0.f);
 SetActorTickEnabled(true);
 // Keep the defeated actor only as long as its choreography needs.
 SetLifeSpan(1.25f);
}

void AMoonfallEnemy::TickDefeatAnimation(float DeltaSeconds)
{
 if (!Body || !GetWorld() || !FMath::IsFinite(DefeatAnimationStartedAt)
     || DefeatAnimationStartedAt < 0.f) return;
 const float WorldTime = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(WorldTime)) return;
 const float Age = WorldTime - DefeatAnimationStartedAt;
 if (!FMath::IsFinite(Age)) return;
 const float T = FMath::Clamp(Age / 1.15f, 0.f, 1.f);
 const float Ease = T * T * (3.f - 2.f * T);
 const float Direction = DefeatAnimationStyle % 2 == 0 ? -1.f : 1.f;
 const float Spin = DefeatAnimationStyle == 4 ? 900.f : (DefeatAnimationStyle == 3 ? 540.f : 200.f);
 const float Launch = DefeatAnimationStyle == 2 ? 210.f * FMath::Sin(T * PI)
   : DefeatAnimationStyle == 5 ? 100.f * FMath::Sin(T * PI)
   : 85.f * FMath::Sin(T * PI);
 const float Backward = (bDefeatAnimationShatter ? 160.f : 95.f) * Ease;
 const FVector Offset = -GetActorForwardVector().GetSafeNormal2D() * Backward
   + FVector::UpVector * Launch;
 SetActorLocation(DefeatAnimationOrigin + Offset, false);
 Body->SetRelativeRotation(FRotator(Direction * Spin * Ease, 0.f,
   DefeatAnimationStyle == 3 ? Direction * 180.f * Ease : 0.f));
 const float Shrink = FMath::Clamp(1.f - 0.94f * FMath::Pow(T, 2.f), 0.06f, 1.f);
 Body->SetRelativeScale3D(FVector(0.85f, 0.85f, 1.4f) * Shrink);
 // Actor is removed by the 1.25-second lifespan, with collisions already off.
}

bool AMoonfallEnemy::HasLiveEncounterParent() const {
 if(!ActorHasTag(FName(TEXT("MoonfallBossMinion"))))return true;
 const AMoonfallEnemy* Parent=EncounterBoss.Get();
 return !bBoss&&IsValid(Parent)&&!Parent->IsActorBeingDestroyed()&&Parent->bBoss
     &&Parent->GetWorld()==GetWorld()&&IsValid(GetOwner())&&Parent->GetOwner()==GetOwner()
     &&DungeonChamberIndex>=0&&Parent->DungeonChamberIndex==DungeonChamberIndex
     &&FMath::IsFinite(Parent->Health)&&Parent->Health>0.f;
}
void AMoonfallEnemy::Tick(float DeltaSeconds) {
 Super::Tick(DeltaSeconds);
 if (!GetWorld()) return;
 if(HasAuthority()&&!HasLiveEncounterParent()){Destroy();return;}
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed()) {
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible()) AttackTellMarker->SetVisibility(false);
  return;
 }
 if (Health <= 0.f) {
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  if(IsValid(CharacterRig)&&CharacterRig->bRigAvailable)CharacterRig->SetAnimationState(EMoonfallAnimationState::Defeated,GetWorld()->GetTimeSeconds());
  TickDefeatAnimation(DeltaSeconds);
  return;
 }
 const float Now = GetWorld()->GetTimeSeconds();
 // Finite, capped simulation time prevents a hung frame from teleporting enemies.
 if (!FMath::IsFinite(Now)) return;
 const float SafeAIDelta = FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.1f) : 0.f;
 // The hostile world stays live while any player menu is open: talents,
 // inventory, spellbook, atlas, options and NPC dialogue are NOT safe zones.
 // Only a missing, unpossessed or defeated hero cancels pending enemy attacks.
 // The hit HUD warns during menus, and lethal damage closes the talent web.
 AMoonfallHeroPawn* Hero = CachedHero.Get();
 const TWeakObjectPtr<AMoonfallHeroPawn> PreviousHero = CachedHero;
 // An unpossessed old pawn may remain valid after respawn or hero switching.
 // Never allow it to receive another cached-target attack.
 if (!IsValid(Hero) || !Hero->IsPlayerControlled()) {
  // Reacquire immediately when the previous hero is destroyed or unpossessed.
  Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
  CachedHero = Hero;
  NextHeroCacheRefreshAt = Now + 1.f
    + 0.05f * static_cast<float>(GetUniqueID() % 7u);
 } else if (!FMath::IsFinite(NextHeroCacheRefreshAt) || Now >= NextHeroCacheRefreshAt) {
  // The previous pawn may still exist after possession changes. Refresh at
  // most once per second instead of targeting a stale but valid hero forever.
  Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
  CachedHero = Hero;
  NextHeroCacheRefreshAt = Now + 1.f
    + 0.05f * static_cast<float>(GetUniqueID() % 7u);
 }
 const bool bTargetChanged = PreviousHero.Get() != Hero || PreviousHero.IsStale();
 if (!IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->IsActorBeingDestroyed() || bTargetChanged
     || Hero->GetActorLocation().ContainsNaN() || GetActorLocation().ContainsNaN()) {
  ElementPeriodic={};
  ElementPeriodicSource.Reset();
  LearnedDefense = {};
  AdaptiveSweepReadyUntil = -1.f;
  NextAdaptiveSweepAllowedAt = 0.f;
  CancelDivineSignature();
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  WindupEndsAt = -1.f;
  bCompanionAttackCommitted=false;LockedCompanionTarget.Reset();
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  CancelDragonAttack();
  DragonLastSeenAt=-1.f;DragonMotionSampleAt=-1.f;DragonObservedVelocity=FVector::ZeroVector;
  DragonAttackOutcomes=0u;DragonDamageAlertUntil=-1.f;DragonSearchArrivedAt=-1.f;
  bDragonIdleFlight=false;DragonIdleFlightUntil=-1.f;DragonIdleFlightReadyAt=-1.f;DragonGroundBlockedSince=-1.f;DragonFlightBlockedSince=-1.f;
  bDragonFeeding=false;ReleaseDragonFood();ReleaseDragonPrey();DragonMealEndsAt=-1.f;
  bFleeingPredator=false;PerceivedPredator.Reset();
  MoonfallAINutrition::Interrupt(AINutrition);bAIFeeding=false;bAIUsingFoodSource=false;
  if(HasAuthority())MoonfallAIFoodSource::Release(this,AIFoodPortion,bAIFoodGenerated);
  MoonfallAINutrition::Interrupt(AIHydration);bAIDrinking=false;bAIWaterRoute=false;bAIUsingWaterSource=false;AIWaterVolume.Reset();
  LockedAttackDirection = FVector::ZeroVector;
  CommittedSwordAngle = -1;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
  return;
 }
 // Periodic effects may kill through the shared defeat pipeline, but do
 // not stagger, consume wards or build posture and on-hit resources.
 if(HasAuthority()&&(ElementPeriodic.Burn.Remaining>0||ElementPeriodic.Poison.Remaining>0||ElementPeriodic.Frost.Remaining>0)){
  if(bBoss||bElite||ElementPeriodicSource.Get()!=Hero
      ||ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
      ||ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))){
   ElementPeriodic={};
   ElementPeriodicSource.Reset();
  }else if(!bResolvingDamage){
   const float Burn=MoonfallSpellBook::ConsumePeriodic(ElementPeriodic.Burn,Now);
   const float Poison=MoonfallSpellBook::ConsumePeriodic(ElementPeriodic.Poison,Now);
   const float Frost=MoonfallSpellBook::ConsumePeriodic(ElementPeriodic.Frost,Now);
   const float Chip=MoonfallSpellBook::PeriodicDamage(Health,Burn+Poison+Frost);
   if(ElementPeriodic.Burn.Remaining==0&&ElementPeriodic.Poison.Remaining==0&&ElementPeriodic.Frost.Remaining==0)
    ElementPeriodicSource.Reset();
   if(Chip>0.f){
    const int VictorySchool=MoonfallSpellBook::PeriodicVictorySchool(Burn,Frost,Poison);
    TGuardValue<bool> PeriodicGuard(bPeriodicDamageHit,true);
    TakeSpellDamage(Chip);
    if(IsValid(this)&&FMath::IsFinite(Health)&&Health<=0.f&&VictorySchool>=0
        &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed())
     Hero->AwardElementVictory(VictorySchool,MoonfallSkillMastery::Challenge::Standard);
    // Defeat or synchronous presentation callbacks may destroy either actor.
    // Never resume movement or attack scheduling after a lethal tick.
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f
        ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
   }
  }
 }
 // Repair invalid recovery clocks before any land or aquatic attack scheduling.
 if (!FMath::IsFinite(NextAttackAt)) NextAttackAt = Now + 0.35f;
 // Reuse the existing AI update and cached player. Cosmetic tiers do
 // not change attack tells, collision, gameplay timing or boss fidelity.
 if (IsValid(CharacterRig) && CharacterRig->bRigAvailable)
 {
  const bool bPriority = bBoss || !DivineBossId.IsNone() || WindupEndsAt > Now;
  const auto PreviousVisualTier=CharacterRig->VisualTier;
  CharacterRig->UpdateVisualTierFromObserver(Hero->GetActorLocation(), bPriority);
  CharacterRig->SampleAnimationMotion(Now);
  using State=EMoonfallAnimationState;
  const bool bTransform=bBoss&&BossPhase>=2&&FMath::IsFinite(BossPhaseMessageUntil)&&Now<BossPhaseMessageUntil;
  const bool bStagger=FMath::IsFinite(PostureBrokenUntil)&&Now<PostureBrokenUntil;
  const bool bSwim=ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
  CharacterRig->SetAnimationState(bTransform?State::Transform:WindupEndsAt>Now?State::Attack:bStagger?State::Stagger:
      bSwim?State::Swim:CharacterRig->GetRigMotionSample().bMoving?State::Walk:Now<NextAttackAt?State::Recover:State::Idle,Now);
  // Stagger continuous material reads; keep boss phase and break signals immediate.
  const bool bVisualEligible=GetNetMode()!=NM_DedicatedServer &&
      CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal && !CharacterRig->MaterialScalars.IsEmpty();
  const double VisualNow=bVisualEligible?FPlatformTime::Seconds():0.0;
  const bool bRefreshResources=bVisualEligible && FMath::IsFinite(VisualNow) &&
      (VisualNow>=NextResourceVisualRefreshAt || PreviousVisualTier!=CharacterRig->VisualTier);
  if (bRefreshResources) NextResourceVisualRefreshAt=VisualNow+0.25;
  // Optional authored boss material communicates the current phase without
  // playing a montage, changing attack timing, or replacing any base art.
  // Retry after rig swaps; the adapter suppresses unchanged scalar writes.
  if (bBoss && DragonProfileId<0 && bVisualEligible && BossPhase>=1 && BossPhase<=3)
  {
   static const FName PhaseControl(TEXT("Combat.BossPhase"));
   if (CharacterRig->MaterialScalars.Contains(PhaseControl))
    CharacterRig->SetRigMaterialScalar(PhaseControl, 0.5f * float(BossPhase-1));
  }
  // Authored wear/damage appearance is independent of boss phase and combat.
  // Quantize to ten steps to avoid tiny changes from frequent health updates.
  if (bRefreshResources)
  {
   static const FName WearControl(TEXT("Combat.DamageWear"));
   float Wear=0.f;
   if (CharacterRig->MaterialScalars.Contains(WearControl) &&
       UMoonfallActorRigComponent::TryQuantizeResourceVisual(Health,MaxHealthAtSpawn,true,Wear))
    CharacterRig->SetRigMaterialScalar(WearControl, Wear);
  }
  // Optional defensive-state material controls: read existing values only.
  if (bVisualEligible)
  {
   static const FName PostureControl(TEXT("Combat.PosturePressure"));
   static const FName BrokenControl(TEXT("Combat.PostureBroken"));
   float Pressure=0.f;
   if (bRefreshResources && CharacterRig->MaterialScalars.Contains(PostureControl) &&
       UMoonfallActorRigComponent::TryQuantizeResourceVisual(Posture,MaxPosture,false,Pressure))
    CharacterRig->SetRigMaterialScalar(PostureControl,Pressure);
   if (CharacterRig->MaterialScalars.Contains(BrokenControl) && FMath::IsFinite(PostureBrokenUntil))
    CharacterRig->SetRigMaterialScalar(BrokenControl,Now<PostureBrokenUntil?1.f:0.f);
  }
 }
 // A corrupt nonfinite windup must never trap an enemy in a permanent tell.
 // Cancel the full chain without dealing damage, then apply a brief recovery.
 if (!FMath::IsFinite(WindupEndsAt)) {
  CancelDivineSignature();
  bCompanionAttackCommitted = false;
  LockedCompanionTarget.Reset();
  CommittedSwordAngle = -1;
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  LockedAttackDirection = FVector::ZeroVector;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
 }
 // Visual-only cue: existing 0.1s AI tick, no new path query or damage.
 RefreshAttackTellMarker(Now, Hero->bReduceMotion);
 // A shatter follow-up expires with its break window. Never carry it into
 // another posture cycle or let an expired flag affect later spells.
 if (bPostureFinisherAvailable && Now >= PostureBrokenUntil)
  bPostureFinisherAvailable = false;
 if (Now >= PostureBrokenUntil && FMath::IsFinite(Posture) && Posture > 0.f
     && FMath::IsFinite(PostureRecoveryStartsAt) && Now >= PostureRecoveryStartsAt
     && FMath::IsFinite(MaxPosture) && MaxPosture > 0.f
     && FMath::IsFinite(PostureRecoveryPerSecond) && PostureRecoveryPerSecond > 0.f) {
  const float PreviousPosture = Posture;
  Posture = FMath::Clamp(Posture - FMath::Clamp(PostureRecoveryPerSecond, 0.f, 100.f)
      * (FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.4f) : 0.f), 0.f, MaxPosture);
  if (Posture != PreviousPosture) OnPostureChanged(Posture, MaxPosture);
  if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
  if (!IsValid(Hero) || !Hero->IsPlayerControlled() || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f) return;
 }
 const bool Staggered = Now < HitReactionEndsAt;
 if(HasAuthority()&&PerceivedPredator.IsValid()&&AdvancePredatorEscape(Now,SafeAIDelta,Hero->GetActorLocation(),Staggered)){
  MoonfallAINutrition::Interrupt(AINutrition);MoonfallAINutrition::Interrupt(AIHydration);
  MoonfallAIFoodSource::Release(this,AIFoodPortion,bAIFoodGenerated);
  bAIFeeding=false;bAIUsingFoodSource=false;bAIDrinking=false;bAIWaterRoute=false;bAIUsingWaterSource=false;AIWaterVolume.Reset();
  return;
 }
 bFleeingPredator=false;
 // A separate hydration clock includes both dragon families. Food wins
 // when due; hydration never heals, changes resources or stalls combat.
 if(HasAuthority()){
  const bool bOriginalHydration=MoonfallLegacyDragons::UsesRecurringCombat(DragonProfileIndex,bBoss&&!DungeonBossFamily.IsNone()&&Tags.Contains(FName(TEXT("MoonfallDungeonBoss"))),!DivineBossId.IsNone());
  const bool bDragonHydration=DragonProfileId>=0||bOriginalHydration;
  const bool bAquaticDrink=ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
  const bool bEssenceDrink=!DivineBossId.IsNone()||ActorHasTag(FName(TEXT("MoonfallUndead")))||ActorHasTag(FName(TEXT("MoonfallConstruct")));
  const auto DrinkPlan=MoonfallAINutrition::Hydration(GetUniqueID(),bAquaticDrink,bEssenceDrink,false,bDragonHydration);
  AIDrinkKind=static_cast<int32>(MoonfallAINutrition::DrinkKind(bAquaticDrink,bEssenceDrink));
  const bool bMealPriority=bAIFeeding||bDragonFeeding||DragonFoodTarget.IsValid()||
    (bDragonHydration?DragonMealDueAt>=0.f&&Now>=DragonMealDueAt:AINutrition.Due>=0.f&&Now>=AINutrition.Due);
  const bool bDrinkSafe=!bMealPriority&&!Staggered&&Now>=PostureBrokenUntil&&Now>=BossPhaseMessageUntil&&WindupEndsAt<0.f&&!bComboSecondHitActive&&!bComboSecondHitPending&&!bCompanionAttackCommitted&&!bSupportCastCommitted&&!bSupportWardCommitted&&!bDivineSignatureActive&&!bDragonDiveActive&&DragonBreathPulses<=0&&Now-LastHitTime>=12.f&&Now-LastSawHeroAt>=12.f&&Now>=SearchTravelEndsAt&&Now>=InvestigationEndsAt&&
   (!bDragonHydration||bOriginalHydration||DragonFlightMode==static_cast<int32>(MoonfallDragons::EFlightMode::Grounded))&&
   FVector::DistSquared2D(GetActorLocation(),DungeonHomePosition)<=FMath::Square(DragonPopulationId>=0&&bAIWaterRoute?700.f:350.f)&&FVector::DistSquared2D(GetActorLocation(),Hero->GetActorLocation())>FMath::Square(2400.f);
  const bool bRegionalWater=bDragonHydration&&DragonPopulationId>=0;
  const bool bDue=AIHydration.Due>=0.f&&Now>=AIHydration.Due;
  if(!bDrinkSafe||!bDue||bEssenceDrink||bAquaticDrink){
   bAIWaterRoute=false;bAIUsingWaterSource=false;AIWaterVolume.Reset();
  }else if(Now>=AIWaterScanAt&&!bAIWaterRoute&&!AIHydration.Eating){
   AIWaterScanAt=Now+15.f+float(GetUniqueID()%7u);
   FVector Bank;
   APhysicsVolume* Volume=nullptr;
   if(MoonfallAIWaterSource::FindBank(this,DungeonHomePosition,bRegionalWater?650.f:150.f,bRegionalWater?100.f:70.f,Bank,Volume)){
    AIWaterBank=Bank;AIWaterVolume=Volume;bAIWaterRoute=true;AIWaterGiveUpAt=Now+20.f;
   }
  }
  if(bAIWaterRoute&&(!MoonfallAIWaterSource::BankStillValid(AIWaterVolume.Get(),AIWaterBank)||Now>=AIWaterGiveUpAt)){
   bAIWaterRoute=false;AIWaterVolume.Reset();MoonfallAINutrition::Interrupt(AIHydration);
  }
  const FVector WaterOffset=AIWaterBank-GetActorLocation();
  bAIUsingWaterSource=bAIWaterRoute&&MoonfallAINutrition::DrinkReach(float(WaterOffset.Size2D()),float(WaterOffset.Z),bRegionalWater?100.f:110.f)&&MoonfallAIWaterSource::Visible(this,AIWaterBank);
  // Non-regional actors keep their assigned posts and use personal supplies
  // if the nearby bank is not immediately reachable.
  if(!bRegionalWater&&bAIWaterRoute&&!bAIUsingWaterSource){bAIWaterRoute=false;AIWaterVolume.Reset();}
  const bool bDrank=MoonfallAINutrition::Advance(AIHydration,DrinkPlan,Now,bDrinkSafe&&(!bAIWaterRoute||bAIUsingWaterSource));
  bAIDrinking=AIHydration.Eating;
  if(bDrank){bAIWaterRoute=false;AIWaterVolume.Reset();OnAIDrank();if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f||!IsValid(Hero)||Hero->IsActorBeingDestroyed())return;}
 }
 // Every non-dragon combat actor has a bounded individual nutrition clock.
 // Do not stall combat, return-to-post, movement, or boss phase processing.
 if(HasAuthority()&&DragonProfileId<0&&!MoonfallLegacyDragons::UsesRecurringCombat(DragonProfileIndex,
      bBoss&&!DungeonBossFamily.IsNone()&&Tags.Contains(FName(TEXT("MoonfallDungeonBoss"))),!DivineBossId.IsNone())){
  const bool bAquaticMeal=ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
  const bool bBeastMeal=ActorHasTag(FName(TEXT("MoonfallBeast")))||ActorHasTag(FName(TEXT("MoonfallWildlife")))||ActorHasTag(FName(TEXT("MoonfallLivestock")));
  const bool bPracticeMeal=ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
  const auto NutritionPlan=MoonfallAINutrition::Plan(RaceId,GetUniqueID(),bAquaticMeal,!DivineBossId.IsNone()||ActorHasTag(FName(TEXT("MoonfallUndead")))||ActorHasTag(FName(TEXT("MoonfallConstruct"))),bBeastMeal,false);
  AIFoodDiet=static_cast<int32>(NutritionPlan.Diet);
  const bool bSafeMeal=!Staggered&&Now>=PostureBrokenUntil&&Now>=BossPhaseMessageUntil&&WindupEndsAt<0.f&&!bComboSecondHitActive&&!bComboSecondHitPending&&!bCompanionAttackCommitted&&!bSupportCastCommitted&&!bSupportWardCommitted&&!bDivineSignatureActive&&Now-LastHitTime>=12.f&&Now-LastSawHeroAt>=12.f&&Now>=SearchTravelEndsAt&&Now>=InvestigationEndsAt&&
   FVector::DistSquared2D(GetActorLocation(),DungeonHomePosition)<=FMath::Square(350.f)&&FVector::DistSquared2D(GetActorLocation(),Hero->GetActorLocation())>FMath::Square(2400.f);
  // A safe, due meal may claim a nearby shared portion or place a physical
  // personal ration. Aquatic creatures retain their underwater supplies.
  const bool bMealAllowed=MoonfallAIFoodSource::Prepare(this,AINutrition,NutritionPlan,Now,bSafeMeal,!bAquaticMeal,AIFoodPortion,bAIFoodGenerated);
  const bool bCompletedMeal=MoonfallAINutrition::Advance(AINutrition,NutritionPlan,Now,bMealAllowed);
  bAIFeeding=AINutrition.Eating;bAIUsingFoodSource=bAIFeeding&&AIFoodPortion.IsValid();
  if(bCompletedMeal&&MoonfallAIFoodSource::Finish(this,AINutrition,Now,AIFoodPortion,bAIFoodGenerated)){
   const float Restored=bPracticeMeal?0.f:MoonfallAINutrition::Restore(NutritionPlan,Health,MaxHealthAtSpawn);
   Health+=Restored;OnAIFed(Restored);
   if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f||!IsValid(Hero)||Hero->IsActorBeingDestroyed())return;
  }
 }
 if (bBoss && Now < BossPhaseMessageUntil) {
  DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 230.f),
    FString::Printf(TEXT("BOSS PHASE %d"),BossPhase),
    nullptr, FColor::Purple, 0.12f, false);
 }
 if (IsValid(Body)) {
  const float Windup = WindupEndsAt > Now ? FMath::Clamp((WindupEndsAt - Now) / FMath::Max(0.1f, CurrentWindup), 0.f, 1.f) : 0.f;
  const bool bBossTelegraph = bBoss && WindupEndsAt > Now;
  const float Anticipation = bBossTelegraph ? (1.f - Windup) : 0.f;
  const float Recovery = bBoss && WindupEndsAt < 0.f && NextAttackAt > Now
    ? FMath::Clamp((NextAttackAt - Now) / FMath::Max(0.2f, AttackCooldown + 0.8f), 0.f, 1.f) : 0.f;
  const float Scale = Staggered ? 0.92f : 1.f + (Windup > 0.f ? (1.f - Windup) * 0.18f : 0.f);
  const float Squash = bBossTelegraph ? 1.f - 0.12f * Anticipation : 1.f - 0.09f * Recovery;
  const FVector DesiredScale = ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
    ? MoonfallAquatic::Profile(AquaticProfileId).Scale
    : FVector(0.85f * Scale / FMath::Max(0.75f,Squash),
        0.85f * Scale / FMath::Max(0.75f,Squash), 1.4f * Squash / Scale);
  // In large worlds, idle enemies otherwise send the same mesh transform
  // every AI tick. Preserve all attack tells and hit reactions.
  if (!Body->GetRelativeScale3D().Equals(DesiredScale, KINDA_SMALL_NUMBER))
   Body->SetRelativeScale3D(DesiredScale);
 }
 if (bBoss && Now < BossPhaseMessageUntil) {
  // A readable phase-change recovery: no movement or attacks during the transition.
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  return;
 }
 const bool bForcedDragonDescent=MoonfallDragonTactics::CanDescendDuringStagger(
   static_cast<MoonfallDragons::EFlightMode>(DragonFlightMode),bDragonForcedLanding);
 if (Staggered&&!bForcedDragonDescent) {
  CancelDragonAttack();
  // A successful hit interrupts an enemy's windup, rewarding reactive combat.
  bCompanionAttackCommitted=false;LockedCompanionTarget.Reset();
  CancelDivineSignature();
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  NextAttackAt = FMath::Max(NextAttackAt, Now + 0.35f);
  return;
 }
 // Original grounded bosses and unnumbered dragon encounters share feeding
 // presentation and food actors, not the regional flight or attack state machine.
 if(HasAuthority()){
  const bool bOriginalDragon=MoonfallLegacyDragons::UsesRecurringCombat(DragonProfileIndex,
    bBoss&&!DungeonBossFamily.IsNone()&&Tags.Contains(FName(TEXT("MoonfallDungeonBoss"))),!DivineBossId.IsNone());
  const int MealSpecies=bOriginalDragon?MoonfallDragonTactics::LegacyFeedingSpecies(DragonProfileIndex):DragonPopulationId<0?DragonProfileId:-1;
  const auto LairMeal=MoonfallDragonTactics::EncounterFeeding(MealSpecies);
  if(LairMeal.Interval>0.f){
   if(DragonMealDueAt<0.f)DragonMealDueAt=Now+LairMeal.Interval;
   const FVector MealOrigin=GetActorLocation();
   const bool bGrounded=bOriginalDragon||DragonFlightMode==static_cast<int32>(MoonfallDragons::EFlightMode::Grounded);
   const bool bThreat=WindupEndsAt>=0.f||DragonBreathPulses>0||bDragonDiveActive||Now<PostureBrokenUntil;
   if(MoonfallDragonTactics::EncounterMealAllowed(Now,DragonMealDueAt,float(FVector::Dist(Hero->GetActorLocation(),MealOrigin)),float(FVector::Dist2D(MealOrigin,DungeonHomePosition)),bThreat,bGrounded)){
    if(!DragonGeneratedFood.IsValid()&&Now>=DragonFoodScanAt){
     DragonFoodScanAt=Now+10.f;
     FCollisionQueryParams MealQuery(SCENE_QUERY_STAT(MoonfallEncounterMeal),false);
     MealQuery.AddIgnoredActor(this);MealQuery.AddIgnoredActor(Hero);
     for(int MealSiteIndex=0;MealSiteIndex<4;++MealSiteIndex){
      const float Angle=float(MealSiteIndex)*PI*.5f;
      const FVector Probe=MealOrigin+FVector(FMath::Cos(Angle)*100.f,FMath::Sin(Angle)*100.f,0.f);
      FHitResult MealFloor;
      if(!GetWorld()->LineTraceSingleByChannel(MealFloor,Probe+FVector(0,0,180),Probe-FVector(0,0,220),ECC_Visibility,MealQuery)||
         !MoonfallDragonTactics::ValidFoodSite(float(MealFloor.ImpactNormal.Z),float(MealFloor.ImpactPoint.Z-(MealOrigin.Z-100.f))))continue;
      const FVector MealLocation=MealFloor.ImpactPoint+FVector(0,0,30.f);
      FHitResult MealSight;
      if(GetWorld()->LineTraceSingleByChannel(MealSight,MealOrigin,MealLocation,ECC_Visibility,MealQuery)||
         GetWorld()->OverlapBlockingTestByChannel(MealLocation,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(25.f),MealQuery))continue;
      FActorSpawnParameters MealParams;MealParams.Owner=this;MealParams.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
      if(auto* Cache=GetWorld()->SpawnActor<AMoonfallDragonFoodSource>(MealLocation,FRotator::ZeroRotator,MealParams)){
       Cache->ConfigureFood(static_cast<int32>(LairMeal.Preferred));Cache->SetLifeSpan(180.f);DragonGeneratedFood=Cache;break;
      }
     }
    }
    if(AActor* MealActor=DragonGeneratedFood.Get()){
     FCollisionQueryParams MealQuery(SCENE_QUERY_STAT(MoonfallEncounterMealSight),false);
     MealQuery.AddIgnoredActor(this);MealQuery.AddIgnoredActor(MealActor);
     FHitResult MealSight;
     const FVector MealOffset=MealActor->GetActorLocation()-MealOrigin;
     if(!MealActor->IsActorBeingDestroyed()&&MoonfallDragonTactics::MealInReach(float(MealOffset.Size2D()),float(MealOffset.Z),
         !GetWorld()->LineTraceSingleByChannel(MealSight,MealOrigin,MealActor->GetActorLocation(),ECC_Visibility,MealQuery))){
      if(!bDragonFeeding){bDragonFeeding=true;DragonMealEndsAt=Now+LairMeal.Duration;if(!MealOffset.GetSafeNormal2D().IsNearlyZero())SetActorRotation(FRotator(0,MealOffset.Rotation().Yaw,0));}
      if(Now>=DragonMealEndsAt){
       bDragonFeeding=false;DragonMealEndsAt=-1.f;DragonGeneratedFood.Reset();
       const bool bConsumed=MealActor->Destroy();
       if(!IsValid(this)||IsActorBeingDestroyed())return;
       if(bConsumed&&Health>0.f){const float Restored=MoonfallDragonTactics::EncounterMealHealing(Health,MaxHealthAtSpawn);Health+=Restored;DragonMealDueAt=Now+LairMeal.Interval;MoonfallDragonAudio::Emit(this,FName(TEXT("DragonFeed")),DragonProfileId,DragonPopulationId);OnDragonFed(Restored);}
      }
      return;
     }
    }
   }
   bDragonFeeding=false;DragonMealEndsAt=-1.f;
  }
 }
 // Opt-in dragon actors cycle through flight, hover, landing and ground combat.
 // The authored spawn position must be a clear landing pad; all motion sweeps collision.
 if (MoonfallDragons::Profile(DragonProfileId)) {
  if (!HasAuthority()) return;
  using namespace MoonfallDragons;
  const auto Tactics=MoonfallDragonTactics::Individual(DragonProfileId,DragonPopulationId);
  MoonfallDragonTactics::FFamilyRecovery FamilyRecovery{DragonFamilyReadyAt[0],DragonFamilyReadyAt[1],DragonFamilyReadyAt[2]};
  const unsigned AvailableFamilies=FamilyRecovery.Available(Now);
  auto Mode=static_cast<EFlightMode>(DragonFlightMode);
  FVector Origin=GetActorLocation();
  const FVector Target=Hero->GetActorLocation();
  FVector Offset=Target-Origin;
  const bool bEngaged=!Hero->bWaterSwimming&&!Target.ContainsNaN()&&!Origin.ContainsNaN()&&FVector::DistSquared(Target,DungeonHomePosition)<=FMath::Square(1400.f);
  const bool bRegionalTactics=MoonfallDragonTactics::Temperament(DragonProfileId,DragonPopulationId)!=MoonfallDragonTactics::ETemperament::Baseline;
  FCollisionQueryParams SightParams(SCENE_QUERY_STAT(MoonfallDragonSight),false);
  SightParams.AddIgnoredActor(this); SightParams.AddIgnoredActor(Hero);
  FHitResult Sight;
  const bool bRecentlyAlert=bRegionalTactics&&MoonfallDragonTactics::RemembersTarget(DragonProfileId,DragonPopulationId,Now,DragonLastSeenAt,bEngaged);
  const bool bAlreadyAttacking=WindupEndsAt>=0.f||DragonBreathPulses>0||bDragonDiveActive;
  const bool bCanNotice=MoonfallDragonTactics::CanNotice(DragonProfileId,DragonPopulationId,float(Offset.Size()),
    FMath::Clamp(float(FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(),Offset.GetSafeNormal2D())),-1.f,1.f),
    bRecentlyAlert||bAlreadyAttacking||MoonfallDragonTactics::DamageAlertActive(DragonProfileId,DragonPopulationId,Now,DragonDamageAlertUntil));
  const bool bInitialClear=bRegionalTactics&&bEngaged&&bCanNotice&&!GetWorld()->LineTraceSingleByChannel(Sight,Origin,Target,ECC_Visibility,SightParams);
  if(bRegionalTactics){
   if(!bEngaged){DragonLastSeenAt=-1.f;DragonSearchArrivedAt=-1.f;}
   else if(bInitialClear){DragonLastSeenPosition=Target;DragonLastSeenAt=Now;DragonSearchArrivedAt=-1.f;}
   if(!bInitialClear){
    DragonMotionSampleAt=-1.f;DragonObservedVelocity=FVector::ZeroVector;
   }else if(DragonMotionSampleAt<0.f||Now<DragonMotionSampleAt){
    DragonMotionSamplePosition=Target;DragonMotionSampleAt=Now;DragonObservedVelocity=FVector::ZeroVector;
   }else if(Now-DragonMotionSampleAt>=.12f){
    const float SampleDelta=Now-DragonMotionSampleAt;
    const FVector Motion=Target-DragonMotionSamplePosition;
    DragonObservedVelocity=MoonfallDragonTactics::ValidMotionSample(SampleDelta,float(Motion.Size()))
      ?FVector(Motion.X,Motion.Y,0.f)/SampleDelta:FVector::ZeroVector;
    DragonMotionSamplePosition=Target;DragonMotionSampleAt=Now;
   }
  }
  const bool bTracking=bRegionalTactics&&MoonfallDragonTactics::RemembersTarget(DragonProfileId,DragonPopulationId,Now,DragonLastSeenAt,bEngaged)&&!DragonLastSeenPosition.ContainsNaN();
  if (MaxHealthAtSpawn>0.f && Wounded(Health/MaxHealthAtSpawn)) bDragonGroundedPermanently=true;
  const auto MealPlan=MoonfallDragonTactics::Feeding(DragonProfileId,DragonPopulationId);
  if(MealPlan.Interval>0.f&&DragonMealDueAt<0.f)DragonMealDueAt=Now+MealPlan.Interval;
  const bool bFoodThreat=bTracking||bAlreadyAttacking||Now<PostureBrokenUntil||
    MoonfallDragonTactics::DamageAlertActive(DragonProfileId,DragonPopulationId,Now,DragonDamageAlertUntil);
  const bool bHungry=MoonfallDragonTactics::Hungry(DragonProfileId,DragonPopulationId,Now,DragonMealDueAt,bFoodThreat);
  if(!bHungry||Mode!=EFlightMode::Grounded){
   ReleaseDragonPrey();
   bDragonFeeding=false;DragonMealEndsAt=-1.f;ReleaseDragonFood();
  }
  const auto IdlePlan=MoonfallDragonTactics::IdleFlight(DragonProfileId,DragonPopulationId);
  const bool bGroundRestricted=bDragonGroundedPermanently||MoonfallDragonTactics::HoldGround(Now,DragonGroundHoldUntil,bDragonForcedLanding);
  if(bRegionalTactics&&IdlePlan.Duration>0.f){
   if(DragonIdleFlightReadyAt<0.f)DragonIdleFlightReadyAt=Now+IdlePlan.Interval+float(DragonPopulationId%11);
   if(bTracking||bGroundRestricted||Now>=DragonIdleFlightUntil)bDragonIdleFlight=false;
   if(bTracking)DragonIdleFlightReadyAt=Now+IdlePlan.Interval;
   if(Mode==EFlightMode::Grounded&&WindupEndsAt<0.f&&!bHungry&&!bDragonFeeding&&!DragonFoodTarget.IsValid()&&!bAIWaterRoute&&!bAIDrinking&&
      MoonfallDragonTactics::StartIdleFlight(DragonProfileId,DragonPopulationId,Now,DragonIdleFlightReadyAt,bTracking,bGroundRestricted,FVector::DistSquared2D(Origin,DungeonHomePosition)<=FMath::Square(40.f))){
    bDragonIdleFlight=true;
    DragonIdleFlightUntil=Now+IdlePlan.Duration;
    DragonIdleFlightReadyAt=Now+IdlePlan.Interval;
   }
  }else bDragonIdleFlight=false;
  const bool bGroundOnly=bGroundRestricted||(!bDragonIdleFlight&&(!bEngaged||(bRegionalTactics&&!bTracking)));
  // Shared regional ground support for visible pursuit and last-seen searches.
  auto AdjustDragonGround=[&](FVector& Candidate,const FVector& Start){
   FHitResult Ground;
   if(!GetWorld()->LineTraceSingleByChannel(Ground,Candidate,Candidate-FVector(0,0,180),ECC_Visibility,SightParams))return false;
   const float Clearance=float(Candidate.Z-Ground.ImpactPoint.Z);
   if(!bRegionalTactics)return MoonfallDragonTactics::SupportedLanding(float(Ground.ImpactNormal.Z),Clearance);
   const auto Adjustment=MoonfallDragonTactics::FollowGround(float(Ground.ImpactNormal.Z),Clearance,
     float((Candidate-Start).Size2D()),float(Candidate.Z-DungeonHomePosition.Z));
   if(!Adjustment.Valid)return false;
   Candidate.Z+=Adjustment.Vertical;
   return !Candidate.ContainsNaN();
  };
  // Validate a landing pad before selecting it. No teleport or collision bypass.
  auto TryDragonLandingPad=[&](int Index) {
   const float A=float(MoonfallDragonTactics::LandingAngle(Index))*PI/4.f;
   const float R=MoonfallDragonTactics::LandingRadius(Index);
   const FVector Probe=DungeonHomePosition+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0.f);
   FCollisionQueryParams LandingQuery(SCENE_QUERY_STAT(MoonfallDragonLanding),false);
   LandingQuery.AddIgnoredActor(this);
   FHitResult Floor;
   if(!GetWorld()->LineTraceSingleByChannel(Floor,Probe+FVector(0,0,220),Probe-FVector(0,0,MoonfallDragonTactics::LandingProbeDepth(bRegionalTactics)),ECC_Visibility,LandingQuery)
      ||!MoonfallDragonTactics::ValidLandingSurface(float(Floor.ImpactNormal.Z),float(Floor.ImpactPoint.Z-(DungeonHomePosition.Z-100.f)),bRegionalTactics))return false;
   const FVector Candidate=Floor.ImpactPoint+FVector(0,0,100.f);
   if(bRegionalTactics){
    const FVector Center=Floor.ImpactPoint;
    for(const FVector& FootOffset:{FVector(65,0,0),FVector(-65,0,0),FVector(0,65,0),FVector(0,-65,0)}){
     const FVector Sample=Center+FootOffset;
     FHitResult SupportHit;
     if(!GetWorld()->LineTraceSingleByChannel(SupportHit,Sample+FVector(0,0,65),Sample-FVector(0,0,65),ECC_Visibility,LandingQuery)||
        !MoonfallDragonTactics::LandingFootprintSupport(float(SupportHit.ImpactNormal.Z),float(SupportHit.ImpactPoint.Z-Center.Z)))return false;
    }
   }
   if(Candidate.ContainsNaN()||GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(80.f),LandingQuery))return false;
   DragonLandingGoal=Candidate;
   return true;
  };
  auto SelectDragonLandingPad=[&](bool Tactical){
   const FVector Relative=GetActorLocation()-DungeonHomePosition;
   const FVector Remembered=DragonLastSeenPosition-DungeonHomePosition;
   unsigned Excluded=0u;
   // Three ranked candidates per transition, then retain the normal retry path.
   for(int Attempt=0;Attempt<3;++Attempt){
    const int Pad=MoonfallDragonTactics::CombatLandingPad(DragonProfileId,DragonPopulationId,float(Relative.X),float(Relative.Y),
      float(Remembered.X),float(Remembered.Y),Tactical,Excluded);
    if(Pad<0)break;
    if(TryDragonLandingPad(Pad)){DragonLandingCandidate=Pad;return;}
    Excluded|=1u<<unsigned(Pad);
   }
  };
  if(bDragonForcedLanding&&Mode==EFlightMode::Landing&&DragonLandingRetryAt<0.f){
   SelectDragonLandingPad(false);
   DragonLandingRetryAt=Now+.4f;
  }
  auto ChangeMode=[&](EFlightMode NewMode) {
   const EFlightMode PreviousAudioMode=Mode;
   Mode=NewMode;
   DragonFlightMode=static_cast<int32>(Mode);
   DragonModeUntil=Now+MoonfallDragonTactics::Duration(Tactics,Mode);
   DragonPreviousMove=-1;DragonGroundBlockedSince=-1.f;DragonFlightBlockedSince=-1.f;
   if(Mode==EFlightMode::Grounded)bDragonExtraAirPassUsed=false;
   bDragonDiveActive=false;
   DragonBreathPulses=0;
   if(Mode==EFlightMode::Landing) {
    DragonLandingGoal=DungeonHomePosition; DragonLandingCandidate=0; DragonLandingRetryAt=-1.f;
    // Combat landings use nearby supported pads. Disengaged dragons return home.
    if(bRegionalTactics&&bTracking){
     SelectDragonLandingPad(!bDragonForcedLanding);
    }
   }
   WindupEndsAt=-1.f; BossWarningEndTime=-1.f;
   NextAttackAt=FMath::Max(NextAttackAt,Now+0.35f);
   if(Mode!=PreviousAudioMode){
    if(Mode==EFlightMode::TakingOff)MoonfallDragonAudio::Emit(this,FName(TEXT("DragonTakeoff")),DragonProfileId,DragonPopulationId);
    else if(Mode==EFlightMode::Grounded&&PreviousAudioMode==EFlightMode::Landing)MoonfallDragonAudio::Emit(this,FName(TEXT("DragonLand")),DragonProfileId,DragonPopulationId);
    else if(Mode==EFlightMode::Circling||Mode==EFlightMode::Hovering)MoonfallDragonAudio::Emit(this,FName(TEXT("DragonWingbeat")),DragonProfileId,DragonPopulationId);
   }
   DragonBehavior=FText::FromString(UTF8_TO_TCHAR(ModeName(Mode)));
   OnDragonBehaviorChanged(DragonBehavior);
  };
  UpdateDragonPreviewArt(Now,Hero->bReduceMotion);
  // Sustained breath holds its original aim. Each bounded pulse rechecks cover,
  // range and target survival; a late frame never batches accumulated damage.
  if(DragonBreathPulses>0) {
   const auto Breath=MoonfallDragonBreath::Individual(DragonProfileId,DragonPopulationId);
   const auto* P=Profile(DragonProfileId);
   if(!bEngaged||Breath.Pulses<=0||DragonBreathPulses>Breath.Pulses||!P||!FMath::IsFinite(DragonBreathEndsAt)||!FMath::IsFinite(DragonBreathNextAt)||Now>=DragonBreathEndsAt||Now<PostureBrokenUntil||
      DragonBreathOrigin.ContainsNaN()||DragonBreathDirection.ContainsNaN()||
      (bDragonGroundedPermanently&&Mode!=EFlightMode::Grounded)) {
    DragonBreathPulses=0;
   } else {
    const FVector Delta=Target-DragonBreathOrigin;
    const FVector Direction=Delta.GetSafeNormal();
    const float Dot=float(FVector::DotProduct(Direction,DragonBreathDirection));
    const FVector Aim=DragonBreathDirection*P->Breath.Reach;
    if(!Hero->bReduceMotion)
     DrawDebugLine(GetWorld(),DragonBreathOrigin,DragonBreathOrigin+Aim,FColor::Red,false,.12f,0,5.f);
    if(Now>=DragonBreathNextAt) {
     const int PulseIndex=Breath.Pulses-DragonBreathPulses;
     --DragonBreathPulses;
     DragonBreathNextAt=Now+Breath.Interval;
     FCollisionQueryParams BreathSight(SCENE_QUERY_STAT(MoonfallDragonBreath),false);
     BreathSight.AddIgnoredActor(this);BreathSight.AddIgnoredActor(Hero);
     FHitResult Block;
     if(MoonfallDragonBreath::Inside(Breath,float(Delta.Size()),P->Breath.Reach,Dot)&&
        !GetWorld()->LineTraceSingleByChannel(Block,DragonBreathOrigin,Target,ECC_Visibility,BreathSight)) {
      bDragonBreathContact=true;
      const bool bParried=Hero->ApplyMoonfallDamageFrom(AttackDamage*P->Breath.DamageScale*MoonfallDragonBreath::IndividualPulseScale(DragonProfileId,DragonPopulationId,Breath,PulseIndex),DragonBreathOrigin);
      if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f)return;
      if(bParried) { DragonBreathPulses=0;ApplyPostureDamage(ParryPostureDamage); }
      else OnEnemyAttack();
      if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f||!IsValid(Hero)||Hero->Health<=0.f)return;
     }
     // Count only resolved pulse trains, including contact on a parried pulse.
     if(bRegionalTactics&&DragonBreathPulses==0)
      DragonAttackOutcomes=MoonfallDragonTactics::RememberOutcome(DragonAttackOutcomes,4u,bDragonBreathContact);
    }
   }
   if(DragonBreathPulses==0) {
    FinishDragonAbility(MoonfallDragonTactics::FamilyBreath,Now);
    DragonBreathNextAt=-1.f;DragonBreathEndsAt=-1.f;
    NextAttackAt=MoonfallDragonTactics::ExtendRecovery(NextAttackAt,Now,Tactics.Recovery);
    DragonBehavior=FText::FromString(UTF8_TO_TCHAR(ModeName(static_cast<EFlightMode>(DragonFlightMode))));
    OnDragonBehaviorChanged(DragonBehavior);
   }
   return;
  }
  // A committed dive follows a fixed path, never homes onto a dodging hero.
  if(bDragonDiveActive) {
   const auto* Move=BehaviorMove(DragonProfileId,EFlightMode::Hovering,DragonCommittedSequence);
   if(bGroundOnly||!Move||!FMath::IsFinite(DragonDiveDeadline)||Now>=DragonDiveDeadline||DragonDiveEnd.ContainsNaN()||Now<PostureBrokenUntil) {
    FinishDragonAbility(MoonfallDragonTactics::FamilyDive,Now);
    DragonDiveDeadline=-1.f;
    bDragonDiveActive=false;
    ChangeMode(EFlightMode::Landing);
    return;
   }
   const auto DiveStyle=MoonfallDragonTactics::DiveStyle(DragonProfileId,DragonPopulationId);
   const FVector Step=(DragonDiveEnd-Origin).GetClampedToMaxSize(MoonfallDragonTactics::DiveSpeed(DragonProfileId,DragonPopulationId)*SafeAIDelta);
   if(!Step.GetSafeNormal2D().IsNearlyZero())SetActorRotation(FRotator(0,Step.Rotation().Yaw,0));
   FHitResult Hit;
   AddActorWorldOffset(Step,true,&Hit);
   const FVector Actual=GetActorLocation();
   const FVector Closest=FMath::ClosestPointOnSegment(Target,Origin,Actual);
   if(!bDragonDiveHit&&FVector::DistSquared(Closest,Target)<=FMath::Square(DiveStyle.HalfWidth)) {
    FCollisionQueryParams DiveSight(SCENE_QUERY_STAT(MoonfallDragonDive),false);
    DiveSight.AddIgnoredActor(this);DiveSight.AddIgnoredActor(Hero);
    FHitResult Obstruction;
    if(!GetWorld()->LineTraceSingleByChannel(Obstruction,Closest,Target,ECC_Visibility,DiveSight)) {
     bDragonDiveHit=true;
     const bool bParried=Hero->ApplyMoonfallDamageFrom(AttackDamage*Move->DamageScale,Closest);
     if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f)return;
     if(bParried)ApplyPostureDamage(ParryPostureDamage);else OnEnemyAttack();
     if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->Health<=0.f)return;
    }
   }
   // A synchronous parry/posture break already initialized forced descent.
   if(bDragonForcedLanding)return;
   const float Remaining=float(FVector::Dist(Actual,DragonDiveEnd));
   if(MoonfallDragonTactics::DiveFinished(DiveStyle,Hit.bBlockingHit,bDragonDiveHit,Remaining)) {
    FinishDragonAbility(MoonfallDragonTactics::FamilyDive,Now);
    DragonDiveDeadline=-1.f;
    if(bRegionalTactics&&(!Hit.bBlockingHit||bDragonDiveHit))
     DragonAttackOutcomes=MoonfallDragonTactics::RememberOutcome(DragonAttackOutcomes,5u,bDragonDiveHit);
    bDragonDiveActive=false;
    FHitResult Recheck;
    const bool bCanClimb=MoonfallDragonTactics::CanClimbAfterDive(DragonProfileId,DragonPopulationId,
       bDragonExtraAirPassUsed,Hit.bBlockingHit,bGroundOnly,bInitialClear,Remaining)
       &&!GetWorld()->LineTraceSingleByChannel(Recheck,Actual,Hero->GetActorLocation(),ECC_Visibility,SightParams);
    if(bCanClimb){
     bDragonExtraAirPassUsed=true;
     ChangeMode(EFlightMode::TakingOff);
    }else ChangeMode(EFlightMode::Landing);
   }
   return;
  }
  const bool bAtLanding=Mode==EFlightMode::Landing&&FVector::DistSquared(Origin,DragonLandingGoal)<=FMath::Square(12.f);
  bool bLandingSupported=false;
  if(bAtLanding){
   FCollisionQueryParams TouchdownQuery(SCENE_QUERY_STAT(MoonfallDragonTouchdown),false);
   TouchdownQuery.AddIgnoredActor(this);TouchdownQuery.AddIgnoredActor(Hero);
   FHitResult Floor;
   bLandingSupported=GetWorld()->LineTraceSingleByChannel(Floor,Origin,Origin-FVector(0,0,180),ECC_Visibility,TouchdownQuery)
      &&MoonfallDragonTactics::SupportedLanding(float(Floor.ImpactNormal.Z),float(Origin.Z-Floor.ImpactPoint.Z));
  }
  if (DragonModeUntil<0.f) ChangeMode(bGroundOnly?EFlightMode::Landing:EFlightMode::Circling);
  else if (bGroundOnly && Mode!=EFlightMode::Grounded && Mode!=EFlightMode::Landing) ChangeMode(EFlightMode::Landing);
  else if (Mode==EFlightMode::Landing && bAtLanding && bLandingSupported) {
   if(bDragonForcedLanding){
    const auto Opening=MoonfallDragonTactics::PostureLanding(DragonProfileId,DragonPopulationId);
    bDragonForcedLanding=false;
    DragonGroundHoldUntil=FMath::Max(DragonGroundHoldUntil,Now+Opening.GroundHold);
   }
   ChangeMode(EFlightMode::Grounded);
   if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f)return;
  }
  else if(bDragonIdleFlight&&Mode==EFlightMode::Grounded) ChangeMode(EFlightMode::TakingOff);
  else if (Mode!=EFlightMode::Landing && WindupEndsAt<0.f) {
   const float Elapsed=Now-(DragonModeUntil-MoonfallDragonTactics::Duration(Tactics,Mode));
   // Only visible targets influence early flight decisions. A circling dragon
   // evaluates the aerial move set it could use on entering hover.
   const auto AttackMode=Mode==EFlightMode::Circling?EFlightMode::Hovering:Mode;
   // On the ground, a cooldown is not a range failure; avoid taking off
   // just because a long-range spell is temporarily recovering.
   const unsigned TransitionFamilies=Mode==EFlightMode::Grounded?MoonfallDragonTactics::AllFamilies:AvailableFamilies;
   const float TransitionFacing=float(FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(),Offset.GetSafeNormal2D()));
   const bool bReachable=bInitialClear&&MoonfallDragonTactics::Pick(DragonProfileId,AttackMode,float(Offset.Size()),DragonAttackSequence,DragonPreviousMove,DragonPopulationId,TransitionFamilies,DragonRecentMoves,FMath::Clamp(TransitionFacing,-1.f,1.f),DragonAttackOutcomes,float(Offset.Z))>=0;
   const bool bChange=bRegionalTactics?MoonfallDragonTactics::ReadyToChangeMode(DragonProfileId,DragonPopulationId,Mode,Elapsed,float(Offset.Size2D()),bInitialClear,bReachable):Now>=DragonModeUntil;
   const float Height=float(Origin.Z-DungeonHomePosition.Z);
   const bool bNeedsHeight=bRegionalTactics&&(Mode==EFlightMode::TakingOff||Mode==EFlightMode::Circling)&&
     !MoonfallDragonTactics::ReachedFlightHeight(Height,Tactics.Altitude);
   if(bRegionalTactics&&MoonfallDragonTactics::AbortLowFlight(Mode,Height,Tactics.Altitude,Elapsed,MoonfallDragonTactics::Duration(Tactics,Mode)))
    {bDragonIdleFlight=false;ChangeMode(EFlightMode::Landing);}
   else if(Mode==EFlightMode::Grounded&&MoonfallDragonTactics::EscapeBlockedGround(DragonProfileId,DragonPopulationId,Now,DragonGroundBlockedSince,Elapsed,bInitialClear,bReachable,bGroundOnly||Now<PostureBrokenUntil))
    ChangeMode(EFlightMode::TakingOff);
   else if(bChange&&!bNeedsHeight&&(Mode!=EFlightMode::Grounded||!bGroundOnly)){
    if(!bDragonIdleFlight||Mode!=EFlightMode::Circling)ChangeMode(NextMode(Mode,false));
   }
  }
  if (!IsValid(this)||IsActorBeingDestroyed()||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Health<=0.f||Hero->Health<=0.f) return;
  if(Now<PostureBrokenUntil&&!MoonfallDragonTactics::CanDescendDuringStagger(Mode,bDragonForcedLanding)) { CancelDragonAttack(); return; }
  if (Mode==EFlightMode::Circling||Mode==EFlightMode::TakingOff||Mode==EFlightMode::Landing||Mode==EFlightMode::Hovering) {
   FVector Destination=DungeonHomePosition;
   if(Mode==EFlightMode::Landing) {
    Destination=DragonLandingGoal;
    Destination.Z+=MoonfallDragonTactics::LandingClearance(float((Origin-Destination).Size2D()),float(Origin.Z-Destination.Z));
   }
   if (Mode==EFlightMode::Circling) {
    const double Angle=MoonfallDragonTactics::OrbitAngle(DragonProfileId,DragonPopulationId,Now);
    Destination+=FVector(FMath::Cos(Angle)*Tactics.Radius,FMath::Sin(Angle)*Tactics.Radius,Tactics.Altitude);
    if(bRegionalTactics&&bTracking){
     const FVector Remembered=DragonLastSeenPosition-DungeonHomePosition;
     const FVector Flat(Remembered.X,Remembered.Y,0.f);
     Destination+=Flat.GetSafeNormal2D()*MoonfallDragonTactics::CombatOrbitAdvance(DragonProfileId,DragonPopulationId,float(Flat.Size2D()),true);
    }
   } else if (Mode==EFlightMode::TakingOff||Mode==EFlightMode::Hovering) {
    Destination.Z+=Tactics.Altitude;
    if(Mode==EFlightMode::Hovering&&bTracking){
     const FVector Flat(DragonLastSeenPosition.X-DungeonHomePosition.X,DragonLastSeenPosition.Y-DungeonHomePosition.Y,0.f);
     Destination+=Flat.GetSafeNormal2D()*MoonfallDragonTactics::HoverAdvance(DragonProfileId,DragonPopulationId,float(Flat.Size2D()));
    }
   }
   const bool bReadyInAir=Mode==EFlightMode::Hovering&&WindupEndsAt<0.f&&Now>=NextAttackAt
     &&bInitialClear
     &&MoonfallDragonTactics::ReachedFlightHeight(float(Origin.Z-DungeonHomePosition.Z),Tactics.Altitude)
     &&MoonfallDragonTactics::Pick(DragonProfileId,Mode,float(Offset.Size()),DragonAttackSequence,DragonPreviousMove,DragonPopulationId,AvailableFamilies,DragonRecentMoves,2.f,DragonAttackOutcomes,float(Offset.Z))>=0;
   if (WindupEndsAt<0.f&&!bReadyInAir) {
    FHitResult MoveHit;
    const FVector Step=(Destination-Origin).GetClampedToMaxSize(Tactics.FlightSpeed*SafeAIDelta);
    if(!Step.GetSafeNormal2D().IsNearlyZero())SetActorRotation(FRotator(0,Step.Rotation().Yaw,0));
    AddActorWorldOffset(Step,true,&MoveHit);
    const bool bStalled=Step.SizeSquared()>FMath::Square(1.f)&&FVector::DistSquared(Origin,GetActorLocation())<FMath::Square(.5f);
    // A blocked climb or orbit can recover via a bounded vertical/lateral
    // sweep. Only attempt detours when the direct move made no displacement.
    if(bRegionalTactics&&MoveHit.bBlockingHit&&GetActorLocation().Equals(Origin,.0001f)){
     FVector Facing=Step.GetSafeNormal2D();
     if(Facing.IsNearlyZero())Facing=GetActorForwardVector().GetSafeNormal2D();
     const FVector Side(-Facing.Y,Facing.X,0.f);
     for(int Attempt=0;Attempt<3;++Attempt){
      const auto Detour=MoonfallDragonTactics::LimitDetourClimb(MoonfallDragonTactics::FlightDetour(DragonProfileId,DragonPopulationId,Mode,SafeAIDelta,Attempt),float(Origin.Z-DungeonHomePosition.Z));
      const FVector Candidate=Origin+Side*Detour.Side+FVector(0,0,Detour.Up);
      const FVector Relative=Candidate-DungeonHomePosition;
      if(Candidate.Equals(Origin,.0001f)||!MoonfallDragonTactics::SafeFlightDetour(float(Relative.Size2D()),float(Relative.Z)))continue;
      FHitResult DetourHit;
      AddActorWorldOffset(Candidate-Origin,true,&DetourHit);
      const FVector Actual=GetActorLocation();
      if(!Actual.Equals(Origin,.0001f)){
       const FVector Heading=(Actual-Origin).GetSafeNormal2D();
       if(!Heading.IsNearlyZero())SetActorRotation(FRotator(0,Heading.Rotation().Yaw,0));
       break;
      }
     }
    }
    if(bRegionalTactics&&Mode!=EFlightMode::Landing){
     DragonFlightBlockedSince=MoonfallDragonTactics::FlightBlockedSince(Now,DragonFlightBlockedSince,float(Step.Size()),float(FVector::Dist(Origin,GetActorLocation())));
     if(MoonfallDragonTactics::AbortBlockedFlight(DragonProfileId,DragonPopulationId,Mode,Now,DragonFlightBlockedSince)){
      bDragonIdleFlight=false;
      ChangeMode(EFlightMode::Landing);
      return;
     }
    }
    if(Mode==EFlightMode::Landing&&(MoveHit.bBlockingHit||bStalled||(bAtLanding&&!bLandingSupported))&&Now>=DragonLandingRetryAt) {
     // Try one alternate supported pad per retry, never teleport or disable collision.
     DragonLandingRetryAt=Now+.4f;
     DragonLandingCandidate=MoonfallDragonTactics::NextLandingPad(DragonLandingCandidate);
     TryDragonLandingPad(DragonLandingCandidate);
    }
   }
   if(WindupEndsAt>=0.f||bReadyInAir)DragonFlightBlockedSince=-1.f;
   if (Mode!=EFlightMode::Hovering) return;
   if (WindupEndsAt<0.f && !bReadyInAir && FVector::DistSquared(GetActorLocation(),Destination)>FMath::Square(30.f)) return;
   Origin=GetActorLocation(); Offset=Target-Origin;
   if(bRegionalTactics&&WindupEndsAt<0.f&&!MoonfallDragonTactics::ReachedFlightHeight(float(Origin.Z-DungeonHomePosition.Z),Tactics.Altitude))return;
  }
  // Recheck after airborne movement; stationary regional dragons reuse the initial sight query.
  const bool bClear=bEngaged&&(!bRegionalTactics||bCanNotice)&&(bRegionalTactics&&Origin.Equals(GetActorLocation(),.001f)&&Mode==EFlightMode::Grounded
    ?bInitialClear:!GetWorld()->LineTraceSingleByChannel(Sight,Origin,Target,ECC_Visibility,SightParams));
  if(bRegionalTactics&&bClear){
   bAIWaterRoute=false;AIWaterVolume.Reset();bAIUsingWaterSource=false;bAIDrinking=false;MoonfallAINutrition::Interrupt(AIHydration);
   bDragonFeeding=false;DragonMealEndsAt=-1.f;ReleaseDragonFood();ReleaseDragonPrey();
   DragonLastSeenPosition=Target;DragonLastSeenAt=Now;DragonSearchArrivedAt=-1.f;
   DragonPatrolIndex=4u;bDragonPatrolWaiting=false;DragonPatrolWaitUntil=-1.f;DragonPatrolRetryAt=-1.f;DragonPatrolBestDistance=-1.f;DragonPatrolHardDeadline=-1.f;
  }
  const bool bFinishWarning=MoonfallDragonTactics::FinishCommittedWarning(DragonProfileId,DragonPopulationId,Mode,static_cast<EFlightMode>(DragonCommittedMode),WindupEndsAt,bEngaged);
  if (!bClear&&!bFinishWarning) {
   DragonGroundBlockedSince=-1.f;
   WindupEndsAt=-1.f; BossWarningEndTime=-1.f;
   NextAttackAt=FMath::Max(NextAttackAt,Now+0.35f);
   // Regional dragons reposition behind cover or walk home after disengaging.
   // Never attack through cover, reset health, or alter population identity.
   if(Mode==EFlightMode::Grounded&&bRegionalTactics){
    // Search only the last visible position, projected inside the ground leash.
    const FVector Remembered=DragonLastSeenPosition-DungeonHomePosition;
    FVector Goal=bTracking?DungeonHomePosition+FVector(Remembered.X,Remembered.Y,0.f).GetClampedToMaxSize(825.f):DungeonHomePosition;
    if(bTracking){
     if(DragonSearchArrivedAt<0.f&&FVector::DistSquared2D(Goal,Origin)<=FMath::Square(30.f))DragonSearchArrivedAt=Now;
     if(DragonSearchArrivedAt>=0.f){
      const auto Point=MoonfallDragonTactics::SearchPoint(DragonProfileId,DragonPopulationId,Now-DragonSearchArrivedAt);
      Goal+=FVector(Point.X,Point.Y,0.f);
      Goal=DungeonHomePosition+(Goal-DungeonHomePosition).GetClampedToMaxSize(825.f);
     }
    }else DragonSearchArrivedAt=-1.f;
    // Food sources are dedicated disposable world actors, never NPCs,
    // pawns or enemies. Search only when hungry, on a staggered interval.
    const FName FoodTag(TEXT("MoonfallDragonFood"));
    auto IsFood=[&](AActor* Source){
     return IsValid(Source)&&!Source->IsActorBeingDestroyed()&&Source->ActorHasTag(FoodTag)&&
      (!Source->ActorHasTag(FName(TEXT("MoonfallCarrion")))||!Source->GetOwner()||Source->GetOwner()==this)&&
      !Source->IsA<APawn>()&&!Source->IsA<AMoonfallEnemy>()&&!Source->IsA<AMoonfallWorldNPC>()&&
      !Source->GetActorLocation().ContainsNaN()&&FVector::DistSquared2D(Source->GetActorLocation(),DungeonHomePosition)<=FMath::Square(650.f);
    };
    auto FoodVisible=[&](AActor* Source){
     FCollisionQueryParams FoodQuery(SCENE_QUERY_STAT(MoonfallDragonFood),false);
     FoodQuery.AddIgnoredActor(this);FoodQuery.AddIgnoredActor(Source);
     FHitResult FoodHit;
     return !GetWorld()->LineTraceSingleByChannel(FoodHit,Origin,Source->GetActorLocation(),ECC_Visibility,FoodQuery);
    };
    if(bHungry){
     if(!bDragonHunting&&(!IsFood(DragonFoodTarget.Get())||Now>=DragonFoodGiveUpAt)){
      ReleaseDragonFood();bDragonFeeding=false;DragonMealEndsAt=-1.f;
      if(Now>=DragonFoodScanAt){
       DragonFoodScanAt=Now+10.f+float(DragonPopulationId%5);
       float BestScore=1000000.f;
       for(TActorIterator<AActor> It(GetWorld());It;++It){
        AActor* Source=*It;
        if(!IsFood(Source))continue;
        const auto Food=Source->ActorHasTag(FName(TEXT("MoonfallFoodFish")))?MoonfallDragonTactics::EFood::Fish:
          Source->ActorHasTag(FName(TEXT("MoonfallFoodEssence")))?MoonfallDragonTactics::EFood::Essence:MoonfallDragonTactics::EFood::Meat;
        const float Score=MoonfallDragonTactics::FoodScore(DragonProfileId,DragonPopulationId,Food,float(FVector::Dist(Origin,Source->GetActorLocation())));
        if(Score<BestScore&&FoodVisible(Source)){BestScore=Score;DragonFoodTarget=Source;}
       }
       // Find opted-in prey before falling back to a generated cache.
       if(!DragonFoodTarget.IsValid()&&Now>=DragonHuntScanAt&&MealPlan.Preferred==MoonfallDragonTactics::EFood::Meat){
        DragonHuntScanAt=Now+30.f;
        float BestPrey=650.f;
        for(TActorIterator<AMoonfallEnemy> It(GetWorld());It;++It){
         AMoonfallEnemy* Prey=*It;
         if(Prey==this||!IsValid(Prey)||Prey->IsActorBeingDestroyed())continue;
         const FVector PreyOffset=Prey->GetActorLocation()-Origin;
         const float PreyDistance=float(PreyOffset.Size2D());
         if(PreyDistance>=BestPrey||!MoonfallAINutrition::HuntCandidate(Prey->IsEdibleWildlife(),Prey->ActorHasTag(FName(TEXT("MoonfallHuntPrey"))),
          FVector::DistSquared2D(Hero->GetActorLocation(),Prey->GetActorLocation())>FMath::Square(1800.f)&&Now-Prey->LastSawHeroAt>=15.f&&Now-Prey->LastNonPredationHitAt>=15.f,
          Prey->Health,PreyDistance,float(FVector::Dist2D(Prey->GetActorLocation(),DungeonHomePosition)),float(PreyOffset.Z))||!FoodVisible(Prey))continue;
         BestPrey=PreyDistance;DragonPrey=Prey;
        }
        if(DragonPrey.IsValid()){bDragonHunting=true;DragonHuntEndsAt=Now+18.f;DragonHuntBiteAt=Now+1.f;}
       }
       // If no existing meal can be seen, generate a renewable lair cache
       // on supported terrain. Never allocate more than one per live dragon.
       if(!bDragonHunting&&!DragonFoodTarget.IsValid()&&!DragonGeneratedFood.IsValid()){
        for(unsigned SiteIndex=0;SiteIndex<4u;++SiteIndex){
         const auto Site=MoonfallDragonTactics::FoodSite(DragonProfileId,DragonPopulationId,SiteIndex);
         const FVector Probe=DungeonHomePosition+FVector(Site.X,Site.Y,0.f);
         FHitResult FoodGround;
         if(!GetWorld()->LineTraceSingleByChannel(FoodGround,Probe+FVector(0,0,220),Probe-FVector(0,0,220),ECC_Visibility,SightParams)||
           !MoonfallDragonTactics::ValidFoodSite(float(FoodGround.ImpactNormal.Z),float(FoodGround.ImpactPoint.Z-(DungeonHomePosition.Z-100.f))))continue;
         const FVector MealLocation=FoodGround.ImpactPoint+FVector(0,0,30.f);
         FHitResult FoodObstruction;
         if(GetWorld()->LineTraceSingleByChannel(FoodObstruction,Origin,MealLocation,ECC_Visibility,SightParams))continue;
         if(GetWorld()->OverlapBlockingTestByChannel(MealLocation,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(25.f),SightParams))continue;
         FActorSpawnParameters Params;Params.Owner=this;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
         if(auto* Cache=GetWorld()->SpawnActor<AMoonfallDragonFoodSource>(MealLocation,FRotator::ZeroRotator,Params)){
          Cache->ConfigureFood(static_cast<int32>(MealPlan.Preferred));
          Cache->SetLifeSpan(180.f);
          DragonGeneratedFood=Cache;DragonFoodTarget=Cache;
          break;
         }
        }
       }
       DragonFoodGiveUpAt=Now+20.f;
      }
     }
     if(AActor* Source=DragonFoodTarget.Get()){
      Goal=Source->GetActorLocation();
      const FVector MealOffset=Goal-Origin;
      if(MoonfallDragonTactics::MealInReach(float(MealOffset.Size2D()),float(MealOffset.Z),FoodVisible(Source))){
       if(!bDragonFeeding){
        if(Source->ActorHasTag(FName(TEXT("MoonfallCarrion"))))Source->SetOwner(this);
        bDragonFeeding=true;DragonMealEndsAt=Now+MealPlan.Duration;
       }
       if(Now>=DragonMealEndsAt){
        const float Restored=MoonfallDragonTactics::MealHealing(DragonProfileId,DragonPopulationId,Health,MaxHealthAtSpawn);
        // Destroy succeeds only once; another dragon cannot eat the same meal.
        const bool bConsumed=Source->Destroy();
        bDragonFeeding=false;DragonMealEndsAt=-1.f;ReleaseDragonFood();
        if(!IsValid(this)||IsActorBeingDestroyed())return;
        if(bConsumed&&Health>0.f){const float Applied=MoonfallDragonTactics::MealHealing(DragonProfileId,DragonPopulationId,Health,MaxHealthAtSpawn);Health+=FMath::Min(Restored,Applied);DragonMealDueAt=Now+MealPlan.Interval;MoonfallDragonAudio::Emit(this,FName(TEXT("DragonFeed")),DragonProfileId,DragonPopulationId);OnDragonFed(FMath::Min(Restored,Applied));}
       }
       return;
      }
      if(bDragonFeeding&&Source->ActorHasTag(FName(TEXT("MoonfallCarrion")))&&Source->GetOwner()==this)Source->SetOwner(nullptr);
      bDragonFeeding=false;DragonMealEndsAt=-1.f;
     }
    }
    if(bDragonHunting){
     auto* Prey=DragonPrey.Get();
     if(!IsValid(Prey)||Prey->IsActorBeingDestroyed()||Now>=DragonHuntEndsAt||bFoodThreat||!bHungry||
        !MoonfallAINutrition::HuntCandidate(Prey->IsEdibleWildlife(),Prey->ActorHasTag(FName(TEXT("MoonfallHuntPrey"))),
         FVector::DistSquared2D(Hero->GetActorLocation(),Prey->GetActorLocation())>FMath::Square(1800.f)&&Now-Prey->LastSawHeroAt>=15.f&&Now-Prey->LastNonPredationHitAt>=15.f,
         Prey->Health,float(FVector::Dist2D(Origin,Prey->GetActorLocation())),float(FVector::Dist2D(Prey->GetActorLocation(),DungeonHomePosition)),float(Prey->GetActorLocation().Z-Origin.Z))||!FoodVisible(Prey)){
      ReleaseDragonPrey();
     }else{
      Prey->NoticePredator(this,Now);
      Goal=Prey->GetActorLocation();
      const FVector PreyOffset=Goal-Origin;
      if(MoonfallDragonTactics::MealInReach(float(PreyOffset.Size2D()),float(PreyOffset.Z),true)){
       if(Now>=DragonHuntBiteAt){
        DragonHuntBiteAt=Now+2.f;
        SetActorRotation(FRotator(0,PreyOffset.Rotation().Yaw,0));
        {TGuardValue<bool> PredationGuard(Prey->bPredationDamage,true);
         Prey->TakeSpellDamage(MoonfallAINutrition::HuntDamage(Prey->GetMaxHealthAtSpawn()));}
        if(!IsValid(this)||IsActorBeingDestroyed()||Health<=0.f)return;
        if(!IsValid(Prey)||Prey->IsActorBeingDestroyed()||Prey->Health<=0.f){ReleaseDragonPrey();DragonFoodScanAt=Now;}
        MoonfallDragonAudio::Emit(this,FName(TEXT("DragonBite")),DragonProfileId,DragonPopulationId);
        OnDragonHuntBite();
       }
       return;
      }
     }
    }
    const bool bGoingToWater=bAIWaterRoute&&!bHungry&&!bTracking&&!bFoodThreat&&!DragonFoodTarget.IsValid();
    if(bGoingToWater){
     Goal=AIWaterBank;
     if(bAIDrinking)return;
    }else if(bAIDrinking&&!bHungry&&!bTracking&&!bFoodThreat)return;
    const bool bPatrolling=!bDragonHunting&&!bGoingToWater&&!DragonFoodTarget.IsValid()&&MoonfallDragonTactics::CanPatrol(DragonProfileId,DragonPopulationId,bClear,bTracking,true);
    auto ResetPatrolProgress=[&](float Distance){
     DragonPatrolRetryAt=Now+8.f;DragonPatrolHardDeadline=Now+30.f;DragonPatrolBestDistance=Distance;
    };
    if(bPatrolling){
     auto Point=MoonfallDragonTactics::PatrolPoint(DragonProfileId,DragonPopulationId,DragonPatrolIndex);
     Goal=DungeonHomePosition+FVector(Point.X,Point.Y,0.f);
     const float Distance=float((Goal-Origin).Size2D());
     if(Distance<=30.f){
      if(!bDragonPatrolWaiting){bDragonPatrolWaiting=true;DragonPatrolWaitUntil=Now+Point.Wait;}
      if(!MoonfallDragonTactics::PatrolAdvance(Now,DragonPatrolWaitUntil,Distance))return;
      DragonPatrolIndex=(DragonPatrolIndex+1u)%5u;
      Point=MoonfallDragonTactics::PatrolPoint(DragonProfileId,DragonPopulationId,DragonPatrolIndex);
      Goal=DungeonHomePosition+FVector(Point.X,Point.Y,0.f);
      bDragonPatrolWaiting=false;ResetPatrolProgress(float((Goal-Origin).Size2D()));
     }else{
      bDragonPatrolWaiting=false;
      if(DragonPatrolRetryAt<0.f||DragonPatrolHardDeadline<0.f||DragonPatrolBestDistance<0.f)ResetPatrolProgress(Distance);
      if(Now>=DragonPatrolRetryAt||Now>=DragonPatrolHardDeadline){
       // Skip a blocked waypoint, never bypass collision or walk off a ledge.
       DragonPatrolIndex=(DragonPatrolIndex+1u)%5u;
       Point=MoonfallDragonTactics::PatrolPoint(DragonProfileId,DragonPopulationId,DragonPatrolIndex);
       Goal=DungeonHomePosition+FVector(Point.X,Point.Y,0.f);
       ResetPatrolProgress(float((Goal-Origin).Size2D()));
      }
     }
    }else{
     DragonPatrolIndex=4u;bDragonPatrolWaiting=false;DragonPatrolWaitUntil=-1.f;DragonPatrolRetryAt=-1.f;DragonPatrolBestDistance=-1.f;DragonPatrolHardDeadline=-1.f;
    }
    const FVector Flat=Goal-Origin;
    const FVector Forward=Flat.GetSafeNormal2D();
    const FVector Side(-Forward.Y,Forward.X,0.f);
    for(int Attempt=0;Attempt<3;++Attempt){
     const auto Step=MoonfallDragonTactics::ObscuredStep(DragonProfileId,DragonPopulationId,float(Flat.Size2D()),SafeAIDelta,!bTracking,Attempt);
     FVector Candidate=Origin+Forward*Step.Radial+Side*Step.Lateral;
     if(Candidate.Equals(Origin,.01f)||FVector::DistSquared2D(Candidate,DungeonHomePosition)>FMath::Square(850.f))continue;
     if(!AdjustDragonGround(Candidate,Origin))continue;
     FHitResult MoveHit;
     AddActorWorldOffset(Candidate-Origin,true,&MoveHit);
     const FVector Actual=GetActorLocation();
     // A swept move may partially succeed; stop after any displacement to preserve the budget.
     if(!Actual.Equals(Origin,0.0001f)){
      SetActorRotation(FRotator(0,(Actual-Origin).Rotation().Yaw,0));
      if(bPatrolling){
       const float Remaining=float((Goal-Actual).Size2D());
       if(DragonPatrolBestDistance-Remaining>=5.f){
        DragonPatrolRetryAt=MoonfallDragonTactics::PatrolProgressDeadline(Now,DragonPatrolBestDistance,Remaining,DragonPatrolRetryAt,DragonPatrolHardDeadline);
        DragonPatrolBestDistance=Remaining;
       }
      }
      break;
     }
    }
   }
   return;
  }
  if (ActorHasTag(FName(TEXT("MoonfallDragonLairPreview"))))
   if(auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>())
    Preview->DiscoverDragon(DragonProfileId);
  if (WindupEndsAt>=0.f) {
   const auto* Move=BehaviorMove(DragonProfileId,static_cast<EFlightMode>(DragonCommittedMode),DragonCommittedSequence);
   if (!Move || DragonCommittedMode!=DragonFlightMode) {
    WindupEndsAt=-1.f; BossWarningEndTime=-1.f; return;
   }
   if (Now<WindupEndsAt) {
    // Draw a stable trajectory for line attacks and a ground footprint for radial attacks.
    if(MoonfallDragonTactics::MeleeShape(DragonProfileId,DragonPopulationId,Move)==EShape::Ring)
     DrawDebugCircle(GetWorld(),FVector(Origin.X,Origin.Y,MoonfallDragonTactics::RingWarningZ(float(Origin.Z),float(DungeonHomePosition.Z),bRegionalTactics,true)),Move->Reach,32,FColor::Orange,false,.12f,0,2.f,FVector::ForwardVector,FVector::RightVector,false);
    else if(Mode==EFlightMode::Hovering&&Move==&Profile(DragonProfileId)->Flight)
     DrawDebugLine(GetWorld(),Origin,DragonDiveEnd,FColor::Orange,false,.12f,0,3.f);
    else {
     const FVector Forward=(Move==&Profile(DragonProfileId)->Breath?DragonBreathDirection:LockedAttackDirection)*Move->Reach;
     DrawDebugLine(GetWorld(),Origin,Origin+Forward,FColor::Orange,false,.12f,0,2.f);
     if(MoonfallDragonTactics::MeleeShape(DragonProfileId,DragonPopulationId,Move)==EShape::Cone) {
      const bool bBreath=Move==&Profile(DragonProfileId)->Breath;
      const float HalfAngle=bBreath?FMath::RadiansToDegrees(FMath::Acos(MoonfallDragonBreath::Individual(DragonProfileId,DragonPopulationId).ConeCos)):FMath::RadiansToDegrees(FMath::Acos(MoonfallDragonTactics::MeleeConeCos(DragonProfileId,DragonPopulationId,Move)));
      const FVector Axis=bBreath?FVector::CrossProduct(DragonBreathDirection,FVector::RightVector).GetSafeNormal():FVector::UpVector;
      // For a three-dimensional breath cone, use a stable axis perpendicular to aim.
      const FVector ConeAxis=Axis.IsNearlyZero()?FVector::ForwardVector:Axis;
      for(float Side:{-1.f,1.f})
       DrawDebugLine(GetWorld(),Origin,Origin+Forward.RotateAngleAxis(Side*HalfAngle,ConeAxis),FColor::Orange,false,.12f,0,2.f);
     }
    }
    DrawDebugString(GetWorld(),Origin+FVector(0,0,230),FString::Printf(TEXT("%s %.1fs"),
        UTF8_TO_TCHAR(Move->Id),WindupEndsAt-Now),nullptr,FColor::Orange,0.12f,false);
    return;
   }
   WindupEndsAt=-1.f; BossWarningEndTime=-1.f;
   NextAttackAt=Now+MoonfallDragonTactics::AttackRecovery(DragonProfileId,DragonPopulationId,Move);
   if(Mode==EFlightMode::Hovering&&Move==&Profile(DragonProfileId)->Flight) {
    bDragonDiveActive=true;
    bDragonDiveHit=false;
    DragonDiveDeadline=Now+MoonfallDragonTactics::DiveDuration(DragonProfileId,DragonPopulationId,float((DragonDiveEnd-Origin).Size()));
    DragonBehavior=FText::FromString(TEXT("DIVING"));
    OnDragonBehaviorChanged(DragonBehavior);
    return;
   }
   if(Move==&Profile(DragonProfileId)->Breath) {
    const auto Pattern=MoonfallDragonBreath::Individual(DragonProfileId,DragonPopulationId);
    if(Pattern.Pulses<=0)return;
    DragonBreathPulses=Pattern.Pulses;
    MoonfallDragonAudio::Emit(this,FName(TEXT("DragonBreath")),DragonProfileId,DragonPopulationId);
    bDragonBreathContact=false;
    DragonBreathNextAt=Now;
    DragonBreathEndsAt=Now+MoonfallDragonBreath::Duration(Pattern)+.2f;
    DragonBehavior=FText::FromString(TEXT("BREATH ATTACK"));
    OnDragonBehaviorChanged(DragonBehavior);
    return;
   }
   const FVector Flat(Offset.X,Offset.Y,0.f);
   const float Forward=FVector::DotProduct(Flat,LockedAttackDirection);
   const bool bInside=bClear&&MoonfallDragonTactics::VerticalReach(DragonProfileId,DragonPopulationId,Mode,Move,float(Offset.Z))&&MoonfallDragonTactics::GroundFootprint(*Move,float(Offset.Size()),float(Flat.Size()),Forward,
      float((Flat-LockedAttackDirection*Forward).Size()),float(FVector::DotProduct(Flat.GetSafeNormal(),LockedAttackDirection)),DragonProfileId,DragonPopulationId);
   MoonfallDragonAudio::Emit(this,FName(TEXT("DragonBite")),DragonProfileId,DragonPopulationId);
   if(bRegionalTactics)
    DragonAttackOutcomes=MoonfallDragonTactics::RememberOutcome(DragonAttackOutcomes,MoonfallDragonTactics::MoveKey(DragonProfileId,Move),bInside);
   if (bInside) {
    const bool bParried=Hero->ApplyMoonfallDamageFrom(AttackDamage*Move->DamageScale,Origin);
    if (IsValid(this)&&!IsActorBeingDestroyed()&&Health>0.f) {
     if (bParried) ApplyPostureDamage(ParryPostureDamage);
     else OnEnemyAttack();
    }
   }
   return;
  }
  if (Mode==EFlightMode::Grounded) {
   const auto NormalStep=MoonfallDragonTactics::GroundStep(DragonProfileId,DragonPopulationId,float(Offset.Size2D()),SafeAIDelta,Now<NextAttackAt);
   const bool bElevationCheck=bRegionalTactics&&FMath::Abs(Offset.Z)>85.f&&std::abs(NormalStep.Radial)+std::abs(NormalStep.Lateral)<=.01f;
   const bool bAnyReachable=!bElevationCheck||MoonfallDragonTactics::Pick(DragonProfileId,Mode,float(Offset.Size()),DragonAttackSequence,DragonPreviousMove,DragonPopulationId,MoonfallDragonTactics::AllFamilies,DragonRecentMoves,2.f,DragonAttackOutcomes,float(Offset.Z))>=0;
   const auto GroundStep=MoonfallDragonTactics::ElevationSearchStep(DragonProfileId,DragonPopulationId,NormalStep,float(Offset.Size2D()),float(Offset.Z),SafeAIDelta,bAnyReachable,Now);
   const FVector Towards=Offset.GetSafeNormal2D();
   const FVector Side(-Towards.Y,Towards.X,0.f);
   const bool bWantsMove=std::abs(GroundStep.Radial)+std::abs(GroundStep.Lateral)>.01f;
   // Local alternatives may only run when the original move made no progress.
   // Reuse terrain checks and sweeps, and never change a committed attack.
   if(!bWantsMove)DragonGroundBlockedSince=-1.f;
   if(bWantsMove){
    const FVector Start=Origin;
    const bool bWideDetour=bRegionalTactics&&DragonGroundBlockedSince>=0.f&&Now-DragonGroundBlockedSince>=1.5f;
    const int Attempts=bRegionalTactics?3:1;
    bool bMoved=false,bBlocked=false;
    for(int Attempt=0;Attempt<Attempts;++Attempt){
     const auto Step=MoonfallDragonTactics::GroundAlternative(DragonProfileId,DragonPopulationId,GroundStep,Attempt,bWideDetour);
     FVector Candidate=Start+Towards*Step.Radial+Side*Step.Lateral;
     if(Candidate.Equals(Start,.01f)||FVector::DistSquared2D(Candidate,DungeonHomePosition)>FMath::Square(850.f))continue;
     if(!AdjustDragonGround(Candidate,Start))continue;
     FHitResult MoveHit;
     AddActorWorldOffset(Candidate-Start,true,&MoveHit);
     bBlocked=MoveHit.bBlockingHit;
     Origin=GetActorLocation();Offset=Target-Origin;
     if(!Origin.Equals(Start,.0001f)){bMoved=true;break;}
    }
    if(bRegionalTactics){
     if(bMoved)DragonGroundBlockedSince=-1.f;
     else if(DragonGroundBlockedSince<0.f)DragonGroundBlockedSince=Now;
    }
    if(bMoved){
     FHitResult Recheck;
     if(GetWorld()->LineTraceSingleByChannel(Recheck,Origin,Target,ECC_Visibility,SightParams))return;
     if(!bBlocked&&GroundStep.Radial>0.f&&Offset.SizeSquared2D()>FMath::Square(Tactics.PreferredRange+30.f)&&Tactics.Aggressive){
      if(!bRegionalTactics||Now<NextAttackAt||MoonfallDragonTactics::Pick(DragonProfileId,Mode,float(Offset.Size()),DragonAttackSequence,DragonPreviousMove,DragonPopulationId,AvailableFamilies,DragonRecentMoves,2.f,DragonAttackOutcomes,float(Offset.Z))<0)return;
     }
    }
   }
  }
  if (Now<NextAttackAt) return;
  // Skip out-of-range melee options, so ranged players still face breath pressure.
  const float FacingDot=float(FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(),Offset.GetSafeNormal2D()));
  const int32 Selected=MoonfallDragonTactics::Pick(DragonProfileId,Mode,float(Offset.Size()),DragonAttackSequence,DragonPreviousMove,DragonPopulationId,AvailableFamilies,DragonRecentMoves,FMath::Clamp(FacingDot,-1.f,1.f),DragonAttackOutcomes,float(Offset.Z));
  if(Selected>=0) {
   const unsigned Sequence=static_cast<unsigned>(Selected);
   const auto* Next=BehaviorMove(DragonProfileId,Mode,Sequence);
   if(!Next)return;
   DragonAttackSequence=Sequence+1;
   DragonPreviousMove=Selected;
   DragonCommittedMode=DragonFlightMode;
   DragonCommittedSequence=Sequence;DragonGroundBlockedSince=-1.f;
   if(bRegionalTactics)DragonRecentMoves=MoonfallDragonTactics::RememberMove(DragonRecentMoves,MoonfallDragonTactics::MoveKey(DragonProfileId,Next));
   FamilyRecovery.Commit(DragonProfileId,DragonPopulationId,Next,Now);
   DragonFamilyReadyAt[0]=FamilyRecovery.BreathAt;
   DragonFamilyReadyAt[1]=FamilyRecovery.DiveAt;
   DragonFamilyReadyAt[2]=FamilyRecovery.PowerAt;
   // Commit an imperfect, bounded lead using observed motion only.
   const float Lead=bInitialClear?MoonfallDragonTactics::AimLead(DragonProfileId,DragonPopulationId,Next,
      float(DragonObservedVelocity.Size2D()),Now-DragonMotionSampleAt):0.f;
   const FVector PredictedOffset=Offset+DragonObservedVelocity.GetSafeNormal2D()*Lead;
   LockedAttackDirection=PredictedOffset.GetSafeNormal2D();
   if (LockedAttackDirection.IsNearlyZero()) LockedAttackDirection=GetActorForwardVector().GetSafeNormal2D();
   const bool bRearSweep=bRegionalTactics&&Next==&Tail;
   if(bRearSweep)LockedAttackDirection=-GetActorForwardVector().GetSafeNormal2D();
   else if(!LockedAttackDirection.IsNearlyZero())SetActorRotation(FRotator(0,LockedAttackDirection.Rotation().Yaw,0));
   if(Next==&Profile(DragonProfileId)->Breath) {
    DragonBreathOrigin=Origin;
    DragonBreathDirection=PredictedOffset.GetSafeNormal();
    if(DragonBreathDirection.IsNearlyZero())DragonBreathDirection=LockedAttackDirection;
   }
   if(Mode==EFlightMode::Hovering&&Next==&Profile(DragonProfileId)->Flight) {
    // Aim a little past the player, but never outside the lair or below its ground.
    const FVector Aim=Origin+PredictedOffset+LockedAttackDirection*MoonfallDragonTactics::DiveStyle(DragonProfileId,DragonPopulationId).Overshoot;
    const FVector Flat(Aim.X-DungeonHomePosition.X,Aim.Y-DungeonHomePosition.Y,0);
    DragonDiveEnd=DungeonHomePosition+Flat.GetClampedToMaxSize(1050.f)+FVector(0,0,35.f);
    if(bRegionalTactics){
     const FVector Probe(DragonDiveEnd.X,DragonDiveEnd.Y,DungeonHomePosition.Z);
     FHitResult DiveFloor;
     const bool bSupported=GetWorld()->LineTraceSingleByChannel(DiveFloor,Probe+FVector(0,0,220),Probe-FVector(0,0,220),ECC_Visibility,SightParams)
       &&MoonfallDragonTactics::ValidLandingSurface(float(DiveFloor.ImpactNormal.Z),float(DiveFloor.ImpactPoint.Z-(DungeonHomePosition.Z-100.f)),true);
     if(bSupported)DragonDiveEnd.Z=DungeonHomePosition.Z+MoonfallDragonTactics::DiveEndHeight(float(Origin.Z-DungeonHomePosition.Z),float(DiveFloor.ImpactPoint.Z-DungeonHomePosition.Z),true);
    }
   }
   CurrentWindup=MoonfallDragonTactics::AttackWindup(DragonProfileId,DragonPopulationId,Next);
   WindupEndsAt=Now+CurrentWindup;
   BossWarningEndTime=WindupEndsAt;
   DungeonBossAttackLabel=FText::FromString(UTF8_TO_TCHAR(Next->Id));
   DungeonBossAttackWarningDuration=CurrentWindup;
   bDungeonBossAttackDodgeOnly=false;
   const bool bDive=Mode==EFlightMode::Hovering&&Next==&Profile(DragonProfileId)->Flight;
    const FVector WarningDirection=bDive?(DragonDiveEnd-Origin).GetSafeNormal():Next==&Profile(DragonProfileId)->Breath?DragonBreathDirection:LockedAttackDirection;
    const float WarningReach=bDive?float((DragonDiveEnd-Origin).Size()):Next->Reach;
    MoonfallDragonAudio::Emit(this,FName(TEXT("DragonRoar")),DragonProfileId,DragonPopulationId);
    OnDragonAttackTelegraphed(FName(UTF8_TO_TCHAR(Next->Id)),Origin,WarningDirection,WarningReach,CurrentWindup);
  }
  return;
 }
 // Isolated aquatic encounters use bounded 3D sweeps instead of land navigation.
  if (ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))) {
   const auto Profile = MoonfallAquatic::Profile(AquaticProfileId);
   const int32 AquaticPhase = GetAquaticPhase();
   const auto Tactics=MoonfallAquaticTactics::Behavior(AquaticProfileId);
   const FVector Position = GetActorLocation();
   const FVector Target = Hero->GetActorLocation();
   auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
   const int32 OceanActivity=IsValid(Preview)?Preview->GetOceanActivity():0;
   const bool bValid = IsValid(Preview)
       && !Position.ContainsNaN() && !Target.ContainsNaN() && !DungeonHomePosition.ContainsNaN();
   const bool bEngaged = bValid && Hero->bWaterSwimming && !Hero->bInsideAirPocket
       && FVector::DistSquared(Target, DungeonHomePosition) <= FMath::Square(MoonfallOceanEvents::AwarenessRadius(OceanActivity,AquaticProfileId));
   FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallAquaticSight), false);
   Params.AddIgnoredActor(this);
   Params.AddIgnoredActor(Hero);
   FHitResult Sight;
   const bool bClear = bEngaged && !GetWorld()->LineTraceSingleByChannel(
       Sight, Position, Target, ECC_Visibility, Params);
   const double DistanceSq = FVector::DistSquared(Position, Target);
   // Sightings require genuine proximity and clear visibility, not a spawn roll.
   if (bClear && DistanceSq<=FMath::Square(420.f) && !Preview->HasAquaticSighting(AquaticProfileId))
    Preview->DiscoverAquaticCreature(AquaticProfileId);
   if (!FMath::IsFinite(NextAttackAt)) NextAttackAt=Now+0.35f;
   const int32 NextMoveId=MoonfallAquatic::SelectMove(AquaticProfileId,AquaticPhase,AquaticAttackSequence);
   const auto NextMove=MoonfallAquatic::Move(AquaticProfileId,NextMoveId);
   if (!bClear) {
    WindupEndsAt = -1.f;
    NextAttackAt = FMath::Max(NextAttackAt, Now + 0.35f);
   } else if (WindupEndsAt >= 0.f) {
    if (Now >= WindupEndsAt) {
     WindupEndsAt = -1.f;
     NextAttackAt = Now + Profile.Recovery * MoonfallAquatic::RecoveryScale(AquaticPhase);
     RefreshAttackTellMarker(Now, Hero->bReduceMotion);
     static const FName AquaticCues[]={FName(TEXT("AquaticBite")),FName(TEXT("AquaticRam")),FName(TEXT("AquaticShock")),
      FName(TEXT("AquaticLunge")),FName(TEXT("AquaticRazor")),FName(TEXT("AquaticCrush"))};
     const FName AquaticCue=AquaticProfileId>=0&&AquaticProfileId<UE_ARRAY_COUNT(AquaticCues)
      ?AquaticCues[AquaticProfileId]:FName(TEXT("AquaticAttack"));
     UMoonfallSfxSubsystem::Emit(this,AquaticCue,Position);
     const auto Move = MoonfallAquatic::Move(AquaticProfileId, AquaticCommittedMove);
     if (MoonfallAquatic::Hits(Move, Target-Position, LockedAttackDirection)) {
      const bool bParried = Move.bUnblockable
       ? Hero->ApplyMoonfallDodgeOnlyDamageFrom(Move.Damage, Position)
       : Hero->ApplyMoonfallDamageFrom(Move.Damage, Position);
      if (IsValid(this) && !IsActorBeingDestroyed() && Health > 0.f) {
       if (bParried) ApplyPostureDamage(ParryPostureDamage);
       else OnEnemyAttack();
      }
     }
     return;
    }
    return;
   } else if (DistanceSq <= FMath::Square(NextMove.Reach-20.f) && Now >= NextAttackAt) {
    UMoonfallSfxSubsystem::Emit(this,FName(TEXT("AquaticTell")),Position);
    AquaticCommittedMove = NextMoveId;
    AquaticAttackSequence = (AquaticAttackSequence + 1) % 6;
    const auto Move = MoonfallAquatic::Move(AquaticProfileId, AquaticCommittedMove);
    LockedAttackDirection = (Target-Position).GetSafeNormal();
    if (!LockedAttackDirection.GetSafeNormal2D().IsNearlyZero())
     SetActorRotation(FRotator(0.f,LockedAttackDirection.Rotation().Yaw,0.f));
    CurrentWindup = Move.Windup;
    WindupEndsAt = Now + CurrentWindup;
    CurrentAttackMultiplier = Move.bUnblockable ? 1.5f : 1.f;
    CurrentAttackRangeMultiplier = Move.Reach / Profile.Reach;
    RefreshAttackTellMarker(Now, Hero->bReduceMotion);
    return;
   }
   RefreshAttackTellMarker(Now, Hero->bReduceMotion);
   if (!bValid) return;
   FVector Destination = bClear ? Target : DungeonHomePosition;
   float SpeedScale=1.f;
   const bool bRecovering=Now<NextAttackAt;
   const bool bReposition=MoonfallAquaticTactics::MayReposition(bClear,bRecovering,false);
   const bool bPatrol=MoonfallAquaticTactics::MayPatrol(Hero->bWaterSwimming,
       Hero->bInsideAirPocket,bEngaged,float(FVector::Dist(Target,DungeonHomePosition)));
   if (bPatrol) {
    const float Angle=FMath::Fmod(Now,120.f)*Tactics.PatrolRate+float(AquaticProfileId);
    const float Radius=Tactics.PatrolRadius*MoonfallOceanEvents::PatrolScale(OceanActivity,AquaticProfileId);
    Destination+=FVector(FMath::Cos(Angle)*Radius,
        FMath::Sin(Angle)*Radius,0.f);
    SpeedScale=0.35f;
   } else if (bReposition) {
    const FVector Away=(Position-Target).GetSafeNormal2D();
    const FVector Side(-Away.Y,Away.X,0.f);
    const float Direction=AquaticAttackSequence%2==0?1.f:-1.f;
    Destination=Target+Away*(Profile.Reach+Tactics.RecoveryDistance)+Side*(Direction*Tactics.StrafeDistance);
    Destination.Z=Position.Z;
    SpeedScale=Tactics.RecoverySpeedScale;
   }
   Destination = DungeonHomePosition + (Destination-DungeonHomePosition).GetClampedToMaxSize(270.f);
   Destination.Z = FMath::Clamp(Destination.Z, DungeonHomePosition.Z-55.0, DungeonHomePosition.Z+55.0);
   if (!bClear || bReposition || DistanceSq > FMath::Square(Profile.Reach-15.f)) {
    const FVector Step = (Destination-Position).GetClampedToMaxSize(Profile.Speed*SafeAIDelta*SpeedScale);
    if (!Step.IsNearlyZero()) {
     SetActorRotation(FRotator(0.f, Step.Rotation().Yaw, 0.f));
     FHitResult MoveHit;
     AddActorWorldOffset(Step, true, &MoveHit);
    }
   }
   return;
  }
  // Reject invalid actor transforms before targeting, pathfinding or attack hit checks.
 const FVector HeroPosition = Hero->GetActorLocation();
 const FVector EnemyPosition = GetActorLocation();
 if (HeroPosition.ContainsNaN() || EnemyPosition.ContainsNaN()) return;
 FVector Difference = HeroPosition - EnemyPosition;
 Difference.Z = 0.f;
 const float Distance = Difference.Size();
 if (!FMath::IsFinite(Distance)) return;
 // Sanctuary practice sentries never pursue players through the safe village.
 // Only deliberate close-range approaches activate their forgiving attacks.
 static const FName PracticeSimulationTag(TEXT("MoonfallSanctuaryPractice"));
 static const FName RangedRoleTag(TEXT("MoonfallEnemyRole_Ranged"));
 static const FName CasterRoleTag(TEXT("MoonfallEnemyRole_Caster"));
 const bool bSanctuaryPractice = ActorHasTag(PracticeSimulationTag);
 const bool bCasterCombatRole = !bBoss && !bSanctuaryPractice && ActorHasTag(CasterRoleTag);
 const bool bRangedCombatRole = !bBoss && !bSanctuaryPractice && (ActorHasTag(RangedRoleTag)||bCasterCombatRole);
 const auto Personality=MoonfallPackTactics::Personality(TacticalPersonality,
     !bBoss&&!bElite&&!bRangedCombatRole&&!bSanctuaryPractice);
 const bool bDebuffEligible=!bBoss&&!bElite&&!bSanctuaryPractice
    &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
 const float Chill=MoonfallSpellBook::ChillScale(ElementDebuffs,Now,bDebuffEligible);
 // Frost immobilizes eligible enemies and cancels committed attacks.
 // Periodic damage and common upkeep have already run above this gate.
 const bool bBloodBound=MoonfallSpellBook::BloodBound(ElementDebuffs,Now,
     bDebuffEligible&&MoonfallSpellBook::BloodBendingRace(RaceId));
 if(MoonfallSpellBook::Frozen(ElementDebuffs,Now,bDebuffEligible)||bBloodBound){
  WindupEndsAt=-1.f;
  BossWarningEndTime=-1.f;
  bComboSecondHitPending=false;
  bComboSecondHitActive=false;
  bCompanionAttackCommitted=false;
  LockedCompanionTarget.Reset();
  bSupportCastCommitted=false;
  bSupportWardCommitted=false;
  LockedSupportTarget.Reset();
  CommittedSwordAngle=-1;
  LockedAttackDirection=FVector::ZeroVector;
  NextAttackAt=FMath::Max(FMath::IsFinite(NextAttackAt)?NextAttackAt:Now,
      (bBloodBound?ElementDebuffs.BloodBindUntil:ElementDebuffs.FreezeUntil)+0.25f);
  if(IsValid(AttackTellMarker)&&AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  return;
 }
 const float EffectiveAttackRange = bRangedCombatRole
   ? MoonfallPackTactics::RangedAttackRange : AttackRange;
 const int32 RangedPositionMode = bRangedCombatRole
   ? MoonfallPackTactics::RangedRepositionMode(Distance) : 0;
 if (bSanctuaryPractice && Distance > 450.f) {
  // A trainee may freely retreat: no lingering aim, tells or instant strike.
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  LockedAttackDirection = FVector::ZeroVector;
  bCanSeeHero = false;
  LastSawHeroAt = -100.f;
  InvestigationEndsAt = -1.f;
  SearchTravelEndsAt = -1.f;
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  NextAttackAt = FMath::Max(
      FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now,
      Now + MoonfallPracticeAI::ReapproachDelay);
  if (!FMath::IsNearlyEqual(PrimaryActorTick.TickInterval, MoonfallPracticeAI::IdleTickSeconds))
   SetActorTickInterval(MoonfallPracticeAI::IdleTickSeconds);
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  return;
 }
 // Far-away enemies use a slower think rate. Return to responsive combat
 // polling when the hero approaches, without per-frame work on idle mobs.
 const bool bInCombatArea = Distance < 2200.f;
 const bool bDashing = bBoss && BossSpecialMove == 3 && WindupEndsAt > Now
   && WindupEndsAt - Now <= 0.25f;
 // Dawnwalker/Assassin's Creed/Skyrim-style simulation LOD: retain authored enemies,
 // but wake nearby combat immediately and check distant dungeon mobs less often.
 // No enemy is removed, respawned, or granted free attacks by this optimization.
 // Bosses and elite encounters keep their existing responsiveness.
 static const FName DungeonSimulationTag(TEXT("MoonfallDungeonEncounter"));
 const bool bDungeonSimulationMember = ActorHasTag(DungeonSimulationTag);
 const bool bDistantDungeonMob = !bBoss && !bElite && !bInCombatArea
   && bDungeonSimulationMember;
 const float DesiredTickInterval = bDashing ? 0.03f
   : (bInCombatArea ? 0.1f
      : (bDistantDungeonMob ? (Distance >= 10000.f ? 2.0f : 1.0f) : 0.4f));
 if (!FMath::IsNearlyEqual(PrimaryActorTick.TickInterval, DesiredTickInterval)) {
  SetActorTickInterval(DesiredTickInterval);
 }
 // Returning guards retain their world presence instead of disappearing.
 // Use swept, bounded movement and no extra perception traces or path queries.
 // The longer out-of-combat tick interval must not slow return travel to a crawl.
 const auto ReturnToDungeonPost = [&]() {
  if (bBoss || bElite
      || !bDungeonSimulationMember
      || DungeonHomePosition.ContainsNaN()) return;
  FVector ToHome = DungeonHomePosition - GetActorLocation();
  ToHome.Z = 0.f;
  // Most distant guards are already at their post. Skip square roots there.
  const double HomeDistanceSq = ToHome.SizeSquared();
  if (!FMath::IsFinite(HomeDistanceSq) || HomeDistanceSq <= FMath::Square(85.0)) return;
  const float HomeDistance = static_cast<float>(FMath::Sqrt(HomeDistanceSq));
  if (!FMath::IsFinite(HomeDistance) || HomeDistance <= 85.f) return;
  const float SafeReturnSpeed = FMath::Clamp(
    FMath::IsFinite(ChaseSpeed) ? ChaseSpeed : 0.f, 0.f, 2000.f);
  const float ReturnDelta = FMath::IsFinite(DeltaSeconds)
    ? FMath::Clamp(DeltaSeconds, 0.f, 2.f) : 0.f;
  const float Step = FMath::Min(HomeDistance,
    SafeReturnSpeed * 0.6f * ReturnDelta);
  if (Step > 0.f) {
   const FVector ReturnDirection = ToHome.GetSafeNormal();
   FHitResult ReturnHit;
   AddActorWorldOffset(ReturnDirection * Step, true, &ReturnHit);
   // Try one swept sidestep when a doorframe blocks the direct journey home.
   // Throttle attempts across AI ticks; never teleport through world geometry.
   if (ReturnHit.bBlockingHit && Now >= NextObstacleSidestepAt) {
    NextObstacleSidestepAt = Now + 0.6f;
    // Slide along the actual obstacle surface first. Perpendicular-only
    // avoidance can keep pushing guards into angled dungeon doorframes.
    FVector Side = FVector::VectorPlaneProject(ReturnDirection, ReturnHit.Normal);
    Side.Z = 0.f;
    if (!Side.Normalize()) {
     Side = FVector(-ReturnDirection.Y, ReturnDirection.X, 0.f);
     const float Sign = (ObstacleSidestepCount % 2 == 0) ? 1.f : -1.f;
     Side *= Sign;
    }
    ++ObstacleSidestepCount;
    // A single 0.1-second AI step is too short to clear many doorframes.
    // Reserve a modest swept clearance step at most once per 0.6 seconds.
    const float SidestepDistance = FMath::Min(80.f,
      FMath::Max(Step, SafeReturnSpeed * 0.6f * 0.35f));
    FHitResult SidestepHit;
    AddActorWorldOffset(Side * SidestepDistance, true, &SidestepHit);
   }
  }
 };
 if (!bInCombatArea) {
  // Drop stale aggro once out of range; otherwise guards can stay stranded.
  if (!bBoss && (Now - LastSawHeroAt > 4.f)) {
   LastSawHeroAt = -100.f;
   InvestigationEndsAt = -1.f;
   SearchTravelEndsAt = -1.f;
   bCanSeeHero = false;
   ReturnToDungeonPost();
  }
  // Clear the entire attack commitment before sleeping the distant AI.
  // Only an interrupted attack needs recovery; idle enemies remain ready.
  if (WindupEndsAt > 0.f || bComboSecondHitPending || bComboSecondHitActive)
   NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
  CancelDivineSignature();
  bCompanionAttackCommitted = false;
  LockedCompanionTarget.Reset();
  CommittedSwordAngle = -1;
  LockedAttackDirection = FVector::ZeroVector;
  WindupEndsAt = -1.f;
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  BossWarningEndTime = -1.f;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  return;
 }
 // Complete the full two-second elite retreat even after moving outside
 // melee range. Otherwise the pursuit branch would cancel it early.
 if (bElite && !bBoss && Now < TacticalRetreatUntil
     && Now >= HitReactionEndsAt && Now >= PostureBrokenUntil) {
  if (Distance > 1.f) {
   const FVector RetreatDirection = -Difference.GetSafeNormal2D();
   const float RetreatStep = 200.f * SafeAIDelta;
   FHitResult RetreatHit;
   AddActorWorldOffset(RetreatDirection * RetreatStep, true, &RetreatHit);
  }
  return;
 }
 if (WindupEndsAt > 0.f && Now >= WindupEndsAt) {
  const int32 ResolvedSwordAngle = CommittedSwordAngle;
  CommittedSwordAngle = -1;
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  // Heavy elite crushes demand recovery, leaving a counterattack window.
  // Preserve longer stagger recovery and cap invalid cooldown tuning.
  const float RecoveryCooldown = FMath::IsFinite(AttackCooldown) ? FMath::Clamp(AttackCooldown, 0.65f, 10.f) : 1.f;
  const float AttackRecoveryAt = Now + RecoveryCooldown + ((bElite || bBoss) && CurrentAttackMultiplier > 2.f ? 1.0f : 0.f);
  NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, AttackRecoveryAt);
  // Resolve the committed support action instead of firing a projectile.
  if(bSupportCastCommitted){
   bSupportCastCommitted=false;
   const bool bWasWard=bSupportWardCommitted;
   bSupportWardCommitted=false;
   auto* Target=LockedSupportTarget.Get();
   LockedSupportTarget.Reset();
   NextAttackAt=FMath::Max(NextAttackAt,Now+MoonfallPackTactics::SupportRecovery);
   float Restored=0.f;
   bool bWardApplied=false;
   if(HasAuthority()&&HasLiveEncounterParent()&&IsValid(Target)&&Target!=this
       &&!Target->IsActorBeingDestroyed()&&Target->HasLiveEncounterParent()
       &&!Target->bBoss&&!Target->bElite
       &&!Target->ActorHasTag(FName(TEXT("MoonfallEnemyRole_Support")))
       &&!Target->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
       &&!Target->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
       &&IsValid(GetOwner())&&Target->GetOwner()==GetOwner()
       &&DungeonChamberIndex>=0&&Target->DungeonChamberIndex==DungeonChamberIndex
       &&Target->ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")))
       &&EncounterBoss.Get()==Target->EncounterBoss.Get()){
    const FVector From=GetActorLocation(),To=Target->GetActorLocation();
    if(!From.ContainsNaN()&&!To.ContainsNaN()&&FVector::DistSquared2D(From,To)<FMath::Square(550.f)
        &&FMath::Abs(From.Z-To.Z)<=100.f){
     FCollisionQueryParams Sight(SCENE_QUERY_STAT(MoonfallSupportResolve),false,this);
     FHitResult Block;
     if(!GetWorld()->LineTraceSingleByChannel(Block,From,To,ECC_Visibility,Sight)||Block.GetActor()==Target){
      if(bWasWard){
       if(MoonfallPackTactics::CanSupportWard(Target->Health,Target->MaxHealthAtSpawn,
           Target->SupportWardsReceived,Now,Target->PostureBrokenUntil)){
        Target->SupportWardUntil=Now+MoonfallPackTactics::WardDuration;
        ++Target->SupportWardsReceived;
        bWardApplied=true;
       }
      }else{
      const float Heal=MoonfallPackTactics::SupportHeal(Target->Health,Target->MaxHealthAtSpawn,Target->SupportHealsReceived);
      if(Heal>0.f){
       const float Before=Target->Health;
       Target->Health=FMath::Min(Target->MaxHealthAtSpawn,Before+Heal);
       Restored=Target->Health-Before;
       if(Restored>0.f)++Target->SupportHealsReceived;
      }
      }
     }
    }
   }
   if(bWasWard)OnSupportWardResolved(bWardApplied);
   else OnSupportHealResolved(Restored);
   return;
  }
  // A committed companion strike either hits that follower or misses.
  // Never redirect it to the hero if the follower moves, is dismissed or falls.
  if(bCompanionAttackCommitted){
   bCompanionAttackCommitted=false;
   auto* Target=LockedCompanionTarget.Get();LockedCompanionTarget.Reset();
   if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
    Mode->ResolveCompanionCounterAttack(Hero,this,Target,LockedAttackDirection,
         AttackDamage*FMath::Min(2.3f,CurrentAttackMultiplier),AttackRange*CurrentAttackRangeMultiplier);
   bComboSecondHitPending=false;bComboSecondHitActive=false;
   return;
  }
  if(bRangedCombatRole){
   AMoonfallEnemyProjectile* SpawnedProjectile=nullptr;
   FVector ProjectileMuzzle=FVector::ZeroVector;
   // The bolt travels from a real muzzle point to the position locked when
   // the tell began. A later dodge can leave the projectile behind.
   if(HasAuthority()&&IsValid(Hero)&&Hero->IsPlayerControlled()&&FMath::IsFinite(Hero->Health)
      &&Hero->Health>0.f&&bCanSeeHero&&!LockedRangedAimPoint.ContainsNaN()){
    ProjectileMuzzle=GetActorLocation()+GetActorForwardVector()*90.f+FVector(0.f,0.f,65.f);
    const FVector Direction=(LockedRangedAimPoint-ProjectileMuzzle).GetSafeNormal();
    const float DamageScale=MoonfallPackTactics::RangedProjectileDamageScale(bCasterCombatRole);
    const float ProjectileDamage=AttackDamage*FMath::Clamp(CurrentAttackMultiplier,0.1f,2.3f)*DamageScale;
    if(!ProjectileMuzzle.ContainsNaN()&&!Direction.ContainsNaN()&&!Direction.IsNearlyZero()
       &&FMath::IsFinite(ProjectileDamage)&&ProjectileDamage>0.f){
     const FTransform ProjectileTransform(Direction.Rotation(),ProjectileMuzzle);
     SpawnedProjectile=GetWorld()->SpawnActorDeferred<AMoonfallEnemyProjectile>(
       AMoonfallEnemyProjectile::StaticClass(),ProjectileTransform,this,nullptr,
       ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
     if(IsValid(SpawnedProjectile)){
      SpawnedProjectile->Initialize(this,Hero,ProjectileDamage,Direction,
        MoonfallPackTactics::RangedProjectileSpeed(bCasterCombatRole),bCasterCombatRole);
      if(IsValid(SpawnedProjectile)&&!SpawnedProjectile->IsActorBeingDestroyed())
       SpawnedProjectile->FinishSpawning(ProjectileTransform);
      if(!IsValid(SpawnedProjectile)||SpawnedProjectile->IsActorBeingDestroyed()) SpawnedProjectile=nullptr;
     }
    }
   }
   // FinishSpawning can synchronously invoke Blueprint and overlap callbacks.
   // Never mutate a defeated or destroyed shooter after that boundary.
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||
      !FMath::IsFinite(Health)||Health<=0.f||!HasLiveEncounterParent())return;
   bComboSecondHitPending=false;
   bComboSecondHitActive=false;
   if(IsValid(SpawnedProjectile)&&!SpawnedProjectile->IsActorBeingDestroyed())
    OnRangedProjectileFired(ProjectileMuzzle,LockedRangedAimPoint,bCasterCombatRole);
   return;
  }
  if (bBoss) DrawDebugSphere(GetWorld(), GetActorLocation(), AttackRange * CurrentAttackRangeMultiplier, 16, BossPhase >= 3 ? FColor::Magenta : FColor::Orange, false, 0.18f, 0, 2.f);
  // Dash displacement is handled gradually during its final windup.
  // Attack still resolves after the warning against the hero's live position.
  // Attack resolves against the hero's CURRENT position, so dodging works.
  // Commit attack direction when windup starts, rather than tracking the player
  // through a full turn. Wide sweeps cover a larger arc; spins remain 360 degrees.
  const FVector ImpactDirection = Difference.GetSafeNormal2D();
  const float FacingDot = FVector::DotProduct(LockedAttackDirection, ImpactDirection);
  const bool bSpinningSweep = bBoss && BossSpecialMove == 4;
  const float MinFacingDot = (BossSpecialMove == 1 || CurrentAttackRangeMultiplier > 1.2f)
    ? -0.35f : 0.f;
  const bool bWithinAttackArc = bDivineSignatureActive || bSpinningSweep || LockedAttackDirection.IsNearlyZero()
    || Difference.IsNearlyZero() || FacingDot >= MinFacingDot;
  // Z strikes the locked mark; Nyra pulses around her position at cast start.
  // Both signatures are avoidable by leaving the marked area before impact.
  const bool bWithinDivineMarker = bDivineSignatureActive
    && FVector::DistSquared2D(HeroPosition, DivineSignatureCenter) <= FMath::Square(DivineSignatureRadius);
  const bool bWithinGuardianFootprint = ActiveGuardianFootprint >= 0 &&
    MoonfallGuardianFootprint::Hit(
      static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint),
      GuardianOrigin.X, GuardianOrigin.Y, GuardianTarget.X, GuardianTarget.Y,
      LockedAttackDirection.X, LockedAttackDirection.Y,
      HeroPosition.X, HeroPosition.Y, AttackRange * CurrentAttackRangeMultiplier);
  // Preserve the existing directional melee contract for untagged enemies.
  const bool bOrdinaryDirectionalMelee =
    bWithinAttackArc && Distance <= AttackRange * CurrentAttackRangeMultiplier;
  const bool bWithinBasicAttack = !bDivineSignatureActive &&
    (ActiveGuardianFootprint >= 0 ? bWithinGuardianFootprint : bOrdinaryDirectionalMelee);
  // Resolution event is emitted once for either hit or miss, before reset.
  if (bDivineSignatureActive) {
   const FName ResolvedMove = ActiveDivineMoveId;
   const FVector ResolvedCenter = DivineSignatureCenter;
   // A cast counts once at resolution, even when it misses. Staggers,
   // posture breaks, phase transitions and deaths do not consume an
   // alternate phase-three pattern before the cast actually resolves.
   DivineSignatureCastCount = FMath::Min(DivineSignatureCastCount + 1, 100000);
   bDivineSignatureActive = false;
   ActiveDivineMoveId = NAME_None;
   UMoonfallSfxSubsystem::Emit(this,FName(TEXT("DivineRelease")),ResolvedCenter);
   OnDivineAttackResolved(ResolvedMove, ResolvedCenter, bWithinDivineMarker);
  }
  if (bWithinDivineMarker || bWithinBasicAttack) {
   // Do not damage the hero through solid arena walls or cover.
   FCollisionQueryParams SightParams(SCENE_QUERY_STAT(MoonfallMeleeSight), false);
   SightParams.AddIgnoredActor(this);
   FHitResult SightHit;
   const bool bBlocked = GetWorld()->LineTraceSingleByChannel(
       SightHit, GetActorLocation(), Hero->GetActorLocation(), ECC_Visibility, SightParams)
       && SightHit.GetActor() != Hero;
   if (!bBlocked) {
    // Damage must be finite and positive before dodge or parry callbacks fire.
    const float IncomingAttackDamage = AttackDamage * FMath::Min(2.3f, CurrentAttackMultiplier);
    if (!FMath::IsFinite(IncomingAttackDamage) || IncomingAttackDamage <= 0.f) return;
    // Practice uses the same damage/parry pipeline, but stops at one HP.
    const float EffectiveAttackDamage = bSanctuaryPractice
      ? MoonfallPracticeAI::NonLethalDamage(IncomingAttackDamage, Hero->Health)
      : IncomingAttackDamage;
    if (!FMath::IsFinite(EffectiveAttackDamage) || EffectiveAttackDamage <= 0.f) return;
    // One actual timed dodge rewards the hero and pressures only the
    // attacking enemy. Repeated overlapping hits cannot farm posture.
    const bool bPerfectDodge = Hero->TryRewardPerfectDodge();
    if (bPerfectDodge) {
     const float DodgePressure = FMath::IsFinite(PerfectDodgePostureDamage)
       ? FMath::Clamp(PerfectDodgePostureDamage, 0.f, 100.f) : 0.f;
     if (DodgePressure > 0.f) ApplyPostureDamage(DodgePressure);
     // Evading a committed strike interrupts the attacker's combo, creating
     // a real opening without adding more immunity to the hero.
     const float RecoverySeconds = FMath::IsFinite(PerfectDodgeRecoverySeconds)
       ? FMath::Clamp(PerfectDodgeRecoverySeconds, 0.f, 2.f) : 0.f;
     HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + RecoverySeconds);
     NextAttackAt = FMath::Max(NextAttackAt, HitReactionEndsAt + 0.35f);
     bComboSecondHitPending = false;
     bComboSecondHitActive = false;
     BossWarningEndTime = -1.f;
     bHasCachedNavigationWaypoint = false;
     CachedWaypoint = FVector::ZeroVector;
     OnPerfectDodged(DodgePressure);
    }
    const bool bDodgeOnlyStrike = bBoss
      && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))
      && bDungeonBossAttackDodgeOnly;
    const bool bParried = bDodgeOnlyStrike
      ? Hero->ApplyMoonfallDodgeOnlyDamageFrom(EffectiveAttackDamage, GetActorLocation())
      : (bElite && !bBoss && !bSanctuaryPractice && MoonfallOmniattack::ValidAngle(ResolvedSwordAngle)
          ? Hero->ApplyDirectionalSwordDamageFrom(EffectiveAttackDamage, GetActorLocation(), ResolvedSwordAngle)
          : Hero->ApplyMoonfallDamageFrom(EffectiveAttackDamage, GetActorLocation()));
    if (!bSanctuaryPractice && (bElite || bBoss) && Health>0.f
        && (bPerfectDodge || bParried))
     LearnedDefense.Observe(bParried?1:2,Now);
    if (bParried) {
     // A successful parry ends this attack chain and opens counterplay.
     // Bosses recover sooner than ordinary enemies but cannot hit instantly.
     const float ParryStaggerSeconds = bBoss ? 0.45f : 0.75f;
     HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + ParryStaggerSeconds);
     ApplyPostureDamage(FMath::Max(0.f, ParryPostureDamage));
     OnPerfectParried(ParryStaggerSeconds);
     // A parried non-boss elite can schedule one ordinary sweep, not a bonus hit.
     // The four-second memory and five-second re-arm cooldown bound the response.
     if (MoonfallEliteTactics::CanArm(bElite, bBoss, bSanctuaryPractice,
           Health > 0.f, Now < PostureBrokenUntil,
           Now >= NextAdaptiveSweepAllowedAt)) {
      AdaptiveSweepReadyUntil = Now + MoonfallEliteTactics::ParryMemorySeconds;
      NextAdaptiveSweepAllowedAt =
        Now + MoonfallEliteTactics::ParryResponseCooldownSeconds;
     }
     // Temporary visualization for editor/development builds until a Blueprint
     // implementation provides the finished impact animation and VFX.
#if ENABLE_DRAW_DEBUG
     DrawDebugSphere(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 75.f),
       bBoss ? 125.f : 95.f, 16, FColor::Cyan, false, 0.3f, 0, 3.f);
#endif
     NextAttackAt = FMath::Max(NextAttackAt, HitReactionEndsAt + 0.35f);
     bComboSecondHitPending = false;
     bComboSecondHitActive = false;
     BossWarningEndTime = -1.f;
     bHasCachedNavigationWaypoint = false;
     CachedWaypoint = FVector::ZeroVector;
    } else if (!bPerfectDodge) {
     OnEnemyAttack();
    }
   }
  }
  if (bComboSecondHitPending) {
   // The follow-up has its own tell and can be dodged or interrupted.
   bComboSecondHitPending = false;
   bComboSecondHitActive = true;
   CurrentWindup = BossPhase >= 3 ? 0.5f : 0.7f;
   CurrentAttackMultiplier = 0.9f;
   CurrentAttackRangeMultiplier = 1.15f;
   LockedAttackDirection = Difference.GetSafeNormal2D();
   WindupEndsAt = Now + CurrentWindup;
   BossWarningEndTime = WindupEndsAt;
   UMoonfallSfxSubsystem::Emit(this,bBoss?FName(TEXT("BossTell")):FName(TEXT("EnemyTell")),GetActorLocation());
   if (bBoss && !DungeonBossFamily.IsNone()
       && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))) {
    DungeonBossAttackLabel = FText::FromString(TEXT("COMBO FOLLOW-UP"));
    DungeonBossAttackWarningDuration = FMath::Clamp(CurrentWindup, 0.1f, 5.f);
    bDungeonBossAttackDodgeOnly = false;
   }
  } else {
   bComboSecondHitActive = false;
  }
  return;
 }
 // Keep the enemy committed to a telegraphed strike until it resolves. A player
 // stepping outside the basic range should not silently cancel a wider sweep.
 if (WindupEndsAt > 0.f) {
  if (bBoss && BossSpecialMove == 3 && WindupEndsAt - Now <= 0.25f) {
   // Sweep a bounded step each AI tick. Stop short of the hero, and stop at walls.
   const FVector DashVector = (Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
   const float Remaining = FMath::Max(0.f, Distance - 85.f);
   const float Step = FMath::Min(FMath::Min(960.f * SafeAIDelta, Remaining), 240.f);
   if (Step > 0.f) {
    FHitResult DashHit;
    AddActorWorldOffset(DashVector * Step, true, &DashHit);
   }
  }
  // Boss warnings are intentionally cheap: one short-lived debug ring per AI tick,
  // no spawned particles, persistent actors, dynamic materials or extra tick loops.
  const AMoonfallHeroPawn* Viewer = bBoss ? Hero : nullptr;
  const float WarningScale = IsValid(Viewer) ? Viewer->BossWarningScale : 1.f;
  const bool bBossCrush = bBoss && CurrentAttackMultiplier > 2.f;
  const FColor TellColor = bBossCrush ? (BossPhase >= 3 ? FColor::Magenta : FColor::Purple)
    : (CurrentAttackMultiplier > 2.f ? FColor::Purple
    : (CurrentAttackMultiplier > 1.5f ? FColor::Orange : FColor::Red));
  if (ActiveGuardianFootprint >= 0) {
   const auto Shape = static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint);
   const float Reach = AttackRange * CurrentAttackRangeMultiplier;
   const FVector Origin = GuardianOrigin - FVector(0.f,0.f,55.f);
   const FVector Target = GuardianTarget - FVector(0.f,0.f,55.f);
   const FColor ShapeColor = Shape == MoonfallGuardianFootprint::Shape::VenomPool ? FColor::Green
     : (Shape == MoonfallGuardianFootprint::Shape::EclipseCross ? FColor::Purple : FColor::Orange);
   auto Circle = [&](const FVector& Center,float Radius) {
    DrawDebugCircle(GetWorld(), Center, Radius, 32, ShapeColor, false, 0.12f, 0, 3.f,
      FVector(1.f,0.f,0.f), FVector(0.f,1.f,0.f), false);
   };
   if (Shape == MoonfallGuardianFootprint::Shape::MoonboundRing) {
    Circle(Origin, Reach); Circle(Origin, Reach * 0.34f);
   } else if (Shape == MoonfallGuardianFootprint::Shape::VenomPool) {
    Circle(Target, Reach * 0.46f);
   } else if (Shape == MoonfallGuardianFootprint::Shape::EmberCharge) {
    const FVector Dir = LockedAttackDirection.GetSafeNormal2D();
    const FVector Side(-Dir.Y,Dir.X,0.f);
    const FVector End = Origin + Dir * (Reach*1.25f);
    DrawDebugLine(GetWorld(), Origin + Side*Reach*0.22f, End + Side*Reach*0.22f, ShapeColor, false, 0.12f, 0, 3.f);
    DrawDebugLine(GetWorld(), Origin - Side*Reach*0.22f, End - Side*Reach*0.22f, ShapeColor, false, 0.12f, 0, 3.f);
   } else if (Shape == MoonfallGuardianFootprint::Shape::EclipseCross) {
    DrawDebugLine(GetWorld(), Target + FVector(Reach,0,0), Target - FVector(Reach,0,0), ShapeColor, false, 0.12f, 0, 5.f);
    DrawDebugLine(GetWorld(), Target + FVector(0,Reach,0), Target - FVector(0,Reach,0), ShapeColor, false, 0.12f, 0, 5.f);
   }
   DrawDebugString(GetWorld(), GetActorLocation()+FVector(0.f,0.f,160.f),
      UTF8_TO_TCHAR(MoonfallGuardianFootprint::Name(Shape)), nullptr, FColor::White, 0.12f, false);
   return;
  }
  DrawDebugSphere(GetWorld(), GetActorLocation(), EffectiveAttackRange * CurrentAttackRangeMultiplier,
    bBoss ? 24 : 16, TellColor, false, 0.12f, 0, bBoss ? 1.f + WarningScale : 1.f);
  if(bRangedCombatRole&&!LockedRangedAimPoint.ContainsNaN()){
   const FVector Muzzle=GetActorLocation()+GetActorForwardVector()*90.f+FVector(0.f,0.f,65.f);
   const FColor RangedColor=bCasterCombatRole?FColor::Cyan:FColor::Orange;
   DrawDebugLine(GetWorld(),Muzzle,LockedRangedAimPoint,RangedColor,false,0.12f,0,3.f);
   DrawDebugSphere(GetWorld(),LockedRangedAimPoint,bCasterCombatRole?24.f:15.f,12,
     RangedColor,false,0.12f,0,2.f);
   DrawDebugString(GetWorld(),GetActorLocation()+FVector(0.f,0.f,190.f),
     bCasterCombatRole?TEXT("ARCANE BOLT"):TEXT("PROJECTILE"),nullptr,RangedColor,0.12f,false);
  }
  // Horizontal radius marker on the ground helps distinguish the dodge zone.
  if (bBoss) DrawDebugCircle(GetWorld(), GetActorLocation() - FVector(0.f,0.f,55.f),
    AttackRange * CurrentAttackRangeMultiplier, 24, TellColor, false, 0.12f, 0, 3.f * WarningScale,
    FVector(1.f,0.f,0.f), FVector(0.f,1.f,0.f), false);
  if (bDivineSignatureActive) {
   DrawDebugCircle(GetWorld(), DivineSignatureCenter - FVector(0.f,0.f,55.f),
     DivineSignatureRadius, 32, DivineBossId == FName(TEXT("z_void_reaper")) ? FColor::Purple : FColor::Cyan,
     false, 0.12f, 0, 3.f * WarningScale, FVector(1.f,0.f,0.f), FVector(0.f,1.f,0.f), false);
   const bool bVoidSignature = DivineBossId == FName(TEXT("z_void_reaper"));
   const TCHAR* DivineWarningText = bVoidSignature
     ? (bDivineAlternateGeometry ? TEXT("VOID COLLAPSE") : TEXT("VOID JUDGMENT"))
     : (bDivineAlternateGeometry ? TEXT("ECLIPSE MARK") : TEXT("ECLIPSE PULSE"));
   DrawDebugString(GetWorld(), DivineSignatureCenter + FVector(0.f,0.f,120.f),
     DivineWarningText, nullptr, FColor::White, 0.12f, false);
  }
  DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.f,0.f,160.f), BossSpecialMove == 5 ? TEXT("SKYFALL SLAM") : (BossSpecialMove == 4 ? TEXT("SPINNING SWEEP") : (BossSpecialMove == 3 ? TEXT("DASH STRIKE") : (bComboSecondHitActive ? TEXT("COMBO FOLLOW-UP") : (BossSpecialMove == 2 ? TEXT("ECLIPSE SLAM") : (BossSpecialMove == 1 ? TEXT("MOON CLEAVE") : (CurrentAttackMultiplier > 2.f ? (bBoss ? TEXT("BOSS CRUSH") : TEXT("ELITE CRUSH")) : (CurrentAttackMultiplier > 1.5f ? TEXT("HEAVY") : (CurrentAttackRangeMultiplier > 1.f ? TEXT("SWEEP") : TEXT("STRIKE"))))))))), nullptr, FColor::Red, 0.12f, false);
  return;
 }
 // Ordinary enemies investigate a recently seen hero rather than tracking
 // the player through solid walls. Boss encounters retain full arena awareness.
 // Keep close-range awareness responsive, while reducing costly
 // visibility traces from distant ordinary enemies in crowded encounters.
 // Elites and dungeon scouts retain their existing faster perception rate.
 if (!bBoss && Now >= NextSightCheckAt) {
  const bool bWasVisible = bCanSeeHero;
  const bool bFastPerception = bElite ||
    (ActorHasTag(FName(TEXT("DungeonScout")))
     && ActorHasTag(FName(TEXT("MoonfallDungeonEncounter"))));
  const float SightInterval = !bFastPerception && Distance > 1200.f ? 0.7f : 0.45f;
  NextSightCheckAt = Now + SightInterval
    + 0.05f * static_cast<float>(GetUniqueID() % 3u);
  FCollisionQueryParams PerceptionParams(SCENE_QUERY_STAT(MoonfallEnemyPerception), false);
  PerceptionParams.AddIgnoredActor(this);
  FHitResult PerceptionHit;
  // Trace between upper-body points rather than floor-level actor origins.
  // This prevents small steps and raised dungeon floors from falsely
  // hiding a visible hero without adding another perception trace.
  const FVector EnemySightPoint = EnemyPosition + FVector(0.f, 0.f, 60.f);
  const FVector HeroSightPoint = HeroPosition + FVector(0.f, 0.f, 60.f);
  const bool bSightBlocked = GetWorld()->LineTraceSingleByChannel(
    PerceptionHit, EnemySightPoint, HeroSightPoint, ECC_Visibility, PerceptionParams)
    && PerceptionHit.GetActor() != Hero;
  bCanSeeHero = !bSightBlocked;
  // The old waypoint may lead toward the hero's now-hidden live position.
  // Invalidate it once when visibility changes, not on every sight tick.
  if (bCanSeeHero != bWasVisible) {
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
   NextPathRefreshAt = 0.f;
   // Give lost-target searches enough travel time to reach the last sighting.
   if (bWasVisible && !bCanSeeHero) {
    const bool bScout = ActorHasTag(FName(TEXT("DungeonScout")))
      && ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")));
    SearchTravelEndsAt = Now + (bScout ? 11.f : 8.f);
   }
  }
  if (bCanSeeHero) {
   LastSawHeroAt = Now;
   LastKnownHeroPosition = HeroPosition;
   InvestigationEndsAt = -1.f;
   SearchTravelEndsAt = -1.f;
  }
 }
 // Scouts remember only the last visible position, never the hero behind walls.
 // Their extra search window adds no additional line traces or path requests.
 const bool bDungeonScout = ActorHasTag(FName(TEXT("DungeonScout")))
   && ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")));
 const float LastSeenGrace = bDungeonScout ? 4.f : 2.5f;
 const bool bHasRecentSight = bBoss || (FMath::IsFinite(LastSawHeroAt)
   && Now - LastSawHeroAt <= LastSeenGrace)
   || (!bCanSeeHero && SearchTravelEndsAt > Now)
   || (!bCanSeeHero && InvestigationEndsAt > Now);
 if (!bHasRecentSight) {
  SearchTravelEndsAt = -1.f;
  InvestigationEndsAt = -1.f;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  ReturnToDungeonPost();
  return;
 }
 // Investigate at the last seen position, then disengage and return.
 // No extra sight traces or path requests during the investigation.
 if (!bBoss && !bCanSeeHero
     && FVector::DistSquared2D(EnemyPosition, LastKnownHeroPosition) <= FMath::Square(85.f)) {
  if (InvestigationEndsAt < 0.f) {
   SearchTravelEndsAt = -1.f;
   InvestigationEndsAt = Now + (bDungeonScout ? 2.f : 1.2f);
  }
  if (Now >= InvestigationEndsAt) {
   InvestigationEndsAt = -1.f;
   SearchTravelEndsAt = -1.f;
   LastSawHeroAt = -100.f;
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
   NextPathRefreshAt = 0.f;
   ReturnToDungeonPost();
  }
  return;
 }
 // Each divine phase compresses the signature cycle without shortening
 // its existing readable warning. Phase 1: fourth attack, phase 2: third,
 // phase 3: every second attack. Shared by range eligibility and selection.
 const int32 DivineSignatureInterval = MoonfallBossPhase::SignatureInterval(BossPhase);
 // Divine bosses can begin their distinct marked-area signature from a
 // measured spell range. Only the next scheduled signature is eligible:
 // normal blows, other bosses, elites and ordinary mobs remain melee-only.
 // This checks existing state without adding extra AI ticks or nav queries.
 const bool bDivineSignatureDue = bBoss
   && (DivineBossId == FName(TEXT("z_void_reaper"))
       || DivineBossId == FName(TEXT("nyra_eclipse_queen")))
   && AttackSequence % DivineSignatureInterval == DivineSignatureInterval - 1;
 const bool bDivineRangedCastCandidate = bDivineSignatureDue
   && WindupEndsAt < 0.f && Now >= NextAttackAt
   && Distance > AttackRange && Distance <= 750.f;
 // Ranged spells need a clear sightline when the warning begins. Evaluate
 // only ready signatures and cache a result for half a second to avoid
 // extra line traces on every think tick around solid world geometry.
 if (bDivineRangedCastCandidate && Now >= NextDivineCastSightAt) {
  NextDivineCastSightAt = Now + 0.5f;
  FCollisionQueryParams DivineSightParams(SCENE_QUERY_STAT(MoonfallDivineCastSight), false);
  DivineSightParams.AddIgnoredActor(this);
  FHitResult DivineSightHit;
  bDivineCastLineClear = !GetWorld()->LineTraceSingleByChannel(
    DivineSightHit, EnemyPosition, HeroPosition, ECC_Visibility, DivineSightParams)
    || DivineSightHit.GetActor() == Hero;
 }
 const bool bDivineRangedCastReady = bDivineRangedCastCandidate && bDivineCastLineClear;
 const bool bRangedNeedsReposition = bRangedCombatRole && bCanSeeHero
   && RangedPositionMode != 0;
 if ((Distance > EffectiveAttackRange || (!bBoss && !bCanSeeHero) || bRangedNeedsReposition)
     && Distance < 2200.f && !bDivineRangedCastReady) {
  FHitResult Hit;
  FVector Target = (!bBoss && !bCanSeeHero) ? LastKnownHeroPosition : Hero->GetActorLocation();
  // Give different ordinary enemies stable approach lanes instead of all
  // pursuing the same point. Eight fixed approach lanes avoid per-tick random
  // jitter, extra neighbor searches, and new navigation queries.
  if (bRangedNeedsReposition) {
   // Ranged enemies hold a readable 390-unit lane. They withdraw when rushed
   // and advance when the hero escapes, using the same cached NavMesh route.
   const FVector TowardHero=Difference.GetSafeNormal2D();
   const FVector Side(-TowardHero.Y,TowardHero.X,0.f);
   Target=HeroPosition-TowardHero*MoonfallPackTactics::RangedPreferredRange
     +Side*MoonfallPackTactics::ApproachLaneSign(GetUniqueID())*55.f;
  } else if ((bBoss || bCanSeeHero) && Distance > EffectiveAttackRange * 2.f && Distance < 900.f) {
   const FVector Side(-Difference.Y, Difference.X, 0.f);
   float FlankSign = 1.f;
   float FlankDistance = 0.f;
   if (bBoss) {
    // Preserve phase-one direct pursuit and existing phase-two side swaps.
    if (BossPhase >= 2) {
     FlankSign = AttackSequence % 2 == 0 ? -1.f : 1.f;
     FlankDistance = 175.f;
    }
   } else if (bElite) {
    // Switch flank side after a low-health withdrawal.
    FlankSign = bRetreatFlankLeft ? -1.f : 1.f;
    FlankDistance = 125.f;
   } else if (bDungeonScout) {
    // Visible-target-only scout flank. Keep cached path budget and collision
    // sweeping identical to other enemies; never flank an unseen hero.
    FlankSign = GetUniqueID() % 2u == 0u ? -1.f : 1.f;
    FlankDistance = 185.f;
   } else {
    // Deterministic actor-local lanes: left/right, near/wide. Collision
    // sweeps still protect against walls and occupied corridors.
    const uint32 LaneActorId = GetUniqueID();
    FlankSign = MoonfallPackTactics::ApproachLaneSign(LaneActorId);
    FlankDistance = MoonfallPackTactics::ApproachLaneDistance(LaneActorId);
   }
   Target += Side.GetSafeNormal() * FMath::Min(220.f,FlankDistance*Personality.Flank) * FlankSign;
  }
  // Solve paths only when the cache expires. Use the live hero position when
  // navigation is unavailable, and never chase an uninitialized waypoint.
  if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld())) {
   if (!FMath::IsFinite(NextPathRefreshAt) || Now >= NextPathRefreshAt) {
    // Spread pack path queries predictably without reducing close combat
    // responsiveness. Ordinary distant pursuers refresh less frequently;
    // bosses and elites keep their existing half-second navigation budget.
    const float PathRefreshBase = (!bBoss && !bElite && Distance > 1100.f) ? 0.85f : 0.5f;
    NextPathRefreshAt = Now + PathRefreshBase
      + 0.05f * static_cast<float>(GetUniqueID() % 5u);
    FNavLocation Point;
    // Never submit corrupt targets or projected goals to Unreal's path solver.
    // Short-circuit invalid vectors without adding any navigation queries.
    if (!Target.ContainsNaN()
        && Nav->ProjectPointToNavigation(Target, Point)
        && !Point.Location.ContainsNaN()) {
     UNavigationPath* Path = Nav->FindPathToLocationSynchronously(GetWorld(), GetActorLocation(), Point.Location, this);
     // Both complete and partial paths may yield a reachable first corner.
     // If a route has no usable segment, do not move directly through walls.
     // Retry only at the existing cached navigation cadence.
     // Reject corrupt path corners before storing or steering toward them.
     // FVector::ContainsNaN also detects infinite components.
     // A live UObject can still contain an invalid navigation path.
     // Valid partial paths remain usable; only invalid routes fail closed.
     const bool bHasPathSegment = IsValid(Path) && Path->IsValid()
       && Path->PathPoints.Num() > 1;
     const FVector FirstCorner = bHasPathSegment
       ? Path->PathPoints[1] : FVector::ZeroVector;
     bNavigationRouteUnavailable = !bHasPathSegment || FirstCorner.ContainsNaN();
     bHasCachedNavigationWaypoint = !bNavigationRouteUnavailable;
     CachedWaypoint = bHasCachedNavigationWaypoint ? FirstCorner : FVector::ZeroVector;
     if (bHasCachedNavigationWaypoint) {
      // Tight doorways can produce several near-identical starting corners.
      // Skip up to eight already-reached corners from this single cached path,
      // rather than re-solving the same route every AI tick.
      // Use full 3D distance so stacked floors do not look reached.
      const int32 MaxCornersToCheck = FMath::Min(Path->PathPoints.Num(), 9);
      for (int32 CornerIndex = 2; CornerIndex < MaxCornersToCheck
           && FVector::DistSquared(GetActorLocation(), CachedWaypoint) < FMath::Square(65.f);
           ++CornerIndex) {
       const FVector NextCorner = Path->PathPoints[CornerIndex];
       if (NextCorner.ContainsNaN()) {
        // Fail closed if a later corner is corrupt, including infinities.
        bNavigationRouteUnavailable = true;
        bHasCachedNavigationWaypoint = false;
        CachedWaypoint = FVector::ZeroVector;
        break;
       }
       CachedWaypoint = NextCorner;
      }
     }
    } else {
     // The target cannot be projected onto the current navigation mesh.
     bNavigationRouteUnavailable = true;
     bHasCachedNavigationWaypoint = false;
     CachedWaypoint = FVector::ZeroVector;
    }
   }
   if (CachedWaypoint.ContainsNaN()) {
    // A corrupted cached corner must not become a direct wall chase or
    // trigger a synchronous path solve on every subsequent AI tick.
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
    bNavigationRouteUnavailable = true;
    if (!FMath::IsFinite(NextPathRefreshAt) || NextPathRefreshAt <= Now)
     NextPathRefreshAt = Now + 0.25f;
   }
   if (bHasCachedNavigationWaypoint) {
    // A valid waypoint at world origin must remain navigable.
    // Steering remains in the horizontal plane below, but waypoint arrival
    // must include height so an upper-floor corner is never mistaken for
    // a reached lower-floor corner.
    const FVector ToWaypoint = CachedWaypoint - GetActorLocation();
    // Keep following the reachable corner even on the tick that requests
    // a refresh. Falling back to the distant goal here sends partial-path
    // pursuers straight into walls before the next NavMesh result arrives.
    Target = CachedWaypoint;
    if (ToWaypoint.SizeSquared() < FMath::Square(65.f)) {
     // A partial path can end at this corner with no reachable next point.
     // Do not solve the same path every AI tick while standing here: schedule
     // one prompt retry, but never postpone an already-earlier refresh.
     // This bounds repeated synchronous solves in large enemy crowds.
     if (!FMath::IsFinite(NextPathRefreshAt)
         || NextPathRefreshAt > Now + 0.25f)
      NextPathRefreshAt = Now + 0.25f;
    }
   }
  } else {
   // Preserve direct chase without NavSystem, and discard the old NavMesh
   // cache so its first restored tick requests a fresh path.
   bNavigationRouteUnavailable = false;
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
   NextPathRefreshAt = 0.f;
  }
  // A failed NavMesh solve must not turn into repeated wall collision sweeps.
  // The next regular cached refresh can recover when the mesh/goal changes.
  if (bNavigationRouteUnavailable) return;
  FVector Direction = Target - GetActorLocation();
  Direction.Z = 0.f;
  if (Direction.ContainsNaN()) return;
  // A brief re-entry chase bonus rewards the two-second withdrawal
  // without increasing damage, attack frequency, or extra navigation queries.
  const bool bTacticalReengage = bElite && !bBoss
    && Now >= TacticalRetreatUntil && Now < TacticalReengageUntil;
  const float SafeChaseSpeed = FMath::Clamp(FMath::IsFinite(ChaseSpeed) ? ChaseSpeed : 0.f, 0.f, 2000.f);
  const float ChaseMultiplier = (bTacticalReengage ? 1.2f : 1.f) * (bCanSeeHero?Personality.Chase:1.f);
  // Never walk past a nearby cached corner in one AI tick. Overshooting
  // short segments makes doorway pursuers jitter between two waypoints.
  // Keep the existing capped movement speed and single swept move.
  const float ChaseStep = FMath::Min(Direction.Size(),
    FMath::Min(2400.f,SafeChaseSpeed * ChaseMultiplier) * SafeAIDelta * Chill);
  // A stationary enemy at a cached corner needs no collision sweep.
  // Keep its existing path refresh deadline and let the next tick retry.
  if (!FMath::IsFinite(ChaseStep) || ChaseStep <= 0.f) return;
  const FVector ChaseDirection = Direction.GetSafeNormal();
  if (ChaseDirection.ContainsNaN() || ChaseDirection.IsZero()) return;
  AddActorWorldOffset(ChaseDirection * ChaseStep, true, &Hit);
  // Track whether this tick's optional swept escape made it past the wall.
  // A successful escape can keep its cached NavMesh route until the next
  // normal refresh instead of forcing a new synchronous solve.
  bool bSidestepClearedObstacle = false;
  // Collision can trap packs at tight doorways. First try one short
  // sideways swept step, alternating sides on successive collisions.
  // Rate-limit attempts so wall contact never triggers an extra movement
  // sweep or synchronous path query every AI tick.
  if (Hit.bBlockingHit && Now >= NextObstacleSidestepAt
      && SafeAIDelta > 0.f && !Direction.IsNearlyZero()) {
   NextObstacleSidestepAt = Now + 0.6f;
   // Slide along the obstacle face, rather than making tiny perpendicular
   // nudges that can repeatedly fail at angled doorways.
   FVector Side = FVector::VectorPlaneProject(Direction.GetSafeNormal2D(), Hit.Normal);
   Side.Z = 0.f;
   if (!Side.Normalize()) {
    Side = FVector(-Direction.Y, Direction.X, 0.f).GetSafeNormal();
    const float SideSign = ((GetUniqueID() + static_cast<uint32>(ObstacleSidestepCount)) % 2u == 0u) ? -1.f : 1.f;
    Side *= SideSign;
   }
   ++ObstacleSidestepCount;
   // A second blocked slide means the surface route failed. Try its
   // opposite direction on the next cooldown, not on this AI tick.
   if (bReverseCombatWallSlide) Side *= -1.f;
   const float EscapeDistance = FMath::Min(80.f,
     FMath::Max(SafeChaseSpeed * SafeAIDelta, SafeChaseSpeed * 0.2f));
   const FVector EscapeStart = GetActorLocation();
   FHitResult EscapeHit;
   AddActorWorldOffset(Side * EscapeDistance, true, &EscapeHit);
   // A non-blocking sweep is not proof that the actor moved. If world
   // movement was suppressed, keep the cached route eligible for recovery.
   // Ignore sub-centimeter displacement that cannot clear a doorway.
   const bool bEscapeMadeProgress = FVector::DistSquared2D(EscapeStart, GetActorLocation())
     > FMath::Square(1.f);
   bSidestepClearedObstacle = !EscapeHit.bBlockingHit && bEscapeMadeProgress;
   // A failed or motionless escape reverses on the next cooldown.
   bReverseCombatWallSlide = bSidestepClearedObstacle ? false : !bReverseCombatWallSlide;
  } else if (!Hit.bBlockingHit) {
   bReverseCombatWallSlide = false;
  }
  // A blocked movement only invalidates the route when the swept escape
  // did not clear the obstacle. Keep the original 0.5-second cooldown even
  // after a successful slide so dense packs do not spam synchronous solves.
  if (Hit.bBlockingHit && Now >= NextBlockedRepathAt) {
   NextBlockedRepathAt = Now + 0.5f;
   if (!bSidestepClearedObstacle) {
    NextPathRefreshAt = 0.f;
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
   }
  }
 } else if (Distance <= EffectiveAttackRange || bDivineRangedCastReady) {
  // Elites and advanced bosses reposition between strikes, not during
  // locked attack windups or posture breaks. A small sideways sweep keeps
  // combat mobile while preserving walls, hit arcs and dodge windows.
  if (!bDivineRangedCastReady
      && (bRangedCombatRole || bElite || (bBoss && BossPhase >= 2 ) || (bCanSeeHero && Personality.Strafe>1.f))
      && WindupEndsAt < 0.f && Now < NextAttackAt
      && Now >= HitReactionEndsAt && Now >= PostureBrokenUntil
      && (bRangedCombatRole || Distance > AttackRange * 0.45f) && Distance > 1.f) {
   const FVector StrafeSide(-Difference.Y, Difference.X, 0.f);
   const float StrafeSign = (AttackSequence % 2 == 0) ? -1.f : 1.f;
   // Bonus-pack leaders can pressure a flank faster without changing
   // boss movement, ordinary elites, attack timing, or the sweep collision.
   const bool bDungeonPackLeader = bElite
     && ActorHasTag(FName(TEXT("MoonfallDungeonBonus")))
     && ActorHasTag(FName(TEXT("DungeonPackLeader")));
   const float StrafeSpeed = bRangedCombatRole ? 45.f : (bBoss ? 95.f : (bDungeonPackLeader ? 100.f : 70.f));
   const FVector StrafeStep = StrafeSide.GetSafeNormal() * StrafeSign
     * StrafeSpeed * Personality.Strafe * SafeAIDelta * Chill;
   if (!bSanctuaryPractice && !StrafeStep.IsNearlyZero()) {
    FHitResult StrafeHit;
    AddActorWorldOffset(StrafeStep, true, &StrafeHit);
   }
  }
  if ((bBoss || bCanSeeHero) && WindupEndsAt < 0.f && Now >= NextAttackAt) {
   // Small-pack coordination: yield to existing nearby committed attack tells.
   // Scan only at attack decisions, not on every AI tick;
   // cap work even in massive continuously explored regions.
   static const FName DungeonEncounterTag(TEXT("MoonfallDungeonEncounter"));
   const bool bDungeonRole = ActorHasTag(DungeonEncounterTag);
   bSupportCastCommitted=false;
   bSupportWardCommitted=false;
   LockedSupportTarget.Reset();
   AMoonfallEnemy* SupportCandidate=nullptr;
   float LowestSupportRatio=1.f;
   AMoonfallEnemy* WardCandidate=nullptr;
   float LowestWardRatio=1.f;
   const bool bSupportReady=HasAuthority()&&bDungeonRole&&!bBoss&&!bElite
      &&bCasterCombatRole&&SupportAttemptsUsed<MoonfallPackTactics::SupportAttempts
      &&ActorHasTag(FName(TEXT("MoonfallEnemyRole_Support")));
   if (!bBoss && !bSanctuaryPractice && (!bElite || bDungeonRole)) {
    const AMoonfallEnemy* Parent=EncounterBoss.Get();
    const bool bParentWinding=IsValid(Parent)&&HasLiveEncounterParent()&&FMath::IsFinite(Parent->WindupEndsAt)&&Parent->WindupEndsAt>Now;
    int32 NearbyWindingAllies = 0;
    float RemainingWarning=bParentWinding?Parent->WindupEndsAt-Now:0.f;
    int32 ScannedActors = 0;
    int32 ConsideredAllies = 0;
    const FVector PackOrigin = GetActorLocation();
    // Cap the iterator itself, not only eligible allies. Large worlds can
    // contain many bosses, defeated actors, and inactive enemies.
    for (TActorIterator<AMoonfallEnemy> It(GetWorld());
         It && ScannedActors < 64 && ConsideredAllies < 32; ++It) {
     ++ScannedActors;
     const AMoonfallEnemy* Other = *It;
     // Ignore teardown and invalid-health actors before consuming the limited
     // candidate budget or delaying another enemy's attack.
     if (!IsValid(Other) || Other == this || Other->IsActorBeingDestroyed()
         || !FMath::IsFinite(Other->Health) || Other->Health <= 0.f
         || !Other->HasLiveEncounterParent()
         || Other->bBoss || (Other->bElite && !bDungeonRole)
         || Other->ActorHasTag(PracticeSimulationTag)) continue;
     // A dungeon mob only coordinates with enemies from its own dungeon.
     // Never let an adjacent room/dungeon or open-world actor consume a slot.
     const auto* OtherParent=Other->EncounterBoss.Get();
     if(!MoonfallPackTactics::SameParentGroup(IsValid(Parent),IsValid(OtherParent),Parent==OtherParent))continue;
     const bool bDungeonMember = bDungeonRole;
     const bool bOtherDungeonMember = Other->ActorHasTag(DungeonEncounterTag);
     if (bDungeonMember || bOtherDungeonMember) {
      if (!bDungeonMember || !bOtherDungeonMember
          || !IsValid(GetOwner()) || Other->GetOwner() != GetOwner()
          || DungeonChamberIndex < 0 || Other->DungeonChamberIndex != DungeonChamberIndex) continue;
     }
     // Distant allies must not exhaust our small decision-time candidate
     // budget before nearby windups can be considered. Reject corrupt
     // positions too, while preserving the outer 64-actor scan limit.
     const FVector AllyPosition=Other->GetActorLocation();
     const double AllyDistanceSquared=FVector::DistSquared2D(AllyPosition,PackOrigin);
     if (!FMath::IsFinite(AllyDistanceSquared)
         || AllyDistanceSquared >= FMath::Square(550.0)
         || AllyPosition.ContainsNaN()
         || FMath::Abs(AllyPosition.Z-PackOrigin.Z)>100.0) continue;
     ++ConsideredAllies;
     static const FName SupportRoleTag(TEXT("MoonfallEnemyRole_Support"));
     static const FName AquaticRoleTag(TEXT("MoonfallAquaticPreview"));
     const bool bSupportEligible=bSupportReady&&!Other->bElite
       &&!Other->ActorHasTag(SupportRoleTag)&&!Other->ActorHasTag(AquaticRoleTag);
     if(bSupportEligible
         &&MoonfallPackTactics::SupportHeal(Other->Health,Other->MaxHealthAtSpawn,Other->SupportHealsReceived)>0.f){
      const float Ratio=Other->Health/Other->MaxHealthAtSpawn;
      if(Ratio<LowestSupportRatio){
       LowestSupportRatio=Ratio;
       SupportCandidate=*It;
      }
     }
     if(bSupportEligible
         &&MoonfallPackTactics::CanSupportWard(Other->Health,Other->MaxHealthAtSpawn,
             Other->SupportWardsReceived,Now,Other->PostureBrokenUntil)){
      const float Ratio=Other->Health/Other->MaxHealthAtSpawn;
      if(Ratio<LowestWardRatio){LowestWardRatio=Ratio;WardCandidate=*It;}
     }
     // A corrupt infinite windup must not reserve an attack slot forever.
     // Failed/NaN timers also cannot represent a real active warning.
     if (FMath::IsFinite(Other->WindupEndsAt) && Other->WindupEndsAt > Now) {
      RemainingWarning=FMath::Max(RemainingWarning,Other->WindupEndsAt-Now);
      if (++NearbyWindingAllies >= 2) break;
     }
    }
    if (bParentWinding || MoonfallPackTactics::ShouldYieldAttackSlot(NearbyWindingAllies)) {
     const bool bLeader=bElite&&bDungeonRole&&ActorHasTag(FName(TEXT("MoonfallDungeonBonus")))
       &&ActorHasTag(FName(TEXT("DungeonPackLeader")));
     const float SlotDelay=MoonfallPackTactics::CoordinatedRetry(
       MoonfallPackTactics::AttackSlotDelay(FMath::Max(NearbyWindingAllies,bParentWinding?1:0),GetUniqueID()),
       RemainingWarning,bLeader);
     NextAttackAt = Now + SlotDelay;
     const float YieldStep=MoonfallPackTactics::FormationYieldStep(Distance,AttackRange,SafeAIDelta,
       !bElite&&!bRangedCombatRole&&bCanSeeHero&&Now>=HitReactionEndsAt&&Now>=PostureBrokenUntil,
       TacticalPersonality);
     if(YieldStep>0.f){
      const FVector Side(-Difference.Y,Difference.X,0.f);
      const FVector Offset=Side.GetSafeNormal2D()*MoonfallPackTactics::ApproachLaneSign(GetUniqueID())*YieldStep;
      if(!Offset.ContainsNaN()&&!Offset.IsNearlyZero()){
       FHitResult YieldHit;
       AddActorWorldOffset(Offset,true,&YieldHit);
      }
     }
     return;
    }
   }
   // Prefer healing critical allies; otherwise ward one moderately wounded ally.
   const bool bChooseWard=!IsValid(SupportCandidate)&&IsValid(WardCandidate);
   if(bChooseWard)SupportCandidate=WardCandidate;
   if(bSupportReady&&IsValid(SupportCandidate)&&!SupportCandidate->IsActorBeingDestroyed()){
    const FVector Aim=SupportCandidate->GetActorLocation();
    FCollisionQueryParams SupportSight(SCENE_QUERY_STAT(MoonfallSupportSight),false,this);
    FHitResult SupportBlock;
    if(!Aim.ContainsNaN()&&(!GetWorld()->LineTraceSingleByChannel(SupportBlock,GetActorLocation(),Aim,ECC_Visibility,SupportSight)
        ||SupportBlock.GetActor()==SupportCandidate)){
     LockedSupportTarget=SupportCandidate;
     bSupportCastCommitted=true;
     ++SupportAttemptsUsed; // interruptions spend an attempt, preventing retry loops.
     bSupportWardCommitted=bChooseWard;
     CurrentWindup=bChooseWard?MoonfallPackTactics::WardWindup:MoonfallPackTactics::SupportWindup;
     CurrentAttackMultiplier=1.f;
     CurrentAttackRangeMultiplier=1.f;
     bComboSecondHitPending=false;
     bComboSecondHitActive=false;
     bCompanionAttackCommitted=false;
     LockedCompanionTarget.Reset();
     CommittedSwordAngle=-1;
     WindupEndsAt=Now+CurrentWindup;
     UMoonfallSfxSubsystem::Emit(this,bChooseWard?FName(TEXT("WardTell")):FName(TEXT("HealTell")),GetActorLocation());
     if(bChooseWard)OnSupportWardTelegraphed(Aim,CurrentWindup);
     else OnSupportHealTelegraphed(Aim,CurrentWindup);
     return;
    }
   }
   // Alternate quick strikes, heavy attacks and wider sweeps with distinct warnings.
   // An elite cannot chain another attack during its recovery window.
   // Phase-two bosses unlock a fourth, highly telegraphed crush.
   const int32 PatternCount = (bElite || (bBoss && BossPhase >= 2)) ? 4 : 3;
   int32 Pattern = AttackSequence++ % PatternCount;
   // Consume a valid counter opportunity in the normal attack slot.
   // Existing guardian/dungeon boss patterns remain unchanged.
   const bool bEliteAdaptiveSweep = bElite && !bBoss &&
     FMath::IsFinite(AdaptiveSweepReadyUntil) && AdaptiveSweepReadyUntil > Now;
   AdaptiveSweepReadyUntil = -1.f;
   Pattern = MoonfallEliteTactics::SelectPattern(
     Pattern, bElite, bBoss, bEliteAdaptiveSweep);
   // Training sentries alternate strike/sweep; normal foes and gods don't.
   if (bSanctuaryPractice)
    Pattern = MoonfallPracticeAI::PatternFor(AttackSequence);
   unsigned BossChoices=0;
   bool bBossLearnedPattern=false;
   if (bBoss) {
    BossChoices=MoonfallBossPhase::BasicChoices(BossBasicBag,PatternCount,LastBossAttackPattern);
    Pattern=MoonfallBossPhase::ChooseBasic(BossChoices,static_cast<unsigned>(FMath::RandRange(0,11)));
   }
   // Bias only a future ordinary pattern; never change an in-flight tell.
   // Preserve boss anti-repeat and the existing elite parry response.
   if (!bSanctuaryPractice && (bElite || bBoss) && !bEliteAdaptiveSweep
       && !bCompanionAttackCommitted && LearnedDefense.Ready(Now)) {
    const int32 Preferred=LearnedDefense.Kind==1?2:1;
    if (!bBoss || (Preferred!=LastBossAttackPattern && (BossChoices&(1u<<Preferred)))) {
     Pattern=Preferred;
     if(bBoss)bBossLearnedPattern=true;
     else LearnedDefense.Consume(Now);
    }
   }
   BossSpecialMove = bBoss && BossPhase >= 2 && AttackSequence % 5 == 0 ? (BossPhase >= 3 ? 2 : 1) : 0;
   if (bBoss && BossPhase >= 2 && AttackSequence % 7 == 0) BossSpecialMove = 3;
   if (bBoss && BossPhase >= 3 && AttackSequence % 9 == 0) BossSpecialMove = 4;
   if (bBoss && BossPhase >= 3 && AttackSequence % 11 == 0) BossSpecialMove = 5;
   // Region-specific priorities reuse the five existing dodgeable special
   // moves. Avoid changing native gods or adding extra per-frame AI work.
   const bool bRegionalBoss = bBoss && !DungeonBossFamily.IsNone()
     && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")));
   if (bRegionalBoss && BossPhase >= 2
       && AttackSequence % (BossPhase >= 3 ? 3 : 4) == 0) {
    if (DungeonBossFamily == FName(TEXT("Ashen"))
        || DungeonBossFamily == FName(TEXT("Foundry"))) BossSpecialMove = 2;
    else if (DungeonBossFamily == FName(TEXT("Verdant"))) BossSpecialMove = 4;
    else if (DungeonBossFamily == FName(TEXT("Glacial"))) BossSpecialMove = 5;
    else if (DungeonBossFamily == FName(TEXT("Storm"))) BossSpecialMove = 3;
    else if (DungeonBossFamily == FName(TEXT("Eclipse"))) BossSpecialMove = 1;
   }
   const int DragonFury=MoonfallLegacyDragons::UsesRecurringCombat(DragonProfileIndex,bRegionalBoss,!DivineBossId.IsNone())
      ?MoonfallLegacyDragons::FuryMove(DragonProfileIndex,AttackSequence):0;
   if(DragonFury>0)BossSpecialMove=DragonFury;
   // Later-phase bosses alternate fast opener and a readable delayed follow-up.
   const bool bComboFollowUp = bBoss && BossPhase >= 2 && Pattern == 1;
   CurrentWindup = Pattern == 0 ? 0.38f : (Pattern == 1 ? 0.85f : (Pattern == 2 ? 0.65f : 1.05f));
   CurrentAttackMultiplier = Pattern == 1 ? 1.8f : (Pattern == 2 ? 0.75f : (Pattern == 3 ? 2.25f : 1.f));
   CurrentAttackRangeMultiplier = Pattern == 2 ? 1.25f : (Pattern == 3 ? 1.4f : 1.f);
   if (bEliteAdaptiveSweep)
    CurrentWindup = FMath::Max(CurrentWindup, MoonfallEliteTactics::CounterSweepWindup);
   if (bBoss && BossPhase >= 2) {
    // Phase three alternates swift strikes with pronounced heavy tells.
    if (BossPhase == 3 && Pattern == 0) CurrentWindup *= 0.8f;
    else CurrentWindup *= 0.95f;
    CurrentAttackMultiplier *= BossPhase == 3 ? 1.2f : 1.1f;
   }
   if (BossSpecialMove == 1) {
    // Moon cleave: a broad deliberate sweeping strike.
    CurrentWindup = 1.15f;
    CurrentAttackMultiplier = 1.35f;
    CurrentAttackRangeMultiplier = 1.65f;
   } else if (BossSpecialMove == 2) {
    // Eclipse slam: a slower high-impact strike with pronounced recovery.
    CurrentWindup = 1.4f;
    CurrentAttackMultiplier = 2.5f;
    CurrentAttackRangeMultiplier = 1.3f;
   }
   if (BossSpecialMove == 3) { // Fast dash strike: narrower and readable.
    CurrentWindup = 0.85f; CurrentAttackMultiplier = 1.2f; CurrentAttackRangeMultiplier = 1.45f;
   } else if (BossSpecialMove == 4) { // Spinning sweep.
    CurrentWindup = 1.1f; CurrentAttackMultiplier = 1.0f; CurrentAttackRangeMultiplier = 1.8f;
   } else if (BossSpecialMove == 5) { // Aerial-style slam, grounded hit resolution.
    CurrentWindup = 1.5f; CurrentAttackMultiplier = 2.2f; CurrentAttackRangeMultiplier = 1.35f;
   }
   // Each phase uses its shared, progressively tighter divine attack cycle.
   // No new actors, timers, animation allocations or pathfinding queries.
   bDivineSignatureActive = false;
   bDivineAlternateGeometry = false;
   const bool bVoidReaper = DivineBossId == FName(TEXT("z_void_reaper"));
   const bool bEclipseQueen = DivineBossId == FName(TEXT("nyra_eclipse_queen"));
   if (bBoss && (bVoidReaper || bEclipseQueen) && AttackSequence % DivineSignatureInterval == 0) {
    bDivineSignatureActive = true;
    BossSpecialMove = 0;
    // Use the number of *resolved* signatures, not attempted windups.
    // First complete cast is the normal mark, the second is the alternate.
    bDivineAlternateGeometry = BossPhase >= 3 && DivineSignatureCastCount % 2 == 1;
    DivineSignatureCenter = bDivineAlternateGeometry
      ? (bVoidReaper ? GetActorLocation() : HeroPosition)
      : (bVoidReaper ? HeroPosition : GetActorLocation());
    DivineSignatureRadius = bDivineAlternateGeometry
      ? (bVoidReaper ? 440.f : 350.f)
      : (bVoidReaper ? 300.f : 410.f);
    CurrentWindup = BossPhase >= 3 ? 1.2f : 1.7f;
    CurrentAttackMultiplier = bVoidReaper ? 1.8f : 1.5f;
    CurrentAttackRangeMultiplier = 1.f;
    bComboSecondHitPending = false;
    ActiveDivineMoveId = bVoidReaper
      ? FName(bDivineAlternateGeometry ? TEXT("VoidCollapse") : TEXT("VoidJudgment"))
      : FName(bDivineAlternateGeometry ? TEXT("EclipseMark") : TEXT("EclipsePulse"));
   }
   if (!bDivineSignatureActive && bComboFollowUp && BossSpecialMove == 0) {
    CurrentWindup += 0.25f;
    bComboSecondHitPending = true;
   }
   LockedAttackDirection = Difference.GetSafeNormal2D();
   // Opt-in authored guardian tags. Divine Z/Nyra signatures are never replaced.
   ActiveGuardianFootprint = -1;
   if (bBoss && !bDivineSignatureActive && DivineBossId.IsNone()) {
    static const FName TraitTags[4] = {
     FName(TEXT("MoonfallGuardianMoonbound")), FName(TEXT("MoonfallGuardianEmber")),
     FName(TEXT("MoonfallGuardianVenom")), FName(TEXT("MoonfallGuardianEclipse"))
    };
    for (int32 Trait = 0; Trait < 4; ++Trait) {
     if (ActorHasTag(TraitTags[Trait])) { ActiveGuardianFootprint = Trait; break; }
    }
   }
   if (ActiveGuardianFootprint >= 0) {
    GuardianOrigin = GetActorLocation();
    GuardianTarget = HeroPosition;
    CurrentWindup = FMath::Max(CurrentWindup, 1.35f);
    CurrentAttackMultiplier = FMath::Min(CurrentAttackMultiplier, 1.6f);
    CurrentAttackRangeMultiplier = FMath::Max(CurrentAttackRangeMultiplier, 2.0f);
    bComboSecondHitPending = false;
    BossSpecialMove = 0;
   }
   if (bRangedCombatRole) {
    // Physical arrows and arcane bolts have distinct, readable windups.
    CurrentWindup=FMath::Max(CurrentWindup,
      MoonfallPackTactics::RangedProjectileWindup(bCasterCombatRole));
    CurrentAttackMultiplier=FMath::Min(CurrentAttackMultiplier,bCasterCombatRole?1.f:1.1f);
    CurrentAttackRangeMultiplier=1.f;
    bComboSecondHitPending=false;
    BossSpecialMove=0;
   }
   // Every fourth ordinary attack can use a role-specific readable strike.
   // Preserve elite, boss and authored practice/aquatic attack schedules.
   const auto Special=MoonfallPackTactics::SpecializedStrike(TacticalPersonality,AttackSequence,
       !bBoss&&!bElite&&!bSanctuaryPractice&&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))),
       bRangedCombatRole,bCasterCombatRole);
   if(Special.Kind>0){
    CurrentWindup=FMath::Max(CurrentWindup,Special.Windup);
    CurrentAttackMultiplier=Special.Damage;
    CurrentAttackRangeMultiplier=Special.Range;
   }
   if (bSanctuaryPractice) {
    // Allow new players to read and react to the existing visual tell.
    CurrentWindup = MoonfallPracticeAI::ReadableWindup(CurrentWindup, AttackSequence);
    CurrentAttackMultiplier = FMath::Min(CurrentAttackMultiplier, 1.f);
    CurrentAttackRangeMultiplier = FMath::Min(CurrentAttackRangeMultiplier, 1.f);
   }
   bCompanionAttackCommitted=false;LockedCompanionTarget.Reset();
   if(!bBoss&&!bElite&&!bSanctuaryPractice&&!bRangedCombatRole){
    if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>()){
     if(auto* Target=Mode->SelectCompanionCounterTarget(Hero,this,Now,AttackRange*CurrentAttackRangeMultiplier)){
      LockedCompanionTarget=Target;bCompanionAttackCommitted=true;
      LockedAttackDirection=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
      SetActorRotation(FRotator(0.f,LockedAttackDirection.Rotation().Yaw,0.f));
      bComboSecondHitPending=false;
     }
    }
   }
   // Only the actual basic attack consumes its bag entry or learned response.
   // Authored specials, divine signatures and ranged/guardian overrides do not.
   if(bBoss&&!bDivineSignatureActive&&BossSpecialMove==0&&ActiveGuardianFootprint<0
       &&!bRangedCombatRole&&!bSanctuaryPractice){
    MoonfallBossPhase::CommitBasic(BossBasicBag,Pattern);
    LastBossAttackPattern=Pattern;
    if(bBossLearnedPattern)LearnedDefense.Consume(Now);
   }
   // Snapshot weakness at commitment; do not change a published attack tell.
   CurrentAttackMultiplier*=MoonfallSpellBook::WeakenScale(ElementDebuffs,Now,bDebuffEligible);
   CommittedSwordAngle = bElite && !bBoss && !bSanctuaryPractice && !bCompanionAttackCommitted
     ? MoonfallOmniattack::EnemyAngle(Pattern) : -1;
   WindupEndsAt = Now + CurrentWindup;
   UMoonfallSfxSubsystem::Emit(this,bBoss?FName(TEXT("BossTell")):bRangedCombatRole?(bCasterCombatRole?FName(TEXT("CasterTell")):FName(TEXT("RangedTell"))):FName(TEXT("EnemyTell")),GetActorLocation());
   if(bRangedCombatRole){
    LockedRangedAimPoint=HeroPosition+FVector(0.f,0.f,55.f);
    if(!LockedRangedAimPoint.ContainsNaN()){
     OnRangedAttackTelegraphed(LockedRangedAimPoint,CurrentWindup,bCasterCombatRole);
     if(!IsValid(this)||IsActorBeingDestroyed())return;
    }
   } else LockedRangedAimPoint=FVector::ZeroVector;
   // A real visible attack commitment is a defensive assist opportunity,
   // even before the player lands their first strike. Practice foes excluded.
   if(!bBoss&&!bElite&&!bSanctuaryPractice&&bCanSeeHero&&!bCompanionAttackCommitted)
    if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
     Mode->ReportCompanionThreat(Hero,this,Now);
   if (bBoss) BossWarningEndTime = WindupEndsAt;
   if (bRegionalBoss) {
    // Stable readable move labels published only at warning startup.
    const TCHAR* AttackLabel = BossSpecialMove == 1 ? TEXT("MOON CLEAVE")
      : BossSpecialMove == 2 ? TEXT("HEAVY SLAM")
      : BossSpecialMove == 3 ? TEXT("DASH STRIKE")
      : BossSpecialMove == 4 ? TEXT("SPINNING SWEEP")
      : BossSpecialMove == 5 ? TEXT("SKYFALL SLAM")
      : Pattern == 0 ? TEXT("QUICK STRIKE")
      : Pattern == 1 ? TEXT("POWER STRIKE")
      : Pattern == 2 ? TEXT("WIDE SWEEP")
      : TEXT("CRUSH ATTACK");
    DungeonBossAttackLabel = FText::FromString(AttackLabel);
    if(DragonFury>0&&BossSpecialMove==DragonFury){
     MoonfallDragonAudio::Emit(this,FName(TEXT("DragonRoar")),DragonProfileId,DragonPopulationId);
     DungeonBossAttackLabel=FText::FromString(UTF8_TO_TCHAR(MoonfallLegacyDragons::FuryLabel(DragonProfileIndex,AttackSequence)));
    }
    if (ActiveGuardianFootprint >= 0) {
     DungeonBossAttackLabel = FText::FromString(UTF8_TO_TCHAR(
       MoonfallGuardianFootprint::Name(
        static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint))));
    }
    DungeonBossAttackWarningDuration = FMath::Clamp(CurrentWindup, 0.1f, 5.f);
    // Red is dodge-only. Blue sweeps are parryable; ordinary strikes
    // preserve the existing neutral guard and parry mechanics.
    bDungeonBossAttackDodgeOnly = BossSpecialMove == 2
      || BossSpecialMove == 3 || BossSpecialMove == 5;
   }
   if (ActiveGuardianFootprint >= 0) {
    OnDungeonBossAttackTelegraphed(FName(TEXT("Guardian")),
      FName(UTF8_TO_TCHAR(MoonfallGuardianFootprint::Name(
        static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint)))), CurrentWindup);
   }
   // Blueprint hooks run synchronously. Publish a fully initialized warning
   // clock before notifying the animation / accessible combat indicator.
   if (bDivineSignatureActive) {
    if(IsValid(CharacterRig)&&CharacterRig->bRigAvailable)CharacterRig->SetAnimationState(EMoonfallAnimationState::Attack,Now);
    OnDivineAttackTelegraphed(ActiveDivineMoveId, DivineSignatureCenter, DivineSignatureRadius, CurrentWindup);
   } else if (bRegionalBoss && BossSpecialMove >= 1 && BossSpecialMove <= 5) {
    const FName SpecialId = BossSpecialMove == 1 ? FName(TEXT("MoonCleave"))
      : BossSpecialMove == 2 ? FName(TEXT("EclipseSlam"))
      : BossSpecialMove == 3 ? FName(TEXT("DashStrike"))
      : BossSpecialMove == 4 ? FName(TEXT("SpinningSweep"))
      : FName(TEXT("SkyfallSlam"));
    OnDungeonBossAttackTelegraphed(DungeonBossFamily, SpecialId, CurrentWindup);
   }
  }
 }
}

bool AMoonfallEnemy::GetDragonTelegraph(float Now,FVector& Origin,FVector& Direction,float& Reach,int32& Shape,float& HalfAngle,float& HalfWidth,bool& bActive) const {
 using namespace MoonfallDragons;
 if(!Profile(DragonProfileId)||!FMath::IsFinite(Now)||!FMath::IsFinite(Health)||Health<=0.f||IsActorBeingDestroyed())return false;
 bActive=bDragonDiveActive||DragonBreathPulses>0;
 if(!bActive&&(!FMath::IsFinite(WindupEndsAt)||WindupEndsAt<=Now))return false;
 const auto* Move=BehaviorMove(DragonProfileId,static_cast<EFlightMode>(DragonCommittedMode),DragonCommittedSequence);
 if(!Move)return false;
 Origin=GetActorLocation();Direction=LockedAttackDirection;Reach=Move->Reach;HalfAngle=FMath::RadiansToDegrees(FMath::Acos(MoonfallDragonTactics::MeleeConeCos(DragonProfileId,DragonPopulationId,Move)));HalfWidth=0.f;Shape=static_cast<int32>(MoonfallDragonTactics::MeleeShape(DragonProfileId,DragonPopulationId,Move));
 if(Move==&Profile(DragonProfileId)->Breath){
  Origin=DragonBreathOrigin;Direction=DragonBreathDirection;
  const auto Breath=MoonfallDragonBreath::Individual(DragonProfileId,DragonPopulationId);
  if(Breath.Pulses<=0)return false;
  HalfAngle=FMath::RadiansToDegrees(FMath::Acos(Breath.ConeCos));
 }else if(DragonCommittedMode==static_cast<int32>(EFlightMode::Hovering)&&Move==&Profile(DragonProfileId)->Flight){
  Direction=(DragonDiveEnd-Origin).GetSafeNormal();Reach=float((DragonDiveEnd-Origin).Size());Shape=static_cast<int32>(EShape::Line);HalfWidth=MoonfallDragonTactics::DiveStyle(DragonProfileId,DragonPopulationId).HalfWidth;
 }else if(Shape==static_cast<int32>(EShape::Ring))Origin.Z=MoonfallDragonTactics::RingWarningZ(float(Origin.Z),float(DungeonHomePosition.Z),MoonfallDragonTactics::Temperament(DragonProfileId,DragonPopulationId)!=MoonfallDragonTactics::ETemperament::Baseline,false);
 else if(Move->Shape==EShape::Line)HalfWidth=MoonfallDragonTactics::LineHalfWidth;
 return !Origin.ContainsNaN()&&!Direction.ContainsNaN()&&FMath::IsFinite(Reach)&&Reach>0.f&&Reach<=2000.f;
}
