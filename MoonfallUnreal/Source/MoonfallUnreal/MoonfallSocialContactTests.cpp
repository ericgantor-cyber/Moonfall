#include "MoonfallSocialContactPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallSocialContactTest,"Moonfall.LivingWorld.ObstructedSocialContact",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallSocialContactTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallSocialContact;
 TestTrue(TEXT("Blocked stationary contact deferred"),BlockedRecently(true,15,10,true,true));
 TestFalse(TEXT("Other listener remains eligible"),BlockedRecently(false,15,10,true,true));
 TestFalse(TEXT("Speaker movement permits retry"),BlockedRecently(true,15,10,false,true));
 TestFalse(TEXT("Listener movement permits retry"),BlockedRecently(true,15,10,true,false));
 TestFalse(TEXT("Exact cooldown expires"),BlockedRecently(true,130,10,true,true));
 TestFalse(TEXT("Clock rollback permits retry"),BlockedRecently(true,9,10,true,true));
 TestFalse(TEXT("Initial state not blocked"),BlockedRecently(true,0,-1,true,true));
 TestFalse(TEXT("Nonfinite timestamp never blocks"),BlockedRecently(true,10,std::numeric_limits<double>::quiet_NaN(),true,true));
 TestEqual(TEXT("Empty resident rotation"),NextSpeaker(0,0),0);
 TestEqual(TEXT("Invalid cursor recovers"),SpeakerIndex(-7,5),0);
 TestEqual(TEXT("Changed resident count normalizes cursor"),SpeakerIndex(7,3),1);
 TestEqual(TEXT("Ordinary rotation wraps at actual resident count"),NextSpeaker(4,5),0);
 for(int Count=2;Count<=17;++Count){
  int Cursor=0;unsigned Phase=0;int Visits[17]{};
  // Every fourth pulse has an urgent messenger, so ordinary rotation
  // must still reach each resident exactly three times over four pulse cycles.
  for(int Pulse=0;Pulse<Count*4;++Pulse){
   if(!PriorityPulse(Phase)){++Visits[Cursor];Cursor=NextSpeaker(Cursor,Count);}
   Phase=NextPulse(Phase);
  }
  for(int I=0;I<Count;++I)TestEqual(TEXT("Priority cannot starve ordinary resident"),Visits[I],3);
 }
 TestTrue(TEXT("Priority cadence begins on first pulse"),PriorityPulse(0));
 TestFalse(TEXT("Second pulse ordinary"),PriorityPulse(1));
 TestEqual(TEXT("Cadence wraps independently"),NextPulse(3),0u);
 double Times[ObstructionSlots]={10,20,30,-1};
 bool Same[ObstructionSlots]={false,false,false,false};
 TestEqual(TEXT("Fill empty slot"),ObstructionSlot(Times,Same,40),3);
 Times[3]=40;
 TestEqual(TEXT("Evict oldest full slot"),ObstructionSlot(Times,Same,50),0);
 Same[2]=true;
 TestEqual(TEXT("Refresh existing listener"),ObstructionSlot(Times,Same,50),2);
 Same[2]=false;
 TestEqual(TEXT("Exact expiry permits slot reuse"),ObstructionSlot(Times,Same,130),0);
 TestEqual(TEXT("Clock rollback permits slot reuse"),ObstructionSlot(Times,Same,5),0);
 TestEqual(TEXT("Invalid clock rejects mutation"),ObstructionSlot(Times,Same,std::numeric_limits<double>::infinity()),-1);
 return true;
}
#endif
