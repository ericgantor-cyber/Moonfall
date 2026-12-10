#pragma once
#include "MoonfallNorthContinentLayout.h"
namespace MoonfallNorth {
// Decorative ellipsoid silhouettes, never navigable terrain or collision.
struct FScenicRelief {int Zone,X,Y,HalfX,HalfY,HalfZ,CenterZ;};
inline constexpr FScenicRelief ScenicRelief[]={
 {0,-1250,-2200,560,420,430,90},
 {0,-400,-2250,550,460,560,100},
 {0,500,-2300,620,440,370,70},
 {0,1400,-2250,480,520,490,90},
 {0,-3600,-3900,730,480,320,-110},
 {0,-1900,-4600,620,350,230,-110},
 {0,1200,-4100,920,510,420,-110},
 {0,3500,-4700,500,360,180,-110},
 {1,-4800,-1000,680,650,540,0},
 {1,-5200,100,900,680,710,0},
 {1,-4900,1350,750,650,600,0},
 {1,-3200,2500,640,550,410,0}
};
inline constexpr int ScenicReliefCount=sizeof(ScenicRelief)/sizeof(ScenicRelief[0]);
constexpr bool ReliefClear(const FScenicRelief& P){
 if(P.Zone<0||P.Zone>1||P.HalfX<100||P.HalfX>1000||P.HalfY<100||P.HalfY>1000
    ||P.HalfZ<100||P.HalfZ>1000||P.CenterZ< -200||P.CenterZ>200)return false;
 const auto C=ContinentCenters[P.Zone];
 const double X=C.Xcm+P.X,Y=C.Ycm+P.Y;
 // Conservative enclosing circle, with padding for the visual corridor.
 const double R=(P.HalfX>P.HalfY?P.HalfX:P.HalfY)+100.0;
 for(int A=0;A<ZoneCount;++A){
  const auto U=ContinentCenters[A];
  if(X>U.Xcm-ProvincePadHalfSizeCm-R&&X<U.Xcm+ProvincePadHalfSizeCm+R
     &&Y>U.Ycm-ProvincePadHalfSizeCm-R&&Y<U.Ycm+ProvincePadHalfSizeCm+R)return false;
  for(int B=A+1;B<ZoneCount;++B)if(Linked(A,B)){
   const auto V=ContinentCenters[B];
   const double DX=V.Xcm-U.Xcm,DY=V.Ycm-U.Ycm,Len=DX*DX+DY*DY;
   if(Len<=0)return false;
   const double T=((X-U.Xcm)*DX+(Y-U.Ycm)*DY)/Len;
   const double S=T<0?0:T>1?1:T;
   const double EX=X-U.Xcm-S*DX,EY=Y-U.Ycm-S*DY;
   const double Margin=R+RoadHalfWidthCm;
   if(EX*EX+EY*EY<Margin*Margin)return false;
  }
 }
 return true;
}
constexpr bool ValidScenicRelief(){
 for(const auto& P:ScenicRelief)if(!ReliefClear(P))return false;
 return ScenicReliefCount==12;
}
static_assert(ValidScenicRelief(),"Relief silhouettes must not intersect existing travel pads or roads");
}
