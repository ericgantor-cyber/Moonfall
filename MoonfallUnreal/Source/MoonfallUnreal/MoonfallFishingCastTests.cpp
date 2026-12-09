#include "MoonfallFishingCastPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallFishingCastTest,"Moonfall.Traversal.FishingCastEligibility",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallFishingCastTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallFishingCastPolicy;
 const double NaN=std::numeric_limits<double>::quiet_NaN();
 TestTrue(TEXT("Same province remains eligible"),SameCastProvince(2,2));
 TestTrue(TEXT("Unassigned legacy water remains eligible"),SameCastProvince(-1,-1));
 TestFalse(TEXT("Retagged province cannot redirect catch"),SameCastProvince(2,3));
 TestFalse(TEXT("Lost province cannot redirect catch"),SameCastProvince(2,-1));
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
 TestTrue(TEXT("Replace invalid previous distance"),PreferSchool(10000,1,0,NaN,2,1));
 TestTrue(TEXT("Replace invalid previous school"),PreferSchool(10000,1,0,0,2,8));
 TestTrue(TEXT("First valid open-water candidate"),PreferOpenWater(4,10000,5,-1,0,0));
 TestTrue(TEXT("Forward cast beats nearer side cast"),PreferOpenWater(0,722500,5,1,10000,1));
 TestFalse(TEXT("Side cast cannot replace forward cast"),PreferOpenWater(1,10000,1,0,722500,5));
 TestTrue(TEXT("Closer cast wins at same angle"),PreferOpenWater(0,10000,5,0,40000,1));
 TestTrue(TEXT("Stable ordinary volume tie"),PreferOpenWater(0,10000,1,0,10000,2));
 TestFalse(TEXT("Identical ordinary candidate does not replace"),PreferOpenWater(0,10000,1,0,10000,1));
 TestFalse(TEXT("Invalid ordinary angle rejected"),PreferOpenWater(5,10000,1,-1,0,0));
 TestFalse(TEXT("Invalid ordinary distance rejected"),PreferOpenWater(0,NaN,1,-1,0,0));
 TestTrue(TEXT("Invalid previous ordinary candidate replaced"),PreferOpenWater(0,10000,1,0,NaN,2));
 MoonfallFishing::FSchoolStock Stock{};
 Stock.RecoverAt[0]=-1.0;
 TestEqual(TEXT("Invalid recovery stock not collectible"),Stock.Remaining(0,100),0);
 TestFalse(TEXT("Invalid recovery cannot be harvested"),Stock.Take(0,100));
 TestEqual(TEXT("Forecast excludes invalid stock"),MoonfallFishing::SchoolSupply(Stock,100).Ready,28);
 Stock.RecoverAt[0]=0.0;
 for(int I=0;I<MoonfallFishing::SchoolCapacity;++I)TestTrue(TEXT("Consume valid stock"),Stock.Take(0,100));
 TestFalse(TEXT("Depleted school remains closed"),Stock.Take(0,189.99));
 TestTrue(TEXT("School recovers exactly at deadline"),Stock.Take(0,190));
 TestEqual(TEXT("Old recovery timer cleared"),Stock.RecoverAt[0],0.0);
 TestEqual(TEXT("Replenished stock consumes one"),Stock.Remaining(0,190),3);
 using MoonfallFishing::EStage;
 MoonfallFishing::FSession Session{};
 TestTrue(TEXT("Start valid fishing"),Session.Start(10,2));
 TestFalse(TEXT("Early hook cannot catch"),Session.Hook(11));
 TestTrue(TEXT("Hook on bite boundary"),Session.Hook(12));
 TestFalse(TEXT("Reeling not yet complete"),Session.Advance(13,true));
 TestTrue(TEXT("Valid reel completes"),Session.Advance(13.5,true));
 TestFalse(TEXT("Completed reel never rewards twice"),Session.Advance(14,true));
 TestTrue(TEXT("Start next fishing session"),Session.Start(20,2));
 TestTrue(TEXT("Hook second cast"),Session.Hook(22));
 Session.Deadline=NaN;
 TestFalse(TEXT("Corrupt reel cannot award catch"),Session.Advance(24,true));
 TestTrue(TEXT("Corrupt session clears"),Session.Stage==EStage::Idle);
 TestTrue(TEXT("Start third session"),Session.Start(30,2));
 Session.HookWindow=-1;
 TestFalse(TEXT("Invalid bite window cannot hook"),Session.Hook(32));
 TestFalse(TEXT("Invalid bite window cannot award catch"),Session.Advance(32,true));
 TestTrue(TEXT("Invalid bite window clears"),Session.Stage==EStage::Idle);
 TestTrue(TEXT("Start delayed cast"),Session.Start(100,2));
 TestFalse(TEXT("Stale cast cannot hook"),Session.Hook(112));
 TestTrue(TEXT("Stale cast clears"),Session.Stage==EStage::Idle);
 TestTrue(TEXT("Start accessible delayed announcement"),Session.Start(120,2));
 TestFalse(TEXT("Ordinary hitch announces bite"),Session.Advance(123,true));
 TestEqual(TEXT("Full hook window retained"),Session.Deadline,133.0);
 TestFalse(TEXT("Expired input cancels immediately"),Session.Hook(133));
 TestTrue(TEXT("Expired bite clears"),Session.Stage==EStage::Idle);
 TestTrue(TEXT("Start forged reel fixture"),Session.Start(140,2));
 TestTrue(TEXT("Hook forged reel fixture"),Session.Hook(142));
 Session.Deadline=142.1;
 TestFalse(TEXT("Shortened reel cannot reward"),Session.Advance(143,true));
 TestTrue(TEXT("Malformed reel clears"),Session.Stage==EStage::Idle);
 return true;
}
#endif
