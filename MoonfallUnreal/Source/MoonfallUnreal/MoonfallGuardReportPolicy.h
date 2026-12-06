#pragma once
#include <cmath>

namespace MoonfallGuardReports
{
 constexpr double WatchRadius=1800.0;
 constexpr double LocalRadius=900.0;
 struct FCandidate {
  int Confidence=0;
  double DistanceSq=0.0;
  double Remaining=0.0;
 };
 inline bool Valid(const FCandidate& C,bool Evidence) {
  return (Evidence?(C.Confidence==90||C.Confidence==100):(C.Confidence>=40&&C.Confidence<=75))
      &&std::isfinite(C.DistanceSq)&&C.DistanceSq>=0.0&&C.DistanceSq<=WatchRadius*WatchRadius
      &&std::isfinite(C.Remaining)&&C.Remaining>0.0;
 }
 inline int Tier(const FCandidate& C,bool Evidence) {
  if(Evidence)return C.Confidence; // direct witness always outranks reports
  const bool Local=C.DistanceSq<=LocalRadius*LocalRadius;
  const bool Credible=C.Confidence>=56;
  return (Credible?2:0)+(Local?1:0);
 }
 inline bool Prefer(const FCandidate& A,const FCandidate& B,bool Evidence) {
  if(!Valid(A,Evidence))return false;
  if(!Valid(B,Evidence))return true;
  if(Tier(A,Evidence)!=Tier(B,Evidence))return Tier(A,Evidence)>Tier(B,Evidence);
  if(A.Confidence!=B.Confidence)return A.Confidence>B.Confidence;
  if(A.DistanceSq!=B.DistanceSq)return A.DistanceSq<B.DistanceSq;
  return A.Remaining>B.Remaining;
 }
}
