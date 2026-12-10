#pragma once
#include "MoonfallGearAdvisorPolicy.h"
namespace MoonfallChampionLegacy {
constexpr bool Valid(int Won,int Paid){return Won>=0&&Won<=63&&Paid>=0&&Paid<=63&&(Paid&~Won)==0;}
constexpr int Bit(int Region){return Region>=0&&Region<6?1<<Region:0;}
constexpr int Pending(int Won,int Paid){
 if(!Valid(Won,Paid))return -1;
 for(int R=0;R<6;++R)if((Won&~Paid)&Bit(R))return R;
 return -1;
}
constexpr int Count(int Mask){
 if(Mask<0||Mask>63)return 0;
 int N=0;for(int R=0;R<6;++R)if(Mask&Bit(R))++N;return N;
}
constexpr int Reward(int Region,int ActiveSlots){
 using namespace MoonfallEquipmentLayout;
 if(!Bit(Region)||!ValidFullActiveCount(ActiveSlots))return 0;
 constexpr int Slots[6]={0,1,2,3,7,8};
 const int Code=EncodeFullItem(Slots[Region],1+Region%3,5,10);
 return CanOperateFull(Code,ActiveSlots,EInventoryOperation::Equip)?Code:0;
}
static_assert(Valid(63,63)&&!Valid(1,2)&&!Valid(64,0));
static_assert(Pending(5,1)==2&&Pending(63,63)==-1&&Count(63)==6);
static_assert(Reward(0,9)!=0&&Reward(5,9)!=0&&Reward(-1,9)==0);
}
