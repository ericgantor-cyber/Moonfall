#include "../../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineAbilities.h"
#include <cassert>
#include <limits>
using namespace MoonfallDivineAbilities;
int main(){
 for(God g:{God::Z,God::Nyra,God::Morvella}){
  for(int p=1;p<=3;++p)for(int n=0;n<100;++n){
   auto m=Select(g,p,n);
   assert(m.Id&&Label(m.Id)&&m.Outer>m.Inner&&m.Inner>=0&&m.Windup>=1.2f&&m.Damage<=2.3f);
   assert(m.Id==Moves(g)[n%(p==3?4:p)].Id);
   if(m.Geometry!=Shape::Radial)continue;
   assert(Hit(double(m.Outer)*m.Outer,m.Outer,m.Inner));
   assert(!Hit(double(m.Outer+1)*(m.Outer+1),m.Outer,m.Inner));
   assert(Hit(0,m.Outer,m.Inner)==(m.Inner==0));
   if(m.Inner>0){assert(Hit(double(m.Inner)*m.Inner,m.Outer,m.Inner));assert(!Hit(double(m.Inner-1)*(m.Inner-1),m.Outer,m.Inner));}
  }
 }
 assert(!Select(God::None,1,0).Id);
 assert(!Select(God::Z,4,0).Id);
 assert(!Select(God::Nyra,1,-1).Id);
 assert(!Label("Unknown"));
 for(God g:{God::Z,God::Nyra,God::Morvella}){
  const auto M=Select(g,3,3);
  const auto F=Rectangles(M.Geometry,M.Outer,M.Inner);
  assert(F.Count>=1&&F.Count<=2);
  for(int i=0;i<F.Count;++i){
   const auto B=F.Boxes[i];
   assert(HitLocal(M.Geometry,B.X,B.Y,M.Outer,M.Inner));
   assert(HitLocal(M.Geometry,B.X+B.HalfX,B.Y+B.HalfY,M.Outer,M.Inner));
  }
  assert(!HitLocal(M.Geometry,1000,1000,M.Outer,M.Inner));
 }
 assert(!HitLocal(Shape::TwinLanes,0,0,560,80));
 assert(HitLocal(Shape::TwinLanes,0,160,560,80));
 assert(!HitLocal(Shape::Cross,300,300,550,95));
 assert(!HitLocal(Shape::Lane,-1,0,600,105));
 assert(!HitLocal(Shape::Lane,std::numeric_limits<double>::quiet_NaN(),0,600,105));
 assert(!Hit(std::numeric_limits<double>::quiet_NaN(),300,0));
 assert(!Hit(0,0,0));
}
