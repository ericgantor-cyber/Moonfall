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
  return;
 }
 if(!IsValid(ConfiguredCustomBody)||Body->GetAnimInstance())return;
 if(!AssignCustomPlayerPhysiqueBody(ConfiguredCustomBody))
  UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player body was not assigned; verify the authored rig and four physique morphs."));
}
