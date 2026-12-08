#pragma once
// Bounded, one-action melee input buffer. Engine-independent C++17 for
// executable policy tests. Never produces attacks: callers own modal checks,
// resource spending, recovery and hit resolution.
#include <cmath>

namespace MoonfallCombatInputBuffer {
inline constexpr float EarlyWindowSeconds = 0.18f;
inline constexpr float LateGraceSeconds = 0.12f;

// A reward window belongs to one actual dodge, not a future cooldown.
inline bool PerfectDodgeRewardEligible(float Now,float Started,float Ends,float ImmuneUntil,float LastReward) noexcept {
 return std::isfinite(Now)&&std::isfinite(Started)&&std::isfinite(Ends)&&std::isfinite(ImmuneUntil)&&std::isfinite(LastReward)
     &&Started>=0.f&&Ends>Started&&double(Ends)-double(Started)<=0.141
     &&Now>=Started&&Now<=Ends&&Now<ImmuneUntil
     &&Ends<=ImmuneUntil&&double(Now)-double(LastReward)>=1.0;
}

struct FSingleSwing {
 float ExpiresAt = -1.f;
 float QueuedAt = -1.f;

 void Clear() noexcept { ExpiresAt = -1.f; QueuedAt = -1.f; }
 // A malformed half-populated slot still requires validation and cleanup.
 bool HasPending() const noexcept { return ExpiresAt != -1.f || QueuedAt != -1.f; }

 // A valid slot must represent a positive, bounded queue lifetime.
 bool ValidAt(float Now) const noexcept {
  return std::isfinite(Now) && std::isfinite(QueuedAt) && std::isfinite(ExpiresAt)
      && QueuedAt >= 0.f && ExpiresAt > QueuedAt
      && double(ExpiresAt)-double(QueuedAt) <= double(EarlyWindowSeconds)+double(LateGraceSeconds)+0.01
      && Now >= QueuedAt && Now <= ExpiresAt;
 }

 // Only a second deliberate press shortly before sword recovery can queue.
 // Repeated presses replace the same single slot, never stack free attacks.
 bool Queue(float Now, float NextReadyAt) noexcept {
  if (!std::isfinite(Now) || Now < 0.f || !std::isfinite(NextReadyAt) || NextReadyAt < 0.f) {
   Clear();
   return false;
  }
  if (HasPending() && !ValidAt(Now)) Clear();
  const float Remaining = NextReadyAt - Now;
  if (!std::isfinite(Remaining) || Remaining <= 0.f
      || Remaining > EarlyWindowSeconds) return false;
  const float Deadline = NextReadyAt + LateGraceSeconds;
  if (!std::isfinite(Deadline)) {
   Clear();
   return false;
  }
  ExpiresAt = Deadline;
  QueuedAt = Now;
  if (!ValidAt(Now)) { Clear(); return false; }
  return true;
 }

 // A queued action only owns priority while its current recovery deadline
 // still belongs to the original input lifetime. Clear stale ownership immediately.
 bool RetainForRecovery(float Now, float NextReadyAt) noexcept {
  if (!HasPending()) return false;
  if (!ValidAt(Now) || !std::isfinite(NextReadyAt)
      || NextReadyAt <= QueuedAt || NextReadyAt > ExpiresAt) {
   Clear();
   return false;
  }
  return true;
 }

 // Pending input is consumed at most once. Unsafe state or an expired
 // deadline discards it instead of leaking an attack through a closed menu.
 bool Consume(float Now, float NextReadyAt, bool bCanAttack) noexcept {
  if (!HasPending()) return false;
  if (!bCanAttack) { Clear(); return false; }
  if (!RetainForRecovery(Now, NextReadyAt)) return false;
  if (Now < NextReadyAt) return false;
  Clear();
  return true;
 }
};
} // namespace MoonfallCombatInputBuffer
