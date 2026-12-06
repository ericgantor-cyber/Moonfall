#include "MoonfallOceanCycle.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallOceanCycleTest,"Moonfall.Traversal.OceanCyclePresentation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallOceanCycleTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallOceanCycle;
 TestEqual(TEXT("Starts calm"),At(0).Activity,0);
 TestEqual(TEXT("Calm remaining"),At(0).SecondsLeft,60);
 TestEqual(TEXT("No zero while phase is active"),At(59.999).SecondsLeft,1);
 TestEqual(TEXT("Migration boundary"),At(60).Activity,1);
 TestEqual(TEXT("Hunting boundary"),At(120).Activity,2);
 TestEqual(TEXT("Wrap boundary"),At(180).Activity,0);
 TestFalse(TEXT("Negative clock invalid"),At(-1).Valid);
 TestFalse(TEXT("NaN invalid"),At(std::numeric_limits<double>::quiet_NaN()).Valid);
 TestFalse(TEXT("Infinite clock invalid"),At(std::numeric_limits<double>::infinity()).Valid);
 for(int I=0;I<18000;++I) {
  const double Now=I/100.0;
  const auto S=At(Now);
  TestTrue(TEXT("Valid bounded cycle"),S.Valid&&S.SecondsLeft>=1&&S.SecondsLeft<=60);
  TestEqual(TEXT("Authoritative activity matches existing policy"),S.Activity,MoonfallOceanEvents::Activity(I/100));
  TestEqual(TEXT("Repeated cycle phase"),At(Now+180).Activity,S.Activity);
 }
 return true;
}
#endif
