#pragma once
#include <cmath>
#include <algorithm>

namespace MoonfallAquaticAlert
{
    constexpr float PanelHeight=76.f;
    constexpr float MaxBreathingPanelHeight=126.f;
    constexpr double MaxAlertRange=650.0;
    struct FCandidate {
        float Remaining=0.f;
        double DistanceSq=0.0;
        float Reach=0.f;
        unsigned Identity=0;
        bool InEnvelope=false;
    };
    inline bool Valid(const FCandidate& C)
    {
        return std::isfinite(C.Remaining)&&C.Remaining>0.f&&C.Remaining<=10.f
            &&std::isfinite(C.DistanceSq)&&C.DistanceSq>=0.0
            &&C.DistanceSq<=MaxAlertRange*MaxAlertRange
            &&std::isfinite(C.Reach)&&C.Reach>0.f&&C.Reach<=MaxAlertRange;
    }
    inline bool Near(const FCandidate& C)
    {
        const double Radius=double(C.Reach)+60.0;
        return C.DistanceSq<=Radius*Radius;
    }
    // Near threats first, then earliest impact, then distance and stable ID.
    // This is a warning priority, not a prediction that an attack will hit.
    inline bool Prefer(const FCandidate& A,const FCandidate& B)
    {
        if(!Valid(A)) return false;
        if(!Valid(B)) return true;
        if(A.InEnvelope!=B.InEnvelope) return A.InEnvelope;
        if(Near(A)!=Near(B)) return Near(A);
        if(A.Remaining!=B.Remaining) return A.Remaining<B.Remaining;
        if(A.DistanceSq!=B.DistanceSq) return A.DistanceSq<B.DistanceSq;
        return A.Identity<B.Identity;
    }
    inline bool Urgent(float Remaining)
    {
        return std::isfinite(Remaining)&&Remaining>0.f&&Remaining<=0.3f;
    }
    inline double DisplaySeconds(float Remaining)
    {
        if(!std::isfinite(Remaining)||Remaining<=0.f||Remaining>10.f) return 0.0;
        // Round upward to a tenth without displaying zero for a live attack.
        return std::max(0.1,std::ceil(double(Remaining)*10.0-0.000001)/10.0);
    }
    inline float PanelTop(float Height)
    {
        if(!std::isfinite(Height)||Height<240.f) return 8.f;
        const float BreathTop=std::clamp(Height*0.60f,8.f,Height-MaxBreathingPanelHeight-20.f);
        return std::max(8.f,std::min(Height*0.25f,BreathTop-PanelHeight-8.f));
    }
}
