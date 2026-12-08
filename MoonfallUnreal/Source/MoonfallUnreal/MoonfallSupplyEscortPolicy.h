#pragma once
#include <cmath>

namespace MoonfallSupplyEscort {
 inline bool Live(double Now,double Expiry) {
  return std::isfinite(Now)&&std::isfinite(Expiry)&&Now>=0.0&&Expiry>Now;
 }
 inline bool Offer(double Now,double Expiry,double Distance) {
  return Live(Now,Expiry)&&Expiry-Now>20.0&&std::isfinite(Distance)&&Distance>220.0;
 }
 // The director advances at most 75 units on its four-second pulse.
 // Reserve a full extra pulse for the first navigation/arrival check.
 // This is a minimum straight-line budget, not a guarantee of safe travel.
 inline double MinimumRouteSeconds(double Distance) {
  if(!std::isfinite(Distance)||Distance<0.0)return -1.0;
  const double Travel=Distance>40.0?Distance-40.0:0.0;
  return (std::ceil(Travel/75.0)+1.0)*4.0;
 }
 inline bool FeasibleOffer(double Now,double Expiry,double Distance) {
  if(!Offer(Now,Expiry,Distance))return false;
  const double Minimum=MinimumRouteSeconds(Distance);
  return std::isfinite(Minimum)&&Minimum>=0.0&&Expiry-Now>Minimum;
 }
 inline bool Nearby(double DistanceSq,double Height) {
  return std::isfinite(DistanceSq)&&DistanceSq>=0.0&&DistanceSq<=350.0*350.0
      &&std::isfinite(Height)&&std::abs(Height)<=150.0;
 }
 inline bool ForwardStep(double Before,double After,double MovedSq) {
  return std::isfinite(Before)&&std::isfinite(After)&&Before>=0.0&&After>=0.0
      &&std::isfinite(MovedSq)&&MovedSq>1.0&&Before-After>1.0;
 }
 // Only the director's swept move may advance a pending delivery.
 // Allow tiny transform noise, but not displacement between travel pulses.
 inline bool ContinuousPosition(double DistanceSq,double Height){
  return std::isfinite(DistanceSq)&&DistanceSq>=0.0&&DistanceSq<=1.0
      &&std::isfinite(Height)&&std::abs(Height)<=1.0;
 }
 // A normal road step is at most 75 horizontal units and 35 vertical.
 // A small numerical tolerance preserves swept movement at the boundary.
 inline bool CreditableMove(double MovedSq,double Height) {
  return std::isfinite(MovedSq)&&MovedSq>=0.0&&MovedSq<=76.0*76.0
      &&std::isfinite(Height)&&std::abs(Height)<=36.0;
 }
 // Count only attempted travel pulses, not weather or conversation holds.
 // The existing route lifetime is shorter than 63 director pulses.
 constexpr int RoadStallCount(int Previous,bool Forward,bool Arrived){
  return Forward||Arrived?0:Previous<0?1:Previous>=63?63:Previous+1;
 }
 constexpr bool RetryRoadDetour(int Stalls){return Stalls>=2&&Stalls<=62&&Stalls%2==0;}
 static_assert(RoadStallCount(63,false,false)==63);
 static_assert(RetryRoadDetour(2)&&!RetryRoadDetour(3));
 inline bool Arrived(double Distance,double Height) {
  return std::isfinite(Distance)&&Distance>=0.0&&Distance<=40.0
      &&std::isfinite(Height)&&std::abs(Height)<=150.0;
 }
 // Shared abandonment deadline for the simulation and the tracker.
 // Retreat is bounded to the existing ambient simulation pulse. Never
 // pursue a hero, run across different floors or extend the event lifetime.
 inline bool ShouldRetreat(double DistanceSq,double Height,double Now,double Expiry) {
  return Live(Now,Expiry)&&std::isfinite(DistanceSq)&&DistanceSq>=0.0
      &&DistanceSq<1000.0*1000.0&&std::isfinite(Height)&&std::abs(Height)<=150.0;
 }
 // A retreat goal stays within the encounter's province. Rotate through
 // outward directions after blocked pulses; never choose a goal closer
 // to the attacker. Candidate selection does not perform navigation queries.
 struct FRetreatGoal { double X=0.0,Y=0.0; bool Valid=false; };
 inline FRetreatGoal RetreatGoal(double X,double Y,double HeroX,double HeroY,
     double ForwardX,double ForwardY,double MinX,double MaxX,int Stalls){
  if(!std::isfinite(X)||!std::isfinite(Y)||!std::isfinite(HeroX)||!std::isfinite(HeroY)
     ||!std::isfinite(MinX)||!std::isfinite(MaxX)||MinX>=MaxX||X<MinX||X>=MaxX)return {};
  const double DX=X-HeroX,DY=Y-HeroY;
  const double Distance=std::hypot(DX,DY);
  if(!std::isfinite(Distance))return {};
  const double AX=Distance>0.001?DX:ForwardX,AY=Distance>0.001?DY:ForwardY;
  const double Length=std::hypot(AX,AY);
  if(!std::isfinite(Length)||Length<=0.001)return {};
  const double UX=AX/Length,UY=AY/Length;
  constexpr double C[]={1.0,0.7071067811865476,0.7071067811865476,0.0,0.0};
  constexpr double S[]={0.0,0.7071067811865476,-0.7071067811865476,1.0,-1.0};
  const int Start=Stalls>0?Stalls%5:0;
  for(int I=0;I<5;++I){
   const int J=(Start+I)%5;
   const double GX=X+350.0*(UX*C[J]-UY*S[J]),GY=Y+350.0*(UY*C[J]+UX*S[J]);
   if(!std::isfinite(GX)||!std::isfinite(GY)||GX<MinX||GX>=MaxX)continue;
   if(std::hypot(GX-HeroX,GY-HeroY)>Distance+1.0)return {GX,GY,true};
  }
  return {};
 }
 inline int ReturnSeconds(double Now,double LastNearby) {
  if(!std::isfinite(Now)||!std::isfinite(LastNearby)||Now<0.0||LastNearby<0.0||Now<LastNearby)return 0;
  const double Remaining=20.0-(Now-LastNearby);
  return Remaining>0.0?static_cast<int>(std::ceil(Remaining)):0;
 }
 // A trader waits for a temporarily separated escort, but never beyond the
 // existing abandonment window. Invalid or expired return clocks cannot hold it.
 inline bool WaitForEscort(bool hasEscort,bool nearby,int returnSeconds){
  return hasEscort&&!nearby&&returnSeconds>0&&returnSeconds<=20;
 }
 // Display the same finite deadline that governs arrival and expiration.
 inline int DeliverySeconds(double Now,double Expiry){
  if(!Live(Now,Expiry))return 0;
  const double Remaining=Expiry-Now;
  return Remaining>=180.0?180:static_cast<int>(std::ceil(Remaining));
 }
 inline int Progress(double Initial,double Remaining) {
  if(!std::isfinite(Initial)||Initial<=0.0||!std::isfinite(Remaining)||Remaining<0.0)return 0;
  if(Remaining>=Initial)return 0;
  const double P=100.0*(1.0-Remaining/Initial);
  return P>=99.0?99:static_cast<int>(std::floor(P+0.5));
 }
}
