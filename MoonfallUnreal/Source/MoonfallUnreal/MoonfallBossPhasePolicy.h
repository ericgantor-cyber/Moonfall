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
// A bounded shuffle bag for BASIC attacks only. Special attacks do not
// consume an unseen basic pattern. Never repeat across a bag or phase boundary.
struct FBasicBag {unsigned Remaining=0;int Count=0;};
inline unsigned BasicChoices(FBasicBag& Bag,int Count,int Last) {
 if(Count<3||Count>4){Bag={};return 0;}
 const unsigned All=(1u<<Count)-1u;
 if(Bag.Count!=Count||(Bag.Remaining&~All)!=0||Bag.Remaining==0){
  Bag.Count=Count;Bag.Remaining=All;
 }
 unsigned Choices=Bag.Remaining;
 if(Last>=0&&Last<Count)Choices&=~(1u<<Last);
 // Can happen after a phase change or external memory repair.
 if(!Choices){Bag.Remaining=All;Choices=All&~(1u<<Last);}
 return Choices;
}
inline int ChooseBasic(unsigned Choices,unsigned Roll,int Preferred=-1) {
 Choices&=0x0fu;
 if(Preferred>=0&&Preferred<4&&(Choices&(1u<<Preferred)))return Preferred;
 unsigned N=0;
 for(int I=0;I<4;++I)if(Choices&(1u<<I))++N;
 if(!N)return 0;
 unsigned Pick=Roll%N;
 for(int I=0;I<4;++I)if(Choices&(1u<<I)){if(!Pick)return I;--Pick;}
 return 0;
}
inline void CommitBasic(FBasicBag& Bag,int Pattern) {
 if(Pattern>=0&&Pattern<Bag.Count&&Pattern<4)Bag.Remaining&=~(1u<<Pattern);
}
// A follow-up belongs to the resolved opener, never to a new phase or
// a boss staggered by a synchronous damage / presentation callback.
inline bool CanContinueCombo(int OpenerPhase,int CurrentPhase,float Now,
 float HitReactionUntil,float PostureUntil,float WindupUntil) {
 return OpenerPhase>=2 && OpenerPhase==CurrentPhase
     && std::isfinite(Now)&&Now>=0.f
     && std::isfinite(HitReactionUntil)&&Now>=HitReactionUntil
     && std::isfinite(PostureUntil)&&Now>=PostureUntil
     && std::isfinite(WindupUntil)&&WindupUntil<0.f;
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
