#pragma once
#include "CoreMinimal.h"
#include "MoonfallDragonPopulation.h"
class UWorld;
// Separate expedition-wide save, never modifies a campaign character slot.
struct FMoonfallDragonPopulationState {
 MoonfallDragonPopulation::FDefeats Defeats;
 bool bLoaded=false,bPersistent=false,bBlocked=false,bDirty=false;
 int64 Sequence=0;
 int32 Victories=0;
 int32 RegionVictories[MoonfallDragonPopulation::RegionCount]{};
 void Load(UWorld* World);
 bool Record(int32 Id);
 bool Flush();
};
