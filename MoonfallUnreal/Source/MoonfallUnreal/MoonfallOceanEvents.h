#pragma once
namespace MoonfallOceanEvents
{
    // Caller supplies a finite, nonnegative, wrapped world-clock second.
    // 60 seconds calm, 60 seconds migration, 60 seconds hunting.
    constexpr int Activity(int Second) {
        return Second<0||Second>=180?0:Second/60;
    }
    constexpr float PatrolScale(int Event,int Id) {
        // Migration favors eels and rare glassfin; hunting favors ambush predators.
        if (Id<0 || Id>4 || Id==1) return 1.f;
        if (Event==1) return Id==2?1.60f:Id==4?1.50f:Id==3?1.20f:1.35f;
        if (Event==2) return Id==3?1.35f:Id==0?1.25f:1.15f;
        return 1.f;
    }
    constexpr float AwarenessRadius(int Event,int Id) {
        if (Id<0 || Id>4 || Id==1 || Event!=2) return 480.f;
        return Id==3?580.f:Id==0?560.f:Id==2?520.f:540.f;
    }
    struct FSightings {
        unsigned Seen=0;
        bool Discover(int Id) {
            if(Id<0||Id>5) return false;
            const unsigned Bit=1u<<Id;
            if(Seen&Bit) return false;
            Seen|=Bit;
            return true;
        }
        bool Has(int Id) const { return Id>=0&&Id<=5&&(Seen&(1u<<Id)); }
        int Count() const {
            int N=0; for(int I=0;I<6;++I) if(Has(I)) ++N; return N;
        }
    };
}
