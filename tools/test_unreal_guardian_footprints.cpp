#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallGuardianFootprint.h"
#include <cassert>
#include <limits>
using namespace MoonfallGuardianFootprint;
int main(){
 const float NaN=std::numeric_limits<float>::quiet_NaN();
 for(int t=0;t<4;++t){
  const Shape authored=static_cast<Shape>(t);
  for(int phase=0;phase<=4;++phase)for(int seq=-1;seq<=100;++seq){
   const Shape actual=PhaseShape(authored,phase,seq);
   int expected=t;
   if(seq>0&&phase==2&&seq%3==0)expected=(t+1)%4;
   if(seq>0&&phase==3&&seq%2==0)expected=(t+(seq%4==0?2:1))%4;
   if(seq>0&&phase==2&&seq%6==0)expected=4;
   if(seq>0&&phase==3&&seq%6==0)expected=4;
   if(seq>0&&phase==3&&seq%8==0)expected=5;
   assert(actual==static_cast<Shape>(expected));
  }
 }
 static_assert(PhaseShape(Shape::None,3,4)==Shape::None);
 static_assert(PhaseShape(static_cast<Shape>(4),3,4)==Shape::None);
 for(int t=0;t<6;++t) {
  const Shape shape=static_cast<Shape>(t);
  assert(Name(shape)[0]!='\0');
  assert(!Hit(shape,0,0,0,0,1,0,NaN,0,100));
  assert(!Hit(shape,0,0,0,0,1,0,0,0,-1));
 }
 assert(!Hit(Shape::MoonboundRing,0,0,0,0,1,0,0,0,100));
 assert(Hit(Shape::MoonboundRing,0,0,0,0,1,0,60,0,100));
 assert(!Hit(Shape::MoonboundRing,0,0,0,0,1,0,120,0,100));
 assert(Hit(Shape::EmberCharge,0,0,0,0,1,0,90,4,100));
 assert(!Hit(Shape::EmberCharge,0,0,0,0,1,0,-90,4,100));
 assert(!Hit(Shape::EmberCharge,0,0,0,0,1,0,90,50,100));
 assert(Hit(Shape::VenomPool,0,0,100,20,1,0,100,20,100));
 assert(!Hit(Shape::VenomPool,0,0,100,20,1,0,0,0,100));
 assert(Hit(Shape::EclipseCross,0,0,0,0,1,0,80,4,100));
 assert(Hit(Shape::EclipseCross,0,0,0,0,1,0,4,80,100));
 assert(!Hit(Shape::EclipseCross,0,0,0,0,1,0,60,60,100));
 for(int t=0;t<6;++t){
  const Shape shape=static_cast<Shape>(t);
  for(int phase=1;phase<=3;++phase){
   const auto p=Profile(shape,phase);
   assert(p.Windup>=1.35f&&p.Windup<=1.75f);
   assert(p.Damage>=1.25f&&p.Damage<=1.82f);
   assert(p.Reach>=2.f&&p.Reach<=2.2f);
   assert(p.Recovery>=0.2f&&p.Recovery<=0.6f);
   if(phase>1)assert(p.Damage>Profile(shape,phase-1).Damage);
  }
 }
 assert(Profile(Shape::None,3).Recovery==0.f);
 for(int r=10;r<=1000;r+=10){
  const float range=float(r);
  for(int sign=-1;sign<=1;sign+=2){
   const float center=range*FrostOffset*sign;
   assert(Hit(Shape::FrostLanes,0,0,0,0,1,0,range*0.5f,center,range));
   assert(Hit(Shape::FrostLanes,0,0,0,0,0,1,-center,range*0.5f,range));
   assert(!Hit(Shape::FrostLanes,0,0,0,0,1,0,-range*0.1f,center,range));
   assert(!Hit(Shape::FrostLanes,0,0,0,0,1,0,range*1.1f,center,range));
  }
  assert(!Hit(Shape::FrostLanes,0,0,0,0,1,0,range*0.5f,0,range));
  assert(!Hit(Shape::FrostLanes,0,0,0,0,0,0,0,0,range));
  assert(Hit(Shape::StormDiamond,0,0,20,30,1,0,20+range*0.4f,30+range*0.4f,range));
  assert(!Hit(Shape::StormDiamond,0,0,20,30,1,0,20+range*0.5f,30+range*0.5f,range));
 }
 return 0;
}
