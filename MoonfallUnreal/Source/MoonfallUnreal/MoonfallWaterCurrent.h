#pragma once
#include "CoreMinimal.h"

namespace MoonfallWaterCurrent
{
    constexpr double PeakInput = 0.18;

    // Smoothly blend across a lane or depth boundary, with zero slope at
    // either end. No frame history, extra actors, or vertical forces.
    inline double SmoothWeight(double Weight)
    {
        const double T=FMath::Clamp(Weight,0.0,1.0);
        return T*T*(3.0-2.0*T);
    }

    // Relative to the authored rectangular pool center and upper surface.
    // The two opposing channels retain their original peak strength. A
    // gradual depth envelope avoids an abrupt kick when crossing the
    // shallow and deep borders. The dock, grottoes, ascent and air pockets
    // remain calm; the hero must swim out under normal collision.
    inline FVector Input(const FVector& Relative, bool bAscending, bool bAirPocket)
    {
        if (Relative.ContainsNaN() || bAscending || bAirPocket
            || Relative.Z >= -60.0 || Relative.Z <= -370.0
            || FMath::Abs(Relative.Y) >= 340.0) return FVector::ZeroVector;
        const double West=SmoothWeight(1.0-FMath::Abs(Relative.X+700.0)/400.0);
        const double East=SmoothWeight(1.0-FMath::Abs(Relative.X-700.0)/400.0);
        const double Edge=SmoothWeight(1.0-FMath::Abs(Relative.Y)/340.0);
        const double Depth=SmoothWeight((-Relative.Z-60.0)/60.0)
                         * SmoothWeight((Relative.Z+370.0)/60.0);
        return FVector(0.0,PeakInput*(West-East)*Edge*Depth,0.0);
    }
}
