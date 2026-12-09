#include "MoonfallVoiceDialoguePolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallVoiceDialogueTest,"Moonfall.Accessibility.VoiceDialogueTopics",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallVoiceDialogueTest::RunTest(const FString& Parameters){
 using namespace MoonfallVoiceDialogue;
 TestTrue(TEXT("Mic toggle hit"),HitButton(ButtonLeft+1,ButtonTop+1));
 TestFalse(TEXT("Mic toggle excludes dialogue rows"),HitButton(ButtonLeft+1,100));
 TestTrue(TEXT("Case-insensitive greeting"),Topic("Hello there!")==ETopic::Greeting);
 TestTrue(TEXT("Natural news question"),Topic("Have you heard any rumours?")==ETopic::News);
 TestTrue(TEXT("Read-only quest topic"),Topic("What quests are available?")==ETopic::Quest);
 TestTrue(TEXT("Current activity topic"),Topic("What are you doing today?")==ETopic::Work);
 TestTrue(TEXT("Trust topic"),Topic("Do you trust me?")==ETopic::Trust);
 TestTrue(TEXT("Goodbye topic"),Topic("Farewell.")==ETopic::Farewell);
 TestTrue(TEXT("No substring commands"),Topic("highlight network")==ETopic::Unknown);
 TestTrue(TEXT("Unrecognized command is not executed"),Topic("buy sell accept delete")==ETopic::Unknown);
 TestTrue(TEXT("Empty phrase rejected"),Topic("")==ETopic::Unknown);
 TestTrue(TEXT("Topic precedence"),Topic("Hello, any news?")==ETopic::News);
 TestTrue(TEXT("Identity question"),Topic("What is your name?")==ETopic::Identity);
 TestTrue(TEXT("Settlement question"),Topic("Where is your home?")==ETopic::Place);
 TestTrue(TEXT("Emotional question"),Topic("How are you feeling?")==ETopic::Mood);
 TestTrue(TEXT("Polite acknowledgment"),Topic("Thanks for your help")==ETopic::Thanks);
 TestTrue(TEXT("Repeat response"),Topic("Say that again")==ETopic::Repeat);
 TestTrue(TEXT("Follow-up question"),Topic("Tell me more")==ETopic::FollowUp);
 FConversation Conversation;
 TestTrue(TEXT("No invented prior topic"),Conversation.Resolve(ETopic::FollowUp)==ETopic::Unknown);
 Conversation.Record(ETopic::Quest);
 Conversation.Record(ETopic::Thanks);
 TestTrue(TEXT("Thanks preserves topic"),Conversation.Resolve(ETopic::FollowUp)==ETopic::Quest);
 Conversation.Record(ETopic::Greeting);
 Conversation.Record(ETopic::Help);
 Conversation.Record(ETopic::Unknown);
 TestTrue(TEXT("Small talk and unknown input preserve substantive topic"),Conversation.Resolve(ETopic::FollowUp)==ETopic::Quest);
 TestTrue(TEXT("Natural social question"),Topic("How have you been?")==ETopic::Mood);
 TestTrue(TEXT("Natural continued conversation"),Topic("Please continue")==ETopic::FollowUp);
 TestTrue(TEXT("Numeric suffix cannot stop microphone"),Control("Stop listening 2")==ETopic::Unknown);
 TestTrue(TEXT("Symbol suffix cannot save memory"),Control("Remember this conversation +")==ETopic::Unknown);

 Conversation.Record(ETopic::News);
 TestTrue(TEXT("New topic replaces previous"),Conversation.Resolve(ETopic::FollowUp)==ETopic::News);
 Conversation={};
 TestTrue(TEXT("Conversation reset removes context"),Conversation.Last==ETopic::Unknown&&Conversation.Turns==0);
 TestEqual(TEXT("No installed voices"),VoiceSlot(19,0),0u);
 TestEqual(TEXT("Stable installed voice selection"),VoiceSlot(19,3),1u);
 for(unsigned I=0;I<100;++I)for(int Mood=0;Mood<8;++Mood)
  TestTrue(TEXT("Bounded emotional voice rate"),VoiceRate(I,Mood)>=-2&&VoiceRate(I,Mood)<=2);
 TestTrue(TEXT("Recall request"),Topic("Do you remember me?")==ETopic::Recall);
 TestTrue(TEXT("Forget takes precedence"),Topic("Forget our quest conversation")==ETopic::Forget);
 FRecall A,B;
 A.Observe(ETopic::Quest);
 TestTrue(TEXT("Distinct resident memories"),A.Last==ETopic::Quest&&B.Last==ETopic::Unknown);
 A.Observe(ETopic::Thanks);A.Observe(ETopic::Recall);
 TestTrue(TEXT("Non-substantive topics do not replace recall"),A.Last==ETopic::Quest&&A.Visits==1);
 A.Observe(ETopic::News);
 TestTrue(TEXT("New topic updates recall"),A.Last==ETopic::News&&A.Visits==2);
 for(int I=0;I<1100;++I)A.Observe(ETopic::Work);
 TestEqual(TEXT("Recall count saturates"),A.Visits,1000u);
 A={};
 TestTrue(TEXT("Forget resets summary"),A.Last==ETopic::Unknown&&A.Visits==0);
 TestTrue(TEXT("Explicit mic stop"),Topic("STOP LISTENING!")==ETopic::Farewell);
 TestTrue(TEXT("Do not stop for mentioned goodbye"),Topic("I heard someone say goodbye")!=ETopic::Farewell);
 TestTrue(TEXT("Negated forget is not deletion"),Topic("Do not forget our quest")!=ETopic::Forget);
 TestTrue(TEXT("Explicit forget remains supported"),Topic("Forget our conversation.")==ETopic::Forget);
 TestTrue(TEXT("Help is read only"),Topic("What can I ask?")==ETopic::Help);
 TestFalse(TEXT("Playback valid before timeout"),PlaybackExpired(69.9,10.0));
 TestTrue(TEXT("Playback watchdog deadline"),PlaybackExpired(70.0,10.0));
 TestTrue(TEXT("Playback clock reversal fails closed"),PlaybackExpired(9.0,10.0));
 TestFalse(TEXT("Do not rearm with old events"),CanRearm(11.0,10.0,false));
 TestFalse(TEXT("Wait for audio tail"),CanRearm(10.1,10.0,true));
 TestTrue(TEXT("Rearm after clean tail"),CanRearm(10.25,10.0,true));
 TestTrue(TEXT("Explicit topic save"),Topic("Remember this conversation")==ETopic::SaveRecall);
 TestTrue(TEXT("Negated topic save rejected"),Topic("Do not remember this conversation")!=ETopic::SaveRecall);
 for(int Code=1;Code<=7;++Code)TestEqual(TEXT("Durable topic code round trip"),SavedTopic(LoadTopic(Code)),Code);
 TestTrue(TEXT("Invalid durable topic ignored"),LoadTopic(8)==ETopic::Unknown);
 TestTrue(TEXT("Generated follow-up routed to model"),UseAI(ETopic::FollowUp,ETopic::News,true));
 TestFalse(TEXT("Native topic follow-up stays native"),UseAI(ETopic::FollowUp,ETopic::News,false));
 TestFalse(TEXT("Forget never reaches model"),UseAI(ETopic::Forget,ETopic::Forget,true));
 TestFalse(TEXT("Quest remains authoritative"),UseAI(ETopic::Quest,ETopic::Quest,true));
 TestEqual(TEXT("Bounded three-turn eviction"),AIHistoryDrop(3),1u);
 TestFalse(TEXT("Oversize history text rejected"),ValidAITextSize(513));
 TestTrue(TEXT("Canonical god question"),DivineQuestion("What about Nyra?").Relative==2);
 TestTrue(TEXT("Spoken Z alias"),DivineQuestion("Do you know Zee?").Relative==1);
 TestTrue(TEXT("Family overview"),DivineQuestion("Tell me about your family").Kind==EDivineQuestion::Family);
 TestTrue(TEXT("Loss question"),DivineQuestion("Who has fallen?").Kind==EDivineQuestion::Loss);
 TestTrue(TEXT("Unrelated name substring ignored"),DivineQuestion("What is freedom?").Kind==EDivineQuestion::None);
 return true;
}
#endif
