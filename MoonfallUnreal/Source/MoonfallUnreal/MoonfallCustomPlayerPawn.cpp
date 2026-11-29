#include "MoonfallCustomPlayerPawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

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
