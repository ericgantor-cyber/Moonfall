#pragma once
#include <cmath>

namespace MoonfallLootPickup {
 constexpr double ReachXY=250.0;
 constexpr double ReachZ=150.0;
 // Bound each axis before squaring: even finite coordinates can overflow
 // during subtraction or distance calculation. Keep the output unchanged
 // for rejected positions so callers cannot accidentally sort a bad drop.
 inline bool TryReachDistance(double DX,double DY,double DZ,double& OutDistanceSq){
  if(!std::isfinite(DX)||!std::isfinite(DY)||!std::isfinite(DZ)
     ||std::abs(DX)>ReachXY||std::abs(DY)>ReachXY||std::abs(DZ)>ReachZ)return false;
  const double DistanceSq=DX*DX+DY*DY;
  if(DistanceSq>ReachXY*ReachXY)return false;
  OutDistanceSq=DistanceSq;
  return true;
 }
 // Keep the cylindrical reach contract separate from physical pickup order.
 struct FOrder { double DistanceSq; unsigned Identity; double Height=0.0; };
 inline bool Valid(const FOrder& A) {
  return std::isfinite(A.DistanceSq)&&A.DistanceSq>=0.0&&A.DistanceSq<=ReachXY*ReachXY
      &&std::isfinite(A.Height)&&std::abs(A.Height)<=ReachZ;
 }
 // Only automatic pickup with insufficient space changes priority. Manual
 // pickup and an unconstrained bag preserve nearest-first behavior.
 constexpr bool PrioritizeQuality(bool Automatic,int Room,int Candidates) {
  return Automatic&&Room>0&&Candidates>Room;
 }
 struct FQuality {int Rarity=0;int Tier=0;};
 constexpr bool ValidQuality(const FQuality& Q){return Q.Rarity>=0&&Q.Rarity<=5&&Q.Tier>=1&&Q.Tier<=25;}
 inline bool Before(const FOrder& A,const FOrder& B) {
  const bool AV=Valid(A),BV=Valid(B);
  if(AV!=BV)return AV;
  if(AV){
   // Validated components are bounded; adding vertical distance cannot overflow.
   const double ASpatial=A.DistanceSq+A.Height*A.Height;
   const double BSpatial=B.DistanceSq+B.Height*B.Height;
   if(ASpatial!=BSpatial)return ASpatial<BSpatial;
  }
  return A.Identity<B.Identity;
 }
 inline bool QualityBefore(const FOrder& A,const FQuality& AQ,const FOrder& B,const FQuality& BQ){
  const bool AV=Valid(A)&&ValidQuality(AQ),BV=Valid(B)&&ValidQuality(BQ);
  if(AV!=BV)return AV;
  if(AV&&AQ.Rarity!=BQ.Rarity)return AQ.Rarity>BQ.Rarity;
  if(AV&&AQ.Tier!=BQ.Tier)return AQ.Tier>BQ.Tier;
  return Before(A,B);
 }
}
