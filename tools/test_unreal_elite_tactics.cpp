#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallEliteTactics.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallPackTactics.h"
#include <limits>
#include <initializer_list>
#include <cassert>
#include <iostream>
using namespace MoonfallEliteTactics;

static_assert(CanArm(true,false,false,true,false,true), "Only healthy active elites may adapt");
static_assert(!CanArm(true,true,false,true,false,true), "Bosses must keep original patterns");
static_assert(!CanArm(false,false,false,true,false,true), "Ordinary mobs cannot adapt");
static_assert(!CanArm(true,false,true,true,false,true), "Practice mobs remain predictable");
static_assert(!CanArm(true,false,false,false,false,true), "Dead elites never adapt");
static_assert(!CanArm(true,false,false,true,true,true), "Broken posture prevents adaptation");
static_assert(!CanArm(true,false,false,true,false,false), "Adaptation has its own cooldown");
static_assert(SelectPattern(0,true,false,true)==CounterSweepPattern);
static_assert(SelectPattern(3,true,false,true)==CounterSweepPattern);
static_assert(SelectPattern(3,true,true,true)==3);
static_assert(SelectPattern(0,false,false,true)==0);
static_assert(SelectPattern(1,true,false,false)==1);
static_assert(CounterSweepWindup>=0.75f && CounterSweepWindup<=1.2f);
static_assert(ParryMemorySeconds>0.f && ParryMemorySeconds<ParryResponseCooldownSeconds);
static_assert(ParryResponseCooldownSeconds == 5.f, "Elite counter cooldown must be five seconds");

int main(){
 namespace P=MoonfallPackTactics;
 const auto Archer=P::RangedSpacing(false),Caster=P::RangedSpacing(true);
 assert(Archer.Preferred>Caster.Preferred&&Archer.Attack>Caster.Attack);
 assert(Archer.Retreat>Caster.Retreat&&Archer.SideOffset<Caster.SideOffset);
 for(bool Cast:{false,true}){
  const auto S=P::RangedSpacing(Cast);
  assert(P::RangedRepositionMode(S.Retreat-1,Cast)==-1);
  assert(P::RangedRepositionMode(S.Retreat,Cast)==0);
  assert(P::RangedRepositionMode(S.Preferred,Cast)==0);
  assert(P::RangedRepositionMode(S.Attack,Cast)==0);
  assert(P::RangedRepositionMode(S.Attack+1,Cast)==1);
  assert(P::RangedRepositionMode(-1,Cast)==0);
  assert(P::RangedRepositionMode(std::numeric_limits<double>::infinity(),Cast)==0);
  for(int I=0;I<=1000;++I){
   const int Expected=I<S.Retreat?-1:I>S.Attack?1:0;
   assert(P::RangedRepositionMode(I,Cast)==Expected);
   const float Recovery=P::RangedRecovery(I*0.01f,Cast);
   assert(Recovery>=0.65f&&Recovery<=10.f);
  }
 }
 assert(P::RangedRecovery(2.f,false)<2.f&&P::RangedRecovery(2.f,true)>2.f);
 // Ordinary ranged recovery stays inside its own role's firing band.
 for(bool Cast:{false,true}){
  const auto S=P::RangedSpacing(Cast);
  const float Max=Cast?32.f:60.f;
  for(int Distance=0;Distance<=1000;++Distance){
   const float Speed=P::RangedStrafeSpeed(Cast,Distance);
   assert(Speed>=0.f&&Speed<=Max);
   if(Distance<=S.Retreat||Distance>=S.Attack)assert(Speed==0.f);
   else assert(Speed>0.f);
  }
  assert(P::RangedStrafeSpeed(Cast,S.Preferred)==Max);
  assert(P::RangedStrafeSpeed(Cast,std::numeric_limits<double>::infinity())==0.f);
  assert(P::RangedStrafeSpeed(Cast,std::numeric_limits<double>::quiet_NaN())==0.f);
 }
 for(unsigned Id=0;Id<64;++Id)for(int Sequence=0;Sequence<32;++Sequence){
  const float Sign=P::RangedStrafeSign(Id,Sequence);
  assert(Sign==1.f||Sign==-1.f);
  assert(Sign==-P::RangedStrafeSign(Id+1,Sequence));
  assert(Sign==-P::RangedStrafeSign(Id,Sequence+1));
 }
 const P::FSupportPriority A{0.4f,100.0,4,true};
 const P::FSupportPriority Corrupt{std::numeric_limits<float>::quiet_NaN(),0.0,1,true};
 assert(P::BetterSupport(A,Corrupt)&&!P::BetterSupport(Corrupt,A));
 assert(P::BetterSupport(A,{0.4f,100.0,5,true}));
 assert(!P::BetterSupport(A,A));
 assert(!P::BetterSupport({0.1f,550.0*550.0,1,true},A));
 long checked=0;
 // All four original patterns, eight enemy/practice/health state flags,
 // plus independent response availability. No combat RNG involved.
 for(int pattern=0; pattern<4; ++pattern)
 for(int mask=0; mask<128; ++mask){
  const bool elite=(mask&1)!=0, boss=(mask&2)!=0;
  const bool practice=(mask&4)!=0, alive=(mask&8)!=0;
  const bool broken=(mask&16)!=0, cooldownReady=(mask&32)!=0;
  const bool activeMemory=(mask&64)!=0;
  const bool mayArm=CanArm(elite,boss,practice,alive,broken,cooldownReady);
  assert(mayArm == (elite&&!boss&&!practice&&alive&&!broken&&cooldownReady));
  const bool armed=mayArm&&activeMemory;
  const int chosen=SelectPattern(pattern,elite,boss,armed);
  assert(chosen>=0 && chosen<4);
  assert(chosen == (armed?CounterSweepPattern:pattern));
  // The original move's damage/range/recovery remain defined by its
  // normal pattern. An expired memory must never change a pattern.
  assert(SelectPattern(pattern,elite,boss,false)==pattern);
  ++checked;
 }
 // After parry, one read-only memory window is consumed by one attack
 // and a separate 5-second cooldown prevents permanent adaptive sweeps.
 float now=10.f;
 float readyUntil=now+ParryMemorySeconds;
 float nextAllowedAt=now+ParryResponseCooldownSeconds;
 assert(readyUntil>now && readyUntil<nextAllowedAt);
 assert(CanArm(true,false,false,true,false,now>=nextAllowedAt)==false);
 // Exact re-arm boundaries: still blocked at 4.99s, allowed at 5.00s.
 assert(!CanArm(true,false,false,true,false,(now+4.99f)>=nextAllowedAt));
 assert(CanArm(true,false,false,true,false,(now+5.f)>=nextAllowedAt));
 float nextAttackAt=now+1.1f;
 assert(nextAttackAt<readyUntil);
 assert(SelectPattern(0,true,false,nextAttackAt<readyUntil)==2);
 readyUntil=-1.f; // consumed at commitment
 assert(SelectPattern(0,true,false,nextAttackAt<readyUntil)==0);
 assert(SelectPattern(0,true,false,(now+10.f)<readyUntil)==0);
 assert(CanArm(true,false,false,true,false,(now+10.f)>=nextAllowedAt));
 std::cout<<"Moonfall elite tactics: "<<checked
          <<" deterministic policy combinations PASS\n";
 return 0;
}
