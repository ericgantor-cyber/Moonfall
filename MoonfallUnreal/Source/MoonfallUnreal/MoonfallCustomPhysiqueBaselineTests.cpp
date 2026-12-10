#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallHeroPawn.h"
#include "MoonfallPhysiquePolicy.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomPhysiqueBaselineTest,
 "Moonfall.Character.CustomPhysiqueBaseline",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCustomPhysiqueBaselineTest::RunTest(const FString& Parameters)
{
 using MoonfallPhysique::BaselineVisual;
 TestTrue(TEXT("No baseline preserves growth"),FMath::IsNearlyEqual(BaselineVisual(0.f,0.3f),0.3f));
 TestTrue(TEXT("No growth preserves baseline"),FMath::IsNearlyEqual(BaselineVisual(0.5f,0.f),0.5f));
 TestTrue(TEXT("Growth builds on baseline"),FMath::IsNearlyEqual(BaselineVisual(0.5f,0.5f),0.75f));
 TestTrue(TEXT("Full growth remains bounded"),FMath::IsNearlyEqual(BaselineVisual(0.8f,1.f),1.f));
 TestTrue(TEXT("Full baseline remains bounded"),FMath::IsNearlyEqual(BaselineVisual(1.f,0.8f),1.f));
 TestTrue(TEXT("Legacy default"),AMoonfallHeroPawn::ValidCustomPhysiqueBaseline(TArray<int32>{}));
 TestTrue(TEXT("Valid regional baseline"),AMoonfallHeroPawn::ValidCustomPhysiqueBaseline(TArray<int32>{0,25,75,100}));
 TestFalse(TEXT("Invalid negative"),AMoonfallHeroPawn::ValidCustomPhysiqueBaseline(TArray<int32>{-1,0,0,0}));
 TestFalse(TEXT("Invalid upper bound"),AMoonfallHeroPawn::ValidCustomPhysiqueBaseline(TArray<int32>{101,0,0,0}));
 TestFalse(TEXT("Invalid length"),AMoonfallHeroPawn::ValidCustomPhysiqueBaseline(TArray<int32>{0,0,0}));
 return true;
}
#endif
