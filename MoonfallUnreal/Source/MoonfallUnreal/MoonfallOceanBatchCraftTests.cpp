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
 TestFalse(TEXT("Single is not a batch"),W.CraftBatch(4,1,C,Gear));
 TestFalse(TEXT("Oversized request"),W.CraftBatch(4,6,C,Gear));
 return true;
}
#endif
