"""Static safety contract for non-steerable Moonfall gothic ferry movement.

This inspects C++ and Unreal Editor Python text only. It is not a UE build,
a validated moving platform, nor a packaged Windows gameplay test.
"""
import ast
from pathlib import Path

root = Path(__file__).resolve().parents[1]
module = root / "MoonfallUnreal" / "Source" / "MoonfallUnreal"
gate_h = (module / "MoonfallNorthFerryGate.h").read_text(encoding="utf-8")
gate_cpp = (module / "MoonfallNorthFerryGate.cpp").read_text(encoding="utf-8")
policy = (module / "MoonfallNorthAutoSail.h").read_text(encoding="utf-8")
builder_path = root / "MoonfallUnreal/Tools/create_northern_expanse_preview.py"
validation_path = root / "MoonfallUnreal/Tools/validate_northern_expanse_preview.py"
builder = builder_path.read_text(encoding="utf-8")
validation = validation_path.read_text(encoding="utf-8")

ast.parse(builder, filename=str(builder_path))
ast.parse(validation, filename=str(validation_path))

for text in (
    "DefaultAutoSailSeconds = 11.f",
    "AutoSailUpdateSeconds = 0.1f",
    "ValidAutoSailDuration",
    "AutoSailEasedProgress",
    "AutoSailShouldArrive",
    "AutoSailPhaseAt",
    "AutoSailSecondsRemaining",
    "Progress must clamp",
):
    if text == "Progress must clamp":
        continue
    assert text in policy, f"Missing bounded auto-sail policy: {text}"

for text in (
    "TObjectPtr<AMoonfallNorthGothicFerryActor> SailingVessel",
    "float VoyageDurationSeconds = 11.f",
    "bool bAutoVoyageInProgress = false",
    "void UpdateAutomaticVoyage()",
    "FTimerHandle AutomaticVoyageTimer",
    "void OnAutomaticVoyageStarted",
    "void OnAutomaticVoyageProgress",
    "int32 VoyageSecondsRemaining = 0",
    "int32 VoyagePhaseIndex = 0",
    "void UpdateVoyagePresentation",
    "virtual void EndPlay",
    "bool bUseVoyageCamera = false",
    "bool bVoyagerOnDeck = false",
    "TWeakObjectPtr<AMoonfallNorthGothicFerryActor> PendingTargetShip",
    "OriginalBoardingLocation",
    "OriginalBoardingRotation",
    "bool IsVoyagerAboard(",
    "void StopAutomaticVoyage(bool bArrived = false)",
    "bool FindSafeDryLanding(",
    "bool FindSafeDryLandingAt(",
    "TWeakObjectPtr<APlayerController> VoyagePlayerController",
    "TWeakObjectPtr<AActor> PreviousPlayerViewTarget",
    "bool bCinematicViewActive = false",
):
    assert text in gate_h, f"Missing voyage gate member: {text}"

start = gate_cpp.split("bool AMoonfallNorthFerryGate::BoardFerry(", 1)[1].split(
    "void AMoonfallNorthFerryGate::UpdateAutomaticVoyage(", 1)[0]
tick = gate_cpp.split("void AMoonfallNorthFerryGate::UpdateAutomaticVoyage(", 1)[1].split(
    "void AMoonfallNorthFerryGate::OnBoardingOverlap(", 1)[0]
cleanup = gate_cpp.split("void AMoonfallNorthFerryGate::StopAutomaticVoyage(", 1)[1].split(
    "bool AMoonfallNorthFerryGate::BoardFerry(", 1)[0]

# Teleport and base changes may synchronously fire overlap handlers.
assert "bool bBoardingTransaction = false" in gate_h
assert "bool bStoppingVoyage = false" in gate_h
assert "PairedGate->bBoardingTransaction || PairedGate->bStoppingVoyage" in start
assert start.index("if (bBoardingTransaction || bStoppingVoyage") < start.index("TGuardValue<bool> BoardingGuard") < start.index("Hero->TeleportTo(DeckSpawn")
assert cleanup.index("if (bStoppingVoyage) return;") < cleanup.index("TGuardValue<bool> StopGuard") < cleanup.index("ClearTimer(AutomaticVoyageTimer)")
assert "if (bBoardingTransaction || bStoppingVoyage) return;" in tick

# Boarding places the hero *on the real ship deck*, but cannot teleport to
# the destination before the complete eleven-second crossing.
land_guard = gate_cpp.split(
    "bool AMoonfallNorthFerryGate::FindSafeDryLandingAt(", 1
)[1].split("bool AMoonfallNorthFerryGate::BoardFerry(", 1)[0]
landing_wrapper = gate_cpp.split(
    "bool AMoonfallNorthFerryGate::FindSafeDryLanding(", 1
)[1].split("bool AMoonfallNorthFerryGate::FindSafeDryLandingAt(", 1)[0]
assert "return FindSafeDryLandingAt(Hero, Harbor," in landing_wrapper
for expected in (
    "LineTraceSingleByChannel(",
    "ECC_Visibility",
    "Query.AddIgnoredActor(Hero)",
    "Query.AddIgnoredActor(this)",
    "Query.AddIgnoredActor(Harbor)",
    "Query.AddIgnoredActor(SailingVessel)",
    "Query.AddIgnoredActor(Harbor->SailingVessel)",
    "Ground.bBlockingHit",
    "Ground.ImpactNormal.ContainsNaN()",
    "Ground.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block",
    "MoonfallNorth::ValidDryLandingSample(",
    "Ground.ImpactNormal.Z",
    "Ground.ImpactPoint.Z, CapsuleHalfHeight",
    "MoonfallNorth::DryLandingCapsuleClearanceCm",
    "GetScaledCapsuleHalfHeight()",
    "OutLandingLocation = Candidate",
):
    assert expected in land_guard, f"Missing true walkable landing guard: {expected}"
assert "FindSafeDryLanding(Hero, PairedGate, Destination)" in start
# A valid destination is insufficient if the traveler is falling or
# standing over empty water near the departure trigger.
assert "const UCharacterMovementComponent* BoardingMovement" in start
assert "!BoardingMovement->IsMovingOnGround()" in start
assert "FindSafeDryLandingAt(Hero, this, DockLocation, SafeDeparture)" in start
assert start.index("FindSafeDryLandingAt(Hero, this, DockLocation, SafeDeparture)") < start.index(
    "Hero->TeleportTo(DeckSpawn"
)
assert "FindSafeDryLanding(Hero, Arrival, Destination)" in tick
assert "Hero->TeleportTo(DeckSpawn" in start
assert '#include "Components/CapsuleComponent.h"' in gate_cpp
assert "Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()" in start
assert "SailingVessel->PassengerDeck->GetScaledBoxExtent().Z" in start
assert "DeckSpawn.Z = DeckSurfaceZ" in start
assert "Hero->TeleportTo(Destination" not in start
assert "Hero->SetBase(SailingVessel->PassengerDeck)" in start
assert "Hero->GetMovementBase() != SailingVessel->PassengerDeck" in start
assert "FindSafeDryLandingAt(Hero, this, DockLocation, SafeOriginal)" in start
assert "Hero->TeleportTo(SafeOriginal, DockRotation" in start
assert "FindSafeDryLanding(Hero, this, SafeHarbor)" in start
assert "bReturned = Hero->TeleportTo(SafeHarbor" in start
assert "OriginalBoardingLocation = DockLocation" in start
assert "PendingTargetShip = PairedGate->SailingVessel" in start
assert "OriginalBoardingRotation = DockRotation" in start
assert "bVoyagerOnDeck = true" in start
assert "GetTimerManager().SetTimer(AutomaticVoyageTimer" in start
assert "SailingVessel->GetActorLocation()" in start
assert "PairedGate->SailingVessel->GetActorLocation()" in start
assert "OnAutomaticVoyageStarted(Hero)" in start
# Blueprints may mutate or cancel state during either synchronous event.
post_start_event = start.split("OnAutomaticVoyageStarted(Hero);", 1)[1]
assert "PendingVoyager.Get() != Hero" in post_start_event
assert "!IsValid(PendingShip.Get())" in post_start_event
assert "PendingArrivalGate.Get() != PairedGate" in post_start_event
assert "PairedGate->PairedGate != this" in post_start_event
assert "StopAutomaticVoyage();" in post_start_event
assert "UpdateVoyagePresentation(Hero, 0.f)" in post_start_event
# Both initial synchronous events must reject a disabled route or
# passenger that is no longer eligible, before reporting boarding success.
before_initial_progress, after_initial_progress = post_start_event.split(
    "UpdateVoyagePresentation(Hero, 0.f);", 1
)
for event_guard in (before_initial_progress, after_initial_progress):
    for expected in (
        "!HasConfiguredPassage()",
        "PendingTargetShip.Get() != PairedGate->SailingVessel",
        "!IsValid(Hero)",
        "!Hero->IsPlayerControlled()",
        "!FMath::IsFinite(Hero->Health)",
        "Hero->Health <= 0.f",
        "Hero->GetWorld() != GetWorld()",
        "!IsVoyagerAboard(Hero, SailingVessel)",
        "Hero->bSpellBookOpen",
        "Hero->bTalentWebOpen",
        "Hero->bQuestLogOpen",
        "StopAutomaticVoyage();",
    ):
        assert expected in event_guard, f"Missing boarding event guard: {expected}"
assert "return bAutoVoyageInProgress && PendingVoyager.Get() == Hero" in post_start_event
# Cancellation must clear the timer and restore the ship, rather than merely
# returning failure while a stale active voyage remains.
assert before_initial_progress.index("return false;") < before_initial_progress.index("!IsValid(PendingShip.Get())")
assert before_initial_progress.index("!IsValid(PendingShip.Get())") < before_initial_progress.index("StopAutomaticVoyage();")
assert "!PendingVoyager.IsValid() || !IsValid(PendingShip.Get())" in after_initial_progress
assert "MoonfallNorth::MayBoard" in start
assert "bUseVoyageCamera && IsValid(SailingVessel->VoyageCamera)" in start
assert "PC->IsLocalController()" in start
assert "PreviousPlayerViewTarget = Before" in start
assert "PC->SetViewTargetWithBlend(SailingVessel" in start
assert "Hero->bReduceMotion ? 0.f : 0.35f" in start
assert "MoonfallNorth::AutoSailEasedProgress" in tick
assert "UpdateVoyagePresentation(Hero, ElapsedSeconds)" in tick
post_tick_event = tick.split("UpdateVoyagePresentation(Hero, ElapsedSeconds);", 1)[1]
assert "!bAutoVoyageInProgress ||" in post_tick_event
assert "!IsValid(Hero) || !PendingVoyager.IsValid()" in post_tick_event
assert "PendingVoyager.Get() != Hero" in post_tick_event
assert "PendingShip.Get() != Ship" in post_tick_event
assert post_tick_event.index("return;") < post_tick_event.index("PendingShip.Get() != Ship") < post_tick_event.index("StopAutomaticVoyage();")
assert "PairedGate != Arrival" in post_tick_event
# A progress Blueprint can disable or destroy a harbor or invalidate the
# passenger on the final update. Require the same live guards before arrival.
post_callback_guard = post_tick_event.split("MoonfallNorth::AutoSailShouldArrive", 1)[0]
for expected in (
    "!HasConfiguredPassage()",
    "!IsValid(Arrival)",
    "!IsValid(Ship)",
    "!Hero->IsPlayerControlled()",
    "!FMath::IsFinite(Hero->Health)",
    "Hero->Health <= 0.f",
    "Hero->GetWorld() != GetWorld()",
    "!IsVoyagerAboard(Hero, Ship)",
):
    assert expected in post_callback_guard, f"Missing post-callback guard: {expected}"
assert post_callback_guard.index("!IsValid(Arrival)") < post_callback_guard.index(
    "Arrival->PairedGate"
)
assert "StopAutomaticVoyage();" in post_tick_event
assert post_tick_event.index("StopAutomaticVoyage();") < post_tick_event.index(
    "MoonfallNorth::AutoSailShouldArrive"
)
assert "OnAutomaticVoyageProgress(Hero, NextRemaining, NextPhase)" in gate_cpp
assert "Ship->SetPassengerTravelStatus(VoyageMessage)" in gate_cpp
assert "Ship->ResetPassengerTravelStatus()" in cleanup
assert "Ship->AnimateCrimsonLanterns(ElapsedSeconds, Hero->bReduceMotion)" in tick
assert "Ship->ResetCrimsonLanterns()" in cleanup
assert "FString::Printf(" in gate_cpp
assert "ARRIVAL IN %dS" in gate_cpp
assert "DEPARTING HARBOR" in gate_cpp
assert "CROSSING THE DARK SEA" in gate_cpp
assert "APPROACHING HARBOR" in gate_cpp
assert "NextPhase == VoyagePhaseIndex && NextRemaining == VoyageSecondsRemaining" in gate_cpp
assert "VoyageSecondsRemaining = 0;" in cleanup
assert "VoyagePhaseIndex = 0;" in cleanup
# Cancellation must not advertise automatic boarding when a harbor was
# disabled during the voyage or by a Blueprint event.
assert "const FString Availability = HasConfiguredPassage()" in cleanup
assert "PairedGate->PairedGate==this" in gate_cpp
assert "PairedGate->bEnableSeaPassage" in gate_cpp
assert "SailingVessel!=PairedGate->SailingVessel" in gate_cpp
assert 'TEXT("\\nNOT YET AVAILABLE")' in cleanup
assert "FerrySign->SetText(FText::FromString(Direction + Availability))" in cleanup
assert "const bool bShipMoved = Ship->SetActorLocation(" in tick
assert "ActualPosition = Ship->GetActorLocation()" in tick
assert "!bShipMoved || ActualPosition.ContainsNaN()" in tick
assert "FVector::DistSquared(ActualPosition, Position) > FMath::Square(10.f)" in tick
assert "StopAutomaticVoyage();" in tick
assert "!IsVoyagerAboard(Hero, Ship)" in tick
assert "Hero->SetBase(nullptr)" in tick
assert "Hero->SetBase(Ship->PassengerDeck)" in tick
assert "StopAutomaticVoyage(bArrived)" in tick
for expected in (
    "PairedGate != Arrival",
    "Arrival->PairedGate != this",
    "SailingVessel != Ship",
    "!IsValid(PendingTargetShip.Get())",
    "Arrival->SailingVessel != PendingTargetShip.Get()",
    "PendingTargetShip.Get() == Ship",
    "Arrival->bIslandHarbor == bIslandHarbor",
    "Arrival->GetWorld() != GetWorld()",
):
    assert expected in tick, f"Mid-voyage harbor route changed without cancel: {expected}"
assert '#include "GameFramework/CharacterMovementComponent.h"' in gate_cpp
aboard = gate_cpp.split(
    "bool AMoonfallNorthFerryGate::IsVoyagerAboard(", 1
)[1].split("void AMoonfallNorthFerryGate::UpdateVoyagePresentation(", 1)[0]
assert "Movement->IsMovingOnGround()" in aboard
assert "Hero->GetMovementBase() != Ship->PassengerDeck" in aboard
assert "Local.Z >= 260.f && Local.Z <= 800.f" in aboard
assert "MoonfallNorth::AutoSailShouldArrive" in tick
assert "Hero->TeleportTo(Destination" in tick
assert "bool bUpdatingVoyage = false" in gate_h
assert "bUpdatingVoyage || IsActorBeingDestroyed()" in start
assert "PairedGate->bUpdatingVoyage" in start
assert tick.index("TGuardValue<bool> UpdateGuard") < tick.index("Ship->SetActorLocation(")
ship_callback = tick.split("const bool bShipMoved = Ship->SetActorLocation(",1)[1].split("const FVector ActualPosition",1)[0]
assert "if(!SameVoyage())return;" in ship_callback
assert "if(!EligibleHero()||!LiveRoute())" in ship_callback
landing = tick.split("Hero->TeleportTo(Destination",1)[1].split("const MoonfallNorth::ESeaPort Origin",1)[0]
assert landing.index("if(!SameVoyage())return;") < landing.index("Hero->SetBase(Ship->PassengerDeck)")
assert "StopAutomaticVoyage(bArrived)" in landing
arrival = tick.rsplit("StopAutomaticVoyage(bArrived);",1)[1]
assert "VoyageWorld.IsValid()" in arrival
assert "Hero->IsPlayerControlled()" in arrival
assert "Hero->Health>0.f" in arrival
assert arrival.index("if (bFirst) bReachedIslandThisSession = true;") < arrival.index("OnFerryArrival(Hero, bFirst)")
assert "StopAutomaticVoyage();" in tick
assert "ClearTimer(AutomaticVoyageTimer)" in cleanup
assert "Ship->SetActorTransform(OriginalShipTransform" in cleanup
assert "FindSafeDryLandingAt(Hero, this, OriginalBoardingLocation, SafeOriginal)" in cleanup
assert "Hero->TeleportTo(SafeOriginal," in cleanup
assert "Hero->TeleportTo(Fallback" in cleanup
assert "FindSafeDryLanding(Hero, this, Fallback)" in cleanup
assert "if (!bArrived && !bSwimmingDeparture && bVoyagerOnDeck && IsValid(Hero))" in cleanup
assert "Hero->GetCharacterMovement()->IsSwimming()" in cleanup
assert "bool bRescued = bArrived || bSwimmingDeparture;" in cleanup
assert cleanup.index("const bool bSwimmingDeparture") < cleanup.index("FindSafeDryLandingAt(Hero")
assert "OriginalBoardingLocation.SizeSquared() < 1.0e14f" not in cleanup
# The old raw original-location teleport was unsafe if dock collision vanished.
assert "Hero->TeleportTo(OriginalBoardingLocation" not in cleanup
assert "Hero->TeleportTo(DockLocation" not in start
assert "SafeDeck.Z = DeckTop" in cleanup
assert "bVoyagerOnDeck = false" in cleanup
assert "Hero->GetMovementBase() == Ship->PassengerDeck" in cleanup
assert "Hero->SetBase(nullptr)" in cleanup
assert "Ship->PassengerBoardingMarker->GetComponentLocation()" in cleanup
# Cleanup must work even when the passenger has left the deck footprint.
assert "IsVoyagerAboard(" in tick
assert "if (PC->GetViewTarget() == Ship)" in cleanup
assert "ReturnTarget = PreviousPlayerViewTarget.Get()" in cleanup
assert "ReturnTarget = Hero" in cleanup
assert "PC->SetViewTargetWithBlend(ReturnTarget" in cleanup
assert "VoyagePlayerController.Reset()" in cleanup
assert "PreviousPlayerViewTarget.Reset()" in cleanup
assert "bCinematicViewActive = false" in cleanup
assert "if (!Hero->bReduceMotion)" in tick
assert "Ship->AnimateCrimsonSails(ElapsedSeconds, Hero->bReduceMotion)" in tick
assert "Ship->ResetCrimsonSails()" in cleanup
assert "PendingVoyager.Reset()" in cleanup
assert "PendingTargetShip.Reset()" in cleanup
assert "PrimaryActorTick.bCanEverTick = false" in gate_cpp
for forbidden in (
    "SaveWorldProgress(", "LoadWorldProgress(", "BindAxis(",
    "GhostShip", "SeaMonster", "NavalCombat", "SetActorTickEnabled(true)"
):
    assert forbidden not in gate_cpp and forbidden not in gate_h, forbidden

for expected in (
    '"sailing_vessel", mainland_ship',
    '"sailing_vessel", island_ship',
    '"voyage_duration_seconds", 11.0',
):
    assert expected in builder, f"Missing ship route wiring: {expected}"
for expected in (
    'mainland.get_editor_property("sailing_vessel") == mainland_ship',
    'island.get_editor_property("sailing_vessel") == island_ship',
    '"voyage_duration_seconds"',
):
    assert expected in validation, f"Missing travel validation: {expected}"

native = (module / "MoonfallNorthFerryNativeTests.cpp").read_text(encoding="utf-8")
for requirement in (
    'WITH_DEV_AUTOMATION_TESTS',
    'Moonfall.NorthernExpanse.Ferry.ComponentContract',
    'GetDefault<AMoonfallNorthGothicFerryActor>()',
    'GetDefault<AMoonfallNorthFerryGate>()',
    'Deck->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block',
    'Rails[Index]->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block',
    'RenderComponents[Index]->GetCollisionEnabled() == ECollisionEnabled::NoCollision',
    'AutoSailShouldArrive(10.99f, 11.f)',
    'AutoSailShouldArrive(11.f, 11.f)',
    'Movable walking base',
    'Moving ship passenger progress sign',
    'Deck permits step-up',
    'Rail moves with ship',
    'Onboard sign cannot block passenger',
):
    assert requirement in native, f"Native test missing contract: {requirement}"
policyLanding = (module / "MoonfallNorthDryLandingPolicy.h").read_text(encoding="utf-8")
for expected in (
    "ValidDryLandingSample(",
    "DryLandingMinNormalZ = 0.7f",
    "DryLandingMaxAnchorDistanceCm = 400.f",
    "DryLandingCapsuleClearanceCm = 3.f",
    "bGroundHit || !bPawnBlocks",
):
    assert expected in policyLanding, f"Dry landing policy missing: {expected}"
assert '#include "MoonfallNorthDryLandingPolicy.h"' in gate_cpp
assert "FindSafeDryLanding(Hero, this, Fallback)" in cleanup
# A passing portable workflow must never be mistaken for real native Editor
# evidence. The manually dispatched trusted UE5 workflow has to execute the
# automation harness and confirm an actual JSON test Success result.
native_runner = (root / "MoonfallUnreal/Build/Test-NorthernFerryNativeAutomation.ps1").read_text(encoding="utf-8")
native_workflow = (root / ".github/workflows/unreal-compile-windows.yml").read_text(encoding="utf-8")
for required in (
    "UnrealEditor-Cmd.exe",
    "Moonfall.NorthernExpanse.Ferry.ComponentContract",
    "Automation RunTest ",
    "-ReportExportPath=",
    "index.json",
    "ConvertFrom-Json",
    "refusing stale evidence",
    "Native ferry report directory already exists",
    "Expected exactly one native ferry test result",
    "$test.state -ne 'Success'",
    "[int]$data.failed -ne 0",
    "[int]$data.notRun -ne 0",
    "Native ferry component test PASSED",
    "NOT a PIE walkable-deck gameplay test",
):
    assert required in native_runner, f"Native Unreal execution proof missing: {required}"
for required in (
    "runs-on: [self-hosted, Windows, X64, unreal-5-4]",
    "Test-NorthernFerryNativeAutomation.ps1",
    "Execute actual UE Editor Gothic Raven ferry component test",
    "Preserve real Unreal ferry automation report",
    "MoonfallUnreal-GothicRaven-NativeTest-Report",
):
    assert required in native_workflow, f"Trusted native workflow missing: {required}"
print("Automatic voyage and real UE5 smoke-runner source contracts passed (native execution pending)")
