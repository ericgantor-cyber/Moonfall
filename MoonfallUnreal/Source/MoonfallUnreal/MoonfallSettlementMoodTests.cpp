#include "MoonfallSettlementMoodPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallSettlementMoodTest,"Moonfall.LivingWorld.SettlementMoodConsistency",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallSettlementMoodTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallSettlementMood;
 using MoonfallWorldPolicy::Mood;
 TestEqual(TEXT("Political welfare combines with deeds"),CombinedScore(2,3),5);
 TestEqual(TEXT("Opposing effects offset"),CombinedScore(5,-5),0);
 TestEqual(TEXT("Overflow guard"),CombinedScore(std::numeric_limits<int>::max(),std::numeric_limits<int>::max()),1000000);
 TestEqual(TEXT("Underflow guard"),CombinedScore(std::numeric_limits<int>::min(),std::numeric_limits<int>::min()),-1000000);
 TestTrue(TEXT("Distressed civilian is uneasy"),Apply(Mood::Calm,-5,false)==Mood::Uneasy);
 TestTrue(TEXT("Distressed guard is vigilant"),Apply(Mood::Calm,-5,true)==Mood::Vigilant);
 TestTrue(TEXT("Thriving resident is warm"),Apply(Mood::Calm,5,false)==Mood::Warm);
 TestTrue(TEXT("Stable resident stays calm"),Apply(Mood::Calm,0,false)==Mood::Calm);
 for(int S=-20;S<=20;++S)
  for(int M=1;M<=7;++M)
   for(int G=0;G<=1;++G)
    TestTrue(TEXT("Existing danger and social mood retain precedence"),Apply(static_cast<Mood>(M),S,G!=0)==static_cast<Mood>(M));
 return true;
}
#endif
