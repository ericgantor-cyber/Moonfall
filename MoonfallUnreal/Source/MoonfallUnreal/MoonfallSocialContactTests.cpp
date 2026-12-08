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
 double Times[ObstructionSlots]={10,20,30,-1};
 bool Same[ObstructionSlots]={false,false,false,false};
 TestEqual(TEXT("Fill empty slot"),ObstructionSlot(Times,Same,40),3);
 Times[3]=40;
 TestEqual(TEXT("Evict oldest full slot"),ObstructionSlot(Times,Same,50),0);
 Same[2]=true;
 TestEqual(TEXT("Refresh existing listener"),ObstructionSlot(Times,Same,50),2);
 Same[2]=false;
 TestEqual(TEXT("Exact expiry permits slot reuse"),ObstructionSlot(Times,Same,130),0);
 TestEqual(TEXT("Clock rollback permits slot reuse"),ObstructionSlot(Times,Same,5),0);
 TestEqual(TEXT("Invalid clock rejects mutation"),ObstructionSlot(Times,Same,std::numeric_limits<double>::infinity()),-1);
 return true;
}
#endif
