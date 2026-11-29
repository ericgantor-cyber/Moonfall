#include "MoonfallActorRigComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallActorRigCosmeticSafety,
 "Moonfall.Characters.RigCosmeticSafety",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallActorRigCosmeticSafety::RunTest(const FString& Parameters)
{
 UMoonfallActorRigComponent* Rig = NewObject<UMoonfallActorRigComponent>();
 UStaticMeshComponent* Cosmetic = NewObject<UStaticMeshComponent>();
 TestFalse(TEXT("Ownerless rig rejects null cosmetic"), Rig->AttachRigCosmetic(nullptr, FName(TEXT("hand_r"))));
 TestFalse(TEXT("Ownerless rig rejects unowned cosmetic"), Rig->AttachRigCosmetic(Cosmetic, FName(TEXT("hand_r"))));
 TestFalse(TEXT("Missing socket rejected"), Rig->AttachRigCosmetic(Cosmetic, NAME_None));
 TestFalse(TEXT("No rig cannot suspend cloth"), Rig->SetRigClothSuspended(true));
 TestFalse(TEXT("No rig cannot resume cloth"), Rig->SetRigClothSuspended(false));
 TestFalse(TEXT("Rejected cosmetic was not attached"), Cosmetic->GetAttachParent() != nullptr);
 TestFalse(TEXT("Ownerless rig cannot play presentation cue"), Rig->PlayPresentationCue(FName(TEXT("idle"))));
 TestFalse(TEXT("Zero playback rate rejected"), Rig->PlayPresentationCue(FName(TEXT("idle")), 0.f));
 TestFalse(TEXT("Excessive playback rate rejected"), Rig->PlayPresentationCue(FName(TEXT("idle")), 3.f));
 const FName Expression(TEXT("Concern"));
 TestFalse(TEXT("Unmapped expression rejected"), Rig->SetRigExpression(Expression, 0.5f));
 Rig->ExpressionMorphs.Add(Expression, FName(TEXT("BrowRaise")));
 TestFalse(TEXT("Mapped expression cannot target ownerless rig"), Rig->SetRigExpression(Expression, 0.5f));
 TestFalse(TEXT("Negative expression weight rejected"), Rig->SetRigExpression(Expression, -0.1f));
 TestFalse(TEXT("Expression weight above one rejected"), Rig->SetRigExpression(Expression, 1.1f));
 TestFalse(TEXT("Ownerless expression clear rejected"), Rig->ClearRigExpression(Expression));
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallActorRigMotionSampleTest,
 "Moonfall.Characters.RigMotionSample",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallActorRigMotionSampleTest::RunTest(const FString& Parameters)
{
 const FMoonfallRigMotionSample Idle = FMoonfallRigMotionSample::FromVelocity(FVector::ZeroVector, 0.0);
 TestTrue(TEXT("Idle input valid"), Idle.bValid);
 TestFalse(TEXT("Idle is stationary"), Idle.bMoving);
 const FMoonfallRigMotionSample Forward = FMoonfallRigMotionSample::FromVelocity(FVector(0, 120, 25), 90.0);
 TestTrue(TEXT("Rotated forward motion valid"), Forward.bValid && Forward.bMoving);
 TestTrue(TEXT("Yaw-relative forward"), Forward.LocalVelocity.Equals(FVector(120, 0, 25), 0.01));
 TestEqual(TEXT("Planar speed excludes vertical motion"), Forward.GroundSpeed, 120.f);
 const FMoonfallRigMotionSample Vertical = FMoonfallRigMotionSample::FromVelocity(FVector(0, 0, -200), 0.0);
 TestFalse(TEXT("Vertical-only motion is not planar locomotion"), Vertical.bMoving);
 TestFalse(TEXT("Tiny motion below deadzone"), FMoonfallRigMotionSample::FromVelocity(FVector(2, 0, 0), 0.0).bMoving);
 UMoonfallActorRigComponent* Rig = NewObject<UMoonfallActorRigComponent>();
 TestFalse(TEXT("Ownerless motion sample invalid"), Rig->GetRigMotionSample().bValid);
 return true;
}
#endif
