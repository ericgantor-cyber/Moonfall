#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MoonfallEnemy.h"
#include "MoonfallDivineAnimInstance.generated.h"

// Opt-in parent for authored divine animation Blueprints. It never changes
// animation mode, skeleton, root motion, mesh, or gameplay state.
UCLASS(Blueprintable, Transient)
class MOONFALLUNREAL_API UMoonfallDivineAnimInstance : public UAnimInstance
{
 GENERATED_BODY()
public:
 // Read the copied values in the animation graph rather than querying
 // an enemy actor from worker-thread animation evaluation.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Divine|Presentation")
 FMoonfallDivinePoseSnapshot DivinePose;

 virtual void NativeInitializeAnimation() override;
 virtual void NativeUpdateAnimation(float DeltaSeconds) override;
 virtual void NativeUninitializeAnimation() override;
};
