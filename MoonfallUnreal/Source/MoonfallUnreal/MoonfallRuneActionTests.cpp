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
 return true;
}
#endif
