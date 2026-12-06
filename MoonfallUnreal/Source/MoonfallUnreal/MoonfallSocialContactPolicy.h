#pragma once
#include <cmath>

namespace MoonfallSocialContact
{
 constexpr double ObstructedRetrySeconds=120.0;
 inline bool BlockedRecently(bool SameListener,double Now,double FailedAt,bool SpeakerStillNear,bool ListenerStillNear)
 {
  return SameListener&&SpeakerStillNear&&ListenerStillNear&&std::isfinite(Now)&&std::isfinite(FailedAt)
      &&FailedAt>=0.0&&Now>=FailedAt&&Now-FailedAt<ObstructedRetrySeconds;
 }
}
