#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallWorldNPC.generated.h"
class UStaticMeshComponent;
class AMoonfallHeroPawn;
class UMoonfallActorRigComponent;

UENUM(BlueprintType)
enum class EMoonfallNpcMood : uint8 { Calm, Uneasy, Afraid, Vigilant, Wary, Resentful, Warm, Loyal };

// Lightweight one-world NPC: idle without Tick; usable from player or UI actions.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallWorldNPC : public AActor {
 GENERATED_BODY()
public:
 AMoonfallWorldNPC();
 // Merchants, blacksmiths, innkeepers and quest givers are protected.
 // Authored quest roles outside the native contract catalog must opt in.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Combat")
 bool bEssentialQuestGiver=false;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Combat")
 bool IsProtectedResident() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Combat")
 float GetResidentCombatHealth() const { return ResidentCombatHealth; }
 void RestoreRecordedResidentDeath(const AMoonfallHeroPawn* Hero);
private:
 friend class AMoonfallHeroPawn;
 float ResidentCombatHealth=100.f;
 bool bResidentDefeated=false;
public:
 virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                          AController* EventInstigator, AActor* DamageCauser) override;
 // Optional authored skeletal presentation; the native collision body remains unchanged.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Presentation")
 TObjectPtr<UMoonfallActorRigComponent> CharacterRig;
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 // One world-level timer (not per-NPC Tick) drives small local routines.
 void AdvanceLivingRoutine(float Now, const FVector& HeroLocation,
                          bool bInConversation=false, int32 HeroBond=0, bool bAllowLocalGuide=false, bool bHoldCompanion=false,
                          double CelestialSeconds=-1.0);
 // Revalidated at social selection and after callbacks.
 bool AllowsAmbientRoutineContact() const;
 // Updated only by the bounded world pulse; an intent is not an animation or combat command.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 FString LivingIntent;
 // Actual recent routine displacement in actor-local centimeters, not velocity.
 // Returns false after the short presentation window; no NPC Tick required.
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Presentation")
 bool GetRecentRoutineMotion(FVector& LocalDisplacement, float& SecondsSinceStep) const;
 // Indirect reports are not firsthand danger and cannot trigger arrest or combat.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 bool bReviewingCombatReport=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Ambient")
 bool bUsePersonalityRoutines=true;
 // Explicit author opt-in only for adult citizens with a private bathing space.
 UPROPERTY(EditDefaultsOnly,Category="Moonfall|NPC|Ambient") bool bAdultPrivateBathRoutine=false;
 UPROPERTY(EditDefaultsOnly,Category="Moonfall|NPC|Ambient") bool bAuthoredPrivateBathHome=false;
 // Trusted scouts may offer short-range voluntary assistance; no automatic party recruitment.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Ambient")
 bool bAllowLocalScoutGuidance=true;
 // Refreshed by the existing budgeted world pulse, not per-frame Tick.
 void RefreshLocalWelfare(const AMoonfallHeroPawn* Hero,float Now);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 int32 LocalWelfareScore=0;
 int32 GetLocalRegionalDanger() const;
 void WitnessNearbyDanger(float Now);
private:
 // Edge-triggered authored reaction; not saved and never drives gameplay.
 float LastDailyRoutineAt=-1.f;
 float LastDailyRoutineHour=12.f;
 FName LastEnvironmentPresentationCue = NAME_None;
 FName LastRoutinePresentationCue = NAME_None;
 FName RequestedRoutinePresentationCue = NAME_None;
 double NextRoutineCueAttemptAt = -1.0;
 FVector RoutineRetryTarget=FVector::ZeroVector;
 int32 RoutineBlockedPulses=0;
 FVector LastRoutineWorldDisplacement = FVector::ZeroVector;
 double LastRoutineMotionAt = -1.0;
 void UpdateRoutinePresentation(FName Cue);
 float NextLocalWelfareRefreshAt=-1.f;
 // Transient regional concern, updated only by the existing resident pulse.
 int32 RegionalConcernBand=0;
 int32 CachedChronicleRegime=0; // runtime only, refreshed by the existing pulse
 // Shared live welfare calculation for routine refresh, mood and dialogue.
 int32 ResolveSettlementWelfare(const AMoonfallHeroPawn* Hero) const;
public:
 // Only the currently recruited or returning follower is advanced by the director.
 bool AdvanceFollowerToward(const FVector& Goal,float Now,float StopDistance,float MaxStep=60.f);
 bool TrySafeFollowerCatchup(const AMoonfallHeroPawn* Hero);
 FVector FollowerWaypoint=FVector::ZeroVector;
 FVector FollowerPathGoal=FVector::ZeroVector;
 int32 FollowerBlockedSteps=0;
 bool bFollowerTravelFormation=false;
 double FollowerLastStep=0.0;
 float FollowerLastMoveAt=-1.f;
 float NextFollowerPathAt=-1.f;
 bool bFollowerWaypointValid=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Companion")
 float CompanionHealth=100.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Companion")
 bool bCompanionDowned=false;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Companion")
 void OnCompanionDowned();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Companion")
 void OnCompanionRecovered();
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Ambient")
 bool bAmbientVisitor = false;
 // Only the world director marks an actual temporary supply caravan.
 bool bSupplyCaravan=false;
 bool bCaravanRaided=false;
 float LastDangerAt = -1000.f;
 // Four bounded transient blocked contacts per resident. Never serialized.
 struct FObstructedContact {
  FName Listener=NAME_None;
  double FailedAt=-1.0;
  FVector SpeakerPosition=FVector::ZeroVector;
  FVector ListenerPosition=FVector::ZeroVector;
 };
 FObstructedContact ObstructedContacts[4]{};
 // Transient retry fairness for urgent news with no useful recipient.
 double LastUnroutableWarningAt=-1.0;
 FVector AuthoredHomeLocation = FVector::ZeroVector;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") UStaticMeshComponent* Body;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FText DisplayName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FText Greeting;
 // Native Canvas HUD can show spoken lines even without a Blueprint widget.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") FText LastSpokenLine;
 // Assigned by settlement/world spawner. Any ancestry may be friendly.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Race", meta=(ClampMin="0", ClampMax="11")) int32 RaceId = 0;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Race") FString GetRaceName() const;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FName SettlementId = NAME_None;
 // Stable authored ID, not GetName() or transient spawn index.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Bond") FName ResidentId = NAME_None;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Bond") int32 GetBondWithHero(const AMoonfallHeroPawn* Hero) const;
 // Quest/dialogue event may call this; conversations alone never award bond points.
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Bond") bool RewardResidentTrust(AMoonfallHeroPawn* Hero, int32 Points);
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Quest") int32 GetContractSalvageCost() const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Quest") bool CanHeroInteract(const AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Quest") bool OfferResidentQuest(AMoonfallHeroPawn* Hero);
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Quest") bool TurnInResidentQuest(AMoonfallHeroPawn* Hero);

 // Server-side simple social role; branching dialogue may be authored in Blueprint.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FName SocialRole = FName(TEXT("Citizen"));
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC") FString GetSocialDisposition(const AMoonfallHeroPawn* Hero) const;
 // On-demand mood for animation/dialogue presentation, not an attack command.
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") EMoonfallNpcMood GetEmotionalState(const AMoonfallHeroPawn* Hero) const;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 EMoonfallNpcMood LastConversationMood=EMoonfallNpcMood::Calm;
 // Ancestry changes social dialogue but never overwrites earned reputation.
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Race") bool SharesRaceWith(const AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC") FString GetCurrentActivity() const;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FName FactionId = FName(TEXT("Wanderers"));
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC", meta=(ClampMin="50.0", ClampMax="400.0")) float InteractRange = 240.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") int32 InteractionCount = 0;
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC") bool TryTalk(AMoonfallHeroPawn* Hero);
 // Optional presentation hook for successful NPC-to-NPC exchanges.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnAmbientNewsShared(FName ListenerId,FText ListenerName);
 // Last verified peer-news utterance for ambient subtitles/audio bindings.
 // Separate from player conversation and quest greetings; no gameplay state.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 FText LastAmbientNewsLine;
 // Separate casual speech, never interpreted as a rumor transfer.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 FText LastAmbientBanterLine;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnAmbientBanter(FName ListenerId,FText ListenerName);
 // Optional animation/audio presentation hooks; never grant rewards or modify saves.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Relationship")
 void OnRelationshipMomentStarted(AMoonfallHeroPawn* Hero,FName Cue);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Relationship")
 void OnRelationshipMomentEnded(AMoonfallHeroPawn* Hero,FName Cue,bool bCompleted);
 double LastAmbientBanterAt=-1.0;
 // Optional presentation event after a successful nonlethal assist.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnCompanionSupportStrike();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC") void OnDialogueStarted(AMoonfallHeroPawn* Hero, FText SpokenGreeting);
};
