#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineTransitionVisual.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineAbilities.h"
#include <cassert>
#include <cmath>
#include <limits>
#include <initializer_list>
int main(){
 namespace D=MoonfallDivineAbilities;
 for(int I=0;I<=1000;++I){
  const float Base=I/1000.f;
  assert(D::RelicGlow(Base,false,.28f)==Base);
  const float Enhanced=D::RelicGlow(Base,true,.28f);
  assert(Enhanced>=Base&&Enhanced<=1.f);
 }
 assert(D::RelicGlow(.9f,true,.28f)==1.f);
 assert(D::RelicGlow(.5f,true,-1.f)==.5f);
 assert(D::RelicGlow(std::numeric_limits<float>::quiet_NaN(),true,.28f)==0.f);
 for(int G=-1;G<=5;++G)for(int Phase=0;Phase<=5;++Phase)
  for(int Count=-1;Count<60;++Count){
   const auto God=static_cast<D::God>(G);
   const auto Surge=D::RelicSurge(God,Phase,Count,1.5f,1.5f);
   const bool Active=G>=1&&G<=4&&Phase>=2&&Phase<=4&&Count>=0&&Count%3==2;
   assert(Surge.Active==Active);
   if(Active){assert(Surge.Damage>1.5f&&Surge.Damage<=2.3f);assert(Surge.Warning>1.5f&&Surge.Warning<=5.f);}
   else assert(Surge.Damage==1.5f&&Surge.Warning==1.5f);
  }
 assert(D::RelicSurge(D::God::Dom,4,2,2.2f,4.9f).Damage==2.3f);
 assert(D::RelicSurge(D::God::Dom,4,2,2.2f,4.9f).Warning==5.f);
 assert(!D::RelicSurge(D::God::Z,4,100000,1.f,1.f).Active);
 assert(!D::RelicSurge(D::God::Z,4,2,std::numeric_limits<float>::quiet_NaN(),1.f).Active);
 for(int G=-1;G<=5;++G){
  const auto God=static_cast<D::God>(G);
  const bool Known=G>=1&&G<=4;
  assert((D::RelicName(God)[0]!='\0')==Known);
  float Previous=0.f;
  for(int Phase=0;Phase<=5;++Phase){
   const bool Valid=Known&&Phase>=1&&Phase<=4;
   const float Energy=D::RelicEnergy(God,Phase);
   assert((D::RelicStage(God,Phase)[0]!='\0')==Valid);
   if(Valid){assert(Energy>Previous&&Energy<=1.f);Previous=Energy;}
   else assert(Energy==0.f);
  }
  for(float Weight:{-1.f,0.f,.75f,1.f,2.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()})
   assert(D::ValidBustWeight(God,Weight)==(G==3&&std::isfinite(Weight)&&Weight>=0.f&&Weight<=1.f));
 }
 using namespace MoonfallDivineTransitionVisual;
 constexpr float Duration=1.5f;
 for(int God=1;God<=4;++God){
  Pose Previous=Sample(God,Duration,Duration,false);
  for(int I=0;I<=1500;++I){
   const float Remaining=Duration*(1.f-float(I)/1500.f);
   const auto P=Sample(God,Remaining,Duration,false);
   assert(P.Fold>=-18.f&&P.Fold<=36.f);
   assert(P.Span>=0.81f&&P.Span<=1.11f);
   assert(P.CrownScale>=1.f&&P.CrownScale<=1.121f);
   assert(P.Energy>=0.f&&P.Energy<=1.f);
   assert(std::abs(P.Fold-Previous.Fold)<1.f);
   assert(std::abs(P.Energy-Previous.Energy)<0.02f);
   const auto Body=SampleBody(God,Remaining,Duration,false);
   assert(Body.Brace>=0.f&&Body.Brace<=1.f);
   assert(Body.Lift>=0.f&&Body.Lift<=1.f);
   assert(Body.Reach>=0.f&&Body.Reach<=1.f);
   assert(Body.HeadTilt>=-1.f&&Body.HeadTilt<=1.f);
   const auto StaticBody=SampleBody(God,Remaining,Duration,true);
   assert(StaticBody.Brace==0.f&&StaticBody.Lift==0.f&&StaticBody.Reach==0.f&&StaticBody.HeadTilt==0.f);
   if(I==0||I==1500)assert(Body.Brace==0.f&&Body.Lift==0.f&&Body.Reach==0.f&&Body.HeadTilt==0.f);
   Previous=P;
   const auto Static=Sample(God,Remaining,Duration,true);
   assert(Static.Fold==0.f&&Static.Span==1.f&&Static.CrownScale==1.f&&Static.Energy==0.f);
  }
  assert(Previous.Fold==0.f&&Previous.Energy==0.f);
 }
 for(float Invalid:{-1.f,2.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}){
  assert(Sample(1,Invalid,Duration,false).Energy==0.f);
 }
 assert(Sample(0,1.f,Duration,false).Fold==0.f);
 assert(Sample(5,1.f,Duration,false).Fold==0.f);
 assert(Sample(1,1.f,0.f,false).Energy==0.f);
}
