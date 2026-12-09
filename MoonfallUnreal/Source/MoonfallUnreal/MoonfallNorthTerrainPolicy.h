#pragma once
#include "MoonfallNorthContinentLayout.h"
namespace MoonfallNorth {
inline constexpr int TerrainStep=100;
inline constexpr int TerrainSide=31;
constexpr int AbsTerrain(int V){return V<0?-V:V;}
constexpr int MinTerrain(int A,int B){return A<B?A:B;}
constexpr int MaxTerrain(int A,int B){return A>B?A:B;}
constexpr int TerrainHeight(int Zone,int X,int Y){
 if((Zone!=0&&Zone!=1)||X< -1500||X>1500||Y< -1500||Y>1500)return 0;
 // Flat pad boundary and central square; conservative extra clearance around roads.
 int Clearance=MinTerrain(1500-AbsTerrain(X),1500-AbsTerrain(Y));
 Clearance=MinTerrain(Clearance,MaxTerrain(AbsTerrain(X),AbsTerrain(Y))-650);
 for(int B=0;B<ZoneCount;++B)if(Linked(Zone,B)){
  const int DX=ContinentCenters[B].Xcm-ContinentCenters[Zone].Xcm;
  const int DY=ContinentCenters[B].Ycm-ContinentCenters[Zone].Ycm;
  // Infinite line is intentionally more conservative than the actual road ray.
  const int Distance=AbsTerrain(X*DY-Y*DX)/(AbsTerrain(DX)+AbsTerrain(DY));
  Clearance=MinTerrain(Clearance,Distance-RoadHalfWidthCm-150);
 }
 const int Cap=Zone==0?100:140;
 return MaxTerrain(0,MinTerrain(Cap,Clearance/4));
}
constexpr bool ValidTerrain(){
 for(int Z=0;Z<2;++Z){
  bool Elevated=false;
  for(int Y=-1500;Y<=1500;Y+=TerrainStep)for(int X=-1500;X<=1500;X+=TerrainStep){
   const int H=TerrainHeight(Z,X,Y);
   Elevated=Elevated||H>0;
   if(H<0||H>140)return false;
   if((AbsTerrain(X)==1500||AbsTerrain(Y)==1500||MaxTerrain(AbsTerrain(X),AbsTerrain(Y))<=650)&&H!=0)return false;
   if(X<1500&&AbsTerrain(H-TerrainHeight(Z,X+TerrainStep,Y))>25)return false;
   if(Y<1500&&AbsTerrain(H-TerrainHeight(Z,X,Y+TerrainStep))>25)return false;
  }
  if(!Elevated)return false;
 }
 return TerrainHeight(-1,0,0)==0;
}
static_assert(ValidTerrain(),"Terrain requires bounded gentle slopes and flat exits");
}
