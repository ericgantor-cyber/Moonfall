#include "../../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineAbilities.h"
#include <cassert>
#include <limits>
using namespace MoonfallDivineAbilities;
int main(){
 for(God g:{God::Z,God::Nyra,God::Morvella}){
  for(int p=1;p<=3;++p)for(int n=0;n<100;++n){
   auto m=Select(g,p,n);
   assert(m.Id&&Label(m.Id)&&m.Outer>m.Inner&&m.Inner>=0&&m.Windup>=1.2f&&m.Damage<=2.3f);
   assert(m.Id==Moves(g)[n%p].Id);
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
 assert(!Hit(std::numeric_limits<double>::quiet_NaN(),300,0));
 assert(!Hit(0,0,0));
}
