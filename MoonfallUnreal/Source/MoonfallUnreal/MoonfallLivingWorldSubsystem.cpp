#include "MoonfallLivingWorldSubsystem.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallRumorMemoryPolicy.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallGuardReportPolicy.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformTime.h"
#include "Misc/DateTime.h"
#include "MoonfallNpcSocialSessionSubsystem.h"

namespace {
// Ordinary news can fill a free slot or displace only weaker ordinary gossip.
constexpr bool CanAdmitNewAmbientNews(int LiveCount,int WeakestGossip,int Confidence){
 return LiveCount<32||Confidence>WeakestGossip;
}
static_assert(CanAdmitNewAmbientNews(31,101,20));
static_assert(!CanAdmitNewAmbientNews(32,101,75));
static_assert(!CanAdmitNewAmbientNews(32,56,56));
static_assert(CanAdmitNewAmbientNews(32,56,75));
}

bool UMoonfallLivingWorldSubsystem::CanWrite() const {return IsInGameThread()&&GetWorld()&&GetWorld()->IsGameWorld()&&GetWorld()->GetNetMode()!=NM_Client;}
double UMoonfallLivingWorldSubsystem::Now() const {return GetWorld()?GetWorld()->GetTimeSeconds():0.;}
UMoonfallNpcSocialSessionSubsystem* UMoonfallLivingWorldSubsystem::GetSocialSession() const {
 if(!CanWrite())return nullptr;
 auto* Instance=GetWorld()->GetGameInstance();
 auto* Session=Instance?Instance->GetSubsystem<UMoonfallNpcSocialSessionSubsystem>():nullptr;
 if(Session)Session->InitializePersistence(GetWorld()->WorldType==EWorldType::Game&&GetWorld()->GetNetMode()==NM_Standalone);
 return Session;
}
void UMoonfallLivingWorldSubsystem::FlushSocialMemory(){
 if(auto* Session=GetSocialSession())Session->Flush();
}
void UMoonfallLivingWorldSubsystem::RememberResidentDanger(FName Resident,int32 Region){
 if(Resident.IsNone()||Region<0||Region>=6)return;
 auto* Session=GetSocialSession();if(!Session)return;
 const int64 Time=FDateTime::UtcNow().ToUnixTimestamp();
 if(Time<=0)return;
 auto& Memory=Session->DangerMemory;
 if(auto* Existing=Memory.Find(Resident)){
  if(Existing->Region==Region&&Existing->ExpiresUtc>Time+240&&Existing->ExpiresUtc<=Time+300)return;
 }else if(Memory.Num()>=512){
  for(auto It=Memory.CreateIterator();It;++It)if(It.Value().ExpiresUtc<=Time)It.RemoveCurrent();
  if(Memory.Num()>=512)return;
 }
 Memory.Add(Resident,UMoonfallNpcSocialSessionSubsystem::FDanger{Region,Time+300});
 Session->bDirty=true;
}
int32 UMoonfallLivingWorldSubsystem::GetRememberedDanger(FName Resident,int32 Region) const {
 if(Resident.IsNone()||Region<0||Region>=6)return -1;
 const auto* Session=GetSocialSession();if(!Session)return -1;
 const auto* Entry=Session->DangerMemory.Find(Resident);if(!Entry||Entry->Region!=Region)return -1;
 const int64 Time=FDateTime::UtcNow().ToUnixTimestamp();
 if(Time<=0||Entry->ExpiresUtc<=Time||Entry->ExpiresUtc>Time+300)return -1;
 // Gradual decay from 80 to 35, then forget completely.
 return 35+static_cast<int32>((Entry->ExpiresUtc-Time)*45/300);
}
int32 UMoonfallLivingWorldSubsystem::GetSharedDanger(FName Resident,const FVector& Home,int32 Region) const {
 if(Resident.IsNone()||Home.ContainsNaN()||Region<0||Region>=6)return -1;
 const auto* List=Knowledge.Find(Resident);if(!List)return -1;
 const double Time=Now();if(!FMath::IsFinite(Time)||Time<0)return -1;
 int32 Concern=-1;
 // At most 32 existing rumors, never create a fresh eyewitness record.
 for(const auto& R:*List){
  if(R.bCrime||R.bDirectWitness||R.bWitnessReport||R.Hops!=1||R.Confidence<70||R.Confidence>75
      ||!FMath::IsFinite(R.ExpiresAt)||R.ExpiresAt<=Time||R.Location.ContainsNaN()
      ||!R.RumorId.ToString().StartsWith(TEXT("NearbyCombat_"))
      ||MoonfallLivingSimulation::RegionFromWorldX(R.Location.X)!=Region
      ||FVector::DistSquared(Home,R.Location)>FMath::Square(1200.0))continue;
  // The original event's expiry is never extended by relay.
  const int32 Remaining=static_cast<int32>(FMath::Clamp(R.ExpiresAt-Time,0.0,180.0));
  Concern=FMath::Max(Concern,35+Remaining*35/180);
 }
 return Concern;
}
bool UMoonfallLivingWorldSubsystem::ResetNpcSocialSession(){
 auto* Session=GetSocialSession();if(!Session)return false;
 if(!Session->ResetLedger())return false;
 Knowledge.Reset();Observations.Reset();Encounters.Reset();RumorCapacityCheckedAt=RumorCapacityRetryAt=-1.0;return true;
}
bool UMoonfallLivingWorldSubsystem::GetNpcRelationship(FName Observer,FName Other,int32& Score) const {
 Score=0;const auto* Session=GetSocialSession();if(!Session)return false;
 if(const auto* List=Session->Relationships.Find(Observer))for(const auto& R:*List)if(R.Other==Other){Score=R.Score;return true;}return false;
}
bool UMoonfallLivingWorldSubsystem::AdjustNpcRelationship(FName Observer,FName Other,int32 Delta){
 if(!CanWrite()||Observer.IsNone()||Other.IsNone()||Observer==Other||Delta<-100||Delta>100)return false;
 auto* Session=GetSocialSession();if(!Session)return false;
 auto& Relationships=Session->Relationships;
 auto* List=Relationships.Find(Observer);if(!List){if(Relationships.Num()>=512)return false;List=&Relationships.Add(Observer);}
 for(auto& R:*List)if(R.Other==Other){const int32 Updated=MoonfallWorldPolicy::Relationship(R.Score,Delta);if(Updated!=R.Score){R.Score=Updated;Session->bDirty=true;}return true;}
 if(List->Num()>=64)return false;List->Add(UMoonfallNpcSocialSessionSubsystem::FRelationship{Other,Delta});Session->bDirty=true;return true;
}
bool UMoonfallLivingWorldSubsystem::GetRumor(FName Npc,FName RumorId,FMoonfallWorldRumor& Rumor) const {
 Rumor=FMoonfallWorldRumor{};
 const double Time=Now();
 if(Npc.IsNone()||RumorId.IsNone()||!MoonfallRumorMemory::ValidClock(Time))return false;
 if(const auto* List=Knowledge.Find(Npc))
  for(const auto& R:*List)if(R.RumorId==RumorId&&MoonfallRumorMemory::Live(Time,R.ExpiresAt)){Rumor=R;return true;}
 return false;
}
bool UMoonfallLivingWorldSubsystem::IsRumorCapacityBlocked(double Time) const {
 return Knowledge.Num()>=512&&MoonfallRumorMemory::ValidClock(Time)
    &&Time>=RumorCapacityCheckedAt&&Time<RumorCapacityRetryAt;
}
bool UMoonfallLivingWorldSubsystem::StoreRumor(FName Npc,const FMoonfallWorldRumor& Rumor){
 const double Time=Now();
 if(Npc.IsNone()||Rumor.RumorId.IsNone()||Rumor.Origin.IsNone()||Rumor.LastSpeaker.IsNone()
    ||Rumor.Location.ContainsNaN()||!MoonfallRumorMemory::Live(Time,Rumor.ExpiresAt)
    ||!MoonfallRumorMemory::ValidRecord(Rumor.Confidence,Rumor.Hops,Rumor.bDirectWitness,Rumor.bWitnessReport,Rumor.bCrime))return false;
 auto* List=Knowledge.Find(Npc);
 if(!List){
  // Reclaim expired resident buckets only under capacity pressure. Never
  // evict a resident's live evidence or reset another resident's memory.
  if(Knowledge.Num()>=512){
   if(IsRumorCapacityBlocked(Time))return false;
   double NextExpiry=0.0;
   for(auto It=Knowledge.CreateIterator();It;++It){
    It.Value().RemoveAll([Time](const auto& R){return !MoonfallRumorMemory::Live(Time,R.ExpiresAt);});
    if(It.Value().IsEmpty())It.RemoveCurrent();
    else for(const auto& R:It.Value())
     if(NextExpiry==0.0||R.ExpiresAt<NextExpiry)NextExpiry=R.ExpiresAt;
   }
   RumorCapacityCheckedAt=Time;
   RumorCapacityRetryAt=NextExpiry;
   if(Knowledge.Num()>=512)return false;
  }
  List=&Knowledge.Add(Npc);
 }
 // A newly inserted or upgraded record may expire earlier than the last
 // sweep predicted. Shorten, never extend, the cached retry deadline.
 if(RumorCapacityRetryAt>Time)RumorCapacityRetryAt=FMath::Min(RumorCapacityRetryAt,Rumor.ExpiresAt);
 List->RemoveAll([Time](const auto& R){return !MoonfallRumorMemory::Live(Time,R.ExpiresAt);});
 for(auto& R:*List)if(R.RumorId==Rumor.RumorId){if(R.bDirectWitness||(R.bWitnessReport&&!Rumor.bDirectWitness)||(R.Confidence>=Rumor.Confidence&&!Rumor.bWitnessReport&&!Rumor.bDirectWitness))return false;R=Rumor;return true;}
 // Never evict a direct witness record to make room for gossip.
 if(List->Num()>=32){int32 Worst=INDEX_NONE;for(int32 I=0;I<List->Num();++I){const auto& R=(*List)[I];if(!R.bDirectWitness&&!R.bWitnessReport&&(Worst==INDEX_NONE||R.Confidence<(*List)[Worst].Confidence))Worst=I;}if(Worst==INDEX_NONE||(!Rumor.bDirectWitness&&!Rumor.bWitnessReport&&(*List)[Worst].Confidence>=Rumor.Confidence))return false;List->RemoveAtSwap(Worst);}
 List->Add(Rumor);return true;
}
bool UMoonfallLivingWorldSubsystem::PublishObservation(FName Witness,FName RumorId,FVector Location,bool bCrime,float LifetimeSeconds){
 if(!CanWrite()||Witness.IsNone()||RumorId.IsNone()||Location.ContainsNaN()||!FMath::IsFinite(LifetimeSeconds)||LifetimeSeconds<=0)return false;
 const double Time=Now();
 if(!MoonfallRumorMemory::ValidClock(Time))return false;
 for(auto It=Observations.CreateIterator();It;++It)
  if(!MoonfallRumorMemory::Live(Time,It.Value().ExpiresAt))It.RemoveCurrent();
 auto* Existing=Observations.Find(RumorId);if(Existing&&(Existing->bCrime!=bCrime||!Existing->Location.Equals(Location,1.f)))return false;
 if(!Existing&&Observations.Num()>=1024)return false;
 FMoonfallWorldRumor R;R.RumorId=RumorId;R.Origin=Witness;R.LastSpeaker=Witness;R.Confidence=100;R.bDirectWitness=true;R.bCrime=bCrime;R.Location=Location;R.ExpiresAt=Existing?Existing->ExpiresAt:Time+FMath::Clamp(LifetimeSeconds,1.f,3600.f);
 if(!StoreRumor(Witness,R))return false;if(!Existing){FObservation O;O.Location=Location;O.bCrime=bCrime;O.ExpiresAt=R.ExpiresAt;Observations.Add(RumorId,O);}return true;
}
bool UMoonfallLivingWorldSubsystem::RelayRumor(FName Speaker,FName Listener,FName RumorId){
 if(!CanWrite()||Speaker==Listener||Listener.IsNone())return false;FMoonfallWorldRumor R;
 if(!GetRumor(Speaker,RumorId,R)||!MoonfallRumorMemory::OrdinaryRelay(R.bCrime,R.bWitnessReport,R.Confidence,R.Hops)
     ||!MoonfallWorldPolicy::CanRelay(R.Confidence,R.Hops))return false;
 int32 Outgoing=0,Incoming=0;
 GetNpcRelationship(Speaker,Listener,Outgoing);
 GetNpcRelationship(Listener,Speaker,Incoming);
 if(Outgoing<=-20||Incoming<=-20||R.Origin==Listener)return false;
 R.LastSpeaker=Speaker;R.bDirectWitness=false;R.bWitnessReport=false;++R.Hops;R.Confidence=MoonfallWorldPolicy::RelayConfidence(R.Confidence);return StoreRumor(Listener,R);
}
bool UMoonfallLivingWorldSubsystem::ShareUsefulRumor(FName Speaker,FName Listener){
 if(!CanWrite())return false;
 const FName BestId=FindUsefulRumor(Speaker,Listener);
 if(BestId.IsNone())return false;
 FMoonfallWorldRumor Previous;
 const bool bAlreadyKnown=GetRumor(Listener,BestId,Previous);
 if(!RelayRumor(Speaker,Listener,BestId))return false;
 FMoonfallWorldRumor Received;
 if(!bAlreadyKnown&&GetRumor(Listener,BestId,Received)
    &&!BestId.ToString().StartsWith(TEXT("MoralAid_"))
    &&!BestId.ToString().StartsWith(TEXT("MoralThreat_")))
  CreditUsefulNews(Listener,Speaker,Received.Confidence);
 return true;
}
void UMoonfallLivingWorldSubsystem::CreditUsefulNews(FName Listener,FName Speaker,int32 Confidence){
 auto* Session=GetSocialSession();if(!Session)return;
 auto& Relationships=Session->Relationships;
 // Monotonic process time keeps the cooldown valid across world clocks.
 const double Time=FPlatformTime::Seconds();
 if(!FMath::IsFinite(Time)||Time<0)return;
 if(auto* List=Relationships.Find(Listener)){
  for(auto& R:*List)if(R.Other==Speaker){
   const double Elapsed=R.LastAmbientTrustAt<0?60.0:Time-R.LastAmbientTrustAt;
   const int32 Delta=MoonfallWorldPolicy::AmbientTrustDelta(R.Score,Confidence,Elapsed);
   if(Delta>0){R.Score=MoonfallWorldPolicy::Relationship(R.Score,Delta);R.LastAmbientTrustAt=Time;Session->bDirty=true;}
   return;
  }
 }
 const int32 Delta=MoonfallWorldPolicy::AmbientTrustDelta(0,Confidence,60.0);
 if(Delta<=0||!AdjustNpcRelationship(Listener,Speaker,Delta))return;
 if(auto* List=Relationships.Find(Listener))for(auto& R:*List)if(R.Other==Speaker){R.LastAmbientTrustAt=Time;break;}
}
bool UMoonfallLivingWorldSubsystem::HasPriorityWarning(FName Speaker,int32* OutPriority) const {
 if(OutPriority)*OutPriority=0;
 const auto* Source=Knowledge.Find(Speaker);if(!Source)return false;
 const double Time=Now();if(!MoonfallRumorMemory::ValidClock(Time))return false;
 int32 Best=0;
 for(const auto& R:*Source){
  if(R.bCrime||R.bWitnessReport||R.Location.ContainsNaN()||
      !MoonfallRumorMemory::Live(Time,R.ExpiresAt)||
      !MoonfallWorldPolicy::CanRelay(R.Confidence,R.Hops)||
      !R.RumorId.ToString().StartsWith(TEXT("NearbyCombat_")))continue;
  const int32 Priority=MoonfallWorldPolicy::NewsPriority(MoonfallWorldPolicy::RelayConfidence(R.Confidence),true,R.ExpiresAt-Time);
  if(Priority<=100)continue;
  if(!OutPriority)return true;
  Best=FMath::Max(Best,Priority);
 }
 if(OutPriority)*OutPriority=Best;
 return Best>100;
}
FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(FName Speaker,FName Listener,int32* OutPriority) const {
 if(OutPriority)*OutPriority=0;
 if(Speaker.IsNone()||Listener.IsNone()||Speaker==Listener)return NAME_None;
 int32 Attitude=0,ListenerAttitude=0;
 GetNpcRelationship(Speaker,Listener,Attitude);
 GetNpcRelationship(Listener,Speaker,ListenerAttitude);
 if(Attitude<=-20||ListenerAttitude<=-20)return NAME_None;
 const auto* Source=Knowledge.Find(Speaker);if(!Source)return NAME_None;
 // Select at most one useful rumor from the existing 32-entry memory.
 // Do not mutate Knowledge while holding its source pointer.
 FName BestId=NAME_None;int32 BestPriority=0;double BestExpiry=0.0;const double Time=Now();
 if(!MoonfallRumorMemory::ValidClock(Time))return NAME_None;
 const auto* ListenerMemory=Knowledge.Find(Listener);
 if(!ListenerMemory&&IsRumorCapacityBlocked(Time))return NAME_None;
 // Compute the listener admission budget once, ignoring expired memories as
 // StoreRumor does. Never evict eyewitness evidence or authenticated reports.
 int32 LiveCount=0,WeakestGossip=101;
 if(ListenerMemory){
  for(const auto& Entry:*ListenerMemory){
   if(!MoonfallRumorMemory::Live(Time,Entry.ExpiresAt))continue;
   ++LiveCount;
   if(!Entry.bDirectWitness&&!Entry.bWitnessReport)WeakestGossip=FMath::Min(WeakestGossip,Entry.Confidence);
  }
 }
 for(const auto& R:*Source){
  if(R.Origin==Listener||!MoonfallRumorMemory::Live(Time,R.ExpiresAt)
     ||!MoonfallRumorMemory::OrdinaryRelay(R.bCrime,R.bWitnessReport,R.Confidence,R.Hops)
     ||!MoonfallWorldPolicy::CanRelay(R.Confidence,R.Hops))continue;
  const int32 Confidence=MoonfallWorldPolicy::RelayConfidence(R.Confidence);
  const bool bDanger=!R.bWitnessReport&&!R.Location.ContainsNaN()
      &&R.RumorId.ToString().StartsWith(TEXT("NearbyCombat_"));
  const int32 Priority=MoonfallWorldPolicy::NewsPriority(Confidence,bDanger,R.ExpiresAt-Time);
  if(!(Priority>0&&(Priority>BestPriority||(Priority==BestPriority&&R.ExpiresAt>BestExpiry))))continue;
  // Only inspect listener knowledge for a candidate that could win.
  // Reuse the same memory and clock snapshot without copying a record.
  const FMoonfallWorldRumor* Known=nullptr;
  if(ListenerMemory)for(const auto& Entry:*ListenerMemory)
   if(Entry.RumorId==R.RumorId&&MoonfallRumorMemory::Live(Time,Entry.ExpiresAt)){Known=&Entry;break;}
  if(Known&&(Known->bDirectWitness||Known->bWitnessReport||Known->Confidence>=Confidence))continue;
  if(!Known&&!CanAdmitNewAmbientNews(LiveCount,WeakestGossip,Confidence))continue;
  BestPriority=Priority;BestExpiry=R.ExpiresAt;BestId=R.RumorId;
 }
 if(OutPriority)*OutPriority=BestPriority;
 return BestId;
}
bool UMoonfallLivingWorldSubsystem::GetRelayedMoralNews(FName Npc,FMoonfallWorldRumor& Report) const {
 Report=FMoonfallWorldRumor{};
 if(Npc.IsNone())return false;
 const auto* List=Knowledge.Find(Npc);if(!List)return false;
 const double Time=Now();if(!FMath::IsFinite(Time))return false;
 for(const auto& R:*List){
  if(R.bCrime||R.bDirectWitness||R.bWitnessReport||R.Hops<1||R.Hops>3
     ||R.Confidence<40||R.Confidence>75||R.ExpiresAt<=Time||R.Origin.IsNone()
     ||R.Origin==Npc||R.Location.ContainsNaN())continue;
  const FString Id=R.RumorId.ToString();
  if(!Id.StartsWith(TEXT("MoralAid_"))&&!Id.StartsWith(TEXT("MoralThreat_")))continue;
  if(R.Confidence>Report.Confidence||(R.Confidence==Report.Confidence&&R.ExpiresAt>Report.ExpiresAt))Report=R;
 }
 return !Report.RumorId.IsNone();
}
bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport(FName Npc,const FVector& Location,FMoonfallWorldRumor& Report) const {
 Report=FMoonfallWorldRumor{};
 if(Npc.IsNone()||Location.ContainsNaN())return false;
 const auto* List=Knowledge.Find(Npc);if(!List)return false;
 const double Time=Now();
 if(!FMath::IsFinite(Time)||Time<0.0)return false;
 MoonfallGuardReports::FCandidate Best;
 for(const auto& R:*List){
  if(R.bCrime||R.bDirectWitness||R.bWitnessReport||R.Hops<1||R.Hops>3
      ||R.Origin.IsNone()||R.LastSpeaker.IsNone()||R.Origin==Npc
      ||!R.RumorId.ToString().StartsWith(TEXT("NearbyCombat_"))||R.Location.ContainsNaN())continue;
  const MoonfallGuardReports::FCandidate Candidate{R.Confidence,FVector::DistSquared(Location,R.Location),R.ExpiresAt-Time};
  if(!MoonfallGuardReports::Valid(Candidate,false))continue;
  if(MoonfallGuardReports::Prefer(Candidate,Best,false)){
   Best=Candidate;Report=R;
  }
 }
 return !Report.RumorId.IsNone();
}
bool UMoonfallLivingWorldSubsystem::ReportWitnessToGuard(FName Witness,FName Guard,FName RumorId){
 FMoonfallWorldRumor R;if(!CanWrite()||Witness==Guard||Guard.IsNone()||!GetRumor(Witness,RumorId,R)||!R.bCrime||!R.bDirectWitness)return false;
 // Host verifies Guard's role and contact. This transfers knowledge, not a conviction or arrest order.
 FMoonfallWorldRumor Known;if(GetRumor(Guard,RumorId,Known)&&(Known.bDirectWitness||Known.bWitnessReport))return false;
 R.LastSpeaker=Witness;R.bDirectWitness=false;R.bWitnessReport=true;R.Hops=1;R.Confidence=90;return StoreRumor(Guard,R);
}
bool UMoonfallLivingWorldSubsystem::GetGuardCrimeEvidence(FName Npc,const FVector& Home,FMoonfallWorldRumor& Report) const {
 Report=FMoonfallWorldRumor{};
 if(Npc.IsNone()||Home.ContainsNaN())return false;
 const auto* List=Knowledge.Find(Npc);if(!List)return false;
 const double Time=Now();
 if(!FMath::IsFinite(Time)||Time<0.0)return false;
 MoonfallGuardReports::FCandidate Best;
 for(const auto& R:*List){
  if(!R.bCrime||R.Location.ContainsNaN()||R.Origin.IsNone()||R.LastSpeaker.IsNone()
     ||!R.RumorId.ToString().StartsWith(TEXT("ResidentCrime_")))continue;
  const bool bDirect=R.bDirectWitness&&!R.bWitnessReport&&R.Hops==0&&R.Confidence==100&&R.Origin==Npc;
  const bool bReported=!R.bDirectWitness&&R.bWitnessReport&&R.Hops==1&&R.Confidence==90
      &&R.Origin==R.LastSpeaker&&R.Origin!=Npc;
  if(!bDirect&&!bReported)continue;
  const MoonfallGuardReports::FCandidate Candidate{R.Confidence,FVector::DistSquared(Home,R.Location),R.ExpiresAt-Time};
  if(!MoonfallGuardReports::Valid(Candidate,true))continue;
  if(MoonfallGuardReports::Prefer(Candidate,Best,true)){
   Best=Candidate;Report=R;
  }
 }
 return !Report.RumorId.IsNone();
}
bool UMoonfallLivingWorldSubsystem::RegisterEncounter(FName Encounter,bool bRepeatable,float CooldownSeconds){
 if(!CanWrite()||Encounter.IsNone()||Encounters.Contains(Encounter)||Encounters.Num()>=1024||!FMath::IsFinite(CooldownSeconds)||CooldownSeconds<0)return false;
 FEncounter E;E.bRepeatable=bRepeatable;E.Cooldown=FMath::Clamp(CooldownSeconds,0.f,86400.f);Encounters.Add(Encounter,E);return true;
}
EMoonfallEncounterState UMoonfallLivingWorldSubsystem::GetEncounterState(FName Encounter) const {if(const auto* E=Encounters.Find(Encounter))return E->State;return EMoonfallEncounterState::Unknown;}
bool UMoonfallLivingWorldSubsystem::AdvanceEncounter(FName Encounter,EMoonfallEncounterState Next){
 if(!CanWrite())return false;auto* E=Encounters.Find(Encounter);if(!E||!MoonfallWorldPolicy::CanTransition(int(E->State),int(Next),E->bRepeatable,Now()-E->CompletedAt>=E->Cooldown))return false;
 E->State=Next;if(Next==EMoonfallEncounterState::Completed)E->CompletedAt=Now();return true;
}
void UMoonfallLivingWorldSubsystem::Deinitialize(){Knowledge.Reset();Observations.Reset();Encounters.Reset();RumorCapacityCheckedAt=RumorCapacityRetryAt=-1.0;Super::Deinitialize();}
