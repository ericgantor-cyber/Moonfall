#pragma once
#include <cmath>
// Engine-independent policy. Keep enum order aligned with the Blueprint enum.
namespace MoonfallNpcPolicy {
enum class Action { Idle, Work, Eat, Socialize, Sleep, Shelter, Investigate, Flee, Defend, SeekHelp, Talk };
struct Input {
 float hour=12, courage=.5f, sociability=.5f, aggression=.3f, diligence=.5f;
 float danger=0, curiosity=0, trust=0; // trust: -1..1
 bool storm=false, sheltered=false, playerNearby=false, allyNearby=false, canDefend=true;
 bool prioritizeHomeRoutine=false;
};
inline float Clamp(float x,float low=0,float high=1) { return x<low?low:(x>high?high:x); }
// Stable half-hour variation in either direction, with day wrap.
inline float ResidentHour(float hour,unsigned residentHash,bool ordinaryCitizen) {
 if(!std::isfinite(hour)||hour<0.f||hour>=24.f)return 12.f;
 if(!ordinaryCitizen)return hour;
 const float shifted=hour+(static_cast<int>(residentHash%9u)-4)*.125f;
 return shifted<0.f?shifted+24.f:shifted>=24.f?shifted-24.f:shifted;
}
// A private, authored adult hygiene routine. It never changes clothing or
// inventory itself; the rig owns presentation and its normal restoration.
inline bool PrivateBathWindow(float Hour,bool AuthoredAdult,bool PrivateHome,bool Safe,bool ObserverNearby){
 return AuthoredAdult&&PrivateHome&&Safe&&!ObserverNearby&&std::isfinite(Hour)
     &&((Hour>=6.f&&Hour<6.5f)||(Hour>=20.f&&Hour<20.5f));
}
// Presentation only: never close a shop or modify a service transaction.
enum class ServiceRole { None, Merchant, Blacksmith, Innkeeper };
constexpr const char* ServiceCue(ServiceRole role,unsigned shift,unsigned residentHash) {
 const bool alternate=((shift%2u)+(residentHash%2u))%2u!=0u;
 switch(role){
 case ServiceRole::Merchant:return alternate?"Routine.Merchant.Stock":"Routine.Merchant.Ledger";
 case ServiceRole::Blacksmith:return alternate?"Routine.Blacksmith.Inspect":"Routine.Blacksmith.Hammer";
 case ServiceRole::Innkeeper:return alternate?"Routine.Innkeeper.Polish":"Routine.Innkeeper.Serve";
 default:return "";
 }
}
// Service variants retain the original two-cue rotation as fallback.
constexpr const char* ServiceVariant(ServiceRole role,unsigned phase,unsigned residentHash) {
 const unsigned slot=(phase%4u+residentHash%4u)%4u;
 if(slot<2u)return "";
 switch(role){
 case ServiceRole::Merchant:return slot==2u?"Routine.Merchant.CountCoins":"Routine.Merchant.ArrangeGoods";
 case ServiceRole::Blacksmith:return slot==2u?"Routine.Blacksmith.Quench":"Routine.Blacksmith.Sharpen";
 case ServiceRole::Innkeeper:return slot==2u?"Routine.Innkeeper.Pour":"Routine.Innkeeper.WipeCounter";
 default:return "";
 }
}
// Optional authored variations. Empty means use the established base cue.
// Stable across each minute, with two variation slots and one base slot.
enum class Gesture { None, Work, Socialize, Idle, Attentive, GuardWatch, ScoutSurvey };
constexpr const char* GestureVariant(Gesture gesture,unsigned phase,unsigned residentHash) {
 const unsigned slot=(phase%3u+residentHash%3u)%3u;
 if(slot==0u)return "";
 switch(gesture){
 case Gesture::Work:return slot==1u?"Routine.Work.Sweep":"Routine.Work.Inspect";
 case Gesture::Socialize:return slot==1u?"Routine.Socialize.Laugh":"Routine.Socialize.Listen";
 case Gesture::Idle:return slot==1u?"Routine.Idle.Stretch":"Routine.Idle.LookAround";
 case Gesture::Attentive:return slot==1u?"Routine.Attentive.Nod":"Routine.Attentive.Wave";
 case Gesture::GuardWatch:return slot==1u?"Routine.Guard.Scan":"Routine.Guard.CheckGear";
 case Gesture::ScoutSurvey:return slot==1u?"Routine.Scout.CheckMap":"Routine.Scout.Scan";
 default:return "";
 }
}
// Local awareness must not cross a floor merely because XY coordinates match.
inline bool NearbyHero(double distanceSquared2D,double heightDelta) {
 return std::isfinite(distanceSquared2D)&&distanceSquared2D>=0.0
     &&distanceSquared2D<420.0*420.0&&std::isfinite(heightDelta)
     &&std::abs(heightDelta)<=120.0;
}
// Cosmetic acknowledgement only; never changes bond, dialogue or rewards.
constexpr const char* BondGreeting(int bond,unsigned phase,unsigned residentHash) {
 if(bond<25)return "";
 const bool alternate=(phase%2u+residentHash%2u)%2u!=0u;
 if(bond>=75)return alternate?"Routine.Attentive.LoyalWave":"Routine.Attentive.WarmGreeting";
 if(bond>=50)return alternate?"Routine.Attentive.FriendlyWave":"Routine.Attentive.FamiliarNod";
 return alternate?"Routine.Attentive.FamiliarNod":"";
}
inline Action Decide(const Input& i) {
 const float danger=Clamp(i.danger), courage=Clamp(i.courage), aggression=Clamp(i.aggression);
 // Threats always outrank ordinary routines; assistance is preferred by timid NPCs near allies.
 if(danger>=.35f) {
   if(i.canDefend && courage*.75f+aggression*.25f>=.55f+danger*.25f) return Action::Defend;
   if(i.allyNearby && danger<.85f && courage<.55f) return Action::SeekHelp;
   return Action::Flee;
 }
 if(i.storm && !i.sheltered) return Action::Shelter;
 if(i.curiosity>=.35f && courage>=.25f) return Action::Investigate;
 // A nearby observer does not indefinitely postpone a citizen's basic routine.
 const bool sleeping=i.hour<6 || i.hour>=22;
 const bool eating=(i.hour>=7 && i.hour<8) || (i.hour>=12 && i.hour<13) || (i.hour>=18 && i.hour<19);
 if(i.prioritizeHomeRoutine && sleeping)return Action::Sleep;
 if(i.prioritizeHomeRoutine && eating)return Action::Eat;
 if(i.playerNearby && i.trust>=0 && Clamp(i.sociability)+Clamp(i.trust,0,1)*.4f>=.65f) return Action::Talk;
 if(sleeping) return Action::Sleep;
 if(eating) return Action::Eat;
 if(i.hour>=8 && i.hour<18 && i.diligence>=.3f) return Action::Work;
 if(i.sociability>=.45f) return Action::Socialize;
 return Action::Idle;
}
}
