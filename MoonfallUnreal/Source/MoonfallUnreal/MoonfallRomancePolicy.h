#pragma once
// Engine-independent policy. Runtime integration and persistence are separate.
#include "MoonfallLivingWorldRules.h"
namespace MoonfallRomance {
enum class Stage { None, Dating, Partner, Married, Separated };
enum class Choice { AskToDate, Commit, Marry, Separate, Reconcile };
struct State {
 Stage Current=Stage::None;
 int Attraction=0;
};
struct Context {
 bool BothAdults=false;
 bool Eligible=false;
 bool MutualAgreement=false;
 bool SafeConversation=false;
 int Trust=0;
 bool AuthoredMilestone=false; // Verified character-specific narrative event.
};
constexpr bool Valid(Stage s) {
 return s==Stage::None||s==Stage::Dating||s==Stage::Partner||s==Stage::Married||s==Stage::Separated;
}
constexpr bool Active(Stage s) {
 return s==Stage::Dating||s==Stage::Partner||s==Stage::Married;
}
constexpr State Apply(State s, Choice choice, Context c) {
 if(!Valid(s.Current)||s.Attraction<0||s.Attraction>100||!c.SafeConversation)return s;
 if(choice==Choice::Separate && Active(s.Current)){s.Current=Stage::Separated;return s;}
 if(!c.BothAdults||!c.Eligible||!c.MutualAgreement||c.Trust< -100||c.Trust>100)return s;
 if(!c.AuthoredMilestone)return s;
 switch(choice){
 case Choice::AskToDate:
  if(s.Current==Stage::None&&s.Attraction>=35&&c.Trust>=30)s.Current=Stage::Dating;
  break;
 case Choice::Commit:
  if(s.Current==Stage::Dating&&s.Attraction>=60&&c.Trust>=60)s.Current=Stage::Partner;
  break;
 case Choice::Marry:
  if(s.Current==Stage::Partner&&s.Attraction>=80&&c.Trust>=75)s.Current=Stage::Married;
  break;
 case Choice::Reconcile:
  if(s.Current==Stage::Separated&&s.Attraction>=60&&c.Trust>=60)s.Current=Stage::None;
  break;
 case Choice::Separate: break;
 }
 return s;
}
constexpr bool CanOfferAffection(State s, Context c) {
 return Active(s.Current)&&s.Attraction>=0&&s.Attraction<=100&&c.BothAdults&&c.Eligible&&c.MutualAgreement&&c.SafeConversation&&c.Trust>=-100&&c.Trust<=100;
}
// Attraction changes only through verified, mutually welcomed interactions.
// A rejected offer is never converted into progress by repetition.
enum class Interaction { Conversation, SharedActivity, Affection, BrokenPromise };
constexpr State Observe(State s, Interaction event, Context c, bool Verified, bool AlreadyCounted) {
 if(!Valid(s.Current)||s.Attraction<0||s.Attraction>100||!Verified||AlreadyCounted||!c.SafeConversation)return s;
 if(event==Interaction::BrokenPromise){s.Attraction=MoonfallLivingWorld::Clamp(s.Attraction-10,0,100);return s;}
 if(!c.BothAdults||!c.Eligible||!c.MutualAgreement||c.Trust< -100||c.Trust>100||s.Current==Stage::Separated)return s;
 int delta=0;
 switch(event){
 case Interaction::Conversation: delta=0;break;
 case Interaction::SharedActivity: if(c.AuthoredMilestone)delta=15;break;
 case Interaction::Affection: if(c.AuthoredMilestone&&CanOfferAffection(s,c))delta=5;break;
 case Interaction::BrokenPromise: break;
 }
 s.Attraction=MoonfallLivingWorld::Clamp(s.Attraction+delta,0,100);
 return s;
}
constexpr Context Accepted{true,true,true,true,100,true};
static_assert(Apply({Stage::None,100},Choice::AskToDate,{true,true,false,true,100}).Current==Stage::None);
static_assert(Apply({Stage::None,0},Choice::AskToDate,Accepted).Current==Stage::None);
static_assert(Apply({Stage::None,35},Choice::AskToDate,Accepted).Current==Stage::Dating);
static_assert(Apply({Stage::None,100},Choice::Marry,Accepted).Current==Stage::None);
static_assert(Apply({Stage::Partner,80},Choice::Marry,Accepted).Current==Stage::Married);
static_assert(Apply({Stage::Married,80},Choice::Separate,{false,false,false,true,0}).Current==Stage::Separated);
static_assert(!CanOfferAffection({Stage::Separated,100},Accepted));
static_assert(Observe({Stage::None,99},Interaction::SharedActivity,Accepted,true,false).Attraction==100);
static_assert(Observe({Stage::None,20},Interaction::SharedActivity,Accepted,true,true).Attraction==20);
static_assert(Observe({Stage::None,20},Interaction::Affection,Accepted,true,false).Attraction==20);
static_assert(Observe({Stage::None,20},Interaction::Conversation,{true,true,false,true,100},true,false).Attraction==20);
static_assert(Observe({Stage::Dating,5},Interaction::BrokenPromise,Accepted,true,false).Attraction==0);
static_assert(Apply({Stage::Separated,60},Choice::Reconcile,Accepted).Current==Stage::None);
static_assert(Apply({Stage::Separated,59},Choice::Reconcile,Accepted).Current==Stage::Separated);
static_assert(Observe({Stage::Separated,60},Interaction::SharedActivity,Accepted,true,false).Attraction==60);
static_assert(Observe({Stage::Dating,50},Interaction::SharedActivity,Accepted,false,false).Attraction==50);
// Story milestones, not routine dialogue or repeated affection, drive progression.
static_assert(Apply({Stage::None,100},Choice::AskToDate,{true,true,true,true,100,false}).Current==Stage::None);
static_assert(Observe({Stage::None,20},Interaction::Conversation,Accepted,true,false).Attraction==20);
static_assert(Observe({Stage::None,20},Interaction::SharedActivity,{true,true,true,true,100,false},true,false).Attraction==20);
static_assert(Observe({Stage::None,20},Interaction::SharedActivity,Accepted,true,false).Attraction==35);
static_assert(Observe({Stage::Dating,50},Interaction::Affection,{true,true,true,true,100,false},true,false).Attraction==50);
// Fixed-size ledger for one authored resident. IDs 1..64 are stable,
// resident-specific narrative event slots, not arbitrary interaction counters.
// Runtime must bind these IDs to verified quest outcomes and serialize per resident.
struct Ledger {
 State Relationship{};
 uint64_t Consumed=0;
};
constexpr bool ValidEvent(unsigned id){return id>=1&&id<=64;}
constexpr uint64_t EventBit(unsigned id){return ValidEvent(id)?(uint64_t{1}<<(id-1)):0;}
constexpr Ledger Record(Ledger l,unsigned id,Interaction event,Context c,bool verified){
 const auto bit=EventBit(id);
 if(!bit||(l.Consumed&bit)||!verified||!c.AuthoredMilestone)return l;
 const auto next=Observe(l.Relationship,event,c,true,false);
 // Consume a verified, eligible event even if the score is saturated.
 // Otherwise a completed event at 100 could be replayed after a later loss.
 if(!Valid(l.Relationship.Current)||l.Relationship.Attraction<0||l.Relationship.Attraction>100||!c.SafeConversation)return l;
 bool eligible=false;
 switch(event){
 case Interaction::BrokenPromise: eligible=true;break;
 case Interaction::SharedActivity:
  eligible=c.BothAdults&&c.Eligible&&c.MutualAgreement&&c.Trust>=-100&&c.Trust<=100&&l.Relationship.Current!=Stage::Separated;break;
 case Interaction::Affection:
  eligible=CanOfferAffection(l.Relationship,c)&&c.Trust>=-100&&c.Trust<=100;break;
 case Interaction::Conversation: break;
 }
 if(!eligible)return l;
 l.Relationship=next;
 l.Consumed|=bit;
 return l;
}
constexpr Ledger Advance(Ledger l,unsigned id,Choice choice,Context c,bool verified){
 if(choice==Choice::Separate){if(verified)l.Relationship=Apply(l.Relationship,choice,c);return l;}
 const auto bit=EventBit(id);
 if(!bit||(l.Consumed&bit)||!verified)return l;
 const auto next=Apply(l.Relationship,choice,c);
 if(next.Current==l.Relationship.Current)return l;
 l.Relationship=next;
 l.Consumed|=bit;
 return l;
}
constexpr Ledger FirstStory=Record({{Stage::None,20},0},1,Interaction::SharedActivity,Accepted,true);
static_assert(FirstStory.Relationship.Attraction==35&&FirstStory.Consumed==1);
static_assert(Record(FirstStory,1,Interaction::SharedActivity,Accepted,true).Relationship.Attraction==35);
static_assert(Record(FirstStory,65,Interaction::SharedActivity,Accepted,true).Consumed==1);
static_assert(Record(FirstStory,64,Interaction::SharedActivity,Accepted,false).Consumed==1);
static_assert(EventBit(64)==(uint64_t{1}<<63));
static_assert(EventBit(0)==0);
static_assert(Advance(FirstStory,1,Choice::AskToDate,Accepted,true).Relationship.Current==Stage::None);
static_assert(Advance(FirstStory,2,Choice::AskToDate,Accepted,true).Relationship.Current==Stage::Dating);
static_assert(Advance(FirstStory,2,Choice::AskToDate,Accepted,false).Consumed==1);
// Portable save boundary; the caller owns resident identity and disk I/O.
// Reject unknown versions and unauthored event bits without mutating live state.
struct SaveRecord {
 unsigned Version=1;
 int StageCode=0;
 int Attraction=0;
 uint64_t Consumed=0;
};
constexpr SaveRecord Encode(Ledger l){
 return {1,static_cast<int>(l.Relationship.Current),l.Relationship.Attraction,l.Consumed};
}
constexpr bool TryRestore(SaveRecord record,uint64_t authoredEvents,Ledger& live){
 if(record.Version!=1||record.StageCode<0||record.StageCode>static_cast<int>(Stage::Separated)
    ||record.Attraction<0||record.Attraction>100||(record.Consumed&~authoredEvents)!=0)return false;
 const auto stage=static_cast<Stage>(record.StageCode);
 if(!Valid(stage)||(stage!=Stage::None&&record.Consumed==0))return false;
 live={{stage,record.Attraction},record.Consumed};
 return true;
}
constexpr bool TestSaveBoundary(){
 const auto dating=Advance(FirstStory,2,Choice::AskToDate,Accepted,true);
 Ledger restored{};
 if(!TryRestore(Encode(dating),3,restored))return false;
 if(restored.Relationship.Current!=Stage::Dating||restored.Relationship.Attraction!=35||restored.Consumed!=3)return false;
 if(TryRestore({2,0,0,0},3,restored)||TryRestore({1,99,0,0},3,restored)
    ||TryRestore({1,0,-1,0},3,restored)||TryRestore({1,0,101,0},3,restored)
    ||TryRestore({1,0,0,4},3,restored)||TryRestore({1,1,35,0},3,restored))return false;
 return restored.Relationship.Current==Stage::Dating&&restored.Relationship.Attraction==35&&restored.Consumed==3;
}
static_assert(TestSaveBoundary());
constexpr auto SaturatedStory=Record({{Stage::None,100},0},1,Interaction::SharedActivity,Accepted,true);
static_assert(SaturatedStory.Consumed==1);
static_assert(Record({{Stage::None,90},SaturatedStory.Consumed},1,Interaction::SharedActivity,Accepted,true).Relationship.Attraction==90);
static_assert(Record({{Stage::None,0},0},2,Interaction::BrokenPromise,Accepted,true).Consumed==2);
static_assert(Record({{Stage::None,100},0},1,Interaction::Conversation,Accepted,true).Consumed==0);
// Authored per-resident event definitions. Earlier slot prerequisites make
// cycles impossible. Runtime must obtain catalog and verification from quests.
enum class StoryKind { Unused, SharedActivity, Affection, BrokenPromise, Date, Commit, Marry, Reconcile };
struct StoryEvent { StoryKind Kind=StoryKind::Unused; uint64_t Requires=0; };
struct StoryCatalog { std::array<StoryEvent,64> Events{}; };
constexpr bool CatalogMask(const StoryCatalog& catalog,uint64_t& authored){
 uint64_t mask=0;
 std::array<uint64_t,64> ancestry{};
 for(unsigned i=0;i<64;++i){
  const auto event=catalog.Events[i];
  if(event.Kind<StoryKind::Unused||event.Kind>StoryKind::Reconcile||(event.Requires&~mask)!=0)return false;
  if(event.Kind==StoryKind::Unused){if(event.Requires!=0)return false;continue;}
  uint64_t ancestors=event.Requires;
  for(unsigned j=0;j<i;++j)
   if(event.Requires&EventBit(j+1))ancestors|=ancestry[j];
  ancestry[i]=ancestors;
  bool dated=false,committed=false;
  for(unsigned j=0;j<i;++j){
   if(!(ancestors&EventBit(j+1)))continue;
   dated|=catalog.Events[j].Kind==StoryKind::Date;
   committed|=catalog.Events[j].Kind==StoryKind::Commit;
  }
  if((event.Kind==StoryKind::Commit||event.Kind==StoryKind::Reconcile)&&!dated)return false;
  if(event.Kind==StoryKind::Marry&&!committed)return false;
  mask|=EventBit(i+1);
 }
 authored=mask;
 return true;
}
constexpr bool HistoryValid(uint64_t consumed,const StoryCatalog& catalog,uint64_t mask){
 if((consumed&~mask)!=0)return false;
 for(unsigned i=0;i<64;++i)
  if((consumed&EventBit(i+1))&&(consumed&catalog.Events[i].Requires)!=catalog.Events[i].Requires)return false;
 return true;
}
constexpr Ledger ApplyStory(Ledger l,const StoryCatalog& catalog,unsigned id,Context c,bool verified){
 uint64_t mask=0;
 if(!ValidEvent(id)||!verified||!CatalogMask(catalog,mask)||!HistoryValid(l.Consumed,catalog,mask))return l;
 const auto event=catalog.Events[id-1];
 if((l.Consumed&event.Requires)!=event.Requires)return l;
 switch(event.Kind){
 case StoryKind::SharedActivity:return Record(l,id,Interaction::SharedActivity,c,true);
 case StoryKind::Affection:return Record(l,id,Interaction::Affection,c,true);
 case StoryKind::BrokenPromise:return Record(l,id,Interaction::BrokenPromise,c,true);
 case StoryKind::Date:return Advance(l,id,Choice::AskToDate,c,true);
 case StoryKind::Commit:return Advance(l,id,Choice::Commit,c,true);
 case StoryKind::Marry:return Advance(l,id,Choice::Marry,c,true);
 case StoryKind::Reconcile:return Advance(l,id,Choice::Reconcile,c,true);
 case StoryKind::Unused:return l;
 }
 return l;
}
constexpr bool RestoreStory(SaveRecord record,const StoryCatalog& catalog,Ledger& live){
 uint64_t mask=0;
 Ledger candidate{};
 if(!CatalogMask(catalog,mask)||!TryRestore(record,mask,candidate)||!HistoryValid(candidate.Consumed,catalog,mask))return false;
 bool dated=false,committed=false,married=false;
 for(unsigned i=0;i<64;++i){
  if(!(candidate.Consumed&EventBit(i+1)))continue;
  const auto kind=catalog.Events[i].Kind;
  dated|=kind==StoryKind::Date;
  committed|=kind==StoryKind::Commit;
  married|=kind==StoryKind::Marry;
 }
 const auto stage=candidate.Relationship.Current;
 if((stage!=Stage::None&&!dated)
    ||(stage==Stage::Partner&&!committed)
    ||(stage==Stage::Married&&(!committed||!married))
    ||(committed&&!dated)||(married&&!committed))return false;
 live=candidate;
 return true;
}
constexpr bool TestStoryCatalog(){
 StoryCatalog c{};
 c.Events[0]={StoryKind::SharedActivity,0};
 c.Events[1]={StoryKind::Date,EventBit(1)};
 c.Events[2]={StoryKind::Commit,EventBit(2)};
 Ledger start{{Stage::None,50},0};
 if(ApplyStory(start,c,2,Accepted,true).Consumed!=0)return false;
 auto l=ApplyStory(start,c,1,Accepted,true);
 l=ApplyStory(l,c,2,Accepted,true);
 if(l.Relationship.Current!=Stage::Dating||l.Consumed!=3)return false;
 l=ApplyStory(l,c,3,Accepted,true);
 if(l.Relationship.Current!=Stage::Partner||l.Consumed!=7)return false;
 Ledger restored{};
 if(!RestoreStory(Encode(l),c,restored))return false;
 if(RestoreStory({1,2,65,5},c,restored)||RestoreStory({1,3,80,7},c,restored))return false;
 c.Events[0].Requires=EventBit(1);
 uint64_t mask=99;
 return !CatalogMask(c,mask)&&mask==99&&restored.Consumed==7;
}
static_assert(TestStoryCatalog());
constexpr bool TestPrerequisiteTypes(){
 StoryCatalog c{};
 uint64_t mask=0;
 c.Events[0]={StoryKind::SharedActivity,0};
 c.Events[1]={StoryKind::Commit,EventBit(1)};
 if(CatalogMask(c,mask))return false;
 c.Events[1]={StoryKind::Date,EventBit(1)};
 c.Events[2]={StoryKind::Marry,EventBit(2)};
 if(CatalogMask(c,mask))return false;
 c.Events[2]={StoryKind::Commit,EventBit(2)};
 c.Events[3]={StoryKind::SharedActivity,EventBit(3)};
 c.Events[4]={StoryKind::Marry,EventBit(4)};
 return CatalogMask(c,mask)&&mask==31;
}
static_assert(TestPrerequisiteTypes());
static_assert(Advance({{Stage::Dating,50},3},0,Choice::Separate,Accepted,false).Relationship.Current==Stage::Dating);
static_assert(Advance({{Stage::Dating,50},3},0,Choice::Separate,Accepted,true).Relationship.Current==Stage::Separated);
static_assert(!CanOfferAffection({Stage::Dating,50},{true,true,true,true,101,true}));
} // namespace MoonfallRomance
