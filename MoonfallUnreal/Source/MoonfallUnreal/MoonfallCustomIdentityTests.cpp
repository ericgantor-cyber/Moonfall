#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallHeroPawn.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomIdentityValidationTest,
 "Moonfall.Character.CustomIdentityValidation",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FMoonfallCustomIdentityValidationTest::RunTest(const FString& Parameters)
{
 const auto Valid=[](const FString& A,const FString& B,int32 C){
  return AMoonfallHeroPawn::ValidCustomPlayerIdentity(A,B,C);
 };
 TestTrue(TEXT("Legacy empty identity"),Valid(TEXT(""),TEXT(""),0));
 TestTrue(TEXT("Name without surname"),Valid(TEXT("Nymer"),TEXT(""),0));
 TestTrue(TEXT("Compound names"),Valid(TEXT("Ari-Lynn"),TEXT("O'Vale"),5));
 TestFalse(TEXT("Surname alone"),Valid(TEXT(""),TEXT("Vale"),0));
 TestFalse(TEXT("Background alone"),Valid(TEXT(""),TEXT(""),1));
 TestFalse(TEXT("Invalid background"),Valid(TEXT("Ari"),TEXT("Vale"),6));
 TestFalse(TEXT("Leading separator"),Valid(TEXT("-Ari"),TEXT(""),0));
 TestFalse(TEXT("Repeated separators"),Valid(TEXT("Ari--Lynn"),TEXT(""),0));
 TestFalse(TEXT("Control characters"),Valid(TEXT("Ari\nLynn"),TEXT(""),0));
 TestFalse(TEXT("Name exceeds bound"),Valid(FString::ChrN(33,TEXT('A')),TEXT(""),0));
 return true;
}
#endif
