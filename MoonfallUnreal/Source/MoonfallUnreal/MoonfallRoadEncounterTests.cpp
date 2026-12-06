#include "MoonfallRoadEncounterPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallRoadEncounterTest,"Moonfall.LivingWorld.RoadEncounterPlacement",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallRoadEncounterTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallRoadEncounter;
 TestEqual(TEXT("Eastbound travel"),ChooseOffset(1000,100,0),600.f);
 TestEqual(TEXT("Blocked eastbound placement tries west"),ChooseOffset(1000,100,600),-600.f);
 TestEqual(TEXT("Westbound travel"),ChooseOffset(1000,-100,0),-600.f);
 TestEqual(TEXT("Blocked westbound placement tries east"),ChooseOffset(1000,-100,-600),600.f);
 TestEqual(TEXT("Province edge never crossed"),ChooseOffset(-20249,100,600),600.f);
 TestEqual(TEXT("Invalid position"),ChooseOffset(20250,100,0),0.f);
 TestEqual(TEXT("Invalid velocity"),ChooseOffset(0,std::numeric_limits<float>::quiet_NaN(),0),0.f);
 for(int X=-20250;X<20250;X+=25)for(float V:{-100.f,0.f,100.f})for(float Failed:{-600.f,0.f,600.f}){
  const float Offset=ChooseOffset(float(X),V,Failed);
  TestTrue(TEXT("Bounded offset"),Offset==600.f||Offset==-600.f);
  TestEqual(TEXT("No province crossing"),MoonfallLivingSimulation::RegionFromWorldX(float(X)+Offset),MoonfallLivingSimulation::RegionFromWorldX(float(X)));
 }
 return true;
}
#endif
