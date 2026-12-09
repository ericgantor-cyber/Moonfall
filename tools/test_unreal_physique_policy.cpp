#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallPhysiquePolicy.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
using namespace MoonfallPhysique;
int main(){
 const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
 for(int Flags=0;Flags<8;++Flags)
  for(float Weight:{-1.f,0.f,.5f,.75f,1.f,2.f,nan,inf}){
   const bool Adult=Flags&1,Fitted=Flags&2,Protected=Flags&4;
   assert(CanApplyFullerBust(Adult,Fitted,Protected,Weight)==
       (Adult&&Fitted&&!Protected&&std::isfinite(Weight)&&Weight>=0.f&&Weight<=1.f));
  }
 assert(Sanitize(nan)==0.f && Sanitize(inf)==0.f && Sanitize(-inf)==0.f);
 assert(Advance(0.4f,nan)==0.4f && Advance(0.4f,-1.f)==0.4f);
 assert(Advance(0.f,100.f)==0.02f);
 assert(Advance(0.999f,0.02f)==1.f);
 assert(VisualKey(1.f,1.f,1.f,1.f)==104060400);
 assert(UseWholeBody(false,true)&&!UseWholeBody(true,true));
 assert(VisualRefreshDue(1.f,21.f)&&!VisualRefreshDue(nan,0.f));
 assert(!VisualRefreshDue(4.5f,NextVisualRefresh(4.f)));
 assert(VisualRefreshDue(5.f,NextVisualRefresh(4.f)));
 assert(Movement(2).Legs>Movement(1).Legs&&Movement(3).Upper>0.f);
 assert(Movement(0).Legs==0.f&&Movement(-1).Upper==0.f&&Movement(4).Conditioning==0.f);
 assert(Melee(true).Upper>Melee(false).Upper);
 assert(GroundBlend(0,600,870)==0.f&&GroundBlend(5,600,870)==0.f);
 assert(GroundBlend(600,600,870)==1.f&&GroundBlend(870,600,870)==2.f);
 assert(GroundBlend(735,600,870)==1.5f&&GroundBlend(1e6f,600,870)==2.f);
 assert(GroundBlend(nan,600,870)==0.f&&GroundBlend(100,nan,870)==0.f);
 assert(GroundBlend(100,600,inf)==0.f&&GroundBlend(100,600,600)==0.f);
 for(int speed=0;speed<2000;++speed){
  const float a=GroundBlend(float(speed),600,870), b=GroundBlend(float(speed+1),600,870);
  assert(a>=0.f&&b<=2.f&&b>=a);
 }
 // Filter never overshoots and converges at every supported frame rate.
 for(int hz:{20,30,60,120,240}){
  float rising=0.f,falling=2.f;
  for(int i=0;i<hz;++i){
   const float a=SmoothGroundBlend(rising,2.f,1.f/hz);
   const float b=SmoothGroundBlend(falling,0.f,1.f/hz);
   assert(a>=rising&&a<=2.f&&b<=falling&&b>=0.f);
   rising=a;falling=b;
  }
  assert(rising==2.f&&falling==0.f);
 }
 const float coarse=SmoothGroundBlend(0.f,2.f,0.1f);
 float fine=0.f;
 for(int i=0;i<10;++i)fine=SmoothGroundBlend(fine,2.f,0.01f);
 assert(std::abs(coarse-fine)<0.00001f);
 assert(SmoothGroundBlend(0.5f,2.f,nan)==0.5f);
 assert(SmoothGroundBlend(0.5f,2.f,-1.f)==0.5f);
 assert(SmoothGroundBlend(1.f,nan,0.1f)==0.f);
 assert(SmoothGroundBlend(inf,1.f,0.1f)==1.f);
 assert(SmoothGroundBlend(0.f,2.f,100.f)==SmoothGroundBlend(0.f,2.f,0.25f));
 // Airborne time is bounded and ignores invalid or negative deltas.
 for(int hz:{20,30,60,120,240}){
  float air=0.f;
  for(int i=0;i<hz*2;++i)air=AirborneTime(air,1.f/hz);
  assert(std::abs(air-2.f)<0.0001f);
 }
 assert(AirborneTime(59.9f,1.f)==60.f);
 assert(AirborneTime(0.f,100.f)==0.25f);
 assert(AirborneTime(2.f,nan)==2.f&&AirborneTime(2.f,-1.f)==2.f);
 assert(AirborneTime(nan,nan)==0.f);
 assert(LandingIntensity(100.f)==0.f&&LandingIntensity(-150.f)==0.f);
 assert(LandingIntensity(-525.f)==0.5f&&LandingIntensity(-900.f)==1.f);
 assert(LandingIntensity(-10000.f)==1.f&&LandingIntensity(nan)==0.f);
 // Directional gait stays radial, signed and finite over all quadrants.
 for(int x=-1000;x<=1000;x+=20)for(int y=-1000;y<=1000;y+=20){
  const auto d=DirectionalBlend(x,y,870.);
  assert(std::hypot(d.Forward,d.Right)<=1.000001);
  assert(x*d.Forward>=0.f&&y*d.Right>=0.f);
  if(std::hypot(x,y)>5.0)assert(std::abs(x*d.Right-y*d.Forward)<0.0002);
 }
 assert(DirectionalBlend(870.,0.,870.).Forward==1.f);
 assert(DirectionalBlend(-870.,0.,870.).Forward==-1.f);
 assert(DirectionalBlend(0.,435.,870.).Right==0.5f);
 assert(DirectionalBlend(nan,1.,870.).Right==0.f);
 assert(DirectionalBlend(100.,100.,0.).Forward==0.f);
 assert(DirectionalBlend(3.,4.,870.).Forward==0.f);
 assert(ReleaseLanding(1.f,0.125f)==0.5f);
 assert(ReleaseLanding(1.f,1.f)==0.f&&ReleaseLanding(0.5f,nan)==0.5f);
 assert(ReleaseLanding(nan,0.f)==0.f);
 for(int hz:{20,30,60,120,240}){
  float weight=1.f;
  for(int i=0;i<hz;++i)weight=ReleaseLanding(weight,1.f/hz);
  assert(weight==0.f);
 }
 assert(TerrainGrade(0.,1.)==0.f);
 assert(std::abs(TerrainGrade(-1.,1.)-45.f)<0.0001f);
 assert(std::abs(TerrainGrade(1.,1.)+45.f)<0.0001f);
 assert(TerrainGrade(100.,1.)==-60.f);
 assert(TerrainGrade(nan,1.)==0.f&&TerrainGrade(1.,0.)==0.f);
 assert(HasAlignedMovement(100,0,0,1,0,0));
 assert(HasAlignedMovement(0,0,-100,0,0,-1));
 assert(!HasAlignedMovement(-100,0,0,1,0,0));
 assert(!HasAlignedMovement(0,100,0,1,0,0));
 assert(!HasAlignedMovement(100,0,0,0,0,0));
 assert(!HasAlignedMovement(40,0,0,1,0,0));
 assert(!HasAlignedMovement(nan,0,0,1,0,0));
 assert(!HasAlignedMovement(100,0,0,inf,0,0));
 assert(!HasAlignedMovement(1e308,0,0,1,0,0));
 std::uint64_t cases=0;
 for(int i=0;i<=100;++i){
  const float a=i/100.f;
  for(int j=0;j<=100;++j){
   const float b=j/100.f;
   float v=a;
   for(int k=0;k<100;++k){
    const float next=BlendVisual(v,b,0.1f);
    assert(std::isfinite(next)&&next>=std::min(v,b)&&next<=std::max(v,b));
    v=next;
    ++cases;
   }
   assert(v==b);
   assert(BlendVisual(a,b,nan)==a);
   assert(BlendVisual(a,b,-1.f)==a);
   const float grown=Advance(a,b);
   assert(grown>=a&&grown<=1.f&&grown-a<=0.020001f);
  }
 }
 for(int hz: {20,30,60,120,240}){
  float seconds=0.f;int awards=0;
  for(int n=0;n<hz*60;++n)if(AccumulateMovement(seconds,1.f/hz))++awards;
  assert(awards>=59&&awards<=60);
  assert(seconds>=0.f&&seconds<1.f);
 }
 float seconds=0.f;
 assert(!AccumulateMovement(seconds,100.f)&&seconds==0.25f);
 assert(!AccumulateMovement(seconds,nan)&&seconds==0.25f);
 for(int mode=1;mode<=3;++mode){
  float u=0,c=0,l=0,e=0;
  const auto gain=Movement(mode);
  for(int s=0;s<3600;++s){u=Advance(u,gain.Upper);c=Advance(c,gain.Core);l=Advance(l,gain.Legs);e=Advance(e,gain.Conditioning);}
  assert(l>0&&c>0&&e>0&&l<=1&&c<=1&&e<=1);
  assert(mode==3?u>0:u==0);
 }
 std::cout<<"MOONFALL_PHYSIQUE_PORTABLE_PASS: "<<cases<<" interpolation steps plus movement and progression checks\n";
}
