#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallAINutrition.h"
#include "TimerManager.h"
#include "Templates/Function.h"
#include "MoonfallWorldNPC.generated.h"

class USoundBase;
class UStaticMeshComponent;
class UStaticMesh;
class AMoonfallHeroPawn;
class UMoonfallActorRigComponent;

UENUM(BlueprintType)
enum class EMoonfallNpcMood : uint8 { Calm, Uneasy, Afraid, Vigilant, Wary, Resentful, Warm, Loyal, Hateful };

// Read-only semantic blend inputs. Authored animation graphs own facial bones/morphs.
USTRUCT(BlueprintType)
struct FMoonfallResidentExpressionSample {
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|NPC|Presentation") FName Face=NAME_None;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|NPC|Presentation") FName Body=NAME_None;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|NPC|Presentation") float Weight=0.f;
};

// Lightweight one-world NPC: idle without Tick; usable from player or UI actions.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallWorldNPC : public AActor {
 GENERATED_BODY()
public:
 AMoonfallWorldNPC();
 // Optional authored splash, dropped-food and cleanup presentation.
 // This event never changes currency, inventory, recovery or collision.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Inn|Presentation")
 void OnInnSpill(bool bDrink);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Inn|Presentation")
 void OnInnSpillCleaned(bool bDrink);
 // Edge-triggered kitchen magic presentation; no new actor or gameplay reward.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Inn|Presentation")
 void OnArcaneKitchenChanged(bool bCooking);
 // Local reaction only: authored glance, gesture or brief spoken line.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Inn|Presentation")
 void OnNearbyInnSpill(bool bDrink);
 // Merchants, blacksmiths, innkeepers and quest givers are protected.
 // Authored quest roles outside the native contract catalog must opt in.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Combat")
 bool bEssentialQuestGiver=false;
 UPROPERTY(EditAnywhere, Category="Moonfall|NPC|Quest", meta=(ClampMin="-1",ClampMax="45"))
 int32 DragonContractId=-1;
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
 // Art direction metadata for individually authored adult guest wardrobes.
 // Does not toggle meshes, change anatomy, or affect gameplay.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Presentation")
 FName PrivateGuestWardrobeProfile=NAME_None;
 // Separate authored common-room appearance; default guests are unchanged.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Presentation")
 FName CommonRoomGuestWardrobeProfile=NAME_None;
 // Optional authored skeletal presentation; the native collision body remains unchanged.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Presentation")
 TObjectPtr<UMoonfallActorRigComponent> CharacterRig;
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 // One world-level timer (not per-NPC Tick) drives small local routines.
 void AdvanceLivingRoutine(float Now, const FVector& HeroLocation,
                          bool bInConversation=false, int32 HeroBond=0, bool bAllowLocalGuide=false, bool bHoldCompanion=false, const FVector* InnGatheringPoint=nullptr, bool bInnEventLead=false, AMoonfallWorldNPC* InnPantry=nullptr);
 // Updated only by the bounded world pulse; an intent is not an animation or combat command.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 FString LivingIntent;
 // Stable authored cue identity, even if an optional montage is unavailable.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Presentation")
 FName DesiredActivityPresentationCue=NAME_None;
 // Transient presentation state only; never used as player hostility or combat authority.
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FName GetAmbientSocialReaction() const;
 void RecordAmbientSocialReaction(FName Reaction,double DurationSeconds);
 // Indirect reports are not firsthand danger and cannot trigger arrest or combat.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 bool bReviewingCombatReport=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Ambient")
 bool bUsePersonalityRoutines=true;
 // Trusted scouts may offer short-range voluntary assistance; no automatic party recruitment.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Ambient")
 bool bAllowLocalScoutGuidance=true;
 // Refreshed by the existing budgeted world pulse, not per-frame Tick.
 void RefreshLocalWelfare(const AMoonfallHeroPawn* Hero,float Now);
 void AdvanceNutrition(float Now,bool bOccupied,bool bPreferInnMeal=false,bool bPreferInnDrink=false);
 bool HasDeferredInnVisit(float Now,bool bDrink) const;
 bool IsInnkeeper() const {return SocialRole==FName(TEXT("Innkeeper"))&&!bAmbientVisitor;}
 int32 GetInnPortions(float Now) const;
 bool RecordInnService(int32 Service,float Now,bool bNotify=true);
 bool CommitInnService(int32 Service,float Now,TFunctionRef<bool()> CommitPayment);
 bool CanPrepareInnBatch(float Now) const;
 float GetInnCookPrepRemaining(float Now) const;
 // Read-only ETA for an unfulfilled order; -1 means unavailable.
 float GetInnOrderWait(float Now,int32 Portions) const;
 bool ReplenishInnFromCook(const AMoonfallWorldNPC* Cook,float Now);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Inn")
 int32 InnGuestsServed=0;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Inn")
 void OnInnServiceCompleted(int32 Service);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Inn")
 bool bWearingLodgingNightwear=false;
 // Assigned lodging is separate from player purchases and pantry inventory.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Inn")
 bool bGuestRoomAssigned=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Inn")
 FVector GuestEntranceOffset=FVector(0.f,220.f,0.f);
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Inn")
 FVector GuestReceptionOffset=FVector(0.f,95.f,0.f);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Inn")
 void OnGuestRoomAssigned();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Inn")
 void OnLodgingNightwearChanged(bool bNightwear);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 bool bEatingMeal=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 bool bUsingFoodSource=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 int32 FoodDiet=0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 int32 MealsEaten=0;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Nutrition")
 void OnMealFinished();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 bool bDrinking=false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 int32 DrinkKind=0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 int32 DrinksTaken=0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Nutrition")
 bool bUsingWaterSource=false;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Nutrition")
 void OnDrinkFinished();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 int32 LocalWelfareScore=0;
 int32 GetLocalRegionalDanger() const;
 void WitnessNearbyDanger(float Now);
private:
 // Edge-triggered authored reaction; not saved and never drives gameplay.
 FName LastEnvironmentPresentationCue = NAME_None;
 MoonfallAINutrition::FState Nutrition,Hydration;
 int32 InnStockCycle=-1,InnPortionsRemaining=12;
 bool bInnStockTransactionInProgress=false;
 int32 LastInnCookBatchCycle=-1, PantryPrepCycle=-1;
 float PantryPrepStart=-1.f, PantryPrepLast=-1.f;
 TWeakObjectPtr<AMoonfallWorldNPC> PantryPrepOwner;
 TWeakObjectPtr<AMoonfallWorldNPC> PantryActiveCook;
 TWeakObjectPtr<AActor> FoodPortion;
 bool bFoodGenerated=false;
 FVector NearbyDrinkBank=FVector::ZeroVector;
 TWeakObjectPtr<AActor> NearbyDrinkVolume;
 float NextDrinkSourceScanAt=-1.f;
 FName AmbientSocialReaction=NAME_None;
 double AmbientSocialReactionUntil=0.0;
 FName LastPatronPresentationCue=NAME_None;
 FName CurrentInnCommunityEvent=NAME_None;
 FName CurrentInnEntertainmentRole=NAME_None;
 FName LastStaffPresentationCue=NAME_None;
 // Logical duty remains separate from optional montage playback.
 FName ActiveActivityPresentationCue=NAME_None;
 bool bActivityCueCompleted=false;
 double ActivityCueRetryUntil=-1.0;
 double NextActivityCueAttempt=-1.0;
 void RefreshActivityPresentation(FName DesiredCue,double Now);
 UPROPERTY() TObjectPtr<UStaticMesh> KitchenSphereMesh;
 UPROPERTY() TObjectPtr<UStaticMesh> KitchenCylinderMesh;
 UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> KitchenFamiliarParts;
 void RefreshKitchenFamiliar(bool bCooking,const FVector& Observer,float Now);
 void ClearKitchenFamiliar();
 void AnimateKitchenFamiliar();
 FTimerHandle KitchenAnimationTimer;
 UPROPERTY() TObjectPtr<UStaticMesh> ForgeCubeMesh;
 UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> ForgeVisualParts;
 FTimerHandle ForgeAnimationTimer;
 void RefreshForgeVisual(bool bWorking,const FVector& Observer);
 void AnimateForgeVisual();
 void ClearForgeVisual();
 bool bNoticedNearbyInnSpill=false;
 bool bReturningFromInn=false;
 float LodgingChangeStartedAt=-1.f;
 bool bGuestReachedEntrance=false;
 float GuestCheckInStartedAt=-1.f;
 void SetLodgingNightwear(bool bNightwear);
 int64 LastServedInnVisit=-1;
 int64 LastDeferredInnVisit=-1; // abandoned visit, never recorded as served
 float LastInnServingAt=-1.f;
 float LastInnRoutineAt=-1.f;
 float NextLocalWelfareRefreshAt=-1.f;
 int32 CachedChronicleRegime=0; // runtime only, refreshed by the existing pulse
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
 float LastDangerAt = -1000.f;
 FVector AuthoredHomeLocation = FVector::ZeroVector;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") UStaticMeshComponent* Body;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FText DisplayName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FText Greeting;
 // Authored exact-text recordings only: dynamic replies remain text unless matched.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|NPC|Voice") TMap<FString,TObjectPtr<USoundBase>> DialogueRecordings;
 USoundBase* FindDialogueRecording(const FString& SpokenText) const;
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
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Presentation")
 FMoonfallResidentExpressionSample GetResidentExpressionSample(const AMoonfallHeroPawn* Hero) const;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 EMoonfallNpcMood LastConversationMood=EMoonfallNpcMood::Calm;
 // Ancestry changes social dialogue but never overwrites earned reputation.
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Race") bool SharesRaceWith(const AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC") FString GetCurrentActivity() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FString GetSocialTemperament() const;
 // Explicit authoring preferences: romantic consent never follows from trust alone.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Affection") bool bAcceptFriendlyAffection=true;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Affection") bool bAdultRomanticCharacter=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Affection") bool bOpenToHeroRomance=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC|Affection") FName RomanticPartnerId=NAME_None;
 bool IsAffectionReady() const;
 void RecordAffectionCooldown();
 FString RequestHeroAffection(AMoonfallHeroPawn* Hero,int32 Choice);
 void PresentAffection(AActor* Other,FName Gesture);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Affection")
 void OnAffectionGesture(AActor* Other,FName Gesture);
 double LastAffectionAt=-1000.0;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FString GetPersonalInterest() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FString GetPersonalAspiration() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FName GetInnCommunityEvent() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FString GetInnRegionalTradition() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FName GetInnkeeperScheduledEvent() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Ambient") FName GetInnEntertainmentRole() const;
 // Optional cosmetic presentation. None/None ends the previous role.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnInnEntertainmentChanged(FName Event,FName Role);
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC") FName FactionId = FName(TEXT("Wanderers"));
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|NPC", meta=(ClampMin="50.0", ClampMax="400.0")) float InteractRange = 240.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") int32 InteractionCount = 0;
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC") bool TryTalk(AMoonfallHeroPawn* Hero);
 // Optional presentation hook for successful NPC-to-NPC exchanges.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnAmbientNewsShared(FName ListenerId,FText ListenerName);
 // Optional cosmetic conversation/gesture; no authored assets required by AI.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnAmbientConversation(FName ListenerId,FText ListenerName,FName RelationshipTone,FName SocialContext);
 // Read by the existing ambient event; never overwrites player dialogue.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 FText LastPeerDialogueLine;
 // Optional two subsequent lines of the same exchange, read by the original event.
 // Empty on news, conflict, affection or standalone group acknowledgments.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 FText LastPeerReplyLine;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Ambient")
 FText LastPeerClosingLine;
 // Optional third-party acknowledgement of a verified public social exchange.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnAmbientGroupListener(FName SpeakerId,FName ListenerId,FName SocialContext);
 // Optional presentation event after a successful nonlethal assist.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Ambient")
 void OnCompanionSupportStrike();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC") void OnDialogueStarted(AMoonfallHeroPawn* Hero, FText SpokenGreeting);
};
