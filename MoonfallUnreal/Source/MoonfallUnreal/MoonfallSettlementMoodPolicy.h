#pragma once
#include "MoonfallLivingWorldPolicy.h"

namespace MoonfallSettlementMood
{
 // Widen before addition; the existing welfare tier thresholds and
 // presentation range remain unchanged for every valid gameplay score.
 constexpr int CombinedScore(int Local,int Political) {
  const long long Total=static_cast<long long>(Local)+static_cast<long long>(Political);
  return Total<-1000000LL?-1000000:Total>1000000LL?1000000:static_cast<int>(Total);
 }
 constexpr MoonfallWorldPolicy::Mood Apply(MoonfallWorldPolicy::Mood Existing,int Score,bool Guard) {
  using namespace MoonfallWorldPolicy;
  if(Existing!=Mood::Calm)return Existing;
  switch(WelfareForDeeds(Score)){
   case SettlementWelfare::Distressed:return Guard?Mood::Vigilant:Mood::Uneasy;
   case SettlementWelfare::Strained:return Guard?Mood::Calm:Mood::Uneasy;
   case SettlementWelfare::Thriving:return Mood::Warm;
   default:return Existing;
  }
 }
}
