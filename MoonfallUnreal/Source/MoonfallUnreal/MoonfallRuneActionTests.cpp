#include "MoonfallRuneSockets.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallRuneActionTest,"Moonfall.Inventory.RuneActionFeedback",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallRuneActionTest::RunTest(const FString& Parameters){
 using namespace MoonfallRuneSockets;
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
 return true;
}
#endif
