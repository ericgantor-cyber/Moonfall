#include "MoonfallRumorMemoryPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallRumorMemoryTest,"Moonfall.LivingWorld.RumorMemoryIntegrity",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallRumorMemoryTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallRumorMemory;
 TestTrue(TEXT("Fresh rumor"),Live(10,11));
 TestFalse(TEXT("Expired at exact boundary"),Live(10,10));
 TestFalse(TEXT("Invalid clock"),Live(-1,10));
 TestFalse(TEXT("NaN expiry"),Live(0,std::numeric_limits<double>::quiet_NaN()));
 TestFalse(TEXT("Infinite expiry"),Live(0,std::numeric_limits<double>::infinity()));
 TestTrue(TEXT("Verified eyewitness"),ValidRecord(100,0,true,false,true));
 TestTrue(TEXT("Authenticated guard report"),ValidRecord(90,1,false,true,true));
 TestFalse(TEXT("Crime cannot become gossip"),ValidRecord(75,1,false,false,true));
 TestFalse(TEXT("Forged direct witness"),ValidRecord(75,1,true,false,false));
 TestFalse(TEXT("Crime evidence cannot relay as gossip"),OrdinaryRelay(true,false,100,0));
 TestFalse(TEXT("Guard report cannot relay as gossip"),OrdinaryRelay(true,true,90,1));
 TestTrue(TEXT("First ordinary relay"),OrdinaryRelay(false,false,100,0));
 TestTrue(TEXT("Third ordinary relay"),OrdinaryRelay(false,false,56,2));
 TestFalse(TEXT("Fourth relay blocked"),OrdinaryRelay(false,false,42,3));
 TestFalse(TEXT("Too weak to relay"),OrdinaryRelay(false,false,25,1));
 return true;
}
#endif
