#include "MoonfallActorRigComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallEnemy.h"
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
 TestFalse(TEXT("Missing presentation cue ID rejected"), Rig->PlayPresentationCue(NAME_None));
 TestFalse(TEXT("Missing cosmetic cue query rejected"), Rig->HasPresentationCue(NAME_None));
 TestFalse(TEXT("Ownerless cosmetic cue query rejected"), Rig->HasPresentationCue(FName(TEXT("idle"))));
 TestFalse(TEXT("Ownerless cosmetic stop rejected"), Rig->StopPresentationCue(FName(TEXT("idle"))));
 TestFalse(TEXT("Negative blend rejected"), Rig->StopPresentationCue(FName(TEXT("idle")), -1.f));
 TestFalse(TEXT("Zero playback rate rejected"), Rig->PlayPresentationCue(FName(TEXT("idle")), 0.f));
 TestFalse(TEXT("Excessive playback rate rejected"), Rig->PlayPresentationCue(FName(TEXT("idle")), 3.f));
 const FName Expression(TEXT("Concern"));
 TestFalse(TEXT("Unmapped expression rejected"), Rig->SetRigExpression(Expression, 0.5f));
 Rig->ExpressionMorphs.Add(Expression, FName(TEXT("BrowRaise")));
 TestFalse(TEXT("Mapped expression cannot target ownerless rig"), Rig->SetRigExpression(Expression, 0.5f));
 TestFalse(TEXT("Negative expression weight rejected"), Rig->SetRigExpression(Expression, -0.1f));
 TestFalse(TEXT("Expression weight above one rejected"), Rig->SetRigExpression(Expression, 1.1f));
 TestFalse(TEXT("Ownerless expression clear rejected"), Rig->ClearRigExpression(Expression));
 Rig->ExpressionMorphs.Add(FName(TEXT("Surprise")), FName(TEXT("BrowRaise")));
 TestFalse(TEXT("Ambiguous facial expression rejected"), Rig->SetRigExpression(Expression, 0.5f));
 const FName Wetness(TEXT("Wetness"));
 TestFalse(TEXT("Unmapped material control rejected"), Rig->SetRigMaterialScalar(Wetness, 0.5f));
 FMoonfallRigMaterialBinding Binding;
 Binding.Parameter = Wetness;
 Rig->MaterialScalars.Add(Wetness, Binding);
 TestFalse(TEXT("Invalid material slot rejected"), Rig->SetRigMaterialScalar(Wetness, 0.5f));
 Binding.MaterialSlot = 0;
 Rig->MaterialScalars.Add(Wetness, Binding);
 TestFalse(TEXT("Ownerless material control rejected"), Rig->SetRigMaterialScalar(Wetness, 0.5f));
 TestFalse(TEXT("Negative scalar rejected"), Rig->SetRigMaterialScalar(Wetness, -0.1f));
 TestFalse(TEXT("Excess scalar rejected"), Rig->SetRigMaterialScalar(Wetness, 1.1f));
 TestFalse(TEXT("Ownerless material restore rejected"), Rig->RestoreRigMaterialSlot(0));
 TestFalse(TEXT("Negative material slot restore rejected"), Rig->RestoreRigMaterialSlot(-1));
 TestFalse(TEXT("Ownerless mesh swap preparation rejected"), Rig->PrepareRigForAssetChange());
 Rig->MaterialScalars.Add(FName(TEXT("DuplicateWetness")), Binding);
 TestFalse(TEXT("Ambiguous material target rejected"), Rig->SetRigMaterialScalar(Wetness, 0.5f));
 TestFalse(TEXT("Ownerless combat cue query rejected"), Rig->HasRigCue(FName(TEXT("Attack"))));
 TestFalse(TEXT("Ownerless combat stop rejected"), Rig->StopRigCue(FName(TEXT("Attack"))));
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallActorRigLookSampleTest,
 "Moonfall.Characters.RigLookSample",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallActorRigLookSampleTest::RunTest(const FString& Parameters)
{
 const FMoonfallRigLookSample Forward = FMoonfallRigLookSample::FromDirection(FVector(0, 100, 0), 90.0, 65.f, 35.f);
 TestTrue(TEXT("Actor-relative forward gaze valid"), Forward.bValid && Forward.bWithinLimits);
 TestTrue(TEXT("Forward gaze has zero yaw"), FMath::IsNearlyZero(Forward.Yaw, 0.01f));
 const FMoonfallRigLookSample Side = FMoonfallRigLookSample::FromDirection(FVector(0, 100, 0), 0.0, 65.f, 35.f);
 TestTrue(TEXT("Side gaze bounded"), Side.bValid && !Side.bWithinLimits);
 TestEqual(TEXT("Side yaw clamped"), Side.Yaw, 65.f);
 const FMoonfallRigLookSample Above = FMoonfallRigLookSample::FromDirection(FVector(0, 0, 100), 0.0, 65.f, 35.f);
 TestEqual(TEXT("Vertical gaze pitch clamped"), Above.Pitch, 35.f);
 TestFalse(TEXT("Zero direction rejected"), FMoonfallRigLookSample::FromDirection(FVector::ZeroVector, 0.0, 65.f, 35.f).bValid);
 TestFalse(TEXT("Invalid angle limit rejected"), FMoonfallRigLookSample::FromDirection(FVector::ForwardVector, 0.0, 100.f, 35.f).bValid);
 UMoonfallActorRigComponent* Rig = NewObject<UMoonfallActorRigComponent>();
 TestFalse(TEXT("Ownerless gaze rejected"), Rig->GetRigLookSample(FVector::ForwardVector).bValid);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallRigVisualTierTest,
 "Moonfall.Characters.RigVisualTier",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallRigVisualTierTest::RunTest(const FString& Parameters)
{
 using Tier = EMoonfallRigVisualTier;
 auto Choose = &UMoonfallActorRigComponent::ChooseVisualTier;
 TestTrue(TEXT("Near actor full"), Choose(1000.f, Tier::Full, false) == Tier::Full);
 TestTrue(TEXT("Reduced threshold"), Choose(2300.f, Tier::Full, false) == Tier::Reduced);
 TestTrue(TEXT("Hysteresis retains reduced"), Choose(2000.f, Tier::Reduced, false) == Tier::Reduced);
 TestTrue(TEXT("Hysteresis retains full"), Choose(2000.f, Tier::Full, false) == Tier::Full);
 TestTrue(TEXT("Far actor minimal"), Choose(5500.f, Tier::Full, false) == Tier::Minimal);
 TestTrue(TEXT("Minimal retained above exit threshold"), Choose(5000.f, Tier::Minimal, false) == Tier::Minimal);
 TestTrue(TEXT("Minimal exit threshold"), Choose(4500.f, Tier::Minimal, false) == Tier::Reduced);
 TestTrue(TEXT("Near teleport restores full"), Choose(500.f, Tier::Minimal, false) == Tier::Full);
 TestTrue(TEXT("Important character retains full"), Choose(10000.f, Tier::Minimal, true) == Tier::Full);
 TestTrue(TEXT("Invalid distance retains full"), Choose(-1.f, Tier::Minimal, false) == Tier::Full);
 auto ChooseSquared = &UMoonfallActorRigComponent::ChooseVisualTierSquared;
 const float Distances[] = {0.f, 1699.f, 1700.f, 1701.f, 2299.f, 2300.f, 2301.f,
                            4499.f, 4500.f, 4501.f, 5499.f, 5500.f, 5501.f, 10000.f};
 const Tier Tiers[] = {Tier::Full, Tier::Reduced, Tier::Minimal};
 for (Tier Previous : Tiers)
  for (float Distance : Distances)
   TestTrue(TEXT("Squared-distance policy matches public distance API"),
      ChooseSquared(FMath::Square(static_cast<double>(Distance)), Previous, false) == Choose(Distance, Previous, false));
 TestTrue(TEXT("Squared invalid distance retains full"), ChooseSquared(-1.0, Tier::Minimal, false) == Tier::Full);
 TestTrue(TEXT("Squared priority overrides distance"), ChooseSquared(100000000.0, Tier::Minimal, true) == Tier::Full);
 UMoonfallActorRigComponent* Rig = NewObject<UMoonfallActorRigComponent>();
 TestFalse(TEXT("Ownerless tier mutation rejected"), Rig->SetRigVisualTier(Tier::Minimal));
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallResidentRigIntegrationTest,
 "Moonfall.Characters.ResidentRigIntegration",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallResidentRigIntegrationTest::RunTest(const FString& Parameters)
{
 const AMoonfallWorldNPC* NPC = GetDefault<AMoonfallWorldNPC>();
 if (!TestNotNull(TEXT("Resident class defaults"), NPC)) return false;
 const UMoonfallActorRigComponent* Rig = NPC->CharacterRig.Get();
 if (!TestNotNull(TEXT("Resident has presentation rig"), Rig)) return false;
 TestFalse(TEXT("Resident rig never ticks"), Rig->PrimaryComponentTick.bCanEverTick);
 TestTrue(TEXT("Native defaults do not assign arbitrary animations"), Rig->PresentationCues.IsEmpty());
 TestTrue(TEXT("Default visual budget is full"), Rig->VisualTier == EMoonfallRigVisualTier::Full);
 TestTrue(TEXT("Existing body remains root"), NPC->GetRootComponent() == NPC->Body);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCombatActorRigIntegrationTest,
 "Moonfall.Characters.CombatActorRigIntegration",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallCombatActorRigIntegrationTest::RunTest(const FString& Parameters)
{
 const AMoonfallHeroPawn* Hero = GetDefault<AMoonfallHeroPawn>();
 const AMoonfallEnemy* Enemy = GetDefault<AMoonfallEnemy>();
 if (!TestNotNull(TEXT("Hero defaults"), Hero) || !TestNotNull(TEXT("Enemy defaults"), Enemy)) return false;
 const UMoonfallActorRigComponent* HeroRig = Hero->CharacterRig.Get();
 const UMoonfallActorRigComponent* EnemyRig = Enemy->CharacterRig.Get();
 if (!TestNotNull(TEXT("Hero has shared rig"), HeroRig) || !TestNotNull(TEXT("Enemy has shared rig"), EnemyRig)) return false;
 TestFalse(TEXT("Hero rig never ticks"), HeroRig->PrimaryComponentTick.bCanEverTick);
 TestFalse(TEXT("Enemy rig never ticks"), EnemyRig->PrimaryComponentTick.bCanEverTick);
 TestTrue(TEXT("Hero starts full fidelity"), HeroRig->VisualTier == EMoonfallRigVisualTier::Full);
 TestTrue(TEXT("Enemy starts full fidelity"), EnemyRig->VisualTier == EMoonfallRigVisualTier::Full);
 TestTrue(TEXT("No default cosmetic combat montage"), HeroRig->PresentationCues.IsEmpty() && EnemyRig->PresentationCues.IsEmpty());
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallEquipmentVisualSafetyTest,
 "Moonfall.Characters.EquipmentVisualSafety",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallEquipmentVisualSafetyTest::RunTest(const FString& Parameters)
{
 AMoonfallHeroPawn* Hero = GetMutableDefault<AMoonfallHeroPawn>();
 if (!TestNotNull(TEXT("Hero defaults"), Hero)) return false;
 UStaticMeshComponent* Unowned = NewObject<UStaticMeshComponent>();
 TestFalse(TEXT("Null wardrobe component rejected"), Hero->RegisterEquipmentVisual(nullptr, 0, 1));
 TestFalse(TEXT("Unowned wardrobe component rejected"), Hero->RegisterEquipmentVisual(Unowned, 0, 1));
 TestFalse(TEXT("Unowned layered wardrobe rejected"), Hero->RegisterLayeredEquipmentVisual(Unowned, 0, 1, FName(TEXT("Torso")), 20));
 TestFalse(TEXT("Null layered wardrobe rejected"), Hero->RegisterLayeredEquipmentVisual(nullptr, 0, 1, NAME_None, 0));
 TestFalse(TEXT("Null wardrobe release rejected"), Hero->UnregisterEquipmentVisual(nullptr));
 TestFalse(TEXT("Unowned wardrobe release rejected"), Hero->UnregisterEquipmentVisual(Unowned));
 TestFalse(TEXT("Null wardrobe refit rejected"), Hero->RefitEquipmentVisual(nullptr));
 TestFalse(TEXT("Unowned wardrobe refit rejected"), Hero->RefitEquipmentVisual(Unowned));
 TestFalse(TEXT("Null appearance toggle rejected"), Hero->SetEquipmentAppearanceEnabled(nullptr, false));
 TestFalse(TEXT("Unowned appearance toggle rejected"), Hero->SetEquipmentAppearanceEnabled(Unowned, true));
 TestTrue(TEXT("Class default has no available slot appearance"), Hero->GetEquipmentSlotAppearanceState(0) == EMoonfallEquipmentAppearanceState::Unavailable);
 TestFalse(TEXT("Class default slot appearance toggle rejected"), Hero->SetEquipmentSlotAppearanceEnabled(0, false));
 TestFalse(TEXT("Negative appearance slot rejected"), Hero->SetEquipmentSlotAppearanceEnabled(-1, true));
 TestFalse(TEXT("Rejected component stays visible"), !Unowned->IsVisible());
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallWardrobeLayerPolicyTest,
 "Moonfall.Characters.WardrobeLayerPolicy",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallWardrobeLayerPolicyTest::RunTest(const FString& Parameters)
{
 const FName Torso(TEXT("Torso"));
 const FName Hands(TEXT("Hands"));
 FMoonfallWardrobeLayerPolicy Equipped;
 Equipped.Offer(Torso, 20, true);
 Equipped.Offer(Torso, 10, true);
 Equipped.Offer(Torso, 20, true);
 Equipped.Offer(Torso, 255, false);
 Equipped.Offer(Torso, 256, true);
 Equipped.Offer(Hands, 5, true);
 TestFalse(TEXT("Covered underlayer hidden"), Equipped.Shows(Torso, 10, true));
 TestTrue(TEXT("Outer and equal-priority pieces coexist"), Equipped.Shows(Torso, 20, true));
 TestTrue(TEXT("Independent coverage group visible"), Equipped.Shows(Hands, 5, true));
 TestTrue(TEXT("Ungrouped worn piece visible"), Equipped.Shows(NAME_None, 0, true));
 TestFalse(TEXT("Unequipped piece hidden"), Equipped.Shows(Torso, 20, false));
 TestFalse(TEXT("Invalid priority rejected"), Equipped.Shows(Torso, 256, true));
 TestFalse(TEXT("Unknown coverage group hidden"), Equipped.Shows(FName(TEXT("Feet")), 0, true));
 FMoonfallWardrobeLayerPolicy Removed;
 Removed.Offer(Torso, 10, true);
 Removed.Offer(Torso, 20, false);
 TestTrue(TEXT("Underlayer reappears after outer layer removal"), Removed.Shows(Torso, 10, true));
 TestFalse(TEXT("Removed outer layer remains hidden"), Removed.Shows(Torso, 20, false));
 return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallAppearanceHeaderLayoutTest,
 "Moonfall.Characters.AppearanceHeaderLayout",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallAppearanceHeaderLayoutTest::RunTest(const FString& Parameters)
{
 FBox2D Head(ForceInit), Back(ForceInit);
 TestFalse(TEXT("Narrow panel hides header controls"),
  AMoonfallHeroPawn::GetAppearanceHeaderButton(0.f, 0.f, 359.f, 3, Head));
 TestFalse(TEXT("Unsupported slot has no header control"),
  AMoonfallHeroPawn::GetAppearanceHeaderButton(0.f, 0.f, 720.f, 0, Head));
 for (const float Width : {360.f, 480.f, 599.f, 600.f, 720.f})
 {
  if (!TestTrue(TEXT("Head button exists"), AMoonfallHeroPawn::GetAppearanceHeaderButton(20.f, 30.f, Width, 3, Head))
      || !TestTrue(TEXT("Back button exists"), AMoonfallHeroPawn::GetAppearanceHeaderButton(20.f, 30.f, Width, 10, Back)))
   continue;
  TestTrue(TEXT("Head clears title"), Head.Min.X >= 150.f);
  TestTrue(TEXT("Buttons are disjoint"), Head.Max.X < Back.Min.X);
  TestTrue(TEXT("Back clears close button"), Back.Max.X < 20.f + Width - 42.f);
  TestTrue(TEXT("Header height is stable"), Head.Min.Y == 44.f && Head.Max.Y == 72.f);
  TestTrue(TEXT("Responsive width"), Head.Max.X - Head.Min.X == (Width < 600.f ? 80.f : 106.f));
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallResourceVisualQuantizationTest,
 "Moonfall.Characters.ResourceVisualQuantization",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallResourceVisualQuantizationTest::RunTest(const FString& Parameters)
{
 float Signal=-1.f;
 auto Quantize=&UMoonfallActorRigComponent::TryQuantizeResourceVisual;
 TestFalse(TEXT("Invalid maximum rejected"),Quantize(10.f,0.f,true,Signal));
 TestTrue(TEXT("Rejected input preserves output"),Signal==-1.f);
 TestTrue(TEXT("Full resource"),Quantize(100.f,100.f,true,Signal) && Signal==0.f);
 TestTrue(TEXT("Empty resource"),Quantize(0.f,100.f,true,Signal) && Signal==1.f);
 TestTrue(TEXT("Over maximum clamps"),Quantize(150.f,100.f,true,Signal) && Signal==0.f);
 TestTrue(TEXT("Negative resource clamps"),Quantize(-20.f,100.f,false,Signal) && Signal==0.f);
 TestTrue(TEXT("Wear rounds"),Quantize(73.f,100.f,true,Signal) && FMath::IsNearlyEqual(Signal,0.3f));
 TestTrue(TEXT("Pressure rounds"),Quantize(73.f,100.f,false,Signal) && FMath::IsNearlyEqual(Signal,0.7f));
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallAppearanceAggregationTest,
 "Moonfall.Characters.AppearanceAggregation",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallAppearanceAggregationTest::RunTest(const FString& Parameters)
{
 using State = EMoonfallEquipmentAppearanceState;
 const auto Combine = &AMoonfallHeroPawn::AccumulateAppearanceState;
 TestTrue(TEXT("First enabled piece"), Combine(State::Unavailable, true) == State::Enabled);
 TestTrue(TEXT("First disabled piece"), Combine(State::Unavailable, false) == State::Disabled);
 TestTrue(TEXT("All enabled"), Combine(State::Enabled, true) == State::Enabled);
 TestTrue(TEXT("All disabled"), Combine(State::Disabled, false) == State::Disabled);
 TestTrue(TEXT("Enabled then disabled"), Combine(State::Enabled, false) == State::Mixed);
 TestTrue(TEXT("Disabled then enabled"), Combine(State::Disabled, true) == State::Mixed);
 TestTrue(TEXT("Mixed stays mixed with enabled"), Combine(State::Mixed, true) == State::Mixed);
 TestTrue(TEXT("Mixed stays mixed with disabled"), Combine(State::Mixed, false) == State::Mixed);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallWardrobeProgressionTest,
 "Moonfall.Characters.WardrobeProgression",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallWardrobeProgressionTest::RunTest(const FString& Parameters)
{
 const int32 First = MoonfallEquipmentLayout::EncodeFullItem(1, 0, 0, 1);
 const int32 Middle = MoonfallEquipmentLayout::EncodeFullItem(1, 0, 0, 2);
 const int32 Last = MoonfallEquipmentLayout::EncodeFullItem(1, 0, 0, 3);
 const int32 Later = MoonfallEquipmentLayout::EncodeFullItem(1, 0, 0, 4);
 const int32 OtherTrait = MoonfallEquipmentLayout::EncodeFullItem(1, 1, 0, 2);
 const int32 OtherRarity = MoonfallEquipmentLayout::EncodeFullItem(1, 0, 1, 2);
 auto Matches = &AMoonfallHeroPawn::MatchesEquipmentVisualCode;
 TestTrue(TEXT("Range includes first tier"), Matches(1, First, Last, First));
 TestTrue(TEXT("Range includes intermediate tier"), Matches(1, First, Last, Middle));
 TestTrue(TEXT("Range includes final tier"), Matches(1, First, Last, Last));
 TestFalse(TEXT("Later tier excluded"), Matches(1, First, Last, Later));
 TestFalse(TEXT("Other trait excluded"), Matches(1, First, Last, OtherTrait));
 TestFalse(TEXT("Other rarity excluded"), Matches(1, First, Last, OtherRarity));
 TestFalse(TEXT("Reversed endpoints rejected"), Matches(1, Last, First, Middle));
 TestFalse(TEXT("Mixed family endpoints rejected"), Matches(1, First, OtherRarity, Middle));
 TestFalse(TEXT("Empty equipped slot excluded"), Matches(1, First, Last, 0));
 TestFalse(TEXT("Wrong slot rejected"), Matches(0, First, Last, Middle));
 TestTrue(TEXT("Exact registration still matches"), Matches(1, First, First, First));
 TestFalse(TEXT("Exact registration excludes upgrades"), Matches(1, First, First, Middle));
 return true;
}

#endif
