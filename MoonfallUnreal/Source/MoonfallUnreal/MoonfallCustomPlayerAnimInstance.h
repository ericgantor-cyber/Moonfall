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
private:
 void ResetPhysiqueSnapshot();
 void UpdatePhysiqueSnapshot();
};
