#pragma once
#include <cmath>
namespace MoonfallAscendant {
struct FForm {float Radius, Warning, Damage; bool CasterCentered;};
inline constexpr FForm Forms[]={{300.f,1.75f,1.35f,false},{350.f,1.6f,1.55f,true},{380.f,1.5f,1.7f,false},{420.f,1.6f,1.9f,true}};
inline constexpr const FForm& Form(int Phase){return Forms[(Phase>=1&&Phase<=4)?Phase-1:0];}
// Resolved casts rotate through three attacks per form; cancellation never advances the sequence.
inline constexpr int MoveIndex(int Phase,int ResolvedCasts){
 return ((Phase>=1&&Phase<=4)?Phase-1:0)*3+(ResolvedCasts>=0?ResolvedCasts%3:0);
}
inline constexpr FForm Moves[]={
 {300.f,1.75f,1.35f,false},{330.f,1.8f,1.4f,true},{240.f,1.5f,1.3f,false},
 {350.f,1.6f,1.55f,true},{280.f,1.65f,1.6f,false},{390.f,1.9f,1.65f,true},
 {380.f,1.5f,1.7f,false},{340.f,1.75f,1.8f,true},{290.f,1.6f,1.85f,false},
 {420.f,1.6f,1.9f,true},{340.f,1.75f,2.05f,false},{470.f,2.05f,2.2f,true}
};
inline constexpr const FForm& Move(int Phase,int ResolvedCasts){return Moves[MoveIndex(Phase,ResolvedCasts)];}
inline constexpr const char* PhaseNames[]={"Heavenly God","Infernal God","Abyssal God","Infernal Abyssal God"};
inline constexpr const char* MoveNames[]={"Holy Judgment","Seraphic Nova","Radiant Spear","Hellfire Eruption","Blood Nova","Infernal Crown","Void Rupture","Gravity Collapse","Abyssal Flame","Hellvoid Command","Soul Cataclysm","Voidflame Rupture"};
inline constexpr const char* PhaseName(int Phase){return PhaseNames[(Phase>=1&&Phase<=4)?Phase-1:0];}
inline constexpr const char* MoveName(int Phase,int ResolvedCasts){return MoveNames[MoveIndex(Phase,ResolvedCasts)];}
inline constexpr int PhaseCount=4;
// Separate form identities; never replace original skeletal meshes or art.
enum class God { None, Ascendant, Z, Nyra, Morvella };
inline constexpr const char* GodForms[4][4]={
 {"Heavenly God","Infernal God","Abyssal God","Infernal Abyssal God"},
 {"Void Reaper","Astral Reaper","Void Sovereign","Eternal Void God"},
 {"Eclipse Queen","Lunar Ascendant","Crimson Eclipse","Eternal Eclipse Goddess"},
 {"Crimson Reaper","Soul Harvester","Crimson Ascendant","Goddess of Final Death"}
};
inline constexpr bool IsGod(God G){return G>=God::Ascendant && G<=God::Morvella;}
inline constexpr const char* GodForm(God G,int Phase){
 return IsGod(G)&&Phase>=1&&Phase<=4?GodForms[static_cast<int>(G)-1][Phase-1]:"";
}
// Normalized artist-authored material controls; not collision or mesh scale.
// RGB provides a matching static HUD accent even when no custom rig is bound.
struct FVisual {float R,G,B,Wings,Crown,Aura;};
inline constexpr FVisual GodVisuals[4][4]={
 {{1.f,.87f,.52f,.45f,.40f,.30f},{1.f,.24f,.12f,.62f,.60f,.55f},{.60f,.38f,1.f,.80f,.80f,.75f},{.92f,.20f,.75f,1.f,1.f,1.f}},
 {{.38f,.48f,.92f,.25f,.25f,.25f},{.33f,.65f,1.f,.48f,.46f,.50f},{.62f,.35f,.95f,.72f,.72f,.75f},{.78f,.65f,1.f,1.f,1.f,1.f}},
 {{.74f,.82f,1.f,.25f,.30f,.24f},{.55f,.75f,1.f,.46f,.52f,.48f},{.90f,.22f,.45f,.75f,.76f,.76f},{.98f,.49f,.80f,1.f,1.f,1.f}},
 {{.78f,.17f,.24f,.25f,.25f,.25f},{.96f,.35f,.30f,.48f,.47f,.50f},{.94f,.18f,.35f,.72f,.75f,.75f},{1.f,.46f,.55f,1.f,1.f,1.f}}
};
inline constexpr FVisual Visual(God G,int Phase){
 return IsGod(G)&&Phase>=1&&Phase<=4?GodVisuals[static_cast<int>(G)-1][Phase-1]:FVisual{1.f,1.f,1.f,0.f,0.f,0.f};
}
// Named hooks let each authored rig choose its own animation and effects.
inline constexpr const char* GodCues[4][4]={
 {"Divine.Ascendant.Heavenly","Divine.Ascendant.Infernal","Divine.Ascendant.Abyssal","Divine.Ascendant.Fusion"},
 {"Divine.Z.VoidReaper","Divine.Z.AstralReaper","Divine.Z.VoidSovereign","Divine.Z.EternalVoid"},
 {"Divine.Nyra.EclipseQueen","Divine.Nyra.LunarAscendant","Divine.Nyra.CrimsonEclipse","Divine.Nyra.EternalEclipse"},
 {"Divine.Morvella.CrimsonReaper","Divine.Morvella.SoulHarvester","Divine.Morvella.CrimsonAscendant","Divine.Morvella.FinalDeath"}
};
inline constexpr const char* Cue(God G,int Phase){
 return IsGod(G)&&Phase>=1&&Phase<=4?GodCues[static_cast<int>(G)-1][Phase-1]:"";
}
// Cosmetic clock only. Fail closed to the final pose for invalid times.
inline float TransitionProgress(float Now,float End,float Duration){
 if(!std::isfinite(Now)||!std::isfinite(End)||!std::isfinite(Duration)||Duration<=0.f)return 1.f;
 const float Remaining=End-Now;
 if(!std::isfinite(Remaining)||Remaining<=0.f)return 1.f;
 if(Remaining>=Duration)return 0.f;
 return 1.f-Remaining/Duration;
}
inline FVisual BlendVisual(God G,int From,int To,float Progress,bool ReduceMotion){
 const auto A=Visual(G,From),B=Visual(G,To);
 if(ReduceMotion||!std::isfinite(Progress)||Progress>=1.f)return B;
 if(Progress<=0.f)return A;
 const float T=Progress*Progress*(3.f-2.f*Progress);
 return {A.R+(B.R-A.R)*T,A.G+(B.G-A.G)*T,A.B+(B.B-A.B)*T,
         A.Wings+(B.Wings-A.Wings)*T,A.Crown+(B.Crown-A.Crown)*T,A.Aura+(B.Aura-A.Aura)*T};
}
// One bounded shadowless world light per divine boss. This is not a damage radius.
struct FAuraLight {float R,G,B,Intensity,Radius;};
inline FAuraLight AuraLight(God G,int From,int To,float Progress,bool ReduceMotion){
 if(!IsGod(G)||To<1||To>4)return {1.f,1.f,1.f,0.f,0.f};
 const auto V=BlendVisual(G,From,To,Progress,ReduceMotion);
 return {V.R,V.G,V.B,250.f+1000.f*V.Aura,180.f+220.f*V.Aura};
}
inline bool AuraVisible(float DistanceSquared,bool Alive){
 return Alive&&std::isfinite(DistanceSquared)&&DistanceSquared>=0.f&&DistanceSquared<=9000000.f;
}
// Native marker matches the committed circular hit radius; no gameplay effect.
inline constexpr int RingSegments=32;
inline constexpr float RingUnitRadius=100.f;
inline constexpr bool UsesCircularTell(God G){return G==God::Ascendant||G==God::Z||G==God::Nyra;}
inline bool ValidRingRadius(float Radius){return std::isfinite(Radius)&&Radius>=100.f&&Radius<=500.f;}
inline float RingScale(float Radius){return ValidRingRadius(Radius)?Radius/RingUnitRadius:0.f;}
// Distinct per-form pressure. Existing signature damage and warning times are
// unchanged; heavier final signatures always retain additional recovery.
struct FTactics {float MeleeDamage,Recovery,MinMeleeTell;};
inline constexpr FTactics GodTactics[4][4]={
 {{1.f,1.f,.38f},{1.04f,.96f,.40f},{1.08f,.92f,.42f},{1.15f,.88f,.45f}},
 {{1.f,1.f,.38f},{1.07f,.99f,.42f},{1.13f,.94f,.45f},{1.20f,.92f,.50f}},
 {{1.f,1.f,.38f},{1.02f,.94f,.38f},{1.05f,.88f,.39f},{1.10f,.82f,.42f}},
 {{1.f,1.f,.38f},{1.05f,1.f,.42f},{1.10f,.97f,.46f},{1.18f,.94f,.52f}}
};
inline constexpr FTactics Tactics(God G,int Phase){
 return IsGod(G)&&Phase>=1&&Phase<=4?GodTactics[static_cast<int>(G)-1][Phase-1]:FTactics{1.f,1.f,0.f};
}
inline float MeleeDamage(God G,int Phase,float Damage){
 if(!std::isfinite(Damage)||Damage<=0.f)return 0.f;
 const float Value=Damage*Tactics(G,Phase).MeleeDamage;
 return Value>2.3f?2.3f:Value;
}
inline float MeleeWarning(God G,int Phase,float Warning){
 const float Minimum=Tactics(G,Phase).MinMeleeTell;
 return std::isfinite(Warning)&&Warning>Minimum?Warning:Minimum;
}
inline float RecoveryScale(God G,int Phase,bool Signature){
 return Signature?1.f:Tactics(G,Phase).Recovery;
}
// Every third completed signature unlocks a distinct form-specific attack.
struct FExtraSignature {const char* Id;const char* Label;FForm Profile;};
inline constexpr FExtraSignature ExtraSignatures[2][4]={
 {{"AstralSpear","Astral Spear",{260.f,1.55f,1.55f,false}},
  {"StarlessNova","Starless Nova",{360.f,1.65f,1.75f,true}},
  {"VoidSovereignty","Void Sovereignty",{420.f,1.8f,1.95f,false}},
  {"CosmicOblivion","Cosmic Oblivion",{470.f,2.05f,2.2f,true}}},
 {{"MoonlightBrand","Moonlight Brand",{270.f,1.55f,1.45f,false}},
  {"LunarCrescent","Lunar Crescent",{350.f,1.6f,1.6f,true}},
  {"CrimsonMoonfall","Crimson Moonfall",{400.f,1.75f,1.85f,false}},
  {"EclipseApotheosis","Eclipse Apotheosis",{460.f,2.f,2.15f,true}}}
};
inline constexpr const FExtraSignature* ExtraSignature(God G,int Phase,int Cast){
 return (G==God::Z||G==God::Nyra)&&Phase>=1&&Phase<=4&&Cast>=0&&Cast%3==2
  ? &ExtraSignatures[G==God::Z?0:1][Phase-1]:nullptr;
}
// Selected caster-centered signatures leave a genuine safe center.
inline constexpr float InnerFraction(God G,int Phase,int Cast){
 if(Cast<0||Phase<1||Phase>4)return 0.f;
 if(G==God::Ascendant){
  return (Phase==2&&Cast%3==2)?.40f:(Phase==4&&Cast%3==2)?.43f:0.f;
 }
 if(G==God::Z&&Cast%3==2)return Phase==2?.38f:Phase==4?.42f:0.f;
 if(G==God::Nyra&&Cast%3==2)return Phase==2?.40f:Phase==4?.45f:0.f;
 return 0.f;
}
inline bool HitsFootprint(double DistanceSquared,float Outer,float Inner){
 if(!std::isfinite(DistanceSquared)||DistanceSquared<0.0||!ValidRingRadius(Outer)
    ||!std::isfinite(Inner)||Inner<0.f||Inner>=Outer)return false;
 return DistanceSquared<=double(Outer)*Outer&&DistanceSquared>=double(Inner)*Inner;
}
// Standalone realm preset; no mutation of the mainland province catalog.
inline constexpr const char* RealmId="GateOfDamnation";
inline constexpr float PortalReach=250.f;
inline constexpr int VictoryRecordVersion=3;
inline constexpr int VictorySalvage=250;
inline constexpr bool ValidVictoryRecord(int Version,bool Defeated,bool Claimed=false){
 return (Version==0&&!Defeated&&!Claimed)||(Version==1&&!Claimed)
     ||((Version==2||Version==VictoryRecordVersion)&&(!Claimed||Defeated));
}
inline constexpr bool CanClaimLegendary(bool Defeated,bool Claimed,bool BagRoom){
 return Defeated&&!Claimed&&BagRoom;
}
inline constexpr int RewardSlot=0, RewardAffix=3, RewardRarity=5;
// One continuous quest journal slot, nine sequential story objectives.
inline constexpr int RequiredSeals=3, QuestCount=9;
inline constexpr const char* QuestTitles[QuestCount]={
 "Whispers Beyond Heaven","Three Broken Seals","Beyond the Mortal Gate",
 "The Shattered Heavens","Infernal Descent","Abyssal Dominion",
 "The Throne of Damnation","Return to the Mortal Realm","Legacy of the Fallen God"};
inline constexpr const char* QuestObjectives[QuestCount]={
 "Find the Gate of Damnation","Defeat a dungeon boss in three regions",
 "Enter the Gate of Damnation","Overcome the Heavenly God",
 "Overcome the Infernal God","Overcome the Abyssal God",
 "Defeat the Infernal Abyssal God","Return through the Gate",
 "Claim the legendary weapon"};
inline constexpr bool ValidQuestMilestone(int Milestone){return Milestone>=0&&Milestone<=6;}
inline constexpr int QuestStage(int Milestone,int Seals,bool Victory,bool Claimed){
 if(!ValidQuestMilestone(Milestone))return -1;
 if(Victory)return Milestone<6?7:Claimed?-1:8;
 if(Milestone==0)return 0;
 if(Seals<RequiredSeals&&Milestone<2)return 1;
 if(Milestone==1)return 2;
 return Milestone>=5?6:Milestone+1;
}
inline constexpr const char* QuestTitle(int Stage){return Stage>=0&&Stage<QuestCount?QuestTitles[Stage]:"";}
inline constexpr const char* QuestObjective(int Stage){return Stage>=0&&Stage<QuestCount?QuestObjectives[Stage]:"";}
inline constexpr int VictoryReward(int Salvage){
 return Salvage<0||Salvage>100000000?0:(100000000-Salvage<VictorySalvage?100000000-Salvage:VictorySalvage);
}
inline bool PortalNear(double DistanceSquared){
 return std::isfinite(DistanceSquared)&&DistanceSquared>=0.0&&DistanceSquared<=double(PortalReach)*PortalReach;
}
inline bool PortalAllowed(bool IsExit,bool RealmReady,bool Defeated,bool HeroReady,bool Near){
 return RealmReady&&HeroReady&&Near&&(IsExit||!Defeated);
}
// Opt-in dedicated realm forecourt. Local coordinates in centimeters.
// Separate from the throne chamber; travel remains an explicit portal action.
struct FForecourtBlock{float X,Y,Z,SX,SY,SZ;};
inline constexpr float ForecourtEntranceY=-6100.f,ForecourtReturnY=-8300.f;
inline constexpr FForecourtBlock ForecourtBlocks[]={
 {0,-7000,-60,60,50,1},
 {-3000,-7000,150,1,50,4.2f},{3000,-7000,150,1,50,4.2f},
 {0,-4500,150,60,1,4.2f},{0,-9500,150,60,1,4.2f},
 {-1700,-8400,200,2,2,5},{1700,-8400,200,2,2,5},
 {-1700,-7000,200,2,2,5},{1700,-7000,200,2,2,5},
 {-1700,-5600,200,2,2,5},{1700,-5600,200,2,2,5},
 {-450,-5900,280,2,2,6},{450,-5900,280,2,2,6},
 {0,-5900,620,11,2,1},
 {-2250,-7800,90,8,6,2},{2250,-7800,90,8,6,2}
};
inline constexpr int ForecourtBlockCount=sizeof(ForecourtBlocks)/sizeof(ForecourtBlocks[0]);
inline constexpr bool ForecourtClear(float x,float y){
 if(x<-2800.f||x>2800.f||y<-9300.f||y>-4700.f)return false;
 for(int i=1;i<ForecourtBlockCount;++i){
  const auto& b=ForecourtBlocks[i];
  if(b.Z-b.SZ*50.f>=250.f)continue;
  if(x>=b.X-b.SX*50.f-100.f&&x<=b.X+b.SX*50.f+100.f&&
     y>=b.Y-b.SY*50.f-100.f&&y<=b.Y+b.SY*50.f+100.f)return false;
 }
 return true;
}
// Three walkable districts share the forecourt floor elevation. Openings
// replace its west/east/south walls; the throne remains portal-separated.
inline constexpr int DistrictCount=3;
struct FDistrict {const char* Name;float X,Y,SX,SY;};
inline constexpr FDistrict Districts[DistrictCount]={
 {"Ashen Citadel",-5500,-7000,50,50},
 {"Abyssal Archive",5500,-7000,50,50},
 {"Crown of Exiles",0,-12000,60,50}
};
inline constexpr FForecourtBlock DistrictWalls[]={
 {-3000,-8450,150,1,21,4.2f},{-3000,-5550,150,1,21,4.2f},
 {3000,-8450,150,1,21,4.2f},{3000,-5550,150,1,21,4.2f},
 {-1700,-9500,150,26,1,4.2f},{1700,-9500,150,26,1,4.2f},
 {-8000,-7000,150,1,50,4.2f},{8000,-7000,150,1,50,4.2f},
 {-5500,-4500,150,50,1,4.2f},{5500,-4500,150,50,1,4.2f},
 {-5500,-9500,150,50,1,4.2f},{5500,-9500,150,50,1,4.2f},
 {-3000,-12000,150,1,50,4.2f},{3000,-12000,150,1,50,4.2f},
 {0,-14500,150,60,1,4.2f},
 // Distinct fixed architecture, outside the central paths.
 {-6500,-7900,220,3,3,5.6f},{-6500,-6100,220,3,3,5.6f},
 {-7200,-7900,100,6,5,2.2f},{-7200,-6100,100,6,5,2.2f},
 {6500,-7900,220,2,8,5.6f},{6500,-6100,220,2,8,5.6f},
 {7300,-7900,220,2,8,5.6f},{7300,-6100,220,2,8,5.6f},
 {-1500,-11000,180,3,3,4.8f},{1500,-11000,180,3,3,4.8f},
 {-1500,-13300,180,3,3,4.8f},{1500,-13300,180,3,3,4.8f},
 {0,-13900,100,12,5,2.2f}
};
inline constexpr int DistrictWallCount=sizeof(DistrictWalls)/sizeof(DistrictWalls[0]);
inline constexpr bool RetainForecourtBlock(int index,bool expanded){
 return !expanded||(index!=1&&index!=2&&index!=4);
}
inline constexpr bool BlockObstructs(FForecourtBlock b,float x,float y){
 return b.Z-b.SZ*50.f<250.f&&x>=b.X-b.SX*50.f-100.f&&x<=b.X+b.SX*50.f+100.f
     &&y>=b.Y-b.SY*50.f-100.f&&y<=b.Y+b.SY*50.f+100.f;
}
inline constexpr bool DistrictPathClear(float x,float y){
 if(!(x>=-7900.f&&x<=7900.f&&y>=-14400.f&&y<=-4600.f))return false;
 if(y<-9500.f&&(x<-2900.f||x>2900.f))return false;
 for(int i=1;i<ForecourtBlockCount;++i)
  if(RetainForecourtBlock(i,true)&&BlockObstructs(ForecourtBlocks[i],x,y))return false;
 for(const auto& b:DistrictWalls)if(BlockObstructs(b,x,y))return false;
 return true;
}
// Three secluded ground-level chambers behind narrow, offset doorways.
// Each chamber shares the floor height of its adjoining district.
inline constexpr FForecourtBlock ReliquaryBlocks[]={
 {-5500,-10600,-60,20,22,1},{5500,-10600,-60,20,22,1},{0,-15600,-60,20,22,1},
 {-6500,-10600,150,1,22,4.2f},{-4500,-10600,150,1,22,4.2f},{-5500,-11700,150,20,1,4.2f},
 {4500,-10600,150,1,22,4.2f},{6500,-10600,150,1,22,4.2f},{5500,-11700,150,20,1,4.2f},
 {-1000,-15600,150,1,22,4.2f},{1000,-15600,150,1,22,4.2f},{0,-16700,150,20,1,4.2f},
 // Replace district boundary walls, keeping 600 cm openings.
 {-6900,-9500,150,22,1,4.2f},{-4050,-9500,150,21,1,4.2f},
 {4050,-9500,150,21,1,4.2f},{6900,-9500,150,22,1,4.2f},
 {-1650,-14500,150,27,1,4.2f},{1750,-14500,150,25,1,4.2f},
 {-5500,-11400,80,5,3,1.8f},{5500,-11400,80,5,3,1.8f},{0,-16400,80,5,3,1.8f}
};
inline constexpr int ReliquaryBlockCount=sizeof(ReliquaryBlocks)/sizeof(ReliquaryBlocks[0]);
inline constexpr bool RetainDistrictWall(int index,bool chambers){
 return !chambers||(index!=10&&index!=11&&index!=14);
}
inline constexpr bool ReliquaryPathClear(float x,float y){
 bool within=(x>=-6400&&x<=-4600&&y>=-11600&&y<=-9500)||
 (x>=4600&&x<=6400&&y>=-11600&&y<=-9500)||
 (x>=-900&&x<=900&&y>=-16600&&y<=-14500);
 if(!within)return false;
 for(int i=3;i<ReliquaryBlockCount;++i)if(BlockObstructs(ReliquaryBlocks[i],x,y))return false;
 return true;
}
inline constexpr const char* RealmName="The Gate of Damnation";
inline constexpr const char* RealmStages[]={"The Shattered Heavens","Infernal Descent","Abyssal Dominion","The Throne of Damnation"};
inline constexpr const char* RealmStage(int Phase){return Phase>=1&&Phase<=4?RealmStages[Phase-1]:"";}
// Fixed overhead/perimeter silhouettes. The walkable floor and cover never move.
struct FRealmPiece{float X,Y,Z,SX,SY,SZ,Yaw,Pitch,Roll;};
inline constexpr int RealmPieceCount=24;
inline constexpr bool ValidRealmPhase(int Phase){return Phase>=1&&Phase<=4;}
inline FRealmPiece RealmPiece(int Phase,int Index){
 if(!ValidRealmPhase(Phase)||Index<0||Index>=RealmPieceCount)return {};
 constexpr float Pi=3.14159265358979323846f;
 const float Angle=2.f*Pi*float(Index%12)/12.f;
 const float X=std::cos(Angle),Y=std::sin(Angle),Yaw=Angle*180.f/Pi;
 const bool Upper=Index>=12;
 switch(Phase){
  case 1: return {X*(Upper?1120.f:1480.f),Y*(Upper?1120.f:1480.f),Upper?950.f:680.f,
    Upper?2.8f:3.6f,.32f,.32f,Yaw+90.f,0.f,0.f};
  case 2: return {X*(Upper?1320.f:1510.f),Y*(Upper?1320.f:1510.f),Upper?870.f:630.f,
    .65f,.65f,Upper?4.1f:3.3f,Yaw,Upper?35.f:-25.f,0.f};
  case 3: return {X*(Upper?1080.f:1450.f),Y*(Upper?1080.f:1450.f),Upper?1050.f:730.f,
    Upper?1.5f:2.2f,.8f,.55f,Yaw+45.f,Upper?25.f:-30.f,25.f};
  default:return {X*(Upper?1180.f:1500.f),Y*(Upper?1180.f:1500.f),Upper?1000.f:720.f,
    Upper?2.9f:.7f,.55f,Upper?.45f:3.5f,Yaw+90.f,Upper?15.f:-30.f,0.f};
 }
}
struct FRealmLight{float R,G,B,Intensity;};
inline constexpr FRealmLight RealmLight(int Phase,int Side){
 if(Phase==4&&Side%2==0)return {1.f,.18f,.08f,2200.f};
 if(Phase==4)return {.55f,.18f,1.f,2200.f};
 const auto V=Visual(God::Ascendant,Phase);
 return {V.R,V.G,V.B,Phase>=1&&Phase<=4?900.f+300.f*Phase:0.f};
}
inline constexpr FForm FinalGodMove(God G,int Cast){
 const bool bAlt=Cast%2!=0;
 return G==God::Z?(bAlt?FForm{450.f,1.8f,2.1f,true}:FForm{360.f,1.65f,2.f,false})
  :G==God::Nyra?(bAlt?FForm{360.f,1.7f,1.9f,false}:FForm{455.f,1.85f,2.f,true})
  :FForm{0.f,0.f,0.f,false};
}
inline int Resolve(int Current,float Health,float Maximum){
 if(Current<1||Current>4||!std::isfinite(Health)||!std::isfinite(Maximum)||Health<=0.f||Maximum<=0.f||Health>Maximum)return Current;
 const float Ratio=Health/Maximum;
 const int Desired=Ratio<=0.25f?4:Ratio<=0.50f?3:Ratio<=0.75f?2:1;
 return Desired>Current?Desired:Current;
}
inline constexpr float VisualProgress(int Phase){return Phase>=1&&Phase<=4?float(Phase-1)/3.f:0.f;}
inline constexpr bool CenterOnCaster(int Phase,int ResolvedCasts){return Move(Phase,ResolvedCasts).CasterCentered;}
static_assert(Forms[3].Damage>Forms[2].Damage,"Fusion must escalate");
static_assert(Forms[3].Warning>=Forms[2].Warning,"Final form must remain readable");
}
