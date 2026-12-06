#include "MoonfallSocialContactPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallSocialContactTest,"Moonfall.LivingWorld.ObstructedSocialContact",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallSocialContactTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallSocialContact;
 TestTrue(TEXT("Blocked stationary contact deferred"),BlockedRecently(true,15,10,true,true));
 TestFalse(TEXT("Other listener remains eligible"),BlockedRecently(false,15,10,true,true));
 TestFalse(TEXT("Speaker movement permits retry"),BlockedRecently(true,15,10,false,true));
 TestFalse(TEXT("Listener movement permits retry"),BlockedRecently(true,15,10,true,false));
 TestFalse(TEXT("Exact cooldown expires"),BlockedRecently(true,130,10,true,true));
 TestFalse(TEXT("Clock rollback permits retry"),BlockedRecently(true,9,10,true,true));
 TestFalse(TEXT("Initial state not blocked"),BlockedRecently(true,0,-1,true,true));
 TestFalse(TEXT("Nonfinite timestamp never blocks"),BlockedRecently(true,10,std::numeric_limits<double>::quiet_NaN(),true,true));
 return true;
}
#endif
