#pragma once
#include "MoonfallLivingSimulation.h"
#include "MoonfallJourneyRewardPolicy.h"
// Residual lunar surges amplify direct hostile magic in the affected region.
// No changes to mana, cooldown, healing, critical rolls, or save state.
namespace MoonfallLunarCombat {
constexpr int FavoredSchool(int Region){
 return Region==0?0:Region==1?5:Region==2?2:Region==3?4:Region==4?1:Region==5?2:-1;
}
constexpr float DirectMultiplier(int Region,int TargetRegion,int Phase,int School,bool Eligible){
 if(!Eligible||Region!=TargetRegion||School<0||School>=6||School==3||
    !MoonfallLivingSimulation::LunarSurgeActive(Region,Phase))return 1.f;
 return FavoredSchool(Region)==School?1.10f:1.05f;
}
// A witnessed surge or a regional dungeon victory supplies the lore.
// The boss route remains available after the Journey exploration cap.
constexpr bool KnowsRegion(const MoonfallJourney::FProgress& Progress,
 std::uint32_t Defeated,int Region){
 if(Region<0||Region>=6||!MoonfallJourney::Valid(Progress)||(Defeated&~((1u<<30)-1u)))return false;
 if(Defeated&(31u<<(Region*5)))return true;
 for(unsigned I=0;I<Progress.Counts[1];++I)
  if(Progress.CompletionIds[1][I]==static_cast<std::uint64_t>(95+Region))return true;
 return false;
}
constexpr bool LearnedSchool(const MoonfallJourney::FProgress& Progress,
 std::uint32_t Defeated,int School,int Rank){
 if(School<0||School>=6||School==3||Rank<4||Rank>10)return false;
 for(int R=0;R<6;++R)
  if(FavoredSchool(R)==School&&KnowsRegion(Progress,Defeated,R))return true;
 return false;
}
constexpr float LearnedMultiplier(int Region,int TargetRegion,int School,bool Eligible,bool Learned){
 return Eligible&&Learned&&Region>=0&&Region<6&&Region==TargetRegion&&FavoredSchool(Region)==School?1.03f:1.f;
}
constexpr bool ValidLearnedArcana(){
 MoonfallJourney::FProgress P{};
 if(LearnedSchool(P,0,0,4)||!LearnedSchool(P,1u,0,4)||LearnedSchool(P,1u,0,3))return false;
 if(!MoonfallJourney::Record(P,MoonfallJourney::ETrack::Exploration,96))return false;
 return LearnedSchool(P,0,5,4)&&!LearnedSchool(P,0,3,10)
  &&LearnedMultiplier(1,1,5,true,true)==1.03f
  &&LearnedMultiplier(1,2,5,true,true)==1.f
  &&LearnedMultiplier(1,1,5,false,true)==1.f
  &&LearnedMultiplier(1,1,5,true,false)==1.f;
}
static_assert(ValidLearnedArcana(),"Lunar arcana must be earned and region bounded");
// Ascension uses the same earned lore and mastery as lunar arcana, with
// a broader three-region knowledge gate. No new cooldown or save state.
constexpr bool AscensionLearned(const MoonfallJourney::FProgress& P,
 std::uint32_t Defeated,int School,int Rank){
 if(!LearnedSchool(P,Defeated,School,Rank))return false;
 int Count=0;
 for(int R=0;R<6;++R)if(KnowsRegion(P,Defeated,R))++Count;
 return Count>=3;
}
constexpr float AscensionMultiplier(int Region,int TargetRegion,int Phase,bool Eligible,bool Learned){
 return Eligible&&Learned&&Region==TargetRegion&&MoonfallLivingSimulation::LunarSurgeActive(Region,Phase)?1.08f:1.f;
}
static_assert(!AscensionLearned({},1u,0,4)&&AscensionLearned({},1u|32u|1024u,0,4));
static_assert(!AscensionLearned({},1u|32u|1024u,0,3));
static_assert(AscensionMultiplier(0,0,11,true,true)==1.08f);
static_assert(AscensionMultiplier(0,1,11,true,true)==1.f&&AscensionMultiplier(0,0,12,true,true)==1.f);
static_assert(AscensionMultiplier(0,0,11,false,true)==1.f&&AscensionMultiplier(0,0,11,true,false)==1.f);
constexpr bool ValidResonance(){
 for(int R=0;R<6;++R)for(int S=0;S<6;++S){
  const int Phase=R*12+11;
  const float Expected=S==3?1.f:S==FavoredSchool(R)?1.10f:1.05f;
  if(DirectMultiplier(R,R,Phase,S,true)!=Expected||
     DirectMultiplier(R,R,Phase-1,S,true)!=1.f||
     DirectMultiplier(R,(R+1)%6,Phase,S,true)!=1.f||
     DirectMultiplier(R,R,Phase,S,false)!=1.f)return false;
 }
 return DirectMultiplier(-1,-1,11,0,true)==1.f&&DirectMultiplier(0,0,11,6,true)==1.f;
}
static_assert(ValidResonance(),"Bounded regional hostile magic bonuses");
}
