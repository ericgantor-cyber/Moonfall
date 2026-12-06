"""Engine-free region weather, encounter and citizen schedule policy tests."""
from pathlib import Path
import shutil, subprocess, tempfile, unittest
SRC=Path(__file__).resolve().parents[1]/"MoonfallUnreal"/"Source"/"MoonfallUnreal"
class LivingWorldPolicyTests(unittest.TestCase):
    def test_crossroads_innkeeper_character_isolated(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        header=(SRC/"MoonfallArena.h").read_text()
        loop=arena.split("for (const FResident& Resident : Residents)",1)[1].split("const int32 Count",1)[0]
        self.assertIn("TSubclassOf<AMoonfallWorldNPC> CrossroadsInnkeeperClass;",header)
        self.assertIn('const bool bInnkeeper=FName(Resident.Role)==FName(TEXT("Innkeeper"));',loop)
        self.assertIn("if(bInnkeeper && CrossroadsInnkeeperClass",loop)
        self.assertIn("CLASS_Abstract",loop)
        self.assertIn("ResidentClass=AMoonfallWorldNPC::StaticClass();",loop)
        self.assertIn("SpawnActorDeferred<AMoonfallWorldNPC>(ResidentClass,ResidentTransform)",loop)
        for field in ("ResidentId", "RaceId", "FactionId", "SettlementId", "SocialRole"):
            self.assertLess(loop.index("Person->"+field),loop.index("Person->FinishSpawning(ResidentTransform)"))
        self.assertIn("if(bInnkeeper) {",loop)


    def test_compiled_six_region_rules(self):
        compiler=shutil.which("g++") or shutil.which("clang++")
        if not compiler:self.skipTest("C++17 compiler unavailable")
        code=r'''
#include "MoonfallLivingSimulation.h"
#include "MoonfallPackTactics.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallRoadLandmarks.h"
#include <cassert>
#include <initializer_list>
#include <limits>
using namespace MoonfallLivingSimulation;
int main(){
 for(int hp=1;hp<=100;++hp){
  for(int damage=1;damage<=125;++damage){
   assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(float(hp),float(damage),true)==hp);
   assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(float(hp),float(damage),false)==(damage>=hp?0.f:float(hp-damage)));
  }
 }
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(0.f,25.f,false)==0.f);
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(50.f,-1.f,false)==50.f);
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(50.f,std::numeric_limits<float>::infinity(),false)==50.f);
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(50.f,std::numeric_limits<float>::quiet_NaN(),false)==50.f);
 // All 32 combinations of the five essential-service/quest flags.
 for(unsigned flags=0;flags<32;++flags){
  const bool protectedRole=MoonfallWorldPolicy::ProtectedResident(
   (flags&1u)!=0,(flags&2u)!=0,(flags&4u)!=0,(flags&8u)!=0,(flags&16u)!=0);
  assert(protectedRole==(flags!=0));
  for(int score=-1000;score<=1000;score+=100){
   const int expected=protectedRole?score:MoonfallWorldPolicy::ClampAlignment(score-25);
   assert(MoonfallWorldPolicy::AlignmentAfterResidentKill(score,true,protectedRole,false,25)==expected);
  }
 }
 assert(!ValidCelestialWait(0)&&!ValidCelestialWait(25));
 for(int Hours=1;Hours<=24;++Hours){
  assert(ValidCelestialWait(Hours));
  assert(WaitCelestialClock(7100.0,Hours)==std::fmod(7100.0+Hours*300.0,CelestialDaySeconds));
 }
 assert(WaitCelestialClock(123.0,24)==123.0);
 assert(WaitCelestialClock(123.0,0)==123.0);
 assert(WaitCelestialClock(-1.0,1)==-1.0);
 assert(ValidCelestialSave(-1.0)&&ValidCelestialSave(0.0)&&ValidCelestialSave(7199.9));
 assert(!ValidCelestialSave(-2.0)&&!ValidCelestialSave(7200.0));
 assert(!ValidCelestialSave(std::numeric_limits<double>::quiet_NaN()));
 assert(!ValidCelestialSave(std::numeric_limits<double>::infinity()));
 assert(AdvanceCelestialClock(7199.0,10.0,12.0)==1.0);
 assert(AdvanceCelestialClock(-1.0,10.0,15.0)==5.0);
 assert(AdvanceCelestialClock(125.0,10.0,9.0)==125.0);
 assert(AdvanceCelestialClock(125.0,10.0,std::numeric_limits<double>::infinity())==125.0);
 assert(CelestialLightBucket(0)==0&&CelestialLightBucket(1439)==143);
 assert(GlobalCelestialLightScale(72)==1.f&&GlobalCelestialLightScale(0)>=0.29f);
 for(int Bucket=0;Bucket<144;++Bucket){
  const float Scale=GlobalCelestialLightScale(Bucket);
  assert(Scale>=0.29f&&Scale<=1.f);
  if(Bucket<72)assert(Scale<=GlobalCelestialLightScale(Bucket+1));
  if(Bucket>72)assert(Scale<=GlobalCelestialLightScale(Bucket-1));
 }
 assert(CelestialMinute(0.0)==720&&CelestialMinute(3600.0)==0);
 assert(CelestialMinute(7200.0)==720&&CelestialMinute(7205.0)==721);
 assert(CelestialMinute(-1.0)==720);
 assert(CelestialMinute(std::numeric_limits<double>::infinity())==720);
 assert(CelestialMinute(std::numeric_limits<double>::quiet_NaN())==720);
 for(int Minute=0;Minute<1440;++Minute){
  assert(CelestialHour(Minute)==Minute/60);
  const float Scale=RegionalCelestialLightScale(CelestialHour(Minute));
  assert(Scale>=0.69f&&Scale<=1.f);
 }
 assert(RegionalCelestialLightScale(12)==1.f);
 assert(RegionalCelestialLightScale(0)<RegionalCelestialLightScale(6));
 assert(RegionalCelestialLightScale(-1)==1.f&&RegionalCelestialLightScale(24)==1.f);
 assert(MoonfallPackTactics::RoleForBossMinion(0)==MoonfallPackTactics::CombatRole::Vanguard);
 assert(MoonfallPackTactics::IsCasterRole(MoonfallPackTactics::RoleForBossMinion(1)));
 assert(MoonfallPackTactics::RoleForEncounterSlot(1,false)==MoonfallPackTactics::CombatRole::Ranged);
 assert(MoonfallPackTactics::RoleForEncounterSlot(1,true)==MoonfallPackTactics::CombatRole::PackLeader);
 assert(MoonfallPackTactics::RangedRepositionMode(279)==-1);
 assert(MoonfallPackTactics::RangedRepositionMode(390)==0);
 assert(MoonfallPackTactics::RangedRepositionMode(521)==1);
 assert(MoonfallPackTactics::RangedProjectileWindup(true)>MoonfallPackTactics::RangedProjectileWindup(false));
 for(unsigned int id=0;id<32;++id){
  assert(MoonfallPackTactics::ApproachLaneIndex(id)==id%8u);
  assert(MoonfallPackTactics::ApproachLaneDistance(id)>=70.f&&MoonfallPackTactics::ApproachLaneDistance(id)<=145.f);
  assert(MoonfallPackTactics::AttackSlotDelay(99,id)==MoonfallPackTactics::AttackSlotDelay(2,id));
 }
 assert(!MoonfallPackTactics::ShouldYieldAttackSlot(0));
 assert(MoonfallPackTactics::ShouldYieldAttackSlot(1));
 assert(MoonfallPackTactics::YieldRepositionStep(140,145,0.1f,true)==18.f);
 assert(MoonfallPackTactics::YieldRepositionStep(50,145,0.1f,true)==0.f);
 assert(MoonfallPackTactics::YieldRepositionStep(140,145,0.1f,false)==0.f);
 assert(MoonfallPackTactics::YieldRepositionStep(std::numeric_limits<double>::infinity(),145,0.1f,true)==0.f);
 assert(MoonfallWorldPolicy::FreshCompanionThreat(12,10,1,350.0*350.0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12.01,10,1,0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(9,10,1,0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12,10,0,0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12,10,1,350.0*350.0+1));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12,10,std::numeric_limits<float>::quiet_NaN(),0));
 for(int hp=0;hp<=100;++hp)assert(MoonfallWorldPolicy::CanCompanionSupportOffensively(float(hp))==(hp>25));
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,0,0.2)==24);
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,24,0.2)==48);
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,60,0.5)==24);
 assert(MoonfallWorldPolicy::FollowerStepBudget(40,60,0.2)==20);
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,0,0.2,101)==0);
 assert(MoonfallWorldPolicy::CompanionTravelFormation(10000,0,true,false));
 assert(!MoonfallWorldPolicy::CompanionTravelFormation(10000,0,false,false));
 assert(!MoonfallWorldPolicy::CompanionTravelFormation(250000,0,true,true));
 assert(MoonfallWorldPolicy::CompanionTravelStepCap(550,900*900)==100);
 for(int score=-1000;score<=1000;++score){
  const int stage=MoonfallWorldPolicy::AlignmentAdornmentStage(score);
  const int expectedStage=score<=-900?-2:score<=-750?-1:score>=900?2:score>=750?1:0;
  assert(stage==expectedStage);
  const float cue=MoonfallWorldPolicy::SeraphFinisherEnvelope((score+1000)/2000.f,false);
  assert(cue>=0.f&&cue<=1.00001f);
  assert(MoonfallWorldPolicy::SeraphFinisherEnvelope((score+1000)/2000.f,true)==0.f);
  assert(stage==-MoonfallWorldPolicy::AlignmentAdornmentStage(-score));
  using Memory=MoonfallWorldPolicy::ResidentMemory;
  using Mood=MoonfallWorldPolicy::Mood;
  using Choice=MoonfallWorldPolicy::MoralityChoice;
  const auto threat=MoonfallWorldPolicy::ResolveResidentMemory(static_cast<int>(Choice::Cruelty),true);
  assert(threat==Memory::ThreatenedButHelped);
  assert(MoonfallWorldPolicy::ApplyMoralityMood(MoonfallWorldPolicy::ApplyResidentMemoryMood(Mood::Calm,threat),score,false)==Mood::Wary);
  const auto help=MoonfallWorldPolicy::ResolveResidentMemory(static_cast<int>(Choice::Generosity),false);
  assert(help==Memory::Supplies);
  assert(MoonfallWorldPolicy::ApplyMoralityMood(MoonfallWorldPolicy::ApplyResidentMemoryMood(Mood::Calm,help),score,false)==Mood::Warm);
  assert(MoonfallWorldPolicy::ApplyResidentMemoryMood(Mood::Vigilant,help)==Mood::Vigilant);
  using Welfare=MoonfallWorldPolicy::SettlementWelfare;
  const auto local=MoonfallWorldPolicy::SettlementDeedWeight(static_cast<int>(Choice::ProtectSettlement),true);
  assert(local==4&&MoonfallWorldPolicy::WelfareForDeeds(local)==Welfare::Recovering);
  assert(MoonfallWorldPolicy::WelfareForDeeds(local+local)==Welfare::Thriving);
  assert(MoonfallWorldPolicy::WelfareForDeeds(-6)==Welfare::Distressed);
  assert(MoonfallWorldPolicy::WelfareForDeeds(-3)==Welfare::Strained);
  assert(MoonfallWorldPolicy::WelfareForDeeds(0)==Welfare::Stable);
  assert(MoonfallWorldPolicy::WelfarePillarScale(Welfare::Stable)==1.f);
  assert(MoonfallWorldPolicy::WelfarePillarScale(Welfare::Distressed)<MoonfallWorldPolicy::WelfarePillarScale(Welfare::Strained));
  assert(MoonfallWorldPolicy::WelfarePillarScale(Welfare::Recovering)<MoonfallWorldPolicy::WelfarePillarScale(Welfare::Thriving));
  for(int outcome=-1;outcome<=10;++outcome){
   const int weight=MoonfallWorldPolicy::SettlementDeedWeight(outcome,false);
   assert(weight>=-3&&weight<=3);
   assert(MoonfallWorldPolicy::SettlementDeedWeight(outcome,true)==weight+1);
  }
  const auto unchanged=MoonfallWorldPolicy::PreviewAlignmentTransition(score,score);
  assert(!unchanged.RankChanged&&!unchanged.WingsGained&&!unchanged.WingsLost&&!unchanged.CrownGained&&!unchanged.CrownLost);
  if(score<1000){
   const auto forward=MoonfallWorldPolicy::PreviewAlignmentTransition(score,score+1);
   const auto back=MoonfallWorldPolicy::PreviewAlignmentTransition(score+1,score);
   assert(forward.WingsGained==back.WingsLost&&forward.WingsLost==back.WingsGained);
   assert(forward.CrownGained==back.CrownLost&&forward.CrownLost==back.CrownGained);
   assert(forward.RankChanged==back.RankChanged);
  }
  const auto seraph=MoonfallWorldPolicy::SeraphVisuals(score,false,false,false);
  const auto active=MoonfallWorldPolicy::SeraphVisuals(score,true,true,false);
  const auto reduced=MoonfallWorldPolicy::SeraphVisuals(score,true,true,true);
  assert(seraph.WingSpread>=0.f&&seraph.WingSpread<=1.31f);
  assert(active.WingSpread>=seraph.WingSpread&&active.WingSpread<=1.51f);
  assert(reduced.WingSpread==seraph.WingSpread&&reduced.CrownIntensity==seraph.CrownIntensity);
  assert(active.CrownIntensity>=seraph.CrownIntensity&&active.CrownIntensity<=750.f);
  assert((seraph.WingSpread>0.f)==(score>=750));
  assert((seraph.CrownIntensity>0.f)==(score>=900));
  assert(seraph.Radiance>=0.f&&seraph.Radiance<=1.f);
  const int next=MoonfallWorldPolicy::NextAlignmentMilestone(score);
  assert(next>=-1000&&next<=1000);
  assert(score<0?next<=score:next>=score);
  if(score>750){
   const auto previous=MoonfallWorldPolicy::SeraphVisuals(score-1,false,false,false);
   assert(seraph.WingSpread>=previous.WingSpread&&seraph.CrownIntensity>=previous.CrownIntensity);
  }
  const auto v=MoonfallWorldPolicy::AlignmentVisuals(score);
  const auto mirror=MoonfallWorldPolicy::AlignmentVisuals(-score);
  assert(v.Radiance==mirror.Corruption&&v.Angelic==mirror.Demonic);
  assert(v.Radiance>=0.f&&v.Radiance<=1.f&&v.Corruption>=0.f&&v.Corruption<=1.f);
  assert(v.Radiance==0.f||v.Corruption==0.f);
  const int magnitude=score<0?-score:score;
  const float strength=MoonfallWorldPolicy::AlignmentOverlayStrength(score);
  assert(strength>=0.f&&strength<=1.f);
  assert((strength==0.f)==(magnitude<100));
  assert(v.Radiance==(score>0?strength:0.f));
  assert(v.Corruption==(score<0?strength:0.f));
  assert((v.Angelic>0.f)==(score>=750));
  assert((v.Demonic>0.f)==(score<=-750));
  if(magnitude<1000)
   assert(MoonfallWorldPolicy::AlignmentOverlayStrength(magnitude+1)>=strength);
  if(magnitude>0)
   assert(MoonfallWorldPolicy::AlignmentOverlayStrength(magnitude-1)<=strength);

  assert(MoonfallWorldPolicy::AlignmentAfterDeed(score,0,true)==score);
  assert(MoonfallWorldPolicy::AlignmentAfterResidentKill(score,true,true,false,25)==score);
 }
 using MR=MoonfallWorldPolicy::MoralityRank;
 for(int score=-1000;score<=1000;++score){
  const MR expected=score<=-900?MR::Abyssal:score<=-750?MR::Demonic:score<=-500?MR::Fallen:
      score<=-250?MR::Corrupted:score<=-100?MR::Awakening:
      score<100?MR::Neutral:score<250?MR::Awakening:
      score<500?MR::Virtuous:score<750?MR::Ascendant:score<900?MR::Divine:MR::Celestial;
  assert(MoonfallWorldPolicy::RankForAlignment(score)==expected);
 }
 // Every rank is reachable and extreme titles reverse when alignment recedes.
 bool reached[10]={};
 for(int score=-1000;score<=1000;++score){
  const int rank=static_cast<int>(MoonfallWorldPolicy::RankForAlignment(score));
  assert(rank>=0&&rank<10);
  reached[rank]=true;
 }
 for(bool present:reached)assert(present);
 assert(MoonfallWorldPolicy::RankForAlignment(MoonfallWorldPolicy::AlignmentAfterDeed(900,-1,true))==MR::Divine);
 assert(MoonfallWorldPolicy::RankForAlignment(MoonfallWorldPolicy::AlignmentAfterDeed(-900,1,true))==MR::Demonic);
 assert(MoonfallWorldPolicy::RankForAlignment(std::numeric_limits<int>::min())==MR::Abyssal);
 assert(MoonfallWorldPolicy::RankForAlignment(std::numeric_limits<int>::max())==MR::Celestial);
 // Exhaustively cover every valid alignment with boundary and extreme deltas.
 for(int score=-1000;score<=1000;++score){
  for(int delta : {std::numeric_limits<int>::min(),-2001,-2000,-1500,-1001,-1000,-25,-1,0,1,25,1000,1001,1500,2000,2001,std::numeric_limits<int>::max()}){
   const long long sum=static_cast<long long>(score)+delta;
   const int expected=sum<-1000?-1000:sum>1000?1000:static_cast<int>(sum);
   assert(MoonfallWorldPolicy::AlignmentAfterDeed(score,delta,true)==expected);
   assert(MoonfallWorldPolicy::AlignmentAfterDeed(score,delta,false)==score);
  }
 }
 using MC=MoonfallWorldPolicy::MoralityChoice;
 for(int score=-1000;score<=1000;++score){
  const int gift=MoonfallWorldPolicy::AlignmentAfterChoice(score,MC::Generosity,true,false)-score;
  const int threat=MoonfallWorldPolicy::AlignmentAfterChoice(score,MC::Cruelty,true,false)-score;
  assert(gift==(score>990?1000-score:10));
  assert(threat==(score<-975?-1000-score:-25));
 }
 // Every dialogue row shares the same bounded preview and outcome policy.
 const int costs[]={5,0,0,15,30,0},weights[]={10,0,-25,20,35,-30},bonds[]={3,0,-10,6,10,-15},reps[]={1,0,-3,3,6,-5};
 for(int row=0;row<MoonfallWorldPolicy::ResidentMoralDecisionCount;++row){
  const auto d=MoonfallWorldPolicy::ResidentMoralDecisionFor(row);
  assert(d.Cost==costs[row]&&d.BondDelta==bonds[row]&&d.FactionDelta==reps[row]);
  for(int score=-1000;score<=1000;++score){
   assert(MoonfallWorldPolicy::AlignmentAfterChoice(score,d.Outcome,true,false)==MoonfallWorldPolicy::ClampAlignment(score+weights[row]));
   assert(MoonfallWorldPolicy::AlignmentAfterChoice(score,d.Outcome,false,false)==score);
   assert(MoonfallWorldPolicy::AlignmentAfterChoice(score,d.Outcome,true,true)==score);
  }
  for(int bond=-100;bond<=100;++bond){
   const int sum=bond+bonds[row];
   assert(MoonfallWorldPolicy::ResidentMoralBondAfter(bond,row)==(sum<-100?-100:sum>100?100:sum));
   const int repSum=bond+reps[row];
   assert(MoonfallWorldPolicy::ResidentMoralFactionAfter(bond,row)==(repSum<-100?-100:repSum>100?100:repSum));
  }
 }
 assert(MoonfallWorldPolicy::AlignmentAfterDeed(0,std::numeric_limits<int>::max(),true)==1000);
 assert(MoonfallWorldPolicy::AlignmentAfterDeed(0,std::numeric_limits<int>::min(),true)==-1000);
 assert(MoonfallWorldPolicy::NewsPriority(56,true,30)>MoonfallWorldPolicy::NewsPriority(75,false,180));
 assert(MoonfallWorldPolicy::NewsPriority(55,true,180)==55);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,29.9)==75);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,0)==0);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,std::numeric_limits<double>::infinity())==0);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,std::numeric_limits<double>::quiet_NaN())==0);
 assert(MoonfallWorldPolicy::NewsPriority(101,true,180)==0);
 for(int danger=0;danger<=100;++danger){
  assert(RegionalAllowsSocial(danger)==(danger<65));
  assert((RegionalRoutine(ERole::Guard,danger,true)==ERegionalRoutine::GuardWatch)==(danger>=35));
  assert((RegionalRoutine(ERole::Citizen,danger,true)==ERegionalRoutine::ReturnHome)==(danger>=65));
  assert(RegionalRoutine(ERole::Merchant,danger,false)==ERegionalRoutine::Normal);
  assert(RegionalRoutine(ERole::Merchant,danger,true)==(danger>=35?ERegionalRoutine::CautiousWork:ERegionalRoutine::Normal));
  assert(RegionalRoutine(ERole::Scout,danger,true)==(danger>=35?ERegionalRoutine::CautiousWork:ERegionalRoutine::Normal));
  assert(RegionalRoutine(ERole::Citizen,danger,true)==(danger>=65?ERegionalRoutine::ReturnHome:danger>=35?ERegionalRoutine::CautiousWork:ERegionalRoutine::Normal));
  assert(ReactiveEncounter(EEvent::Dispute,EWeather::Clear,danger,0)==(danger>=35?EEvent::Patrol:EEvent::Dispute));
  assert(ReactiveEncounter(EEvent::Dispute,EWeather::Storm,danger,0)==EEvent::Rescue);
 }
 assert(RegionalRoutineStepLimit(ERegionalRoutine::CautiousWork)==16.f);
 assert(RegionalRoutineStepLimit(ERegionalRoutine::GuardWatch)==32.f);
 assert(RegionalAllowsSocial(-1)&&RegionalAllowsSocial(101));
 assert(MoonfallRoadLandmarks::AllLandmarksSafe());
 assert(MoonfallRoadLandmarks::ArtProfilesSafe());
 static_assert(sizeof(MoonfallRoadLandmarks::ArtProfiles)/sizeof(MoonfallRoadLandmarks::ArtProfiles[0])==6);
 assert(MoonfallRoadLandmarks::ClearDungeonFootprint(-675.f));
 assert(!MoonfallRoadLandmarks::ClearDungeonFootprint(-1350.f));
 // Test direction in the middle of a region, not on the X=0 border.
 assert(RoadEncounterOffset(2500.f,-150.f)==-600.f);
 assert(RoadEncounterOffset(2500.f,150.f)==600.f);
 assert(RoadEncounterOffset(2500.f,0.f)==600.f);
 assert(RoadEncounterOffset(0.f,-150.f)==600.f);
 // Direction reverses at a border instead of discarding the encounter.
 assert(RoadEncounterOffset(-13520.f,150.f)==-600.f);
 assert(RoadEncounterOffset(-20240.f,-150.f)==600.f);
 assert(RoadEncounterOffset(20240.f,150.f)==-600.f);
 assert(RoadEncounterOffset(20250.f,0.f)==0.f);
 assert(RoadEncounterOffset(std::numeric_limits<float>::quiet_NaN(),0.f)==0.f);
 assert(RoadEncounterOffset(0.f,std::numeric_limits<float>::infinity())==0.f);
 assert(PauseResidentMotion(true,false,false,false));
 assert(PauseResidentMotion(true,true,true,false));
 assert(PauseResidentMotion(true,true,false,true));
 assert(PauseResidentMotion(false,true,false,false));
 assert(!PauseResidentMotion(false,true,true,false));
 assert(!PauseResidentMotion(false,true,false,true));
 assert(!PauseResidentMotion(false,false,false,false));
 assert(ResidentWindowCount(0)==0);
 assert(ResidentWindowCount(1)==1);
 assert(ResidentWindowCount(19)==19);
 assert(ResidentWindowCount(20)==20);
 assert(ResidentWindowCount(21)==20);
 assert(ResidentWindowCount(80)==20);
 assert(ResidentWindowIndex(0,0,0)==-1);
 assert(ResidentWindowIndex(60,19,80)==79);
 assert(ResidentWindowIndex(60,20,80)==0);
 // Only 20 of 80 residents are nearby: each must respond every pulse.
 int nearbyVisits[80]={};
 int nextCursor=0;
 for (int pulse=0;pulse<4;++pulse) {
  int updates=0;
  nextCursor=ProcessNearbyResidents(nextCursor,80,
    [](int i){return i%4==0;},
    [&](int i){++nearbyVisits[i];++updates;});
  assert(updates==20);
 }
 for(int i=0;i<80;++i)assert(nearbyVisits[i]==(i%4==0?4:0));
 // Crowded settlement: 40 nearby NPCs share the 20-slot budget fairly.
 int crowdedVisits[80]={};
 nextCursor=0;
 for (int pulse=0;pulse<4;++pulse) {
  int updates=0;
  nextCursor=ProcessNearbyResidents(nextCursor,80,
    [](int i){return i<40;},
    [&](int i){++crowdedVisits[i];++updates;});
  assert(updates==20);
 }
 for(int i=0;i<80;++i)assert(crowdedVisits[i]==(i<40?2:0));
 // Full expanded hospitality registry: every resident receives a turn.
 int expandedVisits[ResidentRegistryBudget]={};
 nextCursor=0;
 for(int pulse=0;pulse<7;++pulse){
  int updates=0;
  nextCursor=ProcessNearbyResidents(nextCursor,ResidentRegistryBudget,
   [](int){return true;},[&](int i){++expandedVisits[i];++updates;});
  assert(updates==ResidentBudget);
 }
 for(int i=0;i<ResidentRegistryBudget;++i)assert(expandedVisits[i]>=1&&expandedVisits[i]<=2);
 // Sparse/empty/invalid registries must not run any routines or divide by 0.
 int calls=0;
 assert(ProcessNearbyResidents(17,0,
    [](int){return true;},[&](int){++calls;})==0);
 assert(ProcessNearbyResidents(0,80,
    [](int){return false;},[&](int){++calls;})==0);
 assert(calls==0);
 assert(RegionFromWorldX(-16875.f)==0);
 assert(RegionFromWorldX(0.f)==3);
 assert(RegionFromWorldX(16875.f)==5);
 assert(RegionFromWorldX(20250.f)==-1);
 assert(RegionFromWorldX(std::numeric_limits<float>::quiet_NaN())==-1);
 assert(ReactionFor(ERole::Guard,10.f)==EAlertReaction::HoldPost);
 assert(ReactionFor(ERole::Merchant,10.f)==EAlertReaction::SeekShelter);
 assert(ReactionFor(ERole::Citizen,84.f)==EAlertReaction::SeekShelter);
 assert(ReactionFor(ERole::Guard,85.f)==EAlertReaction::Normal);
 assert(ReactionFor(ERole::Citizen,-1.f)==EAlertReaction::Normal);
 assert(ReactionFor(ERole::Merchant,
     std::numeric_limits<float>::quiet_NaN())==EAlertReaction::Normal);
 assert(!ShouldRetireAmbient(99.f,100.f,false,false));
 assert(ShouldRetireAmbient(100.f,100.f,false,false));
 assert(!ShouldRetireAmbient(108.f,100.f,true,false));
 assert(!ShouldRetireAmbient(108.f,100.f,false,true));
 assert(ShouldRetireAmbient(108.f,100.f,false,false));
 assert(!ShouldRetireAmbient(
     std::numeric_limits<float>::quiet_NaN(),100.f,false,false));
 assert(!ShouldRetireAmbient(105.f,
     std::numeric_limits<float>::infinity(),false,false));
 assert(Phase(-1.f,360.f)==0);
 assert(Phase(std::numeric_limits<float>::infinity(),360.f)==0);
 assert(WeatherFor(4,0)==EWeather::Snow||WeatherFor(4,0)==EWeather::Fog);
 assert(ActivityFor(ERole::Merchant,0,EWeather::Storm)==EActivity::Shelter);
 assert(ActivityFor(ERole::Guard,3,EWeather::Rain)==EActivity::Patrol);
 assert(ActivityFor(ERole::Scout,0,EWeather::Clear)==EActivity::Travel);
 assert(!MayEncounter(2,true,true,false,false));
 assert(!MayEncounter(2,false,true,true,false));
 assert(!MayEncounter(2,false,true,false,true));
 assert(MayEncounter(2,false,true,false,false));
 for(int i=0;i<6;++i)for(int j=0;j<10;++j){
  const auto event=EncounterFor(i,j);
  assert(static_cast<int>(event)>=0&&static_cast<int>(event)<=4);
  const auto severe=EncounterForWeather(i,j,EWeather::Storm);
  assert(severe==EEvent::Patrol||severe==EEvent::Rescue);
  assert(EncounterForWeather(i,j,EWeather::Clear)==event);
 }
 return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            source=Path(d)/"sim.cpp";exe=Path(d)/"sim"
            source.write_text(code)
            compiled = subprocess.run([compiler,"-std=c++17","-Wall","-Wextra","-Werror","-I",str(SRC),str(source),"-o",str(exe)],capture_output=True,text=True)
            self.assertEqual(compiled.returncode,0,compiled.stdout+"\n"+compiled.stderr)
            subprocess.run([str(exe)],check=True)
    def test_morality_reactions_preserve_social_authority(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split("bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertLess(mood.index("ResolveMood("),mood.index("ApplyMoralityMood(BaseMood,"))
        self.assertIn("Hero->GetMoralityAlignment()",mood)
        self.assertIn("if(existing!=Mood::Calm)return existing;",policy)
        self.assertNotIn("SetTimer(",mood)
        self.assertNotIn("ChangeFactionReputation(",mood)

    def test_alignment_acknowledgement_preserves_contracts_and_warnings(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split("bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        reaction=talk.split("// Alignment acknowledgement supplements quest instructions",1)[1].split("LastSpokenLine = Reaction;",1)[0]
        self.assertIn('!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Neutral")',reaction)
        self.assertIn("Bond>-15&&Bond<15",reaction)
        self.assertEqual(talk.count("bWarningSpoken=true;"),2)
        self.assertLess(talk.index("GetResidentQuestState(ResidentId) == 2"),talk.index("// Alignment acknowledgement"))
        for tier in ("Demonic","Corrupted","Virtuous","Divine"):
            self.assertIn("AlignmentTier::"+tier,reaction)
        self.assertIn("Reaction.ToString()+AlignmentLine",reaction)
        for token in ("SaveWorldProgress(","ChangeResidentBond(","SetTimer(","SetActorLocation("):
            self.assertNotIn(token,reaction)


    def test_morality_summary_uses_existing_reputation_header(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        summary=hud.split("// Moral alignment is distinct from faction standing.",1)[1].split("// Three clickable tabs",1)[0]
        self.assertIn("ClampAlignment(Hero->GetMoralityAlignment())",summary)
        self.assertIn("RankForAlignment(Alignment)",summary)
        self.assertIn("Alignment<0?Mid-Span:Mid",summary)
        self.assertIn("FMath::Abs(Alignment)/1000.f",summary)
        labels=hud.split("static const TCHAR* MoralityRankLabel(",1)[1].split("void AMoonfallCombatHUD::DrawHUD()",1)[0]
        self.assertIn("MoralityRankLabel(Rank)",summary)
        for label in ("Abyssal","Demonic","Fallen","Corrupted","Awakening","Neutral","Virtuous","Ascendant","Divine","Celestial"):
            self.assertIn('TEXT("'+label+'")',labels)
        self.assertIn('Morality: %s | %+d / 1000',summary)
        self.assertNotIn("SaveWorldProgress",summary)
        self.assertNotIn("SetTimer",summary)
        self.assertIn("const float PageTabTop = Top + 77.f;",hud)
        self.assertIn("const float StartY = Top + 123.f;",hud)


    def test_regional_crowns_and_dungeon_wall_art_are_visual_only(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        dungeon=(SRC/"MoonfallDungeonLayout.cpp").read_text()
        header=(SRC/"MoonfallDungeonLayout.h").read_text()
        self.assertIn("MoonfallRoadLandmarks::ArtProfiles[Zone]",arena)
        self.assertIn("Art.CrownHeight*100.f+Art.TipHeight*50.f",arena)
        self.assertIn("bool bEnableWallCrownArt = true;",header)
        for token in ("WallCrownArt->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "WallCrownArt->SetCollisionResponseToAllChannels(ECR_Ignore)",
                      "WallCrownArt->SetGenerateOverlapEvents(false)",
                      "WallCrownArt->SetCastShadow(false)",
                      "WallCrownArt->SetCanEverAffectNavigation(false)",
                      "WallCrownArt->SetCullDistances(8000, 12000)",
                      "WallCrownArt->ClearInstances()",
                      "MoonfallRoadLandmarks::ArtProfiles[ZoneIndex]",
                      "FVector(X,Side*ChamberWidth*0.5f,300.f+Art.CrownHeight*50.f)"):
            self.assertIn(token,dungeon)
        self.assertEqual(dungeon.count("WallCrownArt->AddInstances("),1)

    def test_danger_changes_npc_activity_and_local_routines(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        activity=npc.split("FString AMoonfallWorldNPC::GetCurrentActivity() const {",1)[1].split(
            "bool AMoonfallWorldNPC::SharesRaceWith",1)[0]
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("ReactionFor(Role,Now-LastDangerAt)",activity)
        self.assertIn('return TEXT("On Alert")',activity)
        self.assertIn('return TEXT("Seeking Shelter")',activity)
        self.assertIn("ReactionFor(",movement)
        self.assertIn("EAlertReaction::SeekShelter",movement)
        self.assertIn("EAlertReaction::HoldPost",movement)
        self.assertIn("FVector Step=Target-GetActorLocation();",movement)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",movement)
        self.assertIn("EncounterForWeather(",mode)
        self.assertIn("WeatherFor(",mode)
        self.assertIn("secondsSinceDanger>=85.f",policy)
        self.assertNotIn("TActorIterator",movement)
        self.assertNotIn("SetTimer",movement)

    def test_hospitality_staff_cues_use_existing_rig_and_pulse(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallInnkeeperPolicy.h").read_text()
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        cue=movement.split("FName StaffCue=NAME_None;",1)[1].split("using MoonfallInnkeeper::PatronActivity;",1)[0]
        for guard in ("!bInConversation", "!bHoldCompanion", "!bCompanionDowned", "!bSheltering", "Regional==RegionRoutine::Normal", "StaffCue!=LastStaffPresentationCue"):
            self.assertIn(guard,cue)
        recovery=npc.split("void AMoonfallWorldNPC::RefreshActivityPresentation(",1)[1].split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[0]
        for guard in ("NM_DedicatedServer","EMoonfallRigVisualTier::Minimal","HasPresentationCue(PlaybackCue)","bActivityCueCompleted","ActivityCueRetryUntil"):
            self.assertIn(guard,recovery)
        self.assertLess(recovery.index("StopPresentationCue(Previous)"),recovery.index("PlayPresentationCue(PlaybackCue)"))
        self.assertIn("FName PlaybackCue=DesiredCue;",recovery)
        self.assertIn("if(CharacterRig->HasPresentationCue(Candidate))PlaybackCue=Candidate;",recovery)
        self.assertIn("ActiveActivityPresentationCue=PlaybackCue;",recovery)
        self.assertIn("RepeatAmbientActivity(BaseCue.Get()",recovery)
        self.assertIn("AmbientRepeatReady(Now,NextActivityCueAttempt)",recovery)
        self.assertIn("IsPresentationCuePlaying(ActiveActivityPresentationCue)",recovery)
        self.assertIn("NextActivityCueAttempt=Now+12.0;",recovery)
        self.assertLess(recovery.index("UMoonfallSfxSubsystem::Emit("),recovery.index("if(bActivityCueCompleted)"))
        self.assertLess(recovery.index("IsPresentationCuePlaying(ActiveActivityPresentationCue)"),recovery.index("PlayPresentationCue(PlaybackCue)"))
        self.assertIn("GetAmbientSocialReaction().IsNone()",movement)
        self.assertIn("if(!CalmCue.IsNone()&&CharacterRig->HasPresentationCue(CalmCue))DesiredCue=CalmCue;",movement)
        self.assertIn('if(bNearHero&&LivingIntent==TEXT("Ready to Talk")&&HeroBond>=25)',movement)
        self.assertIn("MoonfallNpcPolicy::BondGreeting(HeroBond,",movement)
        self.assertLess(movement.index("DesiredCue=CalmCue;"),movement.index("MoonfallNpcPolicy::BondGreeting(HeroBond,"))
        self.assertLess(movement.index("MoonfallNpcPolicy::BondGreeting(HeroBond,"),movement.index("RefreshActivityPresentation(DesiredCue,Now)"))
        self.assertIn("RefreshActivityPresentation(DesiredCue,Now)",movement)
        self.assertNotIn("SetTimer",recovery)
        for role in ("Inn.Cook","Inn.Prep","Inn.Clean","Inn.Linen","Inn.SetTables","Inn.Serve","Inn.Welcome"):
            self.assertIn(role,cue)
        self.assertIn("StaffWork(StaffRole::Cook,DutyState::Emergency,0,true)==StaffAction::None",policy)
        self.assertNotIn("SetTimer",cue)
        self.assertNotIn("AddActorWorldOffset",cue)

    def test_alerted_residents_can_move_near_hero_without_interrupting_talk(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        npc_h=(SRC/"MoonfallWorldNPC.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bool bInConversation=false",npc_h)
        self.assertIn("bool bInConversation, int32 HeroBond, bool bAllowLocalGuide, bool bHoldCompanion, const FVector* InnGatheringPoint, bool bInnEventLead, AMoonfallWorldNPC* InnPantry)",movement)
        self.assertIn("PauseResidentMotion(",movement)
        self.assertIn("bInConversation,bPauseNearHero,bSheltering||bRegionalHome,bHoldPost||bRegionalWatch",movement)
        self.assertIn("const bool bPauseNearHero=bGuestCheckingIn?false:(bVisiting||bReturningFromInn||bCleanup)?",movement)
        self.assertIn("FMath::Square(180.0)):bNearHero",movement)
        self.assertIn("if (MoonfallLivingSimulation::PauseResidentMotion(",movement)
        self.assertIn("inConversation || (nearHero && !sheltering && !holdingPost)",policy)
        self.assertIn("NPC->AdvanceLivingRoutine(Now,HeroLocation,",mode)
        self.assertIn("Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC",mode)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",movement)
        self.assertNotIn("TActorIterator",movement)
        self.assertNotIn("SetTimer",movement)

    def test_v27_intent_uses_existing_pulse_and_saved_bond(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        header=(SRC/"MoonfallWorldNPC.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("const Action Intent=Decide(Context);",movement)
        self.assertIn("NPC->GetBondWithHero(Hero)",mode)
        self.assertIn("Context.trust=FMath::Clamp(HeroBond/100.f",movement)
        self.assertIn("bUsePersonalityRoutines=true",header)
        self.assertIn("if (bMerchant || bScout || bGuard || bInConversation) bRoutineHome=false;",movement)
        self.assertIn("bSheltering || bHoldPost || bRoutineHome",movement)
        self.assertLess(movement.index("PauseResidentMotion("),movement.index("AddActorWorldOffset("))
        self.assertNotIn("TActorIterator",movement)
        self.assertNotIn("SetTimer",movement)

    def test_v27_bounded_social_rumors(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        subsystem=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split(
            "UStaticMeshComponent* AMoonfallUnrealGameMode::CreateInnSpillVisual(",1)[0]
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("TInlineAllocator<MoonfallLivingSimulation::ResidentBudget>> SocialCandidates",pulse)
        self.assertNotIn("SocialCandidates.Reserve(",pulse)
        self.assertIn("!bCombatNearby && !Hero->bResidentContextOpen && !bTalking",pulse)
        self.assertIn("TArrayView<const TWeakObjectPtr<AMoonfallWorldNPC>> Candidates",helper)
        self.assertEqual(helper.count("const FVector SpeakerLocation=Speaker->GetActorLocation();"),1)
        self.assertIn("SafeSpeaker->GetActorLocation()",helper)
        self.assertIn("if (SpeakerLocation.ContainsNaN()) return;",helper)
        self.assertIn("!bCombatNearby && !Hero->bResidentContextOpen",pulse)
        self.assertIn("HeroLocation,false,180.f",pulse)
        self.assertIn("CombatPhase%1024",pulse)
        self.assertIn("Other->SettlementId==Speaker->SettlementId",helper)
        self.assertIn("Other->FactionId==Speaker->FactionId",helper)
        self.assertIn("CanExchangeSettlementNews(bSameSettlement,bSameFaction,Attitude,ListenerAttitude)",helper)
        self.assertLess(helper.index("CanExchangeSettlementNews("),helper.rindex("BestDistance=Distance;"))
        self.assertIn("Society->GetNpcRelationship(Speaker->ResidentId,Other->ResidentId,Attitude)",helper)
        self.assertLess(helper.index("if(MoonfallWorldPolicy::IsRivalPair(Attitude,ListenerAttitude))"),helper.index("BestDistance=Distance;"))
        self.assertLess(helper.index("if(MoonfallWorldPolicy::IsRivalPair(Attitude,ListenerAttitude))"),helper.index("Listener=Other;"))
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertNotIn("TActorIterator",helper)
        self.assertNotIn("SetTimer",helper)
        self.assertIn("Society->ShareUsefulRumor",helper)
        self.assertLess(helper.index("FindUsefulRumor("),helper.rindex("BestDistance=Distance;"))
        self.assertLess(helper.index("LineTraceSingleByChannel("),helper.index("Society->ShareUsefulRumor"))
        self.assertIn("if (!Society->ShareUsefulRumor",helper)
        self.assertLess(helper.index("Society->ShareUsefulRumor"),helper.index("OnAmbientNewsShared("))
        self.assertNotIn("OnDialogueStarted(",helper)
        self.assertNotIn("LastSpokenLine",helper)
        selector=subsystem.split("FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport(",1)[0]
        self.assertNotIn("StoreRumor(",selector)
        self.assertNotIn("RelayRumor(",selector)
        self.assertIn("Known.Confidence>=Confidence",selector)
        self.assertIn("return BestId;",selector)
        share=subsystem.split("bool UMoonfallLivingWorldSubsystem::ShareUsefulRumor(",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::ReportWitnessToGuard(",1)[0]
        self.assertIn("Attitude<=-20",share)
        self.assertIn("R.bCrime||R.ExpiresAt<=Time",share)
        self.assertIn("Known.bDirectWitness||Known.bWitnessReport||Known.Confidence>=Confidence",share)
        self.assertIn("RelayRumor(Speaker,Listener,BestId)",share)

    def test_v27_news_trust_requires_new_successful_transfer(self):
        subsystem=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        header=(SRC/"MoonfallLivingWorldSubsystem.h").read_text()
        share=subsystem.split("bool UMoonfallLivingWorldSubsystem::ShareUsefulRumor(",1)[1].split(
            "void UMoonfallLivingWorldSubsystem::CreditUsefulNews(",1)[0]
        credit=subsystem.split("void UMoonfallLivingWorldSubsystem::CreditUsefulNews(",1)[1].split(
            "FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(",1)[0]
        self.assertIn("const bool bAlreadyKnown=GetRumor(Listener,BestId,Previous)",share)
        self.assertIn("if(!RelayRumor(Speaker,Listener,BestId))return false;",share)
        self.assertIn("if(!bAlreadyKnown&&GetRumor(Listener,BestId,Received)",share)
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralAid_"))',share)
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralThreat_"))',share)
        self.assertLess(share.index("if(!RelayRumor"),share.index("CreditUsefulNews("))
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.h").read_text()
        self.assertIn("LastAmbientTrustAt=-1.0",session)
        self.assertIn("FPlatformTime::Seconds()",credit)
        self.assertIn("Session->Relationships",credit)
        self.assertIn("Time-R.LastAmbientTrustAt",credit)
        self.assertIn("AmbientTrustDelta(R.Score,Confidence,Elapsed)",credit)
        self.assertIn("AdjustNpcRelationship(Listener,Speaker,Delta)",credit)
        self.assertNotIn("ChangeResidentBond",credit)

    def test_v27_relationship_session_survives_world_teardown(self):
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        world_h=(SRC/"MoonfallLivingWorldSubsystem.h").read_text()
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.h").read_text()
        teardown=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        self.assertIn("public UGameInstanceSubsystem",session)
        self.assertIn("TMap<FName,TArray<FRelationship>> Relationships",session)
        self.assertNotIn("TMap<FName,TArray<FRelationship>> Relationships",world_h)
        self.assertIn("GetWorld()->GetGameInstance()",world)
        self.assertIn("GetSubsystem<UMoonfallNpcSocialSessionSubsystem>()",world)
        self.assertIn("if(!CanWrite())return nullptr;",world)
        self.assertIn("GetNetMode()!=NM_Client",world)
        world_end=world.split("void UMoonfallLivingWorldSubsystem::Deinitialize()",1)[1]
        self.assertNotIn("Relationships.Reset()",world_end)
        for local in ("Knowledge.Reset()","Observations.Reset()","Encounters.Reset()"):
            self.assertIn(local,world_end)
        self.assertIn("Relationships.Reset()",teardown)
        reset=world.split("bool UMoonfallLivingWorldSubsystem::ResetNpcSocialSession()",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::GetNpcRelationship",1)[0]
        self.assertIn("if(!Session->ResetLedger())return false;",reset)
        self.assertNotIn("SaveGameToSlot",world)

    def test_v27_durable_social_save_isolated_validated_and_rotated(self):
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        schema=(SRC/"MoonfallNpcSocialSave.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("WorldType==EWorldType::Game&&GetWorld()->GetNetMode()==NM_Standalone",world)
        self.assertIn("SocialMemory->FlushSocialMemory()",mode)
        self.assertIn("Session->bDirty=true",world)
        self.assertIn('TEXT("MoonfallNpcSocial_A")',session)
        self.assertIn('TEXT("MoonfallNpcSocial_B")',session)
        self.assertIn("UPROPERTY(SaveGame) int32 Version=1",schema)
        load=session.split("void UMoonfallNpcSocialSessionSubsystem::InitializePersistence",1)[1].split(
            "bool UMoonfallNpcSocialSessionSubsystem::Flush",1)[0]
        for check in ("Save->Version!=1","Save->Generation<=0","MaxObservers*MaxPerObserver",
                      "Entry.Observer==Entry.Other","Entry.Score<-100","Entry.Score>100",
                      "List->ContainsByPredicate","Save->Generation>Generation",
                      "bAnyExisting&&!bFoundValid","FPlatformTime::Seconds()"):
            self.assertIn(check,load)
        flush=session.split("bool UMoonfallNpcSocialSessionSubsystem::Flush",1)[1].split(
            "bool UMoonfallNpcSocialSessionSubsystem::ResetLedger",1)[0]
        self.assertIn("if(bWriteBlocked)return false;",flush)
        self.assertIn("if(!bDirty)return true;",flush)
        self.assertIn("Time-LastSaveAttempt<60.0",flush)
        self.assertIn("ActiveSlot==0?1:0",flush)
        self.assertLess(flush.index("SaveGameToSlot"),flush.index("ActiveSlot=NextSlot"))
        reset=session.split("bool UMoonfallNpcSocialSessionSubsystem::ResetLedger",1)[1]
        self.assertIn("if(Flush(true))return true;",reset)
        self.assertIn("Relationships=MoveTemp(Previous)",reset)
        self.assertIn("bDirty=bWasDirty",reset)
        self.assertNotIn("MoonfallWorldSlot",session)
        self.assertNotIn("SetTimer",session)

    def test_shared_context_save_migrates_without_inventing_history(self):
        schema=(SRC/"MoonfallNpcSocialSave.h").read_text()
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        load=session.split("void UMoonfallNpcSocialSessionSubsystem::InitializePersistence",1)[1].split("bool UMoonfallNpcSocialSessionSubsystem::Flush",1)[0]
        flush=session.split("bool UMoonfallNpcSocialSessionSubsystem::Flush",1)[1].split("bool UMoonfallNpcSocialSessionSubsystem::ResetLedger",1)[0]
        self.assertIn("UPROPERTY(SaveGame) FName LastSharedContext=NAME_None;",schema)
        self.assertIn("Save->Version!=1&&Save->Version!=2&&Save->Version!=3&&Save->Version!=4",load)
        self.assertIn("Save->Version>=3?Entry.LastSharedContext:NAME_None",load)
        self.assertIn("if(!MoonfallWorldPolicy::IsRememberableSharedContext(ContextText.Get())){bValid=false;break;}",load)
        self.assertIn("FRelationship{Entry.Other,Entry.Score,FPlatformTime::Seconds(),SharedContext,HistoryCount,ContextMask}",load)
        self.assertIn("if(Save->Version>=2)",load)
        self.assertIn("Save->Version=4;",flush)
        self.assertIn("Entry.LastSharedContext=R.LastSharedContext;",flush)
        self.assertIn("Save->Version>=4?Entry.SharedHistoryCount:(LastBit?1:0)",load)
        self.assertIn("ValidSharedHistory(HistoryCount,ContextMask,LastBit)",load)
        self.assertIn("Entry.SharedHistoryCount=R.SharedHistoryCount;Entry.SharedContextMask=R.SharedContextMask;",flush)
        self.assertIn("R.SharedHistoryCount=Count;R.SharedContextMask=Mask;",world)
        self.assertLess(flush.index("IsRememberableSharedContext("),flush.index("SaveGameToSlot("))
        self.assertIn("R.LastSharedContext!=SharedContext",world)
        self.assertIn("R.LastSharedContext=SharedContext;Session->bDirty=true;",world)
        self.assertNotIn("SetTimer",session)

    def test_v27_emotional_state_preserves_quest_and_dialogue_authority(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        header=(SRC/"MoonfallWorldNPC.h").read_text()
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split(
            "bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertIn("MoonfallWorldPolicy::ResolveMood",mood)
        self.assertIn("GetNearbyCombatReport",mood)
        self.assertIn("Now-LastDangerAt<85.f",mood)
        self.assertIn("GetBondWithHero(Hero)",mood)
        self.assertIn("GetFactionReputation(FactionId)",mood)
        self.assertIn("EMoonfallNpcMood LastConversationMood",header)
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split(
            "bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        self.assertLess(talk.index("CanHeroInteract(Hero)"),talk.index("LastConversationMood=GetEmotionalState"))
        self.assertLess(talk.index("LastConversationMood==EMoonfallNpcMood::Warm"),talk.index("SupportsResidentContract"))
        preview, ordinary = talk.split("InteractionCount = FMath::Min(InteractionCount + 1, 1000000);",1)
        self.assertIn('GetAuthGameMode<AMoonfallNorthPreviewGameMode>()',preview)
        self.assertIn("if (!IsValid(Preview) || Hero->bWaterSwimming) return false;",preview)
        self.assertNotIn("AcceptResidentQuest(",preview)
        self.assertLess(ordinary.index("LastConversationMood=GetEmotionalState"),ordinary.index("OnDialogueStarted"))
        self.assertNotIn("ChangeResidentBond(",mood)
        self.assertNotIn("WitnessNearbyDanger(",mood)

    def test_v27_local_scout_guidance_is_safe_and_bounded(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("bool bGuideBudgetUsed=false",pulse)
        self.assertIn("!bGuideBudgetUsed",pulse)
        self.assertIn("if(bGuide)bGuideBudgetUsed=true",pulse)
        self.assertIn("Hero->GetFactionReputation(NPC->FactionId)",pulse)
        self.assertIn("const bool bGuideSafe=!bCombatNearby",pulse)
        for menu in ("bInventoryOpen","bOptionsOpen","bAtlasOpen","bCharacterStatsOpen",
                     "bSpellBookOpen","bResidentContextOpen"):
            self.assertIn("!Hero->"+menu,pulse)
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bAllowLocalScoutGuidance",movement)
        self.assertIn("Alert==MoonfallLivingSimulation::EAlertReaction::Normal",movement)
        self.assertIn("FMath::Clamp(Distance-240.0,0.0,180.0)",movement)
        self.assertIn("Hit.ImpactNormal.Z<0.7",movement)
        self.assertIn("FMath::Abs(Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z)>10.0",movement)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",movement)
        self.assertNotIn("SetActorLocation(",movement)
        self.assertNotIn("MoveToLocation(",movement)

    def test_solo_recruitment_and_attachment_disabled(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        recruit=mode.split("bool AMoonfallUnrealGameMode::RecruitLocalCompanion(",1)[1].split("\n}",1)[0]
        attach=mode.split("void AMoonfallUnrealGameMode::AttachCompanionParty(",1)[1].split("\n}",1)[0]
        self.assertIn("return false;",recruit)
        self.assertNotIn("CommitCompanionParty",recruit)
        self.assertNotIn("LocalCompanion=Resident",attach)
        self.assertNotIn("SetTimer(",attach)

    def test_npc_interaction_rejects_invalid_state_before_visibility_trace(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        body=npc.split("bool AMoonfallWorldNPC::CanHeroInteract(",1)[1].split("\n}",1)[0]
        before_trace=body.split("LineTraceSingleByChannel(",1)[0]
        for guard in ("Hero->GetWorld()!=GetWorld()", "IsActorBeingDestroyed()",
                      "Hero->IsActorBeingDestroyed()", "!FMath::IsFinite(Hero->Health)",
                      "Hero->Health <= 0.f", "Hero->bAtlasOpen", "Hero->bTalentWebOpen",
                      "!FMath::IsFinite(InteractRange)"):
            self.assertIn(guard,before_trace)
        self.assertIn("const float Range = FMath::Clamp(InteractRange, 50.f, 400.f);",body)
        self.assertNotIn(": 240.f",body)

    def test_solo_hud_has_no_party_health_or_stance(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        for token in ("GetLocalCompanionForHero(Hero)","Scout->CompanionHealth",'TEXT("Revive companion")'):
            self.assertNotIn(token,hud)

    def test_v27_companion_menu_uses_shared_geometry_and_dispatch(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        mouse=hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()",1)[1].split(
            "void AMoonfallHeroPawn::TalkToNearestNPC()",1)[0]
        panel=hud.split("// Native Canvas resident menu.",1)[1].split("if (Hero->bAtlasOpen)",1)[0]
        for shared in ("GetResidentContextRowCount()","GetResidentContextPanelHeight(",
                       "GetResidentContextActionBounds(","Bounds.IsInsideOrOn("):
            self.assertIn(shared,mouse)
            self.assertIn(shared,panel)
        bounds=hero.split("FBox2D AMoonfallHeroPawn::GetResidentContextActionBounds(",1)[1].split("\n}",1)[0]
        self.assertIn("GetResidentContextRowPitch(PanelHeight)",bounds)
        self.assertIn("Row<2?0:Row>=7?6:Row-1",bounds)
        self.assertIn("PanelWidth-34.f",bounds)
        self.assertIn("122.f+(bResidentTopicsMenu?48.f:0.f)+VisualRow*Pitch",bounds)
        self.assertIn("345.f+53.f*(GetResidentContextVisualRowCount()-3)+(bResidentTopicsMenu?48.f:0.f)",hero)
        self.assertIn("(PanelHeight-134.f-(bResidentTopicsMenu?48.f:0.f))/GetResidentContextVisualRowCount()",hero)
        self.assertIn("337.f+53.f*(Hero->GetResidentContextVisualRowCount()-3)+(Hero->bResidentTopicsMenu?48.f:0.f)",panel)
        self.assertNotIn("122.f+VisualRow*Pitch",bounds)
        self.assertIn("Y+Pitch-10.f",bounds)
        nav=hero.split("bool AMoonfallHeroPawn::NavigateResidentContextHorizontal(",1)[1].split("\n}",1)[0]
        self.assertIn("ResidentContextSelection==1||ResidentContextSelection==8",nav)
        self.assertIn("ResidentContextSelection==0||ResidentContextSelection==7",nav)
        self.assertIn("!bResidentMerchantMenu||bResidentVaultMenu||MerchantTradeMode!=0",nav)
        self.assertNotIn("ChooseResidentContextAction",nav)
        self.assertIn("NavigateResidentContextHorizontal(-1);return;",hero)
        self.assertIn("NavigateResidentContextHorizontal(1);return;",hero)
        self.assertIn("ChooseResidentContextAction(Row)",mouse)
        self.assertIn("HasResidentContextPointerSurface(Width,Height)",mouse)
        self.assertIn("Hero->HasResidentContextPointerSurface(Canvas->SizeX,Canvas->SizeY)",panel)
        self.assertLess(mouse.index("HasResidentContextPointerSurface(Width,Height)"),mouse.index("ChooseResidentContextAction(Row)"))
        self.assertIn("GetResidentContextRowPitch(GetResidentContextPanelHeight(ViewportHeight)) >= 32.f",hero)
        self.assertIn("ViewportWidth >= 284.f && ViewportHeight >= 294.f",hero)
        self.assertIn("!FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY)",mouse)
        self.assertIn("(ResidentContextSelection + 1) % GetResidentContextRowCount()",hero)
        self.assertIn("(ResidentContextSelection + GetResidentContextRowCount() - 1) % GetResidentContextRowCount()",hero)
        choose=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[1].split(
            "// Bounded, persistent faction relationship API.",1)[0]
        self.assertLess(choose.index("CanHeroInteract(this)"),choose.index("ReportScoutDeeds(Resident)"))
        self.assertNotIn("RecruitLocalCompanion",choose)
        self.assertNotIn("bResidentCompanionMenu=true",choose)
        self.assertIn('TEXT("Report deeds")',panel)
        self.assertIn('TEXT("Back")',panel)
        self.assertIn('TEXT("Close")',panel)

    def test_v27_companion_cover_preserves_defensive_authority(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        cover=mode.split("float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[1].split(
            "bool AMoonfallUnrealGameMode::CanReceiveCompanionAttack(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","LocalCompanionStance!=EMoonfallCompanionStance::Follow",
                      "Scout->GetBondWithHero(Hero)<60","GetFactionReputation(Scout->FactionId)<0",
                      "MoonfallLivingSimulation::Severe","FVector::DotProduct(ToSource,ToScout)<0.5",
                      "MoonfallWorldPolicy::CompanionCover","Now-LastCompanionCoverAt"):
            self.assertIn(guard,cover)
        self.assertEqual(cover.count("LineTraceSingleByChannel("),1)
        self.assertLess(cover.index("LineTraceSingleByChannel("),cover.index("LastCompanionCoverAt=Now"))
        self.assertNotIn("TakeMeleeDamage",cover)
        self.assertNotIn("TakeSpellDamage",cover)
        damage=hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)",1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()",1)[0]
        self.assertNotIn("ConsumeLocalCompanionCover(",damage)
        self.assertLess(damage.index("OnGuardImpact("),damage.index("Health = FMath::Max(0.f, Health - DamageAfterGuard)"))

    def test_v27_companion_strike_uses_recent_player_target_and_cannot_kill(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split(
            "bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        for condition in ("IsLocalCompanionOwner(Hero)","EMoonfallCompanionStance::Follow",
                          "GetRecentCompanionAssistTarget(Age)","CanCompanionStrike(Age,Now-LastCompanionStrikeAt",
                          "Enemy->bBoss||Enemy->bElite","Scout->GetBondWithHero(Hero)<60",
                          "Hero->bTalentWebOpen","LineTraceSingleByChannel"):
            self.assertIn(condition,strike)
        self.assertNotIn("TActorIterator",strike)
        self.assertNotIn("SetTimer",strike)
        self.assertLess(strike.index("LastCompanionStrikeAt=Now"),strike.index("TryCompanionSupportStrike(StrikeDamage)"))
        self.assertIn("if (bCombatNearby) TryLocalCompanionStrike(Hero,Now);",mode)
        self.assertIn("RecentCompanionAssistTarget=Enemy;RecentCompanionAssistHitAt=Time;",hero)
        self.assertIn("RecentCompanionAssistTarget=Enemy;RecentCompanionAssistHitAt=Now;",hero)
        native=enemy.split("bool AMoonfallEnemy::TryCompanionSupportStrike(float Amount)",1)[1].split(
            "void AMoonfallEnemy::TakeMeleeDamage(",1)[0]
        for condition in ("Health<=Amount","Amount>10.f","bPostureFinisherAvailable","Now<PostureBrokenUntil",
                          "bBoss||bElite","TakeMeleeDamage(Amount)"):
            self.assertIn(condition,native)

    def test_v27_companion_rank_uses_earned_bond_without_new_save_state(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("CompanionRank(Scout->GetBondWithHero(Hero))",mode)
        self.assertIn("CompanionStrikeDamage(Rank,Role)",mode)
        self.assertIn("TryCompanionSupportStrike(StrikeDamage)",mode)
        self.assertNotIn("CompanionRank(Resident->GetBondWithHero(Hero))",hud)
        self.assertNotIn("Bond rank %d / 3",hud)
        self.assertIn("EndGuard();\n  RecentCompanionAssistTarget.Reset()",hero)

    def test_v27_companion_specialization_is_explicit_and_trust_gated(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        role=mode.split("bool AMoonfallUnrealGameMode::SetLocalCompanionRole(",1)[1].split(
            "bool AMoonfallUnrealGameMode::DismissLocalCompanion(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","IsRecentlyInCombatForAmbientAI()",
                      "CanHeroInteract(Hero)","Rank<2","GetFactionReputation"):
            self.assertIn(guard,role)
        self.assertIn("LocalCompanionRole=Role",role)
        self.assertNotIn("Mode->SetLocalCompanionRole(this,Next)",hero)
        self.assertNotIn('TEXT("Balanced | Switch to Protector")',hud)
        self.assertNotIn('TEXT("Protector | Switch to Striker")',hud)
        self.assertNotIn('TEXT("Striker | Switch to Balanced")',hud)

    def test_v27_veteran_perks_are_earned_and_preserve_posture_authority(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("if(rank!=3)return CompanionPerk::None;",policy)
        for perk in ("Fieldcraft","ShieldExpert","Precision"):
            self.assertIn("CompanionPerk::"+perk,policy)
            self.assertNotIn("CompanionPerk::"+perk,hud)
        self.assertIn("elapsed+TrainingRecovery<CompanionCoverCooldown(rank,role)",policy)
        self.assertIn("Range=CompanionCoverRange(rank,role)",policy)
        self.assertIn("Range=CompanionStrikeRange(rank,role)",policy)
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split(
            "bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        self.assertIn("CompanionExtraPosture(Rank,Role)",strike)
        self.assertLess(strike.index("if(!Enemy->TryCompanionSupportStrike(StrikeDamage))return;"),
                        strike.index("Enemy->ApplyPostureDamage(ExtraPosture)"))
        self.assertIn("!Enemy->bPostureFinisherAvailable&&FMath::IsFinite(Enemy->PostureBrokenUntil)&&Now>=Enemy->PostureBrokenUntil",strike)
        self.assertIn("Enemy->Health>0.f",strike)
        self.assertIn("!Enemy->bBoss&&!Enemy->bElite",strike)
        self.assertNotIn("CompanionRank==3",hud)

    def test_solo_resident_menu_has_no_companion_talent_page(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertNotIn("bResidentCompanionTalents=true",hero)
        self.assertNotIn("COMPANION TALENTS | Select a path",hud)
        self.assertIn("345.f+53.f*(GetResidentContextVisualRowCount()-3)",hero)
        self.assertIn("FString Names[10]",hud)

    def test_v27_companion_training_budget_prerequisites_and_ui(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        train=mode.split("bool AMoonfallUnrealGameMode::TrainLocalCompanionTalent(",1)[1].split(
            "bool AMoonfallUnrealGameMode::ResetLocalCompanionTalents(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","IsRecentlyInCombatForAmbientAI()",
                      "CanHeroInteract(Hero)","GetFactionReputation","TrainCompanion(LocalCompanionTraining"):
            self.assertIn(guard,train)
        self.assertIn("if(Next==LocalCompanionTraining)return false;",train)
        self.assertIn("LocalCompanionTraining=Next",train)
        self.assertIn("CompanionNodeCount=9",policy)
        self.assertIn("CompanionPointsSpent(mask)>=CompanionPointBudget(rank)",policy)
        self.assertIn("CompanionNodeRank(mask,node-1)>0",policy)
        self.assertIn("CompanionPointsSpent(mask)>CompanionPointBudget(rank)",policy)
        self.assertNotIn("TrainingMode->TrainLocalCompanionTalent(this",hero)
        self.assertNotIn("TrainingMode->ResetLocalCompanionTalents(this)",hero)
        self.assertNotIn('TEXT("Train active path")',hud)
        self.assertNotIn('TEXT("Refund all training")',hud)
        self.assertNotIn("TRAINING | %d / %d points spent",hud)
        self.assertIn("ActiveCompanionTraining(LocalCompanionTraining,Rank,Role,7)",mode)

    def test_v27_companion_profiles_are_saved_validated_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("Version = 17",save)
        self.assertIn("TMap<FName,int32> CompanionProfiles",save)
        self.assertIn("Save->CompanionProfiles = CompanionProfiles;",hero)
        self.assertIn("CompanionProfiles.Reset();",hero)
        self.assertIn("if(Save->Version>=14)CompanionProfiles=Save->CompanionProfiles;",hero)
        self.assertIn("Save->CompanionProfiles.Num()>MoonfallQuestJournal::ResidentCount",hero)
        self.assertIn("CompanionProfiles.Num()>MoonfallQuestJournal::ResidentCount",hero)
        transaction=hero.split("bool AMoonfallHeroPawn::CommitCompanionProfile(",1)[1].split(
            "bool AMoonfallHeroPawn::ChangeResidentBond(",1)[0]
        self.assertIn("HasAuthority()",transaction)
        self.assertIn("IsNamedMoonfallResident(ResidentId)",transaction)
        self.assertIn("ValidCompanionProfile(Profile)",transaction)
        self.assertIn("if(!SaveWorldProgress())",transaction)
        self.assertIn("CompanionProfiles.Add(ResidentId,static_cast<int32>(Previous))",transaction)
        recruit=mode.split("bool AMoonfallUnrealGameMode::RecruitLocalCompanion(",1)[1].split(
            "float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[0]
        self.assertNotIn("Hero->GetCompanionProfile(Resident->ResidentId)",recruit)
        self.assertNotIn("Profile&MoonfallWorldPolicy::CompanionTrainingMask",recruit)
        for method,next_method,mutation in (
            ("SetLocalCompanionRole","TrainLocalCompanionTalent","LocalCompanionRole=Role"),
            ("TrainLocalCompanionTalent","ResetLocalCompanionTalents","LocalCompanionTraining=Next"),
            ("ResetLocalCompanionTalents","DismissLocalCompanion","LocalCompanionTraining=0")):
            section=mode.split("bool AMoonfallUnrealGameMode::"+method+"(",1)[1].split(
                "bool AMoonfallUnrealGameMode::"+next_method+"(",1)[0]
            self.assertLess(section.index("CommitCompanionProfile"),section.index(mutation))

    def test_relationship_writes_validate_raw_records_and_preserve_zero_entries(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        for method, guard, mutation, rollback in (
            ("ChangeResidentBond", "if(Previous<-100||Previous>100)return false;",
             "ResidentBonds.Add(ResidentId, Next)", "if (!bHadBond) ResidentBonds.Remove(ResidentId);"),
            ("ChangeFactionReputation", "if(OldValue<-100||OldValue>100)return false;",
             "FactionReputation.Add(Faction, NewValue)", "if (!bHadReputation) FactionReputation.Remove(Faction);"),
            ("CommitCompanionProfile", "if(StoredProfile&&(*StoredProfile<=0||!MoonfallWorldPolicy::ValidCompanionProfile",
             "CompanionProfiles.Remove(ResidentId)", "CompanionProfiles.Add(ResidentId,static_cast<int32>(Previous))"),
        ):
            with self.subTest(method=method):
                body=hero.split("bool AMoonfallHeroPawn::"+method+"(",1)[1].split("\n}",1)[0]
                self.assertLess(body.index(guard),body.index(mutation))
                self.assertIn(rollback,body.split("SaveWorldProgress()",1)[1])

    def test_v27_scout_deeds_are_earned_once_and_mood_compiles(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        deeds=hero.split("bool AMoonfallHeroPawn::ReportScoutDeeds(",1)[1].split(
            "uint32 AMoonfallHeroPawn::GetCompanionProfile(",1)[0]
        for guard in ("HasAuthority()","Resident->CanHeroInteract(this)","IsRecentlyInCombatForAmbientAI()",
                      "GetTotalDefeatedDungeonBosses()","GetResidentQuestState(Resident->ResidentId)==2",
                      "GetFactionReputation(Resident->FactionId)","IsNamedMoonfallResident(Resident->ResidentId)",
                      "Target>Current&&ChangeResidentBond(Resident->ResidentId,Target-Current)"):
            self.assertIn(guard,deeds)
        self.assertIn("const bool bReported=ReportScoutDeeds(Resident);",hero)
        self.assertIn('TEXT("Report deeds")',hud)
        self.assertIn("const auto SocialMood=MoonfallWorldPolicy::ResolveMood",npc)
        self.assertIn("const auto BaseMood=MoonfallWorldPolicy::ApplyResidentMemoryMood(SocialMood,Memory)",npc)
        self.assertIn("auto ResolvedMood=MoonfallWorldPolicy::ApplyMoralityMood(BaseMood,",npc)
        self.assertIn("if(ResolvedMood==Mood::Calm&&IsValid(Hero)&&Hero->GetWorld()==GetWorld()",npc)
        self.assertIn("switch(ResolvedMood)",npc)
        self.assertNotIn("const auto Mood=MoonfallWorldPolicy::ResolveMood",npc)
        guide=mode.split("const bool bGuideSafe=",1)[1].split("NextResidentPulseIndex=",1)[0]
        self.assertIn("!Hero->bTalentWebOpen",guide)
        self.assertNotIn("FocusedResident.IsValid()",guide)

    def test_v27_follower_navigation_commands_and_recovery(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertNotIn("PulseFollower,0.2f,true",mode)
        self.assertIn("ClearTimer(FollowerPulseTimer)",mode)
        self.assertIn("if(bRecruited||ReturningCompanion.Get()==NPC)return;",mode)
        self.assertIn("AdvanceFollowerToward(Hero->GetActorLocation(),Now,180.f)",mode)
        self.assertIn("AdvanceFollowerToward(Returning->AuthoredHomeLocation,Now,40.f)",mode)
        self.assertIn("AdvanceFollowerToward(OrderedFollowerDestination,Now,45.f)",mode)
        self.assertIn("NextFollowerPathAt=Now+1.f",npc)
        self.assertIn("FindPathToLocationSynchronously",npc)
        self.assertIn("Ground.ImpactNormal.Z<0.65",npc)
        self.assertIn("AddActorWorldOffset(Move,true)",npc)
        self.assertIn("Scout->CompanionHealth-Cover",mode)
        self.assertIn("Scout->bCompanionDowned=true",mode)
        self.assertIn("Scout->CompanionHealth=50.f",mode)
        self.assertNotIn("Mode->OrderCompanionMove(this",hero)
        self.assertNotIn("Mode->ReviveLocalCompanion(this)",hero)
        self.assertNotIn('TEXT("Move ahead")',hud)
        self.assertNotIn('TEXT("Revive companion")',hud)

    def test_v27_companion_equipment_transfer_is_owned_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("Version = 17",save)
        self.assertIn("TMap<FName,FMoonfallCompanionGearRecord> CompanionGear",save)
        self.assertIn("Save->CompanionGear = CompanionGear;",hero)
        self.assertIn("Save->CompanionGear.Num()>MoonfallQuestJournal::ResidentCount",hero)
        self.assertIn("if(Save->Version>=15)CompanionGear=Save->CompanionGear;",hero)
        trade=hero.split("bool AMoonfallHeroPawn::TradeCompanionGear(",1)[1].split(
            "uint32 AMoonfallHeroPawn::GetCompanionProfile(",1)[0]
        for guard in ("HasAuthority()","CanHeroInteract(this)","IsRecentlyInCombatForAmbientAI()",
                      "Mode->GetLocalCompanion()!=Resident","CanRemoveFullCopy(Code,Worn,","ProtectedCodes.Contains(Code)","!HasBagRoom()"):
            self.assertIn(guard,trade)
        self.assertIn("InventoryItemCodes.RemoveAt(Index)",trade)
        self.assertIn("InventoryItemCodes.Add(Old)",trade)
        self.assertIn("if(!SaveWorldProgress())",trade)
        self.assertIn("InventoryItemCodes=PreviousBag",trade)
        self.assertIn("CompanionGear.Add(Id,Previous)",trade)
        self.assertNotIn("TradeCompanionGear(Resident,Choice%3,Choice>=3)",hero)
        self.assertIn('TEXT("Trade equipment")',hud)
        self.assertIn("GetCompanionGearTier(Scout->ResidentId,0)",mode)
        self.assertIn("GetCompanionGearTier(Scout->ResidentId,1)",mode)

    def test_v27_companion_threat_is_event_driven_and_bounded(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        self.assertIn("TWeakObjectPtr<AMoonfallEnemy> CompanionThreat",header)
        self.assertIn("!bBoss&&!bElite&&!bSanctuaryPractice&&bCanSeeHero",enemy)
        self.assertIn("Mode->ReportCompanionThreat(Hero,this,Now)",enemy)
        report=mode.split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[1].split(
            "void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","Enemy->bBoss||Enemy->bElite",
                      "LocalCompanion->bCompanionDowned","CanReportCompanionThreat",
                      "Now-CompanionThreatAt<=2.f","CompanionThreat=Enemy;CompanionThreatAt=Now"):
            self.assertIn(guard,report)
        self.assertNotIn("TActorIterator",report)
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split(
            "bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        self.assertLess(strike.index("GetRecentCompanionAssistTarget(Age)"),strike.index("Enemy=CompanionThreat.Get()"))
        self.assertIn("Age<0.f||Age>2.f",strike)
        self.assertIn("Enemy->TryCompanionSupportStrike(StrikeDamage)",strike)
        self.assertIn("LocalCompanionStance==EMoonfallCompanionStance::Follow&&bFreshThreat)TryLocalCompanionStrike(Hero,Now)",mode)
        self.assertIn("FreshCompanionThreat(Now,CompanionThreatAt,Threat->Health",mode)
        self.assertIn("CompanionThreat.Reset();CompanionThreatAt=-1000.f",mode)

    def test_companion_recovery_preserves_saved_vitals_on_invalid_runtime_health(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        revive=mode.split("bool AMoonfallUnrealGameMode::ReviveLocalCompanion(",1)[1].split("void AMoonfallUnrealGameMode::PulseFollower(",1)[0]
        for guard in ("Hero->Health<=0.f","LocalCompanion->IsActorBeingDestroyed()",
                      "LocalCompanion->GetWorld()!=GetWorld()","!FMath::IsFinite(LocalCompanion->CompanionHealth)",
                      "LocalCompanion->CompanionHealth!=0.f","Next.ResidentId!=Scout->ResidentId"):
            self.assertLess(revive.index(guard),revive.index("Hero->CommitCompanionParty(Next)"))
        self.assertLess(revive.index("Hero->CommitCompanionParty(Next)"),revive.index("Scout->CompanionHealth=50.f"))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseFollower(",1)[1]
        invalid=pulse.split("// Invalid runtime vitals must never be normalized into a saved defeat.",1)[1].split("if(Scout->CompanionHealth==0.f)",1)[0]
        for guard in ("!FMath::IsFinite(Scout->CompanionHealth)","Scout->CompanionHealth<0.f","Scout->CompanionHealth>100.f","return;"):
            self.assertIn(guard,invalid)
        self.assertNotIn("SyncCompanionVitals",invalid)
        self.assertNotIn("Scout->CompanionHealth=",invalid)

    def test_companion_cover_and_vitals_reject_corrupt_actor_state(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        cover=mode.split("float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[1].split("bool AMoonfallUnrealGameMode::CanReceiveCompanionAttack(",1)[0]
        sync=mode.split("void AMoonfallUnrealGameMode::SyncCompanionVitals(",1)[1].split("float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[0]
        for guard in ("Scout->GetWorld()!=GetWorld()", "!FMath::IsFinite(Scout->CompanionHealth)",
                      "Scout->CompanionHealth<=0.f", "Scout->CompanionHealth>100.f",
                      "!FMath::IsFinite(Damage)", "Damage<=0.f", "Hero->Health<=0.f"):
            self.assertLess(cover.index(guard),cover.index("LineTraceSingleByChannel"))
        for guard in ("!LocalCompanion->IsActorBeingDestroyed()", "LocalCompanion->GetWorld()==GetWorld()",
                      "FMath::IsFinite(LocalCompanion->CompanionHealth)",
                      "LocalCompanion->CompanionHealth>=0.f", "LocalCompanion->CompanionHealth<=100.f"):
            self.assertLess(sync.index(guard),sync.index("Hero->UpdateCompanionVitals("))

    def test_v27_companion_counterattack_is_committed_and_has_no_hero_fallback(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("LockedCompanionTarget=Target;bCompanionAttackCommitted=true",enemy)
        self.assertIn("RecentCompanionAttacker.Get()==Scout",enemy)
        self.assertIn("Now-RecentCompanionAttackerAt<=8.f",enemy)
        commit=enemy.split("if(bCompanionAttackCommitted){",1)[1].split("if (bBoss)",1)[0]
        self.assertIn("LockedCompanionTarget.Get();LockedCompanionTarget.Reset()",commit)
        self.assertIn("Mode->ResolveCompanionCounterAttack",commit)
        self.assertIn("return;",commit)
        self.assertNotIn("Hero->ApplyMoonfallDamage",commit)
        receive=mode.split("void AMoonfallUnrealGameMode::ResolveCompanionCounterAttack(",1)[1].split(
            "float AMoonfallUnrealGameMode::GetCompanionAbilityRemaining(",1)[0]
        for guard in ("CanReceiveCompanionAttack(Hero,Target)","Enemy->bBoss||Enemy->bElite",
                      "CanCompanionCounter","LineTraceSingleByChannel","FollowerIncomingDamage",
                      "Target->CompanionHealth-Actual","Target->bCompanionDowned=true"):
            self.assertIn(guard,receive)
        for guard in ("!HasAuthority()", "!GetWorld()", "!FMath::IsFinite(Hero->Health)",
                      "Enemy->IsActorBeingDestroyed()", "!Enemy->HasLiveEncounterParent()",
                      "!FMath::IsFinite(Enemy->Health)", "Direction.IsNearlyZero()"):
            self.assertLess(receive.index(guard), receive.index("LineTraceSingleByChannel"))
        self.assertIn("Enemy->RememberCompanionAttacker(Scout,Now)",mode)
        self.assertIn("CanCompanionCounter",policy)
        eligibility=mode.split("bool AMoonfallUnrealGameMode::CanReceiveCompanionAttack(",1)[1].split("\n}",1)[0]
        for modal in ("bInventoryOpen","bOptionsOpen","bAtlasOpen","bTalentWebOpen","bCharacterStatsOpen","bSpellBookOpen","bResidentContextOpen"):
            self.assertNotIn(modal,eligibility)
        for guard in ("IsLocalCompanionOwner(Hero)","!Scout->bCompanionDowned","FMath::IsFinite(Scout->CompanionHealth)","Hero->Health>0.f"):
            self.assertIn(guard,eligibility)

    def test_companion_stance_and_move_validate_persisted_identity(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        stance=mode.split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionRole(",1)[0]
        move=mode.split("bool AMoonfallUnrealGameMode::OrderCompanionMove(",1)[1].split("bool AMoonfallUnrealGameMode::ReviveLocalCompanion(",1)[0]
        for scope in (stance,move):
            for guard in ("LocalCompanion->IsActorBeingDestroyed()", "LocalCompanion->GetWorld()!=GetWorld()",
                          "Next.ResidentId.IsNone()", "Next.ResidentId!=LocalCompanion->ResidentId"):
                self.assertLess(scope.index(guard),scope.index("Hero->CommitCompanionParty(Next)"))
        for guard in ("!FMath::IsFinite(LocalCompanion->CompanionHealth)", "LocalCompanion->CompanionHealth<=0.f", "LocalCompanion->CompanionHealth>100.f"):
            self.assertLess(move.index(guard),move.index("Hero->CommitCompanionParty(Next)"))
        self.assertLess(stance.index("Hero->CommitCompanionParty(Next)"),stance.index("LocalCompanionStance=Stance"))
        self.assertLess(move.index("Hero->CommitCompanionParty(Next)"),move.index("OrderedFollowerDestination=Destination"))

    def test_companion_support_revalidates_party_after_damage_callbacks(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        after=strike.split("if(!Enemy->TryCompanionSupportStrike(StrikeDamage))return;",1)[1]
        for guard in ("IsLocalCompanionOwner(Hero)", "LocalCompanion.Get()==Scout",
                      "!Scout->IsActorBeingDestroyed()", "Scout->GetWorld()==GetWorld()",
                      "FMath::IsFinite(Scout->CompanionHealth)"):
            self.assertLess(after.index(guard),after.index("if(!IsCurrentScout())return;"))
        self.assertLess(after.index("if(!IsCurrentScout())return;"),after.index("CompanionAbilityEndsAt=-1000.f"))
        self.assertLess(after.index("Enemy->HasLiveEncounterParent()"),after.index("Enemy->ApplyPostureDamage("))
        self.assertLess(after.index("Enemy->ApplyPostureDamage("),after.index("if(IsCurrentScout())Scout->OnCompanionSupportStrike();"))

    def test_companion_threat_and_support_reject_invalid_follower(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        report=mode.split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[1].split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[0]
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseFollower(",1)[1]
        for scope,actor,boundary in ((report,"LocalCompanion","CanReportCompanionThreat("),(strike,"Scout","CanCompanionStrike(")):
            for guard in (actor+"->IsActorBeingDestroyed()",actor+"->GetWorld()!=GetWorld()",
                          "!FMath::IsFinite("+actor+"->CompanionHealth)",actor+"->CompanionHealth<=0.f",
                          actor+"->CompanionHealth>100.f"):
                self.assertLess(scope.index(guard),scope.index(boundary))
        self.assertLess(pulse.index("Scout->IsActorBeingDestroyed()||Scout->GetWorld()!=GetWorld()"),pulse.index("SyncCompanionVitals(Hero)"))

    def test_companion_targeting_excludes_orphaned_encounter_minions(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        report=mode.split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[1].split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[0]
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseFollower(",1)[1]
        self.assertLess(report.index("!Enemy->HasLiveEncounterParent()"),report.index("CanReportCompanionThreat("))
        self.assertLess(report.index("Existing->HasLiveEncounterParent()"),report.index("FreshCompanionThreat("))
        self.assertLess(strike.index("!Enemy->HasLiveEncounterParent()"),strike.index("CanCompanionStrike("))
        self.assertLess(pulse.index("!Threat->HasLiveEncounterParent()"),pulse.index("FreshCompanionThreat("))

    def test_companion_ability_rejects_invalid_actor_and_party_identity(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        ability=mode.split("bool AMoonfallUnrealGameMode::ActivateLocalCompanionAbility(",1)[1].split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[0]
        for guard in ("Scout->IsActorBeingDestroyed()", "Scout->GetWorld()!=GetWorld()",
                      "!FMath::IsFinite(Scout->CompanionHealth)", "Scout->CompanionHealth<=0.f",
                      "Scout->CompanionHealth>100.f"):
            self.assertLess(ability.index(guard),ability.index("CanActivateCompanionAbility("))
        for guard in ("Next.ResidentId.IsNone()", "Next.ResidentId!=Scout->ResidentId"):
            self.assertLess(ability.index(guard),ability.index("Next.AbilityReadyUtc="))
        self.assertLess(ability.index("Hero->CommitCompanionParty(Next)"),ability.index("CompanionAbilityReadyAt=Now+Cooldown"))

    def test_v27_companion_tactics_and_active_abilities(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        ability=mode.split("bool AMoonfallUnrealGameMode::ActivateLocalCompanionAbility(",1)[1].split(
            "void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","Scout->bCompanionDowned","Scout->CanHeroInteract(Hero)",
                      "CanActivateCompanionAbility","CompanionAbilityCooldown","GetCompanionGearTier(Scout->ResidentId,2)"):
            self.assertIn(guard,ability)
        self.assertIn("Scout->CompanionHealth+25.f",ability)
        self.assertIn("Now+(Role==1?6.f:8.f)",ability)
        self.assertIn("bPrecisionBurst?8.f:0.f",mode)
        self.assertIn("if(bPrecisionBurst&&CompanionAbilityRole==LocalCompanionRole&&LocalCompanionRole==EMoonfallCompanionRole::Striker)\n  CompanionAbilityEndsAt=-1000.f",mode)
        self.assertIn("SelectCompanionTactic",mode)
        for label in ("Intercepting","Flanking","Withdrawing"):
            self.assertIn('TEXT("'+label+'")',mode)
        for label in ("Second Wind","Brace","Precision Burst"):
            self.assertNotIn('TEXT("'+label+'")',hud)
        self.assertNotIn("Mode->ActivateLocalCompanionAbility(this)",hero)
        self.assertNotIn("GetCompanionAbilityRemaining()",hud)
        self.assertIn("CompanionAbilityCooldown",policy)

    def test_companion_commands_reject_invalid_hero_before_save(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        for method in ("CommitCompanionParty", "CommitCompanionProfile"):
            body=hero.split("bool AMoonfallHeroPawn::"+method+"(",1)[1].split("\n}",1)[0]
            before_save=body.split("SaveWorldProgress()",1)[0]
            for guard in ("HasAuthority()", "IsActorBeingDestroyed()", "!FMath::IsFinite(Health)", "Health<=0.f"):
                self.assertIn(guard,before_save)
        owner=mode.split("bool AMoonfallUnrealGameMode::IsLocalCompanionOwner(",1)[1].split("\n}",1)[0]
        self.assertIn("!Hero->IsActorBeingDestroyed()",owner)
        self.assertIn("FMath::IsFinite(Hero->Health)",owner)
        dismiss=mode.split("bool AMoonfallUnrealGameMode::DismissLocalCompanion(",1)[1].split("\n}",1)[0]
        self.assertLess(dismiss.index("Hero->CommitCompanionParty(Next)"),dismiss.index("LocalCompanion.Reset()"))

    def test_legacy_party_is_validated_but_not_restored(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("FMoonfallCompanionPartyRecord CompanionParty",save)
        self.assertIn("ValidCompanionParty(!Party.ResidentId.IsNone()",hero)
        self.assertIn("CompanionParty=FMoonfallCompanionPartyRecord{};",hero)
        self.assertNotIn("CompanionParty=Save->Version>=16",hero)
        restore=mode.split("void AMoonfallUnrealGameMode::TryRestoreCompanionParty(",1)[1].split("\n}",1)[0]
        self.assertNotIn("AttachCompanionParty(",restore)
        self.assertNotIn("SpawnActor",restore)

    def test_v27_follower_catchup_requires_safe_ground_and_sustained_separation(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        social=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        recovery=npc.split("bool AMoonfallWorldNPC::TrySafeFollowerCatchup(",1)[1].split(
            "void AMoonfallWorldNPC::WitnessNearbyDanger(",1)[0]
        for guard in ("HasAuthority()","bCompanionDowned","IsMovingOnGround()",
                      "IsRecentlyInCombatForAmbientAI()","ProjectPointToNavigation",
                      "Ground.ImpactNormal.Z<0.7","OverlapAnyTestByObjectType",
                      "LineTraceSingleByChannel(Sight","TeleportTo(Destination",
                      "bFollowerWaypointValid=false"):
            self.assertIn(guard,recovery)
        self.assertLess(recovery.index("OverlapAnyTestByObjectType"),recovery.index("TeleportTo(Destination"))
        self.assertIn("LocalCompanionStance==EMoonfallCompanionStance::Follow&&!bFollowerMoveOrdered",mode)
        self.assertIn("if(!bRecoverySafe)FollowerSeparatedAt=-1.f",mode)
        self.assertIn("CanRecoverFollower(Separation,Now-FollowerSeparatedAt,true)",mode)
        self.assertIn("NextFollowerCatchupAt=Now+5.f",mode)
        self.assertIn("distanceSquared>=1800.0*1800.0",policy)
        self.assertIn("separatedSeconds>=8.0",policy)
        self.assertIn("std::numeric_limits<int64>::max()",social)

    def test_v27_companion_gear_and_recovery_regressions(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        trade=hero.split("bool AMoonfallHeroPawn::TradeCompanionGear(",1)[1].split(
            "bool AMoonfallHeroPawn::CommitCompanionParty(",1)[0]
        self.assertIn("BestScore=GetItemPower(Old)",trade)
        self.assertIn("Score=GetItemPower(Code)",trade)
        self.assertIn("if(Score>BestScore)",trade)
        self.assertIn("Worn[I]=GetRawEquipmentSlotCode(I)",trade)
        self.assertIn("CanRemoveFullCopy(Code,Worn,",trade)
        self.assertIn("ProtectedCodes.Contains(Code)",trade)
        self.assertLess(trade.index("CanRemoveFullCopy"),trade.index("InventoryItemCodes.RemoveAt(Index)"))
        self.assertIn("if(!bFreshThreat&&!Hero->IsRecentlyInCombatForAmbientAI())",mode)
        self.assertIn("||Hero->bResidentContextOpen){FollowerSeparatedAt=-1.f;return;}",mode)
        self.assertIn("!FMath::IsFinite(Scout->CompanionHealth)",mode)
        self.assertIn("&& !bFreshThreat".replace(" ",""),mode.replace(" ",""))
        self.assertIn("Distance<=StopDistance&&bSameFloor",npc)
        self.assertIn("FMath::Abs(GetActorLocation().Z-Goal.Z)<=150.0",npc)
        self.assertIn("FMath::Max(0.0,Distance-StopDistance)",npc)

    def test_v27_guard_reports_remain_indirect_and_contextual(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        subsystem=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        report=subsystem.split("bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport(",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::ReportWitnessToGuard(",1)[0]
        for condition in ("R.bCrime","R.bDirectWitness","R.bWitnessReport","R.Hops<1",
                          "R.Confidence<40","R.ExpiresAt<=Time","NearbyCombat_",
                          "FMath::Square(1800.0)"):
            self.assertIn(condition,report)
        self.assertIn("R.Confidence>Report.Confidence",report)
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bReviewingCombatReport=false;",movement)
        self.assertIn("bGuard && !bInConversation",movement)
        self.assertIn("bReviewingCombatReport=Society->GetNearbyCombatReport",movement)
        self.assertIn('TEXT("Reviewing Reports")',movement)
        self.assertNotIn("WitnessNearbyDanger(",movement)
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split(
            "bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        self.assertIn("Nothing is confirmed yet.",talk)
        self.assertIn("I cannot say for certain.",talk)
        self.assertLess(talk.index("Now-LastDangerAt<85.f"),talk.index("GetNearbyCombatReport"))
        self.assertNotIn("ChangeResidentBond(",talk)
        self.assertNotIn("ReportWitnessToGuard(",talk)

    def test_v27_guard_watch_points_stay_inside_authored_patrol(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertLess(move.index("PauseResidentMotion("),move.index("GuardWatchPoint("))
        self.assertIn("!bSheltering && !bInConversation && !bHoldCompanion && !bNearHero",move)
        self.assertIn("!MoonfallLivingSimulation::Severe(Weather)",move)
        self.assertIn("GuardReport.Location-AuthoredHomeLocation",move)
        self.assertIn("GuardReport.Confidence,bReviewingCombatReport",move)
        for point in ("Side=-65.f; Front=0.f","Side=65.f; Front=0.f",
                      "Side=0.f; Front=45.f","Side=0.f; Front=-45.f"):
            self.assertIn(point,move)
        self.assertIn("AuthoredHomeLocation+FVector(Side,Front,0.f)",move)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",move)
        self.assertNotIn("MoveToLocation(",move)
        self.assertNotIn("SetActorLocation(",move)

    def test_resident_behavior_uses_weather_with_no_personal_tick(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("PrimaryActorTick.bCanEverTick = false;",npc)
        self.assertIn("AdvanceLivingRoutine(float Now,",npc)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",npc)
        self.assertIn("MoonfallLivingSimulation::ActivityFor(Role,Shift,Weather)",npc)
        self.assertIn("Now-LastDangerAt<85.f",npc)
        self.assertIn("if (bAmbientVisitor) return 0;",npc)
        self.assertIn("if (bAmbientVisitor || ResidentId.IsNone()",npc)
        self.assertIn("IsRecentlyInCombatForAmbientAI() const",hero)
        self.assertNotIn("GetAllActorsOfClass(",npc)

    def test_global_celestial_lighting_only_modifies_explicit_unique_sun(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        global_light=arena.split("void AMoonfallArena::UpdateCelestialGlobalLighting(",1)[1].split("\n}",1)[0]
        self.assertIn('ActorHasTag(FName(TEXT("MoonfallCelestial")))',global_light)
        self.assertIn("TaggedCount==1&&IsValid(Selected)",global_light)
        self.assertIn("EComponentMobility::Movable",global_light)
        self.assertNotIn("NewObject",global_light)
        self.assertNotIn("SetLightColor",global_light)
        self.assertLess(global_light.index("if(LastGlobalLightBucket==Bucket)return;"),global_light.index("Light->SetIntensity("))
        self.assertIn("LivingArena->UpdateCelestialGlobalLighting(CelestialNow);",mode)
        end=arena.split("void AMoonfallArena::EndPlay(",1)[1].split("\n}",1)[0]
        self.assertIn("Light->SetIntensity(CelestialBaseIntensity);",end)

    def test_celestial_wait_is_explicit_safe_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        wait=hero.split("bool AMoonfallHeroPawn::TryWaitCelestialHours(int32 Hours)",1)[1].split("\n}",1)[0]
        for guard in ("NM_Standalone","GetPlayerPawn(this,0)!=this","bWorldProgressSaveInProgress","IsRecentlyInCombatForAmbientAI()","IsMovingOnGround()","IsNearStartingSanctuary()","TActorIterator<AMoonfallEnemy>"):
            self.assertLess(wait.index(guard),wait.index("CelestialSavedPhase=MoonfallLivingSimulation::WaitCelestialClock"))
        self.assertLess(wait.index("if(!SaveWorldProgress())"),wait.index("CelestialSavedPhase=PreviousPhase;"))
        self.assertIn("CelestialSessionAnchor=PreviousAnchor;",wait)
        self.assertNotIn("SetGlobalTimeDilation",wait)

    def test_celestial_checkpoint_validation_and_respawn_no_rewind(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        writer=hero.split("bool AMoonfallHeroPawn::SaveWorldProgress()",1)[1].split("\n}",1)[0]
        reader=hero.split("bool AMoonfallHeroPawn::LoadWorldProgress()",1)[1].split("\n}",1)[0]
        self.assertIn("double CelestialClockSeconds = -1.0;",save)
        self.assertLess(writer.index("ValidCelestialSave(CelestialSavedPhase)"),writer.index("Save->CelestialClockSeconds=GetCelestialClockSeconds();"))
        self.assertLess(reader.index("ValidCelestialSave(Save->CelestialClockSeconds)"),reader.index("bWorldProgressLoadInProgress = true;"))
        self.assertLess(reader.index("TeleportTo(SavedCheckpoint"),reader.index("CelestialSavedPhase=Save->CelestialClockSeconds"))
        self.assertIn("if(!bWorldProgressInitialized){\n  CelestialSavedPhase=",reader)

    def test_regional_geometry_reserves_instances_and_weather_keeps_zone_identity(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        region=arena.split("void AMoonfallArena::CreateRegionalLandmarks()",1)[1].split(
            "void AMoonfallArena::UpdateRegionWeather(",1)[0]
        self.assertLess(region.index("Details->PreAllocateInstancesMemory("),
                        region.index("Details->AddInstance("))
        self.assertLess(region.index("RegionWeatherLights.SetNum(6);"),
                        region.index("RegionWeatherLights[Zone]=Light;"))
        self.assertNotIn("RegionWeatherLights.Add(Light)",region)
        weather=arena.split("void AMoonfallArena::UpdateRegionWeather(",1)[1].split(
            "void AMoonfallArena::BeginPlay()",1)[0]
        self.assertIn("RegionWeatherLights[Zone]",weather)
        self.assertIn("if (!IsValid(Light)) continue;",weather)
        self.assertIn("WeatherFor(Zone,Phase)",weather)
        self.assertIn("LastRegionWeatherPhase=-1;", region)
        self.assertIn("for (int32& WeatherId : AppliedRegionWeather) WeatherId=INDEX_NONE;", region)
        self.assertIn("LastRegionalCelestialHour=-1;", region)
        self.assertIn("const bool bHourChanged=LastRegionalCelestialHour!=Hour;",weather)
        self.assertIn("if (LastRegionWeatherPhase==Phase && !bHourChanged) return;",weather)
        self.assertLess(weather.index("if (AppliedRegionWeather[Zone]==WeatherId && !bHourChanged) continue;"),
                        weather.index("Light->SetLightColor(Tint);"))
        self.assertLess(weather.index("Light->SetIntensity(Intensity*MoonfallLivingSimulation::RegionalCelestialLightScale(Hour));"),
                        weather.index("AppliedRegionWeather[Zone]=WeatherId;"))
        self.assertIn("const int32 WeatherId=static_cast<int32>(Weather);", weather)
        self.assertLess(arena.index("DungeonRoad->PreAllocateInstancesMemory(30);"),
                        arena.index("DungeonRoad->AddInstance("))

    def test_regional_landmarks_and_weather_hud_are_budgeted(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        header=(SRC/"MoonfallArena.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        landscape=arena.split("void AMoonfallArena::CreateRegionalLandmarks()",1)[1].split(
            "void AMoonfallArena::BeginPlay()",1)[0]
        self.assertIn("Zone<6",landscape)
        self.assertIn("RegionLandmarkDetails=Details;",landscape)
        self.assertIn("Details->SetCollisionEnabled(ECollisionEnabled::NoCollision);",landscape)
        self.assertIn("Details->SetCullDistances(18000,28000);",landscape)
        self.assertIn("Light->SetCastShadows(false);",landscape)
        self.assertIn("Light->SetAttenuationRadius(3000.f);",landscape)
        self.assertIn("LastRegionWeatherPhase==Phase",landscape)
        self.assertIn("MoonfallLivingSimulation::WeatherFor(Zone,Phase)",landscape)
        self.assertIn("bEnableRegionalLandmarks = true;",header)
        self.assertIn("CreateRegionalLandmarks();",arena)
        quest=hud.split("// World-wide quest tracker,",1)[1].split(
            "// Compact circular resource HUD",1)[0]
        self.assertIn("MoonfallLivingSimulation::WeatherName(Climate)",quest)
        self.assertIn("CelestialMinute(Hero->GetCelestialClockSeconds())",quest)
        self.assertIn('TEXT("%02d:%02d | %s")',quest)
        self.assertIn("ClockMinute/60,ClockMinute%60",quest)
        self.assertNotIn("TActorIterator",quest)
        self.assertNotIn("GetAllActorsOfClass",quest)

    def test_bounded_round_robin_residents_do_not_starve(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("constexpr int ResidentBudget=20;",policy)
        self.assertIn("constexpr int ResidentRegistryBudget=128;",policy)
        self.assertIn("ResidentWindowIndex(int cursor,int step,int registered)",policy)
        self.assertIn("int32 NextResidentPulseIndex = 0;",header)
        self.assertIn("ProcessNearbyResidents(",pulse)
        self.assertIn("NextResidentPulseIndex,LivingResidents.Num()",pulse)
        self.assertIn("DistSq<=FMath::Square(1600.f)",pulse)
        self.assertIn("NPC->WitnessNearbyDanger(Now);",pulse)
        self.assertIn("NPC->AdvanceLivingRoutine(Now,HeroLocation,",pulse)
        self.assertIn("Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC",pulse)
        self.assertIn("while(inspected<registered && processed<ResidentBudget)",policy)
        self.assertIn("if(!isNearby(index))continue;",policy)
        self.assertIn("return ResidentWindowIndex(start,inspected,registered);",policy)
        self.assertIn("static_cast<long long>(cursor)+step",policy)
        self.assertIn("ResidentWindowIndex(std::numeric_limits<int>::max(),1,80)==48",policy)
        self.assertNotIn("for (int32 Step=0;Step<ResidentSlice;++Step)",pulse)
        self.assertIn("LivingResidents.Num() >= MoonfallLivingSimulation::ResidentRegistryBudget",mode)
        self.assertIn("Scanned<MoonfallLivingSimulation::ResidentRegistryBudget",pulse)
        self.assertNotIn("GetAllActorsOfClass(",pulse)

    def test_controller_npc_interaction_search_reaches_late_spawned_residents(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        search=hero.split("AMoonfallWorldNPC* AMoonfallHeroPawn::GetNearestResidentNPC() const {",1)[1].split(
            "void AMoonfallHeroPawn::CloseResidentContext()",1)[0]
        # The old first-64 cap made some of the 80 registered residents,
        # plus transient roadside visitors, impossible to select by controller.
        self.assertIn("for (TActorIterator<AMoonfallWorldNPC> It(GetWorld()); It; ++It)",search)
        self.assertNotIn("Checked < 64",search)
        self.assertNotIn("Checked <",search)
        self.assertIn("Candidate->CanHeroInteract(this)",search)
        self.assertIn("DistSq < BestDistSq",search)
        self.assertIn("constexpr int ResidentRegistryBudget=128;",policy)
        self.assertIn("Visitor->bAmbientVisitor=true;",mode)
        # Nearest-NPC lookups are input-triggered, never performed per frame.
        self.assertIn("AMoonfallWorldNPC* Resident = GetNearestResidentNPC();",
                      hero.split("void AMoonfallHeroPawn::OpenFocusedResidentContext()",1)[1])
        self.assertNotIn("GetNearestResidentNPC()",mode)

    def test_runtime_residents_register_without_permanent_actor_rescans(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        npc_h=(SRC/"MoonfallWorldNPC.h").read_text()
        self.assertIn("void RegisterLivingResident(AMoonfallWorldNPC* Resident);",header)
        self.assertIn("void UnregisterLivingResident(AMoonfallWorldNPC* Resident);",header)
        self.assertIn("void AMoonfallUnrealGameMode::RegisterLivingResident(",mode)
        self.assertIn("LivingResidents.ContainsByPredicate(",mode)
        self.assertIn("LivingResidents.Num() >= MoonfallLivingSimulation::ResidentRegistryBudget",mode)
        self.assertIn("LivingResidents.RemoveAll(",mode)
        self.assertIn("RegisterLivingResident(*It);",mode)
        self.assertIn("Mode->RegisterLivingResident(this);",npc)
        self.assertIn("Mode->UnregisterLivingResident(this);",npc)
        self.assertIn("virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;",npc_h)
        # The event visitor must be flagged before BeginPlay registration
        # can run, and must never be retained as a permanent resident.
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("SpawnActorDeferred<AMoonfallWorldNPC>",pulse)
        self.assertIn("Visitor->bAmbientVisitor=true;",pulse)
        self.assertIn("Visitor->FinishSpawning(SpawnTransform);",pulse)
        self.assertLess(pulse.index("Visitor->bAmbientVisitor=true;"),
                        pulse.index("Visitor->FinishSpawning(SpawnTransform);"))
        self.assertIn("if (!IsValid(Spawned)) return;",pulse)
        self.assertIn("if (!bAmbientVisitor)",npc)
        self.assertIn("if (!IsValid(Resident) || Resident->IsActorBeingDestroyed()",mode)
        self.assertNotIn("GetAllActorsOfClass(",mode)

    def test_six_regions_have_distinct_road_encounter_dialogue(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        rumor=mode.split("static const TCHAR* const RegionRumors[6] = {",1)[1].split("};",1)[0]
        for region in ("Ashen Wilds","Moonveil Forest","Hollow Depths",
                       "Iron Foundry","Frostbound Reach","Eclipse Wastes"):
            self.assertIn(region,rumor)
        self.assertEqual(rumor.count("TEXT("),6)
        self.assertIn("Visitor->Greeting=FText::FromString(Story);",mode)
        self.assertIn("MoonfallLivingSimulation::Severe(CurrentWeather)",mode)
        self.assertIn("if (Region>=0 && Region<6)",mode)
        self.assertNotIn("SaveWorldProgress",rumor)

    def test_cached_road_event_is_visible_without_scanning_or_blocking_quests(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hint=mode.split("FString AMoonfallUnrealGameMode::GetNearbyAmbientEventHint(",1)[1].split(
            "void AMoonfallUnrealGameMode::BeginPlay()",1)[0]
        self.assertIn("ActiveAmbientEncounter.Get()",hint)
        self.assertIn("FMath::Square(1250.f)",hint)
        self.assertIn("Visitor->bAmbientVisitor",hint)
        self.assertIn("ROAD EVENT: %s | APPROACH TO TALK",hint)
        self.assertIn("ROAD EVENT: HOSTILE CREATURE | DODGE OR LEAVE",hint)
        self.assertNotIn("TActorIterator",hint)
        self.assertNotIn("GetAllActorsOfClass",hint)
        self.assertIn("FString GetNearbyAmbientEventHint(",header)
        tracker=hud.split("// World-wide quest tracker,",1)[1].split(
            "// Compact circular resource HUD",1)[0]
        self.assertIn("GetNearbyAmbientEventHint(Hero->GetActorLocation())",tracker)
        self.assertIn("if (!EventHint.IsEmpty()) Context=EventHint;",tracker)
        self.assertIn("if (!bSanctuaryObjective && GetWorld())",tracker)
        self.assertIn('Context = TEXT("OPTIONAL: Exit via the south gate whenever ready");',tracker)
        self.assertIn("HudText(Objective,",tracker)
        self.assertNotIn("TActorIterator",tracker)

    def test_ambient_spawn_gate_includes_every_modal_without_freezing_existing_events(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        gate=pulse.split("const bool bModal=",1)[1].split("if (!MoonfallLivingSimulation::MayEncounter(",1)[0]
        for modal in ("bInventoryOpen","bOptionsOpen","bAtlasOpen","bCharacterStatsOpen",
                      "bSpellBookOpen","bResidentContextOpen","bTalentWebOpen"):
            self.assertIn("Hero->"+modal,gate)
        self.assertIn("Hero->FocusedResident.IsValid()",gate)
        self.assertIn("bCombatNearby",gate)
        self.assertLess(pulse.index("ShouldRetireAmbient("),pulse.index("const bool bModal="))
        self.assertLess(pulse.index("MayEncounter("),pulse.index("World->LineTraceSingleByChannel("))

    def test_one_global_pulse_and_bounded_roadside_encounters(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("PulseLivingWorld()",mode)
        self.assertIn("&AMoonfallUnrealGameMode::PulseLivingWorld, 4.f, true, 4.f",mode)
        self.assertIn("if (!bLivingResidentCacheInitialized)",mode)
        self.assertIn("Scanned<MoonfallLivingSimulation::ResidentRegistryBudget",mode)
        self.assertIn("RegisterLivingResident(*It);",mode)
        self.assertIn("NPC->AdvanceLivingRoutine(Now,HeroLocation,",mode)
        self.assertIn("NPC->WitnessNearbyDanger(Now);",mode)
        self.assertIn("LivingArena->UpdateRegionWeather(Now,CelestialNow);",mode)
        self.assertIn("MoonfallLivingSimulation::MayEncounter(",mode)
        self.assertIn("Hero->IsNearStartingSanctuary()",mode)
        self.assertIn("HeroLocation.Y > -1800.f",mode)
        self.assertIn("World->LineTraceSingleByChannel(",mode)
        self.assertIn("ActiveAmbientEncounter=Spawned;",mode)
        self.assertIn("NextAmbientEncounterAt=Now+150.f;",mode)
        self.assertIn("Spawned->SetLifeSpan(0.f);",mode)
        self.assertIn("ActiveAmbientExpiresAt=Now+100.f;",mode)
        self.assertIn("MoonfallAmbientEncounter",mode)
        self.assertIn("bAmbientVisitor=true;",mode)
        self.assertIn("FTimerHandle LivingWorldPulseTimer",header)
        self.assertIn("TWeakObjectPtr<AMoonfallWorldNPC>",header)
        self.assertIn("if (!bAmbientVisitor && Disposition",npc)
        self.assertNotIn("GetAllActorsOfClass(",mode)

    def test_dead_or_missing_pawn_still_retires_expired_events(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("const bool bHeroActive=IsValid(Hero) && Hero->IsPlayerControlled()",pulse)
        self.assertIn("Hero->Health>0.f;",pulse)
        self.assertIn("const bool bHeroReady=bHeroActive && !HeroLocation.ContainsNaN();",pulse)
        self.assertIn("const bool bTalkingToVisitor=bHeroReady && Hero->bResidentContextOpen",pulse)
        self.assertIn("const bool bNearbyMonsterBattle=bCombatNearby",pulse)
        self.assertIn("if (!IsValid(Active) || Active->IsActorBeingDestroyed())",pulse)
        self.assertIn("ActiveAmbientEncounter.Reset();",pulse)
        self.assertIn("ActiveAmbientExpiresAt=-1.f;",pulse)
        # Expiry happens before the invalid player returns. Previous code
        # returned early and could leak the one active ambient event forever.
        self.assertLess(pulse.index("ShouldRetireAmbient("),
                        pulse.index("if (!bHeroReady) return;"))
        self.assertLess(pulse.index("if (!bHeroReady) return;"),
                        pulse.index("NPC->AdvanceLivingRoutine(Now,HeroLocation,"))
        self.assertNotIn("Spawned->SetLifeSpan(100.f);",pulse)

    def test_road_encounters_follow_travel_without_crossing_region_edges(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("RoadEncounterOffset(float worldX,float travelVelocityX)",policy)
        self.assertIn("RegionFromWorldX(worldX+preferred)==region",policy)
        self.assertIn("RegionFromWorldX(worldX-preferred)==region",policy)
        self.assertIn("if(region<0)return 0.f;",policy)
        self.assertIn("HeroLocation.X,Hero->GetVelocity().X",pulse)
        self.assertIn("if (CandidateOffset==0.f) return;",pulse)
        self.assertIn("HeroLocation.X+CandidateOffset,-2500.f",pulse)
        self.assertIn("RegionFromWorldX(Candidate.X)!=Region",pulse)
        self.assertEqual(pulse.count("World->LineTraceSingleByChannel("),1)
        self.assertNotIn("HeroLocation.X+600.f,-2500.f",pulse)

    def test_encounter_lifetime_preserves_live_conversations_and_battles(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        for name in ("ActiveAmbientEncounter.Get()",
                     "Hero->bResidentContextOpen",
                     "Hero->FocusedResident.Get()==Active",
                     'Active->ActorHasTag(FName(TEXT("MoonfallAmbientEncounter")))',
                     "bCombatNearby","FMath::Square(1200.f)",
                     "ShouldRetireAmbient(",
                     "Active->Destroy();",
                     "ActiveAmbientEncounter.Reset();",
                     "ActiveAmbientExpiresAt=-1.f;"):
            self.assertIn(name,pulse)
        self.assertLess(pulse.index("ShouldRetireAmbient("),pulse.index("if (Now<NextAmbientEncounterAt) return;"))
        retire_branch=pulse.split("if (MoonfallLivingSimulation::ShouldRetireAmbient(",1)[1].split(
            "ActiveAmbientExpiresAt=-1.f;",1)[0]
        self.assertLess(retire_branch.index("Active->Destroy();"),
                        retire_branch.index("ActiveAmbientEncounter.Reset();"))
        self.assertIn("float ActiveAmbientExpiresAt = -1.f;",header)
        self.assertIn("!conversationActive&&!monsterBattleActive",policy)
        self.assertIn("Spawned->SetLifeSpan(0.f);",pulse)
        self.assertNotIn("Spawned->SetLifeSpan(100.f);",pulse)
        self.assertIn("ActiveAmbientExpiresAt=Now+100.f;",pulse)

    def test_waystation_contract_catalog_matches_spawned_residents(self):
        import re
        arena=(SRC/"MoonfallArena.cpp").read_text()
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        sites=arena.split("static const FWaystationSite Sites[6] = {",1)[1].split(
            "RegionalWaystationFloors->ClearInstances()",1)[0]
        rows=re.findall(r'\{TEXT\("([^"]+)"\), TEXT\("(waystation_[a-z]+)"\), TEXT\("[^"]+"\),\s*TEXT\("(waystation_[a-z_]+)"\), TEXT\("([^"]+)"\),\s*TEXT\("(waystation_[a-z_]+)"\), TEXT\("([^"]+)"\),[\s\S]*?, (\d+), (\d+)\}',sites)
        self.assertEqual(len(rows),6)
        entries=re.findall(r'\{"(waystation_[a-z_]+)", "([^"]+)", "[^"]+", "([^"]+)", (\d+)\}',journal)
        self.assertEqual(len(entries),12)
        by_id={key:(name,location.upper(),int(race)) for key,name,location,race in entries}
        self.assertEqual(len(by_id),12)
        self.assertEqual(len({row[1] for row in rows}),6)
        for location,_,scout,scout_name,companion,companion_name,scout_race,companion_race in rows:
            self.assertEqual(by_id[scout],(scout_name,location,int(scout_race)))
            self.assertEqual(by_id[companion],(companion_name,location,int(companion_race)))
        self.assertIn("RegionalWaystationRuins->SetCanEverAffectNavigation(false)",arena)
        self.assertIn("FVector(ZoneCenterX, -1800.f, -20.f), FVector(7.4f, 9.6f, 0.4f)",arena)
        self.assertIn("FVector(X, -2500.f, -20.f), FVector(13.5f, 9.f, 0.4f)",arena)
        # The camp floor and road overlap by 230 units and share Z=0.
        self.assertEqual((-2050)-(-2280),230)
        # Camp centers are far from the central arena and dungeon chamber strip.
        for zone in range(6):
            center=(zone*5+2-14.5)*1350
            self.assertGreater(abs(center)-370,1500)

    def test_story_only_residents_cannot_offer_unsaveable_contracts(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hero_h=(SRC/"MoonfallHeroPawn.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("bool SupportsResidentContract(FName ResidentId) const;",hero_h)
        self.assertIn("return IsNamedMoonfallResident(ResidentId);",hero)
        # The resident allowlist includes both Firstlight sanctuary NPCs.
        validator=hero.split("bool IsNamedMoonfallResident(FName Id) {",1)[1].split(
            "bool AMoonfallHeroPawn::SupportsResidentContract(",1)[0]
        self.assertIn("return NamedMoonfallResidentIds().Contains(Id);",validator)
        catalog=(SRC/"MoonfallQuestJournal.h").read_text()
        for name in ("CrossroadsGuide","FirstlightArchivist","FirstlightWatchkeeper"):
            self.assertIn('{"'+name+'",',catalog)
        builder=hero.split("const TArray<FName>& NamedMoonfallResidentIds() {",1)[1].split(
            "bool IsNamedMoonfallResident(FName Id) {",1)[0]
        self.assertIn("for (const auto& Entry : MoonfallQuestJournal::Residents)",builder)
        self.assertIn("Result.Add(FName(UTF8_TO_TCHAR(Entry.Id)))",builder)
        # Do not present quest offers for unknown editor-spawned or dynamic NPCs.
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split(
            "bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        self.assertIn("Hero->SupportsResidentContract(ResidentId)",talk)
        self.assertLess(talk.index("Hero->SupportsResidentContract(ResidentId)"),
                        talk.index("I have a task for you. Select Accept"))
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[1].split(
            "// Bounded, persistent faction relationship API.",1)[0]
        self.assertIn("if (Resident->bAmbientVisitor)",choice)
        self.assertIn("if (!SupportsResidentContract(Resident->ResidentId))",choice)
        self.assertIn("This resident has no contract.",choice)
        self.assertLess(choice.index("if (!SupportsResidentContract("),
                        choice.index("Resident->OfferResidentQuest(this)"))
        self.assertIn("const bool bNoContract = Resident->bAmbientVisitor ||",hud)
        self.assertIn("!Hero->SupportsResidentContract(Resident->ResidentId)",hud)
        self.assertIn('const FString QuestAction = bIslandTrader',hud)
        self.assertIn('IsValid(IslandPreview) && Resident->ActorHasTag',hud)
        self.assertIn('bNoContract ? TEXT("No contract")',hud)
        self.assertIn("bPersistentSaveWritesBlocked && !bWaterSwimming",choice)
        self.assertIn('const FString ContractStatus = bNoContract ? TEXT("None")',hud)
        self.assertIn('bNoContract ? TEXT("Talk to hear this resident',hud)
        # The save format and author-defined world geometry are untouched.
        self.assertIn('bool IsNamedMoonfallResident(FName Id)',hero)

    def test_ambient_visitors_do_not_show_false_quest_offers(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        talk=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(int32 Choice)",1)[1].split(
            "// Bounded, persistent faction relationship API.",1)[0]
        self.assertIn("if (Resident->bAmbientVisitor)",talk)
        self.assertIn("traveler has no contract",talk)
        self.assertLess(talk.index("if (Resident->bAmbientVisitor)"),
                        talk.index("const int32 State = GetResidentQuestState("))
        self.assertIn('TEXT("No contract")',hud)
        self.assertIn('TEXT("Road encounter  |  Talk to hear their story")',hud)
        self.assertIn("Resident->bAmbientVisitor ? 2",hud)
        self.assertIn("MoonfallLivingSimulation::Severe(Weather)",npc)
        self.assertIn("const bool bSheltering=",npc)

    def test_dungeon_gap_landmark_footprints_are_safe(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        policy=(SRC/"MoonfallRoadLandmarks.h").read_text()
        self.assertIn('#include "MoonfallRoadLandmarks.h"',arena)
        self.assertIn("MoonfallRoadLandmarks::Placements",arena)
        self.assertIn("static_assert(AllLandmarksSafe()",policy)
        self.assertIn("ClearDungeonFootprint(p.X)",policy)
        self.assertIn("for (int i=0; i<5; ++i)",policy)
        # Every requested region silhouette remains outside 900-unit lanes,
        # accounting for the largest 270-unit-wide landmark primitive.
        import re
        pieces=re.findall(r'\{(-?\d+)\.f,(-?\d+)\.f,([.\d]+)f\}',policy)
        self.assertEqual(len(pieces),8)
        for x,y,scale in pieces:
            x,y=int(x),int(y)
            self.assertGreater(float(scale),0)
            self.assertLess(y,-4000)
            self.assertGreater(y,-7000)
            self.assertTrue(all(abs(x-(i-2)*1350)>=600 for i in range(5)),
                            f"Landmark {x} overlaps a dungeon lane")

    def test_ambient_encounters_require_public_road_and_unlocked_combat(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        for guard in ("Hero->bCharacterStatsOpen", "Hero->bSpellBookOpen",
                      "Hero->FocusedResident.IsValid() || bCombatNearby",
                      "Ground.GetComponent()!=LivingArena->DungeonRoad",
                      "Ground.ImpactNormal.Z<0.7f", "Hero->IsNearStartingSanctuary()"):
            self.assertIn(guard,pulse)
        self.assertLess(pulse.index("Ground.GetComponent()!=LivingArena->DungeonRoad"),
                        pulse.index("World->SpawnActorDeferred<AMoonfallEnemy>("))
        self.assertIn("Spawned->SetLifeSpan(0.f);",pulse)
        self.assertIn("ActiveAmbientExpiresAt=Now+100.f;",pulse)

    def test_ambient_modal_and_spawn_lifecycle_guards(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady",1)[0]
        guide=pulse.split("const bool bGuideSafe=",1)[1].split("NextResidentPulseIndex=",1)[0]
        gate=pulse.split("const bool bModal=",1)[1].split("if (!MoonfallLivingSimulation::MayEncounter(",1)[0]
        for flag in ("bCharacterRacePageOpen","bCharacterRepPageOpen","bCharacterProfessionsPageOpen","bQuestLogOpen"):
            self.assertIn("!Hero->"+flag,guide)
            self.assertIn("Hero->"+flag,gate)
        self.assertIn("!Hero->IsActorBeingDestroyed()",pulse.split("const bool bHeroReady=",1)[0])
        enemy=pulse.split("Enemy->FinishSpawning(SpawnTransform);",1)[1].split("} else {",1)[0]
        self.assertIn("!Enemy->IsActorBeingDestroyed()",enemy)
        self.assertIn("FMath::IsFinite(Enemy->Health) && Enemy->Health>0.f",enemy)
        self.assertIn("else Enemy->Destroy();",enemy)
        self.assertLess(pulse.index("if (Spawned->IsActorBeingDestroyed()) return;"),pulse.index("ActiveAmbientEncounter=Spawned;"))

    def test_reactive_regional_danger_reuses_existing_scheduler(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady",1)[0]
        self.assertIn("StepRegionalPressure(RegionalPressure[Z]",pulse)
        self.assertIn("Hero->HasDefeatedDungeonBoss(Z,D)",pulse)
        self.assertIn("bCombatNearby&&LocalRegion==Z",pulse)
        self.assertIn("bCampaignReady=bHeroReady&&Hero->IsCompanionPartyRestoreReady()",pulse)
        self.assertLess(pulse.index("StepRegionalPressure"),pulse.index("if (!bHeroReady) return;"))
        self.assertLess(pulse.index("MayEncounter("),pulse.index("ReactiveEncounter("))
        self.assertLess(pulse.index("Ground.GetComponent()!=LivingArena->DungeonRoad"),pulse.index("ReactiveEncounter("))
        self.assertIn("PlannedEvent,CurrentWeather,Danger,RegionalBossVictories[Region]",pulse)
        self.assertNotIn("SetTimer(",pulse)
        self.assertIn('static_assert(StepRegionalPressure(58,true)==60',policy)
        self.assertIn('static_assert(ReactiveEncounter(EEvent::Monster,EWeather::Storm,10,5)==EEvent::Rescue',policy)

    def test_regional_routine_checks_exact_cautious_step_and_home_target(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("if(bRegionalHome||bRegionalWatch){Side=0.f;Front=0.f;}",move)
        self.assertIn("const FVector SafeStep=Step.GetClampedToMaxSize2D(RoutineStep);",move)
        self.assertIn("bSameFloorAsHero=FMath::Abs(HeroLocation.Z-GetActorLocation().Z)<=120.0",move)
        self.assertIn("bSameFloorAsHero&&FVector::DistSquared2D",move)
        self.assertIn("ExistingGround.ImpactNormal.Z<0.7",move)
        self.assertIn("Move.Z=Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z",move)
        self.assertIn("ActualMove.SizeSquared2D()>1.0",move)
        self.assertIn("FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f)",move)
        self.assertLess(move.index("AddActorWorldOffset(Move,true)"),move.index("RecordAnimationStep(AnimationBefore,Now,.4)"))
        self.assertIn("bMoving||bTravelPending)DesiredCue=NAME_None;",move)
        self.assertIn("bTravelPending?State::Idle",move)
        self.assertEqual(move.count("UpdateActivityPose(true,false,true);return;"),3)
        self.assertLess(move.index("RefreshActivityPresentation(NAME_None,Now)"),move.index("AddActorWorldOffset(Move,true)"))
        self.assertLess(move.index("RecordAnimationStep(AnimationBefore,Now,.4)"),move.index("UpdateActivityPose(!bMoved,false,true)"))
        self.assertNotIn("SetAnimationState(EMoonfallAnimationState::Walk,Now)",move)
        self.assertEqual(move.count("LineTraceSingleByChannel("),3)
        self.assertIn("if(bUsePersonalityRoutines||bSheltering||bHoldPost||bRoutineHome||bMaid||bCook||bInnkeeper||bVisiting||bReturningFromInn||bGuest||bGuide||bRegionalHome||bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork||bReviewingCombatReport||bInvestigatingCrime||(bGuard&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)>FMath::Square(65.0)))",move)
        self.assertIn("const FVector End=Start+SafeStep;",move)
        self.assertLess(move.index("Hit.ImpactNormal.Z<0.7"),move.index("AddActorWorldOffset(Move,true)"))
        self.assertLess(move.index("ExistingGround.ImpactPoint.Z"),move.index("AddActorWorldOffset(Move,true)"))
        self.assertNotIn("SetTimer(",move)

    def test_morality_visuals_use_existing_throttled_opt_in_rig(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        refresh=hero.split("void AMoonfallHeroPawn::RefreshImmersionVisual(",1)[1].split("bool AMoonfallHeroPawn::IsOwnedEquipmentVisual(",1)[0]
        self.assertIn("GetNetMode() == NM_DedicatedServer",refresh)
        self.assertIn("NextImmersionVisualRefreshAt = Now + 0.25;",refresh)
        for field in ("Radiance","Corruption","Angelic","Demonic"):
            self.assertIn('TEXT("Morality.'+field+'")',refresh)
            self.assertIn("CharacterRig->MaterialScalars.Contains("+field+"Control)",refresh)
            write="if(b"+field+")CharacterRig->SetRigMaterialScalar("+field+"Control,Visuals."+field+");"
            self.assertIn(write,refresh)
            self.assertLess(refresh.index("NextImmersionVisualRefreshAt = Now + 0.25;"),refresh.index(write))
        self.assertIn("AlignmentVisuals(MoralityAlignment)",refresh)
        self.assertNotIn("SetTimer(",refresh)
        self.assertNotIn("SetSkeletalMesh",refresh)

    def test_native_morality_adornments_are_cosmetic_bounded_and_reversible(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        header=(SRC/"MoonfallHeroPawn.h").read_text()
        visual=hero.split("void AMoonfallHeroPawn::RefreshMoralityAdornments()",1)[1].split("void AMoonfallHeroPawn::RefreshImmersionVisual",1)[0]
        cleanup=hero.split("void AMoonfallHeroPawn::ClearMoralityAdornments()",1)[1].split("void AMoonfallHeroPawn::RefreshMoralityAdornments",1)[0]
        for token in ("AlignmentAdornmentStage(MoralityAlignment)", "Stage!=CurrentMoralityAdornmentStage", "Feather<6", "Index<6", "ECollisionEnabled::NoCollision", "SetGenerateOverlapEvents(false)", "SetCanEverAffectNavigation(false)", "GetNetMode()==NM_DedicatedServer", "!bReduceMotion", "CrownFireSystem"):
            self.assertIn(token,visual)
        self.assertIn("MoralityAdornmentPieces.Reset()",cleanup)
        self.assertIn("MoralityCrownFire->DestroyComponent()",cleanup)
        self.assertIn("MoralityCrownGlow->DestroyComponent()",cleanup)
        self.assertIn("ClearMoralityAdornments();",visual)
        self.assertIn("RefreshMoralityAdornments();",hero)
        self.assertIn("UPROPERTY(Transient) TArray<UStaticMeshComponent*> MoralityAdornmentPieces",header)
        for forbidden in ("SetSkeletalMesh", "SetTimer(", "LaunchCharacter(", "MoralityAlignment=", "SaveWorldProgress("):
            self.assertNotIn(forbidden,visual)

    def test_stronghold_travel_requires_clearance_discovery_and_safe_confirmation(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        travel=hero.split("bool AMoonfallHeroPawn::RequestStrongholdTravel()",1)[1].split("void AMoonfallHeroPawn::ToggleAtlas()",1)[0]
        self.assertIn("GetDefeatedDungeonBossCount(Zone)==5",hero)
        self.assertIn("HasDiscoveredShrine(FName(StrongholdShrineIds[Zone]))",hero)
        self.assertIn("if(Now<StrongholdTravelConfirmAt)return false",travel)
        self.assertIn("IsRecentlyInCombatForAmbientAI()",travel)
        self.assertIn('if(Destination)return Reject(TEXT("INVALID DESTINATION"))',travel)
        self.assertIn("Enemy->GetActorLocation(),Target",travel)
        self.assertIn("OverlapBlockingTestByChannel(Target",travel)
        self.assertIn("TeleportTo(Target,GetActorRotation(),false,false)",travel)
        self.assertNotIn("RespawnCheckpointLocation=",travel)
        self.assertIn("CONFIRM TRAVEL [A]",hero)
        self.assertIn("GetStrongholdTravelLabel(Selected)",hud)
        self.assertIn("MoonfallStrongholdTravel::Button(Width,Height)",hud)
        self.assertIn("MoonfallStrongholdTravel::Button(PanelW,PanelH).Hit",hero)
        self.assertIn("RETURN TO MAP TO TRAVEL",hero)
        self.assertIn("StrongholdTravelStatusUntil",hero)
        self.assertIn("if (AtlasSelectedRegion != Slot / 5) {AtlasChronicleChapter = -1;ResetStrongholdTravelSelection();}",hero)
        self.assertIn("if (WorldChronicle.Valid)",hud)
        self.assertIn("static_assert(Button(300,240).Hit(151,85))",(SRC/"MoonfallStrongholdTravel.h").read_text())
        self.assertIn("CLEAR BOSSES %d/5",hero)
        self.assertIn("VISIT STRONGHOLD",hero)
        self.assertIn("StrongholdTravelConfirmAt+12.0",hero)
        self.assertIn("LineTraceSingleByChannel(Floor",travel)
        self.assertIn("Floor.ImpactNormal.Z<0.7f",travel)
        self.assertIn("Bounds.Intersect(LandingBounds)",travel)
        self.assertIn("OverlapBlockingTestByProfile(Target",travel)
        self.assertIn("PendingStrongholdTravelZone=INDEX_NONE; StrongholdTravelConfirmAt=0.0;",travel)
        for site in ("waystation_ashen","waystation_moonveil","waystation_hollows","waystation_foundry","waystation_frost","waystation_eclipse"):
            self.assertIn(site,hero)
            self.assertIn(site,arena)

    def test_regional_outposts_reuse_nonblocking_waystation_geometry(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        header=(SRC/"MoonfallArena.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("OutpostStage({75,60})==EOutpost::Bastion",policy)
        self.assertIn("OutpostStage({75,24})==EOutpost::Refuge",policy)
        self.assertIn("OutpostStage({-1,-1})==EOutpost::Unrecorded",policy)
        self.assertIn("AppliedWaystationOutpost[6]",header)
        self.assertIn("AppliedWaystationWelfare[Zone]==Tier&&AppliedWaystationOutpost[Zone]==OutpostTier",arena)
        self.assertIn("WelfarePillarScale(Welfare)*OutpostPillarScale(Outpost)",arena)
        self.assertIn("RegionalWaystationRuins->SetCollisionEnabled(ECollisionEnabled::NoCollision)",arena)
        self.assertIn("RegionalWaystationRuins->SetCanEverAffectNavigation(false)",arena)
        self.assertIn("OutpostLabel(OutpostStage(Territory))",hud)

    def test_territorial_influence_and_recovery_preserve_combat_pressure(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("TerritoryControl(1,2,{60,0},1023,0,4).Influence==100",policy)
        self.assertIn("TerritoryControl(2,2,{30,75},0,0,0).Influence==0",policy)
        self.assertIn("TerritorialRecovery(20,2,2,1023,2,4,true)==20",policy)
        self.assertIn("TerritorialRecovery(1,2,2,1023,2,4,false)==0",policy)
        self.assertIn("if(RecordedGovernment!=0)",mode)
        self.assertIn("TerritorialRecovery(RegionalPressure[Z],RecordedGovernment,Z",mode)
        self.assertIn("Regional Defense Patrol",mode)
        self.assertIn("TerritoryControl(Hero->RecordedChronicleEnding,Selected",hud)
        self.assertIn("Defense %d | Unrest %d",hud)

    def test_regional_security_preserves_event_budget_and_protected_residents(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalSecurity(2,2,60,0,0,0).Unrest==75",policy)
        self.assertIn("RegionalSecurity(1,2,40,1023,0,4).Unrest==5",policy)
        self.assertIn("SecurityEncounter(EEvent::Dispute,EWeather::Clear,{30,70},true,3)==EEvent::Patrol",policy)
        self.assertIn("SecurityEncounter(EEvent::Rescue,EWeather::Clear,{30,70},false,3)==EEvent::Rescue",policy)
        self.assertIn("SecurityEncounter(EEvent::Patrol,EWeather::Clear,{30,70},false,3)==EEvent::Patrol",policy)
        self.assertIn("SecurityEncounter(SupplyEvent,CurrentWeather,Security,bTradePact,Phase",mode)
        self.assertIn("PlannedEvent==MoonfallLivingSimulation::EEvent::Dispute",mode)
        self.assertIn("MoonfallRegionalConflict",mode)
        self.assertIn("SecurityLabel(Security)",hud)
        self.assertIn("Guard %d | Unrest %d",hud)

    def test_integrated_political_market_and_government_reader(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        ui=(SRC/"MoonfallChronicleUI.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("static_assert(MarketPricesSafe()",money)
        self.assertIn("Price!=MerchantConfirmPrice||!Candidate.Debit(Price)",hero)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",hero)
        self.assertIn("PoliticalWelfare(2,2,1023,4,3)==4",policy)
        self.assertIn("GetRegionalPoliticalWelfare(",npc)
        self.assertIn("GetRegionalPoliticalWelfare(Zone)",arena)
        self.assertIn("NextChapter(6,0,1,true)==7",ui)
        self.assertIn("Card.TabWidth*Card.TabCount",ui)
        self.assertIn("if(bPoliticalPage)",hud)
        self.assertIn("REGIONAL GOVERNMENT",hud)
        self.assertIn("Now-SupplyEscortLastNearbyAt>=20.f",mode)
        self.assertIn("SUPPLY ESCORT %d%%",mode)

    def test_supply_escort_rewards_are_once_per_region_and_saved(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        self.assertIn("EscortArrivalEligible(3,5)&&!EscortArrivalEligible(2,3)",policy)
        self.assertIn("RegionalEscortRewardMask=0",save)
        self.assertIn("RegionalEscortRewardMask=Save->RegionalEscortRewardMask",hero)
        self.assertIn("if(RegionalEscortRewardMask&Bit)return false",hero)
        self.assertIn("if(!SaveWorldProgress()){WalletCopper=Before;RegionalEscortRewardMask&=~Bit;return false;}",hero)
        self.assertIn("SupplyEscortOwner.Get()==Hero",mode)
        self.assertIn("EscortArrivalEligible(SupplyEscortNearbySteps,SupplyEscortTotalSteps)",mode)
        self.assertIn("bEscortComplete&&Hero->AwardSupplyEscortCoins(DeliveredRegion)",mode)
        self.assertIn("Escort supply trader",hud)

    def test_moving_supply_delivery_uses_existing_ambient_slot(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("CaravanDestinationX(-20000.f,0,-1.f)==-19520.f",policy)
        self.assertIn("!CanAdvanceCaravan(EWeather::Storm,0,false,false)",policy)
        self.assertIn("!CanAdvanceCaravan(EWeather::Clear,0,true,false)",policy)
        self.assertIn("DeliveredSupplyPressure(2)==0",policy)
        self.assertIn("Trader->AdvanceFollowerToward(ActiveSupplyDestination,Now,40.f,75.f)",mode)
        arrival=mode.split("if(bArrived){",1)[1].split("Trader->Greeting",1)[0]
        self.assertIn("DeliveredSupplyPressure(RegionalPressure[ActiveSupplyRegion])",arrival)
        self.assertIn("ActiveSupplyRegion=INDEX_NONE",arrival)
        self.assertIn("Now<ActiveAmbientExpiresAt",mode)
        self.assertIn("GetRegionalDanger(ActiveSupplyRegion),bTalkingToVisitor,bCombatNearby",mode)

    def test_regional_supply_reuses_danger_and_exact_levy_quote(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalSupply(0,1,65,3)==ESupply::Critical",policy)
        self.assertIn("SupplyEncounter(EEvent::Rescue,EWeather::Clear,0,EDiplomacy::Accord,true)==EEvent::Rescue",policy)
        self.assertIn("SupplyStockPrice(MaxCoins,110)==0",money)
        quote=hero.split("int64 AMoonfallHeroPawn::GetMerchantTradeQuote() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantTradeItemText",1)[0]
        buy=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertIn("GetMerchantMarketQuote(GetMerchantStockCode()).Price",quote)
        self.assertIn("GetMerchantMarketQuote(Code)",buy)
        self.assertIn("GetMerchantSupplyPercent(),GetMerchantDiplomaticDiscount(),GetMerchantChronicleRegime()",hero)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",buy)
        self.assertIn("SupplyEncounter(DiplomaticEvent,CurrentWeather,Danger,Relation,bTradePact)",mode)
        self.assertIn("SupplyLabel(Supply)",hud)

    def test_diplomatic_influence_requires_completed_treaties(self):
        simulation=(SRC/"MoonfallLivingSimulation.h").read_text()
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("DiplomaticInfluenceRank(1)==0",simulation)
        self.assertIn("DiplomaticInfluenceRank(1023)==5",simulation)
        self.assertIn("RegionalTradePrivilege(1023,2)==5",simulation)
        self.assertIn("StockLevy(DiplomaticStockPrice(100,5),2)==10",money)
        quote=hero.split("int64 AMoonfallHeroPawn::GetMerchantTradeQuote() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantTradeItemText",1)[0]
        self.assertIn("GetMerchantMarketQuote(",quote)
        self.assertLess(quote.index("MerchantTradeMode==2"),quote.index("GetMerchantMarketQuote("))
        buy=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertIn("GetMerchantMarketQuote(Code)",buy)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",buy)
        self.assertIn("InfluenceTitle(Rank)",hud)

    def test_diplomatic_quest_chain_is_derived_and_bounded(self):
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("DiplomacyStart=PathStart+PathCount",journal)
        self.assertIn("NextDiplomaticQuest(1023)==-1",journal)
        self.assertIn("NextDiplomaticQuest(RegionalTreatyMask)",hero)
        self.assertIn("Mask.Add(J::DiplomacyStart+Diplomatic)",hero)
        self.assertIn("C.TrackedCount+(bTrackPath?1:0)<J::MaxTracked",hero)
        self.assertIn("J::DiplomacyProgress(Hero->RegionalTreatyMask",hud)
        self.assertIn("Obtain both delegate signatures",hud)

    def test_bilateral_treaties_require_both_distinct_delegate_signatures(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        self.assertIn("TreatyComplete(3,0)&&!TreatyComplete(1,0)&&!TreatyComplete(3,1)",policy)
        self.assertIn("!ValidTreatyMask(1024,1)&&!ValidTreatyMask(1,0)",policy)
        self.assertIn("RegionalTreatyMask=0",save)
        self.assertIn("ValidTreatyMask(Save->RegionalTreatyMask,Save->RecordedChronicleEnding)",hero)
        self.assertIn("RegionalTreatyMask=Save->RegionalTreatyMask",hero)
        sign=hero.split("bool AMoonfallHeroPawn::EndorseRegionalTreaty(",1)[1].split("int32 AMoonfallHeroPawn::GetResidentContextRowCount()",1)[0]
        self.assertIn("if(RegionalTreatyMask&Signature)return false",sign)
        self.assertIn("if(!SaveWorldProgress()){RegionalTreatyMask=Previous;return false;}",sign)
        self.assertIn("!Resident->CanHeroInteract(this)",sign)
        self.assertIn("TreatyRelation(BaseRelation,Hero->RegionalTreatyMask",mode)
        self.assertIn("GetDiplomaticChoiceText(Row)",hud)
        self.assertIn("TreatyRelation(BorderRelation(Selected,Selected-1",hud)

    def test_diplomacy_uses_existing_danger_and_encounter_budget(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("BorderRelation(1,0,1,0,65)==BorderRelation(0,1,1,65,0)",policy)
        self.assertIn("BorderRelation(1,3,3,0,65)==EDiplomacy::Unknown",policy)
        self.assertIn("DiplomaticEncounter(EEvent::Merchant,EWeather::Storm,0,EDiplomacy::Rival)==EEvent::Merchant",policy)
        self.assertIn("DiplomaticEncounter(EEvent::Rescue,EWeather::Clear,0,EDiplomacy::Rival)==EEvent::Rescue",policy)
        self.assertIn("RegimeEncounter(ReactiveEvent,CurrentWeather,Danger,Regime)",mode)
        self.assertIn("DiplomaticEncounter(RegimeEvent,CurrentWeather,Danger,Relation)",mode)
        self.assertIn("BorderNeighbor(Region,CandidateOffset)",mode)
        self.assertIn("BorderRelation(Selected,Selected-1",hud)
        self.assertIn("BorderRelation(Selected,Selected+1",hud)

    def test_regional_leadership_reuses_protected_authored_residents(self):
        policy=(SRC/"MoonfallChronicle.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        for delegate in ("waystation_ashen_artisan","waystation_moonveil_scholar",
                         "waystation_hollows_tinker","waystation_foundry_tinker",
                         "waystation_frost_scholar","waystation_eclipse_elder"):
            for source in (policy,arena,journal):
                self.assertIn(delegate,source)
        self.assertIn("RecordedEnding(ending,discovered,defeated)?&Governments",policy)
        office=npc.split("// Existing delegates retain their native roles",1)[1].split("// Public aftermath",1)[0]
        self.assertIn("!bWarningSpoken&&!bAmbientVisitor",office)
        self.assertIn("RegionalDelegates[Zone].Id",office)
        self.assertIn("Government->Address",office)
        self.assertNotIn("SocialRole=",office)
        self.assertNotIn("SaveWorldProgress(",office)
        self.assertIn("RegionalGovernment(Selected,Hero->RecordedChronicleEnding",hud)

    def test_provincial_development_spends_only_funded_reserves(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("DevelopmentCost(int rank)",money)
        self.assertIn("InvestDevelopment(999,0).Rank==0",money)
        self.assertIn("ValidDevelopment(Rank,Save->RecordedChronicleEnding)",hero)
        self.assertIn("RegionalDevelopmentRanks=Save->RegionalDevelopmentRanks",hero)
        purchase=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertLess(purchase.index("InvestDevelopment(PreviousTreasury+CollectedLevy,PreviousDevelopmentRank)"),purchase.index("if(!SaveWorldProgress())"))
        self.assertIn("RegionalDevelopmentRanks[TreasuryRegion]=PreviousDevelopmentRank",purchase)
        self.assertIn("GetRegionalPoliticalWelfare(MoonfallLivingSimulation::RegionFromWorldX",npc)
        self.assertIn("DevelopmentWelfare(Development,RecordedChronicleEnding)",hero)
        self.assertIn("Public works: %d/3",hud)

    def test_regional_treasury_only_records_committed_levies(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalTreasuryCopper={0,0,0,0,0,0}",save)
        self.assertIn("ValidTreasury(Balance,Save->RecordedChronicleEnding)",hero)
        self.assertIn("RegionalTreasuryCopper=Save->RegionalTreasuryCopper",hero)
        self.assertIn("Save->RegionalTreasuryCopper=RegionalTreasuryCopper",hero)
        purchase=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertIn("MerchantTradeMode==1&&GetMerchantChronicleRegime()==2",purchase)
        self.assertIn("RegionFromWorldX(Resident->AuthoredHomeLocation.X)",purchase)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",purchase)
        self.assertLess(purchase.index("PreviousTreasury+CollectedLevy"),purchase.index("if(!SaveWorldProgress())"))
        self.assertIn("RegionalTreasuryCopper[TreasuryRegion]=PreviousTreasury;",purchase)
        self.assertIn("StockLevy(101,2)==11",money)
        self.assertIn("TreasuryCredit(MaxCoins-3,10)==3",money)
        self.assertIn("Levy reserve:",hud)

    def test_chronicle_regime_prices_only_new_stock(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        quote=hero.split("int64 AMoonfallHeroPawn::GetMerchantTradeQuote() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantTradeItemText",1)[0]
        self.assertIn("GetMerchantMarketQuote(",quote)
        self.assertLess(quote.index("MerchantTradeMode==2"),quote.index("GetMerchantMarketQuote("))
        self.assertIn("MoonfallMoney::Valid(Entry.Price)?Entry.Price:0",quote)
        self.assertIn("MerchantTradeMode==0)return GetMerchantSaleQuote()",quote)
        self.assertIn("RecordedEnding(RecordedChronicleEnding",hero)
        self.assertIn("Relief -10%",hero)
        self.assertIn("Levy +10%",hero)
        self.assertIn("RegimePurchasePrice(MaxCoins,2)==0",money)
        self.assertIn("GetMerchantTradeQuote(),EquipmentInventoryRevision",hero)
        self.assertIn("Price!=MerchantConfirmPrice||!Candidate.Debit(Price)",hero)

    def test_chronicle_regime_respects_existing_simulation_budget(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("if(Severe(weather)||danger<0||danger>=35)return event",policy)
        self.assertIn("GetRegionalPoliticalWelfare(MoonfallLivingSimulation::RegionFromWorldX",npc)
        self.assertIn("CachedChronicleRegime=0",npc)
        self.assertIn("RegimeGuardWatch(CachedChronicleRegime,GetLocalRegionalDanger()",npc)
        self.assertIn("if((bRegionalWatch||bRegimeWatch)&&Watch==WatchPoint::Unchanged)",npc)
        self.assertIn("bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork",npc)
        self.assertIn("RegimeEncounter(ReactiveEvent,CurrentWeather,Danger,Regime)",mode)
        self.assertIn("RecordedEnding(Hero->RecordedChronicleEnding",mode)

    def test_recorded_ending_drives_bounded_npc_aftermath(self):
        policy=(SRC/"MoonfallChronicle.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("ResidentAftermathLines[3][4]",policy)
        self.assertIn("index>=0&&index<4&&RecordedEnding(ending,discovered,defeated)",policy)
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split("bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertIn("ResolvedMood==Mood::Calm",mood)
        self.assertIn("!ActorHasTag(FName(TEXT(\"MoonfallIslandPreview\")))",mood)
        self.assertIn("MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding",mood)
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1]
        aftermath=talk.split("// Public aftermath",1)[1].split("// Alignment acknowledgement",1)[0]
        self.assertIn("!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor",aftermath)
        self.assertIn("Disposition!=TEXT(\"Hostile\")",aftermath)
        self.assertIn("ResidentAftermathLine(Hero->RecordedChronicleEnding",aftermath)
        self.assertIn("bMemorySpoken=true",aftermath)
        for forbidden in ("SaveWorldProgress(", "RewardResidentTrust(", "SetTimer(", "TakeDamage("):
            self.assertNotIn(forbidden,aftermath)

    def test_regional_aftermath_is_historical_and_gated(self):
        policy=(SRC/"MoonfallChronicle.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalAftermath[3][5]",policy)
        self.assertIn("zone<0||zone>=ActCount||!RecordedEnding(ending,discovered,defeated)",policy)
        self.assertIn("AllRegionalAftermathPresent()",policy)
        self.assertIn("Selected>=0&&Selected<5&&ChapterIndex==6&&ChronicleBeat",hud)
        self.assertIn("RecordedRegionalAftermath(Selected,Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated)",hud)
        self.assertIn("RecordedEnding(Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated)",hud)

    def test_morality_epilogue_commits_once_and_preserves_legacy_saves(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        policy=(SRC/"MoonfallChronicle.h").read_text()
        self.assertIn("int32 RecordedChronicleEnding=0",save)
        self.assertIn("EndingForAlignment(int score)",policy)
        self.assertIn("discovered==ValidDungeonBits&&defeated==ValidDungeonBits",policy)
        self.assertIn("ValidEnding(Save->RecordedChronicleEnding",hero)
        self.assertIn("RecordedChronicleEnding=Save->RecordedChronicleEnding",hero)
        victory=hero.split("bool AMoonfallHeroPawn::MarkDungeonBossDefeated(",1)[1].split("bool AMoonfallHeroPawn::HasDiscoveredDungeon(",1)[0]
        self.assertIn("if(bCompletesWorld&&RecordedChronicleEnding==0)",victory)
        self.assertLess(victory.index("EndingForAlignment(MoralityAlignment)"),victory.index("if (!SaveWorldProgress())"))
        self.assertIn("RecordedChronicleEnding=PreviousEnding",victory)
        self.assertIn("Selected==5&&ChapterIndex==6&&ChronicleBeat",hud)
        self.assertIn("RecordedEnding(Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated)",hud)

    def test_ascension_controller_and_bounded_presentation(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        header=(SRC/"MoonfallHeroPawn.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        press=hero.split("void AMoonfallHeroPawn::ControllerMoralityPowerPressed()",1)[1].split("float AMoonfallHeroPawn::GetAscensionCooldownRemaining()",1)[0]
        self.assertIn("if(bInventoryOpen){TriggerRacePower();return;}",press)
        self.assertIn("if(MoonfallWorldPolicy::IsAscensionHold(Held))ActivateMoralityAscension();",press)
        self.assertIn("else ActivateRacePower();",press)
        self.assertIn("Held>10.0",press)
        self.assertIn("AscensionHoldSeconds=0.65",policy)
        self.assertIn("AscensionPresentationSeconds=1.2f",policy)
        self.assertIn("AscensionEnvelope(AscensionAge,bReduceMotion)",hero)
        self.assertIn("bAscensionPoseApplied=AscensionCue>0.f",hero)
        self.assertIn("AscensionImpactSystems.Num()!=3",hero)
        self.assertIn("TryPlayBoundedSpellFX(AscensionImpactSystems[Index].Get()",hero)
        self.assertIn("TArray<TObjectPtr<UNiagaraSystem>> AscensionImpactSystems",header)
        self.assertNotIn("SetTimer",press)

    def test_ascension_cooldown_persistence_and_transaction_order(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("int64 AscensionReadyUtc=0",save)
        self.assertIn("Save->AscensionReadyUtc=AscensionWait>0.f",hero)
        self.assertIn("AscensionRemainingSeconds(Save->AscensionReadyUtc,NowUtc)",hero)
        self.assertIn("if(now<0||deadline<=now)return 0",policy)
        self.assertIn("deadline-now>60?60:deadline-now",policy)
        power=hero.split("bool AMoonfallHeroPawn::ActivateMoralityAscension()",1)[1].split("bool AMoonfallHeroPawn::ActivateRacePower()",1)[0]
        self.assertLess(power.index("Mana-=AscensionManaCost"),power.index("if(!SaveWorldProgress())"))
        self.assertLess(power.index("if(!SaveWorldProgress())"),power.index("Enemy->TakeSpellDamage"))
        self.assertIn("Mana=PreviousMana;Health=PreviousHealth;Stamina=PreviousStamina;AscensionReadyAt=PreviousReady",power)
        self.assertIn("ContactStillLocal(FVector::DistSquared(Origin,GetActorLocation()))",power)
        self.assertIn("Enemy->GetWorld()!=GetWorld()",power)
        self.assertEqual(power.count('Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))'),2)
        self.assertEqual(power.count('Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))'),2)

    def test_ascensions_are_bounded_and_share_one_cooldown(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        power=hero.split("bool AMoonfallHeroPawn::ActivateMoralityAscension()",1)[1].split("bool AMoonfallHeroPawn::ActivateRacePower()",1)[0]
        for token in ("HasAuthority()","IsCompanionPartyRestoreReady()","bResolvingCombatAction","bResidentContextOpen","Profile.Path==AscensionPath::Locked","Now<AscensionReadyAt","TInlineAllocator<5>","Cast<AMoonfallEnemy>","Contacts.Num()<Profile.Cap","LineTraceSingleByChannel","Contacts.IsEmpty()","Mana-=AscensionManaCost","AscensionReadyAt=Now+AscensionCooldown","Enemy->TakeSpellDamage","!bReduceMotion"):
            self.assertIn(token,power)
        self.assertLess(power.index("Contacts.IsEmpty()"),power.index("Mana-=AscensionManaCost"))
        self.assertLess(power.index("AscensionReadyAt=Now+AscensionCooldown"),power.index("Enemy->TakeSpellDamage"))
        for forbidden in ("CommitResidentCombatDamage","ResolvedMoralityChoices.Add","SpawnActor","SetTimer","TActorIterator"):
            self.assertNotIn(forbidden,power)
        self.assertIn("AscensionCooldown=60.f",policy)
        self.assertIn("AscensionManaCost=35.f",policy)
        self.assertIn("GetAscensionCooldownRemaining()",hud)

    def test_alignment_path_objectives_preserve_existing_quest_slots(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        self.assertIn("PathStart=ResidentCount+MoonfallWorldQuest::GoalCount",journal)
        self.assertIn("DiplomacyStart=PathStart+PathCount",journal)
        self.assertIn("EntryCount=DiplomacyStart+DiplomacyCount",journal)
        progress=hero.split("int32 AMoonfallHeroPawn::GetMoralityPathQuestProgress(",1)[1].split("MoonfallQuestJournal::FMask AMoonfallHeroPawn::GetActiveQuestMask()",1)[0]
        for token in ("IsCompanionPartyRestoreReady()","J::Residents","ResolvedMoralityChoices.Find","GetResidentQuestState(Key.Resident)==2","J::PathTarget(Path)"):
            self.assertIn(token,progress)
        for forbidden in ("SaveWorldProgress","ResolvedMoralityChoices.Add","TActorIterator","MoralityAlignment="):
            self.assertNotIn(forbidden,progress)
        self.assertIn("W::MaxVisible-C.TrackedCount-(bTrackPath?1:0)-(bTrackDiplomatic?1:0)",hero)
        self.assertIn("ManualQuestMask&GetActiveQuestMask()",hero)
        self.assertIn("for(int Id=0;Id<J::PathStart;++Id)",hud)
        self.assertIn("else if(Id>=J::PathStart&&Id<J::DiplomacyStart)",hud)
        self.assertIn("Goals.Indices[Row-Contracts.TrackedCount-(bTrackPath?1:0)-(bTrackDiplomatic?1:0)]",hud)
        self.assertIn("Mask.Has(J::PathStart+Path)",hud)
        self.assertIn("Mask.Has(J::DiplomacyStart+Diplomatic)",hud)
        self.assertIn("if(bTrackDiplomatic)Mask.Add(J::DiplomacyStart+Diplomatic)",hero)

    def test_waystation_architecture_and_authored_moral_roles(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        offer=hero.split("bool AMoonfallHeroPawn::CanOfferResidentMoralChoice()",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[0]
        for role in ("Citizen","Scholar","Elder","Scout"):
            self.assertIn('Role!=FName(TEXT("'+role+'"))',offer)
        self.assertIn("SupportsResidentContract(Resident->ResidentId)",offer)
        visual=arena.split("void AMoonfallArena::UpdateWaystationWelfare(",1)[1].split("void AMoonfallArena::UpdateRegionWeather(",1)[0]
        for token in ("GetInstanceCount()!=24","Zone<6","Zone*4","WelfarePillarScale(Welfare)","UpdateInstanceTransform","AppliedWaystationWelfare[Zone]==Tier","GetSettlementWelfareScore","WaystationWelfareSigns[Zone]","2400.f"):
            self.assertIn(token,visual)
        for forbidden in ("SpawnActor","NewObject","SetTimer","SaveWorldProgress","RegionalWaystationFloors"):
            self.assertNotIn(forbidden,visual)
        self.assertIn("LivingArena->UpdateWaystationWelfare(Hero)",mode)

    def test_local_welfare_presentation_reuses_existing_resident_budget(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        refresh=npc.split("void AMoonfallWorldNPC::RefreshLocalWelfare(",1)[1].split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[0]
        for token in ("NextLocalWelfareRefreshAt=Now+5.f","GetSettlementWelfareScore(ResidentId)","Environment.SettlementWelfare","NM_DedicatedServer","EMoonfallRigVisualTier::Minimal"):
            self.assertIn(token,refresh)
        for forbidden in ("SetTimer","SpawnActor","SaveWorldProgress","TActorIterator"):
            self.assertNotIn(forbidden,refresh)
        self.assertLess(mode.index("NPC->RefreshLocalWelfare(Hero,Now)"),mode.index("NPC->AdvanceLivingRoutine(Now,HeroLocation,"))
        self.assertIn("WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Distressed",npc)
        self.assertIn("WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Thriving",npc)
        self.assertIn("WelfareForDeeds(Resident->LocalWelfareScore)",hud)
        self.assertIn("!Hero->bResidentCompanionMenu&&DisplayContext==ContextStatus",hud)

    def test_local_settlement_welfare_uses_saved_deeds_only(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        welfare=hero.split("int32 AMoonfallHeroPawn::GetSettlementWelfareScore(",1)[1].split("int32 AMoonfallHeroPawn::GetResidentBond(",1)[0]
        for token in ("MoonfallQuestJournal::Residents","Entry.Location","GetResidentDialogueOutcome(Id)","HasResidentContractMemory(Id)","FNAME_Find"):
            self.assertIn(token,welfare)
        for forbidden in ("SaveWorldProgress","MoralityAlignment","FactionReputation","ResolvedMoralityChoices.Add","TActorIterator"):
            self.assertNotIn(forbidden,welfare)
        self.assertIn("WelfareForDeeds(Hero->GetSettlementWelfareScore(ResidentId))",npc)
        for tier in ("Distressed","Strained","Recovering","Thriving"):
            self.assertIn("SettlementWelfare::"+tier,npc)

    def test_moral_news_is_relayed_only_after_a_committed_choice(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[0]
        self.assertLess(choice.index("if(!SaveWorldProgress())"),choice.index("Society->PublishObservation"))
        self.assertIn("if(Weight!=0)",choice)
        self.assertIn("Resident->GetActorLocation(),false,600.f",choice)
        read=society.split("bool UMoonfallLivingWorldSubsystem::GetRelayedMoralNews(",1)[1].split("bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport(",1)[0]
        for token in ("R.bCrime","R.bDirectWitness","R.bWitnessReport","R.Hops<1","R.Hops>3","R.Confidence<40","R.ExpiresAt<=Time","MoralAid_","MoralThreat_"):
            self.assertIn(token,read)
        self.assertIn("Hero->GetResidentDialogueOutcome(News.Origin)",npc)
        self.assertIn("!bMemorySpoken&&!bWarningSpoken",npc)
        self.assertNotIn("SaveWorldProgress",read)
        share=society.split("bool UMoonfallLivingWorldSubsystem::ShareUsefulRumor(",1)[1].split("void UMoonfallLivingWorldSubsystem::CreditUsefulNews(",1)[0]
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralAid_"))',share)
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralThreat_"))',share)

    def test_personal_moral_memory_reads_only_committed_resident_history(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        memory=hero.split("int32 AMoonfallHeroPawn::GetResidentDialogueOutcome(",1)[1].split("bool AMoonfallHeroPawn::IsResidentDeathRecorded(",1)[0]
        self.assertEqual(memory.count("ResolvedMoralityChoices.Find(Key)"),2)
        self.assertEqual(memory.count("FNAME_Find"),2)
        self.assertIn("GetResidentQuestState(ResidentId)==2",memory)
        self.assertNotIn("SaveWorldProgress",memory)
        self.assertNotIn("ResolvedMoralityChoices.Add",memory)
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split("bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertLess(mood.index("ResolveMood("),mood.index("ApplyResidentMemoryMood("))
        self.assertLess(mood.index("ApplyResidentMemoryMood("),mood.index("ApplyMoralityMood("))
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1]
        self.assertIn("ThreatenedButHelped",talk)
        self.assertIn("!bMemorySpoken&&!bWarningSpoken",talk)
        self.assertIn('!bWarningSpoken&&!bAmbientVisitor&&Disposition!=TEXT("Hostile")',talk)

    def test_seraph_visuals_use_existing_bounded_runtime_and_morality_ui(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        visual=hero.split("void AMoonfallHeroPawn::RefreshMoralityAdornments()",1)[1].split("void AMoonfallHeroPawn::RefreshImmersionVisual",1)[0]
        for token in ("SeraphVisuals(MoralityAlignment,bCombat,bFinisher,bReduceMotion)", "MoralityAdornmentPieces.Num()==(bCrown?18:12)", "Index<12", "Seraph.WingSpread", "Seraph.CrownIntensity", "GetRelativeTransform().Equals"):
            self.assertIn(token,visual)
        self.assertIn('TEXT("Morality.SeraphEyes")',hero)
        self.assertIn('TEXT("Morality.SeraphRunes")',hero)
        self.assertIn("NextAlignmentMilestone(Alignment)",hud)
        self.assertIn("PreviewAlignmentTransition(Current,After)",hud)
        for token in ("Transition.WingsLost","Transition.CrownLost","Transition.WingsGained","Transition.CrownGained","MoralityRankLabel(RankForAlignment(After))"):
            self.assertIn(token,hud)
        for token in ("SeraphFinisherEnvelope(FinisherAge,bReduceMotion)","NextMoralityAdornmentRepairAt=RepairNow+2.0","bStageChanged||bDamagedLayout","SeraphFeatherMesh","SeraphCrownSpireMesh","SeraphCrownFireSystem","GetAsset()!=SelectedFire"):
            self.assertIn(token,visual)
        self.assertNotIn("SetTimer(",visual)
        self.assertNotIn("SetSkeletalMesh",visual)

    def test_resident_moral_dialogue_saves_cost_and_choice_together(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[0]
        self.assertIn("ValidResidentMoralDecision(Choice)",choice)
        self.assertIn("Salvage<Decision.Cost",choice)
        self.assertIn("Salvage-=Decision.Cost;",choice)
        self.assertLess(choice.index("ResolvedMoralityChoices.Add"),choice.index("if(!SaveWorldProgress())"))
        self.assertIn("MoralityAlignment=Before;Salvage=BeforeSalvage;ResolvedMoralityChoices.Remove",choice)
        self.assertIn("if(bHadBond)ResidentBonds.Add(Id,BeforeBond);else ResidentBonds.Remove(Id);",choice)
        self.assertIn("if(bResidentMoralMenu)return MoonfallWorldPolicy::ResidentMoralDecisionCount+1;",hero)
        self.assertIn("ResidentMoralDecisionFor(Row)",hud)
        self.assertIn("AlignmentAfterChoice(Current,Decision.Outcome,true,false)-Current",hud)
        self.assertIn("ResidentMoralBondAfter(Bond,Row)-Bond",hud)
        self.assertIn("ResidentMoralFactionAfter(Rep,Row)-Rep",hud)
        self.assertIn("if(bHadRep)FactionReputation.Add(Faction,BeforeRep);else FactionReputation.Remove(Faction);",choice)
        self.assertLess(choice.index("FactionReputation.Add(Faction,NextRep)"),choice.index("if(!SaveWorldProgress())"))
        self.assertIn("Hero->Salvage<Decision.Cost",hud)
        self.assertIn("AppliedDelta=MoralityAlignment-MoonfallWorldPolicy::ClampAlignment(Before)",choice)
        self.assertLess(choice.index("if(!SaveWorldProgress())"),choice.index("AppliedDelta="))
        self.assertIn("ResolvedMoralityChoices.Contains(DecisionId)",hero)
        self.assertIn("bResidentMoralMenu=false;",hero)

    def test_moral_dialogue_displays_absolute_morality_and_trust(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        header=hud.split("// Keep absolute values visible in both the choice list and confirmation.",1)[1].split("// Story-only, designer-placed residents",1)[0]
        moral=header.split("if(Hero->bResidentMoralMenu){",1)[1].split("} else if",1)[0]
        self.assertIn('TEXT("Morality %+d | Trust %+d")',moral)
        self.assertIn("MoonfallWorldPolicy::ClampAlignment(Hero->GetMoralityAlignment())",moral)
        self.assertIn("Hero->GetResidentBond(Resident->ResidentId)",moral)
        self.assertNotIn("PendingResidentMoralChoice",moral)
        self.assertNotIn("SaveWorldProgress",moral)
        self.assertIn("Resident->GetSocialDisposition(Hero)",header)
        self.assertIn("ResidentMoralBondAfter(Bond,Row)-Bond",hud)
        self.assertIn("MoralReview=Names[Pending]",hud)

    def test_moral_review_requires_deliberate_confirmation_and_cancel_is_default(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        header=(SRC/"MoonfallHeroPawn.h").read_text()
        action=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[1].split("if(bResidentVaultMenu)",1)[0]
        self.assertIn("PendingResidentMoralChoice=INDEX_NONE",header)
        self.assertIn("PendingResidentMoralChoice!=Choice",hero)
        self.assertIn("if(bResidentMoralMenu&&PendingResidentMoralChoice!=INDEX_NONE)return 2;",hero)
        self.assertIn("PendingResidentMoralChoice=Choice;ResidentContextSelection=1;",action)
        self.assertIn("ChooseResidentMoralOutcome(PendingResidentMoralChoice)",action)
        self.assertIn("if(Choice!=0)return false;",action)
        self.assertLess(action.index("PendingResidentMoralChoice=INDEX_NONE;"),action.index("ChooseResidentMoralOutcome("))
        self.assertNotIn("SaveWorldProgress(",action)
        self.assertEqual(hero.count("PendingResidentMoralChoice=INDEX_NONE; bResidentContextOpen = true;"),2)
        self.assertIn("bResidentMoralMenu=false;PendingResidentMoralChoice=INDEX_NONE;\n FocusedResident.Reset();",hero)
        self.assertIn("Confirm permanent decision",hud)
        self.assertIn("Return to choices",hud)
        self.assertIn("MoralReview=Names[Pending]",hud)
        self.assertIn("This decision is permanent",hud)

    def test_morality_is_persistent_and_quest_reward_is_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        schema=(SRC/"MoonfallPersistentSave.h").read_text()
        self.assertIn("UPROPERTY() int32 MoralityAlignment=0;",schema)
        self.assertIn("Save->MoralityAlignment=MoralityAlignment;",hero)
        self.assertIn("MoralityAlignment=Save->MoralityAlignment;",hero)
        self.assertIn("Save->MoralityAlignment!=MoonfallWorldPolicy::ClampAlignment(Save->MoralityAlignment)",hero)
        quest=hero.split("bool AMoonfallHeroPawn::CompleteResidentQuest(",1)[1]
        self.assertLess(quest.index("GetResidentQuestState(Resident->ResidentId) != 1"),quest.index("AlignmentAfterChoice(PreviousAlignment,MoonfallWorldPolicy::MoralityChoice::HelpResident,true,false)"))
        self.assertLess(quest.index("AlignmentAfterChoice(PreviousAlignment,MoonfallWorldPolicy::MoralityChoice::HelpResident,true,false)"),quest.index("if (!SaveWorldProgress())"))
        self.assertLess(quest.index("if (!SaveWorldProgress())"),quest.index("MoralityAlignment=PreviousAlignment;"))
        self.assertIn("Save->ResolvedMoralityChoices=ResolvedMoralityChoices;",hero)
        self.assertIn("ResolvedMoralityChoices=Save->ResolvedMoralityChoices;",hero)
        self.assertIn("UPROPERTY() TMap<FName,int32> ResolvedMoralityChoices;",schema)
        self.assertLess(quest.index("ResolvedMoralityChoices.Contains(DecisionId)"),quest.index("ResolvedMoralityChoices.Add(DecisionId"))
        self.assertLess(quest.index("ResolvedMoralityChoices.Add(DecisionId"),quest.index("if (!SaveWorldProgress())"))
        self.assertLess(quest.index("if (!SaveWorldProgress())"),quest.index("ResolvedMoralityChoices.Remove(DecisionId)"))


    def test_resident_combat_protection_uses_full_quest_catalog(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        header=(SRC/"MoonfallWorldNPC.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        protection=npc.split("bool AMoonfallWorldNPC::IsProtectedResident() const",1)[1].split("void AMoonfallWorldNPC::BeginPlay",1)[0]
        self.assertIn("MoonfallQuestJournal::Residents",protection)
        self.assertIn('SocialRole==FName(TEXT("Merchant"))',protection)
        self.assertIn("bEssentialQuestGiver",protection)
        for role in ("Blacksmith", "Innkeeper", "QuestGiver"):
            self.assertIn(f'SocialRole==FName(TEXT("{role}"))',protection)
        self.assertNotIn('SocialRole==FName(TEXT("Guard"))',protection)
        damage=protection.split("float AMoonfallWorldNPC::TakeDamage",1)[1]
        self.assertIn("virtual float TakeDamage(",header)
        self.assertIn("if(IsProtectedResident())return 0.f;",damage)
        self.assertIn("return Super::TakeDamage(DamageAmount,DamageEvent,EventInstigator,DamageCauser);",damage)
        self.assertLess(damage.index("if(IsProtectedResident())"),damage.index("Super::TakeDamage("))
        self.assertIn("bool bEssentialQuestGiver=false;",header)
        self.assertNotIn("GetResidentQuestState",protection)
        self.assertIn("static_assert(AlignmentAfterResidentKill(-990,true,false,false,25)==-1000",policy)

    def test_resident_offensive_spells_share_atomic_damage_and_preserve_cast_cost(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        cast=hero.split("bool AMoonfallHeroPawn::TryCast(",1)[1].split("bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(",1)[0]
        resident=cast.split("if(AMoonfallWorldNPC* Resident=Cast<AMoonfallWorldNPC>(Hit.GetActor()))",1)[1].split("}else{",1)[0]
        self.assertLess(cast.index("if (School != 3)"),cast.index("CommitResidentCombatDamage("))
        self.assertLess(cast.index("LineTraceSingleByChannel("),cast.index("CommitResidentCombatDamage("))
        self.assertLess(cast.index("if(Applied<=0.f)return false;"),cast.index("Mana -= Costs[School] * Multiplier;"))
        self.assertIn("ResolvedImpactDamage=Applied;",resident)
        self.assertIn("bResolvedKill=bResidentKill;",resident)
        self.assertNotIn("AwardConfirmedSkillMastery",resident)
        self.assertNotIn("ConfirmedLeechDamage =",resident)
        self.assertEqual(cast.count("OnSpellImpact("),1)
        primary,splash=cast.split("// Secondary damage is resolved only after a paid, confirmed primary hit.",1)
        self.assertEqual(primary.count("LineTraceSingleByChannel("),1)
        self.assertEqual(splash.count("LineTraceSingleByChannel("),1)
        self.assertIn("if(AppliedCount>=SplashPolicy.Cap)break;",splash)
        self.assertIn("&&Block.GetActor()!=Extra)continue;",splash)
        self.assertIn("if(ConfirmedLeechDamage>0.f&&FMath::IsFinite(SplashBase)&&SplashBase>0.f)",splash)
        self.assertNotIn("CommitResidentCombatDamage(",splash)
        self.assertLess(splash.index("&&Block.GetActor()!=Extra)continue;"),splash.index("Extra->TakeSpellDamage(Damage)"))

    def test_resident_melee_uses_protection_and_commits_morality_before_death(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        melee=hero.split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[1].split("void AMoonfallHeroPawn::MeleeAttack()",1)[0]
        self.assertEqual(melee.count("OnMeleeImpact("),1)
        self.assertIn("ResolveResidentMeleeHit(Resident,Attack.DamageScale,Hit.ImpactPoint);",hero)
        self.assertLess(melee.index("CommitResidentCombatDamage("),melee.index("OnMeleeSwing(Angle,Applied>0.f);"))
        self.assertNotIn("Resident->",melee.split("OnMeleeSwing(Angle,Applied>0.f);",1)[1])
        self.assertIn("Resident->IsProtectedResident()",hit)
        self.assertIn("Resident->bResidentDefeated",hit)
        self.assertIn("PreviousAlignment,true,false,false,25",hit)
        self.assertIn("MoralityAlignment=PreviousAlignment;",hit)
        self.assertLess(hit.index("if(!SaveWorldProgress())"),hit.index("Resident->bResidentDefeated=true"))
        self.assertLess(hit.index("Resident->bResidentDefeated=true"),hit.index("Resident->Destroy()"))
        self.assertNotIn("AwardConfirmedSkillMastery",hit)
        self.assertNotIn("TakeMeleeDamage",hit)
        self.assertIn("if (bResidentDefeated || !IsValid(Hero)",npc)

    def test_resident_death_ledger_is_atomic_and_reconciled_before_routines(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        query=hero.split("bool AMoonfallHeroPawn::IsResidentDeathRecorded(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        for token in ("IsCompanionPartyRestoreReady()", "Resident->bAmbientVisitor",
                      "Resident->IsProtectedResident()", "ResidentDeath.%s",
                      "ResolvedMoralityChoices.Find(Key)", "Id.Len()>82"):
            self.assertIn(token,query)
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        self.assertIn("!Resident->bAmbientVisitor&&!Resident->ResidentId.IsNone()",hit)
        self.assertIn("ResolvedMoralityChoices.Num()>=1024",hit)
        self.assertLess(hit.index("ResolvedMoralityChoices.Add(DeathKey"),hit.index("if(!SaveWorldProgress())"))
        self.assertLess(hit.index("ResolvedMoralityChoices.Remove(DeathKey)"),hit.index("Resident->bResidentDefeated=true"))
        self.assertIn("Save->ResolvedMoralityChoices=ResolvedMoralityChoices;",hero)
        self.assertIn("ResolvedMoralityChoices=Save->ResolvedMoralityChoices;",hero)
        self.assertIn("if(Hero->IsResidentDeathRecorded(this))return false;",npc)
        restore=npc.split("void AMoonfallWorldNPC::RestoreRecordedResidentDeath(",1)[1].split("void AMoonfallWorldNPC::BeginPlay()",1)[0]
        self.assertLess(restore.index("Hero->IsResidentDeathRecorded(this)"),restore.index("Destroy();"))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertLess(pulse.index("Retired.Add(Ref)"),pulse.index("RestoreRecordedResidentDeath(Hero)"))
        self.assertLess(pulse.index("RestoreRecordedResidentDeath(Hero)"),pulse.index("TryRestoreCompanionParty(Hero)"))

    def test_confirmed_resident_crime_uses_bounded_direct_witness_evidence(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        self.assertLess(hit.index("if(!SaveWorldProgress())"),hit.index("Mode->PublishResidentKillWitnesses(this,Resident)"))
        self.assertLess(hit.index("Resident->ResidentCombatHealth=After;"),hit.index("Mode->PublishResidentKillWitnesses(this,Resident)"))
        self.assertLess(hit.index("Mode->PublishResidentKillWitnesses(this,Resident)"),hit.index("Resident->Destroy()"))
        witness=mode.split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[1].split("void AMoonfallUnrealGameMode::UnregisterLivingResident(",1)[0]
        for token in ("Victim->IsProtectedResident()", "Victim->GetResidentCombatHealth()!=0.f",
                      "NPC==Victim", "NPC->bAmbientVisitor", "Hero->IsResidentDeathRecorded(NPC)",
                      "Distance>FMath::Square(700.0)", "if(Insert>=4)continue;",
                      "if(Candidates.Num()==4)Candidates.RemoveAt(3)",
                      "PublishObservation(NPC->ResidentId,RumorId,Crime,true,300.f)",
                      "NPC->WitnessNearbyDanger(Now)", "NextResidentCrimeSerial%1024"):
            self.assertIn(token,witness)
        self.assertEqual(witness.count("LineTraceSingleByChannel("),2)
        self.assertLess(witness.index("LineTraceSingleByChannel("),witness.index("PublishObservation("))
        self.assertNotIn("TActorIterator",witness)
        self.assertNotIn("ReportWitnessToGuard(",witness)

    def test_guard_combat_cues_are_optional_and_follow_committed_events(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        helper=mode.split("void PlayGuardCombatPresentation(",1)[1].split("AMoonfallUnrealGameMode::AMoonfallUnrealGameMode()",1)[0]
        for token in ("Guard->IsActorBeingDestroyed()", "NM_DedicatedServer",
                      "Guard->GetResidentCombatHealth()<=0.f", "bRigAvailable",
                      "EMoonfallRigVisualTier::Minimal", "PresentationCues.Contains(Cue)",
                      "PlayPresentationCue(Cue)"):
            self.assertIn(token,helper)
        self.assertNotIn("ApplyMoonfallDamage",helper)
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        self.assertLess(strike.index("WarnedGuard=Guard;GuardWarningAt=Now;"),strike.index('TEXT("Guard.WarnHalt")'))
        self.assertIn("if(!Hero->bReduceMotion)PlayGuardCombatPresentation",strike)
        self.assertLess(strike.index("Hero->ApplyMoonfallDamageFrom(8.f,From);"),strike.index('TEXT("Guard.Strike")'))
        self.assertIn("StrikeGuard.Get()",strike)
        self.assertNotIn("Hero->",strike.split("Hero->ApplyMoonfallDamageFrom(8.f,From);",1)[1])

    def test_guard_warning_visibility_and_hud_eligibility(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        read=mode.split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[1].split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[0]
        for token in ("Hero->IsActorBeingDestroyed()", "!FMath::IsFinite(Hero->Health)",
                      "Hero->Health<=0.f", "Hero->bResidentContextOpen",
                      "Guard->GetResidentCombatHealth()<=0.f",
                      "Hero->IsResidentDeathRecorded(Guard)", "Hero->FocusedResident.Get()==Guard",
                      "FMath::Square(160.0)", "FMath::Abs(From.Z-To.Z)>75.0",
                      "From.ContainsNaN()", "To.ContainsNaN()"):
            self.assertIn(token,read)
        self.assertNotIn("LineTrace",read)
        self.assertNotIn("ResetWarning",read)
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)
        self.assertLess(strike.index("LineTraceSingleByChannel("),strike.index("WarnedGuard=Guard;GuardWarningAt=Now;"))
        self.assertLess(strike.index("LineTraceSingleByChannel("),strike.index("Now-GuardWarningAt<4.0"))

    def test_guard_retaliation_requires_warning_contact_and_native_damage(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        for token in ("GetWantedSeconds(Hero)<=0","!HasGuardPursuitEvidence(Guard)",
                      "Hero->IsResidentDeathRecorded(Guard)", "FMath::Square(160.0)",
                      "WarnedGuard.Get()!=Guard","Now-GuardWarningAt>8.0",
                      "Now-GuardWarningAt<4.0","Now-LastGuardStrikeAt<8.0",
                      "Hero->ApplyMoonfallDamageFrom(8.f,From)"):
            self.assertIn(token,strike)
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)
        self.assertLess(strike.index("LineTraceSingleByChannel("),strike.index("Hero->ApplyMoonfallDamageFrom("))
        self.assertLess(strike.index("LastGuardStrikeAt=Now;ResetWarning();"),strike.index("Hero->ApplyMoonfallDamageFrom("))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertEqual(pulse.count("ResolveGuardConfrontation(Hero,ConfrontedGuard.Get())"),1)
        self.assertLess(pulse.index("SocialCandidates.Add(NPC);"),pulse.index("ResolveGuardConfrontation(Hero,ConfrontedGuard.Get())"))
        self.assertIn('TEXT("GUARD STRIKE | %ds")',hud)

    def test_modal_entry_immediately_cancels_only_own_guard_warning(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        cancel=mode.split("void AMoonfallUnrealGameMode::CancelGuardWarningForModalEntry(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        for token in ("!HasAuthority()", "Hero->GetWorld()!=GetWorld()",
                      "WantedSuspect.Get()!=Hero", "!IsGuardCombatSuspended(Hero)",
                      "WarnedGuard.Reset();GuardWarningAt=-1.0;"):
            self.assertIn(token,cancel)
        for token in ("WantedUntil=", "LastGuardStrikeAt=", "GuardPursuitExpiry.Reset"):
            self.assertNotIn(token,cancel)
        for token in ("if(bAtlasOpen)NotifyGuardModalEntry(this);",
                      "if(bInventoryOpen)NotifyGuardModalEntry(this);",
                      "if(bOptionsOpen)NotifyGuardModalEntry(this);",
                      "bTalentWebOpen=true;"):
            self.assertIn(token,hero)
        self.assertEqual(hero.count("NotifyGuardModalEntry(this);"),6)
        self.assertRegex(hero,r"bTalentWebOpen=true;\s+NotifyGuardModalEntry\(this\);")
        import re
        self.assertEqual(len(re.findall(r"bResidentContextOpen = true;\s+NotifyGuardModalEntry\(this\);",hero)),2)

    def test_guard_combat_suspends_for_modal_panels(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=mode.split("bool IsGuardCombatSuspended(",1)[1].split("void PlayGuardCombatPresentation(",1)[0]
        for token in ("IsPaused()", "bInventoryOpen", "bOptionsOpen", "bAtlasOpen",
                      "bCharacterStatsOpen", "bSpellBookOpen", "bResidentContextOpen",
                      "bTalentWebOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                      "bCharacterProfessionsPageOpen", "bQuestLogOpen"):
            self.assertIn(token,policy)
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        warning=mode.split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[1].split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[0]
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        for section in (pursuit,warning,strike):
            self.assertIn("IsGuardCombatSuspended(Hero)",section)
        self.assertLess(pursuit.index("IsGuardCombatSuspended(Hero)"),pursuit.index("bPursuitBudgetUsed=true;"))
        self.assertLess(strike.index("IsGuardCombatSuspended(Hero)"),strike.index("ResetWarning();return false;"))
        self.assertNotIn("LineTrace",policy)

    def test_blocked_guard_pursuit_rotates_only_after_complete_registry_pass(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("int32 BlockedPursuitIndex=INDEX_NONE;",pulse)
        self.assertIn("ResidentCountAtStart=LivingResidents.Num()",pulse)
        self.assertIn("ResidentWindowIndex(NextResidentPulseIndex,0,ResidentCountAtStart)",pulse)
        failed=pulse.index("if(bPursuitBudgetUsed)BlockedPursuitIndex=Index;")
        self.assertLess(pulse.index("if(TryAdvanceWantedGuard(NPC,Hero,bPursuitBudgetUsed))"),failed)
        self.assertLess(pulse.index("ConfrontedGuard=NPC;"),failed)
        rotate=pulse.index("NextResidentPulseIndex=MoonfallLivingSimulation::ResidentWindowIndex(BlockedPursuitIndex,1,ResidentCountAtStart);")
        for token in ("BlockedPursuitIndex!=INDEX_NONE", "ResidentCountAtStart>0",
                      "LivingResidents.Num()==ResidentCountAtStart",
                      "NextResidentPulseIndex==ResidentCursorAtStart"):
            self.assertLess(pulse.index(token,failed),rotate)
        self.assertLess(rotate,pulse.index("ResolveGuardConfrontation(Hero,ConfrontedGuard.Get())"))

    def test_guard_confrontation_turns_and_requires_frontal_contact(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("void AMoonfallUnrealGameMode::CancelGuardWarningForModalEntry(",1)[0]
        close=pursuit.split("if(Distance<=160.0)",1)[1].split("FVector Direction=Target-Start",1)[0]
        self.assertIn("ToSuspect.SizeSquared2D()<=1.0",close)
        self.assertIn("FMath::FixedTurn(FacingYaw,SuspectYaw,45.f)",close)
        self.assertLess(close.index("SetActorRotation"),close.index('TEXT("Confronting Suspect")'))
        warning=mode.split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[1].split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[0]
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        gate="FMath::Abs(FMath::FindDeltaAngleDegrees(FacingYaw,SuspectYaw))>60.f"
        self.assertIn(gate,warning)
        self.assertLess(strike.index(gate),strike.index("WarnedGuard=Guard;GuardWarningAt=Now;"))
        self.assertLess(strike.index(gate),strike.index("Hero->ApplyMoonfallDamageFrom("))
        self.assertNotIn("LineTrace",warning)
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)

    def test_guard_pursuit_validates_swept_progress_and_facing(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("void AMoonfallUnrealGameMode::CancelGuardWarningForModalEntry(",1)[0]
        move=pursuit.index("Guard->AddActorWorldOffset(Move,true);")
        for token in ("Ground.ImpactPoint.ContainsNaN()", "OldGround.ImpactPoint.ContainsNaN()",
                      "Ground.ImpactNormal.ContainsNaN()"):
            self.assertLess(pursuit.index(token),move)
        progress=pursuit.index("ActualMove.SizeSquared2D()<=1.0")
        self.assertLess(move,pursuit.index("Guard->GetActorLocation()-Start"))
        self.assertLess(move,progress)
        self.assertLess(progress,pursuit.index('TEXT("Pursuing Suspect")'))
        self.assertLess(progress,pursuit.index("FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f)"))
        self.assertEqual(pursuit.count("LineTraceSingleByChannel("),3)
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("if(bPursuitBudgetUsed)BlockedPursuitIndex=Index;",pulse)
        self.assertIn("if(!IsValid(NPC)||NPC->IsActorBeingDestroyed())return;",pulse)

    def test_guard_pursuit_budget_only_charged_after_cheap_eligibility(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        charge=pursuit.index("bPursuitBudgetUsed=true;")
        for token in ("bPursuitBudgetUsed||", "GetWantedSeconds(Hero)<=0",
                      "Guard->GetResidentCombatHealth()<=0.f",
                      "FMath::Square(500.0)", "FMath::Square(700.0)",
                      "MoonfallLivingSimulation::Severe"):
            self.assertLess(pursuit.index(token),charge)
        self.assertEqual(pursuit.count("bPursuitBudgetUsed=true;"),1)
        self.assertLess(charge,pursuit.index("LineTraceSingleByChannel("))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("TryAdvanceWantedGuard(NPC,Hero,bPursuitBudgetUsed)",pulse)
        self.assertNotIn("bPursuitBudgetUsed=true;",pulse)

    def test_guard_pursuit_requires_individual_evidence_and_bounded_safe_motion(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        for token in ("GetWantedSeconds(Hero)<=0","!HasGuardPursuitEvidence(Guard)",
                      "Hero->IsResidentDeathRecorded(Guard)", "FMath::Square(500.0)",
                      "FMath::Square(700.0)", "Distance<=160.0",
                      "FMath::Min(100.0,Distance-160.0)", "Ground.ImpactNormal.Z<0.7",
                      'TEXT("Pursuing Suspect")', 'TEXT("Confronting Suspect")'):
            self.assertIn(token,pursuit)
        self.assertEqual(pursuit.count("LineTraceSingleByChannel("),3)
        self.assertLess(pursuit.index("Ground.ImpactNormal.Z"),pursuit.index("Guard->AddActorWorldOffset(Move,true)"))
        self.assertNotIn("ApplyMoonfallDamage",pursuit)
        self.assertIn("GuardPursuitExpiry.Reset()",mode)
        self.assertIn("RecordGuardPursuitEvidence(Hero,Guard,Evidence.ExpiresAt)",mode)
        self.assertIn("RecordGuardPursuitEvidence(Hero,NPC,Evidence.ExpiresAt)",mode)
        self.assertIn("bPursuitBudgetUsed=true;",mode)
        self.assertIn("Mode->HasGuardPursuitEvidence(this)",npc)

    def test_wanted_status_requires_guard_evidence_and_expires_without_morality(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        read=mode.split("int32 AMoonfallUnrealGameMode::GetWantedSeconds(",1)[1].split("void AMoonfallUnrealGameMode::RecordWantedEvidence(",1)[0]
        self.assertIn("WantedSuspect.Get()!=Hero",read)
        self.assertIn("WantedUntil<=Now",read)
        self.assertIn("WantedUntil-Now,0.0,300.0",read)
        write=mode.split("void AMoonfallUnrealGameMode::RecordWantedEvidence(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        self.assertIn("UGameplayStatics::GetPlayerPawn(this,0)!=Hero",write)
        self.assertIn("FMath::Min(ExpiresAt,Now+300.0)",write)
        self.assertNotIn("Morality",write+read)
        report=mode.split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[1].split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[0]
        self.assertIn("Pending.Suspect.Get()!=Hero",report)
        self.assertLess(report.index("Society->ReportWitnessToGuard("),report.index("RecordWantedEvidence(Hero,Evidence.ExpiresAt)"))
        self.assertIn('TEXT("WANTED | Guard alert %d:%02d")',hud)
        self.assertIn("CrimeMode->GetWantedSeconds(Hero)",hud)

    def test_guard_investigation_requires_crime_evidence_and_bounded_patrol(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        evidence=world.split("bool UMoonfallLivingWorldSubsystem::GetGuardCrimeEvidence(",1)[1].split("bool UMoonfallLivingWorldSubsystem::RegisterEncounter(",1)[0]
        for token in ("!R.bCrime","R.ExpiresAt<=Time","ResidentCrime_",
                      "R.bDirectWitness&&!R.bWitnessReport&&R.Hops==0&&R.Confidence==100",
                      "!R.bDirectWitness&&R.bWitnessReport&&R.Hops==1&&R.Confidence==90",
                      "if(!bDirect&&!bReported)continue;", "FMath::Square(1800.0)"):
            self.assertIn(token,evidence)
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bGuard&&bUsePersonalityRoutines&&!bInConversation&&!bHoldCompanion",move)
        self.assertIn('LivingIntent=TEXT("Investigating Crime")',move)
        self.assertIn("CrimeEvidence.Location-AuthoredHomeLocation",move)
        self.assertIn("Direction.GetClampedToMaxSize2D(65.f)",move)
        self.assertIn("bInvestigatingCrime&&!bHoldPost&&!bSheltering&&!bNearHero",move)
        self.assertEqual(move.count("LineTraceSingleByChannel("),3)
        self.assertIn('return TEXT("Investigating Crime")',npc)
        self.assertNotIn("ApplyMoonfallDamage",move)

    def test_crime_reports_require_direct_evidence_and_live_guard_contact(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        report=mode.split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[1].split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[0]
        for token in ("PendingCrimeReports.RemoveAt(0)", "!Evidence.bCrime",
                      "!Evidence.bDirectWitness", "Evidence.bWitnessReport",
                      "Evidence.Confidence!=100", 'Candidate->SocialRole!=FName(TEXT("Guard"))',
                      "Candidate->SettlementId!=Witness->SettlementId",
                      "Hero->IsResidentDeathRecorded(Candidate)", "FMath::Square(300.0)",
                      "Known.bDirectWitness||Known.bWitnessReport", "PendingCrimeReports.Add(Pending)"):
            self.assertIn(token,report)
        self.assertIn("Pending.LastBlockedGuard=Guard;",report)
        self.assertIn("if(AfterBlocked)Guard=AfterBlocked;",report)
        self.assertIn("else if(bPassedBlocked)Guard=FirstEligible?FirstEligible:RetryGuard;",report)
        self.assertIn("TWeakObjectPtr<AMoonfallWorldNPC> LastBlockedGuard;",header)
        self.assertEqual(report.count("LineTraceSingleByChannel("),1)
        self.assertLess(report.index("LineTraceSingleByChannel("),report.index("Society->ReportWitnessToGuard("))
        self.assertNotIn("TActorIterator",report)
        self.assertIn("TInlineAllocator<32>> PendingCrimeReports",header)
        publish=mode.split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[1].split("void AMoonfallUnrealGameMode::UnregisterLivingResident(",1)[0]
        self.assertIn("PendingCrimeReports.Num()<32",publish)
        self.assertLess(publish.index("Society->PublishObservation("),publish.index("PendingCrimeReports.Add("))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertEqual(pulse.count("ProcessResidentCrimeReport(Hero);"),1)
        self.assertLess(pulse.index("ProcessResidentCrimeReport(Hero);"),pulse.index("TryRestoreCompanionParty(Hero)"))

    def test_crossroads_service_roles_preserve_merchant_routines(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        residents=arena.split("const FResident Residents[] = {",1)[1].split("};",1)[0]
        self.assertIn('{TEXT("Anvilkeeper"), 3, TEXT("StoneHearth"), TEXT("Blacksmith"), FVector(-1100.f,-350.f,60.f)}',residents)
        self.assertIn('{TEXT("Pip Hearthfoot"), 4, TEXT("Wanderers"), TEXT("Innkeeper"), FVector(-850.f,-350.f,60.f)}',residents)
        self.assertEqual(residents.count("{TEXT("),12)
        helper=npc.split("bool IsMerchantServiceRole(FName Role)",1)[1].split("bool AMoonfallWorldNPC::IsProtectedResident",1)[0]
        for role in ("Merchant","Blacksmith","Innkeeper"):
            self.assertIn(f'Role==FName(TEXT("{role}"))',helper)
        self.assertNotIn('Role==FName(TEXT("Guard"))',helper)
        self.assertIn("IsMerchantServiceRole(SocialRole)?RegionRole::Merchant",npc)
        self.assertIn("const bool bMerchant=IsMerchantServiceRole(SocialRole);",npc)
        self.assertIn("else if (IsMerchantServiceRole(SocialRole)) Role=ERole::Merchant;",npc)
        self.assertEqual(npc.count("IsMerchantServiceRole(SocialRole)"),8)
        self.assertIn('Welcome=IsMerchantServiceRole(SocialRole)?TEXT(" Your good name',npc)
        self.assertIn('IsMerchantServiceRole(SocialRole)?TEXT(" Trade continues',npc)
        self.assertIn("IsMerchantServiceRole(SocialRole)?ResidentAftermathRole::Service",npc)

    def test_warning_recipients_prioritize_eligible_guards(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertIn("Distance>=FMath::Square(300.0)",helper)
        self.assertIn("FindUsefulRumor(Speaker->ResidentId,Other->ResidentId,&Priority)",helper)
        self.assertIn('WarningRecipientTier(Priority,Other->SocialRole==FName(TEXT("Guard")))',helper)
        self.assertIn("Tier<BestTier||(Tier==BestTier&&Distance>=BestDistance)",helper)
        self.assertIn("if(OutPriority)*OutPriority=0;",source)
        self.assertIn("if(OutPriority)*OutPriority=BestPriority;",source)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)

    def test_priority_messenger_rotation_is_bounded(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        warning=source.split("bool UMoonfallLivingWorldSubsystem::HasPriorityWarning(",1)[1].split("FName UMoonfallLivingWorldSubsystem::FindUsefulRumor",1)[0]
        self.assertIn("SocialSpeakerCursor%4==0",helper)
        self.assertIn("Offset<FMath::Min(4,Candidates.Num())",helper)
        self.assertIn("HasPriorityWarning(Candidate->ResidentId)",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)
        self.assertIn("R.bCrime||R.bWitnessReport||R.Location.ContainsNaN()",warning)
        self.assertIn("R.ExpiresAt-Time)>100",warning)

    def test_warning_priority_preserves_relay_and_evidence_gates(self):
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        selector=source.split("FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(",1)[1].split("bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport",1)[0]
        self.assertLess(selector.index("R.bCrime"),selector.index("NewsPriority("))
        self.assertLess(selector.index("Known.bDirectWitness"),selector.index("NewsPriority("))
        self.assertIn("!R.bWitnessReport&&!R.Location.ContainsNaN()",selector)
        self.assertIn("Priority==BestPriority&&R.ExpiresAt>BestExpiry",selector)
        self.assertIn("NewsPriority(Confidence,bDanger,R.ExpiresAt-Time)",selector)

    def test_regional_guard_watch_uses_bounded_sectors_and_reports(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("(bReviewingCombatReport||bRegionalWatch||bRegimeWatch)",move)
        self.assertIn("GuardReport.Confidence,bReviewingCombatReport)",move)
        self.assertIn("RegionalWatchSector(GetTypeHash(ResidentId))",move)
        self.assertIn("AuthoredHomeLocation+FVector(Side,Front,0.f)",move)
        self.assertIn("!bSheltering && !bInConversation && !bHoldCompanion && !bNearHero",move)
        self.assertIn("static_assert(RegionalWatchSector(4u)==RegionalWatchSector(0u)",policy)

    def test_adaptive_defense_memory_is_observation_only(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        policy=(SRC/"MoonfallEliteTactics.h").read_text()
        self.assertIn("LearnedDefense.Observe(bParried?1:2,Now);",enemy)
        self.assertIn("(bPerfectDodge || bParried)",enemy)
        self.assertIn("LearnedDefense = {};",enemy)
        self.assertIn("Preferred!=LastBossAttackPattern",enemy)
        self.assertIn("LearnedDefense.Consume(Now);",enemy)
        self.assertIn("static_assert(TestDefenseMemory()",policy)
        self.assertIn("NextResponseAt=Now+12.f",policy)


    def test_companion_learns_bounded_defensive_priority(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("Memory.Observe(Now);",mode)
        self.assertIn("Memory.PreferDefense(Now,Role)",mode)
        self.assertIn("ThreatAge>=0.f&&ThreatAge<=2.f&&CanAssist(LearnedThreat,ThreatAge)",mode)
        self.assertIn("CompanionLearnedThreatAt=-1.0;CompanionLearnedThreatCount=0;",mode)
        self.assertIn("(role==0||role==1)&&Count>=2",policy)
        self.assertIn("now-LastAt<1.0",policy)
        self.assertIn("now-LastAt<=8.0",policy)

    def test_persistent_personal_danger_memory_is_bounded_and_expires(self):
        schema=(SRC/"MoonfallNpcSocialSave.h").read_text()
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("Save->Version!=1&&Save->Version!=2&&Save->Version!=3&&Save->Version!=4",session)
        self.assertIn("Save->Version=4;",session)
        self.assertIn("if(Save->Version>=2)",session)
        self.assertIn("TArray<FMoonfallSavedNpcDanger> DangerEntries",schema)
        self.assertIn("Save->DangerEntries.Num()>MaxObservers",session)
        self.assertIn("CandidateDanger.Contains(Entry.Resident)",session)
        self.assertIn("DangerMemory=MoveTemp(PreviousDanger)",session)
        self.assertIn("Memory.Num()>=512",world)
        self.assertIn("Entry->ExpiresUtc<=Time",world)
        self.assertIn("Entry->ExpiresUtc>Time+300",world)
        self.assertIn("Society->RememberResidentDanger(ResidentId",npc)
        self.assertIn("Society->GetRememberedDanger(ResidentId,Region)",npc)

    def test_shared_danger_learning_is_local_credible_and_temporary(self):
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        body=world.split("int32 UMoonfallLivingWorldSubsystem::GetSharedDanger(",1)[1].split("bool UMoonfallLivingWorldSubsystem::ResetNpcSocialSession",1)[0]
        for guard in ("R.bCrime","R.bDirectWitness","R.bWitnessReport","R.Hops!=1","R.Confidence<70",
                      "R.ExpiresAt<=Time","RegionFromWorldX(R.Location.X)!=Region","FMath::Square(1200.0)"):
            self.assertIn(guard,body)
        self.assertIn("35+Remaining*35/180",body)
        self.assertNotIn("RememberResidentDanger(",body)
        self.assertIn("Society->GetSharedDanger(ResidentId,AuthoredHomeLocation,Region)",npc)

    def test_faction_news_respects_mutual_trust_and_existing_budget(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertIn("Speaker->SettlementId.IsNone()",helper)
        self.assertIn("!Speaker->FactionId.IsNone()",helper)
        self.assertIn("GetNpcRelationship(Other->ResidentId,Speaker->ResidentId,ListenerAttitude)",helper)
        self.assertIn("FMath::Square(300.0)",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)
        self.assertIn("static_assert(!CanExchangeSettlementNews(false,false,100,100)",policy)
        self.assertIn("static_assert(!CanExchangeSettlementNews(false,true,-1,0)",policy)

    def test_regional_resident_routines_preserve_existing_priorities(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        lookup=npc.split("int32 AMoonfallWorldNPC::GetLocalRegionalDanger()",1)[1].split("void AMoonfallWorldNPC::WitnessNearbyDanger",1)[0]
        for guard in ("bAmbientVisitor","!bUsePersonalityRoutines","AuthoredHomeLocation.Y>-1800.f",'TEXT("Firstlight")'):
            self.assertIn(guard,lookup)
        routine=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("!bInConversation&&!bHoldCompanion&&!bSheltering&&!bHoldPost",routine)
        self.assertIn("if(bUsePersonalityRoutines||bSheltering||bHoldPost||bRoutineHome||bMaid||bCook||bInnkeeper||bVisiting||bReturningFromInn||bGuest||bGuide||bRegionalHome||bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork||bReviewingCombatReport||bInvestigatingCrime||(bGuard&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)>FMath::Square(65.0)))",routine)
        self.assertIn("RegionalRoutineStepLimit(Regional)",routine)
        self.assertIn("RegionalAllowsSocial(NPC->GetLocalRegionalDanger())",mode)
        self.assertLess(mode.index("if(bRecruited||ReturningCompanion.Get()==NPC)return;"),mode.index("NPC->AdvanceLivingRoutine(Now,HeroLocation,"))
 
    def test_companion_reconciliation_uses_bounded_navigation_and_valid_threats(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("\n}",1)[0]
        self.assertIn("CanCompanionSupportOffensively(Scout->CompanionHealth)",strike)
        self.assertIn("!CanAssist(Enemy,Age)",strike)
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)
        move=npc.split("bool AMoonfallWorldNPC::AdvanceFollowerToward(",1)[1].split("bool AMoonfallWorldNPC::TrySafeFollowerCatchup(",1)[0]
        self.assertEqual(move.count("LineTraceSingleByChannel("),3)
        self.assertEqual(move.count("FindPathToLocationSynchronously("),1)
        self.assertIn("FollowerStepBudget(Remaining,FollowerLastStep",move)
        self.assertIn("FollowerBlockedSteps>=7?2:FollowerBlockedSteps+1",move)
        self.assertIn("FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f)",move)
        self.assertIn("CompanionTravelFormation(Velocity.SizeSquared2D()",mode)

    def test_pack_coordination_isolates_floors_and_practice_actors(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        block=enemy.split("// Small-pack coordination:",1)[1].split("// Alternate quick strikes",1)[0]
        for guard in ("Other->ActorHasTag(PracticeSimulationTag)","AllyPosition.ContainsNaN()",
                      "FMath::Abs(AllyPosition.Z-PackOrigin.Z)>100.0"):
            self.assertLess(block.index(guard),block.index("++ConsideredAllies;"))
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32",block)
        self.assertEqual(block.count("TActorIterator<AMoonfallEnemy>"),1)
        self.assertIn("ShouldYieldAttackSlot(NearbyWindingAllies)",block)
        self.assertIn("AddActorWorldOffset(Offset,true,&YieldHit)",block)

    def test_ranged_projectile_preserves_target_and_collision_boundaries(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        self.assertIn("LockedRangedAimPoint=HeroPosition+",enemy)
        self.assertIn("SpawnedProjectile->Initialize(this,Hero,ProjectileDamage",enemy)
        self.assertIn("if(Hero!=IntendedHero.Get())return;",projectile)
        impact=projectile.split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[1]
        self.assertIn("if(bResolved||!HasAuthority()||IsActorBeingDestroyed()||!GetWorld())return;",impact)
        self.assertLess(impact.index("if(bResolved||!HasAuthority()"),impact.index("bResolved=true;"))
        self.assertIn("InitialLifeSpan=3.5f;",projectile)
        self.assertIn("PrimaryActorTick.bStartWithTickEnabled=false;",projectile)
        self.assertIn("bArcaneMotion=bSpellcaster&&",projectile)
        self.assertIn("SetActorTickEnabled(bArcaneMotion)",projectile)
        self.assertIn("bSweepCollision=true;",projectile)
        self.assertLess(projectile.index("bResolved=true;",projectile.index("void AMoonfallEnemyProjectile::ResolveHeroImpact")),projectile.index("Hero->ApplyMoonfallDamageFrom("))

    def test_ranged_shooter_revalidates_after_projectile_spawn_callbacks(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        block=enemy.split("AMoonfallEnemyProjectile* SpawnedProjectile=nullptr;",1)[1].split("if (bBoss) DrawDebugSphere",1)[0]
        guard=block.split("SpawnedProjectile->FinishSpawning(ProjectileTransform);",1)[1].split("bComboSecondHitPending=false;",1)[0]
        for token in ("!IsValid(this)","IsActorBeingDestroyed()","!GetWorld()",
                      "!FMath::IsFinite(Health)","Health<=0.f","!HasLiveEncounterParent()"):
            self.assertIn(token,guard)
        self.assertIn("return;",guard)
        self.assertLess(block.index("!HasLiveEncounterParent()"),block.index("OnRangedProjectileFired("))

    def test_projectile_callbacks_validate_collision_and_retire_blocked_shots(self):
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        overlap=projectile.split("void AMoonfallEnemyProjectile::HandleBeginOverlap(",1)[1].split("void AMoonfallEnemyProjectile::HandleComponentHit(",1)[0]
        hit=projectile.split("void AMoonfallEnemyProjectile::HandleComponentHit(",1)[1].split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[0]
        for body,component in ((overlap,"OverlappedComponent!=Collision"),(hit,"HitComponent!=Collision")):
            for guard in ("bResolved","!HasAuthority()","IsActorBeingDestroyed()","!IsValid(Collision)",component):
                self.assertLess(body.index(guard),body.index("ResolveHeroImpact(OtherActor)"))
        self.assertLess(hit.index("!Hit.bBlockingHit"),hit.index("ResolveHeroImpact(OtherActor)"))
        self.assertLess(hit.index("OtherActor==IntendedHero.Get()"),hit.index("ResolveHeroImpact(OtherActor)"))
        self.assertLess(hit.index("ResolveHeroImpact(OtherActor)"),hit.index("bResolved=true;"))
        self.assertLess(hit.index("bResolved=true;"),hit.index("Destroy();"))

    def test_boss_minion_pair_is_bounded_and_parent_owned(self):
        dungeon=(SRC/"MoonfallDungeonLayout.cpp").read_text()
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        boss=dungeon.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(",1)[1]
        self.assertIn("HasAuthority()&&Rank>=3",boss)
        self.assertIn("MinionIndex<2",boss)
        self.assertIn("MinionAttempt<3",boss)
        self.assertIn("Minion->EncounterBoss=Boss",boss)
        self.assertIn("BossMinions.Num()!=2) RollbackBossMinions()",boss)
        self.assertIn("if(HasAuthority()&&!HasLiveEncounterParent()){Destroy();return;}",enemy)
        self.assertIn("Parent->DungeonChamberIndex==DungeonChamberIndex",enemy)
        self.assertIn("bParentWinding || MoonfallPackTactics::ShouldYieldAttackSlot",enemy)
        self.assertIn("!Enemy->HasLiveEncounterParent()",projectile)

    def test_atlas_mastery_completion_requires_all_orbs_and_trails(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        start=hud.index("const bool bRegionMasteryComplete=")
        block=hud[start:hud.index("DrawText(MasteryProgress",start)]
        self.assertIn("Orbs==MoonfallSkillMastery::RouteOrbsPerRegion",block)
        self.assertIn("&& Trails==MoonfallSkillMastery::TrailsPerRegion",block)
        self.assertIn('TEXT("COMPLETE %d/%d | %d/%d")',block)
        self.assertIn('TEXT("ORBS %d/%d | TRAILS %d/%d")',block)

    def test_ambient_greetings_rotate_without_new_encounter_state(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady",1)[0]
        self.assertIn("EncounterDialogueVariant(Region,Phase)",pulse)
        for name in ("MerchantGreetings","PatrolGreetings","WayfarerGreetings","DisputeGreetings"):
            greetings=pulse.split(name+"[3]={",1)[1].split("};",1)[0]
            self.assertEqual(greetings.count('TEXT("'),3)
            self.assertIn("FText::FromString("+name+"[DialogueVariant])",pulse)
        self.assertIn("RegionRumors[Region]",pulse)
        self.assertNotIn("SetTimer(",pulse)

class AtlasResolutionContract(unittest.TestCase):
    def test_atlas_scaling_and_input_use_same_logical_space(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        atlas=hud.split("if (Hero->bAtlasOpen) {",1)[1].split("if (Hero->bOptionsOpen) {",1)[0]
        self.assertIn("MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY)",atlas)
        self.assertIn("AtlasPointerX=AtlasViewport.ToLogical(AtlasPointerX)",atlas)
        self.assertIn("AtlasPointerY=AtlasViewport.ToLogical(AtlasPointerY)",atlas)
        self.assertIn("Size*AtlasScale",atlas)
        self.assertIn("J::PageRows(AtlasViewport.Height)",atlas)
        clicks=hero.split("// Keep hit tests in sync with MoonfallCombatHUD's Atlas panel.",1)[1].split("// All native modal panels own their mouse input",1)[0]
        self.assertIn("MouseX=AtlasViewport.ToLogical(MouseX);MouseY=AtlasViewport.ToLogical(MouseY);",clicks)
        self.assertIn("MoonfallQuestJournal::PageRows(AtlasViewport.Height)",clicks)
        self.assertIn("J::PageRows(AtlasViewport.Height)",hero)

class ResidentResolutionContract(unittest.TestCase):
    def test_resident_scaled_hover_and_click_share_geometry(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        panel=hud.split("// Native Canvas resident menu.",1)[1].split("if (Hero->bAtlasOpen)",1)[0]
        self.assertIn("MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY)",panel)
        self.assertIn("GetResidentContextPanelHeight(ResidentViewport.Height)",panel)
        self.assertIn("CursorX=ResidentViewport.ToLogical(CursorX);CursorY=ResidentViewport.ToLogical(CursorY);",panel)
        self.assertIn("Size*ResidentScale",panel)
        self.assertIn("false,ResidentScale);",panel)
        surface=hero.split("bool AMoonfallHeroPawn::HasResidentContextPointerSurface(",1)[1].split("\n}",1)[0]
        self.assertIn("ViewportWidth=ResidentViewport.Width;ViewportHeight=ResidentViewport.Height;",surface)
        click=hero.split("if (!HasResidentContextPointerSurface(Width,Height)",1)[1].split("\n}",1)[0]
        self.assertIn("MouseX=ResidentViewport.ToLogical(MouseX);MouseY=ResidentViewport.ToLogical(MouseY);",click)
        self.assertIn("GetResidentContextPanelHeight(ResidentViewport.Height)",click)
        self.assertLess(click.index("ResidentViewport.ToLogical(MouseX)"),click.index("GetResidentContextActionBounds("))

    def test_casual_npc_conversations_use_existing_bounded_social_pulse(self):
        mode = (SRC / "MoonfallUnrealGameMode.cpp").read_text()
        source = (SRC / "MoonfallLivingWorldSubsystem.cpp").read_text()
        helper = mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertIn("bNews?2+MoonfallWorldPolicy::WarningRecipientTier",helper)
        self.assertIn("!bSameSettlement||Speaker->bAmbientVisitor||Other->bAmbientVisitor",helper)
        self.assertLess(helper.index("LineTraceSingleByChannel("),helper.index("Society->ShareCasualConversation("))
        self.assertIn("OnAmbientConversation",helper)
        self.assertIn("PeerDialogueLine(",helper)
        self.assertIn("SetPeerLine(Tone,SpeechContext);",helper)
        self.assertIn("Roll,&Outcome,SelectedContext,&PreviousSharedContext",helper)
        self.assertIn("RecallSharedContext(PreviousContextText.Get(),Mutual,Outcome.IsNone(),SelectedContext.IsNone(),Roll)",helper)
        self.assertIn("RecallSharedHistory(PreviousSharedCount,PreviousSharedMask,Mutual,Outcome.IsNone(),SelectedContext.IsNone(),Roll)",helper)
        self.assertIn("if(*History)SpeechContext=FName(UTF8_TO_TCHAR(History));",helper)
        self.assertLess(helper.index("Society->ShareCasualConversation("),helper.index("RecallSharedContext("))
        self.assertIn("if(OutPreviousContext)*OutPreviousContext=R.LastSharedContext;",source)
        self.assertIn("const unsigned LineVariant=SpeakerSeed+ChoiceWindow;",helper)
        self.assertIn("PeerConversationReply(ToneText.Get(),ContextText.Get(),LineVariant)",helper)
        self.assertIn("Speaker->LastPeerReplyLine=*Reply.Listener?",helper)
        self.assertIn("Speaker->LastPeerClosingLine=*Reply.Closing?",helper)
        self.assertIn("Observer->LastPeerReplyLine=FText::GetEmpty();Observer->LastPeerClosingLine=FText::GetEmpty();",helper)
        self.assertLess(helper.index("Speaker->LastPeerClosingLine="),helper.index("Speaker->OnAmbientConversation("))
        self.assertIn('SetPeerLine(FName(TEXT("Romantic")),Cue);',helper)
        self.assertIn("SelectedNewsPriority>=156",helper)
        self.assertLess(helper.index("Society->ShareUsefulRumor"),helper.index("SetPeerLine(NewsTone,"))
        self.assertNotIn("LastSpokenLine",helper)
        casual = source.split("bool UMoonfallLivingWorldSubsystem::CanShareCasualConversation(",1)[1].split("bool UMoonfallLivingWorldSubsystem::HasPriorityWarning",1)[0]
        for token in ("Attitude<=-20","R.Score>-20","Time-R.LastAmbientTrustAt>=60.0","Relationships.Num()<512","List->Num()<64","SocialExchangeDelta(Score,bSharedActivity,Outcome,Profile)","AdjustNpcRelationship(Listener,Speaker,Delta)"):
            self.assertIn(token,casual)
        self.assertNotIn("PublishObservation(",casual)
        self.assertNotIn("RelayRumor(",casual)

    def test_shared_activities_build_friendship_without_extra_social_work(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        for token in ('TEXT("SharedMeal")','TEXT("InnGathering")','TEXT("Workplace")','bUsefulNews&&(!bDining||Priority>100)','if(bDining&&!bNews&&Context.IsNone())continue','!SelectedContext.IsNone()'):
            self.assertIn(token,helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertIn("sharedActivity?65:25",policy)
        self.assertIn("CasualTrustDelta(64,true)==1",policy)
        self.assertIn("CasualTrustDelta(-20,true)==0",policy)

    def test_social_disagreements_and_reconciliation_are_bounded(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        for token in ("roll%personality.FrictionPeriod==0","speakerTrust<15","listenerTrust<15","listenerTrust<0","score<-step?step:-score","score<=-20"):
            self.assertIn(token,policy)
        exchange=society.split("bool UMoonfallLivingWorldSubsystem::ShareCasualConversation(",1)[1].split("bool UMoonfallLivingWorldSubsystem::HasPriorityWarning",1)[0]
        self.assertIn("if(!CanShareCasualConversation",exchange)
        self.assertIn("if(!bKnown||Delta!=0)",exchange)
        self.assertIn("R.LastAmbientTrustAt=FPlatformTime::Seconds()",exchange)
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertIn('SelectedContext==FName(TEXT("Workplace")),Roll,&Outcome',helper)
        self.assertIn("!Outcome.IsNone()?Outcome:",helper)

    def test_stable_resident_personality_drives_routines_and_social_memory(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        for token in ("ResidentPersonalitySeed","Temperament::Warm","Temperament::Reserved","Temperament::Patient","Temperament::Proud","Temperament::Dutiful","Temperament::Balanced","personality.FrictionPeriod","personality.RepairStep"):
            self.assertIn(token,policy)
        for token in ("Profile.Courage","Profile.Sociability","Profile.Diligence","GetSocialTemperament() const"):
            self.assertIn(token,npc)
        self.assertIn("ResidentPersonalitySeed(StableId.Get())",npc)
        self.assertIn('Context.prioritizeHomeRoutine=SocialRole==FName(TEXT("Citizen"))&&!ResidentId.IsNone();',npc)
        self.assertIn("Context.hour=ResidentHour(Context.hour,MoonfallWorldPolicy::ResidentPersonalitySeed(StableId.Get()),Context.prioritizeHomeRoutine);",npc)
        self.assertLess(npc.index("Context.hour=ResidentHour("),npc.index("const Action Intent=Decide(Context);"))
        self.assertIn("ResidentPersonalitySeed(StableId.Get())",society)
        self.assertIn("ResolveSocialOutcome(SpeakerTrust,Score,bSharedActivity,bWorkplace,Roll,Profile)",society)
        self.assertIn("Context.canDefend=bGuard",npc)

    def test_social_preference_and_transient_reactions_preserve_news_and_range(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertLess(helper.index("Distance>=FMath::Square(300.0)"),helper.index("if(!bNews)Distance*="))
        self.assertIn("SocialPartnerWeight(FMath::Min(Attitude,ListenerAttitude),SpeakerProfile.Kind)",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertLess(helper.index("Listener->RecordAmbientSocialReaction"),helper.index("Speaker->OnAmbientConversation"))
        self.assertLess(helper.index("Speaker->RecordAmbientSocialReaction"),helper.index("Speaker->OnAmbientConversation"))
        self.assertIn("Now<AmbientSocialReactionUntil",npc)
        self.assertIn("FMath::Clamp(DurationSeconds,0.0,30.0)",npc)
        self.assertIn("SocialReaction::Annoyed",policy)
        self.assertIn("SocialReaction::Reassured",policy)

    def test_resident_ambitions_influence_daily_choices_and_dialogue(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        for goal in ("MasterCraft","BuildCommunity","Explore","Learn","SeekPeace","EarnRespect"):
            self.assertIn("Ambition::"+goal,policy)
        self.assertIn("AmbitionLeisure(InterestSeed,Day)",npc)
        self.assertIn("AmbitionDailyInterest(InterestSeed,Day)",npc)
        self.assertIn("AmbitionFor(Seed).Dialogue",npc)
        self.assertIn("goal==Ambition::BuildCommunity",policy)
        self.assertIn("goal==Ambition::SeekPeace",policy)

    def test_daily_autonomy_preserves_meals_and_safety(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("PersonalChoiceRoll",policy)
        self.assertIn("ChooseLeisure",policy)
        self.assertIn('LivingIntent=TEXT("Taking a Quiet Break");bRoutineHome=true;',npc)
        self.assertIn("AmbitionDailyInterest(InterestSeed,Day)",npc)
        self.assertIn("AmbitionLeisure(InterestSeed,Day)",npc)
        choice=npc.split("// Only optional evening outings are discretionary.",1)[1].split("const bool bOrderVisit=",1)[0]
        self.assertIn("if(Patron==PatronActivity::Drink||Patron==PatronActivity::Socialize)",choice)
        self.assertIn("DailyEveningChoice(ChoiceSeed,Day,Patron==PatronActivity::Drink)",choice)
        self.assertIn("WantsEveningInn",policy)
        self.assertIn("WantsEveningDrink",policy)
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("EveningPerformerEligible(Seed,Day,ScheduledPatron==MoonfallInnkeeper::PatronActivity::Drink)",mode)
        self.assertLess(mode.index("EveningPerformerEligible("),mode.index("PerformerRank("))
        self.assertIn("Patron=PatronActivity::Socialize",choice)
        self.assertNotIn("PatronActivity::Meal",choice)
        self.assertIn("FMath::Max(Now,0.f)/720.f",choice)

    def test_resident_leisure_and_aspirations_preserve_priority(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        for token in ("Interest::Reading","Interest::Music","Interest::Gardening","Interest::Handcraft","Interest::Storytelling","Interest::Stargazing","Interest::Walking","Interest::Sketching","LeisureWindow"):
            self.assertIn(token,policy)
        self.assertIn('LivingIntent==TEXT("Idle")||LivingIntent==TEXT("Socializing")',npc)
        self.assertIn("Regional==RegionRoutine::Normal&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal",npc)
        self.assertIn("GetPersonalAspiration()",hero)
        self.assertIn('TEXT("SharedInterest")',mode)
        self.assertIn('SpeakerIntent==TEXT("Practicing Music")||SpeakerIntent==TEXT("Sharing Stories")',mode)

    def test_traveling_bard_preserves_encounter_budget_and_supply_rewards(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("planned==EEvent::Merchant&&finalEvent==EEvent::Merchant&&!treaty",policy)
        self.assertIn("MayTravelingBard(PlannedEvent,Event,CurrentWeather,Danger,bTradePact,Region,Phase)",mode)
        self.assertIn('Visitor->SocialRole=FName(TEXT("Bard"))',mode)
        self.assertIn("Bard->AdvanceFollowerToward(ActiveBardDestination,Now,40.f,65.f)",mode)
        travel=mode.split("// Independent cosmetic travel leg",1)[1].split("ShouldRetireAmbient(",1)[0]
        self.assertIn("bTalkingToVisitor,bCombatNearby",travel)
        self.assertNotIn("DeliveredSupplyPressure",travel)
        self.assertNotIn("AwardSupplyEscortCoins",travel)
        self.assertIn('TEXT("TRAVELING BARD | APPROACH TO TALK")',mode)
        self.assertIn('bAmbientVisitor&&ActorHasTag(FName(TEXT("MoonfallTravelingBard")))',npc)

    def test_bard_inn_visit_uses_existing_encounter_lifetime(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallInnkeeperPolicy.h").read_text()
        self.assertIn("distanceSquared<=800.0*800.0",policy)
        self.assertIn("for(const auto& Inn:InnHomes)",mode)
        self.assertIn("ActiveBardVisitUntil=FMath::Min(Now+16.f,ActiveAmbientExpiresAt)",mode)
        self.assertIn("ActiveBardDestination=ActiveBardDeparture",mode)
        self.assertIn('TEXT("Sharing songs at the inn")',mode)
        self.assertIn('TEXT("Sharing stories at the inn")',mode)
        self.assertIn("ActiveBardInn=NAME_None;ActiveBardDeparture=SpawnPosition",mode)

    def test_affection_is_voluntary_and_separate_from_progression(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("romanticConsent&&trust>=80",policy)
        self.assertIn("friendlyConsent&&trust>=60",policy)
        request=npc.split("FString AMoonfallWorldNPC::RequestHeroAffection(",1)[1].split("FString AMoonfallWorldNPC::GetSocialTemperament()",1)[0]
        for token in ("CanHeroInteract(Hero)","IsAffectionReady()","IsRecentlyInCombatForAmbientAI()","bAdultRomanticCharacter&&bOpenToHeroRomance&&RomanticPartnerId.IsNone()","CanAcceptAffection","OnAffectionGesture"):
            self.assertIn(token,request)
        self.assertNotIn("RewardResidentTrust",request)
        self.assertNotIn("SaveWorldProgress",request)
        self.assertIn("Resident->RequestHeroAffection(this,Choice)",hero)
        self.assertIn("Speaker->RomanticPartnerId==Listener->ResidentId&&Listener->RomanticPartnerId==Speaker->ResidentId",mode)
        self.assertIn("bHandsFree",mode)

    def test_expanded_affection_menu_and_authored_paired_cues(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("AffectionChoiceCount=8",policy)
        for gesture in ("HoldHands","CheekKiss","HighFive","Handclasp","Wave","Hug","Kiss"):
            self.assertIn("AffectionGesture::"+gesture,policy)
        self.assertIn("AffectionChoiceCount+2",hero)
        self.assertIn("AffectionChoiceLabel(I)",hud)
        self.assertIn("OtherRig->HasPresentationCue(Cue)",npc)
        self.assertIn("OtherRig->PlayPresentationCue(Cue)",npc)
        self.assertIn("CharacterRig->StopPresentationCue(Cue)",npc)

    def test_courtship_is_persistent_bounded_and_independent_of_quest_bonds(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        for token in ("CourtshipResident","CourtshipStage","CourtshipDates"):
            self.assertIn(token,save)
            self.assertIn("Save->"+token,hero)
        action=hero.split("FString AMoonfallHeroPawn::ChooseCourtshipAction(",1)[1].split("FString AMoonfallHeroPawn::GetResidentTopicReply(",1)[0]
        for token in ("CourtshipEligibleId","bAdultRomanticCharacter","bOpenToHeroRomance","RomanticPartnerId.IsNone()","DateCount(CourtshipDates)<2","CourtshipDates&Bit","bConfirmCourtshipEnd","SaveWorldProgress()","CourtshipResident=OldId;CourtshipStage=OldStage;CourtshipDates=OldDates"):
            self.assertIn(token,action)
        for token in ("ChangeResidentBond","AwardSupplyEscortCoins","ResidentQuestStates.Add"):
            self.assertNotIn(token,action)
        self.assertIn("CourtshipTrust(Stage,GetBondWithHero(Hero))",npc)
        self.assertIn("CourtshipActionCount+2",hero)
        self.assertIn("CourtshipLabel(I)",hud)
        self.assertIn("ValidCourtship",policy)

    def test_shared_romantic_moments_repeat_without_milestones(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        action=hero.split("FString AMoonfallHeroPawn::ChooseCourtshipAction(",1)[1].split("FString AMoonfallHeroPawn::GetResidentTopicReply(",1)[0]
        self.assertIn("!CanEndCourtship(true,false)",policy)
        self.assertLess(action.index("CanEndCourtship("),action.index("if(!bConfirmCourtshipEnd)"))
        first=action.split("if(Choice==0){",1)[1].split("}else if(Choice>=1",1)[0]
        self.assertLess(first.index("ChoosesRomanticConversation"),first.index("CourtshipResident=Resident->ResidentId"))
        self.assertIn("SharedMomentReply(Choice,bRemembered,Profile.Kind)",action)
        repeat=action.split("if(CourtshipDates&Bit){",1)[1].split("CourtshipStage=FMath::Max",1)[0]
        for token in ("LastCourtshipActionAt=Now", "PresentAffection", "return Reply"):
            self.assertIn(token,repeat)
        for token in ("CourtshipDates|=", "ChangeResidentBond", "SaveWorldProgress"):
            self.assertNotIn(token,repeat)

    def test_partnership_calendar_is_active_time_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        action=hero.split("FString AMoonfallHeroPawn::ChooseCourtshipAction(",1)[1].split("FString AMoonfallHeroPawn::GetResidentTopicReply(",1)[0]
        self.assertIn("UPROPERTY() double PartnershipAgeSeconds=-1.0;",save)
        self.assertIn("AdvancePartnershipAge(CourtshipStage,PartnershipAgeSeconds,SafeTimerDelta)",hero)
        self.assertIn("!GetWorld()->IsPaused()",hero)
        self.assertIn("Save->PartnershipAgeSeconds=PartnershipAgeSeconds;",hero)
        self.assertIn("ValidPartnershipAge(CourtshipStage,Save->PartnershipAgeSeconds)",hero)
        self.assertIn("CourtshipStage=3;PartnershipAgeSeconds=0.0;",action)
        self.assertIn("CourtshipDates=0;PartnershipAgeSeconds=-1.0;",action)
        self.assertIn("PartnershipAgeSeconds=OldPartnershipAge;",action)
        self.assertIn("PartnerAnniversaryReply(CourtshipStage,PartnershipAgeSeconds,Choice)",action)
        self.assertIn("PartnershipDaySeconds=720.0",policy)
        self.assertIn("day%360==0",policy)

    def test_anniversary_celebration_is_once_per_day_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        celebration=hero.split("if(CanCelebratePartnership(",1)[1].split("if(CourtshipDates&Bit){",1)[0]
        self.assertIn("UPROPERTY() int32 LastCelebratedPartnershipDay=0;",save)
        self.assertIn("ValidCelebratedDay(CourtshipStage,PartnershipAgeSeconds,Save->LastCelebratedPartnershipDay)",hero)
        self.assertIn("Save->LastCelebratedPartnershipDay=LastCelebratedPartnershipDay;",hero)
        self.assertIn("day>celebrated",policy)
        self.assertIn("ChoosesRomanticConversation(",celebration)
        self.assertIn("LastCelebratedPartnershipDay=OldCelebratedDay;",celebration)
        self.assertLess(celebration.index("if(!SaveWorldProgress())"),celebration.index("Resident->PresentAffection("))
        for forbidden in ("ChangeResidentBond", "CourtshipDates|=", "WalletCopper", "InventoryItemCodes"):
            self.assertNotIn(forbidden,celebration)

    def test_romantic_words_are_mutual_repeatable_and_do_not_award_progress(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("CourtshipActionCount=8;",policy)
        self.assertIn("RomanticWordsAllowed(7,3,true,true)",policy)
        self.assertIn("!RomanticWordsAllowed(7,2,true,true)",policy)
        self.assertIn("PartnerWords(false,100,true,true,0)==RomanticExchange::None",policy)
        action=hero.split("FString AMoonfallHeroPawn::ChooseCourtshipAction(",1)[1].split("FString AMoonfallHeroPawn::GetResidentTopicReply(",1)[0]
        words=action.split("if(Choice>=6){",1)[1].split("if(Choice==0){",1)[0]
        for token in ("RomanticWordsAllowed", "GetEmotionalState", "ChoosesRomanticConversation", "LastCourtshipActionAt=Now", "RecordAffectionCooldown", "RomanticReply", "PresentAffection"):
            self.assertIn(token,words)
        for token in ("SaveWorldProgress", "CourtshipStage=", "CourtshipDates|=", "ChangeResidentBond"):
            self.assertNotIn(token,words)
        self.assertIn("RomanticReply(Choice,Roll,Profile.Kind)",words)
        self.assertIn("PartnerMilestoneReply(CourtshipStage,CourtshipDates,Choice,Roll)",words)
        self.assertIn("PartnerHistoryContext(bRomantic,Mutual,true,PreviousSharedCount,PreviousSharedMask)",mode)
        first=action.split("// First shared moments use the same presentation as repeats",1)[1]
        self.assertIn("Resident->PresentAffection(this,",first)
        self.assertLess(action.index("if(!SaveWorldProgress())"),action.index("// First shared moments use the same presentation as repeats"))
        self.assertIn("RomanticConversationWillingness",policy)
        self.assertIn("!ChoosesRomanticConversation(PersonalityFor(1),-1,3,0)",policy)
        self.assertIn("const bool bMutualWords=bRomantic&&bSafeGesture",mode)
        self.assertIn("ChoosesRomanticConversation(SpeakerProfile,TouchTrust,3",mode)
        self.assertIn("ChoosesRomanticConversation(ListenerProfile,TouchTrust,3",mode)
        self.assertIn("PartnerWords(bRomantic,Mutual,",mode)
        self.assertIn("Words==RomanticExchange::Love",mode)
        self.assertIn("FString Names[10]",hud)
        self.assertIn("CourtshipActionCount+1",hud)

    def test_personal_hatred_and_reconciliation_are_saved_and_gate_affection(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("PersonalFeeling::Hateful",policy)
        self.assertIn("grievance>=75",policy)
        self.assertIn("GrievanceAfter(Before,bApology)",hero)
        self.assertIn("Save->ResidentGrievances=ResidentGrievances",hero)
        self.assertIn("ResidentGrievances",save)
        self.assertIn("ResidentGrievances.Add(Key,Before)",hero)
        self.assertIn("EffectiveAffectionTrust(CourtshipTrust",npc)
        self.assertIn("EMoonfallNpcMood::Hateful",npc)
        self.assertIn("I hate how you have treated me",hero)
        self.assertIn('TEXT("Insult them")',hud)
        self.assertIn('TEXT("Apologize")',hud)
        self.assertIn("AffectionGesture::Cuddle",npc)

    def test_residents_independently_choose_casual_social_contact(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("SocialWillingness",policy)
        self.assertIn("ChoosesSocialContact",policy)
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        gate=helper.split("// Both residents may independently decline ordinary contact",1)[1].split("// News always outranks",1)[0]
        self.assertIn("if(!bNews)",gate)
        self.assertIn("ChoosesSocialContact(SpeakerProfile,Attitude,bShared,SpeakerChoice)",gate)
        self.assertIn("ChoosesSocialContact(OtherProfile,ListenerAttitude,bShared,OtherChoice)",gate)
        self.assertIn("HashCombine(HashCombine(OtherSeed,SpeakerSeed),ChoiceWindow)",gate)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)

    def test_fulfilled_broken_promise_repairs_grievance_without_erasing_history(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("GrievanceAfterKeptPromise(40,true,true)==30",policy)
        self.assertIn("GrievanceAfterKeptPromise(5,true,true)==1",policy)
        complete=hero.split("bool AMoonfallHeroPawn::CompleteResidentQuest(",1)[1]
        self.assertIn("GetResidentDialogueOutcome(Id)==static_cast<int32>(MoonfallWorldPolicy::MoralityChoice::Betrayal)",complete)
        self.assertLess(complete.index("ResidentGrievances.Add(Id,AfterGrievance)"),complete.index("if (!SaveWorldProgress())"))
        self.assertIn("if(AfterGrievance!=BeforeGrievance)ResidentGrievances.Add(Id,BeforeGrievance)",complete)
        self.assertIn("Promise fulfilled; previous betrayal remembered.",hero)

    def test_betrayal_counts_toward_local_welfare_and_dark_path(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        self.assertIn("MoralityChoice::Betrayal):weight=-2",policy)
        self.assertIn("MoralityChoice::Betrayal),true)==-1",policy)
        progress=hero.split("int32 AMoonfallHeroPawn::GetMoralityPathQuestProgress(",1)[1].split("int32 AMoonfallHeroPawn::GetActiveDiplomaticQuest(",1)[0]
        self.assertIn("||*Choice==static_cast<int32>(MoralityChoice::Betrayal)",progress)
        self.assertIn("HARMFUL DECISIONS",journal)
        self.assertIn("if((Path==0&&bAid)||(Path==1&&bThreat)||bService)++Progress;",progress)

    def test_confirmed_broken_promise_preserves_history_and_rolls_back_contract(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RequiresActivePromise(int row){return row==5;}",policy)
        self.assertIn("MoralityChoice::Betrayal,0,-15,-5",policy)
        self.assertIn("ResidentMemory::BetrayedButHelped",policy)
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[0]
        self.assertIn("if(bBreakPromise&&GetResidentQuestState(Id)!=1)return false;",choice)
        self.assertLess(choice.index("if(bBreakPromise)ResidentQuestStates.Remove(Id)"),choice.index("if(!SaveWorldProgress())"))
        rollback=choice.split("if(!SaveWorldProgress())",1)[1].split("// Publish only after",1)[0]
        self.assertIn("if(bBreakPromise)ResidentQuestStates.Add(Id,1)",rollback)
        self.assertIn("RequiresActivePromise(Choice)&&GetResidentQuestState(Resident->ResidentId)!=1",hero)
        self.assertIn('TEXT("Break promise")',hud)
        self.assertIn("RequiresActivePromise(Row)",hud)

    def test_confirmed_moral_threats_persist_personal_grievance_atomically(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("GrievanceAfterMoralDeed",policy)
        self.assertIn("deed==MoralityChoice::Cruelty?35:0",policy)
        self.assertIn("GrievanceAfterMoralDeed(40,MoralityChoice::Generosity)==40",policy)
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[0]
        self.assertIn("bTracksGrievance?MoonfallWorldPolicy::GrievanceAfterMoralDeed",choice)
        self.assertLess(choice.index("ResidentGrievances.Add(Id,NextGrievance)"),choice.index("if(!SaveWorldProgress())"))
        rollback=choice.split("if(!SaveWorldProgress())",1)[1].split("// Publish only after",1)[0]
        self.assertIn("ResidentGrievances.Add(Id,BeforeGrievance)",rollback)
        self.assertIn("ResidentGrievances.Remove(Id)",rollback)

    def test_six_regional_contracts_award_runes_atomically(self):
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        for resident, zone, victories in (
            ("waystation_ashen_artisan",0,1),
            ("waystation_moonveil_scholar",1,2),
            ("waystation_hollows_tinker",2,2),
            ("waystation_foundry_tinker",3,3),
            ("waystation_frost_scholar",4,3),
            ("waystation_eclipse_elder",5,4),
        ):
            self.assertIn(f'id=="{resident}"?FForgeContract{{{zone},{victories}}}',journal)
        completion=hero.split("bool AMoonfallHeroPawn::CompleteResidentQuest(",1)[1]
        self.assertIn("RegionalVictoryRune(ForgeRequirement.Zone,3,Level)",completion)
        self.assertLess(completion.index("RuneLedger.Bag.Grant(ContractRune)"),completion.index("if (!SaveWorldProgress())"))
        self.assertIn("RuneLedger.Bag=PreviousContractRuneBag",completion)
        self.assertIn("RegionalVictoryRune(Forge.Zone,3,Hero->Level)",hud)

    def test_artisan_contracts_require_regional_boss_victories(self):
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn('ForgeContract("waystation_ashen_artisan").Victories==1',journal)
        self.assertIn('ForgeContract("waystation_foundry_tinker").Victories==3',journal)
        self.assertIn("!CombatReady||CombatReady[I]",journal)
        self.assertIn("Requirement.Zone<0||GetResidentQuestState(ResidentId)==2",hero)
        self.assertIn("GetResidentContractBossesRemaining(Resident->ResidentId)>0) return false;",hero)
        self.assertIn("J::Summarize(States,J::ResidentCount,Salvage,CombatReady)",hero)
        self.assertIn("Bosses remaining: %d",hud)
        self.assertIn("MoonfallQuestJournal::ResidentCount,Hero->Salvage,CombatReady",hud)

    def test_blacksmith_work_dialogue_reflects_regional_crafting_and_loot(self):
        dialogue=(SRC/"MoonfallConversationFollowup.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("ForgeProgressReply(-1,0)==nullptr",dialogue)
        self.assertIn("ForgeProgressReply(5,65)",dialogue)
        self.assertIn("ForgeProgressReply(2,34)",dialogue)
        followup=hero.split("FString AMoonfallHeroPawn::GetResidentFollowupReply(",1)[1].split("int32 AMoonfallHeroPawn::GetResidentContextRowCount(",1)[0]
        self.assertIn('Resident->SocialRole==FName(TEXT("Blacksmith"))',followup)
        self.assertIn("ForgeProgressReply(Victories,Danger)",followup)
        self.assertIn("MoonfallAttributes::RegionalSetTrait(Zone)",followup)
        self.assertIn("IsCompanionPartyRestoreReady()",followup)
        self.assertIn("if(Danger<65)",followup)

    def test_regional_dungeon_treasure_favors_existing_set_families(self):
        attributes=(SRC/"MoonfallAttributes.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("RegionalTreasureTrait(0,2,39,3)==1",attributes)
        self.assertIn("RegionalTreasureTrait(0,2,40,3)==3",attributes)
        self.assertIn("RegionalTreasureTrait(4,5,0,1)==2",attributes)
        treasure=hero.split("int32 AMoonfallHeroPawn::GetOrCreateDungeonTreasureCode(",1)[1].split("bool AMoonfallHeroPawn::HasDefeatedDungeonBoss(",1)[0]
        self.assertIn("RegionalTreasureTrait(Zone,Rarity,Stream.RandRange(0,99),OriginalAffix)",treasure)
        self.assertLess(treasure.index("DungeonTreasureStates[Key] != 0"),treasure.index("RegionalTreasureTrait("))
        self.assertIn("DungeonTreasureStates = Previous",treasure)

    def test_atlas_previews_next_regional_rune_milestone(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("Victories<3?3:Victories<5?5:0",hud)
        self.assertIn("RegionalVictoryRune(Selected,Milestone,Hero->Level)",hud)
        self.assertIn("Rune milestones complete",hud)
        self.assertIn("CaptionW+PreviewW+90.f<=MapWidth",hud)

    def test_regional_milestone_runes_saved_with_boss_victory(self):
        runes=(SRC/"MoonfallRuneSockets.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("RegionalVictoryRune(0,3,20)==Rune::GreaterFlamePerk",runes)
        self.assertIn("RegionalVictoryRune(4,5,50)==Rune::MasterworkFrostPerk",runes)
        self.assertIn("RegionalVictoryRune(0,4,50)==Rune::Empty",runes)
        victory=hero.split("bool AMoonfallHeroPawn::MarkDungeonBossDefeated(",1)[1].split("bool AMoonfallHeroPawn::HasDiscoveredDungeon(",1)[0]
        self.assertLess(victory.index("HasDefeatedDungeonBoss(Zone, Dungeon)"),victory.index("RegionalVictoryRune("))
        self.assertLess(victory.index("RuneLedger.Bag.Grant(MilestoneRune)"),victory.index("if (!SaveWorldProgress())"))
        self.assertIn("RuneLedger.Bag=PreviousRuneBag",victory)

    def test_regional_crafting_cost_shared_by_inventory_and_transactions(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalCraftCost(100,3,34)==95",money)
        self.assertIn("RegionalCraftCost(100,5,35)==100",money)
        self.assertIn("RegionalCraftCost(1,5,0)==1",money)
        quote=hero.split("int32 AMoonfallHeroPawn::GetRegionalCraftCost(",1)[1].split("bool AMoonfallHeroPawn::ReforgeInventoryItemAffix(",1)[0]
        self.assertIn("IsCompanionPartyRestoreReady()",quote)
        self.assertIn("IsNearStartingSanctuary()",quote)
        self.assertIn("GetDefeatedDungeonBossCount(Zone),Mode->GetRegionalDanger(Zone)",quote)
        self.assertIn("GetRegionalCraftCost(MoonfallSpellBook::ReforgeSalvageCost(Tier,Rarity))",hero)
        self.assertIn("GetRegionalCraftCost(20 + Tier * 3 + Rarity * 15)",hero)
        self.assertIn("Hero->GetRegionalCraftCost(MoonfallSpellBook::ReforgeSalvageCost(SelectedTier,SelectedRarity))",hud)
        self.assertIn("Hero->GetRegionalCraftCost(20 + SelectedTier * 3 + SelectedRarity * 15)",hud)

    def test_regional_merchant_specialties_require_victories_safety_and_standing(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("RegionalSpecialtyRarity(40,60,5,34)==3",money)
        self.assertIn("RegionalSpecialtyRarity(40,60,5,35)==2",money)
        self.assertIn("RegionalSpecialtyRarity(20,60,5,20)==1",money)
        self.assertIn("RegionalSpecialtyRarity(40,-10,5,20)==1",money)
        stock=hero.split("int32 AMoonfallHeroPawn::GetMerchantStockCode() const",1)[1].split("int32 AMoonfallHeroPawn::GetMerchantChronicleRegime()",1)[0]
        self.assertIn("RegionalSpecialtyRarity(MerchantStockLevel,MerchantStockStanding,",stock)
        self.assertIn("GetDefeatedDungeonBossCount(Zone),Mode->GetRegionalDanger(Zone)",stock)
        self.assertIn('Resident->SettlementId!=FName(TEXT("Firstlight"))',stock)
        self.assertIn("IsCompanionPartyRestoreReady()",stock)
        self.assertIn("VendorTier(MerchantStockLevel)",stock)

    def test_campaign_merchant_supply_tracks_regional_danger_before_ending(self):
        simulation=(SRC/"MoonfallLivingSimulation.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("CampaignSupply(0,0,65,0)==ESupply::Critical",simulation)
        self.assertIn("CampaignSupply(0,0,34,0)==ESupply::Stable",simulation)
        self.assertIn("CampaignSupply(0,0,35,3)==ESupply::Unknown",simulation)
        supply=hero.split("int32 AMoonfallHeroPawn::GetMerchantSupplyPercent() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantStandingText()",1)[0]
        self.assertIn("MoonfallLivingSimulation::CampaignSupply(",supply)
        self.assertIn('Resident->SettlementId==FName(TEXT("Firstlight"))',supply)
        self.assertIn("Mode->GetRegionalDanger(Zone)",supply)
        self.assertIn("GetMerchantSupplyPercent(),GetMerchantDiplomaticDiscount(),GetMerchantChronicleRegime()",hero)

    def test_dungeon_victories_accelerate_safe_regional_recovery(self):
        simulation=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("VictoryRecovery(40,5,true)==40",simulation)
        self.assertIn("VictoryRecovery(1,5,false)==0",simulation)
        self.assertIn("VictoryRecovery(RegionalPressure[Z],Victories,bCombatNearby&&LocalRegion==Z)",mode)
        self.assertLess(mode.index("RegionalBossVictories[Z]=Victories;"),mode.index("VictoryRecovery(RegionalPressure[Z]"))

    def test_regional_victory_reports_reflect_confirmed_dungeon_progress(self):
        simulation=(SRC/"MoonfallLivingSimulation.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("RegionalVictoryReport(int danger,int victories)",simulation)
        self.assertIn("RegionalVictoryReport(-1,5)==nullptr",simulation)
        self.assertIn("RegionalVictoryReport(65,5)",simulation)
        self.assertIn("RegionalVictoryReport(Danger,GetDefeatedDungeonBossCount(Region))",hero)
        topic=hero.split("FString AMoonfallHeroPawn::GetResidentTopicReply(",1)[1].split("if(Topic==3)",1)[0]
        self.assertLess(topic.index("if(Danger>=65)"),topic.index("RegionalVictoryReport("))
        self.assertIn("!Resident->bAmbientVisitor",topic)
        self.assertIn("IsCompanionPartyRestoreReady()",topic)

    def test_melee_posture_is_not_double_counted_as_spell_pressure(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        melee=enemy.split("void AMoonfallEnemy::TakeMeleeDamage(",1)[1].split("void AMoonfallEnemy::TakeArcaneDispelDamage(",1)[0]
        self.assertIn("TGuardValue<bool> MeleeGuard(bMeleeDamageHit,true)",melee)
        self.assertIn("TakeSpellDamage(Amount)",melee)
        self.assertIn("!bMeleeDamageHit && ActualDamage > 0.f",enemy)
        self.assertIn("ApplyPostureDamage(Dealt * Attack.PostureScale",hero)
        self.assertIn("ApplyPostureDamage(SideDealt*Attack.PostureScale",hero)

    def test_ambient_affection_requires_independent_mutual_willingness(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("ChoosesAffection(PersonalityFor(1),100,true,99)",policy)
        self.assertIn("AmbientAffection(85,true,true,true,13)==AffectionGesture::Cuddle",policy)
        self.assertIn("AmbientAffection(85,true,false,true,13)!=AffectionGesture::Cuddle",policy)
        self.assertIn("ChoosesAffection(SpeakerProfile,TouchTrust,bRomantic,PersonalChoiceRoll(SpeakerSeed,ChoiceWindow,11u))",mode)
        self.assertIn("ChoosesAffection(ListenerProfile,TouchTrust,bRomantic,PersonalChoiceRoll(ListenerSeed,ChoiceWindow,11u))",mode)
        self.assertIn("bRomantic,bMutualTouch,Roll)",mode)

    def test_social_jealousy_requires_attachment_and_bounded_observation(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("attachment<60||reverseAttachment<15||otherTrust<0||otherTrust>=15||pairTrust<15",policy)
        witness=mode.split("// Occasionally a nearby friend may feel left out",1)[1].split("// Existing LOS and social cooldown",1)[0]
        self.assertIn("FMath::Min(8,Candidates.Num())",witness)
        self.assertIn("Outcome.IsNone()&&Mutual>=15&&Roll%8u==2u",witness)
        self.assertIn("MayFeelEitherSocialJealousy",witness)
        self.assertIn("GetNpcRelationship(Listener->ResidentId,Observer->ResidentId,ReverseOtherTrust)",witness)
        self.assertIn("SpeakerSocialReaction(Mutual,SocialResult)",mode)
        self.assertIn("SpeakerSocialReaction(25,SocialOutcome::Disappointment)==SocialReaction::Comfortable",policy)
        self.assertIn("Observer->SettlementId!=Speaker->SettlementId",witness)
        self.assertIn("GetAmbientSocialReaction().IsNone()",witness)
        self.assertEqual(witness.count("LineTraceTestByChannel("),2)
        self.assertIn("ObserverLocation+EyeOffset,SpeakerLocation+EyeOffset",witness)
        self.assertIn("ObserverLocation+EyeOffset,Listener->GetActorLocation()+EyeOffset",witness)
        self.assertIn('TEXT("Jealous")',witness)
        self.assertIn("bEmpathyWindow",witness)
        self.assertIn("ResolveWitnessEmpathy(SocialResult,Attachment,ReverseAttachment,OtherTrust,ReverseOtherTrust,ObserverProfile,WitnessRoll)",witness)
        self.assertIn("if(!bJealous&&Empathy==WitnessEmpathy::None&&!bGroup)continue;",witness)
        self.assertIn("MayJoinPublicConversation(bPublicGroup",witness)
        self.assertIn("if(bGroup)GroupListener=Observer;",witness)
        self.assertIn("!bJealousyWindow&&!bEmpathyWindow",witness)
        self.assertIn("ChoosesSocialContact(SpeakerProfile,ReverseAttachment",witness)
        self.assertIn("ChoosesSocialContact(ListenerProfile,ReverseOtherTrust",witness)
        self.assertIn("Observer->OnAmbientGroupListener",mode)
        self.assertNotIn("ShareCasualConversation(",witness)
        self.assertIn("WitnessEmpathy::Concerned",policy)
        self.assertIn("WitnessEmpathy::Hopeful",policy)
        self.assertIn("a<0||reverseA<0||b<0||reverseB<0",policy)
        self.assertIn("a>=60&&reverseA>=60",policy)
        self.assertIn("Observer->RecordAmbientSocialReaction(WitnessReaction",witness)
        self.assertLess(witness.index("LineTraceTestByChannel("),witness.index("Observer->RecordAmbientSocialReaction(WitnessReaction"))
        self.assertNotIn("AdjustNpcRelationship",witness)
        self.assertNotIn("PresentAffection",witness)

    def test_npc_emotional_conflict_is_bounded_and_contextual(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("workplace&&sharedActivity&&speakerTrust>=60&&listenerTrust>60",policy)
        self.assertIn("sharedActivity&&score>60?-1:0",policy)
        self.assertIn("if(outcome==SocialOutcome::Disappointment)return 0;",policy)
        self.assertIn("listenerTrust>=60&&speakerTrust>=15&&speakerTrust<40",policy)
        self.assertIn('TEXT("FriendlyConflict")',society)
        self.assertIn('TEXT("Disappointment")',society)
        self.assertIn('Outcome==FName(TEXT("FriendlyConflict"))?SocialOutcome::FriendlyConflict',mode)
        self.assertIn('Outcome==FName(TEXT("Disappointment"))?SocialOutcome::Disappointment',mode)
        self.assertIn("SocialReaction::Disappointed",policy)

    def test_npc_solidarity_requires_mutual_friendship_and_shared_experience(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("sharedActivity&&speakerTrust>=60&&listenerTrust>=60&&listenerTrust<85",policy)
        self.assertIn("sharedActivity&&score>=60&&score<85?1:0",policy)
        self.assertIn("first>=80&&second>=80",policy)
        self.assertIn('SocialOutcome::Solidarity)*OutOutcome=FName(TEXT("Solidarity"))',society)
        self.assertIn('MoonfallWorldPolicy::LoyalPair(Attitude,Reverse)?FName(TEXT("LoyalFriend"))',mode)
        self.assertIn('Outcome==FName(TEXT("Solidarity"))?SocialOutcome::Solidarity',mode)
        self.assertIn("if(outcome==SocialOutcome::Solidarity)return SocialReaction::Pleased;",policy)

    def test_voluntary_resident_truce_repairs_existing_distrust_only(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("MayOfferTruce",policy)
        self.assertIn("first<-45||second<-45",policy)
        repair=society.split("bool UMoonfallLivingWorldSubsystem::TryResidentTruce(",1)[1].split("bool UMoonfallLivingWorldSubsystem::ShareCasualConversation(",1)[0]
        self.assertIn("RecordRivalEncounter(Speaker,Listener)",repair)
        self.assertIn("TruceDelta(R.Score,Profile)",repair)
        self.assertIn("Repair(Speaker,Listener,PA);Repair(Listener,Speaker,PB);",repair)
        self.assertIn("Session->bDirty=true",repair)
        self.assertNotIn("Relationships.Add",repair)
        self.assertNotIn("AdjustNpcRelationship",repair)
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertLess(helper.index("LineTraceSingleByChannel("),helper.index("TryResidentTruce("))
        self.assertIn('TEXT("Truce")',helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)

    def test_rivalries_use_existing_relationships_and_lowest_priority_presentation(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("SocialOutcome::Rivalry",policy)
        self.assertIn("IsHatefulPair",policy)
        self.assertIn("score<=-16?-20-score:-4",policy)
        self.assertIn("Time-R.LastAmbientTrustAt>=90.0",society)
        record=society.split("bool UMoonfallLivingWorldSubsystem::RecordRivalEncounter(",1)[1].split("bool UMoonfallLivingWorldSubsystem::ShareCasualConversation(",1)[0]
        self.assertNotIn("AdjustNpcRelationship",record)
        self.assertNotIn("Relationships.Add",record)
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertIn("BestTier=-1;BestDistance=Distance;Listener=Other;bSelectedRival=true",helper)
        self.assertIn("bSelectedNews=bNews;bSelectedRival=false",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        rival=helper.split("if(bSelectedRival){",1)[1].split("if(!bSelectedNews)",1)[0]
        self.assertIn("RecordRivalEncounter",rival)
        self.assertIn('TEXT("Avoidance")',rival)
        self.assertNotIn("ShareUsefulRumor",rival)
        self.assertNotIn("PresentAffection",rival)

    def test_rival_pair_cooldown_and_directed_reactions(self):
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        ready=society.split("bool UMoonfallLivingWorldSubsystem::CanShowRivalEncounter(",1)[1].split("bool UMoonfallLivingWorldSubsystem::RecordRivalEncounter(",1)[0]
        self.assertIn("Ready(Speaker,Listener)&&Ready(Listener,Speaker)",ready)
        record=society.split("bool UMoonfallLivingWorldSubsystem::RecordRivalEncounter(",1)[1].split("bool UMoonfallLivingWorldSubsystem::TryResidentTruce(",1)[0]
        self.assertIn("Stamp(Speaker,Listener);Stamp(Listener,Speaker);",record)
        self.assertNotIn("AdjustNpcRelationship",record)
        self.assertNotIn("Relationships.Add",record)
        self.assertIn("FMath::Min(SpeakerSeed,RivalSeed),FMath::Max(SpeakerSeed,RivalSeed)",mode)
        self.assertIn("RivalEncounterReaction(A,B)",mode)
        self.assertIn("RivalEncounterReaction(B,A)",mode)
        self.assertIn("RivalEncounterReaction(40,-80)==SocialReaction::Tense",policy)
        self.assertIn("RivalEncounterReaction(-80,40)==SocialReaction::Annoyed",policy)

    def test_friendship_support_and_current_feelings(self):
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("mutual<60||!leisure||!ready",policy)
        self.assertIn('AmbientReactionPriority("Concerned")>AmbientReactionPriority("Comfortable")',policy)
        self.assertIn("AmbientReactionPriority(Incoming.Get())<MoonfallWorldPolicy::AmbientReactionPriority(Previous.Get())",npc)
        support=mode.split("// A willing close friend can offer reassurance",1)[1].split("const auto Reaction=ResolveSocialReaction",1)[0]
        self.assertIn("Outcome.IsNone()&&OffersFriendlySupport",support)
        self.assertIn('TEXT("FriendlySupport")',support)
        self.assertIn('TEXT("Reassured")',support)
        self.assertNotIn("AdjustNpcRelationship",support)
        self.assertNotIn("PresentAffection",support)
        self.assertIn("AmbientFeelingLine(Reaction.Get())",hero)
        self.assertIn("GetResidentGrievance(Resident->ResidentId)==0",hero)
        self.assertIn("return Result+FeelingLine;",hero)

    def test_divine_animation_inputs_follow_committed_combat_state(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        header=(SRC/"MoonfallEnemy.h").read_text()
        rig=(SRC/"MoonfallActorRigComponent.h").read_text()
        self.assertIn("Transform, Stagger, Recover",rig)
        for name in ("GetCommittedDivineAnimationMove","GetBossTransformationAlpha","GetAttackAnimationWarningAlpha"):
            self.assertIn(name,header)
        read=enemy.split("FName AMoonfallEnemy::GetCommittedDivineAnimationMove() const",1)[1].split("void AMoonfallEnemy::CancelDivineSignature()",1)[0]
        self.assertIn("!bDivineSignatureActive",read)
        self.assertIn("return ActiveDivineMoveId;",read)
        self.assertIn("MoonfallBossPhase::TransitionSeconds",read)
        self.assertIn("CurrentWindup<=0.f",read)
        self.assertIn("Now>=WindupEndsAt",read)
        self.assertNotIn("Montage_Play",read)
        self.assertNotIn("SetTimer(",read)
        self.assertIn("bTransform?State::Transform",enemy)
        self.assertIn("bStagger?State::Stagger",enemy)
        self.assertIn("bSwim?State::Swim",enemy)

    def test_shared_character_animation_state_and_motion(self):
        rig=(SRC/"MoonfallActorRigComponent.cpp").read_text()
        header=(SRC/"MoonfallActorRigComponent.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("EMoonfallAnimationState",header)
        self.assertIn("GetAnimationStateSeconds",header)
        self.assertIn("AnimationSampleVelocity",rig)
        self.assertIn("Delta>=.025&&Delta<=1.0",rig)
        self.assertIn("Displacement.SizeSquared()<=FMath::Square(300.0)",rig)
        self.assertIn("Candidate.SizeSquared()<=FMath::Square(2400.0)",rig)
        self.assertIn("Age<=1.0",rig)
        self.assertIn("if(Cue==LastAmbientAnimationCue)return;",rig)
        self.assertIn("HasPresentationCue(Cue))PlayPresentationCue(Cue)",rig)
        self.assertIn("CharacterRig->SampleAnimationMotion(Now)",npc)
        self.assertIn("CharacterRig->RecordAnimationStep(AnimationBefore,Now,.4)",npc)
        self.assertIn("RecordAnimationStep",rig)
        self.assertIn("bAttackPose",hero)
        self.assertIn("SetAnimationState(EMoonfallAnimationState::Attack,Time)",hero)
        self.assertIn('TEXT("Animation.Social.%s")',npc)
        self.assertIn("CharacterRig->SampleAnimationMotion(Now)",enemy)
        self.assertIn("State::Attack",enemy)
        self.assertIn("State::Swim",hero)
        self.assertIn("State::Sprint",hero)
        self.assertNotIn("SetTimer(",rig)
        self.assertNotIn("PrimaryComponentTick.bCanEverTick = true",rig)

if __name__=="__main__":unittest.main()
