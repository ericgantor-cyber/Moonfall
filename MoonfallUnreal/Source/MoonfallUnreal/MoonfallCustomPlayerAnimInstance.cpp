#include "MoonfallCustomPlayerAnimInstance.h"
#include "MoonfallHeroPawn.h"
#include "Components/SkeletalMeshComponent.h"

void UMoonfallCustomPlayerAnimInstance::ResetPhysiqueSnapshot()
{
 bCustomPhysiqueActive=false;
 PhysiqueUpperBody=PhysiqueCore=PhysiqueLegs=PhysiqueConditioning=0.f;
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
