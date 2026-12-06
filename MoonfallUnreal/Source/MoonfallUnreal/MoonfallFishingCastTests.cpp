#include "MoonfallFishingCastPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallFishingCastTest,"Moonfall.Traversal.FishingCastEligibility",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallFishingCastTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallFishingCastPolicy;
 const double NaN=std::numeric_limits<double>::quiet_NaN();
 TestTrue(TEXT("Eye at surface"),BankHeight(0,0));
 TestTrue(TEXT("Upper bank height"),BankHeight(300,0));
 TestFalse(TEXT("Too high"),BankHeight(301,0));
 TestFalse(TEXT("Below surface"),BankHeight(-1,0));
 TestFalse(TEXT("Invalid bank"),BankHeight(NaN,0));
 TestTrue(TEXT("Exact cast cone edge"),SchoolCandidate(10000,850,0.76));
 TestFalse(TEXT("Outside cast cone"),SchoolCandidate(10000,850,0.75));
 TestFalse(TEXT("School behind player"),SchoolCandidate(10000,850,-1));
 TestFalse(TEXT("Too close"),SchoolCandidate(9999,850,1));
 TestTrue(TEXT("Maximum cast reach"),SchoolCandidate(722500,850,1));
 TestFalse(TEXT("Outside cast reach"),SchoolCandidate(722501,850,1));
 TestFalse(TEXT("Invalid facing"),SchoolCandidate(10000,850,NaN));
 TestTrue(TEXT("First valid school"),PreferSchool(10000,1,0,0,0,-1));
 TestTrue(TEXT("Closer school preferred"),PreferSchool(10000,3,2,20000,1,0));
 TestFalse(TEXT("Farther school rejected"),PreferSchool(20000,1,0,10000,3,2));
 TestTrue(TEXT("Stable volume tie"),PreferSchool(10000,1,7,10000,2,0));
 TestTrue(TEXT("Stable school tie"),PreferSchool(10000,1,0,10000,1,7));
 TestFalse(TEXT("Invalid school rejected"),PreferSchool(10000,1,8,0,0,-1));
 return true;
}
#endif
