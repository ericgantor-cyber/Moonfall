#pragma once
#include <cmath>
// Bounded decision-time pack coordination; no new timers or actor registry.
namespace MoonfallPackTactics {
enum class CombatRole : unsigned int { Vanguard=0u, Scout=1u, Ranged=2u, PackLeader=3u, Caster=4u };
constexpr CombatRole RoleForEncounterSlot(int Slot,bool bElite){
 if(bElite)return CombatRole::PackLeader;
 return Slot==0?CombatRole::Scout:Slot==1?CombatRole::Ranged:CombatRole::Vanguard;
}
constexpr CombatRole RoleForBossMinion(int Slot){return Slot==1?CombatRole::Caster:CombatRole::Vanguard;}
constexpr bool IsRangedRole(CombatRole Role){return Role==CombatRole::Ranged||Role==CombatRole::Caster;}
constexpr bool IsCasterRole(CombatRole Role){return Role==CombatRole::Caster;}
constexpr float RangedProjectileSpeed(bool bCaster){return bCaster?650.f:850.f;}
constexpr float RangedProjectileWindup(bool bCaster){return bCaster?1.2f:0.95f;}
constexpr float RangedProjectileDamageScale(bool bCaster){return bCaster?0.95f:1.f;}
constexpr double RangedPreferredRange=390.0;
constexpr float RangedAttackRange=520.f;
// Archers maintain longer firing lanes; casters stay near the front
// to support allies. Existing generic constants remain compatibility aliases.
struct FRangedSpacing {float Retreat,Preferred,Attack,SideOffset,RecoveryScale;};
constexpr FRangedSpacing RangedSpacing(bool Caster){
 return Caster?FRangedSpacing{230.f,335.f,470.f,75.f,1.15f}
              :FRangedSpacing{320.f,435.f,550.f,55.f,0.95f};
}
// Keep the established generic policy for callers without a committed role.
// Live enemy AI explicitly selects the new archer/caster overload.
inline int RangedRepositionMode(double Distance){
 if(!std::isfinite(Distance)||Distance<0.0)return 0;
 return Distance<280.0?-1:Distance>RangedAttackRange?1:0;
}
inline int RangedRepositionMode(double Distance,bool Caster){
 if(!std::isfinite(Distance)||Distance<0.0)return 0;
 const auto S=RangedSpacing(Caster);
 return Distance<S.Retreat?-1:Distance>S.Attack?1:0;
}
// Scale only the already-committed ordinary projectile recovery; no extra
// shot, new timer or change to the warning/impact clock.
inline float RangedRecovery(float Recovery,bool Caster){
 if(!std::isfinite(Recovery)||Recovery<=0.f)return 1.f;
 return std::fmax(0.65f,std::fmin(10.f,Recovery*RangedSpacing(Caster).RecoveryScale));
}
static_assert(RangedSpacing(false).Retreat<RangedSpacing(false).Preferred
 &&RangedSpacing(false).Preferred<RangedSpacing(false).Attack);
static_assert(RangedSpacing(true).Retreat<RangedSpacing(true).Preferred
 &&RangedSpacing(true).Preferred<RangedSpacing(true).Attack);
// Authored ordinary melee personalities. Zero preserves existing behavior.
struct FPersonality {float Chase,Flank,Strafe;};
constexpr FPersonality Personality(int Kind,bool Eligible){
 if(!Eligible)return {1.f,1.f,1.f};
 return Kind==1?FPersonality{1.12f,0.65f,0.85f}:
        Kind==2?FPersonality{0.95f,1.35f,1.15f}:
        Kind==3?FPersonality{0.85f,1.05f,1.25f}:FPersonality{1.f,1.f,1.f};
}
// Automatic assignment is a spawn-time choice, not a per-tick random roll.
// Explicit 0..3 overrides survive; invalid values fail to the neutral profile.
// Native scouts prefer flanking; bosses, elites, ranged and practice actors
// are excluded by the caller. No persistence across actor recreation implied.
constexpr int SpawnPersonality(int Requested,bool Eligible,bool Scout,unsigned ActorId){
 if(!Eligible)return 0;
 if(Requested>=0&&Requested<=3)return Requested;
 if(Requested!=-1)return 0;
 if(Scout)return 2;
 const unsigned Roll=ActorId%10u;
 return Roll<4u?0:Roll<7u?1:Roll<9u?2:3;
}
// Lunar enemies reuse the existing ordinary melee decision system.
 // A region selects the stalking style; severe daytime mutations favor
 // heavy pressure, while night hunters retain their flanking behavior.
 constexpr int LunarPersonality(int Requested,bool Eligible,int Region,int Stage,bool Night){
  if(!Eligible||Requested!=-1||Region<0||Region>=6||Stage<1||Stage>3)return Requested;
  if(Night)return 2;
  if(Stage==3)return 1;
  return Region%3==0?1:Region%3==1?3:2;
 }
 static_assert(LunarPersonality(-1,true,0,1,false)==1);
 static_assert(LunarPersonality(-1,true,1,2,false)==3);
 static_assert(LunarPersonality(-1,true,2,1,false)==2);
 static_assert(LunarPersonality(-1,true,5,3,false)==1);
 static_assert(LunarPersonality(-1,true,5,3,true)==2);
 static_assert(LunarPersonality(0,true,5,3,true)==0);
 static_assert(LunarPersonality(-1,false,5,3,true)==-1);
 static_assert(LunarPersonality(-1,true,6,3,true)==-1);
 static_assert(LunarPersonality(-1,true,0,0,false)==-1);
 static_assert(LunarPersonality(-1,true,0,4,false)==-1);
// Specialized strikes reuse the existing single committed attack and tell.
// No added hit, cooldown timer, projectile or damage callback.
struct FSpecializedStrike {int Kind;float Windup,Damage,Range;};
// Distinct rhythms without more attacks, timers or damage callbacks.
constexpr int StrikeCadence(int PersonalityKind,bool Ranged,bool Caster){
 if(Ranged)return Caster?5:4;
 return PersonalityKind==1?3:PersonalityKind==2?4:PersonalityKind==3?5:0;
}
constexpr FSpecializedStrike SpecializedStrike(int PersonalityKind,int Sequence,
 bool Eligible,bool Ranged,bool Caster){
 const int Cadence=StrikeCadence(PersonalityKind,Ranged,Caster);
 if(!Eligible||Sequence<=0||Cadence<=0||Sequence%Cadence!=0)return {0,0.f,0.f,0.f};
 if(Ranged)return Caster?FSpecializedStrike{5,1.45f,1.f,1.f}
                         :FSpecializedStrike{4,1.15f,1.1f,1.f};
 return PersonalityKind==1?FSpecializedStrike{1,1.05f,1.8f,1.f}
       :PersonalityKind==2?FSpecializedStrike{2,0.90f,0.90f,1.35f}
       :PersonalityKind==3?FSpecializedStrike{3,0.80f,1.05f,1.15f}
       :FSpecializedStrike{0,0.f,0.f,0.f};
}
// Named lunar strikes replace an existing melee commitment. No extra hit,
 // new defense rule, or hidden reduction of the standard warning.
 constexpr FSpecializedStrike LunarSignature(int Region,int Sequence,bool Eligible){
  if(!Eligible||Region<0||Region>=6||Sequence<=0)return {0,0.f,0.f,0.f};
  const int Cadence=Region==0||Region==3||Region==5?4:3;
  if(Sequence%Cadence!=0)return {0,0.f,0.f,0.f};
  switch(Region){
   case 0:return {6,1.25f,1.95f,1.05f}; // Ash-veil crush
   case 1:return {7,0.95f,1.10f,1.45f}; // Hushed reach
   case 2:return {8,1.15f,1.35f,1.30f}; // Rib fracture
   case 3:return {9,1.40f,1.65f,1.45f}; // Moonsplit sweep
   case 4:return {10,1.05f,1.20f,1.60f}; // Pale lunge
   case 5:return {11,1.55f,2.f,1.25f}; // Crown crush
   default:return {0,0.f,0.f,0.f};
  }
 }
 static_assert(LunarSignature(0,4,true).Kind==6&&LunarSignature(0,3,true).Kind==0);
 static_assert(LunarSignature(1,3,true).Kind==7&&LunarSignature(1,3,true).Range==1.45f);
 static_assert(LunarSignature(2,3,true).Kind==8&&LunarSignature(3,4,true).Kind==9);
 static_assert(LunarSignature(4,3,true).Kind==10&&LunarSignature(5,4,true).Kind==11);
 static_assert(LunarSignature(5,4,true).Windup==1.55f&&LunarSignature(5,4,true).Damage==2.f);
 static_assert(LunarSignature(-1,4,true).Kind==0&&LunarSignature(6,4,true).Kind==0);
 static_assert(LunarSignature(0,0,true).Kind==0&&LunarSignature(0,-4,true).Kind==0);
 static_assert(LunarSignature(5,4,false).Kind==0);
// Stage two retains the established signature. Stage one weakens its
// bonus, while stage three extends warning and increases damage modestly.
// Never shorten the original warning or increase the maximum reach.
constexpr FSpecializedStrike StagedLunarSignature(int Region,int Sequence,bool Eligible,int Stage){
 if(Stage<1||Stage>3)return {};
 auto Strike=LunarSignature(Region,Sequence,Eligible);
 if(Strike.Kind==0)return Strike;
 if(Stage==1){
  Strike.Damage=1.f+(Strike.Damage-1.f)*.65f;
 }else if(Stage==3){
  Strike.Windup+=.20f;
  const float Damage=Strike.Damage+.10f;
  Strike.Damage=Damage>2.1f?2.1f:Damage;
 }
 return Strike;
}
constexpr bool LunarSignatureMatchesRegion(int Kind,int Region){
 return Region>=0&&Region<6&&Kind==6+Region;
}
static_assert(StagedLunarSignature(5,4,true,1).Damage<2.f);
static_assert(StagedLunarSignature(5,4,true,2).Damage==2.f);
static_assert(StagedLunarSignature(5,4,true,3).Damage<=2.1f);
static_assert(StagedLunarSignature(5,4,true,3).Windup>1.55f);
static_assert(StagedLunarSignature(5,4,true,0).Kind==0&&StagedLunarSignature(5,4,true,4).Kind==0);
static_assert(StagedLunarSignature(5,3,true,3).Kind==0&&StagedLunarSignature(5,4,false,3).Kind==0);
static_assert(LunarSignatureMatchesRegion(11,5)&&!LunarSignatureMatchesRegion(6,5)&&!LunarSignatureMatchesRegion(5,-1));
// Signature presentation uses the committed strike's identity. No collision
// transform, animation-dependent damage, or new defensive cue.
// Powerful signatures expose a counterattack window on both hit and miss.
// Recovery only extends the existing cooldown; never bypass stagger recovery.
constexpr float LunarSignatureRecovery(int Kind){
 switch(Kind){
 case 6:return .45f;
 case 7:return .20f;
 case 8:return .35f;
 case 9:return .50f;
 case 10:return .25f;
 case 11:return .65f;
 default:return 0.f;
 }
}
static_assert(LunarSignatureRecovery(0)==0.f&&LunarSignatureRecovery(12)==0.f);
static_assert(LunarSignatureRecovery(11)>LunarSignatureRecovery(6));
static_assert(LunarSignatureRecovery(7)>0.f&&LunarSignatureRecovery(11)<=.65f);
// Match the stronger moon-broken commitment with a longer punish window.
constexpr float StagedLunarRecovery(int Kind,int Stage){
 const float Base=LunarSignatureRecovery(Kind);
 if(Base<=0.f||Stage<1||Stage>3)return 0.f;
 return Stage==3?Base+.15f:Base;
}
// A malformed pair of mutually exclusive mutation tags is not a signature.
constexpr int LunarStageFromTags(bool Touched,bool Claimed,bool Broken){
 return !Touched||(Claimed&&Broken)?0:Broken?3:Claimed?2:1;
}
static_assert(StagedLunarRecovery(11,3)>.65f&&StagedLunarRecovery(11,3)<=.81f);
static_assert(StagedLunarRecovery(6,1)==LunarSignatureRecovery(6));
static_assert(StagedLunarRecovery(0,3)==0.f&&StagedLunarRecovery(6,0)==0.f);
static_assert(LunarStageFromTags(true,false,false)==1&&LunarStageFromTags(true,true,false)==2&&LunarStageFromTags(true,false,true)==3);
static_assert(LunarStageFromTags(false,true,false)==0&&LunarStageFromTags(true,true,true)==0);
// Named predators retain an individual stalking personality instead of
// converging on one generic aggressive profile at high corruption.
constexpr int NamedLunarPersonality(int Requested,bool Eligible,int Region,int Stage,bool Night){
 if(Requested!=-1||!Eligible||Region<0||Region>=6||Stage<1||Stage>3)return Requested;
 if(Region==1||Region==2)return 3; // Hushed One and Rib-Saint: patient
 if(Region==4)return 2; // Pale Stalker: flanking
 if(Night&&Region==3)return 2; // Howler circles at night
 return 1; // heavy predators
}
constexpr bool ValidCommittedLunarStage(int Stage){return Stage>=1&&Stage<=3;}
static_assert(NamedLunarPersonality(-1,true,1,3,true)==3);
static_assert(NamedLunarPersonality(-1,true,4,3,false)==2);
static_assert(NamedLunarPersonality(-1,true,3,2,true)==2);
static_assert(NamedLunarPersonality(-1,true,3,2,false)==1);
static_assert(NamedLunarPersonality(0,true,5,3,true)==0);
static_assert(NamedLunarPersonality(-1,true,6,3,true)==-1);
static_assert(!ValidCommittedLunarStage(0)&&ValidCommittedLunarStage(3)&&!ValidCommittedLunarStage(4));

struct FLunarPose {float Pitch,Yaw,Roll;};
constexpr FLunarPose LunarSignaturePose(int Kind,float Progress,float Weight,bool Reduced){
 if(Reduced||!(Progress>=0.f&&Progress<=1.f)||!(Weight>=0.f&&Weight<=1.f))return {};
 const float A=4.f*Progress*(1.f-Progress)*Weight;
 switch(Kind){
 case 6:return {-14.f*A,3.f*A,6.f*A};
 case 7:return {10.f*A,-7.f*A,-5.f*A};
 case 8:return {-6.f*A,5.f*A,13.f*A};
 case 9:return {8.f*A,14.f*A,-8.f*A};
 case 10:return {-12.f*A,4.f*A,2.f*A};
 case 11:return {16.f*A,-3.f*A,9.f*A};
 default:return {};
 }
}
constexpr const char* LunarSignatureAudioKey(int Kind){
 switch(Kind){
 case 6:return "Lunar.Signature.AshVeil";
 case 7:return "Lunar.Signature.Hushed";
 case 8:return "Lunar.Signature.RibSaint";
 case 9:return "Lunar.Signature.Moonsplit";
 case 10:return "Lunar.Signature.Pale";
 case 11:return "Lunar.Signature.Crown";
 default:return "";
 }
}
static_assert(LunarSignaturePose(6,.5f,1.f,false).Pitch==-14.f);
static_assert(LunarSignaturePose(9,.5f,.5f,false).Yaw==7.f);
static_assert(LunarSignaturePose(11,.5f,1.f,true).Pitch==0.f);
static_assert(LunarSignaturePose(11,1.f,1.f,false).Pitch==0.f);
static_assert(LunarSignaturePose(11,-1.f,1.f,false).Pitch==0.f);
static_assert(LunarSignaturePose(11,.5f,2.f,false).Pitch==0.f);
static_assert(LunarSignaturePose(0,.5f,1.f,false).Roll==0.f);
static_assert(LunarSignatureAudioKey(6)[0]=='L'&&LunarSignatureAudioKey(11)[0]=='L'&&LunarSignatureAudioKey(12)[0]=='\0');
// A support cast replaces a normal attack. Limited attempts and a single
// successful reception per ally prevent mutual healing loops.
inline constexpr int SupportAttempts=2;
inline constexpr float SupportWindup=1.4f,SupportRecovery=3.f;
inline float SupportHeal(float Health,float MaxHealth,int Received){
 if(Received!=0||!std::isfinite(Health)||!std::isfinite(MaxHealth)
    ||Health<=0.f||MaxHealth<=0.f||Health>=MaxHealth||Health/MaxHealth>0.55f)return 0.f;
 return std::fmin(80.f,std::fmin(MaxHealth*0.12f,MaxHealth-Health));
}
// Prefer the most wounded reachable ally, then the closer ally and stable ID.
struct FSupportPriority {float Ratio=1.f;double DistanceSq=0.0;unsigned Id=0u;bool Valid=false;};
inline bool BetterSupport(const FSupportPriority& A,const FSupportPriority& B){
 const auto Eligible=[](const FSupportPriority& P){
  return P.Valid&&std::isfinite(P.Ratio)&&P.Ratio>0.f&&P.Ratio<=1.f
    &&std::isfinite(P.DistanceSq)&&P.DistanceSq>=0.0&&P.DistanceSq<550.0*550.0;
 };
 if(!Eligible(A))return false;
 if(!Eligible(B))return true;
 if(A.Ratio!=B.Ratio)return A.Ratio<B.Ratio;
 if(A.DistanceSq!=B.DistanceSq)return A.DistanceSq<B.DistanceSq;
 return A.Id<B.Id;
}
// Wards compete with heals for the same finite support cast budget.
inline constexpr float WardDuration=4.f, WardWindup=1.2f;
inline bool CanSupportWard(float Health,float MaxHealth,int Received,float Now,float PostureUntil){
 return Received==0&&std::isfinite(Health)&&std::isfinite(MaxHealth)&&MaxHealth>0.f
    &&Health>0.f&&Health<=MaxHealth&&Health/MaxHealth>0.55f&&Health/MaxHealth<=0.85f
    &&std::isfinite(Now)&&Now>=0.f&&std::isfinite(PostureUntil)&&Now>=PostureUntil
    &&std::isfinite(Now+WardDuration)&&Now+WardDuration>Now;
}
inline bool WardActive(float Now,float Until){
 return std::isfinite(Now)&&Now>=0.f&&std::isfinite(Until)
    &&Until>Now&&Until-Now<=WardDuration+0.001f;
}
inline bool CanDispelWard(int School,float Now,float Until,bool Eligible){
 return Eligible&&School==2&&WardActive(Now,Until);
}
inline float WardDamage(float Damage,float Now,float Until,bool Eligible){
 if(!Eligible||!std::isfinite(Damage)||Damage<=0.f||!WardActive(Now,Until))return Damage;
 // Absorb at most 25% and 40 HP, never negate a hit.
 return Damage-std::fmin(Damage*0.25f,40.f);
}
constexpr bool SupportSlot(int Member,int GroupSize,bool Elite){
 return !Elite&&Member==1&&GroupSize>=6;
}
constexpr unsigned int ApproachLaneIndex(unsigned int ActorId){return ActorId%8u;}
constexpr float ApproachLaneSign(unsigned int ActorId){return ApproachLaneIndex(ActorId)%2u==0u?-1.f:1.f;}
// Spread ordinary ranged enemies over opposite lateral lanes during recovery.
 // Archers seek firing lanes; casters stay closer to their allies.
 constexpr float RangedStrafeSign(unsigned ActorId,int AttackSequence){
  return ApproachLaneSign(ActorId)*(AttackSequence%2==0?1.f:-1.f);
 }
 inline float RangedStrafeSpeed(bool Caster,double Distance){
  if(!std::isfinite(Distance)||Distance<=0.0)return 0.f;
  const auto S=RangedSpacing(Caster);
  if(Distance<S.Retreat||Distance>S.Attack)return 0.f;
  // Reduce sideways pressure close to either range boundary.
  const double Edge=std::fmin(Distance-S.Retreat,S.Attack-Distance);
  return (Caster?32.f:60.f)*static_cast<float>(std::fmin(1.0,Edge/45.0));
 }
 static_assert(RangedStrafeSign(0,0)==-RangedStrafeSign(1,0));
 static_assert(RangedStrafeSign(0,0)==-RangedStrafeSign(0,1));
 constexpr float ApproachLaneDistance(unsigned int ActorId){return 70.f+25.f*static_cast<float>(ApproachLaneIndex(ActorId)/2u);}
constexpr bool ShouldYieldAttackSlot(int WindingAllies){return WindingAllies>0;}
constexpr float AttackSlotDelay(int WindingAllies,unsigned int ActorId){
 if(WindingAllies<=0)return 0.f;
 const int Count=WindingAllies>2?2:WindingAllies;
 return 0.25f+0.15f*static_cast<float>(Count)+0.035f*static_cast<float>(ActorId%4u);
}
constexpr float RoleAdjustedSlotDelay(float Delay,bool Leader){return Delay<=0.f?0.f:(Leader?Delay*0.8f:Delay);}
// Use the observed remaining attack warning to avoid constant retry polling.
// Keep short retries responsive and long warnings bounded, preserving turn taking.
inline float CoordinatedRetry(float Base,float WarningRemaining,bool Leader){
 if(!std::isfinite(Base)||Base<=0.f)return 0.f;
 const float RoleDelay=RoleAdjustedSlotDelay(Base,Leader);
 const float Remaining=std::isfinite(WarningRemaining)&&WarningRemaining>0.f
   ?std::fmin(0.80f,WarningRemaining+0.05f):0.f;
 return std::fmin(0.85f,std::fmax(RoleDelay,Remaining));
}
// Different active boss-minion encounters cannot reserve each other's slots.
// Ordinary unparented packs retain their existing local coordination.
constexpr bool SameParentGroup(bool SelfHasParent,bool OtherHasParent,bool SameParent){
 return (!SelfHasParent&&!OtherHasParent)||(SelfHasParent&&OtherHasParent&&SameParent);
}
inline float YieldRepositionStep(double Distance,double Range,float Delta,bool Eligible){
 if(!Eligible||!std::isfinite(Distance)||!std::isfinite(Range)||!std::isfinite(Delta)
     ||Range<=0.0||Distance<=Range*0.65||Distance>Range||Delta<=0.f)return 0.f;
 return std::fmin(18.f,180.f*Delta);
}
// Yielding flankers and cautious enemies use their existing side lanes.
inline float FormationYieldStep(double Distance,double Range,float Delta,bool Eligible,int Kind){
 const float Base=YieldRepositionStep(Distance,Range,Delta,Eligible);
 const auto P=Personality(Kind,true);
 return std::fmin(18.f,Base*P.Strafe);
}
static_assert(ApproachLaneIndex(8u)==0u&&ApproachLaneDistance(7u)==145.f,"Lane bounds");
static_assert(!ShouldYieldAttackSlot(0)&&ShouldYieldAttackSlot(1),"Pack turn taking");
static_assert(AttackSlotDelay(1,0u)>=0.4f&&AttackSlotDelay(2,3u)<=0.656f,"Bounded retry");
}
