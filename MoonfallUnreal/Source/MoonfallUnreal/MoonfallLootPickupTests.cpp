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
 return true;
}
#endif
