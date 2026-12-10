// Compile-time and runtime policy checks, no Unreal Engine dependencies.
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallQuestXP.h"
#include <cassert>
#include <iostream>
#include <limits>
using MoonfallQuestXP::Reward;
static_assert(Reward(10,1) == 42, "Intro contract must award XP.");
static_assert(Reward(25,1) == 72, "Harder contract grants more XP.");
static_assert(Reward(10,25) == 90, "Higher-level character gains more XP.");
static_assert(Reward(25,50) == 190, "Both axes affect XP.");
static_assert(Reward(25,99) == 386, "Late-game XP stays bounded.");
static_assert(Reward(30,99) == 396, "No out-of-range reward.");
static_assert(Reward(10,100) == 0, "Maximum-level characters do not gain XP.");
static_assert(Reward(0,10) == 0, "Invalid cost cannot earn XP.");
static_assert(Reward(31,10) == 0, "Invalid cost cannot earn XP.");
static_assert(Reward(10,0) == 0, "Invalid level cannot earn XP.");
static_assert(Reward(10,-1) == 0, "Invalid level cannot earn XP.");
constexpr bool SameText(const char* A, const char* B) {
 while (*A && *B) {
  if (*A != *B) return false;
  ++A; ++B;
 }
 return *A == *B;
}
static_assert(SameText(MoonfallQuestXP::RankName(10), "APPRENTICE"));
static_assert(SameText(MoonfallQuestXP::RankName(15), "ADVENTURER"));
static_assert(SameText(MoonfallQuestXP::RankName(20), "VETERAN"));
static_assert(SameText(MoonfallQuestXP::RankName(25), "MASTER"));
static_assert(SameText(MoonfallQuestXP::RankName(0), "INVALID"));
static_assert(MoonfallQuestXP::Preview(10,1,90,100).RewardXP == 42);
static_assert(MoonfallQuestXP::Preview(10,1,90,100).FinalLevel == 2);
static_assert(MoonfallQuestXP::Preview(10,1,90,100).LevelsGained == 1);
static_assert(MoonfallQuestXP::Preview(10,1,90,100).RemainingXP == 32);
static_assert(MoonfallQuestXP::Preview(10,1,90,100).NextLevelXP == 155);
static_assert(MoonfallQuestXP::Preview(25,1,0,100).RemainingXP == 72);
static_assert(MoonfallQuestXP::Preview(25,2,145,155).FinalLevel == 3);
static_assert(MoonfallQuestXP::Preview(25,2,145,155).RemainingXP == 64);
static_assert(MoonfallQuestXP::Preview(25,99,5480,5490).FinalLevel == 100);
static_assert(MoonfallQuestXP::Preview(25,99,5480,5490).RemainingXP == 0);
static_assert(MoonfallQuestXP::Preview(25,100,0,0).RewardXP == 0);
static_assert(MoonfallQuestXP::Preview(25,0,0,100).RewardXP == 0);
static_assert(MoonfallQuestXP::PreviewDungeonDiscovery(1,0,100).FinalLevel == 2);
static_assert(MoonfallQuestXP::PreviewDungeonDiscovery(1,0,100).RemainingXP == 0);
static_assert(MoonfallQuestXP::PreviewDungeonDiscovery(2,0,155).RemainingXP == 100);
static_assert(MoonfallQuestXP::PreviewDungeonDiscovery(99,5480,5490).FinalLevel == 100);
static_assert(MoonfallQuestXP::PreviewDungeonDiscovery(99,5480,5490).RemainingXP == 0);
static_assert(MoonfallQuestXP::PreviewDungeonDiscovery(100,0,5545).RewardXP == 0);
static_assert(Reward(25,40)==150&&Reward(25,41)==154);
static_assert(MoonfallQuestXP::DiscoveryReward(20)==100);
static_assert(MoonfallQuestXP::DiscoveryReward(21)==102);
static_assert(MoonfallQuestXP::DiscoveryReward(99)==258);
static_assert(MoonfallQuestXP::DiscoveryReward(100)==0);
int main() {
 for(int L=1;L<100;++L) {
  const int XP=MoonfallQuestXP::DiscoveryReward(L);
  assert(XP>=100&&XP<=258);
  if(L>1)assert(XP>=MoonfallQuestXP::DiscoveryReward(L-1));
 }
 // The runtime rejects corrupt ledgers rather than projecting advancement.
 const auto Corrupt=MoonfallQuestXP::Preview(10,1,std::numeric_limits<int>::max(),100);
 assert(Corrupt.FinalLevel==1&&Corrupt.RewardXP==0);
 for(int Level=1;Level<100;++Level){
  const int Next=100+(Level-1)*55;
  for(int XP:{0,Next-1,Next,1000000}){
   assert(MoonfallQuestXP::PreviewGain(42,Level,XP,Next-1).RewardXP==0);
   assert(MoonfallQuestXP::PreviewGain(42,Level,XP,Next+1).RewardXP==0);
   assert(MoonfallQuestXP::PreviewGain(42,Level,1000001,Next).RewardXP==0);
   for(int Gain:{1,100000,100001,std::numeric_limits<int>::max()}){
    const auto P=MoonfallQuestXP::PreviewGain(Gain,Level,XP,Next);
    const int Granted=Gain>100000?100000:Gain;
    int L=Level,Remaining=XP+Granted>1000000?1000000:XP+Granted,Threshold=Next;
    while(L<100&&Remaining>=Threshold){
     Remaining-=Threshold;++L;Threshold=100+(L-1)*55;
    }
    if(L==100)Remaining=0;
    assert(P.RewardXP==Granted&&P.FinalLevel==L&&P.RemainingXP==Remaining);
    assert(P.LevelsGained==L-Level&&P.NextLevelXP==(L==100?0:Threshold));
   }
  }
 }
 for (int level=1;level<100;++level) {
  for (int cost=1;cost<=30;++cost) {
   const int xp=Reward(cost,level);
   assert(xp>0 && xp<=400);
   if(cost>1)assert(xp>Reward(cost-1,level));
   if(level>1)assert(xp>Reward(cost,level-1));
   const int next = 100 + (level-1)*55;
   for (int initial : {0, next-1, next, next+1, 999999, 1000000}) {
    const auto got=MoonfallQuestXP::Preview(cost,level,initial,next);
    int expectedLevel=level, expectedXP=initial + xp;
    if(expectedXP>1000000) expectedXP=1000000;
    int expectedNext=next;
    while(expectedXP>=expectedNext && expectedLevel<100) {
     expectedXP-=expectedNext;
     ++expectedLevel;
     expectedNext=100+(expectedLevel-1)*55;
    }
    if(expectedLevel>=100)expectedXP=0;
    assert(got.RewardXP==xp);
    assert(got.FinalLevel==expectedLevel);
    assert(got.LevelsGained==expectedLevel-level);
    assert(got.RemainingXP==expectedXP);
    assert(got.NextLevelXP==(expectedLevel>=100?0:expectedNext));
   }
  }
 }
 std::cout<<"Resident quest XP policy passed\n";
}
