#include "MoonfallCustomPlayerAnimInstance.h"
#include "MoonfallHeroPawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Math/RotationMatrix.h"
#include "MoonfallPhysiquePolicy.h"

void UMoonfallCustomPlayerAnimInstance::ResetPhysiqueSnapshot()
{
 bCustomPhysiqueActive=false;
 PhysiqueUpperBody=PhysiqueCore=PhysiqueLegs=PhysiqueConditioning=0.f;
 GroundSpeed=GroundLocomotionBlend=0.f;
 SmoothedGroundLocomotionBlend=0.f;
 SnapshotOwner.Reset();
 SnapshotBody.Reset();
 bGrounded=bFalling=bSwimming=false;
 VerticalSpeed=AirborneSeconds=LandingBlend=0.f;
 bJustLanded=false;
 LandingPoseWeight=MoveForwardBlend=MoveRightBlend=0.f;
 bHasWalkableTerrain=false;
 TerrainNormal=FVector::UpVector;
 TerrainSlopeDegrees=0.f;
 TerrainForwardGrade=TerrainRightGrade=0.f;
}

void UMoonfallCustomPlayerAnimInstance::UpdatePhysiqueSnapshot(float DeltaSeconds)
{
 APawn* Owner=TryGetPawnOwner();
 const USkeletalMeshComponent* Body=GetSkelMeshComponent();
 USkeletalMesh* BodyAsset=IsValid(Body)?Body->GetSkeletalMeshAsset():nullptr;
 const bool bSameOwner=bCustomPhysiqueActive&&Owner&&SnapshotOwner.Get()==Owner
     &&IsValid(BodyAsset)&&SnapshotBody.Get()==BodyAsset;
 const bool bContinuousGround=bSameOwner&&bGrounded;
 const bool bPreviouslyFalling=bSameOwner&&bFalling;
 const float PreviousBlend=SmoothedGroundLocomotionBlend;
 const float PreviousLandingPose=LandingPoseWeight;
 const float PreviousVerticalSpeed=VerticalSpeed,PreviousAirborneSeconds=AirborneSeconds;
 ResetPhysiqueSnapshot();
 const AMoonfallHeroPawn* Hero=Cast<AMoonfallHeroPawn>(Owner);
 // Never feed a preview, accessory, or unrelated character animation graph.
 if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||GetSkelMeshComponent()!=Hero->GetMesh()
     ||!Hero->HasPlayerPhysiqueVisuals())return;
 bCustomPhysiqueActive=Hero->GetPlayerPhysiquePresentation(
  PhysiqueUpperBody,PhysiqueCore,PhysiqueLegs,PhysiqueConditioning);
 if(!bCustomPhysiqueActive)return;
 const UCharacterMovementComponent* Movement=Hero->GetCharacterMovement();
 if(!IsValid(Movement))return;
 const FVector Velocity=Hero->GetVelocity();
 const double Speed=Velocity.Size2D();
 if(Velocity.ContainsNaN()||!FMath::IsFinite(Speed)||!FMath::IsFinite(Velocity.Z))return;
 bGrounded=Movement->IsMovingOnGround();
 bFalling=Movement->IsFalling();
 bSwimming=Movement->IsSwimming();
 SnapshotOwner=Owner;
 SnapshotBody=BodyAsset;
 VerticalSpeed=static_cast<float>(FMath::Clamp(Velocity.Z,-100000.0,100000.0));
 if(bFalling&&!bSwimming)
  AirborneSeconds=MoonfallPhysique::AirborneTime(bPreviouslyFalling?PreviousAirborneSeconds:0.f,DeltaSeconds);
 bJustLanded=bPreviouslyFalling&&bGrounded&&!bSwimming;
 if(bJustLanded)LandingBlend=MoonfallPhysique::LandingIntensity(PreviousVerticalSpeed);
 if(bGrounded&&!bSwimming)
  LandingPoseWeight=bJustLanded?LandingBlend:(bContinuousGround
      ?MoonfallPhysique::ReleaseLanding(PreviousLandingPose,DeltaSeconds):0.f);
 const FRotator ActorRotation=Hero->GetActorRotation();
 if(ActorRotation.ContainsNaN())return;
 const FRotationMatrix Heading(FRotator(0.0,ActorRotation.Yaw,0.0));
 const FVector Forward=Heading.GetUnitAxis(EAxis::X),Right=Heading.GetUnitAxis(EAxis::Y);
 if(bGrounded||bSwimming){
  const auto Direction=MoonfallPhysique::DirectionalBlend(
      FVector::DotProduct(Velocity,Forward),FVector::DotProduct(Velocity,Right),
      bSwimming?Movement->MaxSwimSpeed:RunReferenceSpeed);
  MoveForwardBlend=Direction.Forward;
  MoveRightBlend=Direction.Right;
 }
 if(!bGrounded)return;
 // Reuse CharacterMovement's cached floor contact: no additional scene traces,
 // allocations, or changes to the character capsule or movement state.
 if(bEnableTerrainSnapshot&&!bSwimming&&Movement->CurrentFloor.IsWalkableFloor()
     &&Movement->CurrentFloor.HitResult.IsValidBlockingHit()){
  const FVector Normal=Movement->CurrentFloor.HitResult.ImpactNormal;
  if(!Normal.ContainsNaN()){
   const FVector Unit=Normal.GetSafeNormal();
   if(!Unit.ContainsNaN()&&Unit.Z>0.0&&Unit.IsNormalized()){
    TerrainNormal=Unit;
    TerrainSlopeDegrees=static_cast<float>(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Unit.Z,0.0,1.0))));
    TerrainForwardGrade=MoonfallPhysique::TerrainGrade(FVector::DotProduct(Unit,Forward),Unit.Z);
    TerrainRightGrade=MoonfallPhysique::TerrainGrade(FVector::DotProduct(Unit,Right),Unit.Z);
    bHasWalkableTerrain=true;
   }
  }
 }
 GroundSpeed=static_cast<float>(FMath::Min(Speed,100000.0));
 GroundLocomotionBlend=MoonfallPhysique::GroundBlend(GroundSpeed,WalkReferenceSpeed,RunReferenceSpeed);
 SmoothedGroundLocomotionBlend=bContinuousGround
     ?MoonfallPhysique::SmoothGroundBlend(PreviousBlend,GroundLocomotionBlend,DeltaSeconds)
     :GroundLocomotionBlend;
}

void UMoonfallCustomPlayerAnimInstance::NativeInitializeAnimation()
{
 Super::NativeInitializeAnimation();
 ResetPhysiqueSnapshot();
 UpdatePhysiqueSnapshot(0.f);
}

void UMoonfallCustomPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
 Super::NativeUpdateAnimation(DeltaSeconds);
 UpdatePhysiqueSnapshot(DeltaSeconds);
}

void UMoonfallCustomPlayerAnimInstance::NativeUninitializeAnimation()
{
 ResetPhysiqueSnapshot();
 Super::NativeUninitializeAnimation();
}
