#include "MoonfallNpcSocialSessionSubsystem.h"
#include "MoonfallNpcSocialSave.h"
#include "MoonfallLivingWorldPolicy.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformTime.h"
#include "Misc/DateTime.h"
#include <limits>

namespace {
const TCHAR* const SocialSlots[2]={TEXT("MoonfallNpcSocial_A"),TEXT("MoonfallNpcSocial_B")};
constexpr int32 MaxObservers=512;
constexpr int32 MaxPerObserver=64;
}

void UMoonfallNpcSocialSessionSubsystem::InitializePersistence(bool bAllowDisk){
 if(bPersistenceInitialized)return;
 bPersistenceInitialized=true;
 bPersistenceEnabled=bAllowDisk;
 if(!bPersistenceEnabled)return;
 bool bAnyExisting=false;
 bool bFoundValid=false;
 for(int32 Slot=0;Slot<2;++Slot){
  if(!UGameplayStatics::DoesSaveGameExist(SocialSlots[Slot],0))continue;
  bAnyExisting=true;
  const auto* Save=Cast<UMoonfallNpcSocialSave>(UGameplayStatics::LoadGameFromSlot(SocialSlots[Slot],0));
  if(!Save)continue;
  if(Save->Version!=1&&Save->Version!=2&&Save->Version!=3&&Save->Version!=4){bWriteBlocked=true;continue;}
  if(Save->Generation<=0||Save->Entries.Num()>MaxObservers*MaxPerObserver)continue;
  decltype(Relationships) Candidate;
  bool bValid=true;
  for(const auto& Entry:Save->Entries){
   if(Entry.Observer.IsNone()||Entry.Other.IsNone()||Entry.Observer==Entry.Other
       ||Entry.Score<-100||Entry.Score>100){bValid=false;break;}
   auto* List=Candidate.Find(Entry.Observer);
   if(!List){if(Candidate.Num()>=MaxObservers){bValid=false;break;}List=&Candidate.Add(Entry.Observer);}
   if(List->Num()>=MaxPerObserver||List->ContainsByPredicate([&](const FRelationship& R){return R.Other==Entry.Other;})){
    bValid=false;break;
   }
   // Use a new monotonic timestamp on load; restarting cannot bypass the cooldown.
   const FName SharedContext=Save->Version>=3?Entry.LastSharedContext:NAME_None;
   if(!SharedContext.IsNone()){
    const FTCHARToUTF8 ContextText(*SharedContext.ToString());
    if(!MoonfallWorldPolicy::IsRememberableSharedContext(ContextText.Get())){bValid=false;break;}
   }
   const FTCHARToUTF8 SharedText(*SharedContext.ToString());
   const int32 LastBit=MoonfallWorldPolicy::SharedContextBit(SharedText.Get());
   // Version 3 stores one verified memory, not an invented lifetime count.
   const int32 HistoryCount=Save->Version>=4?Entry.SharedHistoryCount:(LastBit?1:0);
   const int32 ContextMask=Save->Version>=4?Entry.SharedContextMask:LastBit;
   if(!MoonfallWorldPolicy::ValidSharedHistory(HistoryCount,ContextMask,LastBit)){bValid=false;break;}
   List->Add(FRelationship{Entry.Other,Entry.Score,FPlatformTime::Seconds(),SharedContext,HistoryCount,ContextMask});
  }
  decltype(DangerMemory) CandidateDanger;
  if(Save->Version>=2){
   const int64 NowUtc=FDateTime::UtcNow().ToUnixTimestamp();
   if(Save->DangerEntries.Num()>MaxObservers)bValid=false;
   if(bValid)for(const auto& Entry:Save->DangerEntries){
    if(Entry.Resident.IsNone()||Entry.Region<0||Entry.Region>=6||Entry.ExpiresUtc<=0
       ||Entry.ExpiresUtc>NowUtc+300||CandidateDanger.Contains(Entry.Resident)){bValid=false;break;}
    CandidateDanger.Add(Entry.Resident,FDanger{Entry.Region,Entry.ExpiresUtc});
   }
  }
  if(bValid&&(!bFoundValid||Save->Generation>Generation)){
   DangerMemory=MoveTemp(CandidateDanger);
   Relationships=MoveTemp(Candidate);Generation=Save->Generation;ActiveSlot=Slot;bFoundValid=true;
  }
 }
 // A newer schema or wholly unreadable save must never be overwritten.
 if(bAnyExisting&&!bFoundValid)bWriteBlocked=true;
}

bool UMoonfallNpcSocialSessionSubsystem::Flush(bool bForce){
 if(!bPersistenceEnabled)return true;
 if(bWriteBlocked)return false;
 if(!bDirty)return true;
 const double Time=FPlatformTime::Seconds();
 if(!bForce&&LastSaveAttempt>=0&&Time-LastSaveAttempt<60.0)return false;
 LastSaveAttempt=Time;
 if(Generation>=std::numeric_limits<int64>::max())return false;
 auto* Save=NewObject<UMoonfallNpcSocialSave>();
 Save->Generation=Generation+1;
 Save->Version=4;
 for(const auto& Pair:Relationships)for(const auto& R:Pair.Value){
  FMoonfallSavedNpcRelationship Entry;
  Entry.Observer=Pair.Key;Entry.Other=R.Other;Entry.Score=R.Score;
  if(!R.LastSharedContext.IsNone()){
   const FTCHARToUTF8 ContextText(*R.LastSharedContext.ToString());
   if(!MoonfallWorldPolicy::IsRememberableSharedContext(ContextText.Get()))return false;
   Entry.LastSharedContext=R.LastSharedContext;
  }
  const FTCHARToUTF8 SharedText(*R.LastSharedContext.ToString());
  if(!MoonfallWorldPolicy::ValidSharedHistory(R.SharedHistoryCount,R.SharedContextMask,MoonfallWorldPolicy::SharedContextBit(SharedText.Get())))return false;
  Entry.SharedHistoryCount=R.SharedHistoryCount;Entry.SharedContextMask=R.SharedContextMask;
  Save->Entries.Add(Entry);
 }
 const int64 NowUtc=FDateTime::UtcNow().ToUnixTimestamp();
 for(auto It=DangerMemory.CreateIterator();It;++It){
  if(It.Value().ExpiresUtc<=NowUtc||It.Value().ExpiresUtc>NowUtc+300){It.RemoveCurrent();continue;}
  FMoonfallSavedNpcDanger Entry;
  Entry.Resident=It.Key();Entry.Region=It.Value().Region;Entry.ExpiresUtc=It.Value().ExpiresUtc;
  Save->DangerEntries.Add(Entry);
 }
 const int32 NextSlot=ActiveSlot==0?1:0;
 if(!UGameplayStatics::SaveGameToSlot(Save,SocialSlots[NextSlot],0))return false;
 ActiveSlot=NextSlot;Generation=Save->Generation;bDirty=false;return true;
}

bool UMoonfallNpcSocialSessionSubsystem::ResetLedger(){
 if(bWriteBlocked)return false;
 auto Previous=MoveTemp(Relationships);
 auto PreviousDanger=MoveTemp(DangerMemory);
 const bool bWasDirty=bDirty;
 Relationships.Reset();DangerMemory.Reset();bDirty=true;
 if(Flush(true))return true;
 Relationships=MoveTemp(Previous);DangerMemory=MoveTemp(PreviousDanger);bDirty=bWasDirty;return false;
}

void UMoonfallNpcSocialSessionSubsystem::Deinitialize(){
 Flush(true);
 Relationships.Reset();DangerMemory.Reset();
 Super::Deinitialize();
}
