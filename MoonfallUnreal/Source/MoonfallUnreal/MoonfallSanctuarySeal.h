#pragma once
#include "MoonfallChampionLegacy.h"
#include "MoonfallLunarRuneReward.h"
#include <string_view>
namespace MoonfallSanctuarySeal {
inline constexpr std::string_view Ids[6]={"waystation_ashen","waystation_moonveil","waystation_hollows","waystation_foundry","waystation_frost","waystation_eclipse"};
constexpr int Region(std::string_view Id){
 for(int R=0;R<6;++R)if(Ids[R]==Id)return R;
 return -1;
}
constexpr const char* Clue(int R){
 return R==0?"Readied spell: what turns wood to ash?":R==1?"Readied spell: what grows from soil?":
 R==2?"Readied spell: what dispels a magic ward?":R==3?"Readied spell: what splits the sky with thunder?":
 R==4?"Readied spell: what freezes running water?":R==5?"Readied spell: what pierces a ward in eclipse?":"";
}
constexpr bool Valid(int Seals,int Paid){return Seals>=0&&Seals<=63&&Paid>=0&&Paid<=63&&(Seals&~Paid)==0;}
constexpr bool Solve(int RegionId,int Spell,int Seals,int Won,int Paid){
 return Valid(Seals,Paid)&&MoonfallChampionLegacy::RelicAwakened(Won,Paid,RegionId)
  &&!(Seals&MoonfallChampionLegacy::Bit(RegionId))&&Spell==MoonfallChampionLegacy::RelicSchool(RegionId);
}
// The recovered inscriptions form a separate historical record, derived
// entirely from saved seals. The existing Chronicle ending is untouched.
constexpr const char* Inscription(int R,int Seals){
 if(Seals<0||Seals>63||!(Seals&MoonfallChampionLegacy::Bit(R)))return "";
 constexpr const char* Lines[6]={
 "The six beacons were built to share the burden.",
 "The living roots carried the warning.",
 "The deep choir preserved the missing signal.",
 "A false summons divided the shrine network.",
 "The star charts predict a second fracture.",
 "The divine names are witnesses, not a verdict."};
 return Lines[R];
}
constexpr bool MysteryComplete(int Seals,int Paid){return Valid(Seals,Paid)&&Seals==63;}
constexpr const char* Revelation(int Seals,int Paid,int Line){
 if(!MysteryComplete(Seals,Paid)||Line<0||Line>=3)return "";
 constexpr const char* Lines[3]={
 "The six seals were a warning network.",
 "A false summons broke its covenant.",
 "Restore the warning before another Moonfall."};
 return Lines[Line];
}
static_assert(Inscription(0,0)[0]==' '||Inscription(0,0)[0]=='\0');
static_assert(Inscription(4,16)[0]=='T'&&Inscription(5,16)[0]=='\0');
static_assert(MysteryComplete(63,63)&&!MysteryComplete(31,63)&&!MysteryComplete(63,31));
static_assert(Revelation(31,63,0)[0]=='\0'&&Revelation(63,63,2)[0]=='R');
// The restored beacons turn local lunar pressure into an advance warning.
constexpr bool BeaconOnline(int Region,int Seals,int Paid){
 return Valid(Seals,Paid)&&(Seals&MoonfallChampionLegacy::Bit(Region));
}
// Beacons suppress residual impact, not ordinary combat pressure or weather.
// A local beacon halves the corruption bonus; the complete network removes it.
constexpr int ProtectedCorruption(int Region,int Victories,int Seals,int Paid){
 const int Base=MoonfallLivingSimulation::LunarCorruption(Region,Victories);
 if(Base<0)return -1;
 if(MysteryComplete(Seals,Paid))return 0;
 return BeaconOnline(Region,Seals,Paid)?(Base+1)/2:Base;
}
constexpr int ProtectedDanger(int Region,int Pressure,int Victories,int Seals,int Paid){
 const int Base=MoonfallLivingSimulation::RegionalDanger(Pressure,Victories);
 const int Residual=ProtectedCorruption(Region,Victories,Seals,Paid);
 if(Base<0||Residual<0)return -1;
 return Base+Residual>100?100:Base+Residual;
}
constexpr bool ProtectedDangerRegression(){
 using namespace MoonfallLivingSimulation;
 for(int R=0;R<RegionCount;++R)for(int V=0;V<=5;++V)for(int P=0;P<=60;++P){
  const int Bit=1<<R;
  const int Normal=RegionalDanger(P,V);
  const int Local=ProtectedDanger(R,P,V,Bit,Bit);
  const int Unsealed=RegionalLunarDanger(R,P,V);
  if(Local<Normal||Local>Unsealed||ProtectedDanger(R,P,V,63,63)!=Normal)return false;
  if(ProtectedDanger(R,P,V,Bit,0)!=Unsealed||ProtectedDanger(R,P,V,0,0)!=Unsealed)return false;
 }
 return true;
}
static_assert(ProtectedDangerRegression(),"Beacon recovery cannot suppress ordinary danger");
static_assert(ProtectedCorruption(5,0,32,32)==10&&ProtectedCorruption(5,0,63,63)==0);
static_assert(ProtectedCorruption(5,0,1,1)==20&&ProtectedCorruption(-1,0,63,63)==-1);
static_assert(ProtectedDanger(5,15,0,32,32)==65&&ProtectedDanger(5,15,0,63,63)==55);
// A working local beacon prevents an ordinary road monster from becoming
// an aftershock hunter. It does not remove the encounter, change the
// scheduled weather, or interfere with a live actor or its earned rewards.
constexpr MoonfallLivingSimulation::FLunarHunterProfile ProtectedHunter(
 int Region,int Phase,MoonfallLivingSimulation::EWeather Weather,int Danger,int Victories,int Seals,int Paid){
 if(BeaconOnline(Region,Seals,Paid))return {false,0.f,0.f,-1};
 return MoonfallLivingSimulation::LunarHunter(Region,Phase,Weather,Danger,Victories);
}
constexpr bool HunterProtectionRegression(){
 using namespace MoonfallLivingSimulation;
 for(int R=0;R<RegionCount;++R){
  const int Phase=(R+1)*12,Bit=1<<R,Other=1<<((R+1)%RegionCount);
  for(int V=0;V<=5;++V){
   const auto Base=LunarHunter(R,Phase,EWeather::Clear,60,V);
   if(ProtectedHunter(R,Phase,EWeather::Clear,60,V,Bit,Bit).Active||
      ProtectedHunter(R,Phase,EWeather::Clear,60,V,63,63).Active)return false;
   const auto Unrelated=ProtectedHunter(R,Phase,EWeather::Clear,60,V,Other,Other);
   const auto Invalid=ProtectedHunter(R,Phase,EWeather::Clear,60,V,Bit,0);
   if(Unrelated.Active!=Base.Active||Unrelated.Health!=Base.Health||
      Unrelated.Damage!=Base.Damage||Unrelated.ResistanceSchool!=Base.ResistanceSchool||
      Invalid.Active!=Base.Active)return false;
   if(ProtectedHunter(R,Phase,EWeather::Storm,60,V,0,0).Active)return false;
  }
 }
 return true;
}
static_assert(HunterProtectionRegression(),"Local beacon suppresses aftershock upgrades only");
constexpr bool IncomingSurge(int Region,int Phase){
 return Phase>=0&&MoonfallLivingSimulation::LunarSurgeActive(Region,(Phase%MoonfallLivingSimulation::LunarSurgeCycle+1)%MoonfallLivingSimulation::LunarSurgeCycle);
}
// Exact warning countdown uses the same world-time phase as WeatherFor.
// Never advertise a future surge outside the existing six-minute warning window.
inline int SurgeWarningSeconds(int Region,float WorldSeconds){
 using namespace MoonfallLivingSimulation;
 if(!std::isfinite(WorldSeconds)||WorldSeconds<0.f)return -1;
 const int P=Phase(WorldSeconds,360.f);
 if(P>=10000000||!IncomingSurge(Region,P))return -1;
 const double Remaining=(static_cast<double>(P)+1.0)*360.0-static_cast<double>(WorldSeconds);
 if(Remaining<=0.0||Remaining>360.0)return -1;
 return static_cast<int>(std::ceil(Remaining));
}
enum class ERestorationHint { None, RewardPending, ShrineRiddle, BeaconOnline };
constexpr ERestorationHint RestorationHint(int Region,int Won,int Paid,int Seals){
 const int Bit=MoonfallChampionLegacy::Bit(Region);
 if(!Bit||!MoonfallChampionLegacy::Valid(Won,Paid)||!Valid(Seals,Paid))return ERestorationHint::None;
 if(BeaconOnline(Region,Seals,Paid))return ERestorationHint::BeaconOnline;
 if(Paid&Bit)return ERestorationHint::ShrineRiddle;
 if(Won&Bit)return ERestorationHint::RewardPending;
 return ERestorationHint::None;
}
static_assert(RestorationHint(0,0,0,0)==ERestorationHint::None);
static_assert(RestorationHint(0,1,0,0)==ERestorationHint::RewardPending);
static_assert(RestorationHint(0,1,1,0)==ERestorationHint::ShrineRiddle);
static_assert(RestorationHint(0,1,1,1)==ERestorationHint::BeaconOnline);
static_assert(RestorationHint(0,0,1,1)==ERestorationHint::None);
static_assert(RestorationHint(5,1,1,1)==ERestorationHint::None);
static_assert(RestorationHint(-1,63,63,63)==ERestorationHint::None);
// Read-only roadmap. Never expose an unearned relic or inscription.
enum class ERoadmapStage { Unknown, Explore, ReachLevel, Hunt, Claim, Riddle, Restored };
constexpr ERoadmapStage Roadmap(int Region,int Level,int Victories,int Won,int Paid,int Seals,bool Discovered){
 if(!Discovered||!MoonfallChampionLegacy::Bit(Region)||Level<1||Level>100||
    Victories<0||Victories>5||!MoonfallChampionLegacy::Valid(Won,Paid)||!Valid(Seals,Paid))return ERoadmapStage::Unknown;
 switch(RestorationHint(Region,Won,Paid,Seals)){
  case ERestorationHint::BeaconOnline:return ERoadmapStage::Restored;
  case ERestorationHint::ShrineRiddle:return ERoadmapStage::Riddle;
  case ERestorationHint::RewardPending:return ERoadmapStage::Claim;
  default:break;
 }
 if(Victories<2)return ERoadmapStage::Explore;
 if(Level<10)return ERoadmapStage::ReachLevel;
 return ERoadmapStage::Hunt;
}
constexpr const char* RoadmapLabel(ERoadmapStage Stage){
 switch(Stage){
 case ERoadmapStage::Explore:return "Defeat 2 dungeon bosses";
 case ERoadmapStage::ReachLevel:return "Reach level 10";
 case ERoadmapStage::Hunt:return "Hunt after lunar surge";
 case ERoadmapStage::Claim:return "Recover champion reward";
 case ERoadmapStage::Riddle:return "Solve waystation riddle";
 case ERoadmapStage::Restored:return "Beacon restored";
 default:return "Unexplored";
 }
}
static_assert(Roadmap(0,10,1,0,0,0,true)==ERoadmapStage::Explore);
static_assert(Roadmap(0,9,2,0,0,0,true)==ERoadmapStage::ReachLevel);
static_assert(Roadmap(0,10,2,0,0,0,true)==ERoadmapStage::Hunt);
static_assert(Roadmap(0,10,5,1,0,0,true)==ERoadmapStage::Claim);
static_assert(Roadmap(0,10,5,1,1,0,true)==ERoadmapStage::Riddle);
static_assert(Roadmap(0,10,5,1,1,1,true)==ERoadmapStage::Restored);
static_assert(Roadmap(0,10,5,1,1,1,false)==ERoadmapStage::Unknown);
static_assert(Roadmap(0,10,5,0,1,1,true)==ERoadmapStage::Unknown);
constexpr int NetworkPressure(int Pressure,int Region,int Phase,int Seals,int Paid,bool LocalCombat){
 using namespace MoonfallLivingSimulation;
 const int Base=ClampPressure(Pressure);
 if(!Valid(Seals,Paid)||!MoonfallChampionLegacy::Bit(Region)||Phase<0)return Base;
 const bool Surge=LunarSurgeActive(Region,Phase),After=LunarAftershock(Region,Phase);
 if(BeaconOnline(Region,Seals,Paid)){
  if(LocalCombat)return Base;
  const int Relief=MysteryComplete(Seals,Paid)?2:1;
  return ClampPressure(Base-Relief);
 }
 const int Floor=Surge?12:After?6:0;
 return Base<Floor?Floor:Base;
}
static_assert(IncomingSurge(0,10)&&!IncomingSurge(0,11)&&IncomingSurge(5,70));
static_assert(NetworkPressure(0,0,11,0,0,false)==12&&NetworkPressure(0,0,12,0,0,false)==6);
static_assert(NetworkPressure(5,0,11,1,1,false)==4&&NetworkPressure(5,0,11,63,63,false)==3);
static_assert(NetworkPressure(5,0,11,63,63,true)==5&&NetworkPressure(5,0,11,1,0,false)==5);
// A regional rift incursion follows a defeated champion until its beacon
// is restored. It replaces an eligible patrol/monster, never adds an actor.
constexpr int IncursionCycle(int Region,int Phase){
 if(!MoonfallChampionLegacy::Bit(Region)||Phase<=0)return -1;
 for(int I=1;I<=5&&I<=Phase;++I)
  if(MoonfallLivingSimulation::LunarSurgeActive(Region,Phase-I))
   return (Phase-I)/MoonfallLivingSimulation::LunarSurgeCycle;
 return -1;
}
static_assert(IncursionCycle(5,72)==0&&IncursionCycle(5,76)==0);
static_assert(IncursionCycle(5,144)==1&&IncursionCycle(0,0)==-1);
constexpr bool IncursionEligible(int Region,int Phase,int LastCycle,int Won,int Paid,int Seals,int Danger,
 MoonfallLivingSimulation::EWeather Weather,MoonfallLivingSimulation::EEvent Event){
 using namespace MoonfallLivingSimulation;
 return MoonfallChampionLegacy::Valid(Won,Paid)&&Valid(Seals,Paid)
  &&MoonfallChampionLegacy::Bit(Region)&&(Won&MoonfallChampionLegacy::Bit(Region))
  &&!BeaconOnline(Region,Seals,Paid)&&Danger>=0&&Danger<=100&&LastCycle>=-1
  &&(Weather==EWeather::Clear||Weather==EWeather::Fog||Weather==EWeather::Rain||Weather==EWeather::Ash)
  &&MoonfallChampionLegacy::HuntWindow(Region,Phase)
  &&IncursionCycle(Region,Phase)>LastCycle
  &&(Event==EEvent::Patrol||Event==EEvent::Monster);
}
static_assert(IncursionEligible(0,12,-1,1,1,0,40,MoonfallLivingSimulation::EWeather::Clear,MoonfallLivingSimulation::EEvent::Patrol));
static_assert(!IncursionEligible(0,12,0,1,1,0,40,MoonfallLivingSimulation::EWeather::Clear,MoonfallLivingSimulation::EEvent::Patrol));
static_assert(!IncursionEligible(0,12,-1,1,1,1,40,MoonfallLivingSimulation::EWeather::Clear,MoonfallLivingSimulation::EEvent::Patrol));
static_assert(!IncursionEligible(0,12,-1,1,1,0,40,MoonfallLivingSimulation::EWeather::Clear,MoonfallLivingSimulation::EEvent::Merchant));
constexpr auto Reward(int R){return MoonfallRuneSockets::AtQuality(MoonfallLunarRune::ForRegion(R),3);}
static_assert(Region("waystation_frost")==4&&Region("sanctuary_firstlight")==-1);
static_assert(Solve(0,0,0,1,1)&&!Solve(0,1,0,1,1)&&!Solve(0,0,1,1,1)&&!Solve(0,0,0,1,0));
static_assert(!Valid(1,0)&&MoonfallRuneSockets::RuneQuality(Reward(4))==3);
}
