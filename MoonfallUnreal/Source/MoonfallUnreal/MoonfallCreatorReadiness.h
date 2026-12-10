#pragma once
#include "CoreMinimal.h"
namespace MoonfallCreatorReadiness {
 inline int32 Count(int32 Mask,int32 Channels){
  int32 N=0;for(int32 I=0;I<Channels;++I)if(Mask&(1<<I))++N;return N;
 }
 inline bool NeedsCommit(bool PreviouslySaved,bool NonzeroChoice,bool HasAssets){
  return PreviouslySaved||NonzeroChoice||HasAssets;
 }
}
