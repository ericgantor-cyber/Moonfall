#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorPalette.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorPaletteTest,
 "Moonfall.Character.CreatorPalette",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorPaletteTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallCreatorPalette;
 TestTrue(TEXT("Legacy empty"),Valid(TArray<int32>{}));
 TestTrue(TEXT("Authored defaults"),Valid(TArray<int32>{0,0,0}));
 TestTrue(TEXT("Upper bound"),Valid(TArray<int32>{6,6,6}));
 TestTrue(TEXT("Independent channels"),Valid(TArray<int32>{1,4,6}));
 TestFalse(TEXT("Negative choice"),Valid(TArray<int32>{-1,0,0}));
 TestFalse(TEXT("Invalid choice"),Valid(TArray<int32>{0,7,0}));
 TestFalse(TEXT("Truncated record"),Valid(TArray<int32>{0,0}));
 TestFalse(TEXT("Extra fields"),Valid(TArray<int32>{0,0,0,0}));
 return true;
}
#endif
