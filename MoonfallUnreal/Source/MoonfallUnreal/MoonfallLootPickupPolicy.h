#pragma once
#include <cmath>

namespace MoonfallLootPickup {
 struct FOrder { double DistanceSq; unsigned Identity; };
 inline bool Valid(const FOrder& A) {
  return std::isfinite(A.DistanceSq)&&A.DistanceSq>=0.0&&A.DistanceSq<=62500.0;
 }
 inline bool Before(const FOrder& A,const FOrder& B) {
  const bool AV=Valid(A),BV=Valid(B);
  if(AV!=BV)return AV;
  if(AV&&A.DistanceSq!=B.DistanceSq)return A.DistanceSq<B.DistanceSq;
  return A.Identity<B.Identity;
 }
}
