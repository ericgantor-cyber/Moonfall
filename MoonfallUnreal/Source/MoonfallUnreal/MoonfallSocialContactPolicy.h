#pragma once
#include <cmath>

namespace MoonfallSocialContact
{
 constexpr double ObstructedRetrySeconds=120.0;
 // Priority turns occur every 16 seconds. Skip one normal priority cycle
 // after finding no eligible recipient, but never block ordinary sharing.
 constexpr double UnroutableWarningRetrySeconds=20.0;
 inline bool DeferPriorityWarning(double Now,double FailedAt){
  return std::isfinite(Now)&&std::isfinite(FailedAt)&&FailedAt>=0.0
      &&Now>=FailedAt&&Now-FailedAt<UnroutableWarningRetrySeconds;
 }
 inline bool BlockedRecently(bool SameListener,double Now,double FailedAt,bool SpeakerStillNear,bool ListenerStillNear)
 {
  return SameListener&&SpeakerStillNear&&ListenerStillNear&&std::isfinite(Now)&&std::isfinite(FailedAt)
      &&FailedAt>=0.0&&Now>=FailedAt&&Now-FailedAt<ObstructedRetrySeconds;
 }
}
