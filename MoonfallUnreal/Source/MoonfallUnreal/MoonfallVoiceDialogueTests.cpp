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
 return true;
}
#endif
