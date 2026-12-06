#include "MoonfallProfessionProgress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallProfessionProgressTest,"Moonfall.Traversal.ProfessionRankProgress",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallProfessionProgressTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallProfessionProgress;
 for(int Id=0;Id<TrackCount;++Id) {
  for(int Count=-1;Count<=100;++Count) {
   const auto P=Progress(Id,Count);
   const int Rank=Id==0?MoonfallFishing::Rank(Count):MoonfallOceanGathering::GatheringRank(Count);
   TestEqual(TEXT("Display follows gameplay rank"),P.Rank,Rank);
   TestTrue(TEXT("Progress fraction bounded"),P.Fraction()>=0.f&&P.Fraction()<=1.f);
   TestTrue(TEXT("Progress counters bounded"),P.WithinRank>=0&&P.WithinRank<=P.Required);
   if(!P.Maxed()) {
    TestTrue(TEXT("Positive next rank distance"),P.Remaining>0);
    TestEqual(TEXT("Next rank threshold"),Progress(Id,FMath::Max(0,Count)+P.Remaining).Rank,P.Rank+1);
   } else TestEqual(TEXT("Max rank has no next threshold"),P.Remaining,0);
  }
  TestTrue(TEXT("Large lifetime action counts cap safely"),Progress(Id,std::numeric_limits<int>::max()).Maxed());
 }
 TestEqual(TEXT("Invalid track does not show earned ranks"),Progress(-1,100).Rank,1);
 TestEqual(TEXT("Fish progress resets on rank-up"),Progress(0,6).WithinRank,0);
 TestEqual(TEXT("Craft progress resets on rank-up"),Progress(3,8).WithinRank,0);
 return true;
}
#endif
