#pragma once
#include "MoonfallNorthContinentLayout.h"
namespace MoonfallNorth {
struct FScenicProp {int X,Y,Radius,Height;};
inline constexpr int ScenicCount=12;
// Small deterministic groups on the existing plaza, outside the central
// clearing and every connected road corridor. Coordinates are local cm.
constexpr bool ScenicClear(int Zone,int X,int Y,int Radius){
 if(!ValidZone(Zone)||Radius<1||X-Radius<-ProvincePadHalfSizeCm||X+Radius>ProvincePadHalfSizeCm
 ||Y-Radius<-ProvincePadHalfSizeCm||Y+Radius>ProvincePadHalfSizeCm)return false;
 const double Margin=RoadHalfWidthCm+Radius+100;
 if(double(X)*X+double(Y)*Y<Margin*Margin)return false;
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
constexpr FScenicProp ScenicAt(int Zone,int Index){
 if((Zone!=0&&Zone!=1)||Index<0||Index>=ScenicCount)return {};
 int Found=0;
 for(int Y=-1200;Y<=1200;Y+=400)for(int X=-1200;X<=1200;X+=400){
  const int R=Zone==1?110:145;
  if(!ScenicClear(Zone,X,Y,R))continue;
  if(Found++==Index)return {X,Y,R,Zone==1?650+(Index%4)*90:140+(Index%4)*45};
 }
 return {};
}
constexpr bool ValidateScenery(){
 for(int Z=0;Z<2;++Z)for(int I=0;I<ScenicCount;++I){
  auto P=ScenicAt(Z,I);
  if(!ScenicClear(Z,P.X,P.Y,P.Radius)||P.Height<=0)return false;
 }
 return true;
}
static_assert(ValidateScenery(),"Scenic silhouettes must remain clear of roads");
}
