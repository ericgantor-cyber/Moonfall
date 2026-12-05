#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MoonfallDragonPopulationSave.generated.h"

UCLASS()
class MOONFALLUNREAL_API UMoonfallDragonPopulationSave : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY() int32 Version=1;
 UPROPERTY() int64 Sequence=0;
 UPROPERTY() TArray<int32> DefeatedIds;
};
