#include "MoonfallDragonPopulationState.h"
#include "MoonfallDragonPopulationSave.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
namespace {
FString Slot(int32 Index){return FString::Printf(TEXT("MoonfallPopulation222_%d"),Index);}
}
void FMoonfallDragonPopulationState::Load(UWorld* World) {
 if(bLoaded||!World)return;
 bLoaded=true;
 bPersistent=World->WorldType==EWorldType::Game&&World->GetNetMode()==NM_Standalone;
 if(!bPersistent)return;
 bool bAny=false,bValid=false;
 MoonfallDragonPopulation::FDefeats Best;
 for(int32 I=0;I<2;++I){
  if(!UGameplayStatics::DoesSaveGameExist(Slot(I),0))continue;
  bAny=true;
  const auto* Save=Cast<UMoonfallDragonPopulationSave>(UGameplayStatics::LoadGameFromSlot(Slot(I),0));
  if(IsValid(Save)&&Save->Version>1){bBlocked=true;return;}
  if(!IsValid(Save)||Save->Version!=1||Save->Sequence<=0||Save->Sequence%2!=I||Save->DefeatedIds.Num()>MoonfallDragonPopulation::Count)continue;
  MoonfallDragonPopulation::FDefeats Candidate;
  bool bIdsValid=true;
  for(int32 Id:Save->DefeatedIds)if(!Candidate.Mark(Id)){bIdsValid=false;break;}
  if(!bIdsValid||!Candidate.Valid())continue;
  if(!bValid||Save->Sequence>Sequence){Best=Candidate;Sequence=Save->Sequence;bValid=true;}
 }
 bBlocked=bAny&&!bValid;
 if(!bBlocked&&bValid){Defeats=Best;Victories=Defeats.Victories();for(int R=0;R<MoonfallDragonPopulation::RegionCount;++R)RegionVictories[R]=Defeats.RegionVictories(R);}
}
bool FMoonfallDragonPopulationState::Record(int32 Id){
 if(!bLoaded||bBlocked||!Defeats.Valid()||!Defeats.Mark(Id))return false;
 ++Victories;++RegionVictories[MoonfallDragonPopulation::Get(Id).Region];
 bDirty=true;Flush();return true;
}
bool FMoonfallDragonPopulationState::Flush(){
 if(bBlocked)return false;
 if(!bPersistent||!bDirty)return true;
 if(!Defeats.Valid()||Sequence==MAX_int64)return false;
 auto* Save=Cast<UMoonfallDragonPopulationSave>(UGameplayStatics::CreateSaveGameObject(UMoonfallDragonPopulationSave::StaticClass()));
 if(!IsValid(Save))return false;
 Save->Sequence=Sequence+1;
 for(int32 Id=0;Id<MoonfallDragonPopulation::Count;++Id)if(Defeats.Has(Id))Save->DefeatedIds.Add(Id);
 if(!UGameplayStatics::SaveGameToSlot(Save,Slot(int32(Save->Sequence%2)),0))return false;
 Sequence=Save->Sequence;bDirty=false;return true;
}
