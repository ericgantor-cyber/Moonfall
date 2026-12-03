#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>

// Pure progression rules. The gameplay layer must supply confirmed,
// deduplicated action completions, never raw input or frame ticks.
namespace MoonfallSkillMastery {
enum class Skill : int { Swordsmanship, Arcane, Agility, Defense, Strength, Survival, Count };
enum class Action : int { MeleeVictory, SpellVictory, TraversalChallenge, SuccessfulDefense, HeavyVictory, CompletedCraft };
enum class Orb : int { Agility, Hidden };
inline constexpr int SkillCount=static_cast<int>(Skill::Count);
inline constexpr int RegionCount=8;
inline constexpr int OrbsPerRegion=64;
// Rank zero is untrained; ten earned ranks retain existing thresholds 1–5.
inline constexpr int MaxRank=10;
inline constexpr std::array<int,MaxRank+1> RankThresholds{{0,100,300,650,1100,1800,2600,3600,4800,6200,8000}};
inline constexpr int MaxXP=RankThresholds.back();
struct State {
 std::array<int,SkillCount> XP{};
 std::array<std::uint64_t,RegionCount> Collected{};
 std::array<int,6> ElementXP{}; // canonical spell school order
};
constexpr bool Valid(const State& S) {
 for(int XP:S.XP) if(XP<0||XP>MaxXP)return false;
 for(int XP:S.ElementXP)if(XP<0||XP>MaxXP)return false;

 return true;
}
constexpr int Rank(int XP) {
 if(XP<0||XP>MaxXP)return -1;
 int Result=0;
 for(int Threshold:RankThresholds)if(XP>=Threshold)++Result;
 return Result-1;
}
constexpr int XPFor(const State& S,Skill K) {
 const int I=static_cast<int>(K);
 return I>=0&&I<SkillCount&&Valid(S)?S.XP[static_cast<std::size_t>(I)]:-1;
}
constexpr int RankFor(const State& S,Skill K) {return Rank(XPFor(S,K));}
// Independent versioned record for later native persistence integration.
// A legacy absent record is accepted only with empty payloads. Reject
// malformed or future records rather than resetting earned progress.
inline constexpr int RecordVersion=1;
template<class XPArray,class OrbArray>
bool TryRestoreRecord(int Version,const XPArray& XP,const OrbArray& Orbs,State& Out) {
 if(Version==0){
  if(!XP.empty()||!Orbs.empty())return false;
  Out=State{};return true;
 }
 if(Version!=RecordVersion||XP.size()!=static_cast<std::size_t>(SkillCount)
    ||Orbs.size()!=static_cast<std::size_t>(RegionCount))return false;
 State Next{};
 for(std::size_t I=0;I<Next.XP.size();++I){
  if(XP[I]<0||XP[I]>MaxXP)return false;
  Next.XP[I]=static_cast<int>(XP[I]);
 }
 for(std::size_t I=0;I<Next.Collected.size();++I)
  Next.Collected[I]=static_cast<std::uint64_t>(Orbs[I]);
 Out=Next;return true;
}
// Read-only unlock eligibility. Gameplay integration must still validate
// movement, collision, input accessibility and combat restrictions.
enum class Unlock : int { Vault, AdvancedClimb, PerfectGuard, HeavyFollowup, ArcaneChain, EfficientCraft };
constexpr bool HasUnlock(const State& S,Unlock U) {
 if(!Valid(S))return false;
 switch(U){
  case Unlock::Vault:return RankFor(S,Skill::Agility)>=1;
  case Unlock::AdvancedClimb:return RankFor(S,Skill::Agility)>=5;
  case Unlock::PerfectGuard:return RankFor(S,Skill::Defense)>=2;
  case Unlock::HeavyFollowup:return RankFor(S,Skill::Strength)>=3;
  case Unlock::ArcaneChain:return RankFor(S,Skill::Arcane)>=3;
  case Unlock::EfficientCraft:return RankFor(S,Skill::Survival)>=2;
 }
 return false;
}
// Bounded preview movement bonuses; never compound across jumps.
constexpr int JumpBonusBps(const State& S) {
 const int R=RankFor(S,Skill::Agility);
 constexpr std::array<int,MaxRank+1> Bonus{{0,600,1200,1800,2100,2500,2800,3100,3400,3700,4000}};
 return R<0||R>MaxRank?0:Bonus[static_cast<std::size_t>(R)];
}
// Additive basis-point bonuses relative to existing gameplay calculations.
// This is independent of the gear secondary stat also named Mastery.
constexpr int PassiveBonusBps(const State& S,Skill K) {
 const int R=RankFor(S,K);
 if(R<0)return 0;
 switch(K){
  case Skill::Swordsmanship:return R*100;
  case Skill::Arcane:return R*100;
  case Skill::Agility:return JumpBonusBps(S);
  case Skill::Defense:return R*150;
  case Skill::Strength:return R*200;
  case Skill::Survival:return R*150;
  default:return 0;
 }
}
// Read-only profile projection. No new state, allocations or reward mutations.
struct ProfileProgress {
 int Rank=-1, XP=0, RankXP=0, RequiredXP=0, CurrentBps=0, NextBps=0;
};
constexpr ProfileProgress ProfileFor(Skill K,int XP) {
 const int I=static_cast<int>(K),R=Rank(XP);
 if(I<0||I>=SkillCount||R<0)return {};
 State Current{};
 Current.XP[static_cast<std::size_t>(I)]=XP;
 const int Start=RankThresholds[static_cast<std::size_t>(R)];
 const int End=R==MaxRank?Start:RankThresholds[static_cast<std::size_t>(R+1)];
 State Next=Current;
 Next.XP[static_cast<std::size_t>(I)]=End;
 return {R,XP,XP-Start,End-Start,PassiveBonusBps(Current,K),PassiveBonusBps(Next,K)};
}
enum class Challenge : int { Standard, Elite, Boss };
constexpr int VictoryMultiplier(Challenge C) {
 switch(C){
  case Challenge::Standard:return 1;
  case Challenge::Elite:return 2;
  case Challenge::Boss:return 4;
 }
 return 0;
}
constexpr bool VictoryAction(Action A){
 return A==Action::MeleeVictory||A==Action::SpellVictory||A==Action::HeavyVictory;
}
constexpr int Reward(Action A) {
 switch(A){
  case Action::MeleeVictory:return 12;
  case Action::SpellVictory:return 12;
  case Action::TraversalChallenge:return 20;
  case Action::SuccessfulDefense:return 4;
  case Action::HeavyVictory:return 12;
  case Action::CompletedCraft:return 8;
 }
 return 0;
}
constexpr Skill SkillFor(Action A) {
 switch(A){
  case Action::MeleeVictory:return Skill::Swordsmanship;
  case Action::SpellVictory:return Skill::Arcane;
  case Action::TraversalChallenge:return Skill::Agility;
  case Action::SuccessfulDefense:return Skill::Defense;
  case Action::HeavyVictory:return Skill::Strength;
  case Action::CompletedCraft:return Skill::Survival;
 }
 return Skill::Count;
}
constexpr int SaturatingXP(int Current,int Amount) {
 return Amount>=MaxXP-Current?MaxXP:Current+Amount;
}
// Output remains unchanged on every rejected transaction. Rewards are fixed,
// bounded, and separate from character level, gear mastery and talent points.
inline bool TryAward(const State& Current,Action A,bool Confirmed,State& Out,Challenge C=Challenge::Standard) {
 if(!Confirmed||!Valid(Current))return false;
 const int Factor=VictoryMultiplier(C);
 if(Factor==0||(!VictoryAction(A)&&C!=Challenge::Standard))return false;
 const int I=static_cast<int>(SkillFor(A)),Amount=Reward(A)*Factor;
 if(I<0||I>=SkillCount||Amount<=0)return false;
 State Next=Current;
 auto& XP=Next.XP[static_cast<std::size_t>(I)];
 if(XP==MaxXP)return false;
 XP=SaturatingXP(XP,Amount);
 Out=Next;return true;
}
// Earned synthesis is derived from existing persisted elemental XP and
// distinct defeated dungeon bosses; no additional ledger or repeat farming.
struct SynthesisProgress {int Tier=0,BonusBps=0,NextRank=3,NextBosses=1;};
constexpr int SynthesisPartner(int School){
 switch(School){case 0:return 5;case 5:return 0;case 1:return 2;case 2:return 1;case 3:return 4;case 4:return 3;default:return -1;}
}
constexpr SynthesisProgress Synthesis(int School,int RankA,int RankB,int Bosses){
 if(SynthesisPartner(School)<0||RankA<0||RankA>MaxRank||RankB<0||RankB>MaxRank||Bosses<0||Bosses>30)return {};
 if(RankA>=10&&RankB>=10&&Bosses>=15)return {3,300,0,0};
 if(RankA>=6&&RankB>=6&&Bosses>=5)return {2,200,10,15};
 if(RankA>=3&&RankB>=3&&Bosses>=1)return {1,100,6,5};
 return {};
}
// Boss echoes use the canonical six-region, five-dungeon victory ledger.
// No new save record, kill counter, random reward, or repeat-kill stacking.
constexpr int EchoRegion(int School){
 switch(School){case 0:return 0;case 1:return 2;case 2:return 5;case 3:return 4;case 4:return 3;case 5:return 1;default:return -1;}
}
struct EchoProgress {int Tier=0,BonusBps=0,NextVictories=1;};
constexpr EchoProgress BossEcho(int School,int Victories){
 if(EchoRegion(School)<0||Victories<0||Victories>5)return {};
 if(Victories==5)return {3,150,0};
 if(Victories>=3)return {2,100,5};
 if(Victories>=1)return {1,50,3};
 return {};
}
constexpr int CombinedElementBonusBps(int Rank,int SynthesisBps,int EchoBps){
 if(Rank<0||Rank>MaxRank||SynthesisBps<0||SynthesisBps>300||EchoBps<0||EchoBps>150)return 0;
 return Rank*50+SynthesisBps+EchoBps;
}
// Fully absorbed regional echoes evolve a school's existing cast effect.
// The signature is derived from saved progression, not an extra proc or cast.
struct EchoSignature {float Periodic=1.f,ExtraSlow=0.f,Healing=1.f,Splash=1.f;int PenetrationBps=0;};
constexpr EchoSignature EvolvedEcho(int School,int Rank,int Victories){
 if(Rank<5||Rank>MaxRank||BossEcho(School,Victories).Tier!=3)return {};
 switch(School){
  case 0:case 5:return {1.10f,0.f,1.f,1.f,0};
  case 1:return {1.f,0.05f,1.f,1.f,0};
  case 2:return {1.f,0.f,1.f,1.f,200};
  case 3:return {1.f,0.f,1.05f,1.f,0};
  case 4:return {1.f,0.f,1.f,1.10f,0};
  default:return {};
 }
}
constexpr int EchoPenetration(int Resistance,int Penetration){
 return Resistance>0&&Penetration==200?(Resistance>Penetration?Resistance-Penetration:0):Resistance;
}
// Moon Sage is a read-only projection of the same saved progression used by combat.
enum class SageGoal {Unavailable,TrainSchool,DefeatRegionalBosses,TrainPartner,DefeatWorldBosses,CompletePartnerRegion,CompleteWorld,Complete};
struct Evolution {bool Valid=false,Hidden=false,Ultimate=false;SageGoal Goal=SageGoal::Unavailable;int Remaining=0;};
constexpr Evolution AnalyzeEvolution(int School,int Rank,int PartnerRank,int Regional,int PartnerRegional,int Total){
 if(SynthesisPartner(School)<0||Rank<0||Rank>MaxRank||PartnerRank<0||PartnerRank>MaxRank
    ||Regional<0||Regional>5||PartnerRegional<0||PartnerRegional>5||Total<Regional+PartnerRegional||Total>30)return {};
 const bool Hidden=Rank>=7&&PartnerRank>=3&&Regional>=3;
 const bool Ultimate=Rank==10&&PartnerRank==10&&Regional==5&&PartnerRegional==5&&Total==30;
 Evolution E{true,Hidden,Ultimate,SageGoal::Complete,0};
 if(Ultimate)return E;
 if(Rank<3){E.Goal=SageGoal::TrainSchool;E.Remaining=3-Rank;}
 else if(Regional<1){E.Goal=SageGoal::DefeatRegionalBosses;E.Remaining=1-Regional;}
 else if(PartnerRank<3){E.Goal=SageGoal::TrainPartner;E.Remaining=3-PartnerRank;}
 else if(Rank<7){E.Goal=SageGoal::TrainSchool;E.Remaining=7-Rank;}
 else if(Regional<3){E.Goal=SageGoal::DefeatRegionalBosses;E.Remaining=3-Regional;}
 else if(Rank<10){E.Goal=SageGoal::TrainSchool;E.Remaining=10-Rank;}
 else if(Regional<5){E.Goal=SageGoal::DefeatRegionalBosses;E.Remaining=5-Regional;}
 else if(PartnerRank<10){E.Goal=SageGoal::TrainPartner;E.Remaining=10-PartnerRank;}
 else if(PartnerRegional<5){E.Goal=SageGoal::CompletePartnerRegion;E.Remaining=5-PartnerRegional;}
 else {E.Goal=SageGoal::CompleteWorld;E.Remaining=30-Total;}
 return E;
}
// Saved passive observations: confirmed primary hits and visible attack commitments.
// Recent habit counters age; permanent discovery masks never decay.
// No rewards, combat modifiers, or tactical predictions.
struct SageLearning {
 std::array<int,6> Hits{};
 std::array<int,6> Victories{};
 std::array<int,7> Reactions{}; // canonical ReactionId values 1–6; zero reserved
 unsigned DiscoveredReactions=0u; // permanent, independent of habit aging
 // 12 races x 3 threat classes x 6 schools. Bits: weakness, neutral, resistance.
 std::array<int,216> Affinity{};
 // Observed visible attack commitments: four basic and five special patterns.
 std::array<int,36> AttackPatterns{};
 // Spell victories against previously studied enemy classes unlock research candidates.
 std::array<int,36> AbilityCandidates{};
};
constexpr int SageObservationCap=1024;
constexpr int SageAttackIndex(int Race,int Threat){return Race>=0&&Race<12&&Threat>=0&&Threat<3?Race*3+Threat:-1;}
inline bool SageObserveAttack(SageLearning& L,int Race,int Threat,int Pattern){
 const int I=SageAttackIndex(Race,Threat);
 if(I<0||Pattern<0||Pattern>=9)return false;
 const int Previous=L.AttackPatterns[I];
 if(Previous<0||Previous>511)return false;
 L.AttackPatterns[I]=Previous|(1<<Pattern);return true;
}
inline bool SageDiscoverAbilities(SageLearning& L,int Race,int Threat,int ObservedPatterns){
 const int I=SageAttackIndex(Race,Threat);
 if(I<0||Threat==0||ObservedPatterns<=0||ObservedPatterns>511)return false;
 const int Known=L.AttackPatterns[I];
 if(Known<0||Known>511||(ObservedPatterns&~Known)!=0)return false;
 const int Previous=L.AbilityCandidates[I];
 if(Previous<0||Previous>511||(Previous&~Known)!=0)return false;
 const int Next=Previous|ObservedPatterns;
 if(Next==Previous)return false; // no duplicate research unlock
 L.AbilityCandidates[I]=Next;return true;
}
// Confirmed victories preserve only already observed attack patterns.
// The weapon used for the final blow does not determine Sage knowledge.
inline bool SageRecordVictory(SageLearning& L,int Race,int Threat){
 const int I=SageAttackIndex(Race,Threat);
 return I>=0&&Threat>0&&SageDiscoverAbilities(L,Race,Threat,L.AttackPatterns[I]);
}
// Research progress is evidence only, never a learned combat ability.
constexpr int SageKnownCandidates(const SageLearning& L,int Race,int Threat){
 const int I=SageAttackIndex(Race,Threat);
 if(I<0||Threat==0)return 0;
 const int A=L.AbilityCandidates[I],K=L.AttackPatterns[I];
 if(A<0||A>511||K<0||K>511||(A&~K)!=0)return 0;
 int Count=0;for(int P=0;P<9;++P)if(A&(1<<P))++Count;
 return Count;
}
constexpr int SageCandidateCount(const SageLearning& L){
 int Count=0;for(int R=0;R<12;++R)for(int T=1;T<=2;++T)Count+=SageKnownCandidates(L,R,T);
 return Count;
}
constexpr int SageKnownAttacks(const SageLearning& L,int Race,int Threat){
 const int I=SageAttackIndex(Race,Threat);if(I<0)return 0;
 int Count=0;for(int P=0;P<9;++P)if(L.AttackPatterns[I]&(1<<P))++Count;return Count;
}
constexpr int SageAffinityIndex(int Race,int Threat,int School){return Race>=0&&Race<12&&Threat>=0&&Threat<3&&School>=0&&School<6&&School!=3?(Race*3+Threat)*6+School:-1;}
inline bool SageObserveAffinity(SageLearning& L,int Race,int Threat,int School,int Resistance){
 const int I=SageAffinityIndex(Race,Threat,School);
 if(I<0||Resistance< -2000||Resistance>3000)return false;
 L.Affinity[I]|=Resistance<0?1:Resistance>0?4:2;
 return true;
}
constexpr int SageKnownAffinity(const SageLearning& L,int Race,int Threat,int School){
 const int I=SageAffinityIndex(Race,Threat,School);return I<0?0:L.Affinity[I];
}
constexpr bool SageLearningValid(const SageLearning& L){
 for(int I=0;I<6;++I){
  if(L.Hits[I]<0||L.Hits[I]>SageObservationCap||L.Victories[I]<0||L.Victories[I]>L.Hits[I])return false;
  if(I==3&&L.Hits[I]!=0)return false;
 }
 int Total=0,ReactionTotal=0;
 for(int H:L.Hits)Total+=H;
 for(int I=0;I<216;++I)if(L.Affinity[I]<0||L.Affinity[I]>7||(I%6==3&&L.Affinity[I]!=0))return false;
 for(int A:L.AttackPatterns)if(A<0||A>511)return false;
 for(int I=0;I<36;++I)if(L.AbilityCandidates[I]<0||L.AbilityCandidates[I]>511||(I%3==0&&L.AbilityCandidates[I]!=0)||(L.AbilityCandidates[I]&~L.AttackPatterns[I])!=0)return false;
 if((L.DiscoveredReactions&~126u)!=0u||L.Reactions[0]!=0)return false;
 for(int I=1;I<7;++I)if(L.Reactions[I]>0&&!(L.DiscoveredReactions&(1u<<I)))return false;
 for(int R:L.Reactions){if(R<0||R>SageObservationCap)return false;ReactionTotal+=R;}
 return Total<=SageObservationCap&&ReactionTotal<=SageObservationCap;
}
// Journal totals are aggregate historical knowledge only. No enemy identities,
// current targets, affinities, attack instructions, or combat-effect outputs.
struct SageJournal {
 bool Valid=false;
 int StudiedClasses=0,RecordedPatterns=0,EliteStudies=0,BossStudies=0,ResearchNotes=0,Reactions=0;
};
constexpr SageJournal SageJournalFor(const SageLearning& L){
 if(!SageLearningValid(L))return {};
 SageJournal J{};J.Valid=true;
 for(int Race=0;Race<12;++Race)for(int Threat=0;Threat<3;++Threat){
  const int Patterns=SageKnownAttacks(L,Race,Threat);
  if(Patterns>0)++J.StudiedClasses;
  J.RecordedPatterns+=Patterns;
  const int Notes=SageKnownCandidates(L,Race,Threat);
  J.ResearchNotes+=Notes;
  if(Notes>0&&Threat==1)++J.EliteStudies;
  if(Notes>0&&Threat==2)++J.BossStudies;
 }
 for(int I=1;I<7;++I)if(L.DiscoveredReactions&(1u<<I))++J.Reactions;
 return J;
}
// Ten archive ranks come only from permanent unique discoveries, not repeat hits,
// aged habit counts, time played or a second XP currency.
inline constexpr std::array<int,10> SageArchiveThresholds{{0,5,12,24,40,60,85,115,150,200}};
struct SageArchiveProgress {int Rank=0,Knowledge=0,Next=0;};
constexpr SageArchiveProgress SageArchiveFor(const SageLearning& L){
 const auto J=SageJournalFor(L);
 if(!J.Valid)return {};
 const int Knowledge=J.RecordedPatterns+2*J.ResearchNotes+5*J.Reactions;
 int Rank=1;
 for(int I=1;I<10;++I)if(Knowledge>=SageArchiveThresholds[I])++Rank;
 return {Rank,Knowledge,Rank==10?0:SageArchiveThresholds[Rank]-Knowledge};
}
// Ten-rank archive meter measures the current interval, not total lifetime
// knowledge divided by the final threshold. It never grants combat power.
constexpr float SageArchiveFraction(const SageArchiveProgress& A){
 if(A.Rank<1||A.Rank>10||A.Knowledge<SageArchiveThresholds[A.Rank-1])return 0.f;
 if(A.Rank==10)return 1.f;
 const int Start=SageArchiveThresholds[A.Rank-1],End=SageArchiveThresholds[A.Rank];
 return A.Knowledge>=End?1.f:float(A.Knowledge-Start)/float(End-Start);
}
constexpr const char* SageArchiveTitle(int Rank){
 switch(Rank){
  case 1:return "Initiate";case 2:return "Observer";case 3:return "Archivist";
  case 4:return "Scholar";case 5:return "Interpreter";case 6:return "Lunar Seer";
  case 7:return "Lorekeeper";case 8:return "Astral Scholar";case 9:return "Grand Oracle";
  case 10:return "Eternal Archive";default:return "Unavailable";
 }
}
// Earned techniques need distinct boss-class evidence rather than repeat kills.
enum class ResearchTechnique : int {None,GlacialRupture,AshenSeal,VerdantFrost,ThunderSeal,CinderWinter,Nullbind};
struct TechniqueResearch {int BossClasses=0,BossPatterns=0;};
constexpr TechniqueResearch SageTechniqueResearch(const SageLearning& L){
 if(!SageLearningValid(L))return {};
 TechniqueResearch R{};
 for(int Race=0;Race<12;++Race){
  const int N=SageKnownCandidates(L,Race,2);
  if(N>0)++R.BossClasses;
  R.BossPatterns+=N;
 }
 return R;
}
inline constexpr int TechniqueRank=8,TechniqueBosses=10,TechniqueClasses=2,TechniquePatterns=8;
struct TechniqueRequirements {int Rank=0,Bosses=0,Classes=0,Patterns=0;};
constexpr TechniqueRequirements RequirementsFor(int Reaction){
 switch(Reaction){
  case 1:case 3:case 6:return {TechniqueRank,TechniqueBosses,TechniqueClasses,TechniquePatterns};
  case 2:case 4:case 5:return {9,15,3,12};
  default:return {};
 }
}
struct TechniqueProgress {
 bool Valid=false,Discovered=false;
 int RankA=0,RankB=0,Bosses=0,Classes=0,Patterns=0;
 constexpr bool Complete()const{return Valid&&Discovered&&RankA==0&&RankB==0&&Bosses==0&&Classes==0&&Patterns==0;}
 constexpr int Completed()const{return Valid?int(Discovered)+int(RankA==0)+int(RankB==0)+int(Bosses==0)+int(Classes==0)+int(Patterns==0):0;}
};
constexpr int MissingRequirement(int Target,int Actual){return Actual<Target?Target-Actual:0;}
constexpr TechniqueProgress TechniqueProgressFor(int Reaction,int RankA,int RankB,int Bosses,TechniqueResearch R,unsigned Discovered){
 const auto Q=RequirementsFor(Reaction);
 if(Q.Rank==0||RankA<0||RankA>MaxRank||RankB<0||RankB>MaxRank
    ||Bosses<0||Bosses>30||R.BossClasses<0||R.BossClasses>12
    ||R.BossPatterns<0||R.BossPatterns>R.BossClasses*9||R.BossPatterns<R.BossClasses
    ||(Discovered&~126u)!=0u)return {};
 return {true,(Discovered&(1u<<Reaction))!=0u,
  MissingRequirement(Q.Rank,RankA),MissingRequirement(Q.Rank,RankB),MissingRequirement(Q.Bosses,Bosses),
  MissingRequirement(Q.Classes,R.BossClasses),MissingRequirement(Q.Patterns,R.BossPatterns)};
}
constexpr ResearchTechnique TechniqueFor(int Reaction,int RankA,int RankB,int Bosses,
 TechniqueResearch R,unsigned Discovered){
 if(!TechniqueProgressFor(Reaction,RankA,RankB,Bosses,R,Discovered).Complete())return ResearchTechnique::None;
 switch(Reaction){
  case 1:return ResearchTechnique::GlacialRupture;
  case 2:return ResearchTechnique::ThunderSeal;
  case 3:return ResearchTechnique::AshenSeal;
  case 4:return ResearchTechnique::CinderWinter;
  case 5:return ResearchTechnique::Nullbind;
  case 6:return ResearchTechnique::VerdantFrost;
  default:return ResearchTechnique::None;
 }
}
// A technique is an explicitly equipped variant of a normal spell, not a
// separate preparation action. The player must cast and form its reaction.
struct SageLoadout {
 int Reaction[2]{0,0};
 constexpr void Clear(){Reaction[0]=Reaction[1]=0;}
 constexpr bool Equip(int Hand,int Id,unsigned Unlocked){
  if(Hand<0||Hand>1||Id<0||Id>6||(Unlocked&~126u)!=0u)return false;
  if(Id!=0&&!(Unlocked&(1u<<Id)))return false;
  Reaction[Hand]=Id;return true;
 }
 constexpr bool Matches(int Hand,int Id,bool Single)const{
  return Single&&Hand>=0&&Hand<=1&&Id>=1&&Id<=6&&Reaction[Hand]==Id;
 }
};
inline bool SageObserve(SageLearning& L,int School,float ActualDamage,bool Defeated,int Reaction=0){
 if(School<0||School>=6||School==3||!std::isfinite(ActualDamage)||ActualDamage<=0.f||Reaction<0||Reaction>=7||!SageLearningValid(L))return false;
 // Age every school together, preserving relative usage while allowing new habits.
 int Total=0;
 for(int H:L.Hits)Total+=H;
 if(Total>=SageObservationCap){
  for(int I=0;I<6;++I){L.Hits[I]/=2;L.Victories[I]/=2;}
  for(int& R:L.Reactions)R/=2;
 }
 ++L.Hits[School];if(Defeated)++L.Victories[School];
 if(Reaction>0){
  int RT=0;for(int R:L.Reactions)RT+=R;
  if(RT>=SageObservationCap)for(int& R:L.Reactions)R/=2;
  ++L.Reactions[Reaction];
  L.DiscoveredReactions|=1u<<Reaction;
 }
 return true;
}
constexpr int SageFavorite(const SageLearning& L){
 if(!SageLearningValid(L))return -1;
 int Best=-1,Count=0;
 for(int School=0;School<6;++School){
  if(School==3)continue;
  if(L.Hits[School]>Count){Best=School;Count=L.Hits[School];}
  else if(L.Hits[School]==Count)Best=-1;
 }
 return Count>=3?Best:-1;
}
constexpr int SageFavoriteReaction(const SageLearning& L){
 if(!SageLearningValid(L))return 0;
 int Best=0,Count=0;
 for(int I=1;I<7;++I){if(L.Reactions[I]>Count){Best=I;Count=L.Reactions[I];}else if(L.Reactions[I]==Count)Best=0;}
 return Count>=3?Best:0;
}
// Read-only exact XP deficit; invalid data cannot index rank thresholds.
constexpr int SageXPRemaining(int XP,int TargetRank){
 if(XP<0||XP>MaxXP||TargetRank<0||TargetRank>MaxRank)return -1;
 const int Missing=RankThresholds[static_cast<std::size_t>(TargetRank)]-XP;
 return Missing>0?Missing:0;
}
// Secret and ultimate evolutions alter one existing paid cast; no extra damage event.
struct EvolutionEffects {float Primary=1.f,Periodic=1.f,Healing=1.f,Splash=1.f;float Slow=0.f;int Penetration=0;};
constexpr EvolutionEffects EvolutionFor(int School,const Evolution& E){
 if(!E.Valid||!E.Hidden||School<0||School>=6)return {};
 const float U=E.Ultimate?2.f:1.f;
 switch(School){
  case 0:case 5:return {1.f,1.f+0.05f*U,1.f,1.f,0.f,0};
  case 1:return {1.f,1.f,1.f,1.f,0.025f*U,0};
  case 2:return {1.f,1.f,1.f,1.f,0.f,E.Ultimate?200:100};
  case 3:return {1.f,1.f,1.f+0.03f*U,1.f,0.f,0};
  case 4:return {1.f,1.f,1.f,1.f+0.05f*U,0.f,0};
  default:return {};
 }
}
constexpr int TotalEchoPenetration(int Resistance,int Echo,int Secret){
 if(Resistance<=0)return Resistance;
 const int Amount=(Echo==200?200:0)+(Secret==100||Secret==200?Secret:0);
 return Resistance>Amount?Resistance-Amount:0;
}
// Hostile school specialization shares the ten existing rank thresholds.
constexpr bool IsElementSchool(int School){return School>=0&&School<6;}
constexpr bool IsHostileSchool(int School){return IsElementSchool(School)&&School!=3;}
constexpr int ElementRank(const State& S,int School){
 return Valid(S)&&IsElementSchool(School)?Rank(S.ElementXP[static_cast<std::size_t>(School)]):-1;
}
constexpr int ElementBonusBps(const State& S,int School){
 const int R=ElementRank(S,School);
 return R>=0?R*50:0;
}
inline bool TryAwardElementVictory(const State& Current,int School,bool Confirmed,State& Out,Challenge C){
 if(!Confirmed||!Valid(Current)||!IsHostileSchool(School))return false;
 const int Amount=Reward(Action::SpellVictory)*VictoryMultiplier(C);
 if(Amount<=0)return false;
 State Next=Current;
 auto& XP=Next.ElementXP[static_cast<std::size_t>(School)];
 if(XP==MaxXP)return false;
 XP=SaturatingXP(XP,Amount);
 Out=Next;return true;
}
// Award only substantial effective healing during combat; no overheal XP.
inline constexpr float RestorationAwardInterval=8.f;
inline bool TryAwardRestoration(const State& Current,float ActualHeal,float MaxHealth,
 bool Combat,float Now,float NextAward,State& Out){
 if(!Valid(Current)||!Combat||!std::isfinite(ActualHeal)||!std::isfinite(MaxHealth)
     ||MaxHealth<=0.f||ActualHeal<8.f||ActualHeal>MaxHealth||ActualHeal<MaxHealth*0.1f
     ||!std::isfinite(Now)||Now<0.f||!std::isfinite(NextAward)||Now<NextAward
     ||!std::isfinite(Now+RestorationAwardInterval)||Now+RestorationAwardInterval<=Now
     ||Current.ElementXP[3]>=MaxXP)return false;
 State Next=Current;
 Next.ElementXP[3]=SaturatingXP(Next.ElementXP[3],4);
 Out=Next;return true;
}
struct Placement {int Region,Index,X,Y;Orb Kind;};
inline constexpr int MainlandRegions=6;
inline constexpr int RouteRegions=7;
inline constexpr int RouteOrbsPerRegion=12;
inline constexpr int OrbsPerTrail=4;
inline constexpr int TrailsPerRegion=RouteOrbsPerRegion/OrbsPerTrail;
inline constexpr int WorldRouteCount=RouteRegions*RouteOrbsPerRegion;
inline constexpr int RouteCompletionAgilityXP=80;
inline constexpr int RouteCompletionOtherXP=20;
inline constexpr int ProvinceCompletionAgilityXP=300;
inline constexpr int ProvinceCompletionOtherXP=60;
// Preserve the original 28 entries and region/index pairs exactly.
// Additional positions are appended, never shift saved collectible identities.
constexpr Placement RoutePlacement(int I) {
 if(I<0||I>=WorldRouteCount)return {-1,-1,0,0,Orb::Agility};
 const int Group=I/(RouteRegions*OrbsPerTrail);
 const int Region=(I%(RouteRegions*OrbsPerTrail))/OrbsPerTrail;
 const int Local=I%OrbsPerTrail,Index=Group*OrbsPerTrail+Local;
 const Orb Kind=Local==3?Orb::Hidden:Orb::Agility;
 if(Region==6){
  constexpr int Xs[]={-550,550,-900,900,-650,650,-650,650,-400,400,-400,400};
  constexpr int Ys[]={2650,2650,2800,3850,3200,3200,4300,4300,2950,2950,3750,3750};
  return {Region,Index,Xs[Index],Ys[Index],Kind};
 }
 const int Center=(Region*5-12)*1350-675;
 constexpr int XOffsets[]={-2000,-850,850,2000,-2800,-1350,1350,2800,-2400,-400,400,2400};
 constexpr int YOffsets[]={-2600,-2225,-2225,-2675,-2300,-2750,-2750,-2300,-2750,-2350,-2650,-2750};
 return {Region,Index,Center+XOffsets[Index],YOffsets[Index],Kind};
}
constexpr bool ValidOrbID(int Region,int Index) {
 return Region>=0&&Region<RegionCount&&Index>=0&&Index<OrbsPerRegion;
}
constexpr bool IsCollected(const State& S,int Region,int Index) {
 return ValidOrbID(Region,Index)&&
  (S.Collected[static_cast<std::size_t>(Region)]&(std::uint64_t{1}<<Index))!=0;
}
constexpr bool IsRouteID(int Region,int Index){
 return Region>=0&&Region<RouteRegions&&Index>=0&&Index<RouteOrbsPerRegion;
}
constexpr int RegionOrbCount(const State& S,int Region){
 if(!Valid(S)||Region<0||Region>=RouteRegions)return -1;
 int Count=0;
 for(int Index=0;Index<RouteOrbsPerRegion;++Index)if(IsCollected(S,Region,Index))++Count;
 return Count;
}
constexpr bool ProvinceCompleted(const State& S,int Region){
 return RegionOrbCount(S,Region)==RouteOrbsPerRegion;
}
constexpr bool TrailCompleted(const State& S,int Region,int Trail){
 if(!Valid(S)||Region<0||Region>=RouteRegions||Trail<0||Trail>=TrailsPerRegion)return false;
 const auto Mask=std::uint64_t{0xf}<<(Trail*OrbsPerTrail);
 return (S.Collected[static_cast<std::size_t>(Region)]&Mask)==Mask;
}
constexpr int CompletedTrails(const State& S,int Region){
 if(!Valid(S)||Region<0||Region>=RouteRegions)return -1;
 int Count=0;
 for(int Trail=0;Trail<TrailsPerRegion;++Trail)if(TrailCompleted(S,Region,Trail))++Count;
 return Count;
}
// Each region/index pair is a unique authored collectible ID, regardless
// of its type. The caller must validate the authored type and contact.
inline bool TryCollect(const State& Current,int Region,int Index,Orb Kind,bool Confirmed,State& Out) {
 if(!Confirmed||!Valid(Current)||!ValidOrbID(Region,Index)||IsCollected(Current,Region,Index))return false;
 if(Kind!=Orb::Agility&&Kind!=Orb::Hidden)return false;
 State Next=Current;
 Next.Collected[static_cast<std::size_t>(Region)]|=std::uint64_t{1}<<Index;
 if(Kind==Orb::Agility){
  auto& XP=Next.XP[static_cast<std::size_t>(Skill::Agility)];XP=SaturatingXP(XP,60);
 }else for(auto& XP:Next.XP)XP=SaturatingXP(XP,25);
 Out=Next;return true;
}
// A completed four-orb trail earns its one-time bonus in the same transaction.
// Completion is derived from the persisted orb mask; no new save fields.
inline bool TryCollectWithTrailReward(const State& Current,int Region,int Index,Orb Kind,bool Confirmed,State& Out){
 if(!IsRouteID(Region,Index)||Kind!=(Index%OrbsPerTrail==3?Orb::Hidden:Orb::Agility))return false;
 State Next{};
 if(!TryCollect(Current,Region,Index,Kind,Confirmed,Next))return false;
 if(IsRouteID(Region,Index)&&TrailCompleted(Next,Region,Index/OrbsPerTrail)){
  for(int K=0;K<SkillCount;++K){
   auto& XP=Next.XP[static_cast<std::size_t>(K)];
   XP=SaturatingXP(XP,K==static_cast<int>(Skill::Agility)?RouteCompletionAgilityXP:RouteCompletionOtherXP);
  }
 }
 if(IsRouteID(Region,Index)&&ProvinceCompleted(Next,Region)){
  for(int K=0;K<SkillCount;++K){
   auto& XP=Next.XP[static_cast<std::size_t>(K)];
   XP=SaturatingXP(XP,K==static_cast<int>(Skill::Agility)?ProvinceCompletionAgilityXP:ProvinceCompletionOtherXP);
  }
 }
 Out=Next;return true;
}
}
