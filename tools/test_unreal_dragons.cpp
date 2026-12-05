#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDragons.h"
#include <cassert>
#include <cstring>
int main(){
 using namespace MoonfallLegacyDragons;
 const char* names[]={"Thaloryx","Aerys","Ignaroth","Terrakon","Aetherion"};
 for(int id=-1;id<=5;++id)for(int phase=0;phase<=4;++phase)for(int seq=-1;seq<=120;++seq){
  const bool due=Valid(id)&&phase==3&&seq>0&&seq%6==0;
  const int move=FuryMove(id,phase,seq);
  assert(due?(move>=1&&move<=5):move==0);
  assert((FuryLabel(id,phase,seq)[0]!=0)==due);
 }
 for(int i=0;i<5;++i){
  assert(std::strcmp(Profiles[i].Name,names[i])==0);
  assert(Profiles[i].Health>=1.f&&Profiles[i].Damage>=1.f);
  for(int j=0;j<i;++j)assert(std::strcmp(Profiles[i].Id,Profiles[j].Id)!=0);
 }
 for(int i=0;i<5;++i)assert(FuryMove(4,3,6*(i+1))==i+1);
 assert(FuryMove(4,3,36)==1);
}
