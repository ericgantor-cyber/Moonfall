#include "MoonfallSupplyEscortPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallSupplyEscortTest,"Moonfall.LivingWorld.SupplyEscortValidation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallSupplyEscortTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallSupplyEscort;
 TestTrue(TEXT("Nearby on same level"),Nearby(122500,150));
 TestFalse(TEXT("Overhead player does not count"),Nearby(100,151));
 TestFalse(TEXT("Out of range"),Nearby(122501,0));
 TestTrue(TEXT("Meaningful forward travel"),ForwardStep(480,440,1600));
 TestFalse(TEXT("Stationary"),ForwardStep(480,480,0));
 TestFalse(TEXT("Backtracking does not count"),ForwardStep(440,480,1600));
 TestFalse(TEXT("Sideways only"),ForwardStep(480,480,1600));
 TestTrue(TEXT("Bounded road move"),CreditableMove(75.0*75.0,35));
 TestTrue(TEXT("Numerical tolerance"),CreditableMove(76.0*76.0,36));
 TestFalse(TEXT("Teleport cannot earn credit"),CreditableMove(10000,0));
 TestFalse(TEXT("Vertical teleport cannot earn credit"),CreditableMove(25,37));
 TestFalse(TEXT("Invalid movement cannot earn credit"),CreditableMove(std::numeric_limits<double>::quiet_NaN(),0));
 TestTrue(TEXT("Stationary arrival check is valid"),CreditableMove(0,0));
 TestTrue(TEXT("Verified position tolerance"),ContinuousPosition(1.0,-1.0));
 TestFalse(TEXT("Between-pulse lateral relocation"),ContinuousPosition(1.01,0));
 TestFalse(TEXT("Between-pulse vertical relocation"),ContinuousPosition(0,1.01));
 TestFalse(TEXT("Corrupt position"),ContinuousPosition(-1,0));
 TestFalse(TEXT("Nonfinite position"),ContinuousPosition(std::numeric_limits<double>::infinity(),0));
 TestEqual(TEXT("First stall"),RoadStallCount(0,false,false),1);
 TestTrue(TEXT("Second stall retries detour"),RetryRoadDetour(RoadStallCount(1,false,false)));
 TestFalse(TEXT("Third stall retries normal nav"),RetryRoadDetour(3));
 TestEqual(TEXT("Forward travel clears stalls"),RoadStallCount(7,true,false),0);
 TestEqual(TEXT("Arrival clears stalls"),RoadStallCount(7,false,true),0);
 TestEqual(TEXT("Counter is bounded"),RoadStallCount(63,false,false),63);
 TestEqual(TEXT("Corrupt counter resets"),RoadStallCount(-1,false,false),1);
 const auto Direct=RetreatGoal(100,0,0,0,1,0,0,6750,0);
 TestTrue(TEXT("Flee directly away"),Direct.Valid&&Direct.X==450);
 const auto Edge=RetreatGoal(6749,0,6649,0,1,0,0,6750,0);
 TestTrue(TEXT("Flee laterally at province edge"),Edge.Valid&&Edge.X<6750&&std::hypot(Edge.X-6649,Edge.Y)>100);
 const auto Alternate=RetreatGoal(100,0,0,0,1,0,0,6750,1);
 TestTrue(TEXT("Blocked retreat tries another bearing"),Alternate.Valid&&Alternate.Y>0);
 const auto Coincident=RetreatGoal(100,0,100,0,0,1,0,6750,0);
 TestTrue(TEXT("Use facing when attacker overlaps"),Coincident.Valid&&Coincident.Y==350);
 TestFalse(TEXT("Invalid bounds"),RetreatGoal(100,0,0,0,1,0,6750,0,0).Valid);
 TestFalse(TEXT("Invalid attacker"),RetreatGoal(100,0,std::numeric_limits<double>::quiet_NaN(),0,1,0,0,6750,0).Valid);
 for(int X=0;X<6750;X+=25)for(int Offset:{-200,0,200})for(int Retry=0;Retry<5;++Retry){
  const auto Goal=RetreatGoal(X,0,X+Offset,0,1,0,0,6750,Retry);
  TestTrue(TEXT("Bounded outward retreat"),Goal.Valid&&Goal.X>=0&&Goal.X<6750
      &&std::hypot(Goal.X-X-Offset,Goal.Y)>std::abs(Offset));
 }
 TestTrue(TEXT("Arrival within tolerance"),Arrived(40,150));
 TestFalse(TEXT("Wrong level"),Arrived(0,151));
 TestFalse(TEXT("Invalid destination distance"),Arrived(-1,0));
 TestTrue(TEXT("Offer before deadline"),Offer(20,41,221));
 TestFalse(TEXT("Insufficient time"),Offer(20,40,221));
 TestFalse(TEXT("Too close to destination"),Offer(20,41,220));
 TestEqual(TEXT("Halfway"),Progress(480,240),50);
 TestEqual(TEXT("No premature complete"),Progress(480,0),99);
 TestEqual(TEXT("No negative progress"),Progress(480,600),0);
 TestEqual(TEXT("Invalid progress"),Progress(480,std::numeric_limits<double>::quiet_NaN()),0);
 return true;
}
#endif
