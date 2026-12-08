#include <algorithm>
#include <vector>
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSpellBook.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallGeneratedRecipes.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallOceanCrafting.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallFishing.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallProfessionProgress.h"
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
  const int Cost=G::MasteryCost(F.Salvage,P.Rank());
  assert(G::Craft(Id,1,Stock,P,Funds));
  assert(Stock.Counts[int(F.Output)]==16&&P.Crafts==46&&Funds==9999-Cost);
  for(int I=0;I<3;++I)assert(Stock.Counts[int(F.Catalyst[I])]==15-F.Copies[I]);
  const auto Before=Stock;const int OldFunds=Funds;
  assert(!G::Craft(Id,6,Stock,P,Funds));
  assert(Funds==OldFunds&&P.Crafts==46);
  for(int I=0;I<RuneCount;++I)assert(Stock.Counts[I]==Before.Counts[I]);
 }
 {
  namespace O=MoonfallOceanCrafting;
  MoonfallOceanGathering::FCollection C{};
  MoonfallAquaticRewards::FSessionGear Gear{};
  O::FWorkshop W{};
  for(int I=0;I<4;++I)C.Harvested[I]=100;
  C.Fish[0]=10;
  for(int Family=0;Family<7;++Family){
   for(int Rank=1;Rank<=10;++Rank){
    const int R=O::RecommendFormula(Family,Rank,10,W,C,Gear);
    assert(O::Generated(R)&&O::FormulaFamily(R)==Family&&O::FormulaRank(R)<=Rank);
    assert(O::Quote(W,R,Rank,10,C,Gear).Ready());
    int Cost=0;for(int I=0;I<4;++I)Cost+=O::MaterialCost(R,I);
    assert(Cost==(O::FormulaRank(R)==1?1:8*(O::FormulaRank(R)-1)));
   }
  }
  W.Bait=O::BaitCapacity;
  assert(O::RecommendFormula(2,10,10,W,C,Gear)==-1);
  assert(O::RecommendFormula(3,10,10,W,C,Gear)==-1);
  W.Bait=0; C.Harvested[0]=0;
  assert(O::RecommendFormula(0,10,10,W,C,Gear)==-1);
  C.Harvested[0]=1;C.Harvested[1]=C.Harvested[2]=C.Harvested[3]=0;
  const int Low=O::RecommendFormula(0,10,10,W,C,Gear);
  assert(O::FormulaRank(Low)==1&&O::Quote(W,Low,10,10,C,Gear).Ready());
  assert(W.CookingCrafts==0&&W.Spent[0]==0&&C.Harvested[0]==1);
  // Smart selection fills the available stock instead of choosing a
  // higher-rank recipe that produces fewer total supplies.
  C.Harvested[0]=24; C.Fish[0]=10;
  const int Meal=O::RecommendFormula(0,4,10,W,C,Gear);
  const auto MealQuote=O::Quote(W,Meal,4,10,C,Gear);
  assert(O::FormulaRank(Meal)==1&&MealQuote.BatchOutput()==5);
  assert(O::FQuote{}.BatchOutput()==0);
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Variant:{0,1000,666665}){
    const int R=O::FormulaId(Family,Variant);
    assert(O::CraftRowForQuantity(R,1)==0);
    for(int Qty=2;Qty<=O::MaxBatchCrafts;++Qty){
     const int Row=O::CraftRowForQuantity(R,Qty);
     assert(Row>=0&&Row<O::DetailRowCount(R));
     assert(O::BatchQuantityForRow(R,Row)==Qty);
    }
    assert(O::CraftRowForQuantity(R,0)==-1&&O::CraftRowForQuantity(R,6)==-1);
   }
  assert(O::CraftRowForQuantity(-1,1)==-1&&O::CraftRowForQuantity(1,2)==-1);
  // Training priority is explicit, capped at the next rank requirement,
  // and does not invent fishing or gathering XP.
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Target=0;Target<=4;++Target)
    for(int Available=0;Available<=5;++Available)
     {
      assert(O::TrainingPriority(Family,Available,Target)==(Family<=2?std::min(Available,Target):0));
      assert(O::RecommendedQuantity(Family,Available,Target)==(Family<=2&&Target>0?std::min(Available,Target):Available));
     }
  // Check the sparse stock case independently: neither objective may
  // fabricate a ready recipe when a profession has no matching materials.
  for(int Family=0;Family<O::FamilyCount;++Family){
   const int Regular=O::RecommendFormula(Family,10,10,W,C,Gear);
   const int Training=O::RecommendFormula(Family,10,10,W,C,Gear,1023u,4);
   if(Regular<0)assert(Training<0);
   else assert(Training>=0&&O::Quote(W,Training,10,10,C,Gear).Ready());
  }
  // The prior low-material test intentionally depleted minerals. Use an
  // independent stocked fixture for the cross-profession comparisons.
  MoonfallOceanGathering::FCollection TrainingStock{};
  for(int I=0;I<4;++I)TrainingStock.Harvested[I]=100;
  TrainingStock.Fish[0]=10;
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Target=1;Target<=4;++Target){
    const int Regular=O::RecommendFormula(Family,10,10,W,TrainingStock,Gear);
    const int Training=O::RecommendFormula(Family,10,10,W,TrainingStock,Gear,1023u,Target);
    assert(Regular>=0&&Training>=0);
    if(Family>2)assert(Training==Regular);
    else{
     const auto A=O::Quote(W,Regular,10,10,TrainingStock,Gear),B=O::Quote(W,Training,10,10,TrainingStock,Gear);
     assert(B.Ready()&&O::TrainingPriority(Family,B.Available,Target)>=O::TrainingPriority(Family,A.Available,Target));
     const int AQ=O::RecommendedQuantity(Family,A.Available,Target),BQ=O::RecommendedQuantity(Family,B.Available,Target);
     if(AQ==BQ){
      int AC=0,BC=0;for(int I=0;I<4;++I){AC+=O::MaterialCost(Regular,I)*AQ;BC+=O::MaterialCost(Training,I)*BQ;}
      assert(BC<=AC);
     }
    }
   }
  // Requirements remain useful when the requested batch cannot be afforded.
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Qty=1;Qty<=O::MaxBatchCrafts;++Qty)
    for(int Stock:{0,1,5,20,100}){
     MoonfallOceanGathering::FCollection Materials{};
     O::FWorkshop Ledger{};
     for(int I=0;I<4;++I)Materials.Harvested[I]=Stock;
     Materials.Fish[0]=Stock;
     const int R=O::FormulaId(Family,1000);
     const auto Need=O::BatchRequirements(Ledger,R,Qty,Materials);
     assert(Need.Valid);
     for(int I=0;I<4;++I){
      const int Cost=O::MaterialCost(R,I)*Qty;
      assert(Need.Required[I]==Cost&&Need.Missing[I]==(Cost>Stock?Cost-Stock:0));
      assert(Ledger.Spent[I]==0);
     }
     const int Fish=O::NeedsFish(R)?Qty:0;
     assert(Need.FishRequired==Fish&&Need.FishMissing==(Fish>Stock?Fish-Stock:0));
    }
  // The best individual stop can produce a worse itinerary than a pair
  // of complementary regions. Prefer fewer stops over the waypoint tie.
  {
   MoonfallOceanGathering::FCollection OptimalStock{};
   O::FBatchRequirements OptimalNeed{};
   OptimalNeed.Valid=true;
   for(int I=0;I<4;++I)OptimalNeed.Missing[I]=1;
   for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id)OptimalStock.ReadyAt[Id]=30;
   OptimalStock.ReadyAt[0]=0;OptimalStock.ReadyAt[1]=0;
   OptimalStock.ReadyAt[MoonfallOceanGathering::RegionalNode(1,0)]=0;
   OptimalStock.ReadyAt[MoonfallOceanGathering::RegionalNode(1,2)]=0;
   OptimalStock.ReadyAt[MoonfallOceanGathering::RegionalNode(3,1)]=0;
   OptimalStock.ReadyAt[MoonfallOceanGathering::RegionalNode(3,3)]=0;
   const auto Optimal=O::PlanSupplyItinerary(OptimalNeed,OptimalStock,0,(1u<<1)|(1u<<3),-1);
   assert(Optimal.Complete()&&Optimal.Count==2&&Optimal.ReadyUnits==4);
   assert(Optimal.Stops[0].Province==1&&Optimal.Stops[1].Province==3);
   const auto Restricted=O::PlanSupplyItinerary(OptimalNeed,OptimalStock,0,1u<<1,-1);
   assert(!Restricted.Complete()&&Restricted.Count==2&&Restricted.ReadyUnits==3);
   assert(Restricted.Remaining[3]==1);
  }
  // Single-stop optimality includes partial supply and stable destination ties.
  {
   MoonfallOceanGathering::FCollection SingleStock{};
   O::FBatchRequirements SingleNeed{};
   SingleNeed.Valid=true;SingleNeed.Missing[0]=1;
   const auto Preferred=O::PlanSupplyItinerary(SingleNeed,SingleStock,0,511u,8);
   assert(Preferred.Count==1&&Preferred.Complete()&&Preferred.Stops[0].Province==8);
   const auto Stable=O::PlanSupplyItinerary(SingleNeed,SingleStock,0,511u);
   assert(Stable.Count==1&&Stable.Stops[0].Province==-1);
   SingleNeed.Missing[0]=5;
   const auto Partial=O::PlanSupplyItinerary(SingleNeed,SingleStock,0,0u,8);
   assert(Partial.Count==1&&!Partial.Complete()&&Partial.ReadyUnits==3&&Partial.Remaining[0]==2);
  }
  // Forecast only currently depleted nodes, with the exact last renewal
  // needed to complete the outstanding material requirements.
  {
   MoonfallOceanGathering::FCollection RenewalStock{};
   O::FBatchRequirements RenewalNeed{};
   RenewalNeed.Valid=true;RenewalNeed.Missing[0]=3;RenewalNeed.Missing[2]=2;
   RenewalStock.ReadyAt[0]=10;RenewalStock.ReadyAt[4]=20;
   RenewalStock.ReadyAt[2]=15;RenewalStock.ReadyAt[6]=30;
   const auto Route=O::PlanSupplyItinerary(RenewalNeed,RenewalStock,0,0u);
   const auto Renewal=O::ForecastSupplyRenewal(RenewalNeed,Route,RenewalStock,0,0u);
   assert(Route.ReadyUnits==2&&Renewal.FutureUnits==3&&Renewal.MissingUnits==3);
   assert(Renewal.NextSeconds==10&&Renewal.CompleteSeconds==20);
   RenewalNeed.Missing[0]=5;
   const auto PartialRoute=O::PlanSupplyItinerary(RenewalNeed,RenewalStock,0,0u);
   const auto Partial=O::ForecastSupplyRenewal(RenewalNeed,PartialRoute,RenewalStock,0,0u);
   assert(Partial.FutureUnits==3&&Partial.MissingUnits==5&&Partial.CompleteSeconds<0);
  }
  // Fishing supply recommendations respect explored banks and live cooldowns.
  {
   MoonfallFishing::FSchoolStock Corrupt{};
   Corrupt.RecoverAt[0]=-1;
   assert(Corrupt.Remaining(0,0)==0&&!Corrupt.Take(0,0));
   assert(MoonfallFishing::SchoolSupply(Corrupt,0).Ready==28);
   MoonfallFishing::FSchoolStock SupplyBanks[10]{};
   const auto Preferred=MoonfallFishing::RecommendFishingSupply(SupplyBanks,0,1u<<3,2,3);
   assert(Preferred.Province==3&&Preferred.Ready==32);
   const auto Multi=MoonfallFishing::PlanFishingItinerary(SupplyBanks,0,(1u<<3)|(1u<<4),40,4,1u|(1u<<4));
   assert(Multi.Count==2&&Multi.Ready==40&&Multi.ExtraStops==0);
   assert(Multi.Provinces[0]==-1&&Multi.Provinces[1]==3);
   const auto PartialMulti=MoonfallFishing::PlanFishingItinerary(SupplyBanks,0,0u,40,3,1u<<4);
   assert(PartialMulti.Count==1&&PartialMulti.Ready==32&&PartialMulti.ExtraStops==1);
   const auto CombinedMulti=MoonfallFishing::PlanFishingItinerary(SupplyBanks,0,1u<<3,32,3,1u);
   assert(CombinedMulti.Count==1&&CombinedMulti.Provinces[0]==-1&&CombinedMulti.ExtraStops==0);
    MoonfallFishing::FSchoolStock SharedRoute[10]{};
    for(int Slot=0;Slot<=4;Slot+=4)for(int I=0;I<MoonfallFishing::SchoolCount;++I){
     SharedRoute[Slot].Used[I]=MoonfallFishing::SchoolCapacity;
     SharedRoute[Slot].RecoverAt[I]=30;
    }
    SharedRoute[0].Used[0]=0;SharedRoute[4].Used[0]=0;
    const auto Outside=MoonfallFishing::RecommendFishingSupply(SharedRoute,0,(1u<<3)|(1u<<4),8,4,1u|(1u<<4));
    assert(Outside.Province==4&&Outside.Ready==32);
    const auto Shared=MoonfallFishing::PlanFishingItinerary(SharedRoute,0,(1u<<3)|(1u<<4),8,4,1u|(1u<<4));
    assert(Shared.Count==2&&Shared.Ready==8&&Shared.ExtraStops==0);
    // Fast paths retain maximum coverage, minimum extra stops and stable ties.
    const auto AllKnown=MoonfallFishing::PlanFishingItinerary(SupplyBanks,0,511u,321,3,1u);
    assert(AllKnown.Count==10&&AllKnown.Ready==320&&AllKnown.ExtraStops==9);
    const auto SinglePreferred=MoonfallFishing::PlanFishingItinerary(SupplyBanks,0,511u,5,3,0u);
    assert(SinglePreferred.Count==1&&SinglePreferred.Provinces[0]==3&&SinglePreferred.Ready==5);
    const auto SingleShared=MoonfallFishing::PlanFishingItinerary(SupplyBanks,0,511u,5,3,1u);
    assert(SingleShared.Count==1&&SingleShared.Provinces[0]==-1&&SingleShared.ExtraStops==0);
    const auto PartialShared=MoonfallFishing::PlanFishingItinerary(SharedRoute,0,(1u<<3)|(1u<<4),9,4,1u|(1u<<4));
    assert(PartialShared.Count==1&&PartialShared.Provinces[0]==4&&PartialShared.ExtraStops==1);


   const auto Combined=MoonfallFishing::RecommendFishingSupply(SupplyBanks,0,1u<<3,2,3,1u);
   assert(Combined.Province==-1&&Combined.Ready==32);
   const auto Hidden=MoonfallFishing::RecommendFishingSupply(SupplyBanks,0,0u,2,-1,1u<<4);
   assert(Hidden.Province==-1);
   MoonfallFishing::FSchoolStock ScarceBanks[10]{};
   for(int I=0;I<MoonfallFishing::SchoolCount;++I){
    ScarceBanks[0].Used[I]=MoonfallFishing::SchoolCapacity;
    ScarceBanks[0].RecoverAt[I]=20;
   }
   assert(MoonfallFishing::RecommendFishingSupply(ScarceBanks,0,1u<<3,2,-1,1u).Province==3);

   assert(MoonfallFishing::RecommendFishingSupply(SupplyBanks,0,0u,2,3).Province==-1);
   for(int I=0;I<MoonfallFishing::SchoolCount;++I){
    SupplyBanks[0].Used[I]=MoonfallFishing::SchoolCapacity;SupplyBanks[0].RecoverAt[I]=30;
    SupplyBanks[4].Used[I]=MoonfallFishing::SchoolCapacity;SupplyBanks[4].RecoverAt[I]=10;
   }
   // Earlier first renewal alone is insufficient when multiple schools are needed.
   MoonfallFishing::FSchoolStock DeadlineBanks[10]{};
   for(int I=0;I<MoonfallFishing::SchoolCount;++I){
    DeadlineBanks[0].Used[I]=4;DeadlineBanks[0].RecoverAt[I]=40;
    DeadlineBanks[4].Used[I]=4;DeadlineBanks[4].RecoverAt[I]=20;
   }
   DeadlineBanks[0].RecoverAt[0]=5;
   assert(MoonfallFishing::SchoolSupplyDeadline(DeadlineBanks[0],0,5)==40);
   assert(MoonfallFishing::SchoolSupplyDeadline(DeadlineBanks[4],0,5)==20);
   assert(MoonfallFishing::SchoolSupplyDeadline(DeadlineBanks[4],0,33)<0);
   const auto GlobalRenewal=MoonfallFishing::ForecastFishingRenewal(DeadlineBanks,0,1u<<3,33);
   assert(GlobalRenewal.Ready==0&&GlobalRenewal.Future==33&&GlobalRenewal.NextSeconds==5&&GlobalRenewal.CompleteSeconds==20);
   const auto RestrictedRenewal=MoonfallFishing::ForecastFishingRenewal(DeadlineBanks,0,0u,33);
   assert(RestrictedRenewal.Future==32&&RestrictedRenewal.CompleteSeconds<0);
   const auto ReadyRenewal=MoonfallFishing::ForecastFishingRenewal(SupplyBanks,30,1u<<3,40);
   assert(ReadyRenewal.Ready==40&&ReadyRenewal.Future==0&&ReadyRenewal.CompleteSeconds==0);
   const auto Full=MoonfallFishing::RecommendFishingSupply(DeadlineBanks,0,1u<<3,5,-1);
   assert(Full.Province==3&&Full.CompleteSeconds==20);
   const auto Wait=MoonfallFishing::RecommendFishingSupply(SupplyBanks,0,1u<<3,2);
   assert(Wait.Province==3&&Wait.Ready==0&&Wait.NextSeconds==10);
   assert(MoonfallFishing::RecommendFishingSupply(SupplyBanks,10,1u<<3,2).Ready==32);
   assert(MoonfallFishing::RecommendFishingSupply(SupplyBanks,0,511u,0).Province==-2);
  }
  // The global material counter cannot be exceeded by combining regional stock.
  {
   MoonfallOceanGathering::FCollection CapStock{};
   CapStock.Harvested[0]=MoonfallOceanGathering::MaxMaterialPerType-2;
   O::FBatchRequirements CapNeed{};
   CapNeed.Valid=true;CapNeed.Missing[0]=5;CapNeed.Missing[1]=2;
   const auto Route=O::PlanSupplyItinerary(CapNeed,CapStock,0,511u);
   assert(Route.ReadyUnits==4&&Route.Remaining[0]==3&&Route.Remaining[1]==0&&!Route.Complete());
   assert(CapStock.MaterialRenewal(0,0).ReadyNodes==2);
   const auto Renewal=O::ForecastSupplyRenewal(CapNeed,Route,CapStock,0,511u);
   assert(Renewal.FutureUnits==0&&Renewal.CompleteSeconds<0);
   CapStock.Harvested[0]=MoonfallOceanGathering::MaxMaterialPerType;
   const auto Capped=O::PlanSupplyItinerary(CapNeed,CapStock,0,511u);
   assert(Capped.ReadyUnits==2&&Capped.Remaining[0]==5);
   CapStock.Harvested[0]=-1;
   assert(O::PlanSupplyItinerary(CapNeed,CapStock,0,511u).Count==0);
  }
  // Rank-matched formulas should favor owned ingredients when planning a trip.
  {
   const int Supply[4]={8,8,8,8},Owned[4]={1,0,6,0};
   const int Ordinary=O::AffordableRankFormula(0,2,Supply);
   const int Optimized=O::AffordableRankFormula(0,2,Supply,Owned);
   assert(Ordinary>=0&&Optimized>=0&&O::FormulaRank(Optimized)==2);
   int Before=0,After=0;
   for(int I=0;I<4;++I){
    const int A=O::MaterialCost(Ordinary,I)-Owned[I];
    const int B=O::MaterialCost(Optimized,I)-Owned[I];
    Before+=A>0?A:0;After+=B>0?B:0;
    assert(O::MaterialCost(Optimized,I)<=Supply[I]);
   }
   assert(Before==7&&After==1);
   const int Invalid[4]={9,0,0,0};
   assert(O::AffordableRankFormula(0,2,Supply,Invalid)==-1);
  }
  // Fully depleted nodes must still produce a complete renewal forecast.
  {
   MoonfallOceanGathering::FCollection Depleted{};
   O::FBatchRequirements Need{};
   Need.Valid=true;Need.Missing[0]=2;
   for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id)Depleted.ReadyAt[Id]=30;
   Depleted.ReadyAt[0]=10;
   const auto Route=O::PlanSupplyItinerary(Need,Depleted,0,0u);
   const auto Forecast=O::ForecastSupplyRenewal(Need,Route,Depleted,0,0u);
   assert(Route.Count==0&&Forecast.FutureUnits==2&&Forecast.NextSeconds==10&&Forecast.CompleteSeconds==30);
  }
  // Future recipe suggestions use the earliest accessible renewal rather
  // than promising inaccessible or repeatedly harvested ingredients.
  {
   MoonfallOceanGathering::FCollection FutureStock{};
   O::FWorkshop FutureWorkshop{};
   MoonfallAquaticRewards::FSessionGear FutureGear{};
   for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id)FutureStock.ReadyAt[Id]=30;
   FutureStock.ReadyAt[MoonfallOceanGathering::RegionalNode(3,0)]=10;
   const auto Island=O::RecommendRenewingFormula(0,1,1,FutureWorkshop,FutureStock,FutureGear,0,0u,0u);
   assert(Island.Recipe>=0&&Island.WaitSeconds==30&&O::FormulaKnown(Island.Recipe,0u));
   const auto Region=O::RecommendRenewingFormula(0,1,1,FutureWorkshop,FutureStock,FutureGear,0,1u<<3,0u);
   assert(Region.Recipe>=0&&Region.WaitSeconds==10);
   FutureWorkshop.Provisions=O::ProvisionCapacity;
   assert(O::RecommendRenewingFormula(0,1,1,FutureWorkshop,FutureStock,FutureGear,0,511u,0u).Recipe==-1);
  }
  // Smart selection can guide gathering without exposing unknown recipes
  // or treating a full output inventory as an ingredient shortage.
  {
   MoonfallOceanGathering::FCollection GatherStock{};
   O::FWorkshop GatherWorkshop{};
   MoonfallAquaticRewards::FSessionGear GatherGear{};
   const int Suggested=O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,0u,0u);
   assert(Suggested>=0&&O::FormulaKnown(Suggested,0u)&&O::FormulaFamily(Suggested)==0);
   assert(!O::Quote(GatherWorkshop,Suggested,1,1,GatherStock,GatherGear,0u).Ready());
   // Recipes needing fish can wait on a school even when all materials are ready.
   assert(O::NeedsFish(Suggested));
   MoonfallFishing::FSchoolStock RecipeBanks[10]{};
   for(int I=0;I<MoonfallFishing::SchoolCount;++I){
    RecipeBanks[0].Used[I]=MoonfallFishing::SchoolCapacity;
    RecipeBanks[0].RecoverAt[I]=25;
   }
   assert(O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,0u,0u,&RecipeBanks)==-1);
   const auto FishWait=O::RecommendRenewingFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,0u,0u,&RecipeBanks);
   assert(FishWait.Recipe>=0&&FishWait.WaitSeconds==25);
   // Training can choose the earliest deadline satisfying an entire batch.
   for(int Slot=0;Slot<10;++Slot)for(int I=0;I<MoonfallFishing::SchoolCount;++I){
    RecipeBanks[Slot].Used[I]=MoonfallFishing::SchoolCapacity;
    RecipeBanks[Slot].RecoverAt[I]=40;
   }
   RecipeBanks[0].RecoverAt[0]=10;
   RecipeBanks[4].RecoverAt[0]=20;
   const auto FirstFish=O::RecommendRenewingFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,511u,0u,&RecipeBanks);
   assert(FirstFish.WaitSeconds==10&&FirstFish.Quantity==1);
   const auto TrainingBatch=O::RecommendRenewingFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,511u,0u,&RecipeBanks,5);
   assert(TrainingBatch.WaitSeconds==20&&TrainingBatch.Quantity==5);
   for(int Slot=1;Slot<10;++Slot)RecipeBanks[Slot]=MoonfallFishing::FSchoolStock{};
   for(int I=0;I<MoonfallFishing::SchoolCount;++I)RecipeBanks[0].RecoverAt[I]=25;

   assert(O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,1u<<3,0u,&RecipeBanks)>=0);
   // A training-aware recommendation remains learned and within output capacity.
   const int Training=O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,511u,0u,&RecipeBanks,3);
   assert(Training>=0&&O::FormulaKnown(Training,0u)&&O::FormulaFamily(Training)==0);
   assert(O::MissingBatchSpace(GatherWorkshop,Training,1,GatherGear)==0);
   const int NoTraining=O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,511u,0u,&RecipeBanks,0);
   assert(NoTraining==O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,511u,0u,&RecipeBanks));


   for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id)GatherStock.ReadyAt[Id]=30;
   assert(O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,0,0u,0u)==-1);
   GatherWorkshop.Provisions=O::ProvisionCapacity;
   assert(O::RecommendGatherableFormula(0,1,1,GatherWorkshop,GatherStock,GatherGear,30,511u,0u)==-1);
   assert(O::RecommendGatherableFormula(-1,1,1,GatherWorkshop,GatherStock,GatherGear,30,511u,0u)==-1);
  }
  // An itinerary cannot count a region twice or invent undiscovered supply.
  {
   MoonfallOceanGathering::FCollection RouteStock{};
   O::FBatchRequirements RouteNeed{};
   RouteNeed.Valid=true;RouteNeed.Missing[0]=5;RouteNeed.Missing[2]=4;
   const auto Route=O::PlanSupplyItinerary(RouteNeed,RouteStock,0,(1u<<1)|(1u<<3),3);
   assert(Route.Count==3&&Route.Complete()&&Route.ReadyUnits==9);
   assert(Route.Stops[0].Province==-1&&Route.Stops[1].Province==3&&Route.Stops[2].Province==1);
   assert(Route.Remaining[0]==0&&Route.Remaining[2]==0);
   const auto IslandOnly=O::PlanSupplyItinerary(RouteNeed,RouteStock,0,0u,3);
   assert(IslandOnly.Count==1&&IslandOnly.ReadyUnits==6&&!IslandOnly.Complete());
   assert(IslandOnly.Remaining[0]==2&&IslandOnly.Remaining[2]==1);
   RouteNeed.Missing[0]=-1;
   assert(O::PlanSupplyItinerary(RouteNeed,RouteStock,0,511u).Count==0);
  }
  // A supply trip covers multiple ingredient shortages without revealing new regions.
  {
   MoonfallOceanGathering::FCollection TripStock{};
   O::FBatchRequirements TripNeed{};
   TripNeed.Valid=true;TripNeed.Missing[0]=1;TripNeed.Missing[2]=1;
   auto Trip=O::PlanRegionalSupplies(TripNeed,TripStock,0,1u<<3,3);
   assert(Trip.Province==3&&Trip.ReadyUnits==2&&Trip.ReadyTypes==2&&Trip.Complete());
   TripStock.ReadyAt[MoonfallOceanGathering::RegionalNode(3,2)]=30;
   Trip=O::PlanRegionalSupplies(TripNeed,TripStock,0,1u<<3,3);
   assert(Trip.Province==-1&&Trip.Complete());
   Trip=O::PlanRegionalSupplies(TripNeed,TripStock,0,0u,5);
   assert(Trip.Province==-1);
   TripNeed.Missing[0]=5;
   Trip=O::PlanRegionalSupplies(TripNeed,TripStock,0,0u);
   assert(Trip.ReadyUnits==4&&Trip.MissingUnits==6&&!Trip.Complete());
   TripNeed.Missing[0]=-1;
   assert(O::PlanRegionalSupplies(TripNeed,TripStock,0,0u).Province==-2);
  }
  // Regional advice excludes undiscovered provinces and prefers a ready selected destination.
  {
   MoonfallOceanGathering::FCollection RegionalStock{};
   O::FBatchRequirements RegionalNeed{};
   RegionalNeed.Valid=true;RegionalNeed.Missing[0]=2;
   for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id)
    if(MoonfallOceanGathering::MaterialType(Id)==0&&MoonfallOceanGathering::ResourceProvince(Id)==-1)RegionalStock.ReadyAt[Id]=30;
   assert(O::GatherNextRegional(RegionalNeed,RegionalStock,0,0u).Province==-1);
   assert(O::GatherNextRegional(RegionalNeed,RegionalStock,0,1u<<2).Province==2);
   assert(O::GatherNextRegional(RegionalNeed,RegionalStock,0,(1u<<2)|(1u<<4),4).Province==4);
   assert(O::GatherNextRegional(RegionalNeed,RegionalStock,0,1u<<2,4).Province==2);
   RegionalStock.ReadyAt[MoonfallOceanGathering::RegionalNode(2,0)]=40;
   const auto Waiting=O::GatherNextRegional(RegionalNeed,RegionalStock,0,1u<<2,2);
   assert(Waiting.Province==-1&&Waiting.Advice.NextSeconds==30);
   assert(RegionalStock.MaterialRenewal(0,0,9).NextSeconds<0);
  }
  // Gathering advice prefers ready shortages and falls back to earliest renewal.
  {
   MoonfallOceanGathering::FCollection AdviceStock{};
   O::FBatchRequirements AdviceNeed{};
   AdviceNeed.Valid=true;AdviceNeed.Missing[0]=3;AdviceNeed.Missing[1]=5;
   assert(O::GatherNext(AdviceNeed,AdviceStock,0).Material==1);
   for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id)
    if(MoonfallOceanGathering::MaterialType(Id)==1)AdviceStock.ReadyAt[Id]=20;
   assert(O::GatherNext(AdviceNeed,AdviceStock,0).Material==0);
   for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id)
    if(MoonfallOceanGathering::MaterialType(Id)==0)AdviceStock.ReadyAt[Id]=30;
   const auto Advice=O::GatherNext(AdviceNeed,AdviceStock,5);
   assert(Advice.Material==1&&Advice.ReadyNodes==0&&Advice.NextSeconds==15);
   assert(O::GatherNext(AdviceNeed,AdviceStock,20).ReadyNodes==12);
   assert(O::GatherNext(AdviceNeed,AdviceStock,-1).Material==-1);
   assert(O::GatherNext(O::FBatchRequirements{},AdviceStock,0).Material==-1);
  }
  // Post-batch shortages must reflect the simulated inventory, not live stock.
  {
   MoonfallOceanGathering::FCollection LimitStock{};
   LimitStock.Fish[0]=5;LimitStock.Harvested[0]=5;
   O::FWorkshop LimitWorkshop{};
   MoonfallAquaticRewards::FSessionGear LimitGear{};
   const auto LimitQuote=O::Quote(LimitWorkshop,4,1,1,LimitStock,LimitGear);
   const auto PartialBatch=O::PreviewBatch(LimitWorkshop,4,4,LimitQuote,LimitStock,LimitGear);
   assert(PartialBatch.Ready&&!PartialBatch.NextMissingMaterials&&!PartialBatch.NextMissingFish&&PartialBatch.NextMissingSpace==0);
   const auto FullBatch=O::PreviewBatch(LimitWorkshop,4,5,LimitQuote,LimitStock,LimitGear);
   assert(FullBatch.Ready&&FullBatch.NextMissingMaterials==1u&&FullBatch.NextMissingFish&&FullBatch.NextMissingSpace==1);
   assert(LimitWorkshop.Provisions==0&&LimitWorkshop.Spent[0]==0&&LimitWorkshop.FishSpent[0]==0);
  }
  // Balanced fish consumption is deterministic, and previews match commits.
  {
   MoonfallOceanGathering::FCollection FishStock{};
   FishStock.Fish[0]=1;FishStock.Fish[1]=4;FishStock.Fish[2]=3;
   FishStock.Harvested[0]=20;
   O::FWorkshop FishWorkshop{};
   MoonfallAquaticRewards::FSessionGear FishGear{};
   assert(FishWorkshop.FirstAvailableFish(FishStock)==1);
   const auto FishQuote=O::Quote(FishWorkshop,4,1,1,FishStock,FishGear);
   const auto FishPreview=O::PreviewBatch(FishWorkshop,4,3,FishQuote,FishStock,FishGear);
   assert(FishPreview.Ready&&FishPreview.FishCost[0]==0&&FishPreview.FishCost[1]==2&&FishPreview.FishCost[2]==1);
   assert(FishWorkshop.FishSpent[1]==0);
   assert(FishWorkshop.CraftBatch(4,3,FishStock,FishGear));
   for(int I=0;I<3;++I)assert(FishWorkshop.FishSpent[I]==FishPreview.FishCost[I]);
   assert(FishWorkshop.FirstAvailableFish(FishStock)==1);
  }
  // Corrupted stock must not become extra ingredients or overflow arithmetic.
  {
   MoonfallOceanGathering::FCollection Materials{};
   MoonfallAquaticRewards::FSessionGear CorruptionTestGear{};
   for(int I=0;I<4;++I)Materials.Harvested[I]=20;
   Materials.Fish[0]=20;
   for(int Bad:{-2147483647-1,-1,21,2147483647}){
    O::FWorkshop Ledger{};
    Ledger.Spent[0]=Bad;
    assert(Ledger.RemainingMaterial(0,Materials)==-1);
    assert(Ledger.AvailableMaterials(Materials)==-1);
    assert(!O::BatchRequirements(Ledger,4,1,Materials).Valid);
    assert(!O::Quote(Ledger,4,1,1,Materials,CorruptionTestGear).Ready());
    assert(!Ledger.Craft(4,Materials,CorruptionTestGear)&&Ledger.Spent[0]==Bad);
    Ledger=O::FWorkshop{};
    Ledger.FishSpent[0]=Bad;
    assert(Ledger.RemainingFish(Materials)==-1);
    assert(!O::BatchRequirements(Ledger,4,1,Materials).Valid);
    assert(!O::Quote(Ledger,4,1,1,Materials,CorruptionTestGear).Ready());
    assert(!Ledger.Craft(4,Materials,CorruptionTestGear)&&Ledger.FishSpent[0]==Bad);
   }
   O::FWorkshop Ledger{};
   assert(O::Quote(Ledger,4,1,1,Materials,CorruptionTestGear).Ready());
   assert(Ledger.Craft(4,Materials,CorruptionTestGear));
   assert(Ledger.RemainingMaterial(0,Materials)==19&&Ledger.RemainingFish(Materials)==19);
  }
  assert(!O::BatchRequirements(W,-1,1,C).Valid);
  assert(!O::BatchRequirements(W,0,0,C).Valid);
  assert(!O::BatchRequirements(W,1,2,C).Valid);
  // Exact storage deficit, independent of ingredient affordability.
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Variant:{0,1000,666665})
    for(int Qty=1;Qty<=O::MaxBatchCrafts;++Qty){
     const int R=O::FormulaId(Family,Variant);
     const int Capacity=Family==0?O::ProvisionCapacity:Family==1?3:Family<4?O::BaitCapacity:O::FieldCapacity;
     const int Yield=Family==0?O::MealYield(R):Family==1?O::TonicYield(R):Family<4?O::BaitYield(R):O::FieldYield(R);
     assert(O::EmptyStorageBatchLimit(R)==std::min(O::MaxBatchCrafts,Capacity/Yield));
     for(int Stock=0;Stock<=Capacity;++Stock){
      O::FWorkshop Ledger{};
      MoonfallAquaticRewards::FSessionGear Supplies{};
      if(Family==0)Ledger.Provisions=Stock;
      else if(Family==1)Supplies.TonicCharges=Stock;
      else if(Family<4)Ledger.Bait=Stock;
      else Ledger.FieldCharges[Family-4]=Stock;
      const int Missing=Qty*Yield+Stock-Capacity;
      assert(O::MissingBatchSpace(Ledger,R,Qty,Supplies)==(Missing>0?Missing:0));
     }
    }
  assert(O::MissingBatchSpace(W,1,2,Gear)==-1);
  assert(O::MissingBatchSpace(W,0,6,Gear)==-1);
  assert(O::MissingBatchSpace(W,-1,1,Gear)==-1);
  assert(O::MissingBatchSpace(W,O::TotalRecipeCount,1,Gear)==-1);
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Rank:{1,4,7,10}){
    const int R=O::FormulaId(Family,0);
    const auto Q=O::Quote(W,R,Rank,10,C,Gear);
    assert(Q.BatchOutput()==(Q.Ready()?Q.Available*Q.OutputPerCraft:0));
   }
  C.Harvested[0]=100;
  const int Bait=O::RecommendFormula(3,10,10,W,C,Gear);
  const auto BaitQuote=O::Quote(W,Bait,10,10,C,Gear);
  assert(O::FormulaRank(Bait)==1&&BaitQuote.OutputPerCraft*BaitQuote.Available==20);
  assert(W.Bait==0&&W.CookingCrafts==0&&W.Spent[0]==0);
  W.Spent[0]=101;
  assert(O::RecommendFormula(3,10,10,W,C,Gear)==-1);
 }
 // Every learned treasure formula competes with ordinary recipes, and
 // no undiscovered formula can be recommended even with unlimited stock.
 {
  namespace O=MoonfallOceanCrafting;
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Rank:{1,4,7,10})for(unsigned Mask:{0u,341u,682u,1023u})
    for(int Stock:{8,40,100}){
     MoonfallOceanGathering::FCollection C{};
     MoonfallAquaticRewards::FSessionGear Gear{};
     O::FWorkshop W{};
     for(int I=0;I<4;++I)C.Harvested[I]=Stock;
     C.Fish[0]=10;
     const int Selected=O::RecommendFormula(Family,Rank,10,W,C,Gear,Mask);
     int Output=0,Cost=0;
     if(Selected>=0){
      assert(O::FormulaKnown(Selected,Mask)&&O::FormulaRank(Selected)<=Rank);
      const auto Q=O::Quote(W,Selected,Rank,10,C,Gear,Mask);
      assert(Q.Ready()&&O::FormulaFamily(Selected)==Family);
      Output=Q.OutputPerCraft*Q.Available;
      for(int I=0;I<4;++I)Cost+=O::MaterialCost(Selected,I)*Q.Available;
     }
     for(int Source=0;Source<O::TreasureSources;++Source){
      const int R=O::TreasureFormula(Family,Source);
      const auto Q=O::Quote(W,R,Rank,10,C,Gear,Mask);
      if(!Q.Ready())continue;
      int OtherCost=0;for(int I=0;I<4;++I)OtherCost+=O::MaterialCost(R,I)*Q.Available;
      const int OtherOutput=Q.OutputPerCraft*Q.Available;
      assert(Output>OtherOutput||(Output==OtherOutput&&(Cost<OtherCost||(Cost==OtherCost&&Selected<=R))));
     }
     assert(W.Bait==0&&W.CookingCrafts==0&&W.AlchemyCrafts==0&&W.SmithingCrafts==0);
     for(int I=0;I<4;++I)assert(W.Spent[I]==0);
    }
 }
 // Compare the optimized selector with the authoritative quote for each output.
 for(int Rank:{1,4,7,10})for(int Quantity:{1,3,5}){
  Inventory Stock{};
  for(int I=1;I<RuneCount;++I)Stock.Counts[I]=(I*7+Rank)%16;
  ForgeProgress P{};P.Crafts=45;P.RecipeRankLimit=Rank;
  for(int R=1;R<RuneCount;++R){
   const auto Output=static_cast<Rune>(R);
   const int Selected=G::Recommend(Output,Quantity,Stock,P,500);
   int Expected=-1,Best=1000000;
   for(int Id=R-1;Id<G::Count;Id+=G::OutputCount){
    const auto F=G::Decode(Id);
    const int Cost=G::MasteryCost(F.Salvage,P.Rank());
    if(Cost>=Best)continue;
    if(G::Inspect(Id,Quantity,Stock,P,500).Ready()){Expected=Id;Best=Cost;}
   }
   assert(Selected==Expected);
  }
 }
 {Inventory Empty{};ForgeProgress P{};P.Crafts=45;
  assert(G::Recommend(Rune::Might,1,Empty,P,500)==-1);
  assert(G::Recommend(Rune::Empty,1,Empty,P,500)==-1);
  assert(G::Recommend(Rune::Might,6,Empty,P,500)==-1);
 }
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track)
  for(int Found=0;Found<=10;++Found)for(int Actions=0;Actions<=100;++Actions)
   for(int Target=1;Target<=10;++Target){
    using namespace MoonfallProfessionProgress;
    const auto Plan=PlanRank(Track,Actions,Found,Target);
    const auto Current=Progress(Track,Actions,Found);
    assert(Plan.Valid&&Plan.CurrentRank==Current.Rank&&Plan.Ready()==(Current.Rank>=Target));
    assert(Progress(Track,Actions+Plan.MissingActions,Found+Plan.MissingFolios).Rank>=Target);
    if(Plan.MissingActions>0)
     assert(Progress(Track,Actions+Plan.MissingActions-1,Found+Plan.MissingFolios).Rank<Target);
    if(Plan.MissingFolios>0)
     assert(Progress(Track,Actions+Plan.MissingActions,Found+Plan.MissingFolios-1).Rank<Target);
    assert(Plan.RankAfterNextFolio==Progress(Track,Actions,Found<9?Found+1:9).Rank);
   }
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track)
  for(int Found=0;Found<=10;++Found)
   for(int Before=0;Before<=40;++Before)
    for(int Gain=0;Gain<=5;++Gain){
     using namespace MoonfallProfessionProgress;
     const auto Report=TrainingGain(Track,Before,Before+Gain,Found);
     assert(Report.Valid&&Report.Actions==Gain);
     assert(Report.RankBefore==Progress(Track,Before,Found).Rank);
     assert(Report.RankAfter==Progress(Track,Before+Gain,Found).Rank);
     assert(Report.DiscoveryRequired==Progress(Track,Before+Gain,Found).RecipeRequired);
    }
 assert(!MoonfallProfessionProgress::TrainingGain(3,4,3,1).Valid);
 for(int Id=0;Id<MoonfallFishing::SchoolCount;++Id)
  for(int Rank:{1,4,7,10}){
   MoonfallFishing::FSchoolStock School{};
   const double Recovery=MoonfallProfessionProgress::FishingSchoolRecovery(Rank);
   for(int Count=0;Count<MoonfallFishing::SchoolCapacity;++Count){
    assert(School.Remaining(Id,10.0)==MoonfallFishing::SchoolCapacity-Count);
    assert(School.Take(Id,10.0,Recovery));
   }
   assert(School.Remaining(Id,10.0)==0);
   assert(School.Remaining(Id,10.0+Recovery-0.01)==0);
   assert(School.Remaining(Id,10.0+Recovery)==MoonfallFishing::SchoolCapacity);
   assert(School.Take(Id,10.0+Recovery,Recovery));
   assert(School.Remaining(Id,10.0+Recovery)==MoonfallFishing::SchoolCapacity-1);
   assert(School.Remaining(-1,10.0)==0);
  }
 for(int Track:{0,1,2,6})
  for(int Found=0;Found<=10;++Found)
   for(int Before=0;Before<=40;++Before){
    using namespace MoonfallProfessionProgress;
    assert(NewlyBanked(Track,Before,Before+1,Found)==(!Progress(Track,Before,Found).RecipeRequired&&Progress(Track,Before+1,Found).RecipeRequired));
    assert(!NewlyBanked(Track,Before,Before,Found));
   }
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track)
  for(int Found=0;Found<=10;++Found)
   for(int Actions=0;Actions<=40;++Actions){
    using namespace MoonfallProfessionProgress;
    const auto P=Progress(Track,Actions,Found);
    const auto Need=NextRequirement(Track,Actions,Found);
    if(P.Maxed()){assert(Need==NextRankNeed::Mastered);continue;}
    const auto Plan=PlanRank(Track,Actions,Found,P.Rank+1);
    assert(Plan.Valid);
    assert(Need==(Plan.MissingFolios>0?(Plan.MissingActions>0?NextRankNeed::Both:NextRankNeed::Folio):NextRankNeed::Training));
   }
 assert(MoonfallProfessionProgress::NextRequirement(-1,0,0)==MoonfallProfessionProgress::NextRankNeed::Invalid);
 // The advisor banks the minimum training even if the next folio is missing.
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track)
  for(int Found=0;Found<=10;++Found)
   for(int Actions=0;Actions<=100;++Actions){
    using namespace MoonfallProfessionProgress;
    const auto P=Progress(Track,Actions,Found);
    const int Target=NextTrainingTarget(Track,Actions,Found);
    const int Step=Track==0?3:4;
    const int Expected=P.Rank==10?0:std::max(0,P.Rank*Step-Actions);
    assert(Target==Expected);
    if(Target>0){
     const auto After=Progress(Track,Actions+Target,Found);
     assert(After.Rank==P.Rank+1||After.RecipeRequired);
    }
   }
 assert(MoonfallProfessionProgress::NextTrainingTarget(-1,0,0)==0);
 assert(MoonfallProfessionProgress::NextTrainingTarget(3,-1,0)==0);
 assert(MoonfallProfessionProgress::NextTrainingTarget(3,0,-1)==0);
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track)
  for(int Actions=0;Actions<=40;++Actions)
   for(int Before=0;Before<=10;++Before)
    for(int After=Before;After<=10;++After){
     using namespace MoonfallProfessionProgress;
     const int Gain=DiscoveryRankGain(Track,Actions,Before,After);
     assert(Gain==Progress(Track,Actions,After).Rank-Progress(Track,Actions,Before).Rank);
     assert(Gain>=0&&Gain<=After-Before);
    }
 assert(MoonfallProfessionProgress::DiscoveryRankGain(-1,10,0,1)==0);
 assert(MoonfallProfessionProgress::DiscoveryRankGain(3,10,2,1)==0);
 assert(!MoonfallProfessionProgress::PlanRank(-1,0,0,1).Valid);
 assert(!MoonfallProfessionProgress::PlanRank(0,-1,0,1).Valid);
 assert(!MoonfallProfessionProgress::PlanRank(0,0,-1,1).Valid);
 assert(!MoonfallProfessionProgress::PlanRank(0,0,0,11).Valid);
 // A batch forecast must only cross a mastery when training and folios both permit it.
 for(int Track=3;Track<=5;++Track)
  for(int Found=0;Found<=10;++Found)
   for(int Before=0;Before<=40;++Before)
    for(int BatchActions=0;BatchActions<=5;++BatchActions){
     using namespace MoonfallProfessionProgress;
     const int OldRank=Progress(Track,Before,Found).Rank;
     const int NewRank=Progress(Track,Before+BatchActions,Found).Rank;
     int Crossed=0;
     for(int Milestone:{4,7,10})
      if(OldRank<Milestone&&Found>=Milestone-1&&Before+BatchActions>=(Milestone-1)*4)++Crossed;
     assert(MasteryGain(OldRank,NewRank)==Crossed);
    }
 // Mastery advice targets the next milestone only when its folios are available.
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track)
  for(int Found=0;Found<=10;++Found)
   for(int Actions=0;Actions<=40;++Actions){
    using namespace MoonfallProfessionProgress;
    const auto Plan=PlanNextMastery(Track,Actions,Found);
    const int Target=MasteryTrainingTarget(Track,Actions,Found);
    assert(Target>=0&&Target<=12);
    if(!Plan.Valid){assert(Target==0);continue;}
    if(Plan.MissingFolios==0){
     assert(Target==Plan.MissingActions);
     assert(Progress(Track,Actions+Target,Found).Rank==Plan.TargetRank);
    }else assert(Target==NextTrainingTarget(Track,Actions,Found));
   }
 // Mastery unlocks are earned rank transitions, including banked training.
 for(int Old=1;Old<=10;++Old)for(int New=Old;New<=10;++New){
  int ExpectedGain=0;
  for(int Milestone:{4,7,10})if(Old<Milestone&&Milestone<=New)++ExpectedGain;
  assert(MoonfallProfessionProgress::MasteryGain(Old,New)==ExpectedGain);
 }
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track){
  const int Needed=Track==0?27:36;
  using namespace MoonfallProfessionProgress;
  assert(MasteryGain(Progress(Track,Needed,0).Rank,Progress(Track,Needed,9).Rank)==3);
  assert(MasteryGain(Progress(Track,Needed,2).Rank,Progress(Track,Needed,3).Rank)==1);
  assert(MasteryGain(Progress(Track,Needed,5).Rank,Progress(Track,Needed,6).Rank)==1);
  assert(MasteryGain(Progress(Track,Needed,8).Rank,Progress(Track,Needed,9).Rank)==1);
  assert(MasteryGain(Progress(Track,Needed,9).Rank,Progress(Track,Needed,10).Rank)==0);
 }
 for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track)
  for(int Folios=0;Folios<=10;++Folios)
   for(int Lifetime=0;Lifetime<=40;++Lifetime){
    using namespace MoonfallProfessionProgress;
    const auto Current=Progress(Track,Lifetime,Folios);
    const auto Milestone=PlanNextMastery(Track,Lifetime,Folios);
    if(Current.Maxed()){assert(!Milestone.Valid);continue;}
    const int ExpectedRank=Current.Rank<4?4:Current.Rank<7?7:10;
    assert(Milestone.Valid&&Milestone.TargetRank==ExpectedRank);
    const int Needed=(ExpectedRank-1)*(Track==0?3:4);
    assert(Milestone.MissingActions==std::max(0,Needed-Lifetime));
    assert(Milestone.MissingFolios==std::max(0,ExpectedRank-RecipeRankLimit(Folios)));
   }
 for(int Found=0;Found<=10;++Found)for(int Actions=0;Actions<=100;++Actions){
  using namespace MoonfallProfessionProgress;
  const int R=Progress(3,Actions,Found).Rank;
  const int Expected=R>=10?3:R>=7?2:R>=4?1:0;
  assert(ProvisionHealPercent(R)==30+5*Expected);
  assert(TonicDurationSeconds(Progress(4,Actions,Found).Rank)==120+15*Expected);
 }
 assert(MoonfallProfessionProgress::ProvisionHealPercent(-1)==30&&MoonfallProfessionProgress::TonicDurationSeconds(11)==120);
 for(int Found=0;Found<=10;++Found)for(int Actions=0;Actions<=100;++Actions){
  using namespace MoonfallProfessionProgress;
  const int FishRank=Progress(0,Actions,Found).Rank;
  const int SmithRank=Progress(5,Actions,Found).Rank;
  const int Recovery=FishingSchoolRecovery(FishRank);
  MoonfallFishing::FSchoolStock Stock{};
  for(int I=0;I<MoonfallFishing::SchoolCapacity;++I)assert(Stock.Take(0,100.0,Recovery));
  assert(!Stock.Take(0,100.0+Recovery-0.01,Recovery));
  assert(Stock.Take(0,100.0+Recovery,Recovery)&&Stock.Used[0]==1);
  assert(!Stock.Take(1,100.0,74.0)&&Stock.Used[1]==0);
  int Count=0;
  for(int Roll=0;Roll<100;++Roll)Count+=int(PreserveBait(SmithRank,Roll));
  const int Tier=(SmithRank-1)/3;
  assert(Count==(Tier==3?40:Tier==2?25:Tier==1?15:0));
  assert(TrophyMasteryBonus(FishRank)==(FishRank-1)/3);
 }
 for(int Rank=1;Rank<=10;++Rank)for(int BaseCost=1;BaseCost<=100;++BaseCost){
  const int Cost=G::MasteryCost(BaseCost,Rank);
  const int Discount=Rank>=10?15:Rank>=7?10:Rank>=4?5:0;
  assert(Cost>=1&&Cost<=BaseCost&&Cost==BaseCost-BaseCost*Discount/100);
 }
 for(int Rank=1;Rank<=10;++Rank)for(int Quantity=1;Quantity<=MaxForgeBatch;++Quantity){
  Inventory Stock{};for(int I=1;I<RuneCount;++I)Stock.Counts[I]=100;
  ForgeProgress P{};P.Crafts=45;P.RecipeRankLimit=Rank;
  const int Id=G::Recommend(Rune::Might,Quantity,Stock,P,9999);
  assert(Id>=0);
  const auto F=G::Decode(Id);
  const int Cost=G::MasteryCost(F.Salvage,Rank)*Quantity;
  int Funds=Cost-1;
  assert(!G::Craft(Id,Quantity,Stock,P,Funds)&&Funds==Cost-1&&P.Crafts==45);
  Funds=Cost;
  assert(G::Inspect(Id,Quantity,Stock,P,Funds).SalvageCost==Cost);
  assert(G::Craft(Id,Quantity,Stock,P,Funds)&&Funds==0);
 }
 for(int Id=-1;Id<=MoonfallOceanGathering::NodeCount;++Id){
  using namespace MoonfallOceanGathering;
  assert(ResourceProvince(Id)==(Id>=BaseNodeCount&&Id<NodeCount?(Id-BaseNodeCount)/4:-1));
 }
 for(int General=0;General<=40;++General)for(int Specialty=0;Specialty<=40;++Specialty)
  for(int Mastered=0;Mastered<2;++Mastered)for(int Kit=0;Kit<2;++Kit){
   using namespace MoonfallOceanGathering;
   const float Expected=90.f-10.f*(ToolTier(General)-1)-5.f*(ToolTier(Specialty)-1)
     -(Mastered?(ToolTier(General)==4?20.f:ToolTier(General)==3?12.f:ToolTier(General)==2?5.f:0.f):0.f)-(Kit?15.f:0.f);
   const float Recovery=SpecializedRecovery(General,Specialty,Kit!=0,Mastered!=0);
   assert(Recovery==(Expected<30.f?30.f:Expected));
   FCollection Stock{};
   assert(Stock.Collect(12,0,0.0,General,Kit!=0,Specialty,Mastered!=0));
   assert(Stock.Material(0)==1&&!Stock.Collect(12,0,Recovery-0.01,General,Kit!=0,Specialty,Mastered!=0));
   assert(Stock.Collect(12,0,Recovery,General,Kit!=0,Specialty,Mastered!=0)&&Stock.Material(0)==2);
   assert(BenefitsFromKit(General,Specialty,Mastered!=0)==
     (SpecializedRecovery(General,Specialty,true,Mastered!=0)<SpecializedRecovery(General,Specialty,false,Mastered!=0)));
  }
 {
  using namespace MoonfallOceanCrafting;
  // Exact count, reversible stable IDs, and material-vector uniqueness per family.
  static bool Seen[ExpandedRadix*ExpandedRadix*ExpandedRadix*ExpandedRadix];
  for(int F=0;F<FamilyCount;++F){
   for(bool& Used:Seen)Used=false;
   for(int V=0;V<FormulasPerProfession;++V){
    const int Id=FormulaId(F,V);
    assert(Generated(Id)&&FormulaFamily(Id)==F&&FormulaVariant(Id)==V);
    assert(BrowseFamily(BrowseFamily(Id,4000),-4000)==Id);
    int Key=0,Place=1;
    for(int I=0;I<4;++I){
     const int Digit=MaterialCost(Id,I)-int(I==MandatoryMaterial(F));
     assert(Digit>=0&&Digit<ExpandedRadix);
     Key+=Digit*Place;Place*=ExpandedRadix;
    }
    assert(!Seen[Key]);Seen[Key]=true;
   }
   MoonfallOceanGathering::FCollection Stock{};
   for(int& N:Stock.Harvested)N=100;
   Stock.Fish[0]=10;
   FWorkshop W{};MoonfallAquaticRewards::FSessionGear Gear{};
   const int Id=FormulaId(F,FormulasPerProfession-1);
   const auto Q=Quote(W,Id,10,3,Stock,Gear);
   assert(Q.Ready()&&W.Craft(Id,Stock,Gear));
   for(int I=0;I<4;++I)assert(W.Spent[I]==MaterialCost(Id,I));
  }
 }
 {
  int Count=0;
  for(int Key=0;Key<G::TreasureSlots;++Key){
   const int Id=G::TreasureFormula(Key);
   if(Id<0)continue;
   ++Count;assert(G::TreasureKey(Id)==Key);
   assert(G::BrowseTreasure(G::BrowseTreasure(Id,1),-1)==Id);
  }
  assert(Count==360);
  using namespace MoonfallOceanCrafting;
  MoonfallOceanGathering::FCollection Stock{};
  for(int& N:Stock.Harvested)N=100;
  Stock.Fish[0]=10;FWorkshop W{};MoonfallAquaticRewards::FSessionGear Gear{};
  for(int F=0;F<FamilyCount;++F)for(int Source=0;Source<TreasureSources;++Source){
   const int Id=TreasureFormula(F,Source);
   assert(TreasureSource(Id)==Source&&FormulaFamily(Id)==F);
   for(unsigned Mask=0;Mask<1024;++Mask){
    const auto Q=Quote(W,Id,10,3,Stock,Gear,Mask);
    assert(Q.DiscoveryLocked==!(Mask&(1u<<Source)));
    assert(Q.Ready()==!Q.DiscoveryLocked);
   }
  }
 }
 for(int Key=0;Key<G::TreasureSlots;++Key){
  const int Only=G::TreasureFormula(Key);
  if(Only<0)continue;
  const auto Known=[Only](int Id){return Id==Only;};
  assert(G::CountRecovered(Known)==1);
  assert(G::BrowseRecovered(-1,1,Known)==Only);
  assert(G::BrowseRecovered(Only,-1,Known)==Only);
 }
 assert(G::BrowseRecovered(-1,1,[](int){return false;})==-1);
 assert(G::CountRecovered([](int){return true;})==360);
 {
  namespace O=MoonfallOceanCrafting;
  for(int F=0;F<O::FamilyCount;++F)for(unsigned Mask=0;Mask<1024;++Mask)
   for(int Start=-1;Start<O::TreasureSources;++Start)for(int Direction:{-1,1}){
    const int Id=Start<0?O::FormulaId(F,0):O::TreasureFormula(F,Start);
    const int Selected=O::BrowseRecoveredTreasure(Id,Mask,Direction);
    int Expected=-1;
    int Source=Start<0?(Direction>0?9:0):Start;
    for(int I=0;I<10;++I){
     Source=(Source+10+Direction)%10;
     if(Mask&(1u<<Source)){Expected=O::TreasureFormula(F,Source);break;}
    }
    assert(Selected==Expected);
    if(Selected>=0)assert(O::FormulaFamily(Selected)==F&&O::FormulaKnown(Selected,Mask));
    const int Missing=O::BrowseUnrecoveredTreasure(Id,Mask,Direction);
    assert(Missing==O::BrowseRecoveredTreasure(Id,(~Mask)&1023u,Direction));
    if(Missing>=0)assert(O::FormulaFamily(Missing)==F&&!O::FormulaKnown(Missing,Mask));
   }
  assert(!O::FormulaKnown(-1,1023u)&&!O::FormulaKnown(O::TotalRecipeCount,1023u));
  assert(O::BrowseRecoveredTreasure(-1,1023u)==-1);
 }
 for(int Key=0;Key<G::TreasureSlots;++Key){
  const int Only=G::TreasureFormula(Key);
  if(Only<0)continue;
  const auto Known=[Only](int Id){return Id!=Only;};
  assert(G::BrowseUnrecovered(-1,1,Known)==Only);
  assert(G::BrowseUnrecovered(Only,-1,Known)==Only);
 }
 assert(G::BrowseUnrecovered(-1,1,[](int){return true;})==-1);
 for(int Id=0;Id<G::Count;++Id)assert(G::LearnedRank(Id)==G::Decode(Id).RequiredRank);
 for(int Rank=1;Rank<=10;++Rank){
  const auto Known=[Rank](int Id){return G::LearnedRank(Id)>0&&G::LearnedRank(Id)<=Rank&&G::TreasureKey(Id)<0;};
  const int First=G::NavigateLearned(-1,1,0,Known);
  assert(First>=0&&Known(First));
  for(int Mode=0;Mode<G::StepCount;++Mode){
   const int Next=G::NavigateLearned(First,1,Mode,Known);
   assert(Next>=0&&Known(Next));
  }
 }
 {
  namespace O=MoonfallOceanCrafting;
  for(int F=0;F<O::FamilyCount;++F)for(int Rank=1;Rank<=10;++Rank){
   const auto Known=[Rank](int Id){return O::FormulaRank(Id)<=Rank&&O::FormulaKnown(Id,0u);};
   const int First=O::FormulaId(F,0);
   const int Next=O::BrowseLearned(First,4000,Known);
   assert(Next>=0&&Known(Next)&&O::FormulaFamily(Next)==F);
  }
 }
 {
  namespace S=MoonfallSpellBook;
  for(unsigned Mask=0;Mask<64;++Mask){
   int N=0;for(int Id=1;Id<=6;++Id)if(Mask&(1u<<(Id-1)))assert(S::LearnedSageAt(N++,Mask)==Id);
   assert(S::LearnedSageAt(N,Mask)==0&&S::LearnedSageCount(Mask)==N);
   for(int Entry=-1;Entry<=12;++Entry){
    const int Normal=S::NormalizeLearnedEntry(Entry,Mask);
    assert(S::IsValid(Normal)||S::LearnedSage(S::SageTechniqueId(Normal),Mask));
    for(int Direction:{-1,1}){
     const int Next=S::StepLearnedEntry(Entry,Direction,Mask);
     assert(S::IsValid(Next)||S::LearnedSage(S::SageTechniqueId(Next),Mask));
    }
   }
  }
 }
 {
  namespace O=MoonfallOceanCrafting;
  for(int F=0;F<O::FamilyCount;++F){
   std::vector<unsigned char> Ranks(O::FormulasPerProfession);
   for(int V=0;V<O::FormulasPerProfession;++V)Ranks[V]=static_cast<unsigned char>(O::FormulaRank(O::FormulaId(F,V)));
   for(int Rank=1;Rank<=10;++Rank)for(unsigned Mask:{0u,341u,1023u}){
    std::vector<int> Known;
    for(int V=0;V<O::FormulasPerProfession;++V)
     if(Ranks[V]<=Rank&&(V<O::FormulasPerProfession-O::TreasureSources||
         (Mask&(1u<<(V-(O::FormulasPerProfession-O::TreasureSources))))))Known.push_back(V);
    assert(!Known.empty());
    for(int V:{0,4000,166666,400000,666655,666665})for(int Delta:{-4000,-1,1,4000}){
     const int Id=O::FormulaId(F,V);
     const int Start=(V+O::FormulasPerProfession+Delta)%O::FormulasPerProfession;
     auto It=Delta>0?std::lower_bound(Known.begin(),Known.end(),Start):std::upper_bound(Known.begin(),Known.end(),Start);
     if(Delta>0&&It==Known.end())It=Known.begin();
     if(Delta<0){if(It==Known.begin())It=Known.end();--It;}
     assert(O::BrowseLearnedRank(Id,Delta,Rank,Mask)==O::FormulaId(F,*It));
    }
   }
  }
  // Every profession supports cyclic jumps across learned recipe ranks.
  for(int Family=0;Family<O::FamilyCount;++Family)
   for(int Limit=1;Limit<=10;++Limit)
    for(unsigned Mask:{0u,1u,1023u}){
     int Id=O::FormulaId(Family,0);
     if(Limit==1){assert(O::BrowseNextLearnedTier(Id,Limit,Mask)==-1);continue;}
     for(int Step=0;Step<Limit;++Step){
      const int Current=O::FormulaRank(Id);
      const int Next=O::BrowseNextLearnedTier(Id,Limit,Mask);
      assert(O::Generated(Next)&&O::FormulaFamily(Next)==Family);
      assert(O::FormulaKnown(Next,Mask)&&O::FormulaRank(Next)==Current%Limit+1);
      Id=Next;
     }
    }
  assert(O::BrowseNextLearnedTier(-1,10,1023u)==-1);
  assert(O::BrowseNextLearnedTier(O::FormulaId(0,0),11,1023u)==-1);
  assert(O::BrowseLearnedRank(-1,1,1,0u)==-1);
  assert(O::BrowseLearnedRank(O::FormulaId(0,0),1,0,0u)==-1);
 }
 for(int Rank=1;Rank<=10;++Rank){
  const auto Known=[Rank](int Id){return G::LearnedRank(Id)<=Rank&&G::TreasureKey(Id)<0;};
  for(int Id:{-1,0,53,54,12345,330000,666245,666665})
   for(int Direction:{-1,1})for(int Mode=0;Mode<G::StepCount;++Mode){
    assert(G::NavigateLearnedRank(Id,Direction,Mode,Rank,Known)==G::NavigateLearned(Id,Direction,Mode,Known));
   }
 }
 assert(G::NavigateLearnedRank(0,1,0,0,[](int){return true;})==-1);
 {
  namespace O=MoonfallOceanCrafting;
  for(unsigned Mask=0;Mask<1024;++Mask){
   const int Rank=MoonfallProfessionProgress::RecipeRankLimit(MoonfallProfessionProgress::CountBits(Mask));
   int Count=0;
   for(int F=0;F<O::FamilyCount;++F)for(int Source=0;Source<O::TreasureSources;++Source){
    const int Id=O::TreasureFormula(F,Source);
    if(O::FormulaKnown(Id,Mask)&&O::FormulaRank(Id)<=Rank)++Count;
   }
   assert(O::LearnedTreasureCount(Rank,Mask)==Count);
   for(int Source=0;Source<10;++Source){
    const unsigned Next=Mask|(1u<<Source);
    const int NextRank=MoonfallProfessionProgress::RecipeRankLimit(MoonfallProfessionProgress::CountBits(Next));
    const int Delta=O::LearnedTreasureCount(NextRank,Next)-Count;
    assert(Delta>=0&&Delta<=70-Count);
    int Recent=0;
    for(int F=0;F<O::FamilyCount;++F){
     const unsigned Newly=O::NewlyLearnedTreasureMask(F,Rank,Mask,NextRank,Next);
     assert((Newly&~O::LearnedTreasureMask(F,NextRank,Next))==0u);
     assert((Newly&O::LearnedTreasureMask(F,Rank,Mask))==0u);
     Recent+=MoonfallProfessionProgress::CountBits(Newly);
     const int Id=O::BrowseRecoveredTreasure(O::FormulaId(F,0),Newly);
     assert((Id<0)==(Newly==0u));
     if(Id>=0)assert((Newly&(1u<<O::TreasureSource(Id)))!=0u);
    }
    assert(Recent==Delta);
    if(Next==Mask)assert(Delta==0&&NextRank==Rank);
   }
  }
 }
 // Compare the bounded advisor with an exhaustive independent catalog oracle.
 // All seven families, every rank, restricted supplies and owned-stock bias.
 {
  namespace O=MoonfallOceanCrafting;
  const int Supplies[3][4]={{18,19,20,17},{29,29,29,29},{35,41,44,39}};
  const int Owned[4]={1,0,17,16};
  for(int F=0;F<O::FamilyCount;++F)for(int Scenario=0;Scenario<3;++Scenario){
   const auto& Stock=Supplies[Scenario];
   const int* Inventory=Scenario==1?nullptr:Owned;
   const int Quantity=Scenario==2?3:1;
   int Best[11],BestCost[11],BestMissing[11];
   for(int Rank=0;Rank<=10;++Rank){Best[Rank]=-1;BestCost[Rank]=1000;BestMissing[Rank]=1000;}
   for(int V=0;V<O::FormulasPerProfession-O::TreasureSources;++V){
    const int Id=O::FormulaId(F,V);
    int Cost=0,Missing=0;bool Fits=true;
    for(int I=0;I<4;++I){
     const int Need=O::MaterialCost(Id,I)*Quantity;
     if(Need>Stock[I]){Fits=false;break;}
     Cost+=Need;
     if(Inventory&&Need>Inventory[I])Missing+=Need-Inventory[I];
    }
    if(!Fits)continue;
    const int Rank=O::FormulaRank(Id);
    if(Missing<BestMissing[Rank]||(Missing==BestMissing[Rank]&&
       (Cost<BestCost[Rank]||(Cost==BestCost[Rank]&&(Best[Rank]<0||Id<Best[Rank]))))){
     Best[Rank]=Id;BestCost[Rank]=Cost;BestMissing[Rank]=Missing;
    }
   }
   for(int Rank=1;Rank<=10;++Rank){
    const int Actual=O::AffordableRankFormula(F,Rank,Stock,Inventory,Quantity);
    assert(Actual==Best[Rank]);
    if(Actual>=0)assert(O::TreasureSource(Actual)<0&&O::FormulaRank(Actual)==Rank);
   }
  }
  const int Empty[4]={0,0,0,0},Invalid[4]={-1,0,0,0};
  assert(O::AffordableRankFormula(0,1,Empty)==-1);
  assert(O::AffordableRankFormula(0,1,Invalid)==-1);
  assert(O::AffordableRankFormula(0,1,Empty,Owned)==-1);
  assert(O::AffordableRankFormula(0,1,Empty,nullptr,0)==-1);
  assert(O::AffordableRankFormula(0,1,Empty,nullptr,6)==-1);
 }
 // Workshop training projections agree with earned ranks and next folio
 // requirements for every profession, discovery state and valid batch size.
 {
  using namespace MoonfallProfessionProgress;
  for(int Track=0;Track<TrackCount;++Track)
   for(int Found=0;Found<=10;++Found)
    for(int Before=0;Before<=100;++Before)
     for(int Actions=0;Actions<=5;++Actions){
      const auto P=ProjectTraining(Track,Before,Actions,Found);
      const int Step=Track==0?3:4,Limit=std::min(10,Found+1);
      const int Old=std::min(Limit,1+Before/Step),New=std::min(Limit,1+(Before+Actions)/Step);
      assert(P.Valid&&P.RankBefore==Old&&P.RankAfter==New&&P.Actions==Actions);
      assert(P.Masteries==(New-1)/3-(Old-1)/3);
      const bool Banked=New<10&&New==Limit&&Before+Actions>=New*Step;
      const bool OldBanked=Old<10&&Old==Limit&&Before>=Old*Step;
      assert(P.NewlyBanked==(Banked&&!OldBanked));
      if(New==10){assert(P.NextRank==0&&P.NextMastery==0);continue;}
      assert(P.NextRank==New+1&&P.RemainingActions==std::max(0,New*Step-Before-Actions));
      assert(P.MissingFolios==std::max(0,New+1-Limit));
      const int Milestone=New<4?4:New<7?7:10;
      assert(P.NextMastery==Milestone&&P.MasteryActions==std::max(0,(Milestone-1)*Step-Before-Actions));
      assert(P.MasteryFolios==std::max(0,Milestone-Limit));
     }
  assert(!ProjectTraining(-1,0,1,0).Valid);
  assert(!ProjectTraining(0,0,-1,0).Valid);
  assert(!ProjectTraining(0,0,1,-1).Valid);
 }
 // Forecast the same cross-profession gains that actual folio recovery reports.
 {
  using namespace MoonfallProfessionProgress;
  for(int Offset=0;Offset<=100;++Offset)for(int Before=0;Before<=10;++Before)
   for(int After=Before;After<=10;++After){
    int Actions[TrackCount]{};
    for(int Track=0;Track<TrackCount;++Track)Actions[Track]=(Offset+Track*7)%101;
    const auto P=ProjectFolios(Actions,Before,After);
    int Gains=0,Advanced=0,Masteries=0;
    for(int Track=0;Track<TrackCount;++Track){
     const int Step=Track==0?3:4;
     const int Old=std::min({10,Before+1,1+Actions[Track]/Step});
     const int New=std::min({10,After+1,1+Actions[Track]/Step});
     Gains+=New-Old;Advanced+=int(New>Old);Masteries+=(New-1)/3-(Old-1)/3;
    }
    assert(P.Valid&&P.RankGains==Gains&&P.AdvancedTracks==Advanced&&P.Masteries==Masteries);
    assert(P.RecipeRankBefore==std::min(10,Before+1)&&P.RecipeRankAfter==std::min(10,After+1));
   }
  const int Bad[TrackCount]={-1};
  assert(!ProjectFolios(Bad,0,1).Valid);
  const int Full[TrackCount]={27,36,36,36,36,36,36};
  assert(ProjectFolios(Full,2,3).Masteries==7);
  assert(ProjectFolios(Full,9,10).RankGains==0);
 }
 // Count every ordinary formula independently and check all learned ranks.
 {
  namespace O=MoonfallOceanCrafting;
  for(int Family=0;Family<O::FamilyCount;++Family){
   int Histogram[11]{};
   for(int Variant=0;Variant<O::FormulasPerProfession-O::TreasureSources;++Variant)
    ++Histogram[O::FormulaRank(O::FormulaId(Family,Variant))];
   int Count=0;
   for(int Rank=1;Rank<=10;++Rank){
    Count+=Histogram[Rank];
    assert(O::LearnedFamilyCount(Family,Rank,0u)==Count);
    for(unsigned Mask=0;Mask<1024;++Mask){
     int Learned=Count;
     for(int Source=0;Source<O::TreasureSources;++Source)
      if((Mask&(1u<<Source))&&O::FormulaRank(O::TreasureFormula(Family,Source))<=Rank)++Learned;
     assert(O::LearnedFamilyCount(Family,Rank,Mask)==Learned);
     assert(O::LearnedFamilyCount(Family,Rank,Mask)==O::LearnedFamilyPrefix(Family,Rank,Mask,O::FormulasPerProfession));
     int InTier=Histogram[Rank];
     for(int Source=0;Source<O::TreasureSources;++Source)
      if((Mask&(1u<<Source))&&O::FormulaRank(O::TreasureFormula(Family,Source))==Rank)++InTier;
     assert(O::LearnedTierCount(Family,Rank,Mask)==InTier);
    }
   }
  }
  assert(O::LearnedFamilyCount(-1,1,0u)==0);
  assert(O::LearnedFamilyCount(0,11,1023u)==0);
  int TotalGain=0;
  for(int Rank=2;Rank<=10;++Rank){
   int Expected=0;
   for(int F=0;F<O::FamilyCount;++F)Expected+=O::LearnedTierCount(F,Rank,0u);
   assert(O::OrdinaryCatalogGain(Rank-1,Rank)==Expected);
   TotalGain+=Expected;
  }
  assert(TotalGain==O::OrdinaryCatalogGain(1,10));
  assert(O::OrdinaryCatalogGain(10,1)==0);
 }
 // Stable ordinal positions among learned entries, not raw catalog IDs.
 {
  namespace O=MoonfallOceanCrafting;
  for(int Family=0;Family<O::FamilyCount;++Family){
   int Hist[11]{};
   constexpr unsigned Mask=0x155u;
   for(int V=0;V<O::FormulasPerProfession;++V){
    const int Id=O::FormulaId(Family,V),Tier=O::FormulaRank(Id);
    const bool Known=O::FormulaKnown(Id,Mask);
    if(Known)++Hist[Tier];
    if(V%4093!=0&&V<O::FormulasPerProfession-O::TreasureSources)continue;
    int Expected=0;
    for(int Rank=1;Rank<=10;++Rank){
     Expected+=Hist[Rank];
     assert(O::LearnedFamilyPrefix(Family,Rank,Mask,V+1)==Expected);
     assert(O::LearnedFormulaPosition(Id,Rank,Mask)==(Known&&Tier<=Rank?Expected:0));
     if(Known&&Tier<=Rank){
      assert(O::LearnedFormulaAt(Family,Rank,Mask,Expected)==Id);
      if(Tier==Rank){
       const int TierPosition=Hist[Tier];
       assert(O::LearnedTierPosition(Id,Tier,Mask)==TierPosition);
       assert(O::LearnedTierAt(Family,Tier,Mask,TierPosition)==Id);
      }
      if(Rank>=2){
       const int NextTier=Tier%Rank+1;
       const int Jump=O::BrowseTierPosition(Id,Rank,Mask);
       assert(O::FormulaFamily(Jump)==Family&&O::FormulaRank(Jump)==NextTier&&O::FormulaKnown(Jump,Mask));
       assert(O::LearnedTierPosition(Jump,NextTier,Mask)==std::min(Hist[Tier],O::LearnedTierCount(Family,NextTier,Mask)));
      }
      const int Next=O::BrowseLearnedProfession(Id,Rank,Mask);
      assert(O::FormulaFamily(Next)==(Family+1)%O::FamilyCount);
      assert(O::LearnedFormulaPosition(Next,Rank,Mask)>0);
      const int Same=O::FormulaId((Family+1)%O::FamilyCount,V);
      if(O::LearnedFormulaPosition(Same,Rank,Mask)>0)assert(Next==Same);
      else assert(O::LearnedFormulaPosition(Next,Rank,Mask)==std::min(Expected,O::LearnedFamilyCount((Family+1)%O::FamilyCount,Rank,Mask)));
     }
    }
   }
  }
  assert(O::LearnedFamilyPrefix(0,1,0u,0)==0);
  assert(O::LearnedFamilyPrefix(0,1,0u,-1)==0);
  assert(O::LearnedFormulaPosition(-1,10,1023u)==0);
  assert(O::LearnedFormulaAt(0,1,0u,0)==-1);
  assert(O::LearnedFormulaAt(0,1,0u,211)==-1);
  assert(O::BrowseLearnedProfession(-1,1,0u)==-1);
  assert(O::BrowseTierPosition(-1,10,1023u)==-1);
  assert(O::BrowseTierPosition(O::TreasureFormula(0,0),10,0u)==-1);
 }
 // A supply forecast must not recommend an unrecordable craft.
 {
  namespace O=MoonfallOceanCrafting;
  MoonfallOceanGathering::FCollection Stock{};
  MoonfallAquaticRewards::FSessionGear Gear{};
  O::FWorkshop W{};
  const int Cook=O::FormulaId(0,0),Alchemy=O::FormulaId(1,0),Smith=O::FormulaId(2,0);
  assert(W.CanRecordCrafts(Cook,5)&&W.CanRecordCrafts(Alchemy,5)&&W.CanRecordCrafts(Smith,4));
  W.CookingCrafts=O::MaxCraftCount;
  W.AlchemyCrafts=-1;
  W.SmithingCrafts=O::MaxCraftCount-1;
  assert(!W.CanRecordCrafts(Cook,1)&&!W.CanRecordCrafts(Alchemy,1));
  assert(W.CanRecordCrafts(Smith,1)&&!W.CanRecordCrafts(Smith,2));
  assert(O::Quote(W,Cook,1,1,Stock,Gear).TrainingUnavailable);
  assert(O::RecommendGatherableFormula(0,1,1,W,Stock,Gear,0,511u,0u)==-1);
  assert(O::RecommendRenewingFormula(0,1,1,W,Stock,Gear,0,511u,0u).Recipe==-1);
  W.CookingCrafts=0;W.Provisions=1;
  assert(!W.CanRecordCrafts(Cook,1));
  W.Provisions=0;
  assert(W.CanRecordCrafts(Cook,1));
  assert(!W.CanRecordCrafts(Cook,0)&&!W.CanRecordCrafts(-1,1));
 }
 return 0;
}
