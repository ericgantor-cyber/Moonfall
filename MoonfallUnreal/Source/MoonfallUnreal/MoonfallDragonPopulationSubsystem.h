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
 static void RegisterRoost(AActor* Owner,int32 Region,const FVector& Location,bool bRequiresHunt);
 static bool ResolveRoost(UWorld* World,int32 Region,FVector& Location,bool& bRequiresHunt);
 virtual void Deinitialize() override;
private:
 struct FRoost {TWeakObjectPtr<AActor> Owner;FVector Location=FVector::ZeroVector;bool bRequiresHunt=false;};
 FRoost Roosts[MoonfallDragonPopulation::RegionCount];
};
