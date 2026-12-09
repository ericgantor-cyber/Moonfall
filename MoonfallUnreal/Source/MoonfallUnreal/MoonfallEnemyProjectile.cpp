#include "MoonfallEnemyProjectile.h"
#include "MoonfallEnemy.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallAttackOutcome.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

AMoonfallEnemyProjectile::AMoonfallEnemyProjectile()
{
 Collision=CreateDefaultSubobject<USphereComponent>(TEXT("ProjectileCollision"));
 SetRootComponent(Collision);
 Collision->InitSphereRadius(16.f);
 Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Collision->SetCollisionObjectType(ECC_WorldDynamic);
 Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
 Collision->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
 Collision->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
 // Pawns overlap the projectile so enemy bodies do not intercept shots.
 // The player is resolved explicitly in the overlap callback.
 Collision->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
 Collision->SetGenerateOverlapEvents(true);
 Collision->SetCanEverAffectNavigation(false);
 Collision->OnComponentBeginOverlap.AddDynamic(this,&AMoonfallEnemyProjectile::HandleBeginOverlap);
 Collision->OnComponentHit.AddDynamic(this,&AMoonfallEnemyProjectile::HandleComponentHit);

 Visual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileVisual"));
 Visual->SetupAttachment(Collision);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(
   TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 if(Sphere.Succeeded()) Visual->SetStaticMesh(Sphere.Object);
 Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Visual->SetCollisionResponseToAllChannels(ECR_Ignore);
 Visual->SetCastShadow(false);
 Visual->SetCanEverAffectNavigation(false);
 Visual->SetRelativeScale3D(FVector(0.3f));

 ArcaneGlow=CreateDefaultSubobject<UPointLightComponent>(TEXT("ArcaneGlow"));
 ArcaneGlow->SetupAttachment(Collision);
 ArcaneGlow->SetMobility(EComponentMobility::Movable);
 ArcaneGlow->SetIntensity(950.f);
 ArcaneGlow->SetAttenuationRadius(220.f);
 ArcaneGlow->SetLightColor(FLinearColor(0.12f,0.48f,1.f));
 ArcaneGlow->SetCastShadows(false);
 ArcaneGlow->SetVisibility(false);

 ProjectileMovement=CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
 ProjectileMovement->SetUpdatedComponent(Collision);
 ProjectileMovement->InitialSpeed=850.f;
 ProjectileMovement->MaxSpeed=850.f;
 ProjectileMovement->ProjectileGravityScale=0.f;
 ProjectileMovement->bRotationFollowsVelocity=true;
 ProjectileMovement->bShouldBounce=false;
 ProjectileMovement->bSweepCollision=true;
 ProjectileMovement->bForceSubStepping=true;
 ProjectileMovement->MaxSimulationTimeStep=0.05f;
 ProjectileMovement->MaxSimulationIterations=4;
 ProjectileMovement->OnProjectileStop.AddDynamic(this,&AMoonfallEnemyProjectile::HandleProjectileStop);

 PrimaryActorTick.bCanEverTick=false;
 InitialLifeSpan=3.5f;
}

void AMoonfallEnemyProjectile::Initialize(AMoonfallEnemy* InSourceEnemy,AMoonfallHeroPawn* TargetHero,float InDamage,
 const FVector& Direction,float Speed,bool bSpellcaster)
{
 if(!HasAuthority()||IsActorBeingDestroyed()||bResolved||SourceEnemy.IsValid()||HasActorBegunPlay()||!GetWorld()
    ||!IsValid(Collision)||!IsValid(ProjectileMovement)||!IsValid(Visual)||!IsValid(ArcaneGlow)
    ||!IsValid(TargetHero)||TargetHero->IsActorBeingDestroyed()||!TargetHero->IsPlayerControlled()||TargetHero->GetWorld()!=GetWorld()
    ||!IsValid(TargetHero->GetController())||UGameplayStatics::GetPlayerPawn(this,0)!=TargetHero
    ||!FMath::IsFinite(TargetHero->Health)||TargetHero->Health<=0.f
    ||!IsValid(InSourceEnemy)||InSourceEnemy->GetWorld()!=GetWorld()||InSourceEnemy->IsActorBeingDestroyed()
    ||!FMath::IsFinite(InSourceEnemy->Health)||InSourceEnemy->Health<=0.f||!InSourceEnemy->HasLiveEncounterParent()
    ||!FMath::IsFinite(InDamage)||InDamage<=0.f||Direction.ContainsNaN()
    ||Direction.IsNearlyZero()||!FMath::IsFinite(Speed)||Speed<300.f||Speed>1400.f){
  Destroy();
  return;
 }
 const FVector SafeDirection=Direction.GetSafeNormal();
 if(SafeDirection.ContainsNaN()||SafeDirection.IsNearlyZero()){Destroy();return;}
 SourceEnemy=InSourceEnemy;
 IntendedHero=TargetHero;
 IntendedController=TargetHero->GetController();
 IntendedCombatEpoch=TargetHero->GetCombatLifecycleEpoch();
 if(!TargetHero->IsCombatLifecycleCurrent(IntendedCombatEpoch)){Destroy();return;}
 FlightDirection=SafeDirection;
 SetOwner(InSourceEnemy);
 if(!IsValid(this)||IsActorBeingDestroyed()||bResolved)return;
 if(!IsValid(Collision)||!SourceEnemy.IsValid()||!IntendedHero.IsValid()){Destroy();return;}
 Collision->IgnoreActorWhenMoving(InSourceEnemy,true);
 Damage=FMath::Clamp(InDamage,1.f,1000.f);
 SetActorRotation(SafeDirection.Rotation());
 if(!IsValid(this)||IsActorBeingDestroyed()||bResolved)return;
 if(!IsValid(ProjectileMovement)||!IsValid(Visual)||!IsValid(ArcaneGlow)
     ||!SourceEnemy.IsValid()||!IntendedHero.IsValid()){Destroy();return;}
 ProjectileMovement->InitialSpeed=Speed;
 ProjectileMovement->MaxSpeed=Speed;
 ProjectileMovement->Velocity=SafeDirection*Speed;
 Visual->SetRelativeScale3D(bSpellcaster?FVector(0.38f):FVector(0.48f,0.12f,0.12f));
 ArcaneGlow->SetVisibility(bSpellcaster);
}

void AMoonfallEnemyProjectile::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent,
 AActor* OtherActor,UPrimitiveComponent* OtherComponent,int32 OtherBodyIndex,bool bFromSweep,
 const FHitResult& SweepResult)
{
 if(bResolved||!HasAuthority()||IsActorBeingDestroyed()||
    !IsValid(Collision)||OverlappedComponent!=Collision||!IsValid(OtherActor))return;
 // Only the body capsule represents a player hit, not attached weapon meshes.
 if(auto* Hero=IntendedHero.Get();OtherActor==Hero&&OtherComponent==Hero->GetCapsuleComponent())
  ResolveHeroImpact(OtherActor);
}

void AMoonfallEnemyProjectile::HandleComponentHit(UPrimitiveComponent* HitComponent,
 AActor* OtherActor,UPrimitiveComponent* OtherComponent,FVector NormalImpulse,
 const FHitResult& Hit)
{
 if(bResolved||!HasAuthority()||IsActorBeingDestroyed()||
    !IsValid(Collision)||HitComponent!=Collision||!Hit.bBlockingHit)return;
 // Only the intended player can take damage. A blocking hit must retire
 // the projectile even when that player is no longer a valid target.
 if(IsValid(OtherActor)&&OtherActor==IntendedHero.Get()){
  if(auto* Hero=IntendedHero.Get();OtherComponent==Hero->GetCapsuleComponent())
   ResolveHeroImpact(OtherActor);
  if(!IsValid(this)||IsActorBeingDestroyed()||bResolved)return;
 }
 // Claim resolution before any authored callback; hit and stop can report
 // the same blocking collision. Player attachments retire silently.
 bResolved=true;
 if((!OtherActor||OtherActor!=IntendedHero.Get())&&OtherActor!=SourceEnemy.Get()
     &&!Hit.ImpactPoint.ContainsNaN()&&!Hit.ImpactNormal.ContainsNaN()
     &&!Hit.ImpactNormal.IsNearlyZero()&&CanPublishFlightFeedback()){
  OnProjectileBlocked(Hit.ImpactPoint,Hit.ImpactNormal);
  if(CanPublishFlightFeedback())
   if(auto* Viewer=IntendedHero.Get();IsValid(Viewer))Viewer->TryPlayEnemyContactFeedback(FName(TEXT("Cover")),Hit.ImpactPoint);
 }
 if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
}

void AMoonfallEnemyProjectile::HandleProjectileStop(const FHitResult& Hit)
{
 if(bResolved||!HasAuthority()||IsActorBeingDestroyed())return;
 // Movement stops are not a second damage route. Reuse the collision
 // resolver when the sweep reports a blocking contact.
 if(Hit.bBlockingHit&&IsValid(Collision)){
  HandleComponentHit(Collision,Hit.GetActor(),Hit.GetComponent(),FVector::ZeroVector,Hit);
  return;
 }
 bResolved=true;
 if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
}

bool AMoonfallEnemyProjectile::CanPublishFlightFeedback() const
{
 if(!IsValid(this)||IsActorBeingDestroyed()||!HasAuthority()||!GetWorld()
     ||GetWorld()->IsPaused()||GetNetMode()==NM_DedicatedServer
     ||FlightDirection.ContainsNaN()||FlightDirection.IsNearlyZero())return false;
 const auto* Source=SourceEnemy.Get();
 const auto* Hero=IntendedHero.Get();
 return IsValid(Source)&&!Source->IsActorBeingDestroyed()&&Source->GetWorld()==GetWorld()
     &&FMath::IsFinite(Source->Health)&&Source->Health>0.f&&Source->HasLiveEncounterParent()
     &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->GetWorld()==GetWorld()
     &&Hero->IsPlayerControlled()&&IntendedController.IsValid()
     &&Hero->GetController()==IntendedController.Get()&&UGameplayStatics::GetPlayerPawn(this,0)==Hero
     &&Hero->IsCombatLifecycleCurrent(IntendedCombatEpoch)
     &&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f;
}

void AMoonfallEnemyProjectile::ResolveHeroImpact(AActor* OtherActor)
{
 if(bResolved||!HasAuthority()||IsActorBeingDestroyed()||!GetWorld())return;
 AMoonfallHeroPawn* Hero=Cast<AMoonfallHeroPawn>(OtherActor);
 if(Hero!=IntendedHero.Get())return;
 if(!IsValid(Hero)||Hero->GetWorld()!=GetWorld()||!Hero->IsPlayerControlled()||Hero->IsActorBeingDestroyed()
    ||!IntendedController.IsValid()||Hero->GetController()!=IntendedController.Get()
    ||!Hero->IsCombatLifecycleCurrent(IntendedCombatEpoch)
    ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero||GetWorld()->IsPaused()
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f){
  // Only retire a shot on its intended target, never on unrelated pawns.
  bResolved=true;
  Destroy();
  return;
 }
 bResolved=true;
 AMoonfallEnemy* Enemy=SourceEnemy.Get();
 if(!IsValid(Enemy)||Enemy->GetWorld()!=GetWorld()||Enemy->IsActorBeingDestroyed()
    ||!FMath::IsFinite(Enemy->Health)||Enemy->Health<=0.f||!Enemy->HasLiveEncounterParent()){
  Destroy();
  return;
 }
 const FVector ImpactPoint=GetActorLocation();
 if(ImpactPoint.ContainsNaN()||FlightDirection.ContainsNaN()||FlightDirection.IsNearlyZero()
    ||!FMath::IsFinite(Damage)||Damage<=0.f){Destroy();return;}
 // Damage and presentation events may synchronously destroy or detach actors.
 // Reacquire the weak source before each notification, not just once per hit.
 const TWeakObjectPtr<UWorld> ImpactWorld=GetWorld();
 const auto LiveSource=[this,&ImpactWorld]() -> AMoonfallEnemy* {
  if(!IsValid(this)||IsActorBeingDestroyed()||!ImpactWorld.IsValid()||GetWorld()!=ImpactWorld.Get())return nullptr;
  auto* Source=SourceEnemy.Get();
  return IsValid(Source)&&!Source->IsActorBeingDestroyed()&&Source->GetWorld()==ImpactWorld.Get()
      &&FMath::IsFinite(Source->Health)&&Source->Health>0.f&&Source->HasLiveEncounterParent()?Source:nullptr;
 };
 // A dodge reward can synchronously invoke physique presentation callbacks.
 // Revalidate the intended hero and source before any further combat effect.
 const auto LiveTarget=[this,&ImpactWorld,Hero](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&ImpactWorld.IsValid()
      &&GetWorld()==ImpactWorld.Get()&&IntendedHero.Get()==Hero
      &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()
      &&Hero->GetWorld()==ImpactWorld.Get()&&Hero->IsPlayerControlled()
      &&IntendedController.IsValid()&&Hero->GetController()==IntendedController.Get()
      &&UGameplayStatics::GetPlayerPawn(this,0)==Hero&&!ImpactWorld->IsPaused()
      &&Hero->IsCombatLifecycleCurrent(IntendedCombatEpoch)
      &&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f;
 };
 const bool bDodged=Hero->TryRewardPerfectDodge();
 if(!IsValid(this)||IsActorBeingDestroyed()||!ImpactWorld.IsValid()||GetWorld()!=ImpactWorld.Get())return;
 if(!LiveTarget()||!LiveSource()){Destroy();return;}
 if(bDodged){
  if(auto* Source=LiveSource())Source->NotifyRangedProjectileCountered(true);
  if(auto* Source=LiveSource())Source->OnRangedProjectileResolved(false,true);
  if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=ImpactWorld.Get())return;
  OnProjectileImpact(ImpactPoint,false,true);
  if(IsValid(this)&&!IsActorBeingDestroyed()&&ImpactWorld.IsValid()&&GetWorld()==ImpactWorld.Get()
      &&GetNetMode()!=NM_DedicatedServer)
   OnProjectileContactResolved(FName(TEXT("Dodge")),0.f,ImpactPoint);
  if(CanPublishFlightFeedback())
   if(auto* Viewer=IntendedHero.Get();IsValid(Viewer))Viewer->TryPlayEnemyContactFeedback(FName(TEXT("Dodge")),ImpactPoint);
  if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
  return;
 }
 // Guard facing is measured against the incoming flight direction, not
 // a contact point that may be inside or beyond the player's body capsule.
 const FVector DamageSource=Hero->GetActorLocation()-FlightDirection*100.f;
 if(DamageSource.ContainsNaN()){Destroy();return;}
 float ActualDamage=0.f;
 FName GuardFeedback=NAME_None;
 const bool bParried=Hero->ApplyMoonfallDamageFromMeasured(Damage,DamageSource,ActualDamage,false,0,&GuardFeedback);
 // A restore during the damage callback invalidates this flight, even if the same pawn survives.
 if(!IsValid(this)||IsActorBeingDestroyed())return;
 if(!IsValid(Hero)||!Hero->IsCombatLifecycleCurrent(IntendedCombatEpoch)){Destroy();return;}
 ActualDamage=MoonfallAttackOutcome::FiniteHealthLoss(ActualDamage);
 const auto Outcome=MoonfallAttackOutcome::Classify(true,bParried,false,ActualDamage);
 if(auto* Source=LiveSource()){
  if(bParried)Source->NotifyRangedProjectileCountered(false);
  else if(MoonfallAttackOutcome::MayPlayHitSound(Outcome))Source->OnEnemyAttack();
 }
 if(auto* Source=LiveSource())Source->OnRangedProjectileResolved(bParried,false);
 if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=ImpactWorld.Get())return;
 OnProjectileImpact(ImpactPoint,bParried,false);
 if(IsValid(this)&&!IsActorBeingDestroyed()&&ImpactWorld.IsValid()&&GetWorld()==ImpactWorld.Get()
     &&GetNetMode()!=NM_DedicatedServer)
  OnProjectileContactResolved(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::PresentationName(Outcome))),
      Outcome==MoonfallAttackOutcome::EResult::Hit?ActualDamage:0.f,ImpactPoint);
 if(CanPublishFlightFeedback())
  if(auto* Viewer=IntendedHero.Get();IsValid(Viewer))
   Viewer->TryPlayEnemyContactFeedback(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::PresentationName(Outcome))),ImpactPoint,false,0,GuardFeedback);
 if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
}

void AMoonfallEnemyProjectile::LifeSpanExpired()
{
 if(!bResolved&&HasAuthority()&&!IsActorBeingDestroyed()){
  bResolved=true;
  const FVector EndPoint=GetActorLocation();
  if(!EndPoint.ContainsNaN()&&CanPublishFlightFeedback())OnProjectileExpired(EndPoint);
  if(!EndPoint.ContainsNaN()&&CanPublishFlightFeedback())
   if(auto* Viewer=IntendedHero.Get();IsValid(Viewer))Viewer->TryPlayEnemyContactFeedback(FName(TEXT("Miss")),EndPoint);
 }
 if(IsValid(this)&&!IsActorBeingDestroyed())Super::LifeSpanExpired();
}
