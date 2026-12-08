#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoonfallNorthFerryGate.generated.h"

class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class AMoonfallHeroPawn;
class AMoonfallNorthGothicFerryActor;
class APlayerController;

// Place two mutually linked actors on authored WALKABLE harbor docks in one
// world. Walking onto a marked deck boards automatically (no new input bind).
// This is an optional greybox teleport, not an ocean simulation or a saved
// travel unlock. Never spawn it in the legacy six-zone map by default.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallNorthFerryGate : public AActor {
 GENERATED_BODY()
public:
 AMoonfallNorthFerryGate();
 virtual void OnConstruction(const FTransform& Transform) override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 TObjectPtr<USphereComponent> BoardingVolume;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 TObjectPtr<USceneComponent> ArrivalMarker;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 TObjectPtr<UStaticMeshComponent> DeckMarker;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 TObjectPtr<UTextRenderComponent> FerrySign;

 UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Moonfall|Sea Travel")
 TObjectPtr<AMoonfallNorthFerryGate> PairedGate;
 // Set false for mainland harbor, true for Shiverwake Coast harbor.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Sea Travel")
 bool bIslandHarbor = false;
 // Explicit opt-in prevents accidental teleporting in unfinished levels.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Sea Travel")
 bool bEnableSeaPassage = false;
 // Automatic, non-steerable crossing requires a decorative vessel at each
 // dock. Assign the visual ships only in an isolated authored preview map.
 UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Moonfall|Sea Travel")
 TObjectPtr<AMoonfallNorthGothicFerryActor> SailingVessel;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Sea Travel",
           meta=(ClampMin="4.0", ClampMax="30.0", UIMin="4.0", UIMax="30.0"))
 float VoyageDurationSeconds = 11.f;
 // Cinematic camera is optional, does not affect ship steering or travel.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Sea Travel")
 bool bUseVoyageCamera = false;
 UPROPERTY(VisibleAnywhere, Transient, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 bool bAutoVoyageInProgress = false;
 // Readable voyage progress for future HUD, controller and accessibility UI.
 // Phase: 0 idle, 1 departing, 2 open sea, 3 approaching dock.
 UPROPERTY(VisibleAnywhere, Transient, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 int32 VoyageSecondsRemaining = 0;
 UPROPERTY(VisibleAnywhere, Transient, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 int32 VoyagePhaseIndex = 0;
 // Transient only. A permanent first-voyage unlock needs a versioned save.
 UPROPERTY(VisibleAnywhere, Transient, BlueprintReadOnly, Category="Moonfall|Sea Travel")
 bool bReachedIslandThisSession = false;

 // Can also be invoked from a future mouse/controller boarding prompt.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Sea Travel")
 bool BoardFerry(AMoonfallHeroPawn* Hero);
 // Structural readiness only; BoardFerry still validates live dry land and hero.
 UFUNCTION(BlueprintPure, Category="Moonfall|Sea Travel")
 bool HasConfiguredPassage() const;
 // Fired AFTER successful teleport; hook authored audio/fade/quest cues here.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Sea Travel")
 void OnFerryArrival(AMoonfallHeroPawn* Hero, bool bFirstIslandLanding);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Sea Travel")
 void OnAutomaticVoyageStarted(AMoonfallHeroPawn* Hero);
 // At most once per displayed second or phase change, never on every 0.1s
 // movement update. Add voiceover, fog and UI cues in an authored Blueprint.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Sea Travel")
 void OnAutomaticVoyageProgress(AMoonfallHeroPawn* Hero,
                                int32 SecondsRemaining, int32 PhaseIndex);

private:
 void UpdateAutomaticVoyage();
 void StopAutomaticVoyage(bool bArrived = false);
 bool IsVoyagerAboard(const AMoonfallHeroPawn* Hero,
                     const AMoonfallNorthGothicFerryActor* Ship) const;
 // Verify a real collision-blocking dry surface under the arrival marker,
 // not merely that the editor marker exists or is inside world bounds.
 bool FindSafeDryLanding(const AMoonfallHeroPawn* Hero,
                         const AMoonfallNorthFerryGate* Harbor,
                         FVector& OutLandingLocation) const;
 // For aborts, validate the saved original boarding POSITION itself instead
 // of trusting a previously safe world location after a dock was removed.
 bool FindSafeDryLandingAt(const AMoonfallHeroPawn* Hero,
                           const AMoonfallNorthFerryGate* Harbor,
                           const FVector& LandingAnchor,
                           FVector& OutLandingLocation) const;
 void UpdateVoyagePresentation(AMoonfallHeroPawn* Hero, float ElapsedSeconds);
 FTimerHandle AutomaticVoyageTimer;
 TWeakObjectPtr<AMoonfallHeroPawn> PendingVoyager;
 TWeakObjectPtr<AMoonfallNorthFerryGate> PendingArrivalGate;
 TWeakObjectPtr<AMoonfallNorthGothicFerryActor> PendingShip;
 // Lock both ship endpoints for the entire crossing: level editing,
 // scripts or an unexpected port rewire must cancel, never reroute.
 TWeakObjectPtr<AMoonfallNorthGothicFerryActor> PendingTargetShip;
 // Weak view references guarantee cleanup cannot resurrect a destroyed hero
 // or override a camera switched by another game system mid-voyage.
 TWeakObjectPtr<APlayerController> VoyagePlayerController;
 TWeakObjectPtr<AActor> PreviousPlayerViewTarget;
 bool bCinematicViewActive = false;
 bool bVoyagerOnDeck = false;
 // Synchronous overlap and Blueprint callbacks cannot reenter either transaction.
 bool bBoardingTransaction = false;
 bool bStoppingVoyage = false;
 bool bUpdatingVoyage = false;
 FVector OriginalBoardingLocation = FVector::ZeroVector;
 FRotator OriginalBoardingRotation = FRotator::ZeroRotator;
 FTransform OriginalShipTransform = FTransform::Identity;
 FVector SailingFrom = FVector::ZeroVector;
 FVector SailingTo = FVector::ZeroVector;
 float VoyageStartWorldSeconds = 0.f;
 float ActiveVoyageDurationSeconds = 11.f;
 UFUNCTION()
 void OnBoardingOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                        bool bFromSweep, const FHitResult& SweepResult);
};
