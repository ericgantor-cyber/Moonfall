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
 return true;
}
#endif
