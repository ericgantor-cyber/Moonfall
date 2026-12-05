#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MoonfallDragonPopulationState.h"
#include "MoonfallDragonPopulationSubsystem.generated.h"

UCLASS()
class MOONFALLUNREAL_API UMoonfallDragonPopulationSubsystem : public UWorldSubsystem {
 GENERATED_BODY()
public:
 FMoonfallDragonPopulationState State;
 static FMoonfallDragonPopulationState* GetState(UWorld* World);
 virtual void Deinitialize() override;
};
