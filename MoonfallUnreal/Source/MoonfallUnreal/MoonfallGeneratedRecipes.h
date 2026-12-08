#pragma once
#include "MoonfallRuneSockets.h"

// Version-one deterministic formula IDs. Do not reorder this mapping:
// future catalog versions must preserve existing formula IDs.
namespace MoonfallGeneratedRecipes {
 using namespace MoonfallRuneSockets;
 constexpr int Count=666666;
 constexpr int OutputCount=RuneCount-1;
 constexpr int TreasureSlots=420,TreasureStart=Count-TreasureSlots;
 constexpr int TreasureKey(int Id){
  if(Id<TreasureStart||Id>=Count)return -1;
  const int Key=Id-TreasureStart;
  return Key%14>=1&&Key%14<=12?Key:-1;
 }
 constexpr int TreasureFormula(int Key){
  return Key>=0&&Key<TreasureSlots&&Key%14>=1&&Key%14<=12?TreasureStart+Key:-1;
 }
 constexpr int BrowseTreasure(int Id,int Direction){
  if(Direction!=1&&Direction!=-1)return Id;
  int Key=TreasureKey(Id);
  if(Key<0)return TreasureFormula(Direction>0?1:418);
  for(int I=0;I<TreasureSlots;++I){
   Key=(Key+TreasureSlots+Direction)%TreasureSlots;
   if(TreasureFormula(Key)>=0)return TreasureFormula(Key);
  }
  return Id;
 }
 static_assert(TreasureKey(TreasureFormula(418))==418&&TreasureFormula(419)==-1);
 constexpr int TreasureCount=360;
 // Only authored treasure rooms grant rank discoveries, never entry/exit
 // sentinel slots or appended/corrupt ledger entries.
 template<class Collected> inline int DiscoveryRankLimit(Collected IsCollected){
  int Found=0;
  for(int Key=0;Key<TreasureSlots&&Found<9;++Key)
   if(TreasureFormula(Key)>=0&&IsCollected(Key))++Found;
  return 1+Found;
 }
 template<class Known> inline int CountRecovered(Known IsKnown){
  int N=0;for(int Key=0;Key<TreasureSlots;++Key){const int Id=TreasureFormula(Key);if(Id>=0&&IsKnown(Id))++N;}
  return N;
 }
 template<class Known> inline int BrowseRecovered(int Id,int Direction,Known IsKnown){
  if(Direction!=1&&Direction!=-1)return -1;
  for(int I=0;I<TreasureCount;++I){Id=BrowseTreasure(Id,Direction);if(IsKnown(Id))return Id;}
  return -1;
 }
 template<class Known> inline int BrowseUnrecovered(int Id,int Direction,Known IsKnown){
  return BrowseRecovered(Id,Direction,[&](int Candidate){return !IsKnown(Candidate);});
 }
 constexpr int StepCount=5;
 constexpr int StepSize(int Mode){return Mode==0?1:Mode==1?OutputCount:Mode==2?OutputCount*10:Mode==3?OutputCount*100:Mode==4?OutputCount*1000:1;}
 constexpr int NextStep(int Mode){return Mode>=0&&Mode<StepCount?(Mode+1)%StepCount:0;}
 constexpr int Navigate(int Id,int Direction,int Mode){
  if(Id<0||Id>=Count||(Direction!=1&&Direction!=-1)||Mode<0||Mode>=StepCount)return Id;
  if(Mode==0)return (Id+Count+Direction)%Count;
  // Larger jumps keep the selected output even at either end of its formula bank.
  const int Output=Id%OutputCount;
  const int Rows=(Count-1-Output)/OutputCount+1;
  const int Delta=StepSize(Mode)/OutputCount;
  return Output+OutputCount*((Id/OutputCount+Rows+Direction*(Delta%Rows))%Rows);
 }
 constexpr int TripleCount=680; // choose(17,3), excluding output family
 constexpr int Variants=TripleCount*27;
 static_assert(OutputCount==54&&RuneFamilies==18);
 static_assert((Count+OutputCount-1)/OutputCount<=Variants);
 struct Formula {
  int Id=-1;
  Rune Output=Rune::Empty;
  Rune Catalyst[3]{};
  int Copies[3]{};
  int Salvage=0,RequiredRank=0;
  constexpr bool Valid()const{return Id>=0&&Id<Count&&ValidRune(Output);}
 };
 constexpr int Choose2(int N){return N*(N-1)/2;}
 inline constexpr Formula Decode(int Id){
  if(Id<0||Id>=Count)return {};
  Formula F{};F.Id=Id;F.Output=static_cast<Rune>(1+Id%OutputCount);
  // A coprime permutation spreads the quantity patterns across the catalog.
  const int V=((Id/OutputCount)*19)%Variants;
  int Triple=V%TripleCount,Pattern=V/TripleCount;
  int A=0,B=0,C=0;
  for(;A<15;++A){const int N=Choose2(16-A);if(Triple<N)break;Triple-=N;}
  for(B=A+1;B<16;++B){const int N=16-B;if(Triple<N)break;Triple-=N;}
  C=B+1+Triple;
  const int Excluded=int(BaseRune(F.Output))-1;
  const int Indices[3]={A,B,C};
  int Total=0;
  for(int I=0;I<3;++I){
   F.Catalyst[I]=static_cast<Rune>(1+Indices[I]+int(Indices[I]>=Excluded));
   F.Copies[I]=1+Pattern%3;Pattern/=3;Total+=F.Copies[I];
  }
  const auto Base=ForgeRecipe(F.Output);
  const int Discount=20+5*(Total-3);
  F.Salvage=(Base.Salvage*(100-Discount)+99)/100;
  const int Rank=Total-2;
  F.RequiredRank=Base.RequiredRank>Rank?Base.RequiredRank:Rank;
  return F;
 }
 // Discovery filtering uses only rank metadata; no catalyst decoding per step.
 constexpr int LearnedRank(int Id){
  if(Id<0||Id>=Count)return 0;
  int Pattern=(((Id/OutputCount)*19)%Variants)/TripleCount;
  int Rank=1;for(int I=0;I<3;++I){Rank+=Pattern%3;Pattern/=3;}
  const int Base=ForgeRecipe(static_cast<Rune>(1+Id%OutputCount)).RequiredRank;
  return Rank>Base?Rank:Base;
 }
 template<class Known> inline int NavigateLearned(int Id,int Direction,int Mode,Known IsKnown){
  if((Direction!=1&&Direction!=-1)||Mode<0||Mode>=StepCount)return -1;
  if(Id<0||Id>=Count){Id=Direction>0?Count-1:0;Mode=0;}
  int Candidate=Navigate(Id,Direction,Mode);
  const int Limit=Mode==0?Count:(Count-1-Candidate%OutputCount)/OutputCount+1;
  for(int I=0;I<Limit;++I){
   if(IsKnown(Candidate))return Candidate;
   Candidate=Navigate(Candidate,Direction,Mode==0?0:1);
  }
  return -1;
 }
 // Quantity patterns repeat across each output row. Skip whole rows whose
 // catalyst rank is unavailable; only evaluate source claims for eligible IDs.
 constexpr int PatternRank(int Row){
  int Pattern=((Row*19)%Variants)/TripleCount;
  int Rank=1;for(int I=0;I<3;++I){Rank+=Pattern%3;Pattern/=3;}return Rank;
 }
 template<class Known> inline int NavigateLearnedRank(int Id,int Direction,int Mode,int Rank,Known IsKnown){
  if(Rank<1||Rank>10||(Direction!=1&&Direction!=-1)||Mode<0||Mode>=StepCount)return -1;
  if(Id<0||Id>=Count){Id=Direction>0?Count-1:0;Mode=0;}
  int Candidate=Navigate(Id,Direction,Mode);
  const int Output=Candidate%OutputCount;
  const int Rows=(Count-1-Output)/OutputCount+1;
  if(Mode!=0&&ForgeRecipe(static_cast<Rune>(Output+1)).RequiredRank>Rank)return -1;
  int Remaining=Mode==0?Count:Rows;
  while(Remaining>0){
   const int Row=Candidate/OutputCount;
   if(PatternRank(Row)>Rank){
    const int V=(Row*19)%Variants;
    const int Run=Direction>0?(TripleCount-1-V%TripleCount)/19+1:(V%TripleCount)/19+1;
    int Skip;
    if(Mode==0){
     Skip=Direction>0?(Row+Run)*OutputCount-Candidate:Candidate-(Row-Run+1)*OutputCount+1;
     const int Boundary=Direction>0?Count-Candidate:Candidate+1;
     if(Skip>Boundary)Skip=Boundary;
     if(Skip>Remaining)Skip=Remaining;
     Candidate=(Candidate+Count+Direction*Skip)%Count;
    }else{
     Skip=Run;const int Boundary=Direction>0?Rows-Row:Row+1;
     if(Skip>Boundary)Skip=Boundary;
     if(Skip>Remaining)Skip=Remaining;
     Candidate=Output+OutputCount*((Row+Rows+Direction*Skip)%Rows);
    }
    Remaining-=Skip;continue;
   }
   if(LearnedRank(Candidate)<=Rank&&IsKnown(Candidate))return Candidate;
   Candidate=Navigate(Candidate,Direction,Mode==0?0:1);--Remaining;
  }
  return -1;
 }
 static_assert(LearnedRank(0)==Decode(0).RequiredRank);
 // Mastery applies to generated formulas, not standard forge chains.
 // Round the unit cost up; the whole batch uses the quoted starting rank.
 constexpr int MasteryDiscount(int Rank){return Rank>=1&&Rank<=10?5*((Rank-1)/3):0;}
 constexpr int MasteryCost(int BaseCost,int Rank){
  return BaseCost>0&&BaseCost<=1000?(BaseCost*(100-MasteryDiscount(Rank))+99)/100:BaseCost;
 }
 static_assert(MasteryCost(20,1)==20&&MasteryCost(20,10)==17&&MasteryCost(1,10)==1);
 // A bounded quote; no preallocated recipe table or save data.
 struct Quote {
  Formula Recipe{};
  int Requested=0,Available=0,SalvageCost=0,MissingRankRecipes=0,MissingSalvage=0,MissingBase=0,MissingSpace=0;
  int MissingCatalysts[3]{};
  bool Ready()const{return Recipe.Valid()&&Requested>=1&&Requested<=Available;}
 };
 inline Quote Inspect(int Id,int Quantity,const Inventory& Bag,const ForgeProgress& P,int Salvage){
  Quote Q{};const auto F=Decode(Id);
  if(!F.Valid()||!Bag.Valid()||!P.Valid()||Salvage<0||Quantity<1||Quantity>MaxForgeBatch)return Q;
  const int UnitCost=MasteryCost(F.Salvage,P.Rank());
  Q.Recipe=F;Q.Requested=Quantity;Q.SalvageCost=UnitCost*Quantity;
  Q.MissingRankRecipes=F.RequiredRank>P.RecipeRankLimit?F.RequiredRank-P.RecipeRankLimit:0;
  const auto Base=ForgeRecipe(F.Output);
  int N=MaxForgeBatch;
  const int Space=MaxOwned-Bag.Counts[int(F.Output)];
  Q.MissingSpace=Quantity>Space?Quantity-Space:0;
  Q.MissingSalvage=Q.SalvageCost>Salvage?Q.SalvageCost-Salvage:0;
  const int BaseNeeded=Base.Copies*Quantity;
  const int BaseHave=Base.Copies>0?Bag.Counts[int(Base.Input)]:0;
  Q.MissingBase=BaseNeeded>BaseHave?BaseNeeded-BaseHave:0;
  if(Space<N)N=Space;
  if(Salvage/UnitCost<N)N=Salvage/UnitCost;
  if(Base.Copies>0&&Bag.Counts[int(Base.Input)]/Base.Copies<N)N=Bag.Counts[int(Base.Input)]/Base.Copies;
  for(int I=0;I<3;++I){
   const int Have=Bag.Counts[int(F.Catalyst[I])],Need=F.Copies[I]*Quantity;
   Q.MissingCatalysts[I]=Need>Have?Need-Have:0;
   if(Have/F.Copies[I]<N)N=Have/F.Copies[I];
  }
  Q.Available=P.Rank()<F.RequiredRank?0:N;
  return Q;
 }
 // Explicit search within a single output bank, never the entire catalog.
 // Prefer the lowest salvage cost, then the smallest stable formula ID.
 template<class Known>
 inline int RecommendKnown(Rune Output,int Quantity,const Inventory& Bag,const ForgeProgress& P,int Salvage,Known IsKnown){
  if(!ValidRune(Output)||!Bag.Valid()||!P.Valid()||Salvage<0||Quantity<1||Quantity>MaxForgeBatch)return -1;
  const auto Base=ForgeRecipe(Output);
  const int Rank=P.Rank();
  if(Rank<Base.RequiredRank||Quantity>MaxOwned-Bag.Counts[int(Output)]
    ||(Base.Copies>0&&Bag.Counts[int(Base.Input)]<Base.Copies*Quantity))return -1;
  int Eligible=0;
  for(int I=1;I<=RuneFamilies;++I)
   if(I!=int(BaseRune(Output))&&Bag.Counts[I]>=Quantity)++Eligible;
  if(Eligible<3)return -1;
  int Best=-1,BestCost=Base.Salvage+1;
  for(int Id=int(Output)-1;Id<Count;Id+=OutputCount){
   if(LearnedRank(Id)>Rank||(TreasureKey(Id)>=0&&!IsKnown(Id)))continue;
   const auto F=Decode(Id);
   const int Cost=MasteryCost(F.Salvage,Rank);
   if(F.RequiredRank>Rank||Cost>=BestCost||Cost*Quantity>Salvage)continue;
   bool Has=true;
   for(int I=0;I<3;++I)if(Bag.Counts[int(F.Catalyst[I])]<F.Copies[I]*Quantity){Has=false;break;}
   if(Has){Best=Id;BestCost=Cost;}
  }
  return Best;
 }
 inline int Recommend(Rune Output,int Quantity,const Inventory& Bag,const ForgeProgress& P,int Salvage){
  return RecommendKnown(Output,Quantity,Bag,P,Salvage,[](int){return true;});
 }
 inline bool Craft(int Id,int Quantity,Inventory& Bag,ForgeProgress& P,int& Salvage){
  const auto Q=Inspect(Id,Quantity,Bag,P,Salvage);
  if(!Q.Ready()||Quantity>Q.Available)return false;
  auto Candidate=Bag;auto Progress=P;
  const auto& F=Q.Recipe;
  for(int I=0;I<3;++I)Candidate.Counts[int(F.Catalyst[I])]-=F.Copies[I]*Quantity;
  // Reuse the normal forge path for output limits, prerequisites and XP.
  int StandardBudget=ForgeRecipe(F.Output).Salvage*Quantity;
  if(!ForgeBatch(Candidate,Progress,StandardBudget,F.Output,Quantity))return false;
  Bag=Candidate;P=Progress;Salvage-=Q.SalvageCost;return true;
 }
 static_assert(Decode(0).Valid()&&Decode(Count-1).Valid());
 static_assert(!Decode(-1).Valid()&&!Decode(Count).Valid());
}
