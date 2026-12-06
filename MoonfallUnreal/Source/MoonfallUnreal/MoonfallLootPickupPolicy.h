#pragma once
#include <cmath>

namespace MoonfallLootPickup {
 struct FOrder { double DistanceSq; unsigned Identity; };
 inline bool Valid(const FOrder& A) {
  return std::isfinite(A.DistanceSq)&&A.DistanceSq>=0.0&&A.DistanceSq<=62500.0;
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
  if(AV&&A.DistanceSq!=B.DistanceSq)return A.DistanceSq<B.DistanceSq;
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
