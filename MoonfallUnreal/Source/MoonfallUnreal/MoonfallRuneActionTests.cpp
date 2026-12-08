#include "MoonfallRuneSockets.h"
#include "MoonfallGeneratedRecipes.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallRuneActionTest,"Moonfall.Inventory.RuneActionFeedback",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallRuneActionTest::RunTest(const FString& Parameters){
 using namespace MoonfallRuneSockets;
 namespace Generated=MoonfallGeneratedRecipes;
 for(int Id=0;Id<Generated::Count;++Id)for(int Mode=0;Mode<Generated::StepCount;++Mode){
  const int Next=Generated::Navigate(Id,1,Mode);
  if(Next<0||Next>=Generated::Count||Generated::Navigate(Next,-1,Mode)!=Id||(Mode>0&&Next%Generated::OutputCount!=Id%Generated::OutputCount)){
   AddError(TEXT("Generated formula navigation mismatch"));return false;
  }
 }
 for(int Output=1;Output<RuneCount;++Output){
  bool Seen[Generated::Variants]{};
  for(int Id=Output-1;Id<Generated::Count;Id+=Generated::OutputCount){
   const auto F=Generated::Decode(Id);const auto Base=ForgeRecipe(F.Output);
   int Indices[3]{};const int Excluded=int(BaseRune(F.Output));
   for(int I=0;I<3;++I){
    const int Catalyst=int(F.Catalyst[I]);
    if(Catalyst<1||Catalyst>RuneFamilies||Catalyst==Excluded||F.Copies[I]<1||F.Copies[I]>3){AddError(TEXT("Invalid formula catalyst"));return false;}
    Indices[I]=Catalyst-1-int(Catalyst>Excluded);
   }
   int Triple=0;
   for(int A=0;A<Indices[0];++A)Triple+=Generated::Choose2(16-A);
   for(int B=Indices[0]+1;B<Indices[1];++B)Triple+=16-B;
   Triple+=Indices[2]-Indices[1]-1;
   const int Pattern=F.Copies[0]-1+3*(F.Copies[1]-1)+9*(F.Copies[2]-1);
   const int Key=Triple+Generated::TripleCount*Pattern;
   if(!F.Valid()||int(F.Output)!=Output||Indices[0]>=Indices[1]||Indices[1]>=Indices[2]||Key<0||Key>=Generated::Variants||Seen[Key]||F.Salvage<=0||F.Salvage>=Base.Salvage||F.RequiredRank<Base.RequiredRank||F.RequiredRank>10){AddError(TEXT("Generated formula collision or invalid cost"));return false;}
   Seen[Key]=true;
  }
 }
 for(int Id:{0,53,54,12345,Generated::Count-1}){
  const auto F=Generated::Decode(Id);Inventory Stock{};
  for(int I=1;I<RuneCount;++I)Stock.Counts[I]=15;
  ForgeProgress Progress{};Progress.Crafts=45;int Funds=9999;
  const auto Q=Generated::Inspect(Id,1,Stock,Progress,Funds);
  if(!Q.Ready()||!Generated::Craft(Id,1,Stock,Progress,Funds)||Stock.Counts[int(F.Output)]!=16||Funds!=9999-Q.SalvageCost||Progress.Crafts!=46){AddError(TEXT("Generated formula transaction mismatch"));return false;}
  for(int I=0;I<3;++I)if(Stock.Counts[int(F.Catalyst[I])]!=15-F.Copies[I]){AddError(TEXT("Generated formula catalyst mismatch"));return false;}
  Progress.RecipeRankLimit=1;const auto Before=Stock;const int OldFunds=Funds;
  if(F.RequiredRank>1&&(Generated::Craft(Id,1,Stock,Progress,Funds)||Funds!=OldFunds)){AddError(TEXT("Generated recipe rank bypass"));return false;}
  for(int I=0;I<RuneCount;++I)if(F.RequiredRank>1&&Stock.Counts[I]!=Before.Counts[I]){AddError(TEXT("Rejected formula mutated inventory"));return false;}
 }
 // The maximum supported bag/vault ledger must resolve sparse equipped IDs
 // without depending on their display order or accepting duplicate IDs.
 Ledger Large{};
 for(int I=0;I<Ledger::Capacity;++I){
  if(!Large.Add(5,Target::Weapon,true)){AddError(TEXT("Large ledger setup failed"));return false;}
 }
 for(int I=0;I<Ledger::Capacity;I+=3){
  if(!Large.RemoveItem(uint64_t(I)+1)){AddError(TEXT("Sparse ledger setup failed"));return false;}
 }
 for(uint64_t Id=0;Id<=uint64_t(Ledger::Capacity)+1;++Id){
  const auto Index=Large.FindSortedIndex(Id);
  const auto* Linear=Large.Find(Id);
  if((Index==Large.Items.size())!=(Linear==nullptr)||
     (Linear&&(Index>=Large.Items.size()||&Large.Items[Index]!=Linear))){
   AddError(TEXT("Sorted instance lookup differs from linear lookup"));return false;
  }
 }
 Large.Bag.Grant(Rune::Might);Large.Bag.Grant(Rune::Precision);
 Large.Bag.Grant(Rune::Might);Large.Bag.Grant(Rune::FlamePerk);
 if(!Large.InsertRune(2,0,Rune::Might)||!Large.InsertRune(2,1,Rune::Precision)
    ||!Large.InsertRune(2,2,Rune::FlamePerk)||!Large.InsertRune(1500,0,Rune::Might)){
  AddError(TEXT("Large ledger socket transaction failed"));return false;
 }
 ColorCounts Colors{};RuneBonuses Bonuses{};
 const std::vector<uint64_t> Equipped{1500,2};
 TestTrue(TEXT("Sparse reverse-order equipped colors"),EquippedColors(Large,Equipped,Colors));
 TestEqual(TEXT("Red count"),Colors.Red,2);
 TestEqual(TEXT("Yellow count"),Colors.Yellow,1);
 TestTrue(TEXT("Sparse equipment bonus evaluation"),EvaluateEquippedRunes(Large,Equipped,Bonuses));
 TestEqual(TEXT("Strength"),Bonuses.Strength,8);
 TestEqual(TEXT("Active flame meta"),Bonuses.FlameBps,200);
 TestEqual(TEXT("One matching item"),Bonuses.MatchedItems,1);
 for(const auto& Invalid:std::vector<std::vector<uint64_t>>{{2,2},{2,1},{2,0},{1501}}){
  TestFalse(TEXT("Invalid equipped IDs reject colors"),EquippedColors(Large,Invalid,Colors));
  TestFalse(TEXT("Invalid equipped IDs reject bonuses"),EvaluateEquippedRunes(Large,Invalid,Bonuses));
  TestEqual(TEXT("Rejected colors preserve output"),Colors.Red,2);
  TestEqual(TEXT("Rejected stats preserve output"),Bonuses.Strength,8);
 }
 const std::vector<uint64_t> TooMany(25,2);
 TestFalse(TEXT("Oversized equipment rejects evaluation"),EvaluateEquippedRunes(Large,TooMany,Bonuses));
 TestTrue(TEXT("Empty equipment is valid"),EvaluateEquippedRunes(Large,{},Bonuses));
 TestEqual(TEXT("Empty equipment clears stats"),Bonuses.Strength,0);
 Inventory Bag{};ForgeProgress P{};
 TestTrue(TEXT("Rank locked"),ForgeStatus(Bag,P,999,Rune::FlamePerk)==ActionStatus::Rank);
 TestTrue(TEXT("Insufficient salvage"),ForgeStatus(Bag,P,0,Rune::Might)==ActionStatus::Salvage);
 TestTrue(TEXT("Ready to forge"),ForgeStatus(Bag,P,20,Rune::Might)==ActionStatus::Ready);
 P.Crafts=45;
 TestTrue(TEXT("Missing ingredients"),ForgeStatus(Bag,P,999,Rune::GreaterMight)==ActionStatus::Ingredients);
 Bag.Counts[int(Rune::Might)]=MaxOwned;
 TestTrue(TEXT("Full output storage"),ForgeStatus(Bag,P,999,Rune::Might)==ActionStatus::Full);
 Loadout Item{};Item.Instance=1;
 TestTrue(TEXT("Empty removal"),SocketStatus(Bag,Item,5,Target::Weapon,true,0,Rune::Empty)==ActionStatus::EmptySocket);
 TestTrue(TEXT("Wrong gear target"),SocketStatus(Bag,Item,5,Target::Weapon,true,0,Rune::Vitality)==ActionStatus::Incompatible);
 TestTrue(TEXT("Owned rune can be socketed"),SocketStatus(Bag,Item,5,Target::Weapon,true,0,Rune::Might)==ActionStatus::Ready);
 for(int R=0;R<RuneCount;++R)for(int I=0;I<3;++I)for(int Q=0;Q<=5;++Q){
  const auto RuneId=static_cast<Rune>(R);
  auto Copy=Bag;auto Trial=Item;
  const bool Actual=RuneId==Rune::Empty?Unsocket(Copy,Trial,Q,Target::Weapon,true,I):
     Socket(Copy,Trial,Q,Target::Weapon,true,I,RuneId);
  TestTrue(TEXT("Read-only status matches transaction"),Actual==(SocketStatus(Bag,Item,Q,Target::Weapon,true,I,RuneId)==ActionStatus::Ready));
 }
 Inventory BatchBag{};ForgeProgress BatchProgress{};
 int Funds=100;
 TestEqual(TEXT("Five affordable runes"),AvailableForgeBatch(BatchBag,BatchProgress,Funds,Rune::Might),5);
 TestTrue(TEXT("Atomic batch succeeds"),ForgeBatch(BatchBag,BatchProgress,Funds,Rune::Might,5));
 TestEqual(TEXT("Five output"),BatchBag.Counts[int(Rune::Might)],5);
 TestEqual(TEXT("Exact salvage cost"),Funds,0);
 TestEqual(TEXT("Five profession actions"),BatchProgress.Crafts,5);
 Funds=19;
 TestFalse(TEXT("Insufficient funds rejects entire batch"),ForgeBatch(BatchBag,BatchProgress,Funds,Rune::Might,2));
 TestEqual(TEXT("Failed batch preserves count"),BatchBag.Counts[int(Rune::Might)],5);
 BatchProgress.Crafts=45;Funds=300;BatchBag.Counts[int(Rune::Might)]=8;
 TestEqual(TEXT("Ingredients cap batch"),AvailableForgeBatch(BatchBag,BatchProgress,Funds,Rune::GreaterMight),2);
 TestTrue(TEXT("Higher quality batch"),ForgeBatch(BatchBag,BatchProgress,Funds,Rune::GreaterMight,2));
 TestEqual(TEXT("Exact ingredient consumption"),BatchBag.Counts[int(Rune::Might)],2);
 BatchBag.Counts[int(Rune::Might)]=998;
 TestEqual(TEXT("Storage caps batch"),AvailableForgeBatch(BatchBag,BatchProgress,Funds,Rune::Might),1);
 // Exact batch quote agrees with the atomic transaction gate.
 Inventory QuoteBag{};ForgeProgress QuoteProgress{};QuoteProgress.Crafts=45;
 for(int Count=0;Count<=6;++Count)for(int Salvage=0;Salvage<=150;Salvage+=5)
  for(int Ingredients=0;Ingredients<=15;++Ingredients)for(int Space=0;Space<=6;++Space){
   QuoteBag.Counts[int(Rune::Might)]=Ingredients;
   QuoteBag.Counts[int(Rune::GreaterMight)]=MaxOwned-Space;
   const auto Q=QuoteForgeBatch(QuoteBag,QuoteProgress,Salvage,Rune::GreaterMight,Count);
   const bool Expected=Count>=1&&Count<=AvailableForgeBatch(QuoteBag,QuoteProgress,Salvage,Rune::GreaterMight);
   if(Q.Ready()!=Expected){AddError(TEXT("Forge quote admission mismatch"));return false;}
   if(Q.Valid&&Q.IngredientOwned!=Ingredients){AddError(TEXT("Forge ingredient balance mismatch"));return false;}
   if(Q.Ready()){
    auto ActualBag=QuoteBag;auto ActualProgress=QuoteProgress;int ActualFunds=Salvage;
    if(!ForgeBatch(ActualBag,ActualProgress,ActualFunds,Rune::GreaterMight,Count)
       ||Q.ResultIngredients!=ActualBag.Counts[int(Rune::Might)]){
     AddError(TEXT("Projected ingredient balance mismatch"));return false;
    }
   }
   if(Q.Valid&&(Q.SalvageCost!=30*Count||Q.IngredientCost!=3*Count
       ||Q.MissingSalvage!=FMath::Max(0,30*Count-Salvage)
       ||Q.MissingIngredients!=FMath::Max(0,3*Count-Ingredients)
       ||Q.MissingSpace!=FMath::Max(0,Count-Space))){
    AddError(TEXT("Forge quote requirement mismatch"));return false;
   }
  }
 QuoteProgress.Crafts=0;
 TestFalse(TEXT("Rank-locked quote cannot craft"),QuoteForgeBatch(QuoteBag,QuoteProgress,999,Rune::GreaterMight,1).Ready());
 TestFalse(TEXT("Negative funds invalidate quote"),QuoteForgeBatch(QuoteBag,QuoteProgress,-1,Rune::Might,1).Valid);
 TestFalse(TEXT("Invalid rune cannot be quoted"),QuoteForgeBatch(QuoteBag,QuoteProgress,999,Rune::Empty,1).Valid);
 // Projected results must match actual atomic crafting, including the
 // maximum profession counter and final rank.
 for(int Crafts=0;Crafts<=ForgeProgress::MaxCrafts;++Crafts)for(int Count=1;Count<=MaxForgeBatch;++Count){
  Inventory PreviewBag{};ForgeProgress PreviewProgress{};PreviewProgress.Crafts=Crafts;int PreviewFunds=100;
  const int BeforeRecipes=UnlockedForgeRecipes(PreviewProgress);
  const auto Q=QuoteForgeBatch(PreviewBag,PreviewProgress,PreviewFunds,Rune::Might,Count);
  if(!Q.Ready()||!ForgeBatch(PreviewBag,PreviewProgress,PreviewFunds,Rune::Might,Count)
     ||Q.ResultRank!=PreviewProgress.Rank()||Q.ResultRankProgress!=PreviewProgress.RankProgress()
     ||Q.NewRecipes!=UnlockedForgeRecipes(PreviewProgress)-BeforeRecipes
     ||Q.ResultSalvage!=PreviewFunds||Q.ResultOwned!=PreviewBag.Counts[int(Rune::Might)]){
   AddError(TEXT("Successful forge preview mismatch"));return false;
  }
 }
 Inventory BlockedPreview{};ForgeProgress BlockedProgress{};
 const auto BlockedQuote=QuoteForgeBatch(BlockedPreview,BlockedProgress,0,Rune::Might,1);
 TestFalse(TEXT("Blocked batch has no successful preview"),BlockedQuote.Ready());
 TestEqual(TEXT("Blocked preview rank"),BlockedQuote.ResultRank,0);
 // Filter navigation must wrap in either direction, never offer locked
 // or unaffordable recipes, and return Empty when nothing is craftable.
 Inventory FilterBag{};ForgeProgress FilterProgress{};
 for(int I=1;I<RuneCount;++I)FilterBag.Counts[I]=15;
 for(int Rank=1;Rank<=10;++Rank)for(int Funds=0;Funds<=100;Funds+=5){
  FilterProgress.Crafts=(Rank-1)*5;
  for(int Current=0;Current<RuneCount;++Current)for(int Direction:{-1,1}){
   int Best=0,BestDistance=RuneCount+1;
   for(int Id=1;Id<RuneCount;++Id){
    if(!CanForge(FilterBag,FilterProgress,Funds,static_cast<Rune>(Id)))continue;
    int Distance=(Direction*(Id-Current)+RuneCount)%RuneCount;
    if(Distance==0)Distance=RuneCount;
    if(Distance<BestDistance){Best=Id;BestDistance=Distance;}
   }
   if(int(NextCraftableForgeRecipe(FilterBag,FilterProgress,Funds,Current,Direction))!=Best){
    AddError(TEXT("Craftable recipe navigation mismatch"));return false;
   }
  }
 }
 for(int I=1;I<RuneCount;++I)FilterBag.Counts[I]=MaxOwned;
 TestTrue(TEXT("Full storage has no craftable recipes"),NextCraftableForgeRecipe(FilterBag,FilterProgress,999,0,1)==Rune::Empty);
 TestTrue(TEXT("Invalid direction rejected"),NextCraftableForgeRecipe(FilterBag,FilterProgress,999,0,0)==Rune::Empty);
 TestTrue(TEXT("Invalid current rejected"),NextCraftableForgeRecipe(FilterBag,FilterProgress,999,-1,1)==Rune::Empty);
 // Filtered quantity must never exceed the affordable batch or global cap.
 for(int Requested=-10;Requested<=15;++Requested)for(int Available=-10;Available<=15;++Available){
  const int Expected=FMath::Clamp(Requested,1,FMath::Clamp(Available,1,MaxForgeBatch));
  TestEqual(TEXT("Craftable quantity matches resource cap"),CraftableQuantity(Requested,Available),Expected);
 }
 TestEqual(TEXT("Unavailable recipe retains one but cannot craft"),CraftableQuantity(5,0),1);
 TestEqual(TEXT("Changing recipe reduces excessive quantity"),CraftableQuantity(5,2),2);
 TestEqual(TEXT("Affordable batch preserved"),CraftableQuantity(3,5),3);
 // Verify the material-only chain against individual real forge actions.
 // Max rank isolates material cost from progression eligibility.
 const Rune High=AtQuality(Rune::Might,3);
 for(int Count=1;Count<=MaxForgeBatch;++Count)
  for(int Low=0;Low<=45;++Low)for(int Mid=0;Mid<=15;++Mid){
   Inventory ChainBag{};ForgeProgress ChainProgress{};ChainProgress.Crafts=45;
   ChainBag.Counts[int(Rune::Might)]=Low;ChainBag.Counts[int(Rune::GreaterMight)]=Mid;
   const auto Plan=PlanForgeMaterials(ChainBag,High,Count);
   int Funds=10000,Prep=0;
   const int NeedMid=FMath::Max(0,3*Count-Mid);
   const int NeedLow=FMath::Max(0,3*NeedMid-Low);
   const Rune ExpectedPrep=NeedLow>0?Rune::Might:NeedMid>0?Rune::GreaterMight:Rune::Empty;
   const int ExpectedCount=NeedLow>0?NeedLow:NeedMid;
   if(Plan.NextPrerequisite!=ExpectedPrep||Plan.NextPrerequisiteCount!=ExpectedCount){
    AddError(TEXT("First missing prerequisite mismatch"));return false;
   }
   for(int I=0;I<NeedLow;++I){
    if(!ForgeRune(ChainBag,ChainProgress,Funds,Rune::Might)){AddError(TEXT("Base prerequisite failed"));return false;}
    ++Prep;
   }
   for(int I=0;I<NeedMid;++I){
    if(!ForgeRune(ChainBag,ChainProgress,Funds,Rune::GreaterMight)){AddError(TEXT("Middle prerequisite failed"));return false;}
    ++Prep;
   }
   if(!Plan.Valid||!ForgeBatch(ChainBag,ChainProgress,Funds,High,Count)
      ||Plan.TotalSalvage!=10000-Funds||Plan.PrerequisiteCrafts!=Prep){
    AddError(TEXT("Material chain plan mismatch"));return false;
   }
  }
 // Progress-aware planning must agree with sequential rank gates across
 // all rune families, including meta and prismatic requirements.
 for(int Id=1;Id<=RuneFamilies;++Id)for(int Quality=2;Quality<=3;++Quality)
  for(int Crafts=0;Crafts<=45;++Crafts)for(int Count=1;Count<=MaxForgeBatch;++Count)
   for(int Low:{0,4,15,45})for(int Mid:{0,4,15}){
    const auto Output=AtQuality(static_cast<Rune>(Id),Quality);
    Inventory Stock{};Stock.Counts[Id]=Low;Stock.Counts[Id+RuneFamilies]=Mid;
    ForgeProgress Start{};Start.Crafts=Crafts;
    const auto Plan=PlanForgeMaterials(Stock,Output,Count);
    const auto Estimate=PlanForgeProgress(Plan,Start,Output);
    ForgePrepBookmark Bookmark{};Rune Choice=Output;int Quantity=Count;
    const bool Entered=Bookmark.Begin(Output,Count,Plan,Choice,Quantity);
    if(Entered!=(Plan.Valid&&ValidRune(Plan.NextPrerequisite))){AddError(TEXT("Prep bookmark admission mismatch"));return false;}
    if(Entered){
     if(!Bookmark.Active()||Choice!=Plan.NextPrerequisite||Quantity!=FMath::Min(MaxForgeBatch,Plan.NextPrerequisiteCount)
        ||Bookmark.Begin(Choice,Quantity,Plan,Choice,Quantity)||!Bookmark.Return(Choice,Quantity)
        ||Choice!=Output||Quantity!=Count||Bookmark.Active()||Bookmark.Return(Choice,Quantity)){
      AddError(TEXT("Prep bookmark round-trip mismatch"));return false;
     }
    }else if(Bookmark.Active()||Choice!=Output||Quantity!=Count){AddError(TEXT("Rejected prep mutated selection"));return false;}
    auto Actual=Start;int Extra=0,First=0;
    for(int Q=1;Q<=Quality;++Q){
     const auto Recipe=ForgeRecipe(AtQuality(Output,Q));
     const int Actions=Plan.CraftsByQuality[Q-1];
     if(!Actions)continue;
     while(Actual.Rank()<Recipe.RequiredRank){
      if(!First)First=Recipe.RequiredRank;
      ++Actual.Crafts;++Extra;
     }
     Actual.Crafts+=Actions;
    }
    if(!Estimate.Valid||Estimate.ExtraTrainingCrafts!=Extra||Estimate.FirstBlockedRank!=First||Estimate.ResultRank!=Actual.Rank()){
     AddError(TEXT("Chain progression estimate mismatch"));return false;
    }
    const auto Quote=QuoteForgeBatch(Stock,Start,0,Output,Count);
    if(Quote.MaterialPlan.Valid&&Quote.MissingChainSalvage!=Quote.MaterialPlan.TotalSalvage){
     AddError(TEXT("Chain salvage deficit mismatch"));return false;
    }
   }
 // Training recommendations respect research, inventory capacity and
 // the exact number of actions needed; entering a bookmark never crafts.
 for(int GoalId=1;GoalId<RuneCount;++GoalId)for(int Limit=1;Limit<=10;++Limit)
  for(int Crafts=0;Crafts<=45;++Crafts)for(int Funds:{0,19,20,45,100,300}){
   const Rune Goal=static_cast<Rune>(GoalId);
   Inventory Stock{};Stock.Counts[int(Rune::Might)]=MaxOwned;
   ForgeProgress Start{};Start.Crafts=Crafts;Start.RecipeRankLimit=Limit;
   const auto Plan=PlanForgeTraining(Stock,Start,Funds,Goal);
   const int Need=Start.CraftsUntilRank(ForgeRecipe(Goal).RequiredRank);
   int Best=0,Cost=0;
   for(int Id=1;Id<=RuneFamilies;++Id){
    const auto R=static_cast<Rune>(Id);
    const int N=FMath::Max(0,FMath::Min(Need,AvailableForgeBatch(Stock,Start,Funds,R)));
    const int Price=N*ForgeRecipe(R).Salvage;
    if(N>Best||(N>0&&N==Best&&Price<Cost)){Best=N;Cost=Price;}
   }
   if(Plan.Ready()!=(Best>0)||Plan.Count!=Best||(Best>0&&Plan.SalvageCost!=Cost)){
    AddError(TEXT("Training suggestion mismatch"));return false;
   }
   if(Plan.Ready()){
    ForgePrepBookmark Mark{};Rune Selected=Goal;int Quantity=3;
    if(!Mark.BeginTraining(Goal,3,Plan,Selected,Quantity)||Selected!=Plan.Selection||Quantity!=Best
       ||!Mark.Return(Selected,Quantity)||Selected!=Goal||Quantity!=3){
     AddError(TEXT("Training bookmark mismatch"));return false;
    }
    auto After=Start;auto BagAfter=Stock;int Remaining=Funds;
    if(!ForgeBatch(BagAfter,After,Remaining,Plan.Selection,Best)||After.Crafts!=Crafts+Best
       ||Remaining!=Funds-Cost||After.Rank()>ForgeRecipe(Goal).RequiredRank){
     AddError(TEXT("Training batch transaction mismatch"));return false;
    }
   }
  }
 Inventory FullChainBag{};FullChainBag.Counts[int(High)]=MaxOwned;
 TestFalse(TEXT("Full output rejects material plan"),PlanForgeMaterials(FullChainBag,High,1).Valid);
 TestFalse(TEXT("Invalid quantity rejects material plan"),PlanForgeMaterials(FullChainBag,Rune::Might,6).Valid);
 TestFalse(TEXT("Invalid output rejects material plan"),PlanForgeMaterials(FullChainBag,Rune::Empty,1).Valid);
 for(int Limit=1;Limit<=10;++Limit)for(int Actions=0;Actions<=50;++Actions){
  ForgeProgress Gated{};Gated.Crafts=Actions;Gated.RecipeRankLimit=Limit;
  if(Gated.Rank()!=FMath::Min(Limit,1+Actions/5)){AddError(TEXT("Runecrafting discovery gate mismatch"));return false;}
  for(int Id=1;Id<RuneCount;++Id){
   Inventory Stock{};for(int R=1;R<RuneCount;++R)Stock.Counts[R]=15;
   const auto Output=static_cast<Rune>(Id);
   if(CanForge(Stock,Gated,9999,Output)!=(ForgeRecipe(Output).RequiredRank<=Gated.Rank())){
    AddError(TEXT("Runecrafting recipe authorization mismatch"));return false;
   }
  }
 }
 for(int Cap=1;Cap<=10;++Cap)for(int Id=1;Id<RuneCount;++Id){
  const auto R=static_cast<Rune>(Id);ForgeProgress P{};P.RecipeRankLimit=Cap;
  const auto Plan=PlanForgeMaterials(Inventory{},R,1);
  const auto Estimate=PlanForgeProgress(Plan,P,R);
  const int Missing=FMath::Max(0,ForgeRecipe(R).RequiredRank-Cap);
  if(!Estimate.Valid||Estimate.MissingRankRecipes!=Missing){AddError(TEXT("Discovery-aware chain planning mismatch"));return false;}
  const auto Q=QuoteForgeBatch(Inventory{},P,9999,R,1);
  if(Q.MissingRankRecipes!=Missing||(Missing>0&&Q.Ready())){AddError(TEXT("Discovery gate quote mismatch"));return false;}
 }
 ForgeProgress RankProgress{};
 int PriorUnlocked=0;
 for(int Crafts=0;Crafts<=10000;++Crafts){
  RankProgress.Crafts=Crafts;
  const int Rank=RankProgress.Rank();
  const int Unlocked=UnlockedForgeRecipes(RankProgress);
  if(Unlocked<PriorUnlocked||Unlocked>RuneCount-1){AddError(TEXT("Recipe unlock regression"));break;}
  PriorUnlocked=Unlocked;
  if(RankProgress.RankProgress()!=(Rank==10?5:Crafts%5)){AddError(TEXT("Rank progress mismatch"));break;}
  const int Next=NextForgeUnlockRank(RankProgress);
  if((Next==0)!=(Unlocked==RuneCount-1)){AddError(TEXT("Next unlock mismatch"));break;}
  if(Next>0&&(Next<=Rank||RankProgress.CraftsUntilRank(Next)<=0)){AddError(TEXT("Invalid next unlock"));break;}
 }
 RankProgress.Crafts=-1;
 TestEqual(TEXT("Invalid progress"),RankProgress.RankProgress(),0);
 TestEqual(TEXT("Invalid recipe count"),UnlockedForgeRecipes(RankProgress),0);
 TestEqual(TEXT("Invalid rank target"),RankProgress.CraftsUntilRank(5),-1);
 return true;
}
#endif
