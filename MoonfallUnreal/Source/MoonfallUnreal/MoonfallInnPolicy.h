#pragma once
#include <cmath>
#include "MoonfallMoney.h"
namespace MoonfallInn {
 enum class EService {Meal,Drink,Rest,Feast};
 struct FService {int Price;float Health,Mana,Stamina;int Portions;};
 constexpr FService Service(int Id){
  return Id==0?FService{35,.25f,0.f,.35f,1}:Id==1?FService{20,0.f,.35f,.20f,1}:
         Id==2?FService{120,.70f,.70f,.70f,0}:Id==3?FService{85,.45f,.35f,.50f,2}:FService{};
 }
 constexpr int Count=4;
 constexpr int Capacity=12;
 constexpr int Cycle(float Now){return Now>=0.f&&Now<100000000.f?int(Now/180.f):-1;}
 constexpr int Stock(int StoredCycle,int Remaining,int Current){
  return Current<0?0:StoredCycle!=Current?Capacity:Remaining<0?0:Remaining>Capacity?Capacity:Remaining;
 }
 // One bounded emergency batch per pantry cycle, independent of visual assets.
 constexpr int CookBatch=3;
 constexpr float CookSeconds=12.f;
 constexpr float MaxCookPulseGap=16.f;
 constexpr int Supplement(int StockValue,int Current,int LastBatch){
  return Current>=0&&Current!=LastBatch&&StockValue>=0&&StockValue<=2?CookBatch:0;
 }
 constexpr bool PrepContinuous(float Now,float Start,float Last){
  return Start>=0.f&&Last>=Start&&Now>=Last&&Now-Last<=MaxCookPulseGap;
 }
 // The same validated clock drives the cook, pantry commit and menu estimate.
 // Invalid or interrupted preparation never creates a serving.
 constexpr float PrepRemaining(float Now,float Start,float Last){
  if(Cycle(Now)<0||Cycle(Start)!=Cycle(Now)||Cycle(Last)!=Cycle(Now)||!PrepContinuous(Now,Start,Last))return -1.f;
  const float Remaining=CookSeconds-(Now-Start);
  return Remaining>0.f?Remaining:0.f;
 }
 constexpr bool BatchReady(float Now,float Start,float Last){return PrepRemaining(Now,Start,Last)==0.f;}
 // Estimate whether the upcoming batch can actually satisfy this order.
 constexpr bool BatchCanSupply(int StockValue,int Portions,int Current,int LastBatch){
  return Portions>0&&StockValue>=0&&StockValue<Portions&&StockValue+Supplement(StockValue,Current,LastBatch)>=Portions;
 }
 static_assert(PrepRemaining(10.f,0.f,8.f)==2.f&&BatchReady(12.f,0.f,12.f),"Validated cooking duration");
 static_assert(!BatchReady(11.f,0.f,11.f)&&PrepRemaining(180.f,170.f,179.f)<0.f&&PrepRemaining(40.f,0.f,8.f)<0.f,"No early, interrupted or cross-cycle batch");
 static_assert(BatchCanSupply(0,2,2,1)&&!BatchCanSupply(0,2,2,2)&&!BatchCanSupply(2,2,2,1),"Only supply outstanding portions");
 static_assert(Supplement(0,2,1)==3&&Supplement(2,2,1)==3,"Low stock batch");
 static_assert(Supplement(3,2,1)==0&&Supplement(0,2,2)==0&&Supplement(0,-1,1)==0,"Bounded per cycle");
 static_assert(PrepContinuous(12.f,0.f,8.f)&&!PrepContinuous(30.f,0.f,8.f)&&!PrepContinuous(7.f,0.f,8.f),"Interrupted preparation");
 // Waiting patrons never extend their scheduled dining window or claim stock.
 enum class EPatronWait {Unavailable,Finishing,WithinVisit,AfterVisit};
 constexpr EPatronWait PatronWait(float ETA,float VisitRemaining){
  if(!(ETA>=0.f&&ETA<=180.f&&VisitRemaining>0.f&&VisitRemaining<=60.f))return EPatronWait::Unavailable;
  if(ETA==0.f)return EPatronWait::Finishing;
  return ETA<VisitRemaining?EPatronWait::WithinVisit:EPatronWait::AfterVisit;
 }
 static_assert(PatronWait(0.f,20.f)==EPatronWait::Finishing&&PatronWait(12.f,20.f)==EPatronWait::WithinVisit,"Current meal can be served");
 static_assert(PatronWait(20.f,20.f)==EPatronWait::AfterVisit&&PatronWait(180.f,60.f)==EPatronWait::AfterVisit,"Do not promise food outside the visit");
 static_assert(PatronWait(-1.f,20.f)==EPatronWait::Unavailable&&PatronWait(0.f,0.f)==EPatronWait::Unavailable,"Invalid or expired visit");
 constexpr MoonfallMoney::Coins Quote(int Id,int Standing,int Welfare,int Danger){
  const auto S=Service(Id);if(S.Price<=0)return 0;
  const int Supply=Danger>=65?125:Welfare<=-30?115:Welfare>=30?90:100;
  return (MoonfallMoney::Coins(S.Price)*MoonfallMoney::ReputationPricePercent(Standing)*Supply+9999)/10000;
 }
 inline float Gain(float Current,float Maximum,float Fraction){
  if(!std::isfinite(Current)||!std::isfinite(Maximum)||!std::isfinite(Fraction)||Current<0.f||Maximum<=0.f||Current>Maximum||Fraction<=0.f)return 0.f;
  const float Amount=Maximum*Fraction;
  return Maximum-Current<Amount?Maximum-Current:Amount;
 }
 inline bool ValidResource(float Current,float Maximum){return std::isfinite(Current)&&std::isfinite(Maximum)&&Current>=0.f&&Maximum>0.f&&Current<=Maximum;}
 constexpr bool Available(int Id,int Remaining,int Standing,int Danger){
  const auto S=Service(Id);return S.Price>0&&Standing>-50&&Danger<85&&Remaining>=S.Portions;
 }
}
