#pragma once

#include "Animation/AnimInstance.h"
#include "MoonfallCustomPlayerAnimInstance.generated.h"

// Optional parent for authored custom-player Animation Blueprints.
// All pawn reads occur on the game thread; graph evaluation consumes copies.
UCLASS(Blueprintable, Transient)
class MOONFALLUNREAL_API UMoonfallCustomPlayerAnimInstance : public UAnimInstance
{
 GENERATED_BODY()
public:
 virtual void NativeInitializeAnimation() override;
 virtual void NativeUpdateAnimation(float DeltaSeconds) override;
 virtual void NativeUninitializeAnimation() override;

 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Physique")
 bool bCustomPhysiqueActive=false;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Physique")
 float PhysiqueUpperBody=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Physique")
 float PhysiqueCore=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Physique")
 float PhysiqueLegs=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Physique")
 float PhysiqueConditioning=0.f;
 // Ground locomotion blend coordinate: 0 idle, 1 walk, 2 run.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Locomotion", meta=(ClampMin="1.0"))
 float WalkReferenceSpeed=600.f;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Locomotion", meta=(ClampMin="2.0"))
 float RunReferenceSpeed=870.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float GroundSpeed=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float GroundLocomotionBlend=0.f;
 // Optional filtered coordinate for authored graphs; raw remains available.
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float SmoothedGroundLocomotionBlend=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 bool bGrounded=false;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 bool bFalling=false;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 bool bSwimming=false;
 // Game-thread snapshots for an authored jump/fall/landing state machine.
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float VerticalSpeed=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float AirborneSeconds=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 bool bJustLanded=false;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float LandingBlend=0.f;
 // Sustained, bounded landing pose weight; distinct from the one-update event.
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float LandingPoseWeight=0.f;
 // Actor-yaw-relative movement inputs for directional ground/swim graphs.
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float MoveForwardBlend=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Locomotion")
 float MoveRightBlend=0.f;
 // Opt-in terrain data from the movement component's existing floor query.
 // This is a floor-plane hint for authored graphs, not a per-foot IK solver.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Terrain")
 bool bEnableTerrainSnapshot=false;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Terrain")
 bool bHasWalkableTerrain=false;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Terrain")
 FVector TerrainNormal=FVector::UpVector;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Terrain")
 float TerrainSlopeDegrees=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Terrain")
 float TerrainForwardGrade=0.f;
 UPROPERTY(Transient, BlueprintReadOnly, Category="Moonfall|Terrain")
 float TerrainRightGrade=0.f;
private:
 void ResetPhysiqueSnapshot();
 void UpdatePhysiqueSnapshot(float DeltaSeconds);
 TWeakObjectPtr<APawn> SnapshotOwner;
 TWeakObjectPtr<USkeletalMesh> SnapshotBody;
};
