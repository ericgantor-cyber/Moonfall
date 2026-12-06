#pragma once
#include <cmath>
// Shared portable nutrition policy. A meal uses personal provisions rather
// than player inventory, NPC stock, quest items or a living target.
namespace MoonfallAINutrition {
enum class EDiet { Mixed, Meat, Plants, Fish, Essence };
struct FPlan {float Interval,Duration,Recovery;EDiet Diet;};
constexpr FPlan Plan(int Race,unsigned Seed,bool Aquatic,bool Supernatural,bool Beast,bool Resident){
 const auto Diet=Supernatural?EDiet::Essence:Aquatic?EDiet::Fish:Beast?EDiet::Meat:Race==8?EDiet::Plants:EDiet::Mixed;
 return { (Resident?180.f:Aquatic?100.f:Beast?90.f:120.f)+float(Seed%17u)*3.f,Resident?5.f:3.f,Resident?0.f:.02f,Diet};
}
enum class EDrink { Water, Brine, Essence };
constexpr EDrink DrinkKind(bool Aquatic,bool Supernatural){
 return Supernatural?EDrink::Essence:Aquatic?EDrink::Brine:EDrink::Water;
}
constexpr FPlan Hydration(unsigned Seed,bool Aquatic,bool Supernatural,bool Resident,bool Dragon){
 return { (Dragon?95.f:Resident?105.f:Aquatic?150.f:80.f)+float(Seed%19u)*2.f,Dragon?4.f:2.f,0.f,
    Supernatural?EDiet::Essence:Aquatic?EDiet::Fish:EDiet::Mixed};
}
// Validate authored water bounds and keep land drinkers above the bank.
inline bool ValidBank(float Slope,float BankHeight,float SurfaceHeight){
 return std::isfinite(Slope)&&std::isfinite(BankHeight)&&std::isfinite(SurfaceHeight)&&Slope>=.7f&&Slope<=1.f&&BankHeight>=SurfaceHeight-10.f&&BankHeight<=SurfaceHeight+100.f;
}
inline bool DrinkReach(float Horizontal,float Vertical,float Reach){
 return std::isfinite(Horizontal)&&std::isfinite(Vertical)&&std::isfinite(Reach)&&Horizontal>=0.f&&Reach>0.f&&Horizontal<=Reach&&std::abs(Vertical)<=120.f;
}
// Mixed diets accept ordinary foods, but never consume supernatural fuel.
constexpr bool AcceptsFood(EDiet Diet,EDiet Food){
 return Diet==Food||(Diet==EDiet::Mixed&&(Food==EDiet::Meat||Food==EDiet::Plants||Food==EDiet::Fish));
}
inline bool FoodReach(float Distance,float Height,bool Clear){
 return Clear&&std::isfinite(Distance)&&std::isfinite(Height)&&Distance>=0.f&&Distance<=120.f&&std::abs(Height)<=130.f;
}
// Only explicitly identified, ordinary wildlife can leave edible remains.
constexpr bool CanLeaveCarrion(bool Wildlife,bool Protected,bool Boss,bool Elite,bool Aquatic,bool Practice,bool Quest){
 return Wildlife&&!Protected&&!Boss&&!Elite&&!Aquatic&&!Practice&&!Quest;
}
// Explicit edible prey only, with a bounded territory and no player involvement.
inline bool HuntCandidate(bool Eligible,bool OptedIn,bool PlayerClear,float Health,float Distance,float HomeDistance,float Height){
 return Eligible&&OptedIn&&PlayerClear&&std::isfinite(Health)&&Health>0.f&&std::isfinite(Distance)&&Distance>=0.f&&Distance<=650.f&&std::isfinite(HomeDistance)&&HomeDistance>=0.f&&HomeDistance<=650.f&&std::isfinite(Height)&&std::abs(Height)<=150.f;
}
inline float HuntDamage(float MaxHealth){
 return std::isfinite(MaxHealth)&&MaxHealth>0.f?MaxHealth*.35f:0.f;
}
// Prey move away from an actually perceived predator, never an unseen
// global actor. The short escape memory expires even if the hunter persists.
inline bool CanFlee(float Now,float Until,float PredatorDistance,float PlayerDistance,bool Protected,bool Immobilized){
 return !Protected&&!Immobilized&&std::isfinite(Now)&&std::isfinite(Until)&&Now<Until&&Now>=0.f&&std::isfinite(PredatorDistance)&&PredatorDistance>=0.f&&PredatorDistance<=900.f&&std::isfinite(PlayerDistance)&&PlayerDistance>1800.f;
}
inline float EscapeSpeed(float Base,float Delta,bool Wounded){
 if(!std::isfinite(Base)||!std::isfinite(Delta)||Base<=0.f||Delta<=0.f)return 0.f;
 const float SafeBase=Base>400.f?400.f:Base;
 const float SafeDelta=Delta>.1f?.1f:Delta;
 return SafeBase*SafeDelta*(Wounded?.85f:1.35f);
}
inline bool EscapeGround(float NormalZ,float HeightDelta,float HomeDistance,float OldPredatorDistance,float NewPredatorDistance){
 return std::isfinite(NormalZ)&&NormalZ>=.7f&&NormalZ<=1.f&&std::isfinite(HeightDelta)&&std::abs(HeightDelta)<=35.f&&std::isfinite(HomeDistance)&&HomeDistance<=800.f&&HomeDistance>=0.f&&std::isfinite(OldPredatorDistance)&&OldPredatorDistance>=0.f&&std::isfinite(NewPredatorDistance)&&NewPredatorDistance>OldPredatorDistance;
}
struct FState {float Due=-1.f,Ends=-1.f,Last=-1.f;bool Eating=false;unsigned Meals=0u;float LastExternalServing=-1.f;};
inline void Interrupt(FState& S){S.Eating=false;S.Ends=-1.f;}
// A planned inn order may briefly defer starting personal food or water.
// Never interrupt a meal already underway or postpone an overdue need forever.
inline constexpr float InnServingGrace=24.f;
inline bool DeferPersonalServing(const FState& S,float Now,bool InnReady){
 return InnReady&&!S.Eating&&std::isfinite(Now)&&std::isfinite(S.Due)&&Now>=0.f&&S.Due>=0.f
    &&Now>=S.Due&&Now-S.Due<InnServingGrace;
}
inline bool Advance(FState& S,const FPlan& P,float Now,bool Safe){
 if(!std::isfinite(Now)||Now<0.f||!std::isfinite(P.Interval)||!std::isfinite(P.Duration)||P.Interval<=0.f||P.Duration<=0.f){Interrupt(S);return false;}
 if(S.Last>=0.f&&(Now<S.Last||Now-S.Last>15.f))Interrupt(S);
 S.Last=Now;
 if(!std::isfinite(S.Due)||S.Due<0.f)S.Due=Now+P.Interval;
 if(!Safe){Interrupt(S);return false;}
 if(Now<S.Due)return false;
 if(!S.Eating){S.Eating=true;S.Ends=Now+P.Duration;return false;}
 if(Now<S.Ends)return false;
 Interrupt(S);S.Due=Now+P.Interval;if(S.Meals<1000000u)++S.Meals;
 return true;
}
// A confirmed external serving satisfies the same nutrition schedule.
// Never call this for an estimated, failed or duplicate pantry order.
inline bool RecordExternalServing(FState& S,const FPlan& P,float Now){
 if(!std::isfinite(Now)||Now<0.f||!std::isfinite(P.Interval)||P.Interval<=0.f
    ||!std::isfinite(Now+P.Interval)||Now+P.Interval<=Now||S.Eating
    ||!std::isfinite(S.Last)||!std::isfinite(S.LastExternalServing)
    ||(S.Last>=0.f&&Now<S.Last)||(S.LastExternalServing>=0.f&&Now<=S.LastExternalServing))return false;
 Interrupt(S);S.Last=Now;S.LastExternalServing=Now;S.Due=Now+P.Interval;
 if(S.Meals<1000000u)++S.Meals;
 return true;
}
inline float Restore(const FPlan& P,float Health,float Maximum){
 if(!std::isfinite(Health)||!std::isfinite(Maximum)||Health<=0.f||Maximum<=Health||!std::isfinite(P.Recovery)||P.Recovery<=0.f)return 0.f;
 const float Cap=Maximum*P.Recovery;
 return Maximum-Health<Cap?Maximum-Health:Cap;
}
}
