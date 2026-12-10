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
 // Six distinct candidates in open road sections; repeat only after a
 // complete cycle. At edges, skip every candidate outside the province.
 for(int X=-20250;X<20250;X+=25)for(float V:{-100.f,0.f,100.f})for(bool bTurn:{false,true}){
  const int Region=MoonfallLivingSimulation::RegionFromWorldX(float(X));
  unsigned Expected=0,Seen=0;
  const float Offsets[]={600.f,-600.f,900.f,-900.f,1200.f,-1200.f};
  for(int I=0;I<6;++I)
   if(MoonfallLivingSimulation::RegionFromWorldX(float(X)+Offsets[I])==Region)Expected|=1u<<I;
  float Failed=0.f;
  for(int Attempt=0;Attempt<6;++Attempt){
   const float Direction=bTurn&&Attempt%2!=0?-V:V;
   const float Offset=ChooseRetryOffset(float(X),Direction,Failed);
   unsigned Bit=0;
   for(int I=0;I<6;++I)if(Offsets[I]==Offset)Bit=1u<<I;
   TestTrue(TEXT("Retry uses eligible offset"),Bit!=0&&(Expected&Bit)!=0);
   if(Seen==Expected)Seen=0;
   TestTrue(TEXT("Retry does not repeat before exhausting eligible offsets"),(Seen&Bit)==0);
   Seen|=Bit;Failed=Offset;
  }
 }
 TestEqual(TEXT("First westbound attempt stays ahead"),ChooseRetryOffset(1000,-100,0),-600.f);
 TestEqual(TEXT("First eastbound attempt stays ahead"),ChooseRetryOffset(1000,100,0),600.f);
 TestEqual(TEXT("Turning west cannot restart a blocked eastbound cycle"),ChooseRetryOffset(1000,-100,-600),900.f);
 TestEqual(TEXT("Invalid retry coordinate"),ChooseRetryOffset(20250,100,600),0.f);
 TestEqual(TEXT("Invalid retry velocity"),ChooseRetryOffset(0,std::numeric_limits<float>::quiet_NaN(),600),0.f);
 return true;
}
#endif
