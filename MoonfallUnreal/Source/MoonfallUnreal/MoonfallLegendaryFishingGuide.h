#pragma once
#include "MoonfallFishing.h"
#include "MoonfallOceanCycle.h"

namespace MoonfallLegendaryFishingGuide {
 struct FOpportunity {
  int Province=-2,School=-1;
  double WaitSeconds=-1.0;
  int MatchingStock=0;
 };
 // Align a potential cast to the matching ocean phase. This is only
 // a school/phase forecast, not a guaranteed catch or travel estimate.
 inline double NextPhaseTime(double Earliest,int Species){
  if(!std::isfinite(Earliest)||Earliest<0.0||Species<0||Species>=MoonfallFishing::LegendaryCount)return -1.0;
  const double Wrapped=std::fmod(Earliest,MoonfallOceanCycle::Period);
  const double Start=Species*MoonfallOceanCycle::ActivityLength;
  const double End=Start+MoonfallOceanCycle::ActivityLength;
  if(Wrapped>=Start&&Wrapped<End)return Earliest;
  const double Delay=Wrapped<Start?Start-Wrapped:MoonfallOceanCycle::Period-Wrapped+Start;
  const double Result=Earliest+Delay;
  if(!std::isfinite(Result)||Result<=Earliest)return -1.0;
  return MoonfallOceanCycle::At(Result).Activity==Species?Result:-1.0;
 }
 inline FOpportunity Find(const MoonfallFishing::FSchoolStock (&Banks)[10],
      double Now,unsigned Visited,int Catches,int Species,int Preferred=-2){
  FOpportunity Best{};
  if(!std::isfinite(Now)||Now<0.0||Species<0||Species>=MoonfallFishing::LegendaryCount
     ||MoonfallFishing::LegendaryChance(Catches)==0)return Best;
  for(int Slot=0;Slot<10;++Slot){
   const int Province=Slot-1;
   if(Slot>0&&!(Visited&(1u<<Province)))continue;
   const auto& Bank=Banks[Slot];
   for(int Id=0;Id<MoonfallFishing::SchoolCount;++Id){
    if(MoonfallFishing::SchoolSpecies(Id)!=Species||Bank.Used[Id]<0
       ||Bank.Used[Id]>MoonfallFishing::SchoolCapacity||!std::isfinite(Bank.RecoverAt[Id])
       ||Bank.RecoverAt[Id]<0.0)continue;
    const double Earliest=Bank.Used[Id]==MoonfallFishing::SchoolCapacity&&Bank.RecoverAt[Id]>Now?Bank.RecoverAt[Id]:Now;
    const double Time=NextPhaseTime(Earliest,Species);
    if(Time<Now||!Bank.Available(Id,Time))continue;
    int Stock=0;
    for(int S=0;S<MoonfallFishing::SchoolCount;++S)
     if(MoonfallFishing::SchoolSpecies(S)==Species&&Bank.RecoverAt[S]>=0.0)Stock+=Bank.Remaining(S,Time);
    const double Wait=Time-Now;
    const bool Here=Province==Preferred,There=Best.Province==Preferred;
    if(Best.Province==-2||Wait<Best.WaitSeconds||
       (Wait==Best.WaitSeconds&&(Here!=There?Here:Stock>Best.MatchingStock)))
     Best={Province,Id,Wait,Stock};
   }
  }
  return Best;
 }
}
