#include "MoonfallCustomPlayerPawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MoonfallPhysiquePolicy.h"

AMoonfallCustomPlayerPawn::AMoonfallCustomPlayerPawn()
{
 Tags.AddUnique(FName(TEXT("Moonfall.CustomPlayer")));
 if (USkeletalMeshComponent* Body=GetMesh())
  Body->ComponentTags.AddUnique(FName(TEXT("Moonfall.CustomPlayerBody")));
}

void AMoonfallCustomPlayerPawn::PossessedBy(AController* NewController)
{
 Super::PossessedBy(NewController);
 if(!HasAuthority()||!HasCustomPlayerPhysique()||IsActorBeingDestroyed())return;
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body))return;
 // Never replace an authored body, even if it happens to share a skeleton.
 // The designer must choose the mesh in this subclass, not in the stock hero.
 if(IsValid(Body->GetSkeletalMeshAsset())){
  if(HasPlayerPhysiqueVisuals())RefreshPlayerPhysique();
  else UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player is using an authored body without compatible physique morphs; the body was preserved."));
  return;
 }
 // Fail visibly for an explicitly selected but incomplete custom pawn.
 if(!IsValid(ConfiguredCustomBody))
  UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player has no authored skeletal body; configure the custom pawn Blueprint."));
 else if(Body->GetAnimInstance())
  UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player body assignment blocked by an existing animation instance; author a compatible mesh and animation rig together."));
 if(!IsValid(ConfiguredCustomBody)||Body->GetAnimInstance())return;
 if(!AssignCustomPlayerPhysiqueBody(ConfiguredCustomBody))
  UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player body was not assigned; verify the authored rig and four physique morphs."));
}

void AMoonfallCustomPlayerPawn::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 if(!IsValid(ConfiguredPilotGroundBlendSpace)||!IsLocallyControlled()
     ||IsActorBeingDestroyed()||!HasPlayerPhysiqueVisuals())return;
 USkeletalMeshComponent* Body=GetMesh();
 const USkeletalMesh* Mesh=Body->GetSkeletalMeshAsset();
 if(!IsValid(Mesh)||!IsValid(Mesh->GetSkeleton())
     ||ConfiguredPilotGroundBlendSpace->GetSkeleton()!=Mesh->GetSkeleton())return;
 // Only drive the exact asset deliberately configured in single-node mode.
 // Never call PlayAnimation or change animation mode/class in this tick.
 UAnimSingleNodeInstance* Instance=Body->GetSingleNodeInstance();
 if(!IsValid(Instance)||Instance->GetCurrentAsset()!=ConfiguredPilotGroundBlendSpace.Get())return;
 const UCharacterMovementComponent* Movement=GetCharacterMovement();
 const FVector Velocity=GetVelocity();
 const double Speed=Velocity.Size2D();
 const float Blend=IsValid(Movement)&&Movement->IsMovingOnGround()
     &&!Velocity.ContainsNaN()&&FMath::IsFinite(Speed)
     ?MoonfallPhysique::GroundBlend(static_cast<float>(FMath::Min(Speed,100000.0)),600.f,870.f):0.f;
 Instance->SetBlendSpacePosition(FVector(Blend,0.f,0.f));
}
