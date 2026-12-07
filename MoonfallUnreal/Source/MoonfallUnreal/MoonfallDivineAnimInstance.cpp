#include "MoonfallDivineAnimInstance.h"
#include "MoonfallActorRigComponent.h"
#include "Components/SkeletalMeshComponent.h"

void UMoonfallDivineAnimInstance::NativeInitializeAnimation()
{
 Super::NativeInitializeAnimation();
 DivinePose = FMoonfallDivinePoseSnapshot{};
}

void UMoonfallDivineAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
 Super::NativeUpdateAnimation(DeltaSeconds);
 if (!IsInGameThread()) return;
 // Clear first: missing owners, mesh swaps and invalid rigs must never
 // retain the previous character's pose. No discovery or mutation here.
 DivinePose = FMoonfallDivinePoseSnapshot{};
 if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds < 0.f) return;
 const AMoonfallEnemy* Enemy = Cast<AMoonfallEnemy>(GetOwningActor());
 const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
 if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() ||
     !IsValid(Mesh) || Mesh->GetAnimInstance() != this ||
     !IsValid(Enemy->CharacterRig) || !Enemy->CharacterRig->IsCurrentRigMesh(Mesh))
  return;
 DivinePose = Enemy->GetDivinePoseSnapshot(false);
}

void UMoonfallDivineAnimInstance::NativeUninitializeAnimation()
{
 DivinePose = FMoonfallDivinePoseSnapshot{};
 Super::NativeUninitializeAnimation();
}
