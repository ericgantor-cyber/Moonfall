#pragma once
#include "MoonfallAgeOfGods.h"
#include <cmath>
namespace MoonfallDivineAdaptation {
// Rolling 12 confirmed primary hits, reset after an eight-second gap.
// No periodic damage, side hits or prediction from uncommitted inputs.
struct Memory {
 unsigned Bits=0;
 int Count=0;
 float Last=-1.f,NextResponse=0.f;
 void Observe(bool melee,float now){
  if(!std::isfinite(now)||now<0.f)return;
  if(Count<0||Count>12||now<Last||now-Last>8.f)*this={};
  Bits=((Bits<<1)|(melee?1u:0u))&4095u;
  if(Count<12)++Count;
  Last=now;
 }
 MoonfallAgeOfGods::Tactic Tactic(float now) const{
  using namespace MoonfallAgeOfGods;
  if(!std::isfinite(now)||now<Last||now-Last>8.f||now<NextResponse||Count<6||Count>12)return Tactic::Neutral;
  int melee=0;
  for(int i=0;i<Count;++i)melee+=int((Bits>>i)&1u);
  return Adapt(melee,Count-melee);
 }
 int Preferred(float now,unsigned choices) const{
  const auto t=Tactic(now);
  // Existing wide sweep or power strike; never invent a new move or
  // override the shuffle bag, phase signature or defensive counter.
  const int p=t==MoonfallAgeOfGods::Tactic::AntiMelee?2:t==MoonfallAgeOfGods::Tactic::AntiRanged?1:-1;
  return p>=0&&(choices&(1u<<p))?p:-1;
 }
 void Consume(float now){
  if(std::isfinite(now)&&now>=0.f){Bits=0;Count=0;Last=now;NextResponse=now+6.f;}
 }
};
}
