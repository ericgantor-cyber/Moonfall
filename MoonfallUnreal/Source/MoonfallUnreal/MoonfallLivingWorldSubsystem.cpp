#include "MoonfallLivingWorldSubsystem.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallLivingSimulation.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformTime.h"
#include "Misc/DateTime.h"
#include "MoonfallNpcSocialSessionSubsystem.h"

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
 Knowledge.Reset();Observations.Reset();Encounters.Reset();return true;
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
 Rumor=FMoonfallWorldRumor{};const double Time=Now();if(const auto* List=Knowledge.Find(Npc))for(const auto& R:*List)if(R.RumorId==RumorId&&R.ExpiresAt>Time){Rumor=R;return true;}return false;
}
bool UMoonfallLivingWorldSubsystem::StoreRumor(FName Npc,const FMoonfallWorldRumor& Rumor){
 if(Npc.IsNone()||Rumor.ExpiresAt<=Now())return false;
 auto* List=Knowledge.Find(Npc);if(!List){if(Knowledge.Num()>=512)return false;List=&Knowledge.Add(Npc);}
 const double Time=Now();List->RemoveAll([Time](const auto& R){return R.ExpiresAt<=Time;});
 for(auto& R:*List)if(R.RumorId==Rumor.RumorId){if(R.bDirectWitness||(R.bWitnessReport&&!Rumor.bDirectWitness)||(R.Confidence>=Rumor.Confidence&&!Rumor.bWitnessReport&&!Rumor.bDirectWitness))return false;R=Rumor;return true;}
 // Never evict a direct witness record to make room for gossip.
 if(List->Num()>=32){int32 Worst=INDEX_NONE;for(int32 I=0;I<List->Num();++I){const auto& R=(*List)[I];if(!R.bDirectWitness&&!R.bWitnessReport&&(Worst==INDEX_NONE||R.Confidence<(*List)[Worst].Confidence))Worst=I;}if(Worst==INDEX_NONE||(!Rumor.bDirectWitness&&!Rumor.bWitnessReport&&(*List)[Worst].Confidence>=Rumor.Confidence))return false;List->RemoveAtSwap(Worst);}
 List->Add(Rumor);return true;
}
bool UMoonfallLivingWorldSubsystem::PublishObservation(FName Witness,FName RumorId,FVector Location,bool bCrime,float LifetimeSeconds){
 if(!CanWrite()||Witness.IsNone()||RumorId.IsNone()||Location.ContainsNaN()||!FMath::IsFinite(LifetimeSeconds)||LifetimeSeconds<=0)return false;
 const double Time=Now();for(auto It=Observations.CreateIterator();It;++It)if(It.Value().ExpiresAt<=Time)It.RemoveCurrent();
 auto* Existing=Observations.Find(RumorId);if(Existing&&(Existing->bCrime!=bCrime||!Existing->Location.Equals(Location,1.f)))return false;
 if(!Existing&&Observations.Num()>=1024)return false;
 FMoonfallWorldRumor R;R.RumorId=RumorId;R.Origin=Witness;R.LastSpeaker=Witness;R.Confidence=100;R.bDirectWitness=true;R.bCrime=bCrime;R.Location=Location;R.ExpiresAt=Existing?Existing->ExpiresAt:Time+FMath::Clamp(LifetimeSeconds,1.f,3600.f);
 if(!StoreRumor(Witness,R))return false;if(!Existing){FObservation O;O.Location=Location;O.bCrime=bCrime;O.ExpiresAt=R.ExpiresAt;Observations.Add(RumorId,O);}return true;
}
bool UMoonfallLivingWorldSubsystem::RelayRumor(FName Speaker,FName Listener,FName RumorId){
 if(!CanWrite()||Speaker==Listener||Listener.IsNone())return false;FMoonfallWorldRumor R;
 if(!GetRumor(Speaker,RumorId,R)||!MoonfallWorldPolicy::CanRelay(R.Confidence,R.Hops))return false;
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
bool UMoonfallLivingWorldSubsystem::CanShareCasualConversation(FName Speaker,FName Listener) const {
 if(Speaker.IsNone()||Listener.IsNone()||Speaker==Listener)return false;
 const auto* Session=GetSocialSession();if(!Session)return false;
 const double Time=FPlatformTime::Seconds();
 if(!FMath::IsFinite(Time)||Time<0)return false;
 int32 Attitude=0;GetNpcRelationship(Speaker,Listener,Attitude);
 if(Attitude<=-20)return false;
 const auto* List=Session->Relationships.Find(Listener);
 if(!List)return Session->Relationships.Num()<512;
 for(const auto& R:*List)if(R.Other==Speaker)
  return R.Score>-20&&(R.LastAmbientTrustAt<0||Time-R.LastAmbientTrustAt>=60.0);
 return List->Num()<64;
}
bool UMoonfallLivingWorldSubsystem::CanShowRivalEncounter(FName Speaker,FName Listener) const {
 if(Speaker.IsNone()||Listener.IsNone()||Speaker==Listener)return false;
 const auto* Session=GetSocialSession();if(!Session)return false;
 int32 A=0,B=0;GetNpcRelationship(Speaker,Listener,A);GetNpcRelationship(Listener,Speaker,B);
 if(!MoonfallWorldPolicy::IsRivalPair(A,B))return false;
 const double Time=FPlatformTime::Seconds();
 if(!FMath::IsFinite(Time)||Time<0)return false;
 // Both directions share the same cooldown. A reversed speaker must not
 // bypass a recent encounter, including after a truce crosses the boundary.
 const auto Ready=[&](FName Observer,FName Other){
  if(const auto* List=Session->Relationships.Find(Observer))
   for(const auto& R:*List)if(R.Other==Other)
    return R.LastAmbientTrustAt<0||Time-R.LastAmbientTrustAt>=90.0;
  return true;
 };
 return Ready(Speaker,Listener)&&Ready(Listener,Speaker);
}
bool UMoonfallLivingWorldSubsystem::RecordRivalEncounter(FName Speaker,FName Listener){
 if(!CanShowRivalEncounter(Speaker,Listener))return false;
 auto* Session=GetSocialSession();if(!Session)return false;
 const double Time=FPlatformTime::Seconds();
 if(!FMath::IsFinite(Time)||Time<0)return false;
 bool bRecorded=false;
 const auto Stamp=[&](FName Observer,FName Other){
  if(auto* List=Session->Relationships.Find(Observer))
   for(auto& R:*List)if(R.Other==Other){
    R.LastAmbientTrustAt=Time;bRecorded=true;break;
   }
 };
 Stamp(Speaker,Listener);Stamp(Listener,Speaker);
 return bRecorded;
}
bool UMoonfallLivingWorldSubsystem::TryResidentTruce(FName Speaker,FName Listener,unsigned Roll){
 if(!CanShowRivalEncounter(Speaker,Listener))return false;
 auto* Session=GetSocialSession();if(!Session)return false;
 int32 A=0,B=0;GetNpcRelationship(Speaker,Listener,A);GetNpcRelationship(Listener,Speaker,B);
 const FTCHARToUTF8 StableA(*Speaker.ToString()),StableB(*Listener.ToString());
 using namespace MoonfallWorldPolicy;
 const auto PA=PersonalityFor(ResidentPersonalitySeed(StableA.Get()));
 const auto PB=PersonalityFor(ResidentPersonalitySeed(StableB.Get()));
 if(!MayOfferTruce(A,B,PA,PB,Roll))return false;
 const double Time=FPlatformTime::Seconds();
 // Reuse the existing rivalry cooldown and only repair existing edges.
 // No new relationship, positive trust, or player reward is created.
 if(!RecordRivalEncounter(Speaker,Listener))return false;
 bool bChanged=false;
 const auto Repair=[&](FName Observer,FName Other,Personality Profile){
  if(auto* List=Session->Relationships.Find(Observer))for(auto& R:*List)if(R.Other==Other){
   const int32 Delta=TruceDelta(R.Score,Profile);
   if(Delta>0){R.Score=Relationship(R.Score,Delta);R.LastAmbientTrustAt=Time;bChanged=true;}
   break;
  }
 };
 Repair(Speaker,Listener,PA);Repair(Listener,Speaker,PB);
 if(bChanged)Session->bDirty=true;
 return bChanged;
}
bool UMoonfallLivingWorldSubsystem::ShareCasualConversation(FName Speaker,FName Listener,bool bSharedActivity,bool bWorkplace,unsigned Roll,FName* OutOutcome,FName SharedContext,FName* OutPreviousContext,int32* OutPreviousCount,int32* OutPreviousMask){
 if(OutOutcome)*OutOutcome=NAME_None;
 if(OutPreviousContext)*OutPreviousContext=NAME_None;
 if(OutPreviousCount)*OutPreviousCount=0;
 if(OutPreviousMask)*OutPreviousMask=0;
 if(!CanShareCasualConversation(Speaker,Listener))return false;
 auto* Session=GetSocialSession();if(!Session)return false;
 int32 Score=0;const bool bKnown=GetNpcRelationship(Listener,Speaker,Score);
 // Shared activities can build friendship; incidental talk remains capped.
 // Existing earned high scores and hostile pairs are never overwritten.
 int32 SpeakerTrust=0;GetNpcRelationship(Speaker,Listener,SpeakerTrust);
 using namespace MoonfallWorldPolicy;
 const FTCHARToUTF8 StableId(*Listener.ToString());
 const auto Profile=PersonalityFor(ResidentPersonalitySeed(StableId.Get()));
 const auto Outcome=ResolveSocialOutcome(SpeakerTrust,Score,bSharedActivity,bWorkplace,Roll,Profile);
 const int32 Delta=SocialExchangeDelta(Score,bSharedActivity,Outcome,Profile);
 if(!bKnown||Delta!=0)if(!AdjustNpcRelationship(Listener,Speaker,Delta))return false;
 if(auto* List=Session->Relationships.Find(Listener))for(auto& R:*List)if(R.Other==Speaker){
  R.LastAmbientTrustAt=FPlatformTime::Seconds();
  // Durable memory attached to the existing bounded relationship edge.
  if(OutPreviousContext)*OutPreviousContext=R.LastSharedContext;
  if(OutPreviousCount)*OutPreviousCount=R.SharedHistoryCount;
  if(OutPreviousMask)*OutPreviousMask=R.SharedContextMask;
  const FTCHARToUTF8 ContextText(*SharedContext.ToString());
  if(bSharedActivity&&(Outcome==SocialOutcome::Ordinary||Outcome==SocialOutcome::Solidarity)
     &&IsRememberableSharedContext(ContextText.Get())){
   const int32 Count=AdvanceSharedHistory(R.SharedHistoryCount);
   const int32 Mask=R.SharedContextMask|SharedContextBit(ContextText.Get());
   if(R.LastSharedContext!=SharedContext||R.SharedHistoryCount!=Count||R.SharedContextMask!=Mask){
    R.LastSharedContext=SharedContext;Session->bDirty=true;
    R.SharedHistoryCount=Count;R.SharedContextMask=Mask;
   }
  }
  if(OutOutcome){
   if(Outcome==SocialOutcome::FriendlyConflict)*OutOutcome=FName(TEXT("FriendlyConflict"));
   else if(Outcome==SocialOutcome::Disappointment)*OutOutcome=FName(TEXT("Disappointment"));
   else if(Outcome==SocialOutcome::Solidarity)*OutOutcome=FName(TEXT("Solidarity"));
   else if(Outcome==SocialOutcome::Rivalry)*OutOutcome=FName(TEXT("Rivalry"));
   else if(Outcome==SocialOutcome::Disagreement)*OutOutcome=FName(TEXT("Disagreement"));
   else if(Outcome==SocialOutcome::Reconciliation)*OutOutcome=FName(TEXT("Reconciliation"));
  }
  return true;
 }
 return false;
}
bool UMoonfallLivingWorldSubsystem::HasPriorityWarning(FName Speaker) const {
 const auto* Source=Knowledge.Find(Speaker);if(!Source)return false;
 const double Time=Now();if(!FMath::IsFinite(Time))return false;
 for(const auto& R:*Source){
  if(R.bCrime||R.bWitnessReport||R.Location.ContainsNaN()||
      !MoonfallWorldPolicy::CanRelay(R.Confidence,R.Hops)||
      !R.RumorId.ToString().StartsWith(TEXT("NearbyCombat_")))continue;
  if(MoonfallWorldPolicy::NewsPriority(MoonfallWorldPolicy::RelayConfidence(R.Confidence),true,R.ExpiresAt-Time)>100)return true;
 }
 return false;
}
FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(FName Speaker,FName Listener,int32* OutPriority) const {
 if(OutPriority)*OutPriority=0;
 if(Speaker.IsNone()||Listener.IsNone()||Speaker==Listener)return NAME_None;
 int32 Attitude=0;GetNpcRelationship(Speaker,Listener,Attitude);if(Attitude<=-20)return NAME_None;
 const auto* Source=Knowledge.Find(Speaker);if(!Source)return NAME_None;
 // Select at most one useful rumor from the existing 32-entry memory.
 // Do not mutate Knowledge while holding its source pointer.
 FName BestId=NAME_None;int32 BestPriority=0;double BestExpiry=0.0;const double Time=Now();
 if(!FMath::IsFinite(Time))return NAME_None;
 for(const auto& R:*Source){
  if(R.bCrime||R.ExpiresAt<=Time||!MoonfallWorldPolicy::CanRelay(R.Confidence,R.Hops))continue;
  const int32 Confidence=MoonfallWorldPolicy::RelayConfidence(R.Confidence);
  FMoonfallWorldRumor Known;
  if(GetRumor(Listener,R.RumorId,Known)&&(Known.bDirectWitness||Known.bWitnessReport||Known.Confidence>=Confidence))continue;
  const bool bDanger=!R.bWitnessReport&&!R.Location.ContainsNaN()
      &&R.RumorId.ToString().StartsWith(TEXT("NearbyCombat_"));
  const int32 Priority=MoonfallWorldPolicy::NewsPriority(Confidence,bDanger,R.ExpiresAt-Time);
  if(Priority>0&&(Priority>BestPriority||(Priority==BestPriority&&R.ExpiresAt>BestExpiry))){
   BestPriority=Priority;BestExpiry=R.ExpiresAt;BestId=R.RumorId;
  }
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
 for(const auto& R:*List){
  if(R.bCrime||R.bDirectWitness||R.bWitnessReport||R.Hops<1||R.Confidence<40||R.ExpiresAt<=Time
      ||!R.RumorId.ToString().StartsWith(TEXT("NearbyCombat_"))||R.Location.ContainsNaN()
      ||FVector::DistSquared(Location,R.Location)>FMath::Square(1800.0))continue;
  if(R.Confidence>Report.Confidence||(R.Confidence==Report.Confidence&&R.ExpiresAt>Report.ExpiresAt))Report=R;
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
 if(!FMath::IsFinite(Time))return false;
 for(const auto& R:*List){
  if(!R.bCrime||R.ExpiresAt<=Time||R.Location.ContainsNaN()
     ||!R.RumorId.ToString().StartsWith(TEXT("ResidentCrime_"))
     ||FVector::DistSquared(Home,R.Location)>FMath::Square(1800.0))continue;
  const bool bDirect=R.bDirectWitness&&!R.bWitnessReport&&R.Hops==0&&R.Confidence==100;
  const bool bReported=!R.bDirectWitness&&R.bWitnessReport&&R.Hops==1&&R.Confidence==90;
  if(!bDirect&&!bReported)continue;
  if(R.Confidence>Report.Confidence||(R.Confidence==Report.Confidence&&R.ExpiresAt>Report.ExpiresAt))Report=R;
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
void UMoonfallLivingWorldSubsystem::Deinitialize(){Knowledge.Reset();Observations.Reset();Encounters.Reset();Super::Deinitialize();}
