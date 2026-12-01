#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCustomPlayerPawn.h"
#include "MoonfallCustomPlayerAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/AnimSequence.h"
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
 TestFalse(TEXT("Prototype BlendSpace playback defaults disabled"),IsValid(Custom->ConfiguredPilotGroundBlendSpace.Get()));
 TestFalse(TEXT("Prototype falling playback defaults disabled"),IsValid(Custom->ConfiguredPilotFall.Get()));
 TestFalse(TEXT("Prototype swimming playback defaults disabled"),IsValid(Custom->ConfiguredPilotSwim.Get()));
 TestFalse(TEXT("Prototype startup defaults disabled"),Custom->bAutoStartPilotLocomotion);
 TestFalse(TEXT("Stock hero never selects pilot test saves"),Stock->UsesCustomPlayerPilotSaveSlot());
 TestFalse(TEXT("Custom native class defaults to normal custom campaign"),Custom->UsesCustomPlayerPilotSaveSlot());

 TestFalse(TEXT("Unpossessed CDO is not an active custom player"),Custom->HasCustomPlayerPhysique());
 float Upper=1.f,Core=1.f,Legs=1.f,Conditioning=1.f;
 TestFalse(TEXT("Stock hero does not expose an active animation physique"),
  Stock->GetPlayerPhysiquePresentation(Upper,Core,Legs,Conditioning));
 TestTrue(TEXT("Stock snapshot clears all outputs"),Upper==0.f&&Core==0.f&&Legs==0.f&&Conditioning==0.f);
 Upper=Core=Legs=Conditioning=1.f;
 TestFalse(TEXT("Unpossessed custom class does not expose an active animation physique"),
  Custom->GetPlayerPhysiquePresentation(Upper,Core,Legs,Conditioning));
 TestTrue(TEXT("Inactive custom snapshot clears all outputs"),Upper==0.f&&Core==0.f&&Legs==0.f&&Conditioning==0.f);
 const UMoonfallCustomPlayerAnimInstance* Anim=GetDefault<UMoonfallCustomPlayerAnimInstance>();
 if(!TestNotNull(TEXT("Optional custom animation parent"),Anim))return false;
 TestFalse(TEXT("Animation parent defaults inactive"),Anim->bCustomPhysiqueActive);
 TestTrue(TEXT("Animation parent defaults neutral"),
  Anim->PhysiqueUpperBody==0.f&&Anim->PhysiqueCore==0.f
  &&Anim->PhysiqueLegs==0.f&&Anim->PhysiqueConditioning==0.f);
 TestFalse(TEXT("Stock hero uses existing campaign slot policy"),Stock->UsesCustomPlayerSaveSlot());
 TestTrue(TEXT("Custom class opts in before possession"),Custom->UsesCustomPlayerSaveSlot());
 TestTrue(TEXT("Stock and custom saves are distinct"),Stock->MoonfallWorldSlot()!=Custom->MoonfallWorldSlot());
 TestTrue(TEXT("Custom slot remains dedicated during mastery preview"),
  MoonfallEquipmentLayout::bV19EditorPreview
   ?(Custom->MoonfallWorldSlot()==TEXT("MoonfallV19EditorCustomWorldV1")
     ||Custom->MoonfallWorldSlot()==TEXT("MoonfallV19EditorCustomMasteryWorldV1"))
   :(Custom->MoonfallWorldSlot()==TEXT("MoonfallCustomPlayerWorldV1")
     ||Custom->MoonfallWorldSlot()==TEXT("MoonfallCustomPlayerMasteryPreviewWorldV1")));
 return true;
}
#if MOONFALL_V19_EDITOR_PREVIEW
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallV19EditorIsolationTest,
 "Moonfall.Equipment.V19EditorIsolation",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FMoonfallV19EditorIsolationTest::RunTest(const FString& Parameters)
{
 const AMoonfallHeroPawn* Stock=GetDefault<AMoonfallHeroPawn>();
 const AMoonfallCustomPlayerPawn* Custom=GetDefault<AMoonfallCustomPlayerPawn>();
 if(!TestNotNull(TEXT("Stock pawn"),Stock)||!TestNotNull(TEXT("Custom pawn"),Custom))return false;
 TestTrue(TEXT("V19 editor mode is active"),MoonfallEquipmentLayout::bV19EditorPreview);
 TestEqual(TEXT("24 active positions"),MoonfallEquipmentLayout::ActiveSlotCount,24);
 TestTrue(TEXT("Stock slot is isolated"),Stock->MoonfallWorldSlot().StartsWith(TEXT("MoonfallV19Editor")));
 TestTrue(TEXT("Custom slot is isolated"),Custom->MoonfallWorldSlot().StartsWith(TEXT("MoonfallV19EditorCustom")));
 TestTrue(TEXT("Stock and custom preview slots differ"),Stock->MoonfallWorldSlot()!=Custom->MoonfallWorldSlot());
 return true;
}
#endif
#endif
