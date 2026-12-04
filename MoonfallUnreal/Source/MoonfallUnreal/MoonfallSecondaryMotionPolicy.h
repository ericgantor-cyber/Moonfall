#pragma once
#include <cmath>
#include <algorithm>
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
 return {requested,std::clamp(elapsed-requested*b.StepSeconds,0.0,std::nextafter(b.StepSeconds,0.0)),false};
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
// Generic bounded spring for cosmetic cloth, hair and accessory motion.
// Units are supplied by the authored rig; never applied to gameplay transforms.
struct SpringState { double Position=0; double Velocity=0; };
struct SpringSettings { double Frequency=4; double DampingRatio=1; double Limit=0.05; };
inline SpringState Advance(SpringState s,SpringSettings p,double target,double dt){
 if(!std::isfinite(s.Position)||!std::isfinite(s.Velocity)||!std::isfinite(p.Frequency)
 ||!std::isfinite(p.DampingRatio)||!std::isfinite(p.Limit)||!std::isfinite(target)
 ||!std::isfinite(dt)||dt<0||dt>0.05||p.Frequency<0.1||p.Frequency>20
 ||p.DampingRatio<0.1||p.DampingRatio>4||p.Limit<=0||p.Limit>1)return {};
 target=std::clamp(target,-p.Limit,p.Limit);
 s.Position=std::clamp(s.Position,-p.Limit,p.Limit);
 s.Velocity=std::clamp(s.Velocity,-20*p.Limit,20*p.Limit);
 // Backward Euler update for a linear damped spring.
 const double omega=6.283185307179586*p.Frequency;
 const double k=omega*omega,c=2*p.DampingRatio*omega;
 const double v=std::clamp((s.Velocity+dt*k*(target-s.Position))/(1+dt*c+dt*dt*k),-20*p.Limit,20*p.Limit);
 const double x=s.Position+dt*v;
 return {std::clamp(x,-p.Limit,p.Limit),(x>=p.Limit&&v>0)||(x<=-p.Limit&&v<0)?0.0:v};
}
// One state per authored cosmetic channel. Quality changes and discontinuities
// discard incompatible timing carry; no catch-up burst after visibility loss.
struct MotionFrame {
 SpringState Spring{};
 double Carry=0;
 Quality LastQuality=Quality::Medium;
 bool Initialized=false;
};
inline MotionFrame Simulate(MotionFrame f,Quality quality,SpringSettings settings,
 double target,double delta,bool visible,bool discontinuity){
 const auto budget=ForQuality(quality);
 if(!visible||discontinuity||budget.Steps<=0||!std::isfinite(target))
  return {};
 const bool changed=!f.Initialized||f.LastQuality!=quality;
 if(changed)f.Carry=0;
 const auto schedule=Plan(quality,delta,f.Carry,true,false);
 if(schedule.Reset)return {};
 // Validate current settings and state even when no fixed step is due.
 f.Spring=Advance(f.Spring,settings,target,0);
 for(int i=0;i<schedule.Steps;++i)
  f.Spring=Advance(f.Spring,settings,target,budget.StepSeconds);
 f.Carry=schedule.Remainder;
 f.LastQuality=quality;
 f.Initialized=true;
 return f;
}
} // namespace MoonfallSecondaryMotion
