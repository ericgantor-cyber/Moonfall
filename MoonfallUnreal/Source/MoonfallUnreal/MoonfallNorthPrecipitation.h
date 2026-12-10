#pragma once
// Bounded deterministic positions for optional low-cost cube precipitation.
// Nine distinct deterministic motion profiles; no fog, collision, damage or new actors.
#include "MoonfallNorthClimate.h"
namespace MoonfallNorth {
inline constexpr int PrecipitationInstanceCount=48;
// Visual-only density tiers; deterministic positions and maximum instance
// count are unchanged. Unknown/custom negative quality uses a safe tier.
constexpr int PrecipitationBudget(int Quality){
 return Quality<=0?6:Quality==1?14:Quality==2?28:PrecipitationInstanceCount;
}
static_assert(PrecipitationBudget(0)==6&&PrecipitationBudget(3)==48);
inline constexpr int PrecipitationSteps=4000;
// Signed drift and fall in centimetres per 5Hz step. Gusts use an
// 80-step triangular offset, so the full cycle remains exactly repeatable.
struct FWeatherMotion {
 int DriftX, DriftY, Fall, Gust, HalfWidth, HalfDepth, HalfHeight, Tilt, DensityPercent;
};
inline constexpr FWeatherMotion WeatherMotion[ZoneCount]={
 { 6,  3, 19,  8, 3,3,4, 12, 75}, // snow flurries
 { 3,  2,  5,  4, 4,4,4,  0, 50}, // pine mist
 {16, -8, 27, 22, 4,3,5, 28,100}, // tundra snow
 {-5,  4,  9, 10, 3,2,4,-12, 65}, // grave ash
 { 7,  3, 48,  6, 2,2,12, 10, 90}, // warm rain
 {22, 12, 75, 26, 2,2,14, 25,100}, // high storm
 {14, -5,  7, 18, 4,2,4, 35, 75}, // rust dust
 {-3,  5,  4, 12, 2,3,5,-15, 60}, // astral haze
 {-20,14, 15, 30, 3,2,6,-35, 95}  // eclipse winds
};
static_assert(PrecipitationSteps%80==0);
constexpr int ClimatePrecipitationBudget(int Province,int Quality) {
 if(!ValidZone(Province))return 0;
 const int Max=PrecipitationBudget(Quality);
 const int Scaled=(Max*WeatherMotion[Province].DensityPercent+99)/100;
 return Scaled<1?1:Scaled;
}
// Slow deterministic weather fronts: a calm/build/peak/ease cycle.
// Density never exceeds the selected graphics tier or regional budget.
inline constexpr int WeatherFrontSteps=400;
constexpr int WeatherFrontPercent(int Province,int Step){
 if(!ValidZone(Province)||Step<0)return 0;
 const int Phase=(Step%WeatherFrontSteps+Province*37)%WeatherFrontSteps;
 const int Triangle=Phase<200?Phase:400-Phase;
 return 35+Triangle*65/200;
}
constexpr int FrontPrecipitationBudget(int Province,int Quality,int Step){
 const int Base=ClimatePrecipitationBudget(Province,Quality);
 if(Base==0||Step<0)return 0;
 return (Base*WeatherFrontPercent(Province,Step)+99)/100;
}
constexpr bool ValidWeatherFronts(){
 for(int P=0;P<ZoneCount;++P)for(int Q=0;Q<4;++Q)
  for(int T=0;T<WeatherFrontSteps;++T){
   const int Count=FrontPrecipitationBudget(P,Q,T);
   if(Count<1||Count>ClimatePrecipitationBudget(P,Q))return false;
  }
 return WeatherFrontPercent(-1,0)==0&&FrontPrecipitationBudget(0,3,-1)==0;
}
static_assert(ValidWeatherFronts(),"Weather fronts must respect regional quality budgets");
struct FPrecipitationPoint {
 int Xcm, Ycm, Zcm;
 int HalfWidthCm, HalfDepthCm, HalfHeightCm;
 int TiltDegrees;
};
constexpr int PositiveMod(int A,int M) {
 return ((A%M)+M)%M;
}
constexpr FPrecipitationPoint PrecipitationAt(int Province,int Slot,int Step) {
 if (!ValidZone(Province) || Slot<0 || Slot>=PrecipitationInstanceCount
     || Step<0) return {};
 const auto& M=WeatherMotion[Province];
 const int Phase=Step%PrecipitationSteps;
 const int GustPhase=(Phase+Slot*7)%80;
 const int Triangle=GustPhase<40?GustPhase:80-GustPhase;
 const int Offset=(Triangle-20)*M.Gust/20;
 const int X=PositiveMod(Slot*151+Phase*M.DriftX+Offset,800)-400;
 const int Y=PositiveMod(Slot*113+Phase*M.DriftY-Offset/2,800)-400;
 const int Z=120+PositiveMod(Slot*131-Phase*M.Fall,500);
 return {X,Y,Z,M.HalfWidth,M.HalfDepth,M.HalfHeight,M.Tilt};
}
// The full motion cycle is a multiple of each spatial wrap period.
static_assert(PrecipitationSteps%800==0&&PrecipitationSteps%500==0);
constexpr bool ValidPrecipitation() {
 for(int P=0;P<ZoneCount;++P){
  const auto& M=WeatherMotion[P];
  if(M.Fall<1||M.Fall>75||M.Gust<0||M.Gust>30||M.DensityPercent<1||M.DensityPercent>100||M.Tilt< -35||M.Tilt>35)return false;
  for(int Q=0;Q<=3;++Q)if(ClimatePrecipitationBudget(P,Q)<1||ClimatePrecipitationBudget(P,Q)>PrecipitationBudget(Q))return false;
 }
 for(int P=0;P<ZoneCount;++P)
  for(int S=0;S<PrecipitationInstanceCount;++S)
   for(int T=0;T<30;++T) {
    const auto V=PrecipitationAt(P,S,T);
    if(V.Xcm< -400 || V.Xcm>400 || V.Ycm< -400 || V.Ycm>400
       || V.Zcm<120 || V.Zcm>=620
       || V.HalfWidthCm<1 || V.HalfHeightCm>14) return false;
   }
 return PrecipitationAt(-1,0,0).Zcm==0
  && PrecipitationAt(0,PrecipitationInstanceCount,0).Zcm==0
  && PrecipitationAt(0,0,-1).Zcm==0;
}
static_assert(ValidPrecipitation(),
 "Northern precipitation preview must remain small and bounded");
// Optional autumn leaf mode replaces (never adds to) the local mist budget.
constexpr int AutumnLeafBudget(int Quality){return Quality<=0?0:Quality==1?8:Quality==2?16:24;}
constexpr FPrecipitationPoint AutumnLeafAt(int Slot,int Step){
 if(Slot<0||Slot>=24||Step<0)return {};
 const int Phase=Step%PrecipitationSteps;
 const int T=(Phase+Slot*11)%80;
 const int Swing=T<40?T-20:60-T;
 return {PositiveMod(Slot*151+Phase*7+Swing*3,800)-400,
  PositiveMod(Slot*113+Phase*3-Swing*2,800)-400,
  50+PositiveMod(Slot*131-Phase*9,500),4,2,1,Swing*3};
}
constexpr bool ValidAutumnLeaves(){
 for(int Q=-1;Q<6;++Q)if(AutumnLeafBudget(Q)>24||AutumnLeafBudget(Q)<0)return false;
 for(int S=0;S<24;++S)for(int T=0;T<80;++T){
  const auto P=AutumnLeafAt(S,T);
  if(P.Xcm< -400||P.Xcm>=400||P.Ycm< -400||P.Ycm>=400||P.Zcm<50||P.Zcm>=550
    ||P.HalfHeightCm!=1||P.TiltDegrees< -60||P.TiltDegrees>60)return false;
 }
 return AutumnLeafAt(-1,0).Zcm==0&&AutumnLeafAt(24,0).Zcm==0&&AutumnLeafAt(0,-1).Zcm==0;
}
static_assert(ValidAutumnLeaves(),"Autumn leaf preview must remain bounded");
} // namespace MoonfallNorth
