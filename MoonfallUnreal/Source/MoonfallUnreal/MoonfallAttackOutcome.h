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
// Zero health loss is not evidence of a guard: immunity and aborted damage
// can also produce it. Stable cosmetic identifiers do not alter combat.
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
// Geometry and visibility are separate: a miss never becomes a cover hit.
constexpr EResult UnreachedOutcome(bool InEnvelope,bool Blocked) {
 return InEnvelope&&Blocked?EResult::Cover:EResult::Miss;
}
inline float FiniteHealthLoss(float Loss) {
 return std::isfinite(Loss)&&Loss>0.f?Loss:0.f;
}
// One shared local-viewer budget across all attackers, not per enemy.
inline constexpr float ImpactSoundGap=.12f;
inline bool MayPlayImpactSound(float Now,float Last) {
 return std::isfinite(Now)&&Now>=0.f
     &&(!std::isfinite(Last)||Now<Last||Now-Last>=ImpactSoundGap);
}
// Ambient contacts yield to important hits, parries and dodges.
inline constexpr float ImpactPriorityFloor=.06f;
inline constexpr float AmbientImpactGap=.24f;
inline bool ImpactGapElapsed(float Now,float Last,float Gap) {
 return std::isfinite(Now)&&Now>=0.f
     &&(!std::isfinite(Last)||Now<Last||Now-Last>=Gap);
}
inline bool MayPlayPrioritizedImpactSound(float Now,float LastAny,float LastImportant,bool Important) {
 return Important
     ? ImpactGapElapsed(Now,LastAny,ImpactPriorityFloor)&&MayPlayImpactSound(Now,LastImportant)
     : ImpactGapElapsed(Now,LastAny,AmbientImpactGap)&&ImpactGapElapsed(Now,LastImportant,AmbientImpactGap);
}
// A timed execution contact may interrupt the ordinary cadence, but never
// the shared minimum spacing. Subsequent ordinary contacts yield as usual.
inline bool MayPlayExecutionImpactSound(float Now,float LastAny){
 return ImpactGapElapsed(Now,LastAny,ImpactPriorityFloor);
}
inline bool ValidImpactAudio(float Volume,float Pitch){
 return std::isfinite(Volume)&&Volume>0.f&&std::isfinite(Pitch)&&Pitch>0.f;
}
// Master and lane gains never amplify the authored cue. Zero suppresses the
// request before it consumes the shared cooldown. Invalid settings fail silent.
constexpr float CombatGain(float Authored,float Master,float Lane){
 if(!(Authored>0.f&&Authored<=3.402823466e+38f&&Master>0.f&&Master<=3.402823466e+38f&&Lane>0.f&&Lane<=3.402823466e+38f))return 0.f;
 return (Authored>1.f?1.f:Authored)*(Master>1.f?1.f:Master)*(Lane>1.f?1.f:Lane);
}
static_assert(CombatGain(1.f,.5f,.5f)==.25f);
static_assert(CombatGain(2.f,2.f,2.f)==1.f);
static_assert(CombatGain(1.f,0.f,1.f)==0.f&&CombatGain(1.f,1.f,-1.f)==0.f);
// A partial block is not an immunity/parry. Prefer guard break when
// both occurred during one incoming hit. No extra parry/dodge cue here.
enum class EGuardCue : unsigned char { None, Block, Break };
inline EGuardCue GuardCue(float Blocked,bool Perfect,bool Broke){
 if(Broke)return EGuardCue::Break;
 return !Perfect&&std::isfinite(Blocked)&&Blocked>0.f?EGuardCue::Block:EGuardCue::None;
}
constexpr const char* GuardCueName(EGuardCue Cue){
 return Cue==EGuardCue::Block?"Guard":Cue==EGuardCue::Break?"GuardBreak":"";
}
constexpr bool MayPlayHitSound(EResult Result) { return Result == EResult::Hit; }
constexpr bool MayPlayParrySound(EResult Result) { return Result == EResult::Parry; }
} // namespace MoonfallAttackOutcome
