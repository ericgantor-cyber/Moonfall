#pragma once
#include <initializer_list>
// Render-only profiles for optional attack tells. Pure C++17 so source CI
// checks the exact sizes/motion used in Unreal without needing the engine.
namespace MoonfallAttackTellVisual {
// Defense classification is independent of animation intensity and timing.
enum class EDefenseCue : unsigned char { Neutral, Blue, Red };
constexpr EDefenseCue DefenseCue(bool DodgeOnly, bool ExplicitParry, bool NonHostile=false) {
 return NonHostile ? EDefenseCue::Neutral : DodgeOnly ? EDefenseCue::Red
     : ExplicitParry ? EDefenseCue::Blue : EDefenseCue::Neutral;
}
static_assert(DefenseCue(true,true)==EDefenseCue::Red);
static_assert(DefenseCue(false,true)==EDefenseCue::Blue);
static_assert(DefenseCue(false,false)==EDefenseCue::Neutral);
static_assert(DefenseCue(true,true,true)==EDefenseCue::Neutral);
enum class EMove : unsigned char { Quick, Heavy, Sweep, Crush, CounterSweep };
struct FProfile {
 float Width, Depth, Height;
 float YawDegrees;
};
constexpr FProfile Profile(EMove Move) {
 switch (Move) {
  case EMove::Heavy: return {0.27f, 0.24f, 0.44f, -11.f};
  case EMove::Sweep: return {0.16f, 1.18f, 0.085f, 24.f};
  case EMove::Crush: return {0.54f, 0.46f, 0.27f, -14.f};
  case EMove::CounterSweep: return {0.18f, 1.44f, 0.095f, 32.f};
  default: return {0.29f, 0.16f, 0.075f, 8.f};
 }
}
constexpr EMove Select(bool Counter, float DamageMultiplier, float RangeMultiplier) {
 return Counter ? EMove::CounterSweep
  : DamageMultiplier > 2.f ? EMove::Crush
  : DamageMultiplier > 1.5f ? EMove::Heavy
  : RangeMultiplier > 1.f ? EMove::Sweep : EMove::Quick;
}
// Defense color never dictates attack direction or animation silhouette.
constexpr FProfile DefenseProfile(FProfile Base, EDefenseCue) { return Base; }
constexpr bool SameProfile(FProfile A,FProfile B) {
 return A.Width==B.Width && A.Depth==B.Depth && A.Height==B.Height && A.YawDegrees==B.YawDegrees;
}
constexpr bool AllDefenseShapesPreserved() {
 for (auto Move : {EMove::Quick,EMove::Heavy,EMove::Sweep,EMove::Crush,EMove::CounterSweep}) {
  const auto Base=Profile(Move);
  if(!SameProfile(Base,DefenseProfile(Base,EDefenseCue::Red))
      ||!SameProfile(Base,DefenseProfile(Base,EDefenseCue::Blue))
      ||!SameProfile(Base,DefenseProfile(Base,EDefenseCue::Neutral))) return false;
 }
 return true;
}
static_assert(AllDefenseShapesPreserved());
constexpr float Clamp01(float X) {
 return X < 0.f ? 0.f : X > 1.f ? 1.f : X;
}
// Callers reject NaN/Inf via Unreal FMath::IsFinite before passing values.
constexpr float Progress(float Remaining, float Duration, bool ReducedMotion) {
 return ReducedMotion ? 1.f : Duration > 0.f
  ? Clamp01(1.f - Remaining / Duration) : 0.f;
}
constexpr float Growth(float ProgressValue) {
 return 0.58f + 0.42f * Clamp01(ProgressValue);
}
} // namespace MoonfallAttackTellVisual
