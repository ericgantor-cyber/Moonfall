#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCustomPlayerPawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomPlayerOptInDefaultsTest,
 "Moonfall.Character.CustomPlayerOptInDefaults",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FMoonfallCustomPlayerOptInDefaultsTest::RunTest(const FString& Parameters)
{
 const AMoonfallHeroPawn* Stock=GetDefault<AMoonfallHeroPawn>();
 const AMoonfallCustomPlayerPawn* Custom=GetDefault<AMoonfallCustomPlayerPawn>();
 if(!TestNotNull(TEXT("Stock pawn class default"),Stock)
    ||!TestNotNull(TEXT("Custom pawn class default"),Custom)
    ||!TestNotNull(TEXT("Stock mesh component"),Stock->GetMesh())
    ||!TestNotNull(TEXT("Custom mesh component"),Custom->GetMesh()))return false;
 const FName ActorTag(TEXT("Moonfall.CustomPlayer")),BodyTag(TEXT("Moonfall.CustomPlayerBody"));
 TestFalse(TEXT("Stock hero is not opted in"),Stock->ActorHasTag(ActorTag));
 TestFalse(TEXT("Stock mesh is not opted in"),Stock->GetMesh()->ComponentHasTag(BodyTag));
 TestTrue(TEXT("Explicit custom class carries actor tag"),Custom->ActorHasTag(ActorTag));
 TestTrue(TEXT("Explicit custom class carries body tag"),Custom->GetMesh()->ComponentHasTag(BodyTag));
 TestFalse(TEXT("No automatic body asset assigned"),IsValid(Custom->ConfiguredCustomBody.Get()));
 TestFalse(TEXT("Unpossessed CDO is not an active custom player"),Custom->HasCustomPlayerPhysique());
 return true;
}
#endif
