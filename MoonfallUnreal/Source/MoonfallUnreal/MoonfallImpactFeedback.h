#pragma once
// Native-free, allocation-free combat camera feedback for confirmed offensive
// hits. It reuses Moonfall's existing bounded spring-arm impulse, never pauses
// the world, creates a camera actor, or places text over the player.
#include <cmath>

namespace MoonfallImpactFeedback {
// Presentation only. Higher effects quality smooths fallback geometry without
// adding Niagara components beyond the existing ceiling.
struct FSpellFXProfile { int MaxActive,Segments; float FallbackGap,Thickness; };
constexpr FSpellFXProfile SpellFXProfile(int Quality){
 return Quality<=0?FSpellFXProfile{2,8,0.16f,1.5f}
      :Quality==1?FSpellFXProfile{3,12,0.12f,1.75f}
      :Quality==2?FSpellFXProfile{4,16,0.10f,2.f}
      :FSpellFXProfile{4,20,0.10f,2.f};
}
// Ambient enemy contacts may occupy at most one slot and must leave
// room for an important enemy contact or a player spell. No live effect
// is evicted, and every source remains subject to the shared quality cap.
constexpr bool AllowSharedImpactFX(FSpellFXProfile P,int Active,int Ambient,bool bAmbientContact){
 if(P.MaxActive<2||P.MaxActive>4||Active<0||Ambient<0||Ambient>Active||Active>=P.MaxActive)return false;
 return !bAmbientContact||(Ambient==0&&Active<P.MaxActive-1);
}
// Short enemy contact bursts free slots earlier; authored player spells retain
// their existing two-second ceiling. Invalid designer values use safe defaults.
inline constexpr float DefaultEnemyImpactLifetime=.9f;
inline constexpr float DefaultAmbientImpactLifetime=.45f;
inline constexpr float MaxImpactLifetime=2.f;
inline float SafeImpactLifetime(float Requested,float Default=MaxImpactLifetime){
 const float Value=std::isfinite(Requested)&&Requested>0.f?Requested:Default;
 return !std::isfinite(Value)||Value<=0.f?MaxImpactLifetime
      :Value<.15f?.15f:Value>MaxImpactLifetime?MaxImpactLifetime:Value;
}
// Keep meaningful contacts at the full existing range on every graphics
// setting. Only low-priority distant particles are culled; audio is separate.
constexpr double EnemyImpactVisualRange(int Quality,bool bImportant){
 return bImportant?2200.0:Quality<=0?650.0:Quality==1?900.0:Quality==2?1400.0:2200.0;
}
inline bool AllowEnemyImpactVisual(double DistanceSquared,int Quality,bool bImportant){
 const double Radius=EnemyImpactVisualRange(Quality,bImportant);
 return std::isfinite(DistanceSquared)&&DistanceSquared>=0.0&&DistanceSquared<=Radius*Radius;
}
// Relic contacts reuse the existing single effect; never enlarge an evasion,
// miss, cover impact or no-damage contact. The outcome remains authoritative.
constexpr float RelicContactScale(bool Relic,bool Hit,bool Defended){
 return !Relic?1.f:Hit?1.25f:Defended?1.12f:1.f;
}
// Relic audio uses an optional alternate bank entry, never a second voice.
// Generic fallback pitch stays subtle and authored variants play as authored.
// Profile numbers match the canonical God enum; unknown values use generic relic assets.
constexpr const char* RelicProfileName(int Profile){
 return Profile==1?"Z":Profile==2?"Nyra":Profile==3?"Morvella":Profile==4?"Dom":"";
}
constexpr bool UseRelicContactAudio(bool Relic,bool Hit,bool Defended){
 return Relic&&(Hit||Defended);
}
constexpr float RelicFallbackPitch(bool Relic,bool Hit,bool Defended,bool HasVariant){
 return !UseRelicContactAudio(Relic,Hit,Defended)||HasVariant?1.f:Hit?.92f:.96f;
}
// Only measured health loss earns a native sword contact cue.
enum class EMeleeCue : unsigned char { None, Hit, Heavy, Critical, Riposte, Kill, Cleave };
inline EMeleeCue MeleeCue(float Damage,int Angle,bool Critical,bool Riposte,bool Kill,bool Secondary){
 if(!std::isfinite(Damage)||Damage<=0.f||Angle<0||Angle>3)return EMeleeCue::None;
 return Kill?EMeleeCue::Kill:Riposte?EMeleeCue::Riposte:Critical?EMeleeCue::Critical:
     Secondary?EMeleeCue::Cleave:Angle==0?EMeleeCue::Heavy:EMeleeCue::Hit;
}
constexpr const char* MeleeCueName(EMeleeCue Cue){
 switch(Cue){
 case EMeleeCue::Hit:return "Hit";
 case EMeleeCue::Heavy:return "Heavy";
 case EMeleeCue::Critical:return "Critical";
 case EMeleeCue::Riposte:return "Riposte";
 case EMeleeCue::Kill:return "Kill";
 case EMeleeCue::Cleave:return "Cleave";
 default:return "";
 }
}
constexpr float MeleeCueScale(EMeleeCue Cue){
 switch(Cue){
 case EMeleeCue::Kill:return 1.35f;
 case EMeleeCue::Riposte:return 1.25f;
 case EMeleeCue::Critical:return 1.2f;
 case EMeleeCue::Heavy:return 1.15f;
 case EMeleeCue::Cleave:return .85f;
 default:return 1.f;
 }
}
enum class ESpellCue : unsigned char { None, Hit, Dual, Critical, Riposte, Reaction, Kill, Heal };
inline ESpellCue SpellCue(int School,float Amount,bool Dual,bool Critical,bool Riposte,bool Reaction,bool Kill){
 if(School<0||School>=6||!std::isfinite(Amount)||Amount<=0.f)return ESpellCue::None;
 if(School==3)return ESpellCue::Heal;
 return Kill?ESpellCue::Kill:Reaction?ESpellCue::Reaction:Riposte?ESpellCue::Riposte:
     Critical?ESpellCue::Critical:Dual?ESpellCue::Dual:ESpellCue::Hit;
}
constexpr const char* SpellSchoolName(int School){
 return School==0?"Flame":School==1?"Frost":School==2?"Arcane":School==3?"Restoration":
     School==4?"Storm":School==5?"Nature":"";
}
constexpr const char* SpellCueName(ESpellCue Cue){
 switch(Cue){
 case ESpellCue::Hit:return "Hit";
 case ESpellCue::Dual:return "Dual";
 case ESpellCue::Critical:return "Critical";
 case ESpellCue::Riposte:return "Riposte";
 case ESpellCue::Reaction:return "Reaction";
 case ESpellCue::Kill:return "Kill";
 case ESpellCue::Heal:return "Heal";
 default:return "";
 }
}
constexpr float SpellCueScale(ESpellCue Cue){
 return Cue==ESpellCue::Kill?1.35f:Cue==ESpellCue::Reaction?1.3f:Cue==ESpellCue::Riposte?1.25f:
     Cue==ESpellCue::Critical?1.2f:Cue==ESpellCue::Dual?1.15f:1.f;
}
inline bool AllowFallbackFX(float Now,float LastAt,FSpellFXProfile P){
 return std::isfinite(Now)&&Now>=0.f&&(!std::isfinite(LastAt)||Now<LastAt||Now-LastAt>=P.FallbackGap);
}
inline constexpr float MaxImpulse = 24.f;
inline constexpr float MinHitGapSeconds = 0.09f;
struct FResult {
 float Offset;
 float LastAt;
 bool Triggered;
};
inline float Clamp(float Value, float Low, float High) {
 return Value < Low ? Low : Value > High ? High : Value;
}
// Closed-form cascade: the recoil decays at 12/s and the camera follows
// base zoom plus recoil at 10/s. Integrating both together avoids changing
// the feel with frame rate, even when the recoil target moves within a frame.
struct FCameraFrame { float Offset,Distance; };
inline FCameraFrame AdvanceCamera(float Offset,float CurrentDistance,float BaseDistance,float Delta){
 const float Base=std::isfinite(BaseDistance)?Clamp(BaseDistance,250.f,850.f):450.f;
 const float Current=std::isfinite(CurrentDistance)?Clamp(CurrentDistance,250.f,874.f):Base;
 const float SafeOffset=std::isfinite(Offset)?Clamp(Offset,0.f,MaxImpulse):0.f;
 const double T=std::isfinite(Delta)?Clamp(Delta,0.f,0.1f):0.f;
 const double Follow=std::exp(-10.0*T),Decay=std::exp(-12.0*T);
 const double Distance=Base+(double(Current)-Base)*Follow
     +5.0*SafeOffset*(Follow-Decay);
 return {Clamp(float(SafeOffset*Decay),0.f,MaxImpulse),Clamp(float(Distance),250.f,874.f)};
}
// Gameplay camera policy: user zoom is authoritative; context only adds
// a small bounded framing margin. Never rotates the aim or moves the pawn.
inline constexpr float DefaultDistance=450.f,MinDistance=250.f,MaxDistance=850.f;
inline constexpr float DefaultFov=90.f,MinFov=60.f,MaxFov=120.f;
constexpr int SafeFovMode(int Mode){return Mode<0?0:Mode>3?3:Mode;}
constexpr int StepFovMode(int Mode,int Direction){return SafeFovMode(SafeFovMode(Mode)+(Direction<0?-1:Direction>0?1:0));}
constexpr float FovStrength(int Mode){return Mode<=0?0.f:Mode==1?.5f:Mode==2?1.f:2.f;}
inline float SafeFov(float Fov){
 return std::isfinite(Fov)?Clamp(Fov,MinFov,MaxFov):DefaultFov;
}
inline float StepFov(float Fov,int Direction){
 return SafeFov(SafeFov(Fov)+(Direction>0?5.f:Direction<0?-5.f:0.f));
}
inline float SafeZoom(float Distance){
 return std::isfinite(Distance)?Clamp(Distance,MinDistance,MaxDistance):DefaultDistance;
}
inline float StepZoom(float Distance,int Direction){
 return SafeZoom(SafeZoom(Distance)+(Direction>0?65.f:Direction<0?-65.f:0.f));
}
// Optional shoulder composition. Center remains the default; signed
// offsets are camera-local and never rotate or translate the character.
constexpr int SafeShoulder(int Side){return Side<-1?-1:Side>1?1:Side;}
constexpr int StepShoulder(int Side,int Direction){
 return SafeShoulder(SafeShoulder(Side)+(Direction<0?-1:Direction>0?1:0));
}
inline float ShoulderOffset(int Side,float Zoom,bool Combat,bool Swimming,bool Finisher,bool Reduced,bool Modal){
 if(Modal)return 0.f;
 const float Scale=Clamp(SafeZoom(Zoom)/450.f,.55f,1.25f);
 const float Width=Reduced?44.f:Swimming?30.f:Finisher?36.f:Combat?58.f:44.f;
 return float(SafeShoulder(Side))*Width*Scale;
}
inline float AdvanceShoulder(float Current,float Target,float Delta,bool Reduced){
 const float To=std::isfinite(Target)?Clamp(Target,-75.f,75.f):0.f;
 if(Reduced||!std::isfinite(Current))return To;
 const float From=Clamp(Current,-75.f,75.f);
 const double T=std::isfinite(Delta)?Clamp(Delta,0.f,.1f):0.f;
 return Clamp(float(To+(From-To)*std::exp(-8.0*T)),-75.f,75.f);
}
struct FFraming {float Distance,Fov;};
inline FFraming Framing(float Zoom,float BaseFov,bool Sprint,bool Combat,bool Swimming,bool Finisher,bool Reduced,bool Modal,int FovMode=2){
 const float Base=SafeZoom(Zoom);
 const float Fov=SafeFov(BaseFov);
 if(Reduced||Modal)return {Base,Fov};
 // Contexts are exclusive; no cumulative zoom or FOV bonuses.
 const float Extra=Finisher?32.f:Swimming?24.f:Combat?40.f:Sprint?28.f:0.f;
 const float Wide=Finisher?0.f:Swimming?2.f:Combat?3.f:Sprint?5.f:0.f;
 return {SafeZoom(Base+Extra),SafeFov(Fov+Wide*FovStrength(SafeFovMode(FovMode)))};
}
// Retain normal FOV briefly after leaving cover so alternating collision
// results at doorframes cannot repeatedly widen and narrow the lens.
inline constexpr float ObstructionHoldSeconds=.30f;
inline float ObstructionHold(float Previous,bool Obstructed,float Delta){
 if(Obstructed)return ObstructionHoldSeconds;
 const float Hold=std::isfinite(Previous)?Clamp(Previous,0.f,ObstructionHoldSeconds):0.f;
 const float T=std::isfinite(Delta)?Clamp(Delta,0.f,.1f):0.f;
 return Clamp(Hold-T,0.f,ObstructionHoldSeconds);
}
inline float AdvanceFov(float Current,float Target,float Delta,bool Reduced){
 const float SafeTarget=SafeFov(Target);
 if(Reduced||!std::isfinite(Current))return SafeTarget;
 const float SafeCurrent=SafeFov(Current);
 const double T=std::isfinite(Delta)?Clamp(Delta,0.f,.1f):0.f;
 const float Next=SafeFov(float(SafeTarget+(SafeCurrent-SafeTarget)*std::exp(-5.0*T)));
 return T>0.0&&std::abs(Next-SafeTarget)<.01f?SafeTarget:Next;
}
inline FCameraFrame AdaptiveCamera(float Offset,float Current,float Target,float Delta,bool Reduced,bool Modal){
 if(Reduced)return {0.f,SafeZoom(Target)};
 return AdvanceCamera(Modal?0.f:Offset,Current,Target,Delta);
}
inline FResult ConfirmedHit(float CurrentOffset, float LastHitAt,
 float Now, float DealtDamage, int ComboStage, bool bBoss, bool bLethal,
 bool bReduceMotion, bool bBlockedByMenu) {
 const float SafeOffset = std::isfinite(CurrentOffset)
     ? Clamp(CurrentOffset, 0.f, MaxImpulse) : 0.f;
 const float SafeLast = std::isfinite(LastHitAt) ? LastHitAt : -100.f;
 if (bReduceMotion) return {0.f, SafeLast, false};
 if (bBlockedByMenu || !std::isfinite(Now) || Now < 0.f || !std::isfinite(DealtDamage)
     || DealtDamage <= 0.f || ComboStage < 1)
  return {SafeOffset, SafeLast, false};
 // Rapid dual casts must not accumulate an unbounded impulse. A world
 // clock reset is legitimate after respawn and must not lock out feedback.
 if (Now >= SafeLast && Now - SafeLast < MinHitGapSeconds)
  return {SafeOffset, SafeLast, false};
 const int Stage = ComboStage > 12 ? 12 : ComboStage;
 const bool bMilestone = Stage == 4 || Stage == 8 || Stage == 12;
 const float Strength = Clamp(
   2.1f + Clamp(DealtDamage, 0.f, 120.f) * 0.035f
   + Stage * 0.25f + (bMilestone ? 1.7f : 0.f)
   + (bBoss ? 1.2f : 0.f) + (bLethal ? 2.0f : 0.f),
   0.f, 10.f);
 return {Clamp(SafeOffset + Strength, 0.f, MaxImpulse), Now, true};
}
// Contact feedback adds a small floor, not a second additive hit impulse.
// Share the offensive cooldown to avoid a rapid double kick at lethal hits.
inline FResult ExecutionContact(float CurrentOffset,float LastHitAt,float Now,
 float WeaponWeight,bool Boss,bool Shatter,bool Reduced,bool Blocked) {
 const float Offset=std::isfinite(CurrentOffset)?Clamp(CurrentOffset,0.f,MaxImpulse):0.f;
 const float Last=std::isfinite(LastHitAt)?LastHitAt:-100.f;
 if(Reduced)return {0.f,Last,false};
 if(Blocked||!std::isfinite(Now)||Now<0.f||!std::isfinite(WeaponWeight)||WeaponWeight<=0.f
    ||(Now>=Last&&Now-Last<MinHitGapSeconds))return {Offset,Last,false};
 const float Strength=Clamp(2.5f*Clamp(WeaponWeight,0.65f,1.35f)+(Boss?2.f:0.f)+(Shatter?1.f:0.f),0.f,6.5f);
 return Strength>Offset?FResult{Strength,Now,true}:FResult{Offset,Last,false};
}
static_assert(MaxImpulse == 24.f, "Respect existing spring-arm clamp");
static_assert(MinHitGapSeconds >= 0.05f, "Avoid rapid camera jitter");
} // namespace MoonfallImpactFeedback
