#pragma once
// UE5 Omniattack direction policy. Engine-independent C++17 so CI can test
// swing sequences without pretending to run an Unreal gameplay build.
#include <cstdint>
#include <cmath>

namespace MoonfallOmniattack {
struct FFlow {
 std::uint8_t Remaining = 0x0f;
 int Last = -1;
 int Step = 0;
};
// A bounded profile for each automatic swing. Index values remain stable for
// existing Blueprint OnMeleeSwing listeners and animation assets.
struct FAttackProfile {
 const char* Name;
 float DamageScale, RecoveryScale, RangeScale, Radius, PostureScale;
};
inline constexpr FAttackProfile Profiles[4] = {
 {"OVERHEAD", 1.15f, 1.12f, 0.90f, 42.f, 0.30f},
 {"RIGHT SLASH", 1.00f, 0.94f, 1.00f, 70.f, 0.18f},
 {"LOW SWEEP", 0.92f, 1.06f, 0.95f, 78.f, 0.48f},
 {"LEFT CUT", 1.06f, 0.88f, 1.14f, 32.f, 0.12f}
};
inline constexpr const FAttackProfile& Profile(int Angle) noexcept {
 return Profiles[Angle >= 0 && Angle < 4 ? Angle : 1];
}
// Explicit authored weapon styles; no inference from rarity or affix.
// Style 0 is the exact legacy sword. Invalid values also fail to legacy.
struct FWeaponStyle {
 const char* Name;
 float Damage,Recovery,Reach,Width,Posture,Cleave;
};
inline constexpr FWeaponStyle WeaponStyles[]={
 {"BALANCED SWORD",1.f,1.f,1.f,1.f,1.f,1.f},
 {"GREATSWORD",1.18f,1.24f,1.08f,1.12f,1.15f,1.08f},
 {"DUELIST BLADE",0.93f,0.86f,1.04f,0.80f,0.85f,0.72f},
 {"DAGGERS",0.80f,0.72f,0.78f,0.72f,0.75f,0.65f},
 {"STAFF",0.90f,1.12f,1.20f,1.05f,1.10f,0.90f},
 {"WAND",0.70f,0.80f,0.70f,0.65f,0.60f,0.50f},
 {"SPELLBLADE",1.02f,0.95f,1.03f,0.95f,0.95f,0.85f},
 {"ARCANE FOCUS",0.75f,0.90f,0.72f,0.75f,0.70f,0.55f}
};
inline constexpr int WeaponStyleCount=8;
// Native fallback for unbound Focus weapons. Exact authored bindings win.
// Tier upgrades keep identity; rarity/affix reforges can change identity.
inline constexpr int NativeWeaponStyle(int Trait,int Rarity,int Tier){
 if(Trait!=3||Tier<1||Tier>25||Rarity<1||Rarity>5)return 0;
 return Rarity==1?4:Rarity==2?5:Rarity==3?6:7;
}
// Four merchant offers unlock in level order. Existing stock indices remain.
inline constexpr int MagicalVendorCount(int Level){
 return Level<1||Level>100?0:Level<10?1:Level<20?2:Level<30?3:4;
}

static_assert(sizeof(WeaponStyles)/sizeof(WeaponStyles[0])==WeaponStyleCount,"Weapon style count");
inline constexpr const FWeaponStyle& WeaponStyle(int Style) noexcept {
 return WeaponStyles[Style>=0&&Style<WeaponStyleCount?Style:0];
}
inline constexpr FAttackProfile StyledProfile(int Angle,int Style) noexcept {
 const auto& P=Profile(Angle);
 const auto& S=WeaponStyle(Style);
 return {P.Name,P.DamageScale*S.Damage,P.RecoveryScale*S.Recovery,
     P.RangeScale*S.Reach,P.Radius*S.Width,P.PostureScale*S.Posture};
}
// Multiple explicit progression bindings may overlap only if they agree.
// Ambiguous or invalid matching entries fail closed to the legacy sword.
struct FWeaponStyleChoice {
 int Selected=-1;
 bool Conflicted=false;
 void Offer(int Style) noexcept {
  if(Style<0||Style>=WeaponStyleCount){Conflicted=true;return;}
  if(Selected<0)Selected=Style;
  else if(Selected!=Style)Conflicted=true;
 }
 int Resolve() const noexcept {return Conflicted||Selected<0?0:Selected;}
};
// Two-handed styles cannot supply simultaneous shield protection.
inline constexpr bool ShieldCompatibleWeapon(int Style) noexcept {
 return Style==0||Style==2||Style==5||Style==6;
}
// 0 (None) is an explicit opt-out, not a missing selection.
struct FShieldStyleChoice {
 int Selected=-1;
 bool Conflicted=false;
 void Offer(int Style) noexcept {
  if(Style<0||Style>4){Conflicted=true;return;}
  if(Selected<0)Selected=Style;
  else if(Selected!=Style)Conflicted=true;
 }
 int Resolve() const noexcept {return Conflicted||Selected<0?0:Selected;}
};
// Offhand shield styles are explicitly bound, never inferred from an item
// affix. Passive armor contribution shares the existing global armor cap.
inline constexpr float ShieldMitigation(int Style,int Tier) noexcept {
 if(Style<1||Style>4||Tier<1||Tier>25)return 0.f;
 const float Base=Style==1?0.015f:Style==2?0.01f:Style==3?0.025f:0.04f;
 const float Value=Base+Tier*0.001f;
 return Value>0.065f?0.065f:Value;
}
// Bounded sweep samples: near and far arcs on each eligible side.
// Keep total secondary damage bounded even in dense enemy packs.
inline constexpr int CleaveSlots=4;
inline constexpr int CleaveTargetCap(int Angle) noexcept {
 return Angle==2?4:Angle==1||Angle==3?2:0;
}
inline constexpr float CleaveYaw(int Angle,int Slot) noexcept {
 if(Slot<0||Slot>=CleaveSlots)return 0.f;
 if(Angle==1)return Slot==0?25.f:Slot==1?50.f:0.f;
 if(Angle==3)return Slot==0?-25.f:Slot==1?-50.f:0.f;
 return Angle==2?(Slot==0?-25.f:Slot==1?25.f:Slot==2?-55.f:55.f):0.f;
}
inline constexpr float CleaveDamageScale(int Angle,int SecondaryIndex=0) noexcept {
 if(SecondaryIndex<0||SecondaryIndex>=CleaveTargetCap(Angle))return 0.f;
 return Angle==2?(SecondaryIndex<2?0.40f:0.20f):
     (SecondaryIndex==0?0.55f:0.30f);
}
// Damage must not resolve a captured hit after a callback moved the actor.
// Squared displacement is supplied by the engine; reject invalid inputs.
inline bool ContactStillLocal(double DistanceSquared) noexcept {
 return std::isfinite(DistanceSquared)&&DistanceSquared>=0.0&&DistanceSquared<=625.0;
}
// Crowd estimates are advisory; the existing collision sweeps own damage.
struct FCrowd {
 unsigned Left=0,Center=0,Right=0;
 void Add(float ForwardDot,float RightDot) noexcept {
  if(!std::isfinite(ForwardDot)||!std::isfinite(RightDot)||ForwardDot<0.5f)return;
  unsigned& Bucket=RightDot>0.30f?Right:RightDot< -0.30f?Left:Center;
  if(Bucket<2u)++Bucket;
 }
};
inline constexpr int CrowdPreference(const FCrowd& C) noexcept {
 return C.Left+C.Center+C.Right<2u?-1:
     C.Left&&C.Right?2:C.Right?1:C.Left?3:-1;
}
inline constexpr bool ComboFinisher(int IncomingStage,bool Connected) noexcept {
 return Connected&&(IncomingStage==3||IncomingStage==7||IncomingStage==11);
}
// Contextual executions only affect a confirmed primary blade contact.
struct FExecution { int Style; float DamageScale; };
inline constexpr FExecution Execution(int Angle,int Weapon,bool Eligible,bool Boss,bool Elite,
                                     bool Exposed,bool Counter,float Health,float Maximum) noexcept {
 if(!Eligible||Angle<0||Angle>3||!(Weapon==0||Weapon==1||Weapon==2||Weapon==3||Weapon==6)
    ||!(Health>0.f)||!(Maximum>0.f)||Health>Maximum
    ||!(Health<=3.402823466e38F)||!(Maximum<=3.402823466e38F))return {0,1.f};
 // Directional lethal hits retain their angle even without an earned opening.
 const int Direction=Angle==0?5:Angle==1?1:Angle==2?3:4;
 if(Boss)return {5,1.f};
 if(Counter&&!Elite&&Health<=Maximum*0.18f)return {2,1.50f};
 if(Exposed&&Health<=Maximum*(Elite?0.10f:0.18f))return {5,Elite?1.20f:1.35f};
 return {Counter?2:Direction,1.f};
}
static_assert(Execution(0,0,true,false,false,false,false,10,100).Style==5);
static_assert(Execution(1,0,true,false,false,false,true,18,100).DamageScale==1.50f);
static_assert(Execution(1,0,true,false,false,false,true,19,100).DamageScale==1.f);
static_assert(Execution(2,0,true,false,true,true,false,10,100).DamageScale==1.20f);
static_assert(Execution(2,0,true,true,false,true,true,1,100).DamageScale==1.f);
static_assert(Execution(2,4,true,false,false,true,true,1,100).Style==0);
static_assert(Execution(2,0,false,false,false,true,true,1,100).Style==0);
static_assert(Execution(2,0,true,false,false,true,true,0,100).Style==0);
// A verified dodge is a separate, attacker-bound opening. Never stack it
// with a parry or posture bonus, and never amplify a boss strike.
inline constexpr FExecution DodgeExecution(FExecution Base,bool Dodge,bool Boss,bool Elite,
                                           bool Counter,float Health,float Maximum) noexcept {
 if(Base.Style==0||!Dodge||Boss||Counter||Base.DamageScale>1.f
    ||!(Health>0.f)||!(Maximum>0.f)||Health>Maximum
    ||!(Maximum<=3.402823466e38F))return Base;
 return {4,Health<=Maximum*(Elite?0.10f:0.22f)?(Elite?1.15f:1.30f):1.f};
}
inline bool DodgeExecutionReady(float Now,float Until,bool SameTarget) noexcept {
 return SameTarget&&std::isfinite(Now)&&std::isfinite(Until)&&Now>=0.f
     &&Until>=Now&&Until-Now<=1.25f;
}
static_assert(DodgeExecution({1,1.f},true,false,false,false,22,100).DamageScale==1.30f);
static_assert(DodgeExecution({1,1.f},true,false,false,false,23,100).DamageScale==1.f);
static_assert(DodgeExecution({1,1.f},true,false,true,false,10,100).DamageScale==1.15f);
static_assert(DodgeExecution({5,1.f},true,true,false,false,1,100).Style==5);
static_assert(DodgeExecution({2,1.50f},true,false,false,true,1,100).DamageScale==1.50f);
static_assert(DodgeExecution({0,1.f},true,false,false,false,1,100).Style==0);
// Five choreography profiles; weapon weight changes cadence, not combat recovery.
struct FExecutionMotion { float Duration, Reach, Width, Impact, Recoil, Fall; };
inline constexpr FExecutionMotion ExecutionMotion(int Style,int Weapon,bool Boss,bool Reduced) noexcept {
 const float Weight=Weapon==1?1.10f:Weapon==3?0.83f:Weapon==2?0.90f:1.f;
 const float Reach=Weapon==1?1.22f:Weapon==3?0.68f:Weapon==2?0.88f:1.f;
 const float Base=Style==2?0.55f:Style==3?0.72f:Style==4?0.70f:Style==5?0.76f:0.65f;
 const float Time=Boss?0.78f:Base*Weight;
 return {Reduced?0.22f:(Time>0.84f?0.84f:Time),Reach,
         Weapon==1?1.18f:Weapon==3?0.72f:1.f,
         Style==5?0.48f:Style==2?0.28f:0.38f,
         Style==2?14.f:Style==3?22.f:Style==5?10.f:18.f,
         Style==5?78.f:Style==2?62.f:72.f};
}
// Fit authored choreography to the existing impact and recovery clock. Reject
// incompatible assets rather than playing wildly accelerated or slowed takes.
inline float ExecutionMontageRate(float Length,float AssetRate,float Duration) noexcept {
 if(!std::isfinite(Length)||!std::isfinite(AssetRate)||!std::isfinite(Duration)
    ||Length<=0.f||AssetRate<=0.f||Duration<=0.f)return 0.f;
 const float Rate=(Length/Duration)/AssetRate;
 return std::isfinite(Rate)&&Rate>=0.65f&&Rate<=1.75f?Rate:0.f;
}
// Shared impact clock keeps the weapon flash and victim recoil on the same beat.
inline constexpr float ExecutionClamp01(float V) noexcept {return V<0.f?0.f:V>1.f?1.f:V;}
inline constexpr float ExecutionImpactSeconds(int Style,int Weapon,bool Boss) noexcept {
 const auto Motion=ExecutionMotion(Style,Weapon,Boss,false);
 return Motion.Duration*Motion.Impact;
}
inline float ExecutionContact(float Age,float Impact,float Width) noexcept {
 if(!std::isfinite(Age)||!std::isfinite(Impact)||!std::isfinite(Width)||Width<=0.f||Age<0.f)return 0.f;
 return ExecutionClamp01(1.f-std::abs(Age-Impact)/Width);
}
inline float ExecutionCollapse(float Age,float Impact,float End) noexcept {
 if(!std::isfinite(Age)||!std::isfinite(Impact)||!std::isfinite(End)||End<=Impact)return 0.f;
 const float T=ExecutionClamp01((Age-Impact)/(End-Impact));
 return T*T*(3.f-2.f*T);
}
// Distinct victim motion profiles without moving the collision root or scaling
// authored meshes. Bosses retain their weight through reduced pose amplitudes.
struct FExecutionVictimStyle {float Pitch;float Roll;float Yaw;float Side;float Drop;};
inline constexpr FExecutionVictimStyle ExecutionVictimStyle(int Style) noexcept {
 return Style==1?FExecutionVictimStyle{0.85f,-20.f,-12.f,-12.f,20.f}:
        Style==2?FExecutionVictimStyle{1.10f,5.f,0.f,0.f,23.f}:
        Style==3?FExecutionVictimStyle{0.65f,24.f,16.f,12.f,18.f}:
        Style==4?FExecutionVictimStyle{0.80f,17.f,28.f,15.f,22.f}:
                 FExecutionVictimStyle{1.15f,0.f,0.f,0.f,30.f};
}
static_assert(ExecutionVictimStyle(1).Side<0.f&&ExecutionVictimStyle(3).Side>0.f);
static_assert(ExecutionVictimStyle(5).Drop>ExecutionVictimStyle(2).Drop);
static_assert(ExecutionImpactSeconds(2,3,false)<ExecutionImpactSeconds(2,1,false));
static_assert(ExecutionImpactSeconds(5,0,true)>0.f);
// Cosmetic one-shot contact: ignore late frames instead of replaying stale sound.
inline bool ExecutionCueDue(float Age,float Duration,float Impact,bool AlreadyPlayed) noexcept {
 return !AlreadyPlayed&&std::isfinite(Age)&&std::isfinite(Duration)&&std::isfinite(Impact)
    &&Duration>0.f&&Impact>=0.f&&Impact<=1.f&&Age>=Duration*Impact&&Age<=Duration;
}
// Offensive spell schools select their own defeat choreography. Healing
// and invalid schools cannot claim a spell execution presentation.
inline constexpr int SpellExecutionStyle(int School,bool Boss) noexcept {
 return School==0||School==1||School==2||School==4||School==5
    ?(Boss?5:School==0?5:School==1?2:School==2?1:School==4?4:3):0;
}
static_assert(SpellExecutionStyle(3,false)==0&&SpellExecutionStyle(-1,true)==0);
static_assert(SpellExecutionStyle(0,false)!=SpellExecutionStyle(1,false));
static_assert(SpellExecutionStyle(4,true)==5);
// Cosmetic profiles for all eight weapon families, independent of damage.
struct FExecutionImpactProfile {float Length,Thickness,Secondary,Light,Radius,Pitch;float R,G,B;};
inline constexpr FExecutionImpactProfile ExecutionImpactProfile(int Weapon) noexcept {
 return Weapon==1?FExecutionImpactProfile{1.22f,1.30f,0.70f,1.12f,1.10f,0.88f,0.72f,0.85f,1.f}:
        Weapon==2?FExecutionImpactProfile{1.05f,0.70f,0.42f,0.80f,0.88f,1.07f,0.55f,0.85f,1.f}:
        Weapon==3?FExecutionImpactProfile{0.68f,0.65f,0.90f,0.72f,0.75f,1.14f,0.62f,0.80f,1.f}:
        Weapon==4?FExecutionImpactProfile{1.18f,1.15f,0.82f,1.08f,1.15f,0.92f,0.55f,0.46f,1.f}:
        Weapon==5?FExecutionImpactProfile{0.58f,0.55f,0.28f,0.70f,0.75f,1.16f,0.42f,0.78f,1.f}:
        Weapon==6?FExecutionImpactProfile{1.06f,0.92f,0.72f,1.00f,1.05f,1.03f,0.38f,0.92f,0.85f}:
        Weapon==7?FExecutionImpactProfile{0.72f,0.85f,0.88f,0.95f,1.12f,1.08f,0.72f,0.52f,1.f}:
                  FExecutionImpactProfile{1.f,1.f,0.65f,1.f,1.f,1.f,0.2f,0.78f,1.f};
}
// Spell contact uses a stationary elemental light instead of blade trails.
inline constexpr FExecutionImpactProfile SpellExecutionImpactProfile(int School,bool Secondary) noexcept {
 const float S=Secondary?0.65f:1.f;
 return School==0?FExecutionImpactProfile{0.f,0.f,0.f,1.10f*S,1.15f,0.94f,1.f,0.18f,0.05f}:
        School==1?FExecutionImpactProfile{0.f,0.f,0.f,0.80f*S,0.90f,1.10f,0.18f,0.78f,1.f}:
        School==2?FExecutionImpactProfile{0.f,0.f,0.f,1.00f*S,1.00f,0.90f,0.62f,0.24f,1.f}:
        School==4?FExecutionImpactProfile{0.f,0.f,0.f,1.15f*S,1.20f,1.06f,1.f,0.86f,0.18f}:
        School==5?FExecutionImpactProfile{0.f,0.f,0.f,0.75f*S,0.95f,0.98f,0.24f,0.82f,0.20f}:
                  FExecutionImpactProfile{0.f,0.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f};
}
static_assert(SpellExecutionImpactProfile(4,true).Light<SpellExecutionImpactProfile(4,false).Light);
static_assert(SpellExecutionImpactProfile(3,false).Light==0.f);
static_assert(ExecutionImpactProfile(1).Length>ExecutionImpactProfile(3).Length);
static_assert(ExecutionImpactProfile(4).Radius>ExecutionImpactProfile(5).Radius);
static_assert(ExecutionImpactProfile(7).Secondary>ExecutionImpactProfile(5).Secondary);
inline constexpr float ExecutionSoundPitch(int Weapon,bool Boss) noexcept {
 return Boss?0.86f:ExecutionImpactProfile(Weapon).Pitch;
}
// Ease the moving trail toward actual contact without repositioning the hero.
inline float ExecutionTrailContact(float Age,float Impact,float Duration) noexcept {
 if(!std::isfinite(Duration)||Duration<=0.f)return 0.f;
 const float Contact=ExecutionContact(Age,Impact,Duration*0.20f);
 return Contact*Contact*(3.f-2.f*Contact);
}
static_assert(ExecutionSoundPitch(1,false)<ExecutionSoundPitch(3,false));
static_assert(ExecutionSoundPitch(3,true)==0.86f);
// Stable per-weapon/style slots allow alternating takes even between kill chains.
inline constexpr int ExecutionVariantCount=WeaponStyleCount*5;
inline constexpr int ExecutionVariantSlot(int Weapon,int Style) noexcept {
 return Weapon>=0&&Weapon<WeaponStyleCount&&Style>=1&&Style<=5?Weapon*5+Style-1:-1;
}
inline bool ExecutionTravelSafe(double MovementSquared) noexcept {
 return std::isfinite(MovementSquared)&&MovementSquared>=0.0&&MovementSquared<=14400.0;
}
static_assert(ExecutionVariantSlot(0,1)==0);
static_assert(ExecutionVariantSlot(7,5)==ExecutionVariantCount-1);
static_assert(ExecutionVariantSlot(-1,1)==-1);
static_assert(ExecutionVariantSlot(0,6)==-1);
inline constexpr float ExecutionReplayWindow=1.55f;
// Do not park a defeated enemy in a queue that cannot begin in time.
inline bool CanQueueExecution(float Wait) noexcept {
 return std::isfinite(Wait)&&Wait>=0.f&&Wait<=ExecutionReplayWindow;
}
inline bool CanReplayExecution(float Age,double MovementSquared,double TargetDistanceSquared) noexcept {
 return CanQueueExecution(Age)
     &&std::isfinite(MovementSquared)&&MovementSquared>=0.0&&MovementSquared<=32400.0
     &&std::isfinite(TargetDistanceSquared)&&TargetDistanceSquared>=0.0&&TargetDistanceSquared<=122500.0;
}
static_assert(ExecutionMotion(5,1,false,false).Duration<=0.84f);
static_assert(ExecutionMotion(2,3,false,false).Duration<ExecutionMotion(2,1,false,false).Duration);
static_assert(ExecutionMotion(1,3,false,false).Reach<ExecutionMotion(1,1,false,false).Reach);
static_assert(ExecutionMotion(4,1,true,true).Duration==0.22f);
static_assert(ExecutionMotion(5,0,true,false).Duration==0.78f);
inline constexpr float CleaveFinisherScale(bool Finisher) noexcept {
 return Finisher?1.10f:1.f;
}
inline constexpr float CleavePostureRate(bool Finisher) noexcept {
 return Finisher?0.75f:0.5f;
}
// Short crossfades for already active authored sword chains. Presentation
// only: never modify the accepted swing's damage, cooldown or input buffer.
inline float ChainBlendTime(float Recovery,bool Finisher) noexcept {
 if(!std::isfinite(Recovery)||Recovery<=0.f)return 0.06f;
 const float Time=Recovery*(Finisher?0.22f:0.16f);
 return Time<0.04f?0.04f:Time>0.12f?0.12f:Time;
}
// Distinct presentation cues retain existing damage and boss recovery.
inline constexpr const char* ReactionCue(int Angle) noexcept {
 return Angle==0?"Combat.Hit.Overhead":Angle==1?"Combat.Hit.Right":
     Angle==2?"Combat.Hit.Low":Angle==3?"Combat.Hit.Left":"";
}
inline constexpr float ReactionDuration(int Angle,bool Secondary,bool Finisher) noexcept {
 if(Angle<0||Angle>3)return 0.f;
 return Secondary?(Finisher?0.23f:0.22f):
     (Finisher||Angle==0||Angle==2?0.24f:0.22f);
}
// Twelve equally likely rolls divide evenly into 1, 2, 3 or 4 choices.
inline constexpr int FairRollCount = 12;
inline void Reset(FFlow& Flow) noexcept { Flow = FFlow{}; }
inline constexpr bool ValidAngle(int Angle) noexcept { return Angle >= 0 && Angle < 4; }
// Existing quick/heavy/sweep/crush patterns map to right/high/low/left.
inline constexpr int EnemyAngle(int Pattern) noexcept {
 return Pattern == 0 ? 1 : Pattern == 1 ? 0 : Pattern == 2 ? 2 : Pattern == 3 ? 3 : -1;
}
inline constexpr const char* GuardName(int Angle) noexcept {
 return Angle == 0 ? "HIGH" : Angle == 1 ? "RIGHT" : Angle == 2 ? "LOW" : Angle == 3 ? "LEFT" : "";
}
inline constexpr float GuardCostScale(int Angle) noexcept {
 return Angle == 0 ? 1.15f : Angle == 2 ? 1.10f : Angle == 3 ? 1.05f : 1.f;
}
inline constexpr int AnticipatedGuard(int LastAttack) noexcept {
 return ValidAngle(LastAttack) ? (LastAttack + 2) % 4 : -1;
}
// A riposte denies immediate re-guard; increasing posture pressure
// shortens anticipation without changing mitigation or attack timing.
inline float GuardRecoveryWindow(float Posture,float Maximum,bool Riposte) noexcept {
 if(Riposte||!std::isfinite(Posture)||!std::isfinite(Maximum)
    ||Maximum<=0.f||Posture<0.f||Posture>Maximum)return 0.f;
 return 1.6f-0.8f*(Posture/Maximum);
}
// Shared defensive read for combat and presentation. Reject invalid or
// expired state and rear/flank approaches rather than showing a false guard.
inline int ActiveGuard(int Angle,float Now,float Until,float BrokenUntil,double FrontDot) noexcept {
 if(!ValidAngle(Angle)||!std::isfinite(Now)||!std::isfinite(Until)
    ||!std::isfinite(BrokenUntil)||!std::isfinite(FrontDot)
    ||Now<0.f||Now>=Until||Now<BrokenUntil||FrontDot<0.5||FrontDot>1.0001)return -1;
 return Angle;
}
inline constexpr float GuardDamageScale(int Attack, int Guard, bool Riposte) noexcept {
 return !Riposte && ValidAngle(Attack) && Attack == Guard ? 0.65f : 1.f;
}
// Heavy and low strikes strain a matching guard even though health damage
// is mitigated. Only an actual damaging contact can spend this pressure.
inline constexpr float GuardPostureScale(int Angle,float GuardScale,bool ArmedLand) noexcept {
 return ArmedLand&&GuardScale==0.65f?(Angle==0?1.25f:Angle==2?1.15f:1.f):1.f;
}
static_assert(GuardPostureScale(0,0.65f,true)==1.25f);
static_assert(GuardPostureScale(2,0.65f,true)==1.15f);
static_assert(GuardPostureScale(0,1.f,true)==1.f);
static_assert(GuardPostureScale(0,0.65f,false)==1.f);
// Prefer a high-damage overhead when exposed, or posture pressure near a
// break. Never discard unused angles or override a known guard.
inline int PreferredAngle(float Posture,float MaxPosture,bool Exposed,bool Riposte) noexcept {
 if(Exposed||Riposte)return 0;
 if(!std::isfinite(Posture)||!std::isfinite(MaxPosture)||MaxPosture<=0.f||Posture<0.f||Posture>MaxPosture)return -1;
 return Posture>=MaxPosture*0.75f?2:-1;
}
// Advisory bounding-cylinder contact estimate for an already known opponent.
 // No extra collision queries, target movement or range extension.
inline unsigned ReachMask(float Range,float Forward,float SideSquared,float TargetRadius,float HeightOffset=0.f,float TargetHalfHeight=0.f,int Style=0) noexcept {
 if(!std::isfinite(Range)||!std::isfinite(Forward)||!std::isfinite(SideSquared)
    ||!std::isfinite(TargetRadius)||!std::isfinite(HeightOffset)||!std::isfinite(TargetHalfHeight)
    ||Range<=0.f||Forward<0.f||SideSquared<0.f||TargetRadius<0.f||TargetHalfHeight<0.f)return 0;
 const double Vertical=std::fmax(0.0,std::abs(static_cast<double>(HeightOffset))-TargetHalfHeight);
 unsigned Mask=0;
 for(int Angle=0;Angle<4;++Angle){
  const auto Attack=StyledProfile(Angle,Style);
  float End=Range*Attack.RangeScale;
  End=End<60.f?60.f:End>350.f?350.f:End;
  const double Beyond=Forward>End?static_cast<double>(Forward)-End:0.0;
  const double Horizontal=std::fmax(0.0,std::sqrt(Beyond*Beyond+SideSquared)-TargetRadius);
  if(Horizontal*Horizontal+Vertical*Vertical<=static_cast<double>(Attack.Radius)*Attack.Radius)Mask|=1u<<Angle;
 }
 return Mask;
}
// Keep the prior confirmed opponent's reach authoritative when available.
// Otherwise combine advisory estimates from the already queried crowd.
inline constexpr unsigned ContextReachMask(unsigned Prior,unsigned Crowd) noexcept {
 const unsigned Known=Prior&15u;
 return Known?Known:Crowd&15u;
}
static_assert(ContextReachMask(2u,13u)==2u);
static_assert(ContextReachMask(0u,13u)==13u);
static_assert(ContextReachMask(16u,32u)==0u);
inline int Next(FFlow& Flow, unsigned Roll, int Avoid = -1, int Prefer = -1, unsigned Reachable=0) noexcept {
 // Reject impossible bit masks and step counts rather than entering a stuck bag.
 if ((Flow.Remaining & 0xf0u) != 0 || Flow.Step < 0 || Flow.Step > 4
     || Flow.Last < -1 || Flow.Last > 3) Reset(Flow);
 if (Flow.Remaining == 0) Flow.Remaining = 0x0f;
 std::uint8_t Choices = Flow.Remaining;
 // The previous cycle's last direction cannot immediately repeat.
 if (Flow.Remaining == 0x0f && Flow.Last >= 0 && Flow.Last < 4)
  Choices = static_cast<std::uint8_t>(Choices & ~(1u << Flow.Last));
 // A likely connecting attack takes priority, but never discard unused
 // directions or force a repeat if none of the available angles can reach.
 const auto InReach=static_cast<std::uint8_t>(Choices & Reachable);
 if(InReach!=0)Choices=InReach;
 // Prefer exposed angles without discarding the final unused angle.
 if (ValidAngle(Avoid)) {
  const auto Exposed = static_cast<std::uint8_t>(Choices & ~(1u << Avoid));
  if (Exposed != 0) Choices = Exposed;
 }
 if(ValidAngle(Prefer)&&(Choices&(1u<<Prefer))!=0)
  Choices=static_cast<std::uint8_t>(1u<<Prefer);
 unsigned Count = 0;
 for (int Angle = 0; Angle < 4; ++Angle)
  if ((Choices & (1u << Angle)) != 0) ++Count;
 // A valid nonempty four-angle bag always has at least three choices
 // at the start of a cycle, and at least one choice within the cycle.
 if (Count == 0) { Reset(Flow); return 0; }
 unsigned Choice = Roll % Count;
 int Selected = 0;
 for (int Angle = 0; Angle < 4; ++Angle) {
  if ((Choices & (1u << Angle)) == 0) continue;
  if (Choice == 0) { Selected = Angle; break; }
  --Choice;
 }
 Flow.Remaining = static_cast<std::uint8_t>(Flow.Remaining & ~(1u << Selected));
 Flow.Last = Selected;
 Flow.Step = Flow.Step == 4 ? 1 : Flow.Step + 1;
 return Selected;
}
} // namespace MoonfallOmniattack
