#pragma once
#include "MoonfallNorthTerrainPolicy.h"
namespace MoonfallNorth {
inline constexpr int CorridorSegments=32;
inline constexpr int CorridorColumns=9;
inline constexpr int CorridorMaxHalfWidth=1400;
constexpr double CorridorT(int Row){
 // Extend just inside the enlarged pads, so their meshes overlap at flat seams.
 return (ExpandedTerrainExtent-200.0)/14000.0+
  (1.0-2.0*(ExpandedTerrainExtent-200.0)/14000.0)*Row/CorridorSegments;
}
constexpr int CorridorHalfWidth(int Row){
 const int Ramp=MinTerrain(Row,CorridorSegments-Row);
 return RoadHalfWidthCm+MinTerrain(1000,Ramp*125);
}
constexpr int CorridorHeight(int Row,int Column){
 const int Width=CorridorHalfWidth(Row);
 const int Lateral=AbsTerrain(Column-CorridorColumns/2)*Width/(CorridorColumns/2);
 // Raised shoulders, flat road and flat seam at both ends.
 return MinTerrain(MinTerrain(Row,CorridorSegments-Row)*10,
  MaxTerrain(0,Lateral-RoadHalfWidthCm-100)/8);
}
constexpr bool ValidCorridor(){
 if(!Linked(0,1)||CorridorT(0)<=0||CorridorT(CorridorSegments)>=1)return false;
 for(int R=0;R<=CorridorSegments;++R){
  if(CorridorHalfWidth(R)<RoadHalfWidthCm||CorridorHalfWidth(R)>CorridorMaxHalfWidth)return false;
  for(int C=0;C<CorridorColumns;++C){
   const int H=CorridorHeight(R,C);
   if(H<0||H>120)return false;
   if((R==0||R==CorridorSegments||C==CorridorColumns/2)&&H!=0)return false;
   if(C+1<CorridorColumns&&AbsTerrain(H-CorridorHeight(R,C+1))>50)return false;
   if(R<CorridorSegments&&AbsTerrain(H-CorridorHeight(R+1,C))>25)return false;
  }
 }
 return true;
}
static_assert(ValidCorridor(),"Reference corridor requires bounded widths and flat seams");
}
