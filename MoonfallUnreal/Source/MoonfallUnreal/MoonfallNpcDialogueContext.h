#pragma once
#include "MoonfallLivingWorldPolicy.h"
namespace MoonfallNpcDialogueContext {
 constexpr const char* Bond(int value){
  return value < -100 || value > 100 ? "unknown" : value<=-50?"deep distrust":value<=-15?"guarded":value>=50?"strong trust":value>=15?"friendly":"neutral";
 }
 constexpr const char* Danger(int value){
  return value<0||value>100?"unknown":value>=65?"high":value>=35?"elevated":"low";
 }
 constexpr const char* Contract(int value){
  return value==0?"not accepted":value==1?"active":value==2?"completed":"unknown";
 }
 constexpr const char* Memory(MoonfallWorldPolicy::ResidentMemory value){
  using M=MoonfallWorldPolicy::ResidentMemory;
  switch(value){
   case M::Declined:return "declined an earlier request";
   case M::Supplies:return "provided supplies";
   case M::EmergencyAid:return "provided emergency aid";
   case M::CommunityRelief:return "supported the settlement";
   case M::Threatened:return "threatened this resident";
   case M::ContractHelp:return "completed a favor";
   case M::ThreatenedButHelped:return "threatened this resident but also completed a favor";
   default:return "no recorded personal deed";
  }
 }
 static_assert(Bond(50)[0]=='s' && Bond(-50)[0]=='d' && Bond(101)[0]=='u');
 static_assert(Danger(65)[0]=='h' && Danger(35)[0]=='e' && Danger(-1)[0]=='u');
 static_assert(Contract(2)[0]=='c' && Contract(3)[0]=='u');
}
