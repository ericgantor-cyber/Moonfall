#pragma once
#include <cmath>
namespace MoonfallBossPhase {
// Retain the authored 66/33% thresholds and three phase identities.
// A lethal hit cannot schedule a phase. Healing cannot rewind one.
inline int Resolve(int Current,float Health,float MaxHealth) {
 if(Current<1||Current>3||!std::isfinite(Health)||!std::isfinite(MaxHealth)
    ||Health<=0.f||MaxHealth<=0.f||Health>MaxHealth)return Current;
 const float Ratio=Health/(MaxHealth<1.f?1.f:MaxHealth);
 const int Desired=Ratio<=0.33f?3:Ratio<=0.66f?2:1;
 return Desired>Current?Desired:Current;
}
inline constexpr int SignatureInterval(int Phase) {
 return Phase>=3?2:Phase==2?3:4;
}
inline constexpr float TransitionSeconds=1.5f;
inline float RecoveryDeadline(float Now,float Existing,float PostureUntil) {
 if(!std::isfinite(Now)||Now<0.f)return Existing;
 float Result=Now+TransitionSeconds;
 if(std::isfinite(Existing)&&Existing>Result)Result=Existing;
 if(std::isfinite(PostureUntil)&&PostureUntil>Now&&PostureUntil+0.35f>Result)
    Result=PostureUntil+0.35f;
 return Result;
}
}
