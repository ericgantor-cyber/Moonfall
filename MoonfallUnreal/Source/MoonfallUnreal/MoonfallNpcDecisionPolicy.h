#pragma once
#include <cmath>
#include <string_view>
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
// Ordinary residents stagger their own schedule, not service opening times.
inline float ResidentHour(float hour,unsigned stableSeed,bool ordinaryCitizen){
 if(!std::isfinite(hour)||hour<0.f||hour>=24.f)return 12.f;
 if(!ordinaryCitizen)return hour;
 const float shifted=hour+(static_cast<int>(stableSeed%9u)-4)*.125f;
 return shifted<0.f?shifted+24.f:shifted>=24.f?shifted-24.f:shifted;
}
// Choose optional cosmetics without changing the base activity or its sound.
constexpr const char* ActivityVariant(std::string_view base,unsigned phase,unsigned seed,bool calmGuard){
 const unsigned slot=(phase%3u+seed%3u)%3u;
 if(slot==0u)return "";
 if(base=="Resident.Work")return slot==1u?"Routine.Work.Sweep":"Routine.Work.Inspect";
 if(base=="Resident.Trade")return slot==1u?"Routine.Merchant.CountCoins":"Routine.Merchant.ArrangeGoods";
 if(base=="Resident.Survey")return slot==1u?"Routine.Scout.CheckMap":"Routine.Scout.Scan";
 if(base=="Resident.Idle")return slot==1u?"Routine.Idle.Stretch":"Routine.Idle.LookAround";
 if(base=="Resident.Attentive")return slot==1u?"Routine.Attentive.Nod":"Routine.Attentive.Wave";
 if(base=="Resident.Socialize")return slot==1u?"Routine.Socialize.Laugh":"Routine.Socialize.Listen";
 if(base=="Guard.Watch"&&calmGuard)return slot==1u?"Routine.Guard.Scan":"Routine.Guard.CheckGear";
 return "";
}
// Familiarity is cosmetic, never an automatic romance or relationship award.
constexpr const char* BondGreeting(int bond,unsigned phase,unsigned seed){
 if(bond<25)return "";
 const bool alternate=(phase%2u+seed%2u)%2u!=0u;
 if(bond>=75)return alternate?"Routine.Attentive.LoyalWave":"Routine.Attentive.WarmGreeting";
 if(bond>=50)return alternate?"Routine.Attentive.FriendlyWave":"Routine.Attentive.FamiliarNod";
 return alternate?"Routine.Attentive.FamiliarNod":"";
}
// Repeat only sustained ordinary activities, not greetings, meals, staff
// duties, forge actions or emergency presentations.
constexpr bool RepeatAmbientActivity(std::string_view base,bool calmGuard){
 return base=="Resident.Work"||base=="Resident.Trade"||base=="Resident.Survey"
     ||base=="Resident.Idle"||base=="Resident.Socialize"||(base=="Guard.Watch"&&calmGuard);
}
inline bool AmbientRepeatReady(double now,double deadline){
 return std::isfinite(now)&&std::isfinite(deadline)&&now>=0.0&&deadline>=0.0&&now>=deadline;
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
 const bool sleeping=i.hour<6||i.hour>=22;
 const bool eating=(i.hour>=7&&i.hour<8)||(i.hour>=12&&i.hour<13)||(i.hour>=18&&i.hour<19);
 if(i.prioritizeHomeRoutine&&sleeping)return Action::Sleep;
 if(i.prioritizeHomeRoutine&&eating)return Action::Eat;
 if(i.playerNearby && i.trust>=0 && Clamp(i.sociability)+Clamp(i.trust,0,1)*.4f>=.65f) return Action::Talk;
 if(sleeping)return Action::Sleep;
 if(eating)return Action::Eat;
 if(i.hour>=8 && i.hour<18 && i.diligence>=.3f) return Action::Work;
 if(i.sociability>=.45f) return Action::Socialize;
 return Action::Idle;
}
}
