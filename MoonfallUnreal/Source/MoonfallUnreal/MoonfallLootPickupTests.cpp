#include "MoonfallLootPickupPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>
#include <algorithm>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallLootPickupOrderTest,"Moonfall.Inventory.NearestPickupOrder",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallLootPickupOrderTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallLootPickup;
 FOrder Drops[]={{62500,4},{100,9},{100,2},{1,8},{-1,1},{std::numeric_limits<double>::quiet_NaN(),0}};
 std::sort(Drops,Drops+6,Before);
 const unsigned Expected[]={8,2,9,4,0,1};
 for(int I=0;I<6;++I)TestEqual(TEXT("Deterministic pickup order"),Drops[I].Identity,Expected[I]);
 TestFalse(TEXT("Equal candidate never precedes itself"),Before(Drops[0],Drops[0]));
 TestFalse(TEXT("Beyond reach"),Valid({62501,3}));
 TestFalse(TEXT("Beyond vertical reach"),Valid({0,3,150.01}));
 TestFalse(TEXT("Invalid vertical position"),Valid({0,3,std::numeric_limits<double>::quiet_NaN()}));
 TestTrue(TEXT("Cylindrical edge stays eligible"),Valid({62500,3,-150}));
 TestTrue(TEXT("Same floor beats closer horizontal but higher drop"),Before({2500,9,0},{100,1,100}));
 TestTrue(TEXT("Equal physical distance uses stable identity"),Before({2500,2,0},{0,9,-50}));
 TestTrue(TEXT("Equal quality follows physical distance"),QualityBefore({2500,9,0},{3,20},{100,1,100},{3,20}));
 TestTrue(TEXT("Scarce bag still prioritizes rarity"),QualityBefore({100,1,100},{5,1},{2500,9,0},{3,20}));
 TestTrue(TEXT("Automatic scarce bag prioritizes quality"),PrioritizeQuality(true,1,3));
 TestFalse(TEXT("Manual pickup retains distance"),PrioritizeQuality(false,1,3));
 TestFalse(TEXT("Enough capacity retains distance"),PrioritizeQuality(true,3,3));
 TestTrue(TEXT("Legendary before common when scarce"),QualityBefore({500,1},{5,1},{100,2},{0,25}));
 TestTrue(TEXT("Tier breaks rarity tie"),QualityBefore({500,1},{3,20},{100,2},{3,10}));
 TestTrue(TEXT("Distance breaks equal quality tie"),QualityBefore({100,2},{3,20},{500,1},{3,20}));
 TestFalse(TEXT("Out of range never wins on quality"),QualityBefore({62501,1},{5,25},{100,2},{0,1}));
 double DistanceSq=-1.0;
 TestTrue(TEXT("Exact horizontal and vertical limit"),TryReachDistance(150,200,-150,DistanceSq));
 TestEqual(TEXT("Squared range"),DistanceSq,62500.0);
 TestFalse(TEXT("Diagonal outside circular reach"),TryReachDistance(200,200,0,DistanceSq));
 TestFalse(TEXT("Different floor"),TryReachDistance(0,0,150.01,DistanceSq));
 TestFalse(TEXT("Negative vertical overflow"),TryReachDistance(0,0,-150.01,DistanceSq));
 TestFalse(TEXT("Nonfinite horizontal"),TryReachDistance(std::numeric_limits<double>::infinity(),0,0,DistanceSq));
 TestFalse(TEXT("Nonfinite vertical"),TryReachDistance(0,0,std::numeric_limits<double>::quiet_NaN(),DistanceSq));
 TestFalse(TEXT("Extreme finite coordinates"),TryReachDistance(std::numeric_limits<double>::max(),0,0,DistanceSq));
 TestEqual(TEXT("Rejected positions preserve output"),DistanceSq,62500.0);
 TestTrue(TEXT("Coincident loot"),TryReachDistance(0,0,0,DistanceSq));
 TestEqual(TEXT("Zero distance"),DistanceSq,0.0);
 return true;
}
#endif
