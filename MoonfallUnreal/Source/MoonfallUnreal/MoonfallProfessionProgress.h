#pragma once
#include <limits>
#include "MoonfallFishing.h"
#include "MoonfallOceanGathering.h"

namespace MoonfallProfessionProgress
{
 constexpr int TrackCount=7;
 constexpr int MaxRank=10;
 // Mastery milestones at ranks 4, 7 and 10; invalid ranks retain baseline.
 constexpr int MasteryTier(int Rank){return Rank>=1&&Rank<=MaxRank?(Rank-1)/3:0;}
 // Only newly crossed earned milestones count, including folio-released training.
 constexpr int MasteryGain(int BeforeRank,int AfterRank){
  return BeforeRank>=1&&AfterRank<=MaxRank&&AfterRank>=BeforeRank?MasteryTier(AfterRank)-MasteryTier(BeforeRank):0;
 }
 static_assert(MasteryGain(3,4)==1&&MasteryGain(4,6)==0&&MasteryGain(1,10)==3);
 static_assert(MasteryGain(7,4)==0&&MasteryGain(-1,10)==0&&MasteryGain(7,11)==0);
 constexpr int ProvisionHealPercent(int Rank){return 30+5*MasteryTier(Rank);}
 constexpr int TonicDurationSeconds(int Rank){return 120+15*MasteryTier(Rank);}
 constexpr int FishingSchoolRecovery(int Rank){return 90-5*MasteryTier(Rank);}
 constexpr int BaitPreservationPercent(int Rank){const int Tier=MasteryTier(Rank);return Tier==3?40:Tier==2?25:Tier==1?15:0;}
 constexpr int TrophyMasteryBonus(int Rank){return MasteryTier(Rank);}
 constexpr bool PreserveBait(int SmithRank,int Roll){
  return Roll>=0&&Roll<100&&Roll<BaitPreservationPercent(SmithRank);
 }
 static_assert(FishingSchoolRecovery(1)==90&&FishingSchoolRecovery(10)==75);
 static_assert(!PreserveBait(4,15)&&PreserveBait(4,14)&&!PreserveBait(10,-1));
 static_assert(ProvisionHealPercent(1)==30&&ProvisionHealPercent(10)==45);
 static_assert(TonicDurationSeconds(1)==120&&TonicDurationSeconds(10)==165);
 // Each distinct recovered research folio teaches the next rank recipe.
 constexpr int RecipeRankLimit(int Found){return Found<0?1:Found>=9?10:1+Found;}
 constexpr int CountBits(unsigned Bits){int N=0;while(Bits){N+=int(Bits&1u);Bits>>=1;}return N;}
 constexpr int ExpeditionRecipes(unsigned Wrecks,unsigned Caves,unsigned Grottos){
  return CountBits(Wrecks&3u)+CountBits(Caves&3u)+CountBits(Grottos&63u);
 }
 constexpr int EffectiveActions(int Actions,int Step,int Found){
  if(Actions<0||Step<1||Step>5)return 0;
  const int Limit=RecipeRankLimit(Found);
  return Limit==10?Actions:Actions<Limit*Step?Actions:Limit*Step-1;
 }
 struct FProgress {
  int Rank=1;
  int WithinRank=0;
  int Required=4;
  int Remaining=4;
  bool RecipeRequired=false;
  constexpr bool Maxed() const { return Rank>=MaxRank; }
  constexpr float Fraction() const {
   return Maxed()?1.f:Required>0?float(WithinRank)/float(Required):0.f;
  }
 };
 // The same existing rank functions used by gameplay determine the display.
 // No added XP counters, save fields, reward grants or advancement rules.
 constexpr FProgress Progress(int Id,int Actions,int Found=9) {
  if(Id<0||Id>=TrackCount) return {};
  const int Step=Id==0?3:4;
  const int Count=EffectiveActions(Actions,Step,Found);
  const int Rank=Id==0?MoonfallFishing::Rank(Count):MoonfallOceanGathering::GatheringRank(Count);
  if(Rank>=MaxRank) return {MaxRank,Step,Step,0};
  const int Within=Count-(Rank-1)*Step;
  const bool Locked=Rank==RecipeRankLimit(Found)&&Actions>=Rank*Step;
  return {Rank,Locked?Step:Within,Step,Locked?0:Step-Within,Locked};
 }
 // Next advancement is a read-only status; rank cap is determined by
 // recovered folios, while lifetime actions continue to bank.
 enum class NextRankNeed { Invalid, Mastered, Training, Folio, Both };
 constexpr NextRankNeed NextRequirement(int Id,int Actions,int Found){
  if(Id<0||Id>=TrackCount||Actions<0||Found<0)return NextRankNeed::Invalid;
  const auto P=Progress(Id,Actions,Found);
  if(P.Maxed())return NextRankNeed::Mastered;
  const bool Folio=P.Rank>=RecipeRankLimit(Found);
  return Folio?(P.RecipeRequired?NextRankNeed::Folio:NextRankNeed::Both):NextRankNeed::Training;
 }
 static_assert(NextRequirement(3,0,0)==NextRankNeed::Both);
 static_assert(NextRequirement(3,4,0)==NextRankNeed::Folio);
 static_assert(NextRequirement(3,0,1)==NextRankNeed::Training);
 static_assert(NextRequirement(3,36,9)==NextRankNeed::Mastered);
 // Processing can bank exactly the next rank's required training before
 // recovering its folio. Do not recommend additional training once banked.
 constexpr int NextTrainingTarget(int Id,int Actions,int Found){
  if(Id<0||Id>=TrackCount||Actions<0||Found<0)return 0;
  const auto P=Progress(Id,Actions,Found);
  return P.Maxed()||P.RecipeRequired?0:P.Remaining;
 }
 static_assert(NextTrainingTarget(3,2,0)==2);
 static_assert(NextTrainingTarget(3,4,0)==0);
 static_assert(NextTrainingTarget(3,4,1)==4);
 static_assert(NextTrainingTarget(3,36,9)==0);
 // Discovering a folio can release previously banked training without
 // granting any additional actions. Report only actual unlocked ranks.
 constexpr int DiscoveryRankGain(int Id,int Actions,int BeforeFound,int AfterFound){
  if(Id<0||Id>=TrackCount||Actions<0||BeforeFound<0||AfterFound<BeforeFound)return 0;
  return Progress(Id,Actions,AfterFound).Rank-Progress(Id,Actions,BeforeFound).Rank;
 }
 static_assert(DiscoveryRankGain(3,12,0,1)==1);
 static_assert(DiscoveryRankGain(3,0,0,1)==0);
 static_assert(DiscoveryRankGain(0,30,8,10)==1);
 // A transaction report uses the actual before/after lifetime counters.
 // Processing supplies does not grant fishing or harvesting experience.
 struct FTrainingGain {
  bool Valid=false;
  int Actions=0,RankBefore=1,RankAfter=1;
  bool DiscoveryRequired=false;
 };
 constexpr FTrainingGain TrainingGain(int Id,int Before,int After,int Found){
  if(Id<0||Id>=TrackCount||Before<0||After<Before||Found<0)return {};
  const auto Old=Progress(Id,Before,Found),New=Progress(Id,After,Found);
  return {true,After-Before,Old.Rank,New.Rank,New.RecipeRequired};
 }
 static_assert(TrainingGain(3,3,4,1).RankAfter==2);
 static_assert(TrainingGain(3,3,4,0).DiscoveryRequired);
 static_assert(TrainingGain(3,4,4,1).Actions==0);
 // Report discovery gating only when an action first banks enough
 // training for the next rank, not on every subsequent harvest.
 constexpr bool NewlyBanked(int Id,int Before,int After,int Found){
  const auto Gain=TrainingGain(Id,Before,After,Found);
  return Gain.Valid&&Gain.Actions>0&&Gain.DiscoveryRequired&&!Progress(Id,Before,Found).RecipeRequired;
 }
 static_assert(NewlyBanked(0,2,3,0)&&!NewlyBanked(0,3,4,0));
 static_assert(!NewlyBanked(0,2,3,1));
 // Read-only activity forecast, using the same lifetime and folio rules
 // as committed progression. Reject arithmetic overflow before addition.
 struct FActivityForecast {
  bool Valid=false;
  int Actions=0,RankBefore=1,RankAfter=1,ActionsToNext=0,Masteries=0;
  bool NeedsFolio=false,NewlyNeedsFolio=false;
 };
 constexpr FActivityForecast ForecastActivity(int Id,int Before,int Added,int Found){
  if(Id<0||Id>=TrackCount||Before<0||Added<0||Found<0
     ||Added>std::numeric_limits<int>::max()-Before)return {};
  const auto Old=Progress(Id,Before,Found),New=Progress(Id,Before+Added,Found);
  return {true,Added,Old.Rank,New.Rank,New.Remaining,
   MasteryGain(Old.Rank,New.Rank),New.RecipeRequired,Added>0&&New.RecipeRequired&&!Old.RecipeRequired};
 }
 // Prioritize the most useful truthful outcome for a short batch receipt.
 enum class ActivityOutcome { Invalid, SupplyOnly, Mastery, Rank, Maxed, Banked, Progress };
 constexpr ActivityOutcome Outcome(const FActivityForecast& F){
  if(!F.Valid)return ActivityOutcome::Invalid;
  if(F.Actions==0)return ActivityOutcome::SupplyOnly;
  if(F.Masteries>0)return ActivityOutcome::Mastery;
  if(F.RankAfter>F.RankBefore)return ActivityOutcome::Rank;
  if(F.RankAfter==MaxRank)return ActivityOutcome::Maxed;
  if(F.NeedsFolio)return ActivityOutcome::Banked;
  return ActivityOutcome::Progress;
 }
 static_assert(Outcome(ForecastActivity(3,3,1,0))==ActivityOutcome::Banked);
 static_assert(Outcome(ForecastActivity(3,11,1,3))==ActivityOutcome::Mastery);
 static_assert(Outcome(ForecastActivity(3,3,0,9))==ActivityOutcome::SupplyOnly);
 static_assert(ForecastActivity(3,3,1,0).NewlyNeedsFolio);
 static_assert(ForecastActivity(3,11,1,3).Masteries==1);
 static_assert(!ForecastActivity(3,std::numeric_limits<int>::max(),1,9).Valid);
 // Read-only requirements for any target rank. Banked training is preserved,
 // including when discoveries prevent the current rank from advancing.
 struct FRankPlan {
  bool Valid=false;
  int CurrentRank=1,TargetRank=1,MissingActions=0,MissingFolios=0,RankAfterNextFolio=1;
  constexpr bool Ready()const{return Valid&&MissingActions==0&&MissingFolios==0;}
 };
 constexpr FRankPlan PlanRank(int Id,int Actions,int Found,int Target){
  if(Id<0||Id>=TrackCount||Actions<0||Found<0||Target<1||Target>MaxRank)return {};
  const int Step=Id==0?3:4;
  const int Needed=(Target-1)*Step;
  const int Limit=RecipeRankLimit(Found);
  const int AfterFound=Found<9?Found+1:9;
  return {true,Progress(Id,Actions,Found).Rank,Target,
   Needed>Actions?Needed-Actions:0,Target>Limit?Target-Limit:0,
   Progress(Id,Actions,AfterFound).Rank};
 }
 static_assert(PlanRank(0,9,0,4).MissingFolios==3);
 static_assert(PlanRank(0,9,0,4).RankAfterNextFolio==2);
 static_assert(PlanRank(3,2,1,4).MissingActions==10);
 static_assert(PlanRank(6,36,9,10).Ready());
 // Milestone planning is derived from the same rank and folio rules.
 constexpr int NextMasteryRank(int Rank){
  return Rank<1||Rank>=MaxRank?0:Rank<4?4:Rank<7?7:10;
 }
 // Unified display-only roadmap for the seven expedition professions and
 // Runecrafting (five successful crafts per rank). No new XP or save fields.
 struct FMasteryRoadmap {
  bool Valid=false;
  int CurrentRank=1,TargetRank=0,ActionsLeft=0,FoliosLeft=0,BankedRanks=0;
 };
 constexpr FMasteryRoadmap MasteryRoadmap(int Actions,int Step,int RankLimit){
  if(Actions<0||Step<3||Step>5||RankLimit<1||RankLimit>MaxRank)return {};
  const int Earned=Actions/Step>=MaxRank-1?MaxRank:1+Actions/Step;
  const int Current=Earned<RankLimit?Earned:RankLimit;
  const int Target=NextMasteryRank(Current);
  const int Required=Target>0?(Target-1)*Step:0;
  return {true,Current,Target,Required>Actions?Required-Actions:0,
   Target>RankLimit?Target-RankLimit:0,Earned-Current};
 }
 static_assert(MasteryRoadmap(15,5,1).TargetRank==4);
 static_assert(MasteryRoadmap(15,5,1).BankedRanks==3);
 static_assert(MasteryRoadmap(15,5,1).FoliosLeft==3);
 static_assert(MasteryRoadmap(15,5,1).ActionsLeft==0);
 static_assert(MasteryRoadmap(45,5,10).TargetRank==0);
 constexpr FRankPlan PlanNextMastery(int Id,int Actions,int Found){
  if(Id<0||Id>=TrackCount||Actions<0||Found<0)return {};
  return PlanRank(Id,Actions,Found,NextMasteryRank(Progress(Id,Actions,Found).Rank));
 }
 static_assert(PlanNextMastery(0,0,0).TargetRank==4);
 static_assert(PlanNextMastery(3,12,3).TargetRank==7);
 static_assert(PlanNextMastery(3,24,6).TargetRank==10);
 static_assert(!PlanNextMastery(3,36,9).Valid);
 // Plan toward the next mastery when its folios are already recovered.
 // Otherwise stop at the next bankable rank; do not encourage excess spending.
 constexpr int MasteryTrainingTarget(int Id,int Actions,int Found){
  const auto Plan=PlanNextMastery(Id,Actions,Found);
  if(!Plan.Valid)return 0;
  return Plan.MissingFolios==0?Plan.MissingActions:NextTrainingTarget(Id,Actions,Found);
 }
 static_assert(MasteryTrainingTarget(3,0,3)==12);
 static_assert(MasteryTrainingTarget(3,10,3)==2);
 static_assert(MasteryTrainingTarget(3,0,0)==4);
 static_assert(MasteryTrainingTarget(3,4,0)==0);
 static_assert(MasteryTrainingTarget(3,36,9)==0);
 static_assert(Progress(0,2).Remaining==1);
 static_assert(Progress(0,3).Rank==2);
 static_assert(Progress(6,35).Remaining==1);
 static_assert(Progress(6,36).Maxed());
}
