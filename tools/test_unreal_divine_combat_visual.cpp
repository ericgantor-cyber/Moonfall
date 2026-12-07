#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineCombatVisual.h"
#include <cassert>
#include <limits>
int main(){
 using namespace MoonfallDivineAbilities;
 using MoonfallDivineCombatVisual::Sample;
 int Count=0;
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int I=0;I<(G==God::Dom?12:8);++I){
   const auto M=Moves(G)[I];
   ++Count;
   for(int J=0;J<=1000;++J){
    const float R=M.Windup*(1.f-float(J)/1000.f);
    const auto P=Sample(G,M,R,M.Windup,false);
    for(float Weight:{P.Charge,P.Brace,P.Reach,P.Sweep,P.Lift})
     assert(Weight>=0.f&&Weight<=1.f);
    if(J==0||J==1000)assert(P.Charge==0.f);
    const auto Static=Sample(G,M,R,M.Windup,true);
    assert(Static.Charge==0.f&&Static.Brace==0.f&&Static.Reach==0.f&&Static.Sweep==0.f&&Static.Lift==0.f);
   }
   assert(Sample(G,M,-1.f,M.Windup,false).Charge==0.f);
   assert(Sample(G,M,std::numeric_limits<float>::quiet_NaN(),M.Windup,false).Charge==0.f);
   assert(Sample(G,M,M.Windup*0.5f,M.Windup,false).Charge>0.f);
  }
 }
 assert(Count==36);
 assert(Sample(God::Nyra,ZMoves[0],0.5f,1.f,false).Charge==0.f);
 assert(Sample(God::None,ZMoves[0],0.5f,1.f,false).Charge==0.f);
 assert(Sample(God::Z,Invalid,0.5f,1.f,false).Charge==0.f);
 assert(Sample(God::Z,ZMoves[0],0.5f,0.f,false).Charge==0.f);
 assert(Sample(God::Z,ZMoves[0],2.f,1.f,false).Charge==0.f);
}
