#pragma once
#include "MoonfallFishing.h"
#include "MoonfallOceanGathering.h"
#include "MoonfallRegionalDiscovery.h"

namespace MoonfallRegionalResourceForecast {
 struct FSnapshot {
  bool Valid=false;
  unsigned ReadyMaterials=0,CappedMaterials=0;
  // -1 = unavailable/invalid, 0 = ready, positive = seconds until renewal.
  double MaterialSeconds[4]={-1.0,-1.0,-1.0,-1.0};
  double NextMaterialSeconds=-1.0,NextSchoolSeconds=-1.0;
  int SchoolStock=0;
 };
 inline FSnapshot Read(const MoonfallOceanGathering::FCollection& C,
     const MoonfallFishing::FSchoolStock (&Banks)[10],int Province,unsigned Visited,double Now){
  using namespace MoonfallOceanGathering;
  FSnapshot Out{};
  if(!MoonfallNorth::ValidZone(Province)||!(Visited&(1u<<Province))||
     !std::isfinite(Now)||Now<0.0||C.Materials()<0||
     !std::isfinite(Now+RespawnSeconds)||Now+RespawnSeconds<=Now)return Out;
  Out.Valid=true;
  for(int Type=0;Type<4;++Type){
   if(C.Harvested[Type]>=MaxMaterialPerType){Out.CappedMaterials|=1u<<Type;continue;}
   const int Id=RegionalNode(Province,Type);
   const double Delay=C.RemainingCooldown(Id,Now);
   Out.MaterialSeconds[Type]=Delay;
   if(Delay==0.0)Out.ReadyMaterials|=1u<<Type;
   else if(Delay>0.0&&(Out.NextMaterialSeconds<0.0||Delay<Out.NextMaterialSeconds))
    Out.NextMaterialSeconds=Delay;
  }
  if(C.CanCatch()){
   const auto Supply=MoonfallFishing::SchoolSupply(Banks[Province+1],Now);
   const int Capacity=MaxSessionCatches-C.Catches();
   Out.SchoolStock=Supply.Ready<Capacity?Supply.Ready:Capacity;
   if(Out.SchoolStock<Capacity)Out.NextSchoolSeconds=Supply.NextSeconds;
  }
  return Out;
 }
}
