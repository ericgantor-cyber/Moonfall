#pragma once
// Stateless tactical rule shared by native Unreal logic and C++17 tests.
// A parry does not grant hidden accuracy, extra damage, or an extra attack.
namespace MoonfallEliteTactics {
constexpr float ParryMemorySeconds = 4.f;
constexpr float ParryResponseCooldownSeconds = 5.f;
constexpr float CounterSweepWindup = 0.82f;
constexpr int CounterSweepPattern = 2;
constexpr bool CanArm(bool Elite, bool Boss, bool Practice, bool Alive,
                      bool PostureBroken, bool CooldownReady) {
 return Elite && !Boss && !Practice && Alive && !PostureBroken && CooldownReady;
}
constexpr int SelectPattern(int NormalPattern, bool Elite, bool Boss,
                            bool ArmedAndUnexpired) {
 return Elite && !Boss && ArmedAndUnexpired ? CounterSweepPattern : NormalPattern;
}
// Learn only from resolved defensive actions. Two matching observations
// within eight seconds enable one ordinary, clearly telegraphed response.
struct DefenseMemory {
 float LastAt = -1.f;
 float NextResponseAt = 0.f;
 int Kind = 0;
 int Count = 0;
 constexpr void Observe(int Observed, float Now) {
  if (Observed<1 || Observed>2 || !(Now>=0.f && Now<=3.402823466e38f)) return;
  Count=(Kind==Observed && Now>=LastAt && Now-LastAt<=8.f) ? (Count<2?Count+1:2) : 1;
  Kind=Observed; LastAt=Now;
 }
 constexpr bool Ready(float Now) const {
  return Count>=2 && Now>=LastAt && Now-LastAt<=8.f && Now>=NextResponseAt;
 }
 constexpr int Consume(float Now) {
  if(!Ready(Now)) return 0;
  const int Result=Kind;
  Count=0; Kind=0; LastAt=-1.f; NextResponseAt=Now+12.f;
  return Result;
 }
};
constexpr bool TestDefenseMemory() {
 DefenseMemory M;
 M.Observe(1,1.f); if(M.Ready(1.f)) return false;
 M.Observe(2,2.f); if(M.Ready(2.f)) return false;
 M.Observe(2,3.f); if(M.Consume(3.f)!=2 || M.Consume(3.f)!=0) return false;
 M.Observe(1,4.f); M.Observe(1,5.f); if(M.Ready(5.f)||M.Ready(15.f)) return false;
 M.Observe(1,16.f); M.Observe(1,17.f); return M.Consume(17.f)==1;
}
static_assert(TestDefenseMemory(),"bounded defense learning");
} // namespace MoonfallEliteTactics
