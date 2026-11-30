#pragma once
#include <cmath>
// Bounded decision-time pack coordination; no new timers or actor registry.
namespace MoonfallPackTactics {
constexpr unsigned int ApproachLaneIndex(unsigned int ActorId){return ActorId%8u;}
constexpr float ApproachLaneSign(unsigned int ActorId){return ApproachLaneIndex(ActorId)%2u==0u?-1.f:1.f;}
constexpr float ApproachLaneDistance(unsigned int ActorId){return 70.f+25.f*static_cast<float>(ApproachLaneIndex(ActorId)/2u);}
constexpr bool ShouldYieldAttackSlot(int WindingAllies){return WindingAllies>0;}
constexpr float AttackSlotDelay(int WindingAllies,unsigned int ActorId){
 if(WindingAllies<=0)return 0.f;
 const int Count=WindingAllies>2?2:WindingAllies;
 return 0.25f+0.15f*static_cast<float>(Count)+0.035f*static_cast<float>(ActorId%4u);
}
constexpr float RoleAdjustedSlotDelay(float Delay,bool Leader){return Delay<=0.f?0.f:(Leader?Delay*0.8f:Delay);}
inline float YieldRepositionStep(double Distance,double Range,float Delta,bool Eligible){
 if(!Eligible||!std::isfinite(Distance)||!std::isfinite(Range)||!std::isfinite(Delta)
     ||Range<=0.0||Distance<=Range*0.65||Distance>Range||Delta<=0.f)return 0.f;
 return std::fmin(18.f,180.f*Delta);
}
static_assert(ApproachLaneIndex(8u)==0u&&ApproachLaneDistance(7u)==145.f,"Lane bounds");
static_assert(!ShouldYieldAttackSlot(0)&&ShouldYieldAttackSlot(1),"Pack turn taking");
static_assert(AttackSlotDelay(1,0u)>=0.4f&&AttackSlotDelay(2,3u)<=0.656f,"Bounded retry");
}
