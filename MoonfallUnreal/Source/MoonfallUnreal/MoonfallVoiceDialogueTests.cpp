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
 return true;
}
#endif
