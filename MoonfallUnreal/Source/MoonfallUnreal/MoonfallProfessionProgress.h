#pragma once
#include "MoonfallFishing.h"
#include "MoonfallOceanGathering.h"

namespace MoonfallProfessionProgress
{
 constexpr int TrackCount=7;
 constexpr int MaxRank=10;
 struct FProgress {
  int Rank=1;
  int WithinRank=0;
  int Required=4;
  int Remaining=4;
  constexpr bool Maxed() const { return Rank>=MaxRank; }
  constexpr float Fraction() const {
   return Maxed()?1.f:Required>0?float(WithinRank)/float(Required):0.f;
  }
 };
 // The same existing rank functions used by gameplay determine the display.
 // No added XP counters, save fields, reward grants or advancement rules.
 constexpr FProgress Progress(int Id,int Actions) {
  if(Id<0||Id>=TrackCount) return {};
  const int Count=Actions<0?0:Actions;
  const int Step=Id==0?3:4;
  const int Rank=Id==0?MoonfallFishing::Rank(Count):MoonfallOceanGathering::GatheringRank(Count);
  if(Rank>=MaxRank) return {MaxRank,Step,Step,0};
  const int Within=Count-(Rank-1)*Step;
  return {Rank,Within,Step,Step-Within};
 }
 static_assert(Progress(0,2).Remaining==1);
 static_assert(Progress(0,3).Rank==2);
 static_assert(Progress(6,35).Remaining==1);
 static_assert(Progress(6,36).Maxed());
}
