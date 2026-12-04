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
   assert(actual==static_cast<Shape>(expected));
  }
 }
 static_assert(PhaseShape(Shape::None,3,4)==Shape::None);
 static_assert(PhaseShape(static_cast<Shape>(4),3,4)==Shape::None);
 for(int t=0;t<4;++t) {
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
 return 0;
}
