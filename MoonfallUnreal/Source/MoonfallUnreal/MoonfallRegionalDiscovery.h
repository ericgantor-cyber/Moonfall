#pragma once
#include "MoonfallRegionalFishing.h"
namespace MoonfallRegionalDiscovery {
 constexpr unsigned Mask=(1u<<MoonfallNorth::ZoneCount)-1u;
 enum EMilestone : unsigned { VisitBit=1u, FishBit=2u, GatherBit=4u };
 constexpr unsigned MilestoneMask(unsigned Visited,unsigned Caught,unsigned Harvested,int Id) {
  if(!MoonfallNorth::ValidZone(Id)) return 0u;
  const unsigned Bit=1u<<Id;
  return ((Visited&Bit)?VisitBit:0u)|((Caught&Bit)?FishBit:0u)|((Harvested&Bit)?GatherBit:0u);
 }
 constexpr unsigned DeliveryMissing(unsigned Progress,bool Fish,bool Kelp,bool Mineral,bool TonicSpace) {
  return ((Progress&7u)==7u?0u:1u)|(!Fish?2u:0u)|(!Kelp?4u:0u)|(!Mineral?8u:0u)|(!TonicSpace?16u:0u);
 }
 // Prefer the most advanced unfinished province, retaining catalog order
 // for ties. This is a display suggestion only, never a delivery authorization.
 constexpr int NextUnfinished(unsigned Visited,unsigned Caught,unsigned Harvested,unsigned Delivered) {
  int Best=-1,BestScore=-1;
  for(int I=0;I<MoonfallNorth::ZoneCount;++I) {
   if(Delivered&(1u<<I)) continue;
   const unsigned M=MilestoneMask(Visited,Caught,Harvested,I);
   const int Score=int(bool(M&VisitBit))+int(bool(M&FishBit))+int(bool(M&GatherBit));
   if(Score>BestScore) {Best=I;BestScore=Score;}
  }
  return Best;
 }
 // Exact next delivery requirements: each missing regional activity and
 // each missing supply is one outstanding step, not one combined blocker.
 struct FDeliveryPlan {
  int Province=-1;
  unsigned MissingMilestones=0,MissingSupplies=0;
  int Steps=0;
  constexpr bool Ready()const{return Province>=0&&Steps==0;}
 };
 constexpr int BitCount(unsigned Bits){
  int Count=0;while(Bits){Count+=int(Bits&1u);Bits>>=1;}return Count;
 }
 constexpr FDeliveryPlan PlanDelivery(unsigned Visited,unsigned Caught,unsigned Harvested,
      unsigned Delivered,const unsigned (&Missing)[MoonfallNorth::ZoneCount]){
  FDeliveryPlan Best{};
  if((Visited|Caught|Harvested|Delivered)&~Mask)return Best;
  for(int Id=0;Id<MoonfallNorth::ZoneCount;++Id){
   if((Delivered&(1u<<Id))||(Missing[Id]&~31u))continue;
   const unsigned Activities=7u&~MilestoneMask(Visited,Caught,Harvested,Id);
   const unsigned Supplies=Missing[Id]&30u;
   const int Steps=BitCount(Activities)+BitCount(Supplies);
   if(Best.Province<0||Steps<Best.Steps||
      (Steps==Best.Steps&&BitCount(Activities)<BitCount(Best.MissingMilestones)))
    Best={Id,Activities,Supplies,Steps};
  }
  return Best;
 }
 struct FProgress {
  unsigned Visited=0,Caught=0,Harvested=0;
  static bool Mark(unsigned& Bits,int Id) {
   if(!MoonfallNorth::ValidZone(Id)) return false;
   const unsigned Bit=1u<<Id;
   if(Bits&Bit) return false;
   Bits|=Bit; return true;
  }
  bool Visit(int Id) { return Mark(Visited,Id); }
  bool Fish(int Id) { return Mark(Caught,Id); }
  bool Gather(int Id) { return Mark(Harvested,Id); }
  int Milestones(int Id) const {
   if(!MoonfallNorth::ValidZone(Id)) return 0;
   const unsigned Bit=1u<<Id;
   return int(bool(Visited&Bit))+int(bool(Caught&Bit))+int(bool(Harvested&Bit));
  }
  unsigned MilestoneBits(int Id) const { return MilestoneMask(Visited,Caught,Harvested,Id); }
  bool HasVisited(int Id) const { return MoonfallNorth::ValidZone(Id)&&(Visited&(1u<<Id)); }
  bool Complete(int Id) const { return MoonfallNorth::ValidZone(Id)&&((Visited&Caught&Harvested)&(1u<<Id)); }
  static int Count(unsigned Bits) {
   int N=0; for(int I=0;I<MoonfallNorth::ZoneCount;++I) if(Bits&(1u<<I)) ++N;
   return N;
  }
  int Completed() const { return Count(Visited&Caught&Harvested); }
  bool Valid() const { return ((Visited|Caught|Harvested)&~Mask)==0; }
 };
}
