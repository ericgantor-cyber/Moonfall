#pragma once
#include "MoonfallMenuScale.h"
#include <cmath>
#include "MoonfallAttributes.h"
// UE5-independent spell metadata and Canvas layout. No invented spell effects:
// all six entries correspond to existing TryCast schools and their exact costs.
namespace MoonfallSpellBook {
struct FSpell {
 const char* Name;
 const char* School;
 const char* Description;
 float ManaCost;
 float Cooldown;
 bool bHealing;
};
inline constexpr FSpell Spells[6] = {
 {"Ember Bolt", "Flame", "Fire strike; splashes one enemy and burns its primary target.", 16.f, 0.8f, false},
 {"Frost Shard", "Frost", "Frost strike; chills, freezes on repeat hits, and inflicts frostbite.", 13.f, 0.65f, false},
 {"Eclipse Lance", "Arcane", "Heavy arcane strike; dispels enemy protective wards.", 22.f, 1.2f, false},
 {"Mending Light", "Restoration", "Restores 24 health times spell power. No cast at full health.", 25.f, 2.f, true},
 {"Storm Spark", "Storm", "Storm strike; splashes up to two nearby enemies.", 18.f, 1.f, false},
 {"Thorn Dart", "Nature", "Nature strike; weakens and poisons ordinary foes.", 14.f, 0.9f, false}
};
inline constexpr int SpellCount = 6;
// Existing rune identities; deterministic weapon crafting never rolls a
// second time or writes new save fields.
inline constexpr int NextWeaponRune(int Trait){
 return Trait<0||Trait>3?-1:Trait==3?1:Trait+1;
}
inline constexpr int ReforgeSalvageCost(int Tier,int Rarity){
 return Tier<1||Tier>25||Rarity<2||Rarity>5?0:12+Tier*2+Rarity*8;
}
inline constexpr bool MagicalWeaponVisualMatches(int RegisteredStyle,int WornStyle,bool ValidWeapon){
 return ValidWeapon&&RegisteredStyle>=4&&RegisteredStyle<=7&&RegisteredStyle==WornStyle;
}
// Three six-school banks: left, right and dual. Only magical weapon styles
// use authored casting slots; a malformed cast never selects an asset.
inline constexpr int CastMontageSlot(int Style,int School,int Hand,bool Dual){
 return Style<4||Style>7||School<0||School>=SpellCount||Hand<0||Hand>1
     ||(Dual&&Hand!=0)?-1:School+SpellCount*(Dual?2:Hand);
}
// Four bounded specialization milestones, independent of the rank damage bonus.
inline constexpr int SpecializationTier(int Rank){
 return Rank<3||Rank>10?0:Rank>=10?4:Rank>=7?3:Rank>=5?2:1;
}
// Next unlock rather than next ordinary rank. Zero means no further milestone.
inline constexpr int NextSpecializationRank(int Rank){
 return Rank<0||Rank>=10?0:Rank<3?3:Rank<5?5:Rank<7?7:10;
}
inline constexpr float PeriodicMasteryScale(int School,int Rank){
 return School==0||School==5?1.f+0.05f*SpecializationTier(Rank):1.f;
}
inline constexpr float FrostMasterySlow(int Rank){
 return 0.20f+0.025f*SpecializationTier(Rank);
}
// Preserve rank slow and admit only the earned five-point echo increment.
inline constexpr float MaxEarnedChill=0.40f;
inline constexpr float EchoFrostSlow(int Rank,float ExtraSlow){
 return FrostMasterySlow(Rank)+(ExtraSlow==0.05f?0.05f:0.f);
}
inline constexpr float CombinedFrostSlow(int Rank,float Echo,float Secret){
 return EchoFrostSlow(Rank,Echo)+(Secret==0.025f||Secret==0.05f?Secret:0.f);
}
inline constexpr int ArcaneMasteryResistance(int School,int Rating,int Rank){
 return School==2&&Rating>0?(Rating>125*SpecializationTier(Rank)?Rating-125*SpecializationTier(Rank):0):Rating;
}
inline constexpr float StormMasterySplash(int School,int Rank){
 return School==4?1.f+0.05f*SpecializationTier(Rank):1.f;
}
// Focus weapons enhance critical school effects without a second crit roll.
struct FCriticalSchoolEffect {
 float PeriodicScale=1.f,SplashScale=1.f,RecoverySeconds=0.f;
 bool Freeze=false;
};
inline constexpr FCriticalSchoolEffect CriticalSchoolEffect(int School,bool Critical,int FocusRarity,bool Eligible){
 if(!Critical||!Eligible)return {};
 const int Focus=MoonfallAttributes::Clamp(FocusRarity,0,5);
 const float Bonus=0.10f+0.02f*Focus;
 return School==0||School==5?FCriticalSchoolEffect{1.f+Bonus,1.f,0.f,false}:
        School==1?FCriticalSchoolEffect{1.f,1.f,0.f,true}:
        School==2?FCriticalSchoolEffect{1.f,1.f,0.45f+0.04f*Focus,false}:
        School==4?FCriticalSchoolEffect{1.f,1.f+Bonus,0.f,false}:FCriticalSchoolEffect{};
}
// Magical identities derived from existing owned weapon affixes.
// No new item codes, weapon movesets, or save fields.
struct FWeaponAttunement {
 float Primary=1.f,Periodic=1.f,Splash=1.f,Healing=1.f;
};
inline constexpr FWeaponAttunement WeaponAttunement(int School,int Trait,int Tier,int Rarity,int FocusPieces){
 if(School<0||School>=SpellCount||Tier<=0||Tier>25||Rarity<0||Rarity>5)return {};
 const float Strength=0.005f*Rarity;
 const float Set=FocusPieces>=4?0.04f:FocusPieces>=2?0.02f:0.f;
 FWeaponAttunement A{};
 if(Trait==1&&(School==0||School==4))A.Primary+=Strength;
 if(Trait==2&&School==3)A.Healing+=Strength;
 if(Trait==3){
  if(School==0||School==1||School==5)A.Periodic+=Strength+Set;
  if(School==4)A.Splash+=Strength+Set;
  if(School==2)A.Primary+=Strength+Set;
  if(School==3)A.Healing+=Strength+Set;
 }
 return A;
}
// Legendary runes amplify only their existing affix channel. No extra
// hit, resource transaction, timer or random proc is introduced.
inline constexpr FWeaponAttunement LegendaryWeaponRune(int School,int Trait,int Tier,int Rarity){
 if(School<0||School>=SpellCount||Tier<1||Tier>25||Rarity!=5)return {};
 FWeaponAttunement A{};
 if(Trait==1&&(School==0||School==4))A.Primary+=0.03f;
 if(Trait==2&&School==3)A.Healing+=0.04f;
 if(Trait==3){
  if(School==0||School==1||School==5)A.Periodic+=0.02f;
  if(School==4)A.Splash+=0.02f;
  if(School==2)A.Primary+=0.02f;
  if(School==3)A.Healing+=0.02f;
 }
 return A;
}
inline constexpr FWeaponAttunement TotalWeaponAttunement(int School,int Trait,int Tier,int Rarity,int FocusPieces){
 const auto A=WeaponAttunement(School,Trait,Tier,Rarity,FocusPieces);
 const auto L=LegendaryWeaponRune(School,Trait,Tier,Rarity);
 return {A.Primary+L.Primary-1.f,A.Periodic+L.Periodic-1.f,
         A.Splash+L.Splash-1.f,A.Healing+L.Healing-1.f};
}
// Presentation reports the largest existing attunement channel, not an
// additional combat multiplier. No effect for an unenhanced school.
inline constexpr float AttunementVisualStrength(int School,int Trait,int Tier,int Rarity,int FocusPieces){
 const auto A=TotalWeaponAttunement(School,Trait,Tier,Rarity,FocusPieces);
 const float Direct=A.Primary>A.Periodic?A.Primary:A.Periodic;
 const float Other=A.Splash>A.Healing?A.Splash:A.Healing;
 return (Direct>Other?Direct:Other)-1.f;
}
// Authored magical movesets have a bounded casting identity. Legacy melee
// styles remain neutral, and no equipment item is inferred from its rarity.
struct FMagicalMoveset {float Primary=1.f,Periodic=1.f,Splash=1.f,Healing=1.f;};
inline constexpr FMagicalMoveset MagicalMoveset(int Style,int School){
 if(School<0||School>=SpellCount)return {};
 switch(Style){
  case 4:return {School!=3?1.03f:1.f,1.f,1.f,School==3?1.04f:1.f};
  case 5:return {School==2||School==4?1.04f:1.f,1.f,1.f,1.f};
  case 6:return {School==0||School==1?1.04f:1.f,1.f,1.f,1.f};
  case 7:return {1.f,School==0||School==1||School==5?1.04f:1.f,School==4?1.04f:1.f,School==3?1.05f:1.f};
  default:return {};
 }
}
inline constexpr float RestorationMasteryScale(int Rank){
 return 1.f+0.01f*SpecializationTier(Rank);
}


// Periodic effects are independent and nonstacking. Missed ticks never burst
// on the same update; expired effects do not catch up.
struct FPeriodicEffect {float Next=-1.f,Until=-1.f,Damage=0.f;int Remaining=0;};
struct FPeriodicState {FPeriodicEffect Burn,Poison,Frost;};
inline bool PeriodicActive(const FPeriodicEffect& E,float Now){
 return std::isfinite(Now)&&Now>=0.f&&std::isfinite(E.Next)
    &&std::isfinite(E.Until)&&E.Until>Now&&E.Until-Now<=4.001f
    &&E.Remaining>0&&E.Remaining<=3&&std::isfinite(E.Damage)&&E.Damage>0.f&&E.Damage<=8.f;
}
inline bool ApplyPeriodic(FPeriodicState& State,int School,float ActualDamage,float Now,bool Eligible){
 if(!Eligible||(School!=0&&School!=1&&School!=5)||!std::isfinite(ActualDamage)||ActualDamage<=0.f
    ||!std::isfinite(Now)||Now<0.f||!std::isfinite(Now+4.f)||Now+1.f<=Now)return false;
 auto& E=School==0?State.Burn:School==1?State.Frost:State.Poison;
 if(PeriodicActive(E,Now))return false;
 const float Damage=std::fmin(School==0?8.f:School==1?5.f:6.f,
    ActualDamage*(School==0?0.10f:School==1?0.06f:0.08f));
 if(!std::isfinite(Damage)||Damage<=0.f)return false;
 E={Now+1.f,Now+4.f,Damage,3};
 return true;
}
inline float ConsumePeriodic(FPeriodicEffect& E,float Now){
 if(!PeriodicActive(E,Now)){E={};return 0.f;}
 if(Now<E.Next)return 0.f;
 const float Damage=E.Damage;
 if(--E.Remaining==0)E={};else E.Next=Now+1.f;
 return Damage;
}
// Periodic effects may deliver a killing blow. Clamp only overkill.
// Simultaneous lethal ticks credit the largest contributor; deterministic
// ties prefer Flame, then Frost, then Nature. No extra hit or kill transaction.
inline int PeriodicVictorySchool(float Burn,float Frost,float Poison){
 if(!std::isfinite(Burn)||!std::isfinite(Frost)||!std::isfinite(Poison)
    ||Burn<0.f||Frost<0.f||Poison<0.f||!(Burn+Frost+Poison>0.f))return -1;
 return Burn>=Frost&&Burn>=Poison?0:Frost>=Poison?1:5;
}
inline float PeriodicDamage(float Health,float Damage){
 if(!std::isfinite(Health)||!std::isfinite(Damage)||Health<=0.f||Damage<=0.f)return 0.f;
 return std::fmin(Health,Damage);
}


// Two independent, nonstacking debuffs use authoritative game time.
// Reapplication refreshes the deadline; no tick damage or extra timers.
struct FDebuffs {
 float ChillUntil=-1.f,WeakenUntil=-1.f,FreezeUntil=-1.f,NextFreezeAt=0.f;
 float ChillSlow=0.20f;
 float BloodBindUntil=-1.f;
};
inline constexpr float FreezeDuration=0.85f,FreezeCooldown=6.f;
inline constexpr float DebuffDuration=3.f;
inline constexpr float BloodBindDuration=1.25f,BloodBindCooldown=10.f;
constexpr bool BloodBendingUnlocked(int ArcaneRank,int NatureRank,int BossVictories){
 return ArcaneRank>=7&&ArcaneRank<=10&&NatureRank>=7&&NatureRank<=10&&BossVictories>=3&&BossVictories<=30;
}
// Entkin and Shadowborn are excluded along with invalid race identities.
constexpr bool BloodBendingRace(int Race){
 return Race>=0&&Race<12&&Race!=8&&Race!=9;
}
inline bool BloodBound(const FDebuffs& State,float Now,bool Eligible){
 return Eligible&&std::isfinite(Now)&&Now>=0.f&&std::isfinite(State.BloodBindUntil)
    &&State.BloodBindUntil>Now&&State.BloodBindUntil-Now<=BloodBindDuration+0.001f;
}
inline bool TryBloodBind(FDebuffs& State,float Now,bool Eligible,bool Earned,float ActualDamage){
 if(!Eligible||!Earned||!std::isfinite(ActualDamage)||ActualDamage<=0.f
    ||!std::isfinite(Now)||Now<0.f||!std::isfinite(State.NextFreezeAt)||Now<State.NextFreezeAt
    ||!std::isfinite(Now+BloodBindCooldown)||Now+BloodBindDuration<=Now||Now+BloodBindCooldown<=Now
    ||BloodBound(State,Now,true)
    ||(std::isfinite(State.FreezeUntil)&&State.FreezeUntil>Now))return false;
 State.BloodBindUntil=Now+BloodBindDuration;
 // Share hard-control immunity with Frost to prevent alternating lock chains.
 State.NextFreezeAt=Now+BloodBindCooldown;
 return true;
}
inline bool DebuffActive(float Until,float Now){
 return std::isfinite(Now)&&Now>=0.f&&std::isfinite(Until)
   &&Until>Now&&Until-Now<=DebuffDuration+0.001f;
}
inline bool TryFreeze(FDebuffs& State,float Now,bool Eligible){
 if(!Eligible||!std::isfinite(Now)||Now<0.f||!std::isfinite(State.NextFreezeAt)
    ||Now<State.NextFreezeAt||BloodBound(State,Now,true)||!std::isfinite(Now+FreezeCooldown)
    ||Now+FreezeDuration<=Now||Now+FreezeCooldown<=Now)return false;
 State.FreezeUntil=Now+FreezeDuration;
 State.NextFreezeAt=Now+FreezeCooldown;
 return true;
}
inline void CommitDebuff(FDebuffs& State,int School,float Now,bool Eligible){
 if(!Eligible||!std::isfinite(Now)||Now<0.f)return;
 const float Until=Now+DebuffDuration;
 if(!std::isfinite(Until)||Until<=Now)return;
 if(School==1){
  // A second confirmed frost hit during chill freezes the target once.
  // The independent cooldown prevents rapid cast chains from locking AI.
  if(DebuffActive(State.ChillUntil,Now))TryFreeze(State,Now,true);
  State.ChillUntil=Until;
 }
 if(School==5)State.WeakenUntil=Until;
}
// A critical frost hit can trigger the same freeze immunity as a repeat hit.
inline bool CommitCriticalFreeze(FDebuffs& State,float Now,const FCriticalSchoolEffect& E,bool Eligible){
 return E.Freeze&&TryFreeze(State,Now,Eligible);
}
inline bool Frozen(const FDebuffs& State,float Now,bool Eligible){
 return Eligible&&std::isfinite(Now)&&Now>=0.f&&std::isfinite(State.FreezeUntil)
   &&State.FreezeUntil>Now&&State.FreezeUntil-Now<=FreezeDuration+0.001f;
}
inline float ChillScale(const FDebuffs& State,float Now,bool Eligible){
 return Eligible&&DebuffActive(State.ChillUntil,Now)
    ?1.f-(std::isfinite(State.ChillSlow)&&State.ChillSlow>=0.20f&&State.ChillSlow<=MaxEarnedChill+0.000001f?State.ChillSlow:0.20f):1.f;
}
inline float WeakenScale(const FDebuffs& State,float Now,bool Eligible){
 return Eligible&&DebuffActive(State.WeakenUntil,Now)?0.90f:1.f;
}


// Fixed-size read-only status projection shared by native HUD and tests.
enum class StatusId { Freeze, Chill, Burn, Poison, Frostbite, Weakness, Ward, BloodBind };
struct FStatusEntry {StatusId Id;float Seconds,Duration;};
struct FStatusSnapshot {
 FStatusEntry Entries[7]{};
 int Count=0;
 void Add(StatusId Id,float Until,float Now,float Duration){
  if(Count>=7||!std::isfinite(Now)||Now<0.f||!std::isfinite(Until)
      ||Until<=Now||Until-Now>Duration+0.001f)return;
  Entries[Count++]={Id,Until-Now,Duration};
 }
};
inline FStatusSnapshot StatusSnapshot(const FDebuffs& D,const FPeriodicState& P,
 float Now,bool Eligible,bool Ward,float WardUntil){
 FStatusSnapshot S{};
 if(!Eligible)return S;
 if(BloodBound(D,Now,true))S.Add(StatusId::BloodBind,D.BloodBindUntil,Now,BloodBindDuration);
 else if(Frozen(D,Now,true))S.Add(StatusId::Freeze,D.FreezeUntil,Now,FreezeDuration);
 if(DebuffActive(D.ChillUntil,Now))S.Add(StatusId::Chill,D.ChillUntil,Now,DebuffDuration);
 if(PeriodicActive(P.Burn,Now))S.Add(StatusId::Burn,P.Burn.Until,Now,4.f);
 if(PeriodicActive(P.Poison,Now))S.Add(StatusId::Poison,P.Poison.Until,Now,4.f);
 if(PeriodicActive(P.Frost,Now))S.Add(StatusId::Frostbite,P.Frost.Until,Now,4.f);
 if(DebuffActive(D.WeakenUntil,Now))S.Add(StatusId::Weakness,D.WeakenUntil,Now,DebuffDuration);
 if(Ward)S.Add(StatusId::Ward,WardUntil,Now,4.f);
 return S;
}
// A single per-enemy elemental mark. Time is authoritative world game time.
// Same-school hits refresh; a different school replaces or consumes a mark.
// Healing, invalid clocks, and invalid schools cannot create a reaction.
struct FElementMark {int School=-1; float Until=-1.f;};
inline constexpr bool IsReactionSchool(int School) {
 return School>=0&&School<SpellCount&&School!=3;
}
// IDs 1–6 are persisted Sage research identities; new combat-only reactions append.
enum class ReactionId {None,ThermalShock,ConductiveFrost,Firestorm,Wildfire,ArcaneConduit,WildGrowth,ArcaneFlare,CrystalRupture,WinterThorns,TempestBloom};
inline constexpr ReactionId ReactionPair(int A,int B){
 if(!IsReactionSchool(A)||!IsReactionSchool(B)||A==B)return ReactionId::None;
 const int Lo=A<B?A:B,Hi=A<B?B:A;
 return Lo==0&&Hi==1?ReactionId::ThermalShock:
        Lo==1&&Hi==4?ReactionId::ConductiveFrost:
        Lo==0&&Hi==4?ReactionId::Firestorm:
        Lo==0&&Hi==5?ReactionId::Wildfire:
        Lo==2&&Hi==4?ReactionId::ArcaneConduit:
        Lo==2&&Hi==5?ReactionId::WildGrowth:
        Lo==0&&Hi==2?ReactionId::ArcaneFlare:
        Lo==1&&Hi==2?ReactionId::CrystalRupture:
        Lo==1&&Hi==5?ReactionId::WinterThorns:
        Lo==4&&Hi==5?ReactionId::TempestBloom:ReactionId::None;
}
inline constexpr const char* ReactionName(ReactionId Id){
 switch(Id){
  case ReactionId::ThermalShock:return "THERMAL SHOCK";
  case ReactionId::ConductiveFrost:return "CONDUCTIVE FROST";
  case ReactionId::Firestorm:return "FIRESTORM";
  case ReactionId::Wildfire:return "WILDFIRE";
  case ReactionId::ArcaneConduit:return "ARCANE CONDUIT";
  case ReactionId::WildGrowth:return "WILD GROWTH";
  case ReactionId::ArcaneFlare:return "ARCANE FLARE";
  case ReactionId::CrystalRupture:return "CRYSTAL RUPTURE";
  case ReactionId::WinterThorns:return "WINTER THORNS";
  case ReactionId::TempestBloom:return "TEMPEST BLOOM";
  default:return "";
 }
}
// A reaction may strengthen an existing periodic effect but never refresh
// its tick count/deadline. Base caps still apply.
inline bool ReinforcePeriodic(FPeriodicState& P,int School,float Damage,float Now){
 // Invalid hits cannot strengthen a pre-existing effect through the fallback.
 if((School!=0&&School!=1&&School!=5)||!std::isfinite(Damage)||Damage<=0.f
    ||!std::isfinite(Now)||Now<0.f)return false;
 const bool Applied=ApplyPeriodic(P,School,Damage,Now,true);
 if(Applied)return true;
 auto& E=School==0?P.Burn:School==1?P.Frost:P.Poison;
 if(!PeriodicActive(E,Now))return false;
 const float Cap=School==0?8.f:School==1?5.f:6.f;
 const float Before=E.Damage;
 E.Damage=std::fmin(Cap,Before*1.20f);
 return E.Damage>Before;
}
struct FReactionEffect {bool PeriodicChanged=false;float RecoverySeconds=0.f;};
inline FReactionEffect ApplyReactionEffect(ReactionId Id,FDebuffs& D,FPeriodicState& P,
 float Damage,float Now,bool Eligible){
 FReactionEffect Out{};
 if(!Eligible||!std::isfinite(Damage)||Damage<=0.f||!std::isfinite(Now)||Now<0.f
    ||!std::isfinite(Now+3.f)||Now+3.f<=Now)return Out;
 switch(Id){
  case ReactionId::ThermalShock:
   D.ChillUntil=Now+DebuffDuration;
   Out.PeriodicChanged=ReinforcePeriodic(P,1,Damage,Now);break;
  case ReactionId::ConductiveFrost:
   D.ChillUntil=Now+DebuffDuration;
   TryFreeze(D,Now,true);break;
  case ReactionId::Firestorm:
   Out.PeriodicChanged=ReinforcePeriodic(P,0,Damage,Now);break;
  case ReactionId::Wildfire:{
   const bool B=ReinforcePeriodic(P,0,Damage,Now);
   const bool N=ReinforcePeriodic(P,5,Damage,Now);
   Out.PeriodicChanged=B||N;break;
  }
  case ReactionId::ArcaneConduit:Out.RecoverySeconds=0.65f;break;
  case ReactionId::WildGrowth:
   D.WeakenUntil=Now+DebuffDuration;
   Out.PeriodicChanged=ReinforcePeriodic(P,5,Damage,Now);break;
  case ReactionId::ArcaneFlare:
   Out.PeriodicChanged=ReinforcePeriodic(P,0,Damage,Now);
   Out.RecoverySeconds=0.35f;break;
  case ReactionId::CrystalRupture:
   D.ChillUntil=Now+DebuffDuration;
   Out.RecoverySeconds=0.45f;break;
  case ReactionId::WinterThorns:
   D.ChillUntil=Now+DebuffDuration;
   D.WeakenUntil=Now+DebuffDuration;
   Out.PeriodicChanged=ReinforcePeriodic(P,1,Damage,Now);break;
  case ReactionId::TempestBloom:
   D.WeakenUntil=Now+DebuffDuration;
   Out.PeriodicChanged=ReinforcePeriodic(P,5,Damage,Now);
   Out.RecoverySeconds=0.25f;break;
  default:break;
 }
 return Out;
}
inline bool MarkActive(FElementMark Mark,float Now) {
 return IsReactionSchool(Mark.School)&&std::isfinite(Now)&&Now>=0.f
   &&std::isfinite(Mark.Until)&&Mark.Until>Now&&Mark.Until-Now<=3.001f;
}
inline float ReactionMultiplier(FElementMark Mark,int School,float Now,bool Boss) {
 if(!MarkActive(Mark,Now)||!IsReactionSchool(School)||School==Mark.School)return 1.f;
 const auto Pair=ReactionPair(Mark.School,School);
 return Pair!=ReactionId::None?(Boss?1.05f:1.10f):1.f;
}
inline void CommitElementMark(FElementMark& Mark,int School,float Now,bool Boss) {
 if(!IsReactionSchool(School)||!std::isfinite(Now)||Now<0.f)return;
 if(ReactionMultiplier(Mark,School,Now,Boss)>1.f){Mark={};return;}
 const float Until=Now+3.f;
 Mark=std::isfinite(Until)&&Until>Now?FElementMark{School,Until}:FElementMark{};
}


// Regional dungeon affinities follow the actual dungeon style index.
// Ordinary foes have half the boss profile; elites have three quarters.
// Restoration, invalid zones and invalid schools are always neutral.
struct FRegionalAffinity {int Flame,Frost,Arcane,Storm,Nature;};
inline constexpr FRegionalAffinity RegionalAffinities[6]={
 {2000,-1500,0,0,0},       // Ashen
 {-1500,0,0,0,2000},       // Verdant
 {-1500,2000,0,0,0},       // Glacial
 {0,0,-1500,2000,0},       // Storm
 {1000,0,0,-1500,2000},    // Foundry
 {0,0,2000,0,-1500}        // Eclipse
};
inline constexpr int RegionalResistance(int Zone,int School,bool Elite,bool Boss){
 if(Zone<0||Zone>=6||School<0||School>=SpellCount||School==3)return 0;
 const auto A=RegionalAffinities[Zone];
 const int Base=School==0?A.Flame:School==1?A.Frost:School==2?A.Arcane:School==4?A.Storm:A.Nature;
 return Base*(Boss?4:Elite?3:2)/4;
}

// Authored enemy affinity in basis points. Positive values resist; negative
// values expose a weakness. No immunity, no amplification beyond 20%.
inline constexpr float ResistanceMultiplier(int School,int Rating) {
 if(School<0||School>=SpellCount||School==3)return 1.f;
 return 1.f-MoonfallAttributes::Clamp(Rating,-2000,3000)*0.0001f;
}


// Only Flame and Storm splash. Keep mana, cooldown and primary hit unchanged.
// The cap counts secondary enemies, not the directly targeted enemy.
// Area effects cannot jump between independently owned dungeon chambers.
constexpr bool SameSplashEncounter(bool PrimaryDungeon,bool ExtraDungeon,bool SameOwner,int PrimaryChamber,int ExtraChamber){
 return (!PrimaryDungeon&&!ExtraDungeon)||(PrimaryDungeon&&ExtraDungeon&&SameOwner
     &&PrimaryChamber>=0&&PrimaryChamber<14&&PrimaryChamber==ExtraChamber);
}
struct FSplash {int Cap;float Radius;float First;float Second;};
inline constexpr FSplash Splash(int School) {
 return School==0?FSplash{1,180.f,0.30f,0.f}:
        School==4?FSplash{2,250.f,0.40f,0.20f}:FSplash{0,0.f,0.f,0.f};
}
inline constexpr float SplashScale(int School,int Index) {
 const auto P=Splash(School);
 return Index<0||Index>=P.Cap?0.f:Index==0?P.First:P.Second;
}

static_assert(sizeof(Spells) / sizeof(Spells[0]) == SpellCount, "Spell book schools must match TryCast");
inline constexpr bool IsValid(int index) { return index >= 0 && index < SpellCount; }
// Shared cooldown calculation for live casts and spellbook previews.
// Negative last-cast sentinels are allowed; future timestamps are not.
inline bool TryCooldownRemaining(float base, float now, float lastCast, float haste, float& remaining) {
 remaining=0.f;
 if (!std::isfinite(base) || base<=0.f || !std::isfinite(now) || now<0.f
     || !std::isfinite(lastCast) || lastCast>now || !std::isfinite(haste)
     || haste<0.f || haste>MoonfallAttributes::MaxCombatHaste) return false;
 const float elapsed=now-lastCast;
 if (!std::isfinite(elapsed)) return false;
 const float wait=base/(1.f+haste)-elapsed;
 if (!std::isfinite(wait)) return false;
 remaining=wait>0.f ? wait : 0.f;
 return true;
}
// This is a read-only cast preflight, not a promise that a hostile target exists.
// TryCast remains the only authority on target LOS, damage, and resource spend.
enum class EReadiness { Ready, Cooldown, LowMana, FullHealth, Invalid };
struct FCastState {
 EReadiness State;
 float CooldownRemaining;
 float ManaShortfall;
};
inline FCastState Evaluate(int index, float mana, float maxMana,
 float health, float maxHealth, float power, float now, float lastCast, float haste)
{
 if (!IsValid(index) || !std::isfinite(mana) || !std::isfinite(maxMana)
  || !std::isfinite(health) || !std::isfinite(maxHealth) || !std::isfinite(power)
  || !std::isfinite(now) || !std::isfinite(lastCast) || !std::isfinite(haste)
  || mana < 0.f || maxMana <= 0.f || health <= 0.f || maxHealth <= 0.f
  || health > maxHealth || power <= 0.f)
  return {EReadiness::Invalid,0.f,0.f};
 float wait=0.f;
 if (!TryCooldownRemaining(Spells[index].Cooldown,now,lastCast,haste,wait))
  return {EReadiness::Invalid,0.f,0.f};
 const float shortfall = mana < Spells[index].ManaCost
    ? Spells[index].ManaCost - mana : 0.f;
 if (Spells[index].bHealing && health >= maxHealth)
  return {EReadiness::FullHealth,wait,shortfall};
 if (shortfall > 0.f) return {EReadiness::LowMana,wait,shortfall};
 if (wait > 0.f) return {EReadiness::Cooldown,wait,0.f};
 return {EReadiness::Ready,0.f,0.f};
}
inline float Min(float a, float b) { return a < b ? a : b; }
inline float Max(float a, float b) { return a > b ? a : b; }
inline float Clamp(float a, float lo, float hi) { return Min(hi, Max(lo, a)); }
// Measured text remains in logical pixels; the HUD applies viewport scaling once.
inline float FitLabelScale(float Preferred,float MeasuredW,float MeasuredH,float AvailableW,float AvailableH){
 if(!std::isfinite(Preferred)||!std::isfinite(MeasuredW)||!std::isfinite(MeasuredH)
    ||!std::isfinite(AvailableW)||!std::isfinite(AvailableH)
    ||Preferred<=0.f||MeasuredW<=0.f||MeasuredH<=0.f||AvailableW<=0.f||AvailableH<=0.f)return 0.f;
 return Preferred*Min(1.f,Min(AvailableW/MeasuredW,AvailableH/MeasuredH));
}
struct FLayout {
 float Left, Top, Width, Height;
 float TabX, TabY, TabWidth, TabHeight;
 float RowX, RowY, RowWidth, RowGap, RowHeight;
 float EquipLeftX, EquipRightX, EquipY, EquipWidth, EquipHeight;
 float DetailsY;
 float CloseX, CloseY, CloseSize;
 float Scale=1.f;
};
// Both the grimoire and the closed tab use the shared resolution policy.
// Fit both viewport axes so ultrawide and windowed displays cannot clip the book.
inline float GrimoireScale(float Width,float Height,bool /*Open*/){
 return MoonfallMenuScale::Resolve(Width,Height);
}
inline FLayout Layout(float screenWidth, float screenHeight, bool bBookOpen = false) {
 const float Scale=GrimoireScale(screenWidth,screenHeight,bBookOpen);
 screenWidth/=Scale;screenHeight/=Scale;
 // Inventory remains right-docked. Opening the grimoire creates a wider
 // centered reading surface without altering any keyboard movement bindings.
 const float w = bBookOpen
  ? Min(1080.f,Max(280.f,screenWidth-24.f))
  : Min(720.f,Max(280.f,Min(screenWidth-24.f,screenWidth*0.48f)));
 const float h = Min(860.f,Max(280.f,screenHeight-24.f));
 const float l = bBookOpen ? (screenWidth-w)*0.5f : screenWidth-w-12.f;
 const float t = (screenHeight-h)*0.5f;
 // Reserve space for hand readiness before expanding decorative row height.
 // Wide grimoire: reserve the complete mastery and Sage archive at normal
 // desktop heights before expanding the six spell rows. Compact screens
 // keep their established readiness-first layout and all input targets.
 const bool bArchiveRoom=bBookOpen&&w>=650.f&&h>=600.f;
 const float gap = bBookOpen ? Clamp((h-(bArchiveRoom?401.f:280.f))/6.f,15.f,67.f)
  : Clamp((h-198.f)/6.f,15.f,48.f);
 const float equipW = Min(195.f,(w-48.f)*0.5f);
 const float rowY = t+123.f;
 return {l,t,w,h,
  l+18.f,t+80.f,140.f,28.f,
  l+18.f,rowY,w-36.f,gap,Max(12.f,gap-3.f),
  l+18.f,l+w-18.f-equipW,t+h-47.f,equipW,30.f,
  rowY+6.f*gap+9.f,l+w-42.f,t+14.f,28.f,Scale};
}
// Full details use two lines of description and two lines of hand status.
inline bool HasFullDetails(const FLayout& g) { return g.DetailsY+90.f <= g.EquipY; }
// Compact windows prioritize both hand statuses over description text.
inline bool HasCompactReadiness(const FLayout& g) { return g.DetailsY+36.f <= g.EquipY; }
// Extra read-only information must never cover hand readiness or equip buttons.
inline bool HasMasteryDetails(const FLayout& g){return g.Width>=650.f&&g.DetailsY+148.f<=g.EquipY;}
inline bool HasSageDetails(const FLayout& g){return HasMasteryDetails(g)&&g.DetailsY+184.f<=g.EquipY;}
inline bool HasSageDiscoveryDetails(const FLayout& g){return HasSageDetails(g)&&g.DetailsY+204.f<=g.EquipY;}
inline bool HasSageEncounterDetails(const FLayout& g){return HasSageDetails(g)&&g.DetailsY+222.f<=g.EquipY+0.001f;}
inline float ReadinessY(const FLayout& g) {
 return g.DetailsY+(HasFullDetails(g) ? 49.f : 0.f);
}
inline float ReadinessLineGap(const FLayout& g) { return HasFullDetails(g) ? 23.f : 17.f; }
// Hit actions: 0..5 choose spell, 6 equip left, 7 equip right, 8 tab,
// 9 closes the open book; -1 outside. The same geometry drives mouse hit testing and HUD rendering.
inline constexpr int EquipLeft = 6;
inline constexpr int EquipRight = 7;
inline constexpr int Tab = 8;
inline constexpr int Close = 9;
inline constexpr int None = -1;
// Separate book entries preserve all six canonical school IDs and costs.
inline constexpr int SageEntryCount=12,SagePage=10,SageRowActionBase=20;
constexpr bool IsSageEntry(int Entry){return Entry>=6&&Entry<SageEntryCount;}
constexpr int SageTechniqueId(int Entry){return IsSageEntry(Entry)?Entry-5:0;}
constexpr bool LearnedSage(int Id,unsigned Mask){return Id>=1&&Id<=6&&(Mask&(1u<<(Id-1)))!=0;}
constexpr int LearnedSageCount(unsigned Mask){
 int N=0;for(int Id=1;Id<=6;++Id)if(LearnedSage(Id,Mask))++N;return N;
}
constexpr int LearnedSageAt(int Row,unsigned Mask){
 if(Row<0)return 0;
 for(int Id=1;Id<=6;++Id)if(LearnedSage(Id,Mask)&&Row--==0)return Id;
 return 0;
}
constexpr int NormalizeLearnedEntry(int Entry,unsigned Mask){
 if(Entry>=0&&Entry<SpellCount)return Entry;
 if(LearnedSage(SageTechniqueId(Entry),Mask))return Entry;
 const int First=LearnedSageAt(0,Mask);
 return First>0?First+5:0;
}
constexpr int StepLearnedEntry(int Entry,int Direction,unsigned Mask){
 Entry=NormalizeLearnedEntry(Entry,Mask);
 if(Direction!=1&&Direction!=-1)return Entry;
 for(int Next=Entry+Direction;Next>=0&&Next<SageEntryCount;Next+=Direction)
  if(Next<SpellCount||LearnedSage(SageTechniqueId(Next),Mask))return Next;
 return Entry;
}
static_assert(LearnedSageAt(0,32u)==6&&StepLearnedEntry(5,1,32u)==11);
static_assert(NormalizeLearnedEntry(6,0u)==0&&StepLearnedEntry(5,1,0u)==5);
constexpr int TechniqueSchool(int Id){
 switch(Id){case 1:return 1;case 2:return 4;case 3:return 0;case 4:return 5;case 5:return 2;case 6:return 5;default:return -1;}
}
constexpr int TechniquePartner(int Id){
 const int School=TechniqueSchool(Id);
 if(School<0)return -1;
 for(int Other=0;Other<SpellCount;++Other)if(static_cast<int>(ReactionPair(School,Other))==Id)return Other;
 return -1;
}
constexpr const char* TechniqueName(int Id){
 switch(Id){case 1:return "Glacial Rupture";case 2:return "Thunder Seal";case 3:return "Ashen Seal";case 4:return "Cinder Winter";case 5:return "Nullbind";case 6:return "Verdant Frost";default:return "";}
}
constexpr const char* TechniqueDescription(int Id){
 switch(Id){case 1:return "Freeze";case 2:case 3:return "Weakness";case 4:case 6:return "Chill";case 5:return "Chill and weakness";default:return "";}
}
constexpr bool TechniqueUnlocked(int Id,int SchoolRank,int PartnerRank,int Bosses,unsigned Discoveries){
 if(Id<1||Id>6||SchoolRank<0||SchoolRank>10||PartnerRank<0||PartnerRank>10||Bosses<0||Bosses>30||(Discoveries&~4095u)!=0u)return false;
 const bool Advanced=Id==2||Id==4||Id==5;
 return (Discoveries&(1u<<(Id+5)))!=0u&&SchoolRank>=(Advanced?9:8)&&PartnerRank>=(Advanced?9:8)&&Bosses>=(Advanced?15:10);
}
// Unavailable, mismatched or invalid saved variants fall back to ordinary spells.
constexpr int RestorableSageTechnique(int Id,int School,int Rank,int PartnerRank,int Bosses,unsigned Discoveries){
 return Id>=1&&Id<=6&&TechniqueSchool(Id)==School&&TechniqueUnlocked(Id,Rank,PartnerRank,Bosses,Discoveries)?Id:0;
}
constexpr int ActiveTechnique(int Id,int School,int Reaction,bool Earned,bool Dual,int OtherHand){
 return Earned&&Id>=1&&Id<=6&&TechniqueSchool(Id)==School&&Reaction==Id&&(!Dual||OtherHand==Id)?Id:0;
}
inline bool ApplySageTechnique(int Id,FDebuffs& D,float Now,bool Eligible){
 if(!Eligible||Id<1||Id>6||!std::isfinite(Now)||Now<0.f||!std::isfinite(Now+DebuffDuration)||Now+DebuffDuration<=Now)return false;
 if(Id==1)return TryFreeze(D,Now,true);
 if(Id==2||Id==3||Id==5)D.WeakenUntil=Now+DebuffDuration;
 if(Id==4||Id==5||Id==6){
  if(!DebuffActive(D.ChillUntil,Now))D.ChillSlow=0.20f;
  D.ChillUntil=Now+DebuffDuration;
 }
 return true;
}
inline float SageTabX(const FLayout& G){return G.TabX+G.TabWidth+8.f;}
inline float SageTabWidth(const FLayout& G){return Min(140.f,G.Left+G.Width-18.f-SageTabX(G));}

inline bool Inside(float x, float y, float left, float top, float width, float height) {
 return x >= left && x < left+width && y >= top && y < top+height;
}
inline int Hit(const FLayout& g, float x, float y, bool bBookOpen,bool bSagePage=false) {
 if(!std::isfinite(g.Scale)||g.Scale<1.f||g.Scale>2.f)return None;
 x/=g.Scale;y/=g.Scale;
 if (Inside(x,y,g.TabX,g.TabY,g.TabWidth,g.TabHeight)) return Tab;
 if (!bBookOpen) return None;
 if(SageTabWidth(g)>=70.f&&Inside(x,y,SageTabX(g),g.TabY,SageTabWidth(g),g.TabHeight))return SagePage;
 if (Inside(x,y,g.CloseX,g.CloseY,g.CloseSize,g.CloseSize)) return Close;
 for (int i=0;i<SpellCount;++i)
  if (Inside(x,y,g.RowX,g.RowY+i*g.RowGap,g.RowWidth,g.RowHeight)) return bSagePage?SageRowActionBase+i:i;
 if (Inside(x,y,g.EquipLeftX,g.EquipY,g.EquipWidth,g.EquipHeight)) return EquipLeft;
 if (Inside(x,y,g.EquipRightX,g.EquipY,g.EquipWidth,g.EquipHeight)) return EquipRight;
 return None;
}
}
