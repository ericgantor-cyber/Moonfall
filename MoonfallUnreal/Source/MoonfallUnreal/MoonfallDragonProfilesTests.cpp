#include "MoonfallDragonProfiles.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallDragonExpansionTest,"Moonfall.Combat.DragonExpansion",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallDragonExpansionTest::RunTest(const FString& Parameters) {
 using namespace MoonfallDragons;
 for(int Id=0;Id<Count;++Id) {
  const auto* P=Profile(Id);
  TestEqual(TEXT("Stable ID lookup"),Find(P->Id),Id);
  TestTrue(TEXT("Three distinct moves"),!Equal(P->Breath.Id,P->Flight.Id)&&!Equal(P->Breath.Id,P->Signature.Id)&&!Equal(P->Flight.Id,P->Signature.Id));
  for(int Phase=1;Phase<=3;++Phase) for(unsigned I=0;I<12;++I) {
   const auto* M=SelectMove(Id,Phase,I);
   TestTrue(TEXT("Valid phase move"),M && ValidMove(*M));
   if(M) {
    TestTrue(TEXT("No early signature"),Phase==3 || M->Shape!=EShape::Ring);
    TestTrue(TEXT("No early dive"),Phase>=2 || M->Shape!=EShape::Line);
   }
  }
 }
 TestTrue(TEXT("Invalid profile"),Profile(-1)==nullptr);
 TestTrue(TEXT("Invalid phase"),SelectMove(0,4,0)==nullptr);
 TestEqual(TEXT("Phase two threshold"),ResolvePhase(1,66.f,100.f),2);
 TestEqual(TEXT("Phase three threshold"),ResolvePhase(2,33.f,100.f),3);
 TestEqual(TEXT("No rewind after healing"),ResolvePhase(3,95.f,100.f),3);
 TestEqual(TEXT("No lethal transformation"),ResolvePhase(1,0.f,100.f),1);
 TestEqual(TEXT("Invalid health rejected"),ResolvePhase(1,std::numeric_limits<float>::quiet_NaN(),100.f),1);
 auto Stage=EQuestStage::Discover;
 for(int I=0;I<5;++I) {
  TestFalse(TEXT("Premature reward"),CanGrantQuestReward(Stage,false));
  Stage=Advance(Stage,Stage);
 }
 TestTrue(TEXT("Completed quest reward"),CanGrantQuestReward(Stage,false));
 TestFalse(TEXT("Already granted"),CanGrantQuestReward(Stage,true));
 TestTrue(TEXT("Complete is terminal"),Advance(Stage,Stage)==EQuestStage::Complete);
 return true;
}
#endif
