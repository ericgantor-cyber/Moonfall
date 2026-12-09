#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorPages.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorPagesTest,
 "Moonfall.Character.CreatorPages", EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorPagesTest::RunTest(const FString& Parameters){
 using namespace MoonfallCreatorPages;
 TestEqual(TEXT("First page"),Normalize(0,true),0);
 TestEqual(TEXT("Last page"),Normalize(8,true),8);
 TestEqual(TEXT("Negative index"),Normalize(-1,true),0);
 TestEqual(TEXT("Excess index"),Normalize(99,true),8);
 TestEqual(TEXT("Next wraps"),Step(8,1,true),0);
 TestEqual(TEXT("Previous wraps"),Step(0,-1,true),8);
 TestEqual(TEXT("Normal next"),Step(3,1,true),4);
 TestEqual(TEXT("Normal previous"),Step(3,-1,true),2);
 TestEqual(TEXT("Stock hero restricted to race"),Normalize(8,false),0);
 TestEqual(TEXT("Stock hero cannot advance"),Step(0,1,false),0);
 return true;
}
#endif
