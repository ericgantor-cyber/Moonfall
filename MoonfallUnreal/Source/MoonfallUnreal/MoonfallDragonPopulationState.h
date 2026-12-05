#pragma once
#include "CoreMinimal.h"
#include "MoonfallDragonPopulation.h"
class UWorld;
// Separate expedition-wide save, never modifies a campaign character slot.
struct FMoonfallDragonPopulationState {
 MoonfallDragonPopulation::FDefeats Defeats;
 bool bLoaded=false,bPersistent=false,bBlocked=false,bDirty=false;
 int64 Sequence=0;
 void Load(UWorld* World);
 bool Record(int32 Id);
 bool Flush();
};
