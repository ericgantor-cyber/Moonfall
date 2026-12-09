#include "MoonfallNpcDecisionPolicy.h"
#include <cassert>
#include <string_view>
#include <iostream>
#include <limits>
using namespace MoonfallNpcPolicy;
int main(){
 int checks=0;
 assert(DailyHour(0.,0.f)==12.f);
 assert(DailyHour(3600.,0.f)==0.f);
 assert(DailyHour(-1.,0.f)==6.f);
 assert(DailyHour(-1.,720.f)==6.f);
 for(int minute=0;minute<1440;++minute){
  const float H=DailyHour(minute*5.0,0.f);
  assert(H>=0.f&&H<24.f);
  for(unsigned Hash=0;Hash<16;++Hash){
   assert(DailyShift(H,Hash)>=0&&DailyShift(H,Hash)<4);
   ++checks;
  }
 }
 for(int R=1;R<=11;++R){
  const auto A=SpecialistDuty(static_cast<DutyRole>(R),false);
  const auto B=SpecialistDuty(static_cast<DutyRole>(R),true);
  assert(*A.Label&&*B.Label&&*A.Cue&&*B.Cue&&std::string_view(A.Cue)!=B.Cue);++checks;
 }
 for(int F=0;F<64;++F){
  assert(RoutineAllowsSocial(F&1,F&2,F&4,F&8,F&16,F&32)==(F==0));++checks;
 }
 assert(FreshRoutine(16.f,0.f)&&!FreshRoutine(17.f,0.f)&&!FreshRoutine(0.f,1.f));
 auto check=[&](Input i,Action expected){assert(Decide(i)==expected);++checks;};
 Input i; i.hour=3;check(i,Action::Sleep);i.hour=22;check(i,Action::Sleep);
 i.hour=7;check(i,Action::Eat);i.hour=12;check(i,Action::Eat);i.hour=18;check(i,Action::Eat);
 i.hour=9;check(i,Action::Work);i.hour=20;check(i,Action::Socialize);i.sociability=.1f;check(i,Action::Idle);
 i.storm=true;check(i,Action::Shelter);i.sheltered=true;check(i,Action::Idle);
 i.curiosity=.7f;check(i,Action::Investigate);i.courage=.1f;check(i,Action::Idle);
 i=Input{};i.hour=9;i.playerNearby=true;i.sociability=.8f;check(i,Action::Talk);i.trust=-.5f;check(i,Action::Work);
 i.sociability=.5f;i.trust=.5f;check(i,Action::Talk);
 i.danger=.8f;i.storm=true;i.sheltered=false;check(i,Action::Flee);i.allyNearby=true;check(i,Action::SeekHelp);
 i.danger=.9f;check(i,Action::Flee);i.courage=1;i.aggression=1;check(i,Action::Defend);i.canDefend=false;check(i,Action::Flee);
 i.danger=.34f;check(i,Action::Shelter);i.danger=.35f;check(i,Action::Flee);
 for(int d=35;d<=100;++d)for(int c=0;c<=10;++c)for(int a=0;a<=10;++a)for(int flags=0;flags<4;++flags){Input v;v.danger=d/100.f;v.courage=c/10.f;v.aggression=a/10.f;v.allyNearby=flags&1;v.canDefend=flags&2;auto x=Decide(v);assert(x==Action::Flee||x==Action::Defend||x==Action::SeekHelp);if(!v.canDefend)assert(x!=Action::Defend);++checks;}
 for(int minute=0;minute<1440;++minute)for(unsigned hash=0;hash<9;++hash){
  const float hour=minute/60.f;
  const float shifted=ResidentHour(hour,hash,true);
  assert(shifted>=0.f&&shifted<24.f);
  assert(ResidentHour(hour,hash,false)==hour);
  Input v;v.hour=shifted;v.danger=.9f;v.canDefend=false;
  assert(Decide(v)==Action::Flee);++checks;
 }
 assert(ResidentHour(0.f,0,true)==23.5f);
 assert(ResidentHour(23.75f,8,true)==.25f);
 Input early,late;early.hour=ResidentHour(6.75f,8,true);late.hour=ResidentHour(6.75f,0,true);
 assert(Decide(early)==Action::Eat&&Decide(late)!=Action::Eat);
 Input home;home.playerNearby=true;home.sociability=1.f;home.trust=1.f;home.prioritizeHomeRoutine=true;
 for(float hour:{3.f,7.5f,12.5f,18.5f,23.f}){
  home.hour=hour;check(home,hour<6.f||hour>=22.f?Action::Sleep:Action::Eat);
  home.storm=true;check(home,Action::Shelter);home.storm=false;
  home.danger=1.f;home.canDefend=false;check(home,Action::Flee);home.danger=0.f;
 }
 home.hour=9.f;check(home,Action::Talk);
 home.hour=12.5f;home.prioritizeHomeRoutine=false;check(home,Action::Talk);
 using SV=std::string_view;
 assert(SV(ServiceCue(ServiceRole::None,0,0)).empty());
 for(unsigned shift=0;shift<24;++shift)for(unsigned hash=0;hash<16;++hash){
  for(auto role:{ServiceRole::Merchant,ServiceRole::Blacksmith,ServiceRole::Innkeeper}){
   const SV cue=ServiceCue(role,shift,hash);
   assert(!cue.empty());
   assert(cue!=ServiceCue(role,shift+1,hash));
   assert(cue==ServiceCue(role,shift+2,hash));
   assert(cue==ServiceCue(role,shift,hash+2));++checks;
  }
 }
 assert(SV(ServiceCue(ServiceRole::Merchant,0,0))=="Routine.Merchant.Ledger");
 assert(SV(ServiceCue(ServiceRole::Blacksmith,0,0))=="Routine.Blacksmith.Hammer");
 assert(SV(ServiceCue(ServiceRole::Innkeeper,0,0))=="Routine.Innkeeper.Serve");
 for(unsigned phase=0;phase<96;++phase)for(unsigned hash=0;hash<32;++hash){
  for(auto role:{ServiceRole::Merchant,ServiceRole::Blacksmith,ServiceRole::Innkeeper}){
   const SV variant=ServiceVariant(role,phase,hash);
   const unsigned slot=(phase%4u+hash%4u)%4u;
   assert(variant.empty()==(slot<2u));
   assert(variant==ServiceVariant(role,phase+4,hash));
   assert(variant==ServiceVariant(role,phase,hash+4));
   assert(!SV(ServiceCue(role,phase,hash)).empty());
   if(!variant.empty()){
    assert(variant.substr(0,8)=="Routine.");
    assert(variant!=ServiceCue(role,phase,hash));
   }
   ++checks;
  }
  assert(SV(ServiceVariant(ServiceRole::None,phase,hash)).empty());
 }
 assert(SV(ServiceVariant(ServiceRole::Merchant,2,0))=="Routine.Merchant.CountCoins");
 assert(SV(ServiceVariant(ServiceRole::Blacksmith,3,0))=="Routine.Blacksmith.Sharpen");
 assert(SV(ServiceVariant(ServiceRole::Innkeeper,2,0))=="Routine.Innkeeper.Pour");
 for(unsigned phase=0;phase<60;++phase)for(unsigned hash=0;hash<24;++hash){
  for(auto g:{Gesture::Work,Gesture::Socialize,Gesture::Idle,Gesture::Attentive,Gesture::GuardWatch,Gesture::ScoutSurvey}){
   const SV cue=GestureVariant(g,phase,hash);
   assert(cue==GestureVariant(g,phase+3,hash));
   assert(cue==GestureVariant(g,phase,hash+3));
   assert(cue!=GestureVariant(g,phase+1,hash));
   assert(cue.empty()==((phase%3u+hash%3u)%3u==0u));
   if(!cue.empty())assert(cue.substr(0,8)=="Routine.");
   ++checks;
  }
  assert(SV(GestureVariant(Gesture::None,phase,hash)).empty());
 }
 assert(SV(GestureVariant(Gesture::Work,1,0))=="Routine.Work.Sweep");
 assert(SV(GestureVariant(Gesture::Socialize,2,0))=="Routine.Socialize.Listen");
 assert(SV(GestureVariant(Gesture::GuardWatch,1,0))=="Routine.Guard.Scan");
 assert(SV(GestureVariant(Gesture::ScoutSurvey,2,0))=="Routine.Scout.Scan");
 for(int d=0;d<=500;d+=5)for(int z=-200;z<=200;z+=5){
  assert(NearbyHero(double(d)*d,z)==(d<420&&z>=-120&&z<=120));++checks;
 }
 assert(!NearbyHero(-1.0,0.0));
 assert(!NearbyHero(std::numeric_limits<double>::quiet_NaN(),0.0));
 assert(!NearbyHero(0.0,std::numeric_limits<double>::infinity()));
 assert(NearbyHero(419.0*419.0,-120.0));
 assert(!NearbyHero(420.0*420.0,0.0));
 for(int bond=-100;bond<=100;++bond)for(unsigned phase=0;phase<12;++phase)for(unsigned hash=0;hash<8;++hash){
  const SV cue=BondGreeting(bond,phase,hash);
  assert(cue==BondGreeting(bond,phase+2,hash));
  assert(cue==BondGreeting(bond,phase,hash+2));
  assert(cue.empty()==(bond<25||(bond<50&&(phase%2u+hash%2u)%2u==0u)));
  if(!cue.empty())assert(cue.substr(0,18)=="Routine.Attentive.");
  ++checks;
 }
 assert(SV(BondGreeting(24,1,0)).empty());
 assert(SV(BondGreeting(25,1,0))=="Routine.Attentive.FamiliarNod");
 assert(SV(BondGreeting(50,1,0))=="Routine.Attentive.FriendlyWave");
 assert(SV(BondGreeting(75,0,0))=="Routine.Attentive.WarmGreeting");
 std::cout<<checks<<" policy cases passed\n";
}
