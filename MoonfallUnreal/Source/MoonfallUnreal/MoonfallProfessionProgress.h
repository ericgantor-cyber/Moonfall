#pragma once
#include "MoonfallFishing.h"
#include "MoonfallOceanGathering.h"

namespace MoonfallProfessionProgress
{
 constexpr int TrackCount=7;
 constexpr int MaxRank=10;
 // Each distinct recovered research folio teaches the next rank recipe.
 constexpr int RecipeRankLimit(int Found){return Found<0?1:Found>=9?10:1+Found;}
 constexpr int CountBits(unsigned Bits){int N=0;while(Bits){N+=int(Bits&1u);Bits>>=1;}return N;}
 constexpr int ExpeditionRecipes(unsigned Wrecks,unsigned Caves,unsigned Grottos){
  return CountBits(Wrecks&3u)+CountBits(Caves&3u)+CountBits(Grottos&63u);
 }
 constexpr int EffectiveActions(int Actions,int Step,int Found){
  if(Actions<0||Step<1||Step>5)return 0;
  const int Limit=RecipeRankLimit(Found);
  return Limit==10?Actions:Actions<Limit*Step?Actions:Limit*Step-1;
 }
 struct FProgress {
  int Rank=1;
  int WithinRank=0;
  int Required=4;
  int Remaining=4;
  bool RecipeRequired=false;
  constexpr bool Maxed() const { return Rank>=MaxRank; }
  constexpr float Fraction() const {
   return Maxed()?1.f:Required>0?float(WithinRank)/float(Required):0.f;
  }
 };
 // The same existing rank functions used by gameplay determine the display.
 // No added XP counters, save fields, reward grants or advancement rules.
 constexpr FProgress Progress(int Id,int Actions,int Found=9) {
  if(Id<0||Id>=TrackCount) return {};
  const int Step=Id==0?3:4;
  const int Count=EffectiveActions(Actions,Step,Found);
  const int Rank=Id==0?MoonfallFishing::Rank(Count):MoonfallOceanGathering::GatheringRank(Count);
  if(Rank>=MaxRank) return {MaxRank,Step,Step,0};
  const int Within=Count-(Rank-1)*Step;
  const bool Locked=Rank==RecipeRankLimit(Found)&&Actions>=Rank*Step;
  return {Rank,Locked?Step:Within,Step,Locked?0:Step-Within,Locked};
 }
 static_assert(Progress(0,2).Remaining==1);
 static_assert(Progress(0,3).Rank==2);
 static_assert(Progress(6,35).Remaining==1);
 static_assert(Progress(6,36).Maxed());
}
