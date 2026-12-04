#pragma once
#include <cmath>
namespace MoonfallSecondaryMotion {
enum class Quality { Low, Medium, High, Ultra };
struct Budget { int Steps; int Iterations; double StepSeconds; };
constexpr Budget ForQuality(Quality q) {
 switch(q){
 case Quality::Low:return {2,2,1.0/30.0};
 case Quality::Medium:return {3,4,1.0/60.0};
 case Quality::High:return {4,6,1.0/60.0};
 case Quality::Ultra:return {6,8,1.0/90.0};
 }
 return {0,0,0};
}
struct Schedule { int Steps=0; double Remainder=0; bool Reset=false; };
inline Schedule Plan(Quality q,double delta,double carry,bool visible,bool discontinuity){
 const auto b=ForQuality(q);
 if(!visible||discontinuity||b.Steps<=0||!std::isfinite(delta)||!std::isfinite(carry)
    ||delta<0||delta>0.25||carry<0||carry>=b.StepSeconds)return {0,0,true};
 const double elapsed=delta+carry;
 const int requested=static_cast<int>(elapsed/b.StepSeconds);
 if(requested>b.Steps)return {b.Steps,0,false};
 return {requested,elapsed-requested*b.StepSeconds,false};
}
// Cosmetic simulation must never drive gameplay collision or character transforms.
constexpr bool Eligible(bool authoredRig,bool cosmeticOnly,bool localPresentation,bool gameplayCollision){
 return authoredRig&&cosmeticOnly&&localPresentation&&!gameplayCollision;
}
static_assert(ForQuality(Quality::Low).Steps<ForQuality(Quality::Ultra).Steps);
static_assert(ForQuality(Quality::Medium).Iterations<ForQuality(Quality::High).Iterations);
static_assert(!Eligible(true,true,true,true));
static_assert(!Eligible(false,true,true,false));
static_assert(Eligible(true,true,true,false));
} // namespace MoonfallSecondaryMotion
