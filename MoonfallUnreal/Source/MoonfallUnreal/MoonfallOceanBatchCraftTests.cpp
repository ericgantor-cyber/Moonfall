#include "MoonfallOceanCrafting.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallOceanBatchCraftTest,"Moonfall.Traversal.OceanBatchCraft",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallOceanBatchCraftTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallOceanCrafting;
 MoonfallOceanGathering::FCollection C;
 for(int I=0;I<4;++I) C.Harvested[I]=10;
 C.Fish[0]=10;
 MoonfallAquaticRewards::FSessionGear Gear;
 FWorkshop W;
 TestEqual(TEXT("Three tonic crafts fit"),W.BatchCount(0,C,Gear),3);
 TestEqual(TEXT("Preview does not consume reagents"),W.Spent[0],0);
 TestFalse(TEXT("Over-capacity batch rejects entire operation"),W.CraftBatch(0,4,C,Gear));
 TestEqual(TEXT("No tonic after rejected batch"),Gear.TonicCharges,0);
 TestEqual(TEXT("No materials consumed"),W.Spent[0],0);
 TestEqual(TEXT("No fish consumed"),W.FishSpent[0],0);
 TestTrue(TEXT("Three tonics craft atomically"),W.CraftBatch(0,3,C,Gear));
 TestEqual(TEXT("Tonic stock"),Gear.TonicCharges,3);
 TestEqual(TEXT("Alchemy actions"),W.AlchemyCrafts,3);
 TestEqual(TEXT("Kelp spent"),W.Spent[0],3);
 TestEqual(TEXT("Fish spent"),W.FishSpent[0],3);
 TestEqual(TEXT("Full tonic stock"),W.BatchCount(0,C,Gear),0);
 TestEqual(TEXT("Four bait crafts fit"),W.BatchCount(3,C,Gear),4);
 TestTrue(TEXT("Full bait batch"),W.CraftBatch(3,4,C,Gear));
 TestEqual(TEXT("Bait output"),W.Bait,20);
 TestEqual(TEXT("Remaining provisions limited by kelp"),W.BatchCount(4,C,Gear),3);
 TestTrue(TEXT("Provision batch"),W.CraftBatch(4,3,C,Gear));
 TestEqual(TEXT("Cooking actions"),W.CookingCrafts,3);
 TestEqual(TEXT("Provisions"),W.Provisions,3);
 TestEqual(TEXT("All kelp spent"),W.Spent[0],10);
 TestFalse(TEXT("Gear upgrades remain single decisions"),W.CraftBatch(1,2,C,Gear));
 TestFalse(TEXT("Invalid recipe"),W.CraftBatch(-1,2,C,Gear));
 TestFalse(TEXT("Leg armor requires veteran hunt rank"),HuntUnlocked(5,1));
 TestTrue(TEXT("Veteran unlocks armor"),HuntUnlocked(5,2));
 FWorkshop Smith;
 MoonfallAquaticRewards::FSessionGear Armor;
 TestFalse(TEXT("Unowned armor cannot upgrade"),Smith.Craft(5,C,Armor));
 TestTrue(TEXT("Recovered leg armor"),Armor.Claim(2,99));
 TestTrue(TEXT("Leg armor upgrade"),Smith.Craft(5,C,Armor));
 TestEqual(TEXT("Leg armor rarity increased"),Armor.Rarity(2),3);
 TestEqual(TEXT("Pearl consumed"),Smith.Spent[1],1);
 TestEqual(TEXT("Coral consumed"),Smith.Spent[2],1);
 TestEqual(TEXT("Salt consumed"),Smith.Spent[3],1);
 TestEqual(TEXT("Smithing advancement"),Smith.SmithingCrafts,1);
 TestFalse(TEXT("Leg armor not batch crafted"),Smith.CraftBatch(5,2,C,Armor));
 FWorkshop Tackle;MoonfallAquaticRewards::FSessionGear TackleGear;
 TestTrue(TEXT("Basic smithing tackle starts at rank one"),Quote(Tackle,6,1,1,C,TackleGear).Ready());
 TestFalse(TEXT("Master tackle requires rank four"),Quote(Tackle,7,3,1,C,TackleGear).Ready());
 TestTrue(TEXT("Master tackle unlocks at rank four"),Quote(Tackle,7,4,1,C,TackleGear).Ready());
 TestTrue(TEXT("Repeatable smithing training batch"),Tackle.CraftBatch(6,4,C,TackleGear));
 TestEqual(TEXT("Tackle output"),Tackle.Bait,20);
 TestEqual(TEXT("Tackle earns smithing actions"),Tackle.SmithingCrafts,4);
 TestEqual(TEXT("Tackle uses pearls"),Tackle.Spent[1],4);
 TestEqual(TEXT("Tackle uses salt"),Tackle.Spent[3],4);
 TestFalse(TEXT("Full tackle stock cannot craft"),Quote(Tackle,7,10,1,C,TackleGear).Ready());
 for(int I=0;I<20;++I)Tackle.UseBait();
 TestTrue(TEXT("Master tackle batch"),Tackle.CraftBatch(7,2,C,TackleGear));
 TestEqual(TEXT("Master tackle doubles bait output"),Tackle.Bait,20);
 TestEqual(TEXT("Master tackle advances smithing"),Tackle.SmithingCrafts,6);
 TestEqual(TEXT("Master tackle consumes coral"),Tackle.Spent[2],2);
 TestEqual(TEXT("Epic upgrade rank gate"),RequiredRank(1,3),4);
 TestEqual(TEXT("Highest upgrade rank gate"),RequiredRank(1,4),7);
 TestFalse(TEXT("Single is not a batch"),W.CraftBatch(4,1,C,Gear));
 TestFalse(TEXT("Oversized request"),W.CraftBatch(4,6,C,Gear));
 for(int Page=0;Page<RecipePageCount;++Page)for(int Row=0;Row<RecipesPerPage;++Row){
  const int Recipe=RecipeAtRow(Page,Row);
  TestEqual(TEXT("Paged catalog round trip"),RecipePageFor(Recipe),Page);
  TestEqual(TEXT("Stable catalog ID"),Recipe,Page*RecipesPerPage+Row);
 }
 TestEqual(TEXT("Navigation row is not a recipe"),RecipeAtRow(0,RecipesPerPage),-1);
 FWorkshop Advanced;MoonfallAquaticRewards::FSessionGear AdvancedGear;
 TestFalse(TEXT("Infusion requires discovered rank four"),Quote(Advanced,8,3,3,C,AdvancedGear).Ready());
 TestTrue(TEXT("Infusion crafts two charges"),Advanced.Craft(8,C,AdvancedGear));
 TestEqual(TEXT("Infusion yield"),AdvancedGear.TonicCharges,2);
 TestFalse(TEXT("Infusion cannot overflow"),Advanced.Craft(8,C,AdvancedGear));
 TestTrue(TEXT("Feast cooks two provisions"),Advanced.CraftBatch(9,2,C,AdvancedGear));
 TestEqual(TEXT("Feast yield"),Advanced.Provisions,4);
 TestEqual(TEXT("Feast awards two actions"),Advanced.CookingCrafts,2);
 TestFalse(TEXT("Feast cannot overflow"),Advanced.Craft(9,C,AdvancedGear));
 TestFalse(TEXT("Master angler rank six blocked"),Quote(Advanced,11,6,3,C,AdvancedGear).Ready());
 TestTrue(TEXT("Master angler rank seven ready"),Quote(Advanced,11,7,3,C,AdvancedGear).Ready());
 TestTrue(TEXT("Master angler crafts fifteen bait"),Advanced.Craft(11,C,AdvancedGear));
 TestEqual(TEXT("Master angler yield"),Advanced.Bait,15);
 const MoonfallAquaticRewards::FSessionGear EmptyGear{};
 const auto WrongQuote=Quote(FWorkshop{},0,10,3,C,EmptyGear);
 TestTrue(TEXT("Quote is ready for its own recipe"),WrongQuote.Ready());
 TestTrue(TEXT("Correct recipe preview accepted"),PreviewBatch(FWorkshop{},0,1,WrongQuote,C,EmptyGear).Ready);
 TestFalse(TEXT("Cross-recipe quote rejected"),PreviewBatch(FWorkshop{},9,1,WrongQuote,C,EmptyGear).Ready);
 for(int Recipe=0;Recipe<RecipeCount;++Recipe){
  for(int Row=0;Row<9;++Row){
   const int Quantity=BatchQuantityForRow(Recipe,Row);
   const bool IsBatch=BatchRecipe(Recipe)&&Row>=FirstBatchRow(Recipe)&&Row<DetailRowCount(Recipe);
   TestEqual(TEXT("Batch navigation row mapping"),Quantity,IsBatch?2+Row-FirstBatchRow(Recipe):0);
  }
  TestTrue(TEXT("Details fit existing menu"),DetailRowCount(Recipe)<=9);
 }
 for(int Recipe:{0,3,4,6,7,8,9,10,11})for(int Count=1;Count<=5;++Count){
  FWorkshop Before{};MoonfallAquaticRewards::FSessionGear BeforeGear;
  const auto Q=Quote(Before,Recipe,10,3,C,BeforeGear);
  const auto P=PreviewBatch(Before,Recipe,Count,Q,C,BeforeGear);
  auto Actual=Before;auto ActualGear=BeforeGear;
  const bool Ok=Count==1?Actual.Craft(Recipe,C,ActualGear):Actual.CraftBatch(Recipe,Count,C,ActualGear);
  TestEqual(TEXT("Preview matches actual batch"),P.Ready,Ok);
  if(Ok){
   for(int I=0;I<4;++I)TestEqual(TEXT("Exact material cost"),P.MaterialCost[I],Actual.Spent[I]);
   for(int I=0;I<3;++I)TestEqual(TEXT("Exact fish cost"),P.FishCost[I],Actual.FishSpent[I]);
   TestEqual(TEXT("Exact output"),P.Output,Count*Q.OutputPerCraft);
   TestEqual(TEXT("Exact profession actions"),P.ProfessionActions,Actual.CookingCrafts+Actual.AlchemyCrafts+Actual.SmithingCrafts);
  }
 }
 // Compare against an independent exhaustive two-candidate oracle.
 for(int Material=0;Material<4;++Material)for(int General=0;General<=36;General+=4)
 for(int Specialty=0;Specialty<=36;Specialty+=4)for(bool Mastered:{false,true})
 for(int SpecificStock:{0,1,5,20,21})for(int UniversalStock:{0,1,5,20,21}){
  FWorkshop Kits{};
  const int Specific=FieldForMaterial(Material);
  Kits.FieldCharges[Specific]=SpecificStock;Kits.FieldCharges[2]=UniversalStock;
  using namespace MoonfallOceanGathering;
  const float Base=SpecializedRecovery(General,Specialty,false,Mastered);
  const float S=SpecializedRecovery(General,Specialty,true,Mastered,true);
  const float U=SpecializedRecovery(General,Specialty,true,Mastered,false);
  const bool HasS=SpecificStock>0&&SpecificStock<=FieldCapacity&&S<Base;
  const bool HasU=UniversalStock>0&&UniversalStock<=FieldCapacity&&U<Base;
  const int Expected=HasS&&(!HasU||S<U||(S==U&&SpecificStock>=UniversalStock))?Specific:HasU?2:-1;
  const auto P=Kits.PlanFieldKit(Material,General,Specialty,Mastered);
  if(P.Type!=Expected||P.Seconds!=(Expected==Specific?S:Expected==2?U:Base)
      ||Kits.FieldCharges[Specific]!=SpecificStock||Kits.FieldCharges[2]!=UniversalStock){
   AddError(TEXT("Field kit plan disagrees with renewal or stock"));return false;
  }
 }
 FWorkshop Kits{};Kits.FieldCharges[0]=1;Kits.FieldCharges[2]=5;
 TestEqual(TEXT("Conserve scarcer specialist when effects equal"),Kits.PlanFieldKit(0,0,0,false).Type,2);
 TestEqual(TEXT("Specialist wins if faster"),Kits.PlanFieldKit(0,0,36,false).Type,0);
 TestEqual(TEXT("Do not spend kit at renewal cap"),Kits.PlanFieldKit(0,36,36,true).Type,-1);
 TestEqual(TEXT("Invalid material has no kit"),Kits.PlanFieldKit(-1,0,0,false).Type,-1);
 return true;
}
#endif
