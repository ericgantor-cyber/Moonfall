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
 return Active(s.Current)&&s.Attraction>=0&&s.Attraction<=100&&c.BothAdults&&c.Eligible&&c.MutualAgreement&&c.SafeConversation;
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
} // namespace MoonfallRomance
