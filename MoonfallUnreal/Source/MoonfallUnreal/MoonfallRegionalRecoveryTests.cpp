#include "MoonfallRegionalRecoveryPolicy.h"
#include "MoonfallLivingSimulation.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallRegionalRecoveryTest,"Moonfall.LivingWorld.RegionalRecovery",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallRegionalRecoveryTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallRegionalRecovery;
 using namespace MoonfallLivingSimulation;
 TestEqual(TEXT("Immediate escalation"),Band(65,0),2);
 TestEqual(TEXT("High concern persists across boundary"),Band(64,2),2);
 TestEqual(TEXT("High concern releases"),Band(59,2),1);
 TestEqual(TEXT("Watch persists across boundary"),Band(34,1),1);
 TestEqual(TEXT("Calm resumes"),Band(29,1),0);
 TestEqual(TEXT("Unknown danger clears concern"),Band(-1,2),0);
 TestTrue(TEXT("Citizen remains near home during initial recovery"),
   RegionalRoutine(ERole::Citizen,EffectiveDanger(62,Band(62,2)),true)==ERegionalRoutine::ReturnHome);
 TestTrue(TEXT("Merchant remains available during concern"),
   RegionalRoutine(ERole::Merchant,EffectiveDanger(62,Band(62,2)),true)==ERegionalRoutine::CautiousWork);
 TestTrue(TEXT("Conversation suspends regional response"),
   RegionalRoutine(ERole::Citizen,EffectiveDanger(90,2),false)==ERegionalRoutine::Normal);
 for(int D=-1;D<=101;++D)for(int P=0;P<=2;++P){
  const int B=Band(D,P),E=EffectiveDanger(D,B);
  TestTrue(TEXT("Band bounded"),B>=0&&B<=2);
  if(D>=0&&D<=100)TestTrue(TEXT("Recovery never underestimates danger"),E>=D&&E<=100);
 }
 return true;
}
#endif
