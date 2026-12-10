#pragma once
#include "MoonfallNorthTerrainPolicy.h"
namespace MoonfallNorth {
struct FScenicProp {int X,Y,Radius,Height;};
inline constexpr int ScenicCount=12;
inline constexpr int ExpandedScenicCount=48;
constexpr int ReferenceScenicCount(bool Expanded){return Expanded?ExpandedScenicCount:ScenicCount;}
// Small deterministic groups on the existing plaza, outside the central
// clearing and every connected road corridor. Coordinates are local cm.
constexpr bool ScenicClear(int Zone,int X,int Y,int Radius,bool Expanded=false){
 const int Extent=ReferenceExtent(Expanded);
 if(!ValidZone(Zone)||Radius<1||X-Radius<-Extent||X+Radius>Extent
 ||Y-Radius<-Extent||Y+Radius>Extent)return false;
 const double Margin=RoadHalfWidthCm+Radius+100;
 if(double(X)*X+double(Y)*Y<Margin*Margin)return false;
 if(Expanded&&AbsTerrain(X)<800+Radius&&AbsTerrain(Y)<800+Radius)return false;
 for(int B=0;B<ZoneCount;++B)if(Linked(Zone,B)){
  const double DX=ContinentCenters[B].Xcm-ContinentCenters[Zone].Xcm;
  const double DY=ContinentCenters[B].Ycm-ContinentCenters[Zone].Ycm;
  const double Dot=X*DX+Y*DY;
  if(Dot>0){
   const double Cross=X*DY-Y*DX;
   if(Cross*Cross<Margin*Margin*(DX*DX+DY*DY))return false;
  }
 }
 return true;
}
constexpr FScenicProp ScenicAt(int Zone,int Index,bool Expanded=false){
 if((Zone!=0&&Zone!=1)||Index<0||Index>=ReferenceScenicCount(Expanded))return {};
 int Found=0;
 if(Expanded){
  // Spread through a permuted 14x14 grid, rather than filling one edge.
  for(int K=0;K<196;++K){
   const int Cell=(K*73+Zone*17)%196;
   const int X=(Cell%14)*400-2600,Y=(Cell/14)*400-2600;
   const int R=(Zone==1?95:125)+(Cell%3)*12;
   if(!ScenicClear(Zone,X,Y,R,true))continue;
   if(Found++==Index)return {X,Y,R,Zone==1?590+(Cell%6)*85:120+(Cell%5)*55};
  }
  return {};
 }
 for(int Y=-1200;Y<=1200;Y+=400)for(int X=-1200;X<=1200;X+=400){
  const int R=Zone==1?110:145;
  if(!ScenicClear(Zone,X,Y,R))continue;
  if(Found++==Index)return {X,Y,R,Zone==1?650+(Index%4)*90:140+(Index%4)*45};
 }
 return {};
}
constexpr bool ValidateScenery(bool Expanded=false){
 for(int Z=0;Z<2;++Z)for(int I=0;I<ReferenceScenicCount(Expanded);++I){
  auto P=ScenicAt(Z,I,Expanded);
  if(!ScenicClear(Z,P.X,P.Y,P.Radius,Expanded)||P.Height<=0)return false;
 }
 return true;
}
// Additional biomes use their own proportions and a lower fixed budget.
inline constexpr int RegionalScenicCount=24;
struct FRegionalScenicProfile {int Radius,BaseHeight,Variation;bool bRounded;};
inline constexpr FRegionalScenicProfile RegionalScenicProfiles[7]={
 {135,65,35,true},    // tundra boulders
 {90,260,90,false},   // deadland standing stones
 {125,210,70,true},   // basin foliage
 {165,410,110,false}, // mountain rock spires
 {100,180,65,false},  // ruined columns
 {85,300,80,false},   // crystal pillars
 {115,350,100,false}  // obsidian monoliths
};
constexpr FScenicProp RegionalScenicAt(int Zone,int Index){
 if(Zone<2||!ValidZone(Zone)||Index<0||Index>=RegionalScenicCount)return {};
 const auto P=RegionalScenicProfiles[Zone-2];
 int Found=0;
 for(int K=0;K<196;++K){
  const int Cell=(K*73+Zone*17)%196;
  const int X=(Cell%14)*400-2600,Y=(Cell/14)*400-2600;
  if(!ScenicClear(Zone,X,Y,P.Radius,true))continue;
  if(Found++==Index)return {X,Y,P.Radius,P.BaseHeight+(Cell%5)*P.Variation};
 }
 return {};
}
constexpr bool ValidateRegionalScenery(){
 for(int Z=2;Z<ZoneCount;++Z)for(int I=0;I<RegionalScenicCount;++I){
  const auto P=RegionalScenicAt(Z,I);
  if(P.Height<=0||P.Radius<=0||P.Radius>165||!ScenicClear(Z,P.X,P.Y,P.Radius,true))return false;
 }
 return true;
}
static_assert(ValidateRegionalScenery(),"All seven additional biomes require safe regional scenery");
static_assert(ValidateScenery(true),"Expanded scenery must have 48 safe placements per zone");
static_assert(ValidateScenery(),"Scenic silhouettes must remain clear of roads");
}
