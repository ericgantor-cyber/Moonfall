#include "MoonfallSanctuarySeal.h"
#include "MoonfallLunarCombat.h"
#include "MoonfallLunarChampion.h"
#include "MoonfallLunarEquipment.h"
#include "MoonfallJourneySavePolicy.h"
#include <cassert>
int main(){
 using namespace MoonfallSanctuarySeal;
 for(int R=0;R<6;++R){
  const int B=MoonfallChampionLegacy::Bit(R);
  assert(Solve(R,MoonfallChampionLegacy::RelicSchool(R),0,B,B));
  assert(!Solve(R,MoonfallChampionLegacy::RelicSchool(R),B,B,B));
  assert(BeaconOnline(R,B,B));
  assert(!BeaconOnline(R,B,0));
  int Opportunities=0;
  for(int P=R*12+12;P<=R*12+16;++P){
   auto W=MoonfallLivingSimulation::WeatherFor(R,P);
   if(IncursionEligible(R,P,-1,B,B,0,40,W,MoonfallLivingSimulation::EEvent::Patrol)){
    ++Opportunities;
    assert(!IncursionEligible(R,P,IncursionCycle(R,P),B,B,0,40,W,MoonfallLivingSimulation::EEvent::Patrol));
    assert(!IncursionEligible(R,P,-1,B,B,B,40,W,MoonfallLivingSimulation::EEvent::Patrol));
   }
  }
  assert(Opportunities>0);
 }
 assert(MysteryComplete(63,63));
 assert(!MysteryComplete(62,63));
}
