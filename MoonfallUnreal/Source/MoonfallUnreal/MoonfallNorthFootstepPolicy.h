#pragma once
#include "MoonfallNorthContinentLayout.h"
namespace MoonfallNorth {
enum class EFootstepSurface:int { Stone, Leaves, Snow, Ash, Soil, Gravel, Masonry, Crystal, Obsidian, Count };
inline constexpr EFootstepSurface ProvinceFootsteps[ZoneCount]={
 EFootstepSurface::Stone,EFootstepSurface::Leaves,EFootstepSurface::Snow,
 EFootstepSurface::Ash,EFootstepSurface::Soil,EFootstepSurface::Gravel,
 EFootstepSurface::Masonry,EFootstepSurface::Crystal,EFootstepSurface::Obsidian
};
constexpr int FootstepSurface(int Zone,bool Road){
 return ValidZone(Zone)?static_cast<int>(Road?EFootstepSurface::Stone:ProvinceFootsteps[Zone]):-1;
}
constexpr bool OnFootstepRoad(int X,int Y){
 if(X< -1000000||X>1000000||Y< -1000000||Y>1000000)return false;
 for(int A=0;A<ZoneCount;++A)for(int B=A+1;B<ZoneCount;++B)if(Linked(A,B)){
  const auto P=ContinentCenters[A],Q=ContinentCenters[B];
  const double DX=Q.Xcm-P.Xcm,DY=Q.Ycm-P.Ycm;
  const double Dot=(X-P.Xcm)*DX+(Y-P.Ycm)*DY;
  const double L=DX*DX+DY*DY;
  if(Dot<=0||Dot>=L)continue;
  const double Cross=(X-P.Xcm)*DY-(Y-P.Ycm)*DX;
  if(Cross*Cross<=RoadHalfWidthCm*RoadHalfWidthCm*L)return true;
 }
 return false;
}
static_assert(OnFootstepRoad(0,6500)&&!OnFootstepRoad(3000,6500));
struct FFootstepResult { int Carry; bool Play; };
constexpr FFootstepResult AdvanceFootstep(int Carry,int Distance,bool Grounded){
 // One cue maximum per 200 ms sample; discard discontinuities, not footsteps.
 if(!Grounded||Distance<0||Distance>240||Carry<0||Carry>=110)return {0,false};
 if(Distance<3)return {0,false};
 const int Total=Carry+Distance;
 return {Total%110,Total>=110};
}
static_assert(!AdvanceFootstep(0,50,true).Play);
static_assert(AdvanceFootstep(70,50,true).Play&&AdvanceFootstep(70,50,true).Carry==10);
static_assert(!AdvanceFootstep(100,0,true).Play&&AdvanceFootstep(100,0,true).Carry==0);
static_assert(!AdvanceFootstep(100,241,true).Play&&!AdvanceFootstep(100,100,false).Play);
static_assert(FootstepSurface(2,false)==2&&FootstepSurface(2,true)==0&&FootstepSurface(-1,true)==-1);
}
