#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorMarkings.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorMarkingsTest,
 "Moonfall.Character.CreatorMarkings", EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorMarkingsTest::RunTest(const FString& Parameters){
 using namespace MoonfallCreatorMarkings;
 TestTrue(TEXT("Legacy empty"),Valid(TArray<int32>{}));
 TestTrue(TEXT("No markings"),Supports(15,TArray<int32>{0,0,0,0}));
 TestTrue(TEXT("Independent layers"),Supports(15,TArray<int32>{1,2,3,6}));
 TestTrue(TEXT("Partial availability"),Supports(1,TArray<int32>{2,0,0,0}));
 TestFalse(TEXT("Missing material channel"),Supports(1,TArray<int32>{0,1,0,0}));
 TestFalse(TEXT("No material channels"),Supports(0,TArray<int32>{0,0,0,0}));
 TestFalse(TEXT("Invalid negative"),Valid(TArray<int32>{-1,0,0,0}));
 TestFalse(TEXT("Invalid upper bound"),Valid(TArray<int32>{0,0,0,7}));
 TestFalse(TEXT("Truncated record"),Valid(TArray<int32>{0,0,0}));
 return true;
}
#endif
