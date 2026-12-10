#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorHair.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorHairTest,
 "Moonfall.Character.CreatorHair",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorHairTest::RunTest(const FString& Parameters){
 using namespace MoonfallCreatorHair;
 const int32 Masks[2]={1|(1<<2)|(1<<8),1|(1<<4)};
 TestTrue(TEXT("Legacy empty"),Valid(TArray<int32>{}));
 TestTrue(TEXT("Both absent"),Supports(Masks,TArray<int32>{0,0}));
 TestTrue(TEXT("Independent styles"),Supports(Masks,TArray<int32>{8,4}));
 TestTrue(TEXT("Facial hair only"),Supports(Masks,TArray<int32>{0,4}));
 TestTrue(TEXT("Hair only"),Supports(Masks,TArray<int32>{2,0}));
 TestFalse(TEXT("Missing authored style"),Supports(Masks,TArray<int32>{3,4}));
 TestFalse(TEXT("Out of bounds"),Valid(TArray<int32>{9,0}));
 TestFalse(TEXT("Negative"),Valid(TArray<int32>{0,-1}));
 TestFalse(TEXT("Truncated"),Valid(TArray<int32>{0}));
 const int32 Empty[2]={0,0};
 TestFalse(TEXT("No authored parts"),Supports(Empty,TArray<int32>{0,0}));
 return true;
}
#endif
