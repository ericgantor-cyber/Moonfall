#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallGeneratedRecipes.h"
#include <cassert>
int main(){
 namespace G=MoonfallGeneratedRecipes;
 using namespace MoonfallRuneSockets;
 for(int Id=0;Id<G::Count;++Id){
  const auto F=G::Decode(Id);
  assert(F.Valid()&&F.Id==Id&&F.Salvage>0);
  for(int I=0;I<3;++I){
   assert(ValidRune(F.Catalyst[I])&&BaseRune(F.Output)!=F.Catalyst[I]);
   assert(F.Copies[I]>=1&&F.Copies[I]<=3);
  }
  for(int Mode=0;Mode<G::StepCount;++Mode){
   const int Next=G::Navigate(Id,1,Mode);
   assert(Next>=0&&Next<G::Count&&G::Navigate(Next,-1,Mode)==Id);
   assert(Mode==0||Next%G::OutputCount==Id%G::OutputCount);
  }
 }
 for(int Id:{0,53,54,12345,G::Count-1}){
  Inventory Stock{};for(int I=1;I<RuneCount;++I)Stock.Counts[I]=15;
  ForgeProgress P{};P.Crafts=45;int Funds=9999;
  const auto F=G::Decode(Id);assert(G::Inspect(Id,1,Stock,P,Funds).Ready());
  assert(G::Craft(Id,1,Stock,P,Funds));
  assert(Stock.Counts[int(F.Output)]==16&&P.Crafts==46&&Funds==9999-F.Salvage);
  for(int I=0;I<3;++I)assert(Stock.Counts[int(F.Catalyst[I])]==15-F.Copies[I]);
  const auto Before=Stock;const int OldFunds=Funds;
  assert(!G::Craft(Id,6,Stock,P,Funds));
  assert(Funds==OldFunds&&P.Crafts==46);
  for(int I=0;I<RuneCount;++I)assert(Stock.Counts[I]==Before.Counts[I]);
 }
 return 0;
}
