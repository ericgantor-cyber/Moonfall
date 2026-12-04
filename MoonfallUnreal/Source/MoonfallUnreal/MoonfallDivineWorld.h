#pragma once
// Mainland spillover from resolved divine campaign outcomes. No additional
// clocks, actor spawns, save state, territorial claims or service shutdowns.
#include "MoonfallAgeOfGods.h"
#include "MoonfallLivingSimulation.h"
namespace MoonfallDivineWorld {
namespace Age=MoonfallAgeOfGods;
namespace Living=MoonfallLivingSimulation;
constexpr bool PublicState(int state){
 return state==static_cast<int>(Age::WarState::Contested)
     ||state==static_cast<int>(Age::WarState::Truce)
     ||state==static_cast<int>(Age::WarState::Covenant);
}
constexpr Living::EEvent RoadEvent(Living::EEvent event,Living::EWeather weather,
 int danger,int phase,int region,int warState,Living::EDiplomacy relation,bool tradePact){
 if(!PublicState(warState)||Living::Severe(weather)||danger<0||danger>=35||
    phase<0||region<0||region>=Living::RegionCount||
    (phase%3+region%3)%3!=0)return event;
 // Never suppress a protected rescue, or introduce an unexpected hostile
 // actor. Respect existing border treaties and do not convert rival disputes
 // into commerce on the basis of a distant divine agreement.
 if(warState==static_cast<int>(Age::WarState::Contested)){
  if(!tradePact&&event==Living::EEvent::Merchant)return Living::EEvent::Patrol;
  if(event==Living::EEvent::Dispute)return Living::EEvent::Patrol;
 }else if(event==Living::EEvent::Dispute&&
     (relation==Living::EDiplomacy::Allied||relation==Living::EDiplomacy::Accord||
      relation==Living::EDiplomacy::Independent)){
  return Living::EEvent::Merchant;
 }
 return event;
}
enum class Speaker { Citizen, Guard, Service, Scout };
constexpr const char* Report(int state,Speaker speaker){
 if(state==static_cast<int>(Age::WarState::Contested)){
  switch(speaker){
   case Speaker::Guard:return "Word of a fallen divine court has reached the mainland watch.";
   case Speaker::Service:return "Traders speak of rival claimants gathering beyond these lands.";
   case Speaker::Scout:return "Reports from the divine territories warn of a contested succession.";
   default:return "Travelers say a divine court has fallen; its future remains disputed.";
  }
 }
 if(state==static_cast<int>(Age::WarState::Truce)){
  switch(speaker){
   case Speaker::Guard:return "Envoys report that divine truces are being honored.";
   case Speaker::Service:return "Merchants have heard of new accords in the divine territories.";
   case Speaker::Scout:return "The envoys have brought word of negotiated divine truces.";
   default:return "Word has reached us of agreements between the divine courts and their challengers.";
  }
 }
 if(state==static_cast<int>(Age::WarState::Covenant)){
  switch(speaker){
   case Speaker::Guard:return "The watch has heard that divine covenants have been renewed.";
   case Speaker::Service:return "Travelers bring news of renewed divine covenants.";
   case Speaker::Scout:return "Reports speak of renewed oaths in the divine territories.";
   default:return "People speak of old divine covenants being renewed.";
  }
 }
 return nullptr;
}
} // namespace MoonfallDivineWorld
