#include "MoonfallNpcDecisionPolicy.h"
#include <cassert>
#include <iostream>
using namespace MoonfallNpcPolicy;
int main(){
 int checks=0;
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
 for(int minute=0;minute<1440;++minute)for(unsigned seed=0;seed<9;++seed){
  const float hour=minute/60.f;
  const float shifted=ResidentHour(hour,seed,true);
  assert(shifted>=0.f&&shifted<24.f);
  assert(ResidentHour(hour,seed,false)==hour);
  Input v;v.hour=shifted;v.danger=.9f;v.canDefend=false;v.prioritizeHomeRoutine=true;
  assert(Decide(v)==Action::Flee);++checks;
 }
 assert(ResidentHour(0.f,0,true)==23.5f);
 assert(ResidentHour(23.75f,8,true)==.25f);
 Input home;home.playerNearby=true;home.sociability=1.f;home.trust=1.f;home.prioritizeHomeRoutine=true;
 for(float hour:{3.f,7.5f,12.5f,18.5f,23.f}){
  home.hour=hour;check(home,hour<6.f||hour>=22.f?Action::Sleep:Action::Eat);
  home.storm=true;check(home,Action::Shelter);home.storm=false;
  home.danger=1.f;home.canDefend=false;check(home,Action::Flee);home.danger=0.f;
 }
 home.hour=9.f;check(home,Action::Talk);
 home.hour=12.5f;home.prioritizeHomeRoutine=false;check(home,Action::Talk);
 for(unsigned phase=0;phase<60;++phase)for(unsigned seed=0;seed<24;++seed){
  for(const char* base:{"Resident.Work","Resident.Trade","Resident.Survey","Resident.Idle","Resident.Attentive","Resident.Socialize","Guard.Watch"}){
   const std::string_view cue=ActivityVariant(base,phase,seed,true);
   assert(cue.empty()==((phase%3u+seed%3u)%3u==0u));
   assert(cue==ActivityVariant(base,phase+3,seed,true));
   assert(cue!=ActivityVariant(base,phase+1,seed,true));
   if(!cue.empty())assert(cue.substr(0,8)=="Routine.");
   ++checks;
  }
  assert(std::string_view(ActivityVariant("Guard.Watch",phase,seed,false)).empty());
  for(const char* base:{"Inn.Cook","Inn.Serve","Inn.Eat","Resident.Rest","Resident.Eat","Guard.ReadReport","Forge.Hammer"})
   assert(std::string_view(ActivityVariant(base,phase,seed,true)).empty());
 }
 for(int bond=-100;bond<=100;++bond)for(unsigned phase=0;phase<12;++phase)for(unsigned seed=0;seed<8;++seed){
  const std::string_view cue=BondGreeting(bond,phase,seed);
  assert(cue==BondGreeting(bond,phase+2,seed));
  assert(cue==BondGreeting(bond,phase,seed+2));
  assert(cue.empty()==(bond<25||(bond<50&&(phase%2u+seed%2u)%2u==0u)));
  if(!cue.empty())assert(cue.substr(0,18)=="Routine.Attentive.");
  ++checks;
 }
 assert(std::string_view(BondGreeting(25,1,0))=="Routine.Attentive.FamiliarNod");
 assert(std::string_view(BondGreeting(50,1,0))=="Routine.Attentive.FriendlyWave");
 assert(std::string_view(BondGreeting(75,0,0))=="Routine.Attentive.WarmGreeting");
 for(const char* base:{"Resident.Work","Resident.Trade","Resident.Survey","Resident.Idle","Resident.Socialize"}){
  assert(RepeatAmbientActivity(base,false));++checks;
 }
 assert(RepeatAmbientActivity("Guard.Watch",true));
 assert(!RepeatAmbientActivity("Guard.Watch",false));
 for(const char* base:{"Inn.Cook","Inn.Serve","Inn.Eat","Resident.Rest","Resident.Eat","Resident.Attentive","Routine.Attentive.WarmGreeting","Guard.ReadReport","Forge.Hammer",""}){
  assert(!RepeatAmbientActivity(base,true));++checks;
 }
 for(int elapsed=-20;elapsed<=40;++elapsed){
  assert(AmbientRepeatReady(100.0+elapsed,112.0)==(elapsed>=12));++checks;
 }
 assert(!AmbientRepeatReady(100.0,-1.0));
 assert(!AmbientRepeatReady(-1.0,0.0));
 std::cout<<checks<<" policy cases passed\n";
}
