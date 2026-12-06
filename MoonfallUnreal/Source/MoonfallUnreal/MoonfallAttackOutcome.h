#pragma once
#include <cmath>
// A read-only result label for the actual melee resolution, separate from
// the attack's scheduled impact clock. Engine-free C++17 testable policy.
// The caller first verifies finite hero-health values, and supplies positive
// measured HP loss after applying the original damage/guard/parry pipeline.
namespace MoonfallAttackOutcome {
enum class EResult : unsigned char { Miss, Parry, Dodge, Hit, Guard, Cover };
constexpr EResult Classify(bool ReachedAndUnblocked, bool Parried,
                           bool PerfectDodged, float HealthLost) {
 if (!ReachedAndUnblocked) return EResult::Miss;
 if (Parried) return EResult::Parry;
 if (PerfectDodged) return EResult::Dodge;
 if (HealthLost > 0.f) return EResult::Hit;
 return EResult::Guard;
}
// Stable cosmetic identifiers shared by all attack routes. Zero HP loss
// does not prove a guard occurred (immunity can also prevent damage).
constexpr const char* PresentationName(EResult Result) {
 switch(Result){
 case EResult::Hit:return "Hit";
 case EResult::Parry:return "Parry";
 case EResult::Dodge:return "Dodge";
 case EResult::Guard:return "NoDamage";
 case EResult::Cover:return "Cover";
 default:return "Miss";
 }
}
// Existing rig presentation maps may opt in to these cosmetic cues.
// Names never select gameplay montages or change combat timing.
constexpr const char* RigCue(EResult Result) {
 switch(Result){
 case EResult::Hit:return "Combat.Impact.Hit";
 case EResult::Parry:return "Combat.Impact.Parry";
 case EResult::Dodge:return "Combat.Impact.Dodge";
 case EResult::Guard:return "Combat.Impact.NoDamage";
 case EResult::Cover:return "Combat.Impact.Cover";
 default:return "Combat.Impact.Miss";
 }
}
inline constexpr float ImpactSoundGap=.12f;
inline bool MayPlayImpactSound(float Now,float Last){
 return std::isfinite(Now)&&Now>=0.f&&
   (!std::isfinite(Last)||Now<Last||Now-Last>=ImpactSoundGap);
}
constexpr bool MayPlayHitSound(EResult Result) { return Result == EResult::Hit; }
constexpr bool MayPlayParrySound(EResult Result) { return Result == EResult::Parry; }
} // namespace MoonfallAttackOutcome
