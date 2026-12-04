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
 assert(Advance({nan,0},{},0,0.01).Position==0);
 assert(Advance({0.01,1},{},0,nan).Velocity==0);
 assert(Advance({0.01,1},{0,1,0.1},0,0.01).Position==0);
}
