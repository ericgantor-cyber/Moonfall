#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAgeOfGods.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallQuestJournal.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineWorld.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineCombat.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineAdaptation.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineForms.h"
#include <cassert>
using namespace MoonfallAgeOfGods;
int main(){
 static_assert(EncounterIndex("z_void_reaper")==0);
 static_assert(EncounterIndex("nyra_eclipse_queen")==1);
 static_assert(EncounterIndex("death_goddess_crimson_reaper")==2);
 static_assert(EncounterIndex("heaven_hell_ascendant")==3);
 static_assert(EncounterIndex("heaven_to_hell")==-1);
 static_assert(EncounterIndex(nullptr)==-1&&EncounterIndex("")==-1);
 static_assert(EncounterIndex("heaven_hell_ascendant_extra")==-1);
 for(int i=-1;i<=4;++i)assert(VictoryIntegrated(i)==(i==0||i==1));
 for(unsigned g=0;g<Quests.size();++g){
  assert(Valid(static_cast<God>(g)));
  for(auto c:{Choice::Support,Choice::Defy,Choice::Mediate}){
   Record r; Evidence ok{true,true,true,true};
   assert(!Advance(r,Event::Resolve,ok));
   assert(!Advance(r,Event::Discover,{}));
   assert(Advance(r,Event::Discover,ok));
   assert(!Advance(r,Event::Discover,ok));
   assert(Advance(r,Event::Evidence,ok));
   assert(!Advance(r,Event::Witness,{true,false,false,false}));
   assert(Advance(r,Event::Witness,ok));
   assert(!Advance(r,Event::Decide,ok,Choice::None));
   assert(Advance(r,Event::Decide,ok,c));
   assert(!Advance(r,Event::Decide,ok,c));
   assert(!CanClaimRelic(r,false,true));
   assert(!Advance(r,Event::Resolve,{true,c!=Choice::Defy,c==Choice::Defy,true}));
   assert(Advance(r,Event::Resolve,ok));
   assert(!Advance(r,Event::Resolve,ok));
   assert(Valid(r)&&r.Result==ResultFor(c));
   Record decoded;
   assert(Decode(Encode(r),decoded)&&decoded.Stage==r.Stage&&decoded.Decision==r.Decision&&decoded.Result==r.Result);
   assert(Response(r).PatrolPressure==(c==Choice::Defy?2:c==Choice::Mediate?-1:1));

   assert(Effects(r).CourtHostile==(c==Choice::Defy));
   assert(CanClaimRelic(r,false,true));
   assert(!CanClaimRelic(r,true,true));
   assert(!CanClaimRelic(r,false,false));
  }
 }

 namespace J=MoonfallQuestJournal;
 static_assert(J::DivineStart==J::DiplomacyStart+J::DiplomacyCount);
 static_assert(J::TotalEntryCount==J::DivineStart+4);
 static_assert(J::SupplementalDamnationStart==J::DivineStart+4);
 static_assert(J::SupplementalDamnationCount==2);
 static_assert(J::SupplementalDamnationStart+2<=J::MaskCapacity);
 for(int code=-1;code<128;++code){
  Record r;
  const bool active=Decode(code,r)&&r.Stage!=Phase::Hidden&&r.Stage!=Phase::Resolved;
  assert(J::DivineActive(code)==active);
 }
 J::FMask active{}, tracked{};
 for(int god=0;god<4;++god)active.Add(J::DivineStart+god);
 for(int slots=0;slots<=7;++slots){
  tracked={};
  for(int i=0;i<slots;++i){active.Add(i);tracked.Add(i);}
  const int added=J::AppendDivine(tracked,active);
  assert(added==(7-slots<4?7-slots:4));
  assert(J::Count(tracked)<=7&&J::CountDivine(tracked)==added);
  assert(J::AppendDivine(tracked,active)==0);
  if(added>0){
   active.Remove(J::DivineStart);
   assert(!(tracked&active).Has(J::DivineStart));
   active.Add(J::DivineStart);
  }
 }
 namespace DW=MoonfallDivineWorld;
 namespace L=MoonfallLivingSimulation;
 using E=L::EEvent;using W=L::EWeather;using D=L::EDiplomacy;
 const int contested=static_cast<int>(WarState::Contested);
 const int truce=static_cast<int>(WarState::Truce);
 const int covenant=static_cast<int>(WarState::Covenant);
 assert(DW::RoadEvent(E::Merchant,W::Clear,0,0,0,contested,D::Rival,false)==E::Patrol);
 assert(DW::RoadEvent(E::Merchant,W::Clear,0,0,0,contested,D::Allied,true)==E::Merchant);
 assert(DW::RoadEvent(E::Dispute,W::Clear,0,0,0,truce,D::Rival,false)==E::Dispute);
 assert(DW::RoadEvent(E::Dispute,W::Clear,0,0,0,covenant,D::Allied,true)==E::Merchant);
 for(int state=-1;state<=5;++state){
  for(int role=0;role<4;++role)
   assert((DW::Report(state,static_cast<DW::Speaker>(role))!=nullptr)==DW::PublicState(state));
  for(int region=-1;region<=6;++region)
   for(int phase=-1;phase<=8;++phase)
    for(int danger:{-1,0,34,35,65,101})
     for(auto weather:{W::Clear,W::Storm})
      for(auto event:{E::Merchant,E::Patrol,E::Rescue,E::Dispute,E::Monster}){
       auto result=DW::RoadEvent(event,weather,danger,phase,region,state,D::Allied,false);
       if(!DW::PublicState(state)||region<0||region>=6||phase<0||
          (phase%3+region%3)%3!=0||danger<0||danger>=35||L::Severe(weather)||
          event==E::Rescue||event==E::Monster||event==E::Patrol)assert(result==event);
       if(event!=E::Monster)assert(result!=E::Monster);
      }
 }
 std::array<Record,4> rewards{};
 assert(ValidClaims(0,rewards)&&!ValidClaims(1,rewards));
 assert(Claim(0,God::Z,rewards,true)==-1);
 for(auto& r:rewards)r={Phase::Resolved,Choice::Support,Outcome::Pact};
 for(int mask=-1;mask<=16;++mask){
  assert(ValidClaims(mask,rewards)==(mask>=0&&mask<=15));
  for(int g=0;g<4;++g){
   const auto god=static_cast<God>(g);
   assert(Claim(mask,god,rewards,false)==-1);
   assert(Claim(mask,god,rewards,true)==((mask>=0&&mask<=15&&!(mask&(1<<g)))?(mask|(1<<g)):-1));
   assert(RewardTrait(god)>=0&&RewardTrait(god)<=3);
  }
 }
 assert(Claim(0,static_cast<God>(255),rewards,true)==-1);
 assert(ValidRelicIds(15,{{1,2,3,4}},5));
 assert(ValidRelicIds(15,{{0,0,0,0}},1));
 assert(!ValidRelicIds(15,{{1,1,3,4}},5));
 assert(!ValidRelicIds(15,{{1,2,3,5}},5));
 assert(!ValidRelicIds(15,{{-1,2,3,4}},5));
 assert(!ValidRelicIds(14,{{1,2,3,4}},5));
 assert(ValidRelicIds(1,{{4,0,0,0}},5));
 assert(!ValidRelicIds(16,{{0,0,0,0}},1));
 namespace DC=MoonfallDivineCombat;
 static_assert(DC::Style(0)==1&&DC::Style(1)==2&&DC::Style(2)==4&&DC::Style(3)==6);
 static_assert(DC::Melee(0,0,0)==1.08f&&DC::Posture(0,2)==1.12f);
 static_assert(DC::Melee(1,1,1)==1.08f&&DC::Melee(1,1,2)==1.f);
 static_assert(DC::Melee(2,2,0)==1.10f&&DC::Spell(2,5)==1.06f);
 static_assert(DC::Melee(3,0,0)==1.05f&&DC::Spell(3,0)==1.06f&&DC::Spell(3,2)==1.06f);
 for(int relic=-1;relic<=4;++relic){
  for(int angle=-1;angle<=4;++angle)for(int stage=-1;stage<=12;++stage){
   const float m=DC::Melee(relic,angle,stage);
   assert(m>=1.f&&m<=1.10f);
   if(!DC::Valid(relic)||angle<0||angle>3||stage<0||stage>11)assert(m==1.f);
  }
  for(int school=-1;school<=6;++school){
   const float m=DC::Spell(relic,school);
   assert(m>=1.f&&m<=1.06f);
   if(!DC::Valid(relic)||school<0||school>5||school==3)assert(m==1.f);
  }
 }
 MoonfallDivineAdaptation::Memory memory;
 for(int i=0;i<5;++i)memory.Observe(true,float(i));
 assert(memory.Preferred(4.f,15)==-1);
 memory.Observe(true,5.f);
 assert(memory.Preferred(5.f,15)==2&&memory.Preferred(5.f,3)==-1);
 memory.Consume(5.f);
 for(int i=0;i<6;++i)memory.Observe(false,5.f+float(i));
 assert(memory.Preferred(10.f,15)==-1);
 assert(memory.Preferred(11.f,15)==1);
 assert(memory.Preferred(19.f,15)==-1);
 memory.Observe(true,20.f);
 assert(memory.Count==1&&memory.Preferred(20.f,15)==-1);
 for(int i=0;i<12;++i)memory.Observe(false,21.f+float(i)*.1f);
 assert(memory.Count==12&&memory.Preferred(23.f,15)==1);
 for(int i=0;i<6;++i)memory.Observe(true,23.f+float(i)*.1f);
 assert(memory.Preferred(24.f,15)==-1);
 namespace DF=MoonfallDivineForms;
 for(auto god:{DF::God::VoidReaper,DF::God::EclipseQueen}){
  for(int phase=1;phase<=3;++phase){
   assert(DF::Form(god,phase)[0]!='\0');
   for(int cast=0;cast<24;++cast){
    const auto p=DF::For(god,phase,cast);
    assert(p.Alternate==(phase==3?cast%2==1:phase==2&&cast%3==2));
    assert(p.HeroCentered==((god==DF::God::VoidReaper)!=p.Alternate));
    assert(p.Radius>=300.f&&p.Radius<=475.f);
    assert(p.Warning==(phase==3?1.2f:1.7f));
    assert(p.Damage>=1.5f&&p.Damage<=2.3f);
    assert(p.Move[0]!='\0'&&p.Label[0]!='\0');
   }
  }
  assert(DF::For(god,0,1).Radius==0.f);
  assert(DF::For(god,3,-1).Radius==0.f);
 }
 int valid=0;
 for(int code=-256;code<=256;++code){
  Record r;
  if(Decode(code,r)){++valid;assert(Encode(r)==code);}
 }
 assert(valid==10);
 std::array<Record,4> war{};
 assert(Summarize(war).State==WarState::Unsettled);
 war[0]={Phase::Investigation,Choice::None,Outcome::None};
 assert(Summarize(war).State==WarState::Mobilizing);
 assert(Objective(war[0],God::Z)==Quests[0].Objectives[1]);
 war[0]={Phase::Resolved,Choice::Mediate,Outcome::Accord};
 war[1]=war[0];
 assert(Summarize(war).State==WarState::Truce);
 war[2]={Phase::Resolved,Choice::Defy,Outcome::Overthrow};
 assert(Summarize(war).State==WarState::Contested);
 war[0]={Phase::Resolved,Choice::Support,Outcome::Pact};
 war[1]=war[0];war[2]={};
 assert(Summarize(war).State==WarState::Covenant);
 assert(!Valid(static_cast<God>(255)));
 Record bad{Phase::Resolved,Choice::None,Outcome::Pact};
 assert(!Valid(bad)&&!CanClaimRelic(bad,false,true));
 for(int m=-1;m<=13;++m)for(int r=-1;r<=13;++r){
  auto t=Adapt(m,r);
  if(m<0||r<0||m>12||r>12||m+r<6||m+r>12) assert(t==Tactic::Neutral);
  else assert(t==(m>=r+4?Tactic::AntiMelee:r>=m+4?Tactic::AntiRanged:Tactic::Neutral));
 }
}
