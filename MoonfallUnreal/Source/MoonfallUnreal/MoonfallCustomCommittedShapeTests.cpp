#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallHeroPawn.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomCommittedShapeTest,
 "Moonfall.Character.CustomCommittedShape",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCustomCommittedShapeTest::RunTest(const FString& Parameters)
{
 TArray<int32> S;
 TestTrue(TEXT("Legacy empty"),AMoonfallHeroPawn::ValidCustomCommittedShape(S));
 S.Init(0,11);
 TestTrue(TEXT("Neutral"),AMoonfallHeroPawn::ValidCustomCommittedShape(S));
 S[0]=100;S[6]=-100;S[10]=100;
 TestTrue(TEXT("Valid extremes"),AMoonfallHeroPawn::ValidCustomCommittedShape(S));
 S[0]=-1;
 TestFalse(TEXT("Negative face value"),AMoonfallHeroPawn::ValidCustomCommittedShape(S));
 S[0]=0;S[6]=-101;
 TestFalse(TEXT("Out of range proportion"),AMoonfallHeroPawn::ValidCustomCommittedShape(S));
 S[6]=0;S[10]=101;
 TestFalse(TEXT("Out of range positive"),AMoonfallHeroPawn::ValidCustomCommittedShape(S));
 S[10]=0;S.Pop();
 TestFalse(TEXT("Truncated"),AMoonfallHeroPawn::ValidCustomCommittedShape(S));
 return true;
}
#endif
