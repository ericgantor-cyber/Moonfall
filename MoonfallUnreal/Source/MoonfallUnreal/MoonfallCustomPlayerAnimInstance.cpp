#include "MoonfallCustomPlayerAnimInstance.h"
#include "MoonfallHeroPawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MoonfallPhysiquePolicy.h"

void UMoonfallCustomPlayerAnimInstance::ResetPhysiqueSnapshot()
{
 bCustomPhysiqueActive=false;
 PhysiqueUpperBody=PhysiqueCore=PhysiqueLegs=PhysiqueConditioning=0.f;
 GroundSpeed=GroundLocomotionBlend=0.f;
 bGrounded=bFalling=bSwimming=false;
}

void UMoonfallCustomPlayerAnimInstance::UpdatePhysiqueSnapshot()
{
 ResetPhysiqueSnapshot();
 const AMoonfallHeroPawn* Hero=Cast<AMoonfallHeroPawn>(TryGetPawnOwner());
 // Never feed a preview, accessory, or unrelated character animation graph.
 if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||GetSkelMeshComponent()!=Hero->GetMesh()
     ||!Hero->HasPlayerPhysiqueVisuals())return;
 bCustomPhysiqueActive=Hero->GetPlayerPhysiquePresentation(
  PhysiqueUpperBody,PhysiqueCore,PhysiqueLegs,PhysiqueConditioning);
 if(!bCustomPhysiqueActive)return;
 const UCharacterMovementComponent* Movement=Hero->GetCharacterMovement();
 if(!IsValid(Movement))return;
 bGrounded=Movement->IsMovingOnGround();
 bFalling=Movement->IsFalling();
 bSwimming=Movement->IsSwimming();
 if(!bGrounded)return;
 const FVector Velocity=Hero->GetVelocity();
 const double Speed=Velocity.Size2D();
 if(Velocity.ContainsNaN()||!FMath::IsFinite(Speed))return;
 GroundSpeed=static_cast<float>(FMath::Min(Speed,100000.0));
 GroundLocomotionBlend=MoonfallPhysique::GroundBlend(GroundSpeed,WalkReferenceSpeed,RunReferenceSpeed);
}

void UMoonfallCustomPlayerAnimInstance::NativeInitializeAnimation()
{
 Super::NativeInitializeAnimation();
 UpdatePhysiqueSnapshot();
}

void UMoonfallCustomPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
 Super::NativeUpdateAnimation(DeltaSeconds);
 UpdatePhysiqueSnapshot();
}

void UMoonfallCustomPlayerAnimInstance::NativeUninitializeAnimation()
{
 ResetPhysiqueSnapshot();
 Super::NativeUninitializeAnimation();
}
