#pragma once
#include "MoonfallNorthContinentLayout.h"
namespace MoonfallNorth {
inline constexpr int TerrainStep=100;
inline constexpr int TerrainSide=31;
inline constexpr int ExpandedTerrainStep=200;
inline constexpr int TerrainExtent=1500,ExpandedTerrainExtent=3000;
constexpr int ReferenceExtent(bool Expanded){return Expanded?ExpandedTerrainExtent:TerrainExtent;}
constexpr int AbsTerrain(int V){return V<0?-V:V;}
constexpr int MinTerrain(int A,int B){return A<B?A:B;}
constexpr int MaxTerrain(int A,int B){return A>B?A:B;}
// Each province has its own bounded landform. The profile is a second
// height ceiling, not an additive displacement: roads remain flat.
constexpr int LandformCeiling(int Zone,int X,int Y){
 if(!ValidZone(Zone))return 0;
 switch(Zone){
 case 0:return 100+AbsTerrain(Y+350)/8; // coastal terraces
 case 1:return 75+AbsTerrain(X-Y)/8;   // wooded diagonal valley
 case 2:return 65+AbsTerrain(X)/20;   // broad tundra
 case 3:return 80+AbsTerrain(Y)/6;    // barrens escarpments
 case 4:return 45+AbsTerrain(X+Y)/10; // central basin
 case 5:return 520;                   // retain full summit relief
 case 6:return 90+AbsTerrain(X)/10;   // ruined terraces
 case 7:return 65+AbsTerrain(X-Y)/7;  // crystal valley
 case 8:return 140+AbsTerrain(Y)/8;   // highlands
 default:return 0;
 }
}
constexpr int TerrainHeight(int Zone,int X,int Y,bool Expanded=false){
 const int Extent=ReferenceExtent(Expanded);
 if(!ValidZone(Zone)||X< -Extent||X>Extent||Y< -Extent||Y>Extent)return 0;
 // Flat pad boundary and central square; conservative extra clearance around roads.
 int Clearance=MinTerrain(Extent-AbsTerrain(X),Extent-AbsTerrain(Y));
 Clearance=MinTerrain(Clearance,MaxTerrain(AbsTerrain(X),AbsTerrain(Y))-650);
 for(int B=0;B<ZoneCount;++B)if(Linked(Zone,B)){
  const int DX=ContinentCenters[B].Xcm-ContinentCenters[Zone].Xcm;
  const int DY=ContinentCenters[B].Ycm-ContinentCenters[Zone].Ycm;
  // Behind the road origin, distance to the origin is a conservative
  // lower bound; ahead, use a conservative perpendicular distance.
  // This preserves the approach while allowing hills on the opposite side.
  const int Distance=X*DX+Y*DY<=0?MaxTerrain(AbsTerrain(X),AbsTerrain(Y)):
   AbsTerrain(X*DY-Y*DX)/(AbsTerrain(DX)+AbsTerrain(DY));
  Clearance=MinTerrain(Clearance,Distance-RoadHalfWidthCm-150);
 }
 constexpr int Caps[ZoneCount]={320,380,180,280,240,520,210,360,440};
 const int Cap=Expanded?Caps[Zone]:(Zone==0?100:140);
 const int Limit=Expanded?MinTerrain(Cap,LandformCeiling(Zone,X,Y)):Cap;
 return MaxTerrain(0,MinTerrain(Limit,Clearance/4));
}
constexpr bool ValidTerrain(bool Expanded=false){
 const int Extent=ReferenceExtent(Expanded),Step=Expanded?ExpandedTerrainStep:TerrainStep;
 for(int Z=0;Z<ZoneCount;++Z){
  bool Elevated=false;
  for(int Y=-Extent;Y<=Extent;Y+=Step)for(int X=-Extent;X<=Extent;X+=Step){
   const int H=TerrainHeight(Z,X,Y,Expanded);
   Elevated=Elevated||H>0;
   if(H<0||H>(Expanded?520:140))return false;
   if((AbsTerrain(X)==Extent||AbsTerrain(Y)==Extent||MaxTerrain(AbsTerrain(X),AbsTerrain(Y))<=650)&&H!=0)return false;
   if(X<Extent&&AbsTerrain(H-TerrainHeight(Z,X+Step,Y,Expanded))>Step/4)return false;
   if(X<Extent&&Y<Extent&&AbsTerrain(H-TerrainHeight(Z,X+Step,Y+Step,Expanded))>Step/2)return false;
   for(int B=0;B<ZoneCount;++B)if(Linked(Z,B)){
    const int DX=ContinentCenters[B].Xcm-ContinentCenters[Z].Xcm,DY=ContinentCenters[B].Ycm-ContinentCenters[Z].Ycm;
    const double Cross=double(X)*DY-double(Y)*DX;
    if(X*DX+Y*DY>=0&&Cross*Cross<=double(RoadHalfWidthCm)*RoadHalfWidthCm*(double(DX)*DX+double(DY)*DY)&&H!=0)return false;
   }
   if(Y<Extent&&AbsTerrain(H-TerrainHeight(Z,X,Y+Step,Expanded))>Step/4)return false;
  }
  if(!Elevated)return false;
 }
 return TerrainHeight(-1,0,0)==0;
}
constexpr int SamplePeak(int Zone){
 int Peak=0;
 for(int Y=-ExpandedTerrainExtent;Y<=ExpandedTerrainExtent;Y+=ExpandedTerrainStep)
  for(int X=-ExpandedTerrainExtent;X<=ExpandedTerrainExtent;X+=ExpandedTerrainStep)
   Peak=MaxTerrain(Peak,TerrainHeight(Zone,X,Y,true));
 return Peak;
}
static_assert(SamplePeak(5)>SamplePeak(2),"Summits must rise higher than tundra");
static_assert(LandformCeiling(4,1000,-1000)<LandformCeiling(4,1000,1000),"Basin needs a distinct valley axis");
static_assert(ValidTerrain(true),"Expanded terrain requires bounded gentle slopes and flat exits");
static_assert(ValidTerrain(),"Terrain requires bounded gentle slopes and flat exits");
}
