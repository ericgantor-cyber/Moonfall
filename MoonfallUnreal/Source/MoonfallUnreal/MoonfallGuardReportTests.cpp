#include "MoonfallGuardReportPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallGuardReportTest,"Moonfall.LivingWorld.GuardReportSelection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallGuardReportTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallGuardReports;
 const FCandidate Near{56,100,10},Far{75,1000000,60},Weak{40,100,60};
 TestTrue(TEXT("Nearby credible warning outranks distant warning"),Prefer(Near,Far,false));
 TestTrue(TEXT("Credibility outranks proximity alone"),Prefer(Far,Weak,false));
 TestTrue(TEXT("Nearer equal confidence report"),Prefer({75,100,10},{75,200,60},false));
 TestTrue(TEXT("Freshness breaks exact distance ties"),Prefer({75,100,60},{75,100,10},false));
 TestFalse(TEXT("Expired warning ignored"),Valid({75,100,0},false));
 TestFalse(TEXT("Forged rumor confidence rejected"),Valid({100,100,60},false));
 TestFalse(TEXT("NaN location distance rejected"),Valid({75,std::numeric_limits<double>::quiet_NaN(),60},false));
 TestFalse(TEXT("Infinite expiry rejected"),Valid({75,100,std::numeric_limits<double>::infinity()},false));
 TestTrue(TEXT("Watch boundary accepted"),Valid({75,3240000,60},false));
 TestFalse(TEXT("Beyond watch boundary rejected"),Valid({75,3240001,60},false));
 TestTrue(TEXT("Direct evidence outranks nearby witness report"),Prefer({100,1000000,10},{90,100,60},true));
 TestFalse(TEXT("Ordinary rumor cannot be crime evidence"),Valid({75,100,60},true));
 return true;
}
#endif
