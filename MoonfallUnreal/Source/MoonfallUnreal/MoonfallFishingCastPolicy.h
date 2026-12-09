#pragma once
#include "MoonfallFishing.h"
#include <cmath>

namespace MoonfallFishingCastPolicy
{
 constexpr double SchoolConeCos=0.76;
 // Unassigned legacy waters may remain unassigned; never redirect a cast
 // to a different province after its stock source was chosen.
 constexpr bool SameCastProvince(int Origin,int Current){return Origin==Current;}
 inline bool BankHeight(double EyeZ,double SurfaceZ) {
  if(!std::isfinite(EyeZ)||!std::isfinite(SurfaceZ)) return false;
  const double Difference=EyeZ-SurfaceZ;
  return std::isfinite(Difference)&&Difference>=0.0&&Difference<=300.0;
 }
 inline bool SchoolCandidate(double DistanceSq,float Reach,double FacingDot) {
  return MoonfallFishing::InCastRange(DistanceSq,Reach)&&std::isfinite(FacingDot)
      &&FacingDot>=SchoolConeCos&&FacingDot<=1.000001;
 }
 // Ordinary casts retain the existing forward/left/right search preference,
 // but choose across all visible volumes, independent of iteration order.
 inline bool PreferOpenWater(int AngleIndex,double DistanceSq,unsigned VolumeId,
                             int BestAngleIndex,double BestDistance,unsigned BestVolumeId) {
  if(AngleIndex<0||AngleIndex>=5||!std::isfinite(DistanceSq)||DistanceSq<0.0)return false;
  if(BestAngleIndex<0||BestAngleIndex>=5||!std::isfinite(BestDistance)||BestDistance<0.0)return true;
  if(AngleIndex!=BestAngleIndex)return AngleIndex<BestAngleIndex;
  if(DistanceSq!=BestDistance)return DistanceSq<BestDistance;
  return VolumeId<BestVolumeId;
 }
 // Stable tie-breaking avoids choosing a different school solely because
 // the world volume iterator returned a different order.
 inline bool PreferSchool(double DistanceSq,unsigned VolumeId,int School,
                          double BestDistance,unsigned BestVolumeId,int BestSchool) {
  if(!std::isfinite(DistanceSq)||DistanceSq<0.0||MoonfallFishing::SchoolSpecies(School)<0) return false;
  if(MoonfallFishing::SchoolSpecies(BestSchool)<0||!std::isfinite(BestDistance)||BestDistance<0.0) return true;
  if(DistanceSq!=BestDistance) return DistanceSq<BestDistance;
  if(VolumeId!=BestVolumeId) return VolumeId<BestVolumeId;
  return School<BestSchool;
 }
}
