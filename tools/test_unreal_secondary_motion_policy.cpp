#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSecondaryMotionPolicy.h"
#include <cassert>
#include <limits>
using namespace MoonfallSecondaryMotion;
int main(){
 const double nan=std::numeric_limits<double>::quiet_NaN();
 for(auto q:{Quality::Low,Quality::Medium,Quality::High,Quality::Ultra}){
  auto b=ForQuality(q);
  assert(Plan(q,0,0,true,false).Steps==0);
  assert(Plan(q,0.2,0,true,false).Steps<=b.Steps);
  assert(Plan(q,nan,0,true,false).Reset);
  assert(Plan(q,0.01,0,false,false).Reset);
  assert(Plan(q,0.01,0,true,true).Reset);
  double carry=0;
  for(int i=0;i<10000;++i){
   auto s=Plan(q,1.0/144,carry,true,false);
   assert(!s.Reset&&s.Steps>=0&&s.Steps<=b.Steps);
   assert(s.Remainder>=0&&s.Remainder<b.StepSeconds);
   carry=s.Remainder;
  }
  SpringState s{};
  SpringSettings p{};
  for(int i=0;i<10000;++i){
   s=Advance(s,p,i%100<50?1:-1,b.StepSeconds);
   assert(std::isfinite(s.Position)&&std::isfinite(s.Velocity));
   assert(std::abs(s.Position)<=p.Limit);
  }
  for(int i=0;i<600;++i)s=Advance(s,p,0,b.StepSeconds);
  assert(std::abs(s.Position)<1e-6);
 }
 // The public frame controller must not catch up after hidden frames,
 // a teleport or a quality change. Long runs cover varying frame cadence.
 MotionFrame frame{};
 for(int i=0;i<20000;++i){
  const auto quality=static_cast<Quality>((i/71)%4);
  const bool visible=i%137!=0;
  const bool teleport=i%251==0;
  frame=Simulate(frame,quality,{20,0.1,0.05},i%120<60?1:-1,
   i%3==0?1.0/30:1.0/144,visible,teleport);
  if(!visible||teleport){assert(!frame.Initialized&&frame.Carry==0&&frame.Spring.Position==0);continue;}
  assert(frame.Initialized&&frame.LastQuality==quality);
  assert(frame.Carry>=0&&frame.Carry<ForQuality(quality).StepSeconds);
  assert(std::isfinite(frame.Spring.Velocity)&&std::abs(frame.Spring.Velocity)<=1);
  assert(std::isfinite(frame.Spring.Position)&&std::abs(frame.Spring.Position)<=0.05);
 }
 frame=Simulate({},Quality::Low,{},1,0.025,true,false);
 assert(frame.Carry>0.02&&frame.Spring.Position==0);
 frame=Simulate(frame,Quality::Ultra,{},1,0.001,true,false);
 assert(frame.Initialized&&frame.Carry==0.001&&frame.Spring.Position==0);
 assert(!Simulate(frame,Quality::High,{},nan,0.01,true,false).Initialized);
 assert(!Simulate(frame,Quality::High,{},1,0.5,true,false).Initialized);
 assert(!Simulate(frame,static_cast<Quality>(99),{},1,0.01,true,false).Initialized);
 assert(Advance({0.05,1},{},0,0).Velocity==0);
 assert(Advance({nan,0},{},0,0.01).Position==0);
 assert(Advance({0.01,1},{},0,nan).Velocity==0);
 assert(Advance({0.01,1},{0,1,0.1},0,0.01).Position==0);
}
