#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallEnemyProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UProjectileMovementComponent;
class AMoonfallEnemy;
class AMoonfallHeroPawn;
class AController;

UCLASS()
class MOONFALLUNREAL_API AMoonfallEnemyProjectile : public AActor
{
 GENERATED_BODY()
public:
 AMoonfallEnemyProjectile();
 void Initialize(AMoonfallEnemy* SourceEnemy,AMoonfallHeroPawn* TargetHero,float InDamage,const FVector& Direction,
                 float Speed,bool bSpellcaster);
 UFUNCTION(BlueprintImplementableEvent,Category="Combat|Ranged")
 void OnProjectileImpact(FVector ImpactPoint,bool bParried,bool bPerfectDodge);
 // Outcome is Hit, Parry, Dodge or NoDamage; actual damage excludes nested hits.
 UFUNCTION(BlueprintImplementableEvent,Category="Combat|Ranged|Presentation")
 void OnProjectileContactResolved(FName Outcome,float ActualDamage,FVector ImpactPoint);
 // Cosmetic events only: neither cover nor expiry can deal player damage.
 UFUNCTION(BlueprintImplementableEvent,Category="Combat|Ranged|Presentation")
 void OnProjectileBlocked(FVector ImpactPoint,FVector ImpactNormal);
 UFUNCTION(BlueprintImplementableEvent,Category="Combat|Ranged|Presentation")
 void OnProjectileExpired(FVector EndPoint);
protected:
 virtual void LifeSpanExpired() override;
private:
 UPROPERTY(VisibleAnywhere,Category="Combat|Ranged")
 USphereComponent* Collision = nullptr;
 UPROPERTY(VisibleAnywhere,Category="Combat|Ranged")
 UStaticMeshComponent* Visual = nullptr;
 UPROPERTY(VisibleAnywhere,Category="Combat|Ranged")
 UPointLightComponent* ArcaneGlow = nullptr;
 UPROPERTY(VisibleAnywhere,Category="Combat|Ranged")
 UProjectileMovementComponent* ProjectileMovement = nullptr;
 TWeakObjectPtr<AMoonfallEnemy> SourceEnemy;
 TWeakObjectPtr<AMoonfallHeroPawn> IntendedHero;
 TWeakObjectPtr<AController> IntendedController;
 uint32 IntendedCombatEpoch=0;
 FVector FlightDirection=FVector::ZeroVector;
 float Damage = 1.f;
 bool bResolved = false;
 UFUNCTION()
 void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent,AActor* OtherActor,
   UPrimitiveComponent* OtherComponent,int32 OtherBodyIndex,bool bFromSweep,
   const FHitResult& SweepResult);
 UFUNCTION()
 void HandleComponentHit(UPrimitiveComponent* HitComponent,AActor* OtherActor,
   UPrimitiveComponent* OtherComponent,FVector NormalImpulse,const FHitResult& Hit);
 UFUNCTION()
 void HandleProjectileStop(const FHitResult& Hit);
 bool CanPublishFlightFeedback() const;
 void ResolveHeroImpact(AActor* OtherActor);
};
