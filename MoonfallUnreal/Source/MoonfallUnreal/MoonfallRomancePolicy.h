#pragma once
// Engine-independent policy. Runtime integration and persistence are separate.
#include "MoonfallLivingWorldRules.h"
namespace MoonfallRomance {
enum class Stage { None, Dating, Partner, Married, Separated };
enum class Choice { AskToDate, Commit, Marry, Separate };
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
 case Choice::Separate: break;
 }
 return s;
}
constexpr bool CanOfferAffection(State s, Context c) {
 return Active(s.Current)&&s.Attraction>=0&&s.Attraction<=100&&c.BothAdults&&c.Eligible&&c.MutualAgreement&&c.SafeConversation;
}
constexpr Context Accepted{true,true,true,true,100};
static_assert(Apply({Stage::None,100},Choice::AskToDate,{true,true,false,true,100}).Current==Stage::None);
static_assert(Apply({Stage::None,0},Choice::AskToDate,Accepted).Current==Stage::None);
static_assert(Apply({Stage::None,35},Choice::AskToDate,Accepted).Current==Stage::Dating);
static_assert(Apply({Stage::None,100},Choice::Marry,Accepted).Current==Stage::None);
static_assert(Apply({Stage::Partner,80},Choice::Marry,Accepted).Current==Stage::Married);
static_assert(Apply({Stage::Married,80},Choice::Separate,{false,false,false,true,0}).Current==Stage::Separated);
static_assert(!CanOfferAffection({Stage::Separated,100},Accepted));
} // namespace MoonfallRomance
