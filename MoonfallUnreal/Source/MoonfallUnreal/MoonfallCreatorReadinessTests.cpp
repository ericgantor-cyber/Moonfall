#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorReadiness.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorReadinessTest,
 "Moonfall.Character.CreatorReadiness", EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorReadinessTest::RunTest(const FString& Parameters){
 using namespace MoonfallCreatorReadiness;
 TestEqual(TEXT("Missing channels"),Count(0,6),0);
 TestEqual(TEXT("All channels"),Count(63,6),6);
 TestEqual(TEXT("Partial channels"),Count(5,3),2);
 TestEqual(TEXT("Ignore excess bits"),Count(255,3),3);
 TestFalse(TEXT("Unavailable default skipped"),NeedsCommit(false,false,false));
 TestTrue(TEXT("Explicit supported none saved"),NeedsCommit(false,false,true));
 TestTrue(TEXT("Nonzero requires validation"),NeedsCommit(false,true,false));
 TestTrue(TEXT("Previously saved choice must validate"),NeedsCommit(true,false,false));
 return true;
}
#endif
