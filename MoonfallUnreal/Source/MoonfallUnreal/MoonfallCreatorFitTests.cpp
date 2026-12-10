#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorFit.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorFitTest,
 "Moonfall.Character.CreatorGarmentFit", EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorFitTest::RunTest(const FString& Parameters){
 using namespace MoonfallCreatorFit;
 TestEqual(TEXT("All required channels supported"),Missing(31,31),0);
 TestEqual(TEXT("Missing declared channels"),Missing(31,5),26);
 TestEqual(TEXT("Unrelated supported channel"),Missing(2,4),2);
 TestEqual(TEXT("No requirements"),Missing(0,31),0);
 TestTrue(TEXT("Positive fit"),Weights(75).Equals(FVector2D(.75,0)));
 TestTrue(TEXT("Negative fit"),Weights(-75).Equals(FVector2D(0,.75)));
 TestTrue(TEXT("Reset both directions"),Weights(0).Equals(FVector2D::ZeroVector));
 TestTrue(TEXT("Clamp upper"),Weights(150).Equals(FVector2D(1,0)));
 TestTrue(TEXT("Clamp lower"),Weights(-150).Equals(FVector2D(0,1)));
 return true;
}
#endif
