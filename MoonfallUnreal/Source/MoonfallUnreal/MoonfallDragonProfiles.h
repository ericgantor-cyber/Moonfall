#pragma once
// Additive dragon encounter rules. Stable IDs do not replace legacy elemental dragons.
// No actor spawning, asset generation, or persistent save mutation occurs here.
#include <cmath>
#include "MoonfallBossPhasePolicy.h"

namespace MoonfallDragons {
enum class EShape { Cone, Ring, Line };
enum class EDragon { Blood, Celestial, Abyssal, Bone, Eclipse, Infernal, Moon, Time, Count };
struct FMove {
 const char* Id;
 EShape Shape;
 float DamageScale, Windup, Reach;
};
struct FProfile {
 const char* Id; const char* Name; const char* Lair; const char* Region;
 const char* Quest; const char* Relic; const char* Material;
 const char* Ascension; const char* FinalForm;
 int SuggestedLevel;
 FMove Breath, Flight, Signature;
};
inline constexpr FProfile Profiles[] = {
 {"dragon_blood","Blood Dragon","Crimson Ossuary","north_04","The Red Covenant","Crimson Fang","blood_dragon_scale","Bloodwing","Crimson Sovereign",36,
 {"blood_breath",EShape::Cone,1.1f,1.4f,600.f},{"blood_dive",EShape::Line,1.3f,1.5f,750.f},{"blood_tide",EShape::Ring,1.55f,2.0f,500.f}},
 {"dragon_celestial","Celestial Dragon","Crown of Clouds","north_06","The Broken Firmament","Starforged Halo","celestial_scale","Starwing","Astral Sovereign",40,
 {"solar_breath",EShape::Cone,1.1f,1.5f,650.f},{"starfall_dive",EShape::Line,1.35f,1.6f,800.f},{"celestial_storm",EShape::Ring,1.6f,2.1f,550.f}},
 {"dragon_abyssal","Abyssal Dragon","Gravity Chasm","north_07","Beyond the Hollow","Voidheart","abyssal_scale","Riftwing","Living Singularity",43,
 {"void_breath",EShape::Cone,1.15f,1.5f,650.f},{"gravity_dive",EShape::Line,1.35f,1.7f,750.f},{"collapse",EShape::Ring,1.65f,2.2f,560.f}},
 {"dragon_bone","Bone Dragon","The Unquiet Grave","north_04","Bones of the Forgotten","Ossuary Crown","bone_dragon_shard","Gravewing","Deathless Wyrm",36,
 {"bone_shards",EShape::Cone,1.05f,1.35f,550.f},{"skeletal_dive",EShape::Line,1.25f,1.5f,700.f},{"ossuary_eruption",EShape::Ring,1.5f,1.9f,480.f}},
 {"dragon_eclipse","Eclipse Dragon","The Shadow Meridian","north_09","When the Sun Dies","Eclipse Sigil","eclipse_scale","Twilight Wing","Black Sun",48,
 {"twilight_breath",EShape::Cone,1.15f,1.5f,650.f},{"shadow_dive",EShape::Line,1.35f,1.6f,780.f},{"eclipse_nova",EShape::Ring,1.65f,2.1f,570.f}},
 {"dragon_infernal","Infernal Dragon","Dom's Hellforge","dom_kingdom","The Hell King's Wyrm","Hellforged Heart","infernal_scale","Hellwing","Cinder Sovereign",32,
 {"hellfire_breath",EShape::Cone,1.1f,1.4f,620.f},{"magma_dive",EShape::Line,1.3f,1.55f,750.f},{"volcanic_nova",EShape::Ring,1.6f,2.0f,530.f}},
 {"dragon_moon","Ancient Moon Dragon","The Silver Crater","north_08","Echoes of the First Moon","Lunar Diadem","ancient_moon_scale","Moonwing","Eternal Moon",42,
 {"lunar_breath",EShape::Cone,1.1f,1.5f,630.f},{"spectral_dive",EShape::Line,1.3f,1.6f,770.f},{"moonfall_pulse",EShape::Ring,1.55f,2.05f,540.f}},
 {"dragon_time","Time Dragon","The Shattered Hour","north_07","The Last Second","Hourglass Core","temporal_scale","Chronowing","Endless Hour",43,
 {"temporal_breath",EShape::Cone,1.1f,1.6f,620.f},{"delayed_dive",EShape::Line,1.35f,1.8f,800.f},{"fractured_hour",EShape::Ring,1.6f,2.3f,550.f}}
};
inline constexpr int Count = static_cast<int>(EDragon::Count);
constexpr const FProfile* Profile(int Id) { return Id>=0 && Id<Count ? &Profiles[Id] : nullptr; }
constexpr bool Equal(const char* A,const char* B) {
 while (*A && *A==*B) { ++A; ++B; } return *A==*B;
}
constexpr int Find(const char* Id) {
 if (!Id) return -1;
 for(int I=0;I<Count;++I) if(Equal(Profiles[I].Id,Id)) return I;
 return -1;
}
inline int ResolvePhase(int Current,float HP,float MaxHP) {
 return MoonfallBossPhase::Resolve(Current,HP,MaxHP);
}
// Every phase keeps readable breath attacks; phase two introduces diving,
// phase three introduces the signature. Sequence advances only after commit.
constexpr const FMove* SelectMove(int Id,int Phase,unsigned Sequence) {
 const auto* P=Profile(Id);
 if(!P || Phase<1 || Phase>3) return nullptr;
 const unsigned Slot=Sequence%static_cast<unsigned>(Phase);
 return Slot==0 ? &P->Breath : Slot==1 ? &P->Flight : &P->Signature;
}
enum class EQuestStage { Discover, Investigate, EnterLair, Defeat, Return, Complete };
constexpr EQuestStage Advance(EQuestStage Current,EQuestStage Completed) {
 if(Current!=Completed) return Current;
 switch(Current) {
 case EQuestStage::Discover:return EQuestStage::Investigate;
 case EQuestStage::Investigate:return EQuestStage::EnterLair;
 case EQuestStage::EnterLair:return EQuestStage::Defeat;
 case EQuestStage::Defeat:return EQuestStage::Return;
 case EQuestStage::Return:return EQuestStage::Complete;
 default:return Current;
 }
}
// Caller must persist the reward receipt atomically with granting loot.
constexpr bool CanGrantQuestReward(EQuestStage Stage,bool AlreadyGranted) {
 return Stage==EQuestStage::Complete && !AlreadyGranted;
}
constexpr bool ValidMove(const FMove& M) {
 return M.Id && *M.Id && M.DamageScale>0.f && M.DamageScale<=2.f
 && M.Windup>=1.3f && M.Windup<=2.5f && M.Reach>0.f && M.Reach<=900.f;
}
constexpr bool ValidCatalog() {
 for(int I=0;I<Count;++I) {
  const auto& P=Profiles[I];
  if(!ValidMove(P.Breath)||!ValidMove(P.Flight)||!ValidMove(P.Signature)
    ||P.SuggestedLevel<=0 || !*P.Quest || !*P.Relic || !*P.Material) return false;
  for(int J=0;J<I;++J) if(Equal(P.Id,Profiles[J].Id)||Equal(P.Relic,Profiles[J].Relic))return false;
 }
 return true;
}
static_assert(sizeof(Profiles)/sizeof(Profiles[0])==Count,"Missing dragon profile");
static_assert(Count==8 && ValidCatalog(),"Eight distinct valid expansion profiles");
static_assert(Find("dragon_infernal")==5 && Find("legacy_fire")==-1,"Stable additive identities");
static_assert(Profile(-1)==nullptr && Profile(Count)==nullptr,"Invalid IDs fail closed");
static_assert(SelectMove(0,1,2)->Shape==EShape::Cone,"Phase one breath only");
static_assert(SelectMove(0,2,1)->Shape==EShape::Line,"Phase two dive");
static_assert(SelectMove(0,3,2)->Shape==EShape::Ring,"Phase three signature");
static_assert(Advance(EQuestStage::Discover,EQuestStage::Defeat)==EQuestStage::Discover,"No quest skipping");
static_assert(!CanGrantQuestReward(EQuestStage::Complete,true),"No duplicate quest reward");
}
