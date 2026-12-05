#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallDivineQuestStation.generated.h"
class AMoonfallHeroPawn;
// Author explicitly; no automatic overlaps, ticking, or reward grants.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallDivineQuestStation : public AActor
{
 GENERATED_BODY()
public:
 AMoonfallDivineQuestStation();
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Divine Quest") bool bQuestStationEnabled=false;
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Divine Quest", meta=(ClampMin="0",ClampMax="3")) int32 GodIndex=0;
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Divine Quest", meta=(ClampMin="0",ClampMax="5")) int32 EventIndex=0;
 UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Divine Quest", meta=(ClampMin="0",ClampMax="3")) int32 ChoiceIndex=0;
 UFUNCTION(BlueprintCallable, Category="Divine Quest") bool CompleteAuthoredInteraction(AMoonfallHeroPawn* Hero);
};
