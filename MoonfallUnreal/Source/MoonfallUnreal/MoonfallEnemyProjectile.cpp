#include "MoonfallEnemyProjectile.h"
#include "MoonfallEnemy.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallAttackOutcome.h"
#include "Components/SphereComponent.h"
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
 SetOwner(InSourceEnemy);
 Collision->IgnoreActorWhenMoving(InSourceEnemy,true);
 Damage=FMath::Clamp(InDamage,1.f,1000.f);
 SetActorRotation(SafeDirection.Rotation());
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
  ResolveHeroImpact(OtherActor);
  if(!IsValid(this)||IsActorBeingDestroyed()||bResolved)return;
 }
 bResolved=true;
 // Retire the shot before publishing cover feedback; hit and stop callbacks
 // may both fire for the same collision.
 if(!Hit.ImpactPoint.ContainsNaN()&&!Hit.ImpactNormal.ContainsNaN()
     &&OtherActor!=IntendedHero.Get()){
  OnProjectileBlocked(Hit.ImpactPoint,Hit.ImpactNormal);
  if(!IsValid(this)||IsActorBeingDestroyed())return;
  if(auto* Enemy=SourceEnemy.Get();IsValid(Enemy)&&Enemy->HasLiveEncounterParent())
   Enemy->PublishAttackImpact(MoonfallAttackOutcome::EResult::Cover,FName(TEXT("Ranged")),0.f,&Hit.ImpactPoint);
 }
 if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
}

void AMoonfallEnemyProjectile::HandleProjectileStop(const FHitResult& Hit)
{
 if(bResolved||!HasAuthority()||IsActorBeingDestroyed())return;
 if(Hit.bBlockingHit&&IsValid(Collision)){
  HandleComponentHit(Collision,Hit.GetActor(),Hit.GetComponent(),FVector::ZeroVector,Hit);
  return;
 }
 bResolved=true;
 Destroy();
}

void AMoonfallEnemyProjectile::ResolveHeroImpact(AActor* OtherActor)
{
 if(bResolved||!HasAuthority()||IsActorBeingDestroyed()||!GetWorld())return;
 AMoonfallHeroPawn* Hero=Cast<AMoonfallHeroPawn>(OtherActor);
 if(Hero!=IntendedHero.Get())return;
 if(!IsValid(Hero)||Hero->GetWorld()!=GetWorld()||!Hero->IsPlayerControlled()||Hero->IsActorBeingDestroyed()
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f){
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
 if(ImpactPoint.ContainsNaN()){Destroy();return;}
 if(Hero->TryRewardPerfectDodge()){
  if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())Enemy->NotifyRangedProjectileCountered(true);
  if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())
   Enemy->OnRangedProjectileResolved(false,true);
  if(!IsValid(this)||IsActorBeingDestroyed())return;
  if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())
   Enemy->PublishAttackImpact(MoonfallAttackOutcome::EResult::Dodge,FName(TEXT("Ranged")),0.f,&ImpactPoint);
  if(!IsValid(this)||IsActorBeingDestroyed())return;
  OnProjectileImpact(ImpactPoint,false,true);
  if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
  return;
 }
 float ActualDamage=0.f;
 const bool bParried=Hero->ApplyMoonfallDamageFrom(Damage,ImpactPoint,&ActualDamage);
 const auto Outcome=MoonfallAttackOutcome::Classify(true,bParried,false,ActualDamage);
 if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed()){
  if(bParried)Enemy->NotifyRangedProjectileCountered(false);
  else if(MoonfallAttackOutcome::MayPlayHitSound(Outcome))Enemy->OnEnemyAttack();
 }
 if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())
  Enemy->OnRangedProjectileResolved(bParried,false);
 if(!IsValid(this)||IsActorBeingDestroyed())return;
 if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())
  Enemy->PublishAttackImpact(Outcome,FName(TEXT("Ranged")),ActualDamage,&ImpactPoint);
 if(!IsValid(this)||IsActorBeingDestroyed())return;
 OnProjectileImpact(ImpactPoint,bParried,false);
 if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
}

void AMoonfallEnemyProjectile::LifeSpanExpired()
{
 if(!bResolved&&HasAuthority()&&!IsActorBeingDestroyed()){
  bResolved=true;
  const FVector EndPoint=GetActorLocation();
  if(auto* Enemy=SourceEnemy.Get();IsValid(Enemy)&&Enemy->HasLiveEncounterParent())
   Enemy->PublishAttackImpact(MoonfallAttackOutcome::EResult::Miss,FName(TEXT("Ranged")),0.f,&EndPoint);
 }
 if(IsValid(this)&&!IsActorBeingDestroyed())Super::LifeSpanExpired();
}
