#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallHeroPawn.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomAppearanceDraftTest,
 "Moonfall.Character.CustomAppearanceDraft",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FMoonfallCustomAppearanceDraftTest::RunTest(const FString& Parameters)
{
 TArray<int32> D;
 TestTrue(TEXT("Legacy empty draft"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D.Init(0,26);D[0]=1;
 TestTrue(TEXT("Default draft"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D[13]=-100;D[17]=100;D[18]=6;D[24]=2;D[25]=2;
 TestTrue(TEXT("Signed proportions and independent choices"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 const TArray<int32> Valid=D;
 D[24]=1;D[25]=1;
 TestTrue(TEXT("Neither choice"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D[24]=2;
 TestTrue(TEXT("Independent choice"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D=Valid;D[0]=2;
 TestFalse(TEXT("Unknown version"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D=Valid;D.Pop();
 TestFalse(TEXT("Truncated record"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D=Valid;D[13]=-101;
 TestFalse(TEXT("Out of range proportion"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D=Valid;D[18]=7;
 TestFalse(TEXT("Out of range color"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D=Valid;D[25]=3;
 TestFalse(TEXT("Out of range choice"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 D=Valid;D[3]=101;
 TestFalse(TEXT("Out of range sculpt"),AMoonfallHeroPawn::ValidCustomAppearanceDraft(D));
 return true;
}
#endif
