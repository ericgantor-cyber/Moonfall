#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorReview.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorReviewTest,
 "Moonfall.Character.CreatorReview", EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorReviewTest::RunTest(const FString& Parameters){
 using namespace MoonfallCreatorReview;
 FSnapshot A;A.Race=FName(TEXT("Human"));A.Given=TEXT("Ari");A.Appearance={1,0,0};A.Hair={0,0};A.Markings={0,0,0,0};
 FSnapshot B=A;
 TestTrue(TEXT("Identical review"),A==B);
 B.Race=FName(TEXT("Elf"));TestFalse(TEXT("Race change"),A==B);
 B=A;B.Given=TEXT("Vale");TestFalse(TEXT("Name change"),A==B);
 B=A;B.Background=2;TestFalse(TEXT("Background change"),A==B);
 B=A;B.Appearance[1]=2;TestFalse(TEXT("Appearance change"),A==B);
 B=A;B.Hair[1]=1;TestFalse(TEXT("Hair change"),A==B);
 B=A;B.Markings[3]=1;TestFalse(TEXT("Marking change"),A==B);
 TestEqual(TEXT("Unsaved"),State(false,true),FString(TEXT("Unapplied changes")));
 TestEqual(TEXT("Saved"),State(true,true),FString(TEXT("Saved to player")));
 TestEqual(TEXT("Default"),State(true,false),FString(TEXT("Default / not committed")));
 return true;
}
#endif
