#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAscendant.h"
#include <cassert>
#include <limits>
#include <cstring>
#include <initializer_list>
int main(){
 using namespace MoonfallAscendant;
 assert(Resolve(1,76,100)==1 && Resolve(1,75,100)==2);
 assert(Resolve(2,50,100)==3 && Resolve(3,25,100)==4);
 assert(Resolve(4,99,100)==4 && Resolve(1,0,100)==1);
 assert(Resolve(1,1,0)==1 && Resolve(2,std::numeric_limits<float>::quiet_NaN(),100)==2);
 assert(Resolve(1,1,0.1f)==1 && Resolve(1,0.02f,0.1f)==4);
 assert(VisualProgress(1)==0.f && VisualProgress(4)==1.f);
 assert(CenterOnCaster(4,0) && !CenterOnCaster(4,1));
 for(int p=1;p<=4;++p){
  assert(Form(p).Warning>=1.5f && Form(p).Radius>0);
  for(int c=0;c<3;++c){
   assert(MoveIndex(p,c)==(p-1)*3+c);
   assert(MoveIndex(p,c+3)==MoveIndex(p,c));
   const auto& m=Move(p,c);
   assert(m.Warning>=1.5f && m.Radius>0 && m.Damage>0 && m.Damage<=2.3f);
  }
 }
 assert(MoveIndex(-1,-1)==0);
 assert(PhaseCount==4);
 for(int g=1;g<=4;++g){
  auto god=static_cast<God>(g);
  assert(IsGod(god));
  for(int p=1;p<=4;++p)assert(std::strlen(GodForm(god,p))>0);
  assert(std::strcmp(GodForm(god,1),GodForm(god,4))!=0);
 }
 assert(!IsGod(God::None)&&std::strlen(GodForm(God::None,1))==0);
 assert(std::strlen(GodForm(God::Z,5))==0);
 for(auto god:{God::Z,God::Nyra}){
  for(int c=0;c<2;++c){auto m=FinalGodMove(god,c);assert(m.Radius>0&&m.Warning>=1.5f&&m.Damage<=2.3f);}
  assert(FinalGodMove(god,0).CasterCentered!=FinalGodMove(god,1).CasterCentered);
 }
 assert(std::strcmp(PhaseName(4),"Infernal Abyssal God")==0);
 assert(std::strcmp(MoveName(4,2),"Voidflame Rupture")==0);
 assert(std::strcmp(MoveName(4,5),MoveName(4,2))==0);
 assert(Move(4,2).Damage>Move(4,0).Damage);
 assert(CenterOnCaster(4,2) && !CenterOnCaster(4,4));
}
