#pragma once
#include "MoonfallFishing.h"
#include "MoonfallOceanGathering.h"
#include "MoonfallRegionalDiscovery.h"

namespace MoonfallRegionalResourceForecast {
 struct FSnapshot {
  bool Valid=false;
  unsigned ReadyMaterials=0;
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
   if(C.Harvested[Type]>=MaxMaterialPerType)continue;
   const int Id=RegionalNode(Province,Type);
   const double At=C.ReadyAt[Id];
   if(!std::isfinite(At)||At<0.0)continue;
   if(C.Ready(Id,Now))Out.ReadyMaterials|=1u<<Type;
   else if(At>Now){
    const double Delay=At-Now;
    if(Out.NextMaterialSeconds<0.0||Delay<Out.NextMaterialSeconds)Out.NextMaterialSeconds=Delay;
   }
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
