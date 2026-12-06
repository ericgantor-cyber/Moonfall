#pragma once
#include <cmath>

namespace MoonfallOceanPickupPolicy
{
    constexpr double MaxReachSquared=250.0*250.0;
    inline bool WithinReach(double DistanceSquared)
    {
        return std::isfinite(DistanceSquared) && DistanceSquared>=0.0 && DistanceSquared<=MaxReachSquared;
    }
    inline bool CanRestore(double WorldSeconds,float Cooldown)
    {
        return std::isfinite(WorldSeconds) && WorldSeconds>=0.0
            && std::isfinite(Cooldown) && Cooldown==0.f;
    }
    inline float RetryDelay(float Cooldown)
    {
        // Bound timer arithmetic and recheck the authoritative cooldown on
        // every wake. Invalid values wait rather than spinning or restoring.
        if (!std::isfinite(Cooldown) || Cooldown<0.f) return 1.f;
        return Cooldown<0.05f?0.05f:Cooldown>90.f?90.f:Cooldown;
    }
}
