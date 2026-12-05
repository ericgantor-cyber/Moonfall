#include "../../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineAbilities.h"
#include <cassert>
#include <limits>
using namespace MoonfallDivineAbilities;
int main(){
 assert(ResolveForm(1,100.f,100.f)==1);
 assert(ResolveForm(1,75.f,100.f)==2);
 assert(ResolveForm(2,50.f,100.f)==3);
 assert(ResolveForm(3,25.f,100.f)==4);
 assert(ResolveForm(4,100.f,100.f)==4);
 assert(ResolveForm(1,1.f,100.f)==4);
 assert(ResolveForm(1,0.f,100.f)==1);
 assert(ResolveForm(1,std::numeric_limits<float>::quiet_NaN(),100.f)==1);
 assert(ResolveForm(1,101.f,100.f)==1);
 assert(ResolveForm(2,1.f,0.f)==2);
 assert(FormCount(God::None)==3);
 for(God g:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  assert(FormCount(g)==4);
  for(int phase=1;phase<=4;++phase)assert(FormName(g,phase)[0]);
  assert(!FormName(g,0)[0]&&!FormName(g,5)[0]);
 }
 for(God g:{God::Z,God::Nyra,God::Morvella}){
  for(int p=1;p<=4;++p)for(int n=0;n<100;++n){
   auto m=Select(g,p,n);
   assert(m.Id&&Label(m.Id)&&m.Outer>m.Inner&&m.Inner>=0&&m.Windup>=1.2f&&m.Damage<=2.3f);
   assert(m.Id==Moves(g)[n%PoolCount(p)].Id);
   if(m.Geometry!=Shape::Radial)continue;
   assert(Hit(double(m.Outer)*m.Outer,m.Outer,m.Inner));
   assert(!Hit(double(m.Outer+1)*(m.Outer+1),m.Outer,m.Inner));
   assert(Hit(0,m.Outer,m.Inner)==(m.Inner==0));
   if(m.Inner>0){assert(Hit(double(m.Inner)*m.Inner,m.Outer,m.Inner));assert(!Hit(double(m.Inner-1)*(m.Inner-1),m.Outer,m.Inner));}
  }
 }
 assert(!Select(God::None,1,0).Id);
 assert(!Select(God::Z,5,0).Id);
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
 assert(PoolCount(1)==1&&PoolCount(2)==3&&PoolCount(3)==5&&PoolCount(4)==8);
 for(God g:{God::Z,God::Nyra,God::Morvella}){
  for(int i=0;i<5;++i){
   const auto m=Select(g,3,i);
   assert(Find(m.Id).Geometry==m.Geometry&&Evasion(m));
  }
 }
 const auto prison=Select(God::Z,3,4);
 assert(Rectangles(prison.Geometry,prison.Outer,prison.Inner).Count==4);
 assert(!HitLocal(prison.Geometry,0,0,320,85));
 assert(HitLocal(prison.Geometry,235,0,320,85));
 assert(HitLocal(prison.Geometry,320,320,320,85));
 assert(!HitLocal(prison.Geometry,321,321,320,85));
 const auto burst=Select(God::Nyra,3,4);
 assert(Circles(burst.Geometry,burst.Outer,burst.Inner).Count==3);
 assert(HitLocal(burst.Geometry,0,0,290,125));
 assert(HitLocal(burst.Geometry,0,290,290,125));
 assert(HitLocal(burst.Geometry,0,-290,290,125));
 assert(!HitLocal(burst.Geometry,0,145,290,125));
 const auto fork=Select(God::Morvella,3,4);
 assert(Rectangles(fork.Geometry,fork.Outer,fork.Inner).Count==3);
 assert(HitLocal(fork.Geometry,325,0,650,75));
 assert(HitLocal(fork.Geometry,325,225,650,75));
 assert(!HitLocal(fork.Geometry,325,112,650,75));
 assert(!HitLocal(fork.Geometry,-1,0,650,75));
 for(std::uint32_t seed=0;seed<128;++seed){
  Rotation r;
  for(int p=1;p<=4;++p){
   int n=0;
   for(int cycle=0;cycle<20;++cycle){
    unsigned seen=0;
    for(int j=0;j<PoolCount(p);++j,++n){
     const int index=Plan(r,p,seed,n);
     assert(index>=0&&index<PoolCount(p));
     assert(Plan(r,p,seed,n)==index); // retries do not consume the bag
     if(PoolCount(p)>1)assert(index!=r.Last);
     assert(!(seen&(1u<<index)));
     seen|=1u<<index;
     assert(Commit(r,p,index));
    }
    assert(seen==(1u<<PoolCount(p))-1u);
   }
  }
 }
 static_assert(CatalogIdentity("heaven_hell_ascendant")==God::Dom);
 static_assert(Identity("heaven_hell_ascendant")==God::None);
 static_assert(CatalogIdentity("z_void_reaper")==God::Z);
 for(int p=1;p<=4;++p){
  assert(PoolCount(God::Dom,p)==3);
  for(int n=0;n<24;++n){
   const auto m=Select(God::Dom,p,n);
   assert(m.Id==DomMoves[(p-1)*3+n%3].Id);
   assert(Find(m.Id).Outer==m.Outer&&Evasion(m));
   assert(m.Outer>m.Inner&&m.Windup>=1.2f&&m.Damage<=2.3f);
   assert(HitLocal(m.Geometry,m.Outer,0,m.Outer,m.Inner));
   assert(!HitLocal(m.Geometry,m.Outer+1,0,m.Outer,m.Inner));
  }
 }
 assert(!Select(God::Dom,0,0).Id&&!Select(God::Dom,5,0).Id);
 assert(!Select(God::Dom,1,-1).Id);
 for(God g:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  const int count=g==God::Dom?12:8;
  for(int i=0;i<count;++i){
   const auto m=Moves(g)[i];
   assert(Find(m.Id).Id==m.Id);
   for(God h:{God::Z,God::Nyra,God::Morvella,God::Dom})
    for(int j=0;j<(h==God::Dom?12:8);++j)
     if(g!=h||i!=j)assert(std::string_view(m.Id)!=Moves(h)[j].Id);
  }
 }
 Rotation invalid;
 assert(Plan(invalid,0,1,0)==-1&&!Commit(invalid,3,-1));
 assert(CastRange(Find("VoidJudgment"))==750.f);
 assert(CastRange(Find("EclipsePulse"))==410.f);
 assert(CastRange(Find("Unknown"))==0.f);
}
