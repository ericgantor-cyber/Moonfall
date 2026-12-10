// Run from repository root:
// g++ -std=c++17 -Wall -Wextra -Werror -pedantic MoonfallUnreal/Tests/LunarRuntimePolicyRegression.cpp -o lunar-runtime-test
// ./lunar-runtime-test
#include "../Source/MoonfallUnreal/MoonfallLunarRuntimePolicy.h"
#include <iostream>
#include <limits>
#define REQUIRE(x) do { if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<'\n';return 1;} } while(false)
int main(){
 using namespace MoonfallLunarRuntime;
 int clocks=0,worlds=0;
 const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
 const float times[]={-inf,-1.f,0.f,1.f,39.f,40.f,59.f,60.f,89.f,90.f,100.f,180.f,inf,nan};
 for(int s=-1;s<=4;++s)for(int gap=0;gap<=100;++gap)for(float now:times)for(float last:times){
  const int expectedGap=s==1?90:s==2?60:s==3?40:0;
  const bool valid=s>=1&&s<=3&&gap==expectedGap&&std::isfinite(now)&&now>=0.f;
  const bool ready=valid&&(!std::isfinite(last)||last<0.f||now<last||now>=last+float(gap));
  REQUIRE(AmbientAttemptReady(s,gap,now,last)==ready);
  ++clocks;
 }
 for(int mask=0;mask<4096;++mask){
  int code=mask,total=0,expected=0;
  for(int r=0;r<6;++r){
   const int s=code%4;code/=4;
   total+=SceneryStageCount(s);
   if(s>0)expected+=8*s+(s>=2?4*s:0)+2*(s+1);
  }
  REQUIRE(total==expected&&total>=0&&total<=SceneryBudget);++worlds;
 }
 REQUIRE(SceneryBudget==264&&AmbientGain(0)==0.f&&AmbientGain(4)==0.f);
 std::cout<<"PASS "<<clocks<<" cadence/clock cases, "<<worlds<<" six-region scenery states, 3 budget/gain checks\n";
}
