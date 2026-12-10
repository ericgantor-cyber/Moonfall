#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MoonfallPersistentSave.h"
#include "MoonfallJourneySavePolicy.h"
#include "MoonfallOmniattack.h"
#include "MoonfallCombatInputBuffer.h"
#include "MoonfallFirstlightTutorial.h"
#include "MoonfallSpellBook.h"
#include "MoonfallTalentRules.h"
#include "MoonfallPerformanceAudit.h"
#include "MoonfallBugBreadcrumbs.h"
#include "MoonfallQuestJournal.h"
#include "MoonfallGearAdvisorPolicy.h"
#include "MoonfallFishing.h"
#include "MoonfallVoiceDialoguePolicy.h"
#include "MoonfallLocalDialogueAI.h"
#include "MoonfallMoney.h"
#include "MoonfallAttributes.h"
#include "MoonfallSkillMastery.h"
#include "MoonfallRuneSockets.h"
#include "TimerManager.h"
#include "Engine/OverlapResult.h"
#include "MoonfallHeroPawn.generated.h"
class USpringArmComponent;
class UCameraComponent;
class USceneComponent;
class UNavigationInvokerComponent;
class UAnimMontage;
class USoundBase;
class USoundAttenuation;
class USoundConcurrency;
class AMoonfallEnemy;
class AMoonfallUnrealGameMode;
class AMoonfallWorldNPC;
class AMoonfallCheckpointShrine;
class UStaticMeshComponent;
class USkeletalMesh;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UMoonfallActorRigComponent;
class USkeletalMeshComponent;
class UPointLightComponent;
class UNiagaraSystem;
class UNiagaraComponent;
class SWidget;
class SEditableTextBox;
class UGameViewportClient;
class AMoonfallDivineCouncil;
class FMoonfallLocalVoice;
class FMoonfallLocalDialogueAI;
// Runtime-only, explicitly registered visual equipment. Never owns item stats.
struct FMoonfallEquipmentVisualEntry
{
 TWeakObjectPtr<UStaticMeshComponent> Component;
 TWeakObjectPtr<USkeletalMesh> FittedBody;
 TWeakObjectPtr<UStaticMesh> FittedPiece;
 FName FittedSocket = NAME_None;
 int32 Slot = INDEX_NONE;
 int32 ItemCode = 0;
 int32 LastItemCode = 0;
 int32 MagicalStyle = INDEX_NONE;
 bool bOriginalVisibility = true;
 bool bAppearanceEnabled = true;
 FName CoverageGroup = NAME_None;
 int32 LayerPriority = 0;
};

// Pure visibility policy shared by the wardrobe refresh and native tests.
// Only valid worn pieces contribute; independent pieces never compete.
struct FMoonfallWardrobeLayerPolicy
{
 void Offer(FName Group, int32 Priority, bool bWorn)
 {
  if (!bWorn || Group.IsNone() || Priority < 0 || Priority > 255) return;
  int32& Highest = HighestLayer.FindOrAdd(Group);
  Highest = FMath::Max(Highest, Priority);
 }

 bool Shows(FName Group, int32 Priority, bool bWorn) const
 {
  if (!bWorn || Priority < 0 || Priority > 255) return false;
  if (Group.IsNone()) return Priority == 0;
  const int32* Highest = HighestLayer.Find(Group);
  return Highest && Priority == *Highest;
 }
 private:
 TMap<FName, int32, TInlineSetAllocator<64>> HighestLayer;
};

// Preference state, not actual visibility (which also depends on layering).
UENUM(BlueprintType)
enum class EMoonfallEquipmentAppearanceState : uint8
{
 Unavailable,
 Enabled,
 Disabled,
 Mixed
};

// Independent clothing coverage for an explicitly authored adult modular custom player.
UENUM(BlueprintType)
enum class EMoonfallBodyCoverage : uint8
{
 Clothed,
 Underwear,
 Unclothed
};

// Optional explicit item-code binding; these are not rarity or stat tiers.
UENUM(BlueprintType)
enum class EMoonfallWeaponMoveset : uint8
{
 BalancedSword=0,
 Greatsword=1,
 DuelistBlade=2,
 Daggers=3,
 Staff=4,
 Wand=5,
 Spellblade=6,
 ArcaneFocus=7
};

// Inclusive tier range, restricted to the same canonical slot/trait/rarity.
// An explicit code binding overrides a range. Conflicting ranges fall back.
USTRUCT(BlueprintType)
struct FMoonfallWeaponProgressionMoveset
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 int32 FirstItemCode=0;
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 int32 LastItemCode=0;
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 EMoonfallWeaponMoveset Moveset=EMoonfallWeaponMoveset::BalancedSword;
};

UENUM(BlueprintType)
enum class EMoonfallShieldStyle : uint8
{
 None=0,
 RoundShield=1,
 Buckler=2,
 KiteShield=3,
 TowerShield=4
};

// Inclusive shield progression range, same canonical slot/trait/rarity.
USTRUCT(BlueprintType)
struct FMoonfallShieldProgressionStyle
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment|Shield")
 int32 FirstItemCode=0;
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment|Shield")
 int32 LastItemCode=0;
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment|Shield")
 EMoonfallShieldStyle Style=EMoonfallShieldStyle::None;
};

// Optional authored animations indexed by the existing four attack angles.
// Missing entries preserve the hero's existing animation assets.
USTRUCT(BlueprintType)
struct FMoonfallWeaponMontageSet
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TArray<TObjectPtr<UAnimMontage>> AngleMontages;
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TArray<TObjectPtr<UAnimMontage>> FinisherAngleMontages;
 // Five confirmed execution slots (cross, counter, sweep, spin, overhead).
 // Unlike angle montages, these only play after a verified defeat.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TArray<TObjectPtr<UAnimMontage>> ExecutionMontages;
 // Alternate five slots for a different take on each confirmed execution.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TArray<TObjectPtr<UAnimMontage>> AlternateExecutionMontages;
 // Optional authored contact sounds indexed by the same five execution styles.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TArray<TObjectPtr<USoundBase>> ExecutionImpactSounds;
 // Optional: six schools each for left, right and dual casts. Null slots
 // retain the existing hero presentation and never affect combat timing.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TArray<TObjectPtr<UAnimMontage>> CastMontages;
 // Optional six-school burst on a validated hero mesh socket.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TArray<TObjectPtr<UNiagaraSystem>> CastBurstSystems;
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 FName CastBurstSocket=NAME_None;
};

UCLASS()
class MOONFALLUNREAL_API AMoonfallHeroPawn : public ACharacter
{
 GENERATED_BODY()
public:
 AMoonfallHeroPawn();
 // Only explicit valid offhand item bindings provide shield protection.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Equipment|Shield")
 TMap<int32,EMoonfallShieldStyle> ShieldStyles;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Equipment|Shield")
 TArray<FMoonfallShieldProgressionStyle> ShieldProgressionStyles;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Shield")
 EMoonfallShieldStyle GetEquippedShieldStyle() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Shield")
 float GetEquippedShieldProtection() const;
 // Shared capped equipment protection; excludes transient combat defenses.
 float GetEquipmentArmorMitigation(bool bIncludeShield=true) const;
 // Bind only validated weapon codes in authored class defaults. Missing
 // entries preserve legacy combat; this map does not change save formats.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TMap<int32,EMoonfallWeaponMoveset> WeaponMovesets;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Combat|Weapon", meta=(TitleProperty="FirstItemCode"))
 TArray<FMoonfallWeaponProgressionMoveset> WeaponProgressionMovesets;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Combat|Weapon")
 TMap<EMoonfallWeaponMoveset,FMoonfallWeaponMontageSet> WeaponMontageSets;
 UFUNCTION(BlueprintPure, Category="Moonfall|Combat|Weapon")
 EMoonfallWeaponMoveset GetEquippedWeaponMoveset() const;
 EMoonfallWeaponMoveset GetWeaponMovesetForCode(int32 Code) const;
 FString GetWeaponItemLabel(int32 Code) const;
 // UI hides the old chain when the validated equipped weapon changes.
 bool IsSwordFlowForEquippedWeapon() const;
 // Stable native class policy, independent of possession timing or editable tags.
 virtual bool UsesCustomPlayerSaveSlot() const { return false; }
 virtual bool UsesCustomPlayerPilotSaveSlot() const { return false; }
 const FString& MoonfallWorldSlot() const;
 // Optional cosmetic-only rig; native collision and combat are unchanged.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Character|Presentation")
 TObjectPtr<UMoonfallActorRigComponent> CharacterRig;

 // Register a pre-authored, noncolliding static mesh already attached to the
 // character mesh. Multiple pieces may represent one item.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool RegisterEquipmentVisual(UStaticMeshComponent* Visual, int32 Slot, int32 ItemCode);

 // Optional authored coverage group: only the highest worn priority is
 // shown. Equal priority pieces coexist; NAME_None remains independent.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool RegisterLayeredEquipmentVisual(UStaticMeshComponent* Visual, int32 Slot, int32 ItemCode, FName CoverageGroup, int32 LayerPriority);

 // Optional inclusive tier range within one canonical item family.
 // Both endpoints must be real valid codes for the same slot/trait/rarity.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool RegisterProgressionEquipmentVisual(UStaticMeshComponent* Visual, int32 Slot, int32 FirstItemCode, int32 LastItemCode, FName CoverageGroup, int32 LayerPriority);

 // Optional style-wide cosmetic binding for an existing fitted weapon mesh.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool RegisterMagicalWeaponVisual(UStaticMeshComponent* Visual, EMoonfallWeaponMoveset Style, FName CoverageGroup, int32 LayerPriority);

 // Cosmetic readout of the actual existing school attunement bonus.
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Appearance")
 float GetWeaponAttunementVisualStrength(int32 School) const;

 static bool MatchesEquipmentVisualCode(int32 Slot, int32 FirstItemCode, int32 LastItemCode, int32 WornCode);

 // Release management; restore the original visibility when still safe.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool UnregisterEquipmentVisual(UStaticMeshComponent* Visual);

 // Explicitly approve an existing piece/socket for the current body after
 // authoring verifies its fit. Does not alter item, layer or geometry.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool RefitEquipmentVisual(UStaticMeshComponent* Visual);

 // Runtime-only cosmetic preference for a registered, fitted piece.
 // Disabled pieces neither display nor suppress other layers.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool SetEquipmentAppearanceEnabled(UStaticMeshComponent* Visual, bool bEnabled);

 // UI controls operate on the currently validated worn item in a slot.
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Appearance")
 EMoonfallEquipmentAppearanceState GetEquipmentSlotAppearanceState(int32 Slot) const;

 // Pure aggregation shared by slot queries and frame snapshots.
 static EMoonfallEquipmentAppearanceState AccumulateAppearanceState(EMoonfallEquipmentAppearanceState Current, bool bEnabled)
 {
  using State = EMoonfallEquipmentAppearanceState;
  const State Piece = bEnabled ? State::Enabled : State::Disabled;
  if (Current == State::Unavailable) return Piece;
  return Current == Piece ? Current : State::Mixed;
 }

 // Read-only one-pass snapshot for character HUD; never cached across frames.
 void GetEquipmentAppearanceSnapshot(TArray<EMoonfallEquipmentAppearanceState>& OutStates) const;

 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool SetEquipmentSlotAppearanceEnabled(int32 Slot, bool bEnabled);

 // Opt-in local presentation only. Original hero meshes and equipped items
 // are never modified. An unclothed body requires explicitly authored assets
 // and a separate affirmative mature-content choice from the player.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Equipment|Appearance")
 bool bEnableAdultModularWardrobe=false;

 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment|Appearance")
 bool SetCustomPlayerBodyCoverage(EMoonfallBodyCoverage Coverage, bool bAllowAdultUnclothed=false);
 bool GetCustomPlayerBodyCoverage(EMoonfallBodyCoverage& OutCoverage) const;
 bool CanUseWardrobeFooter() const;
 bool IsWardrobeRevealArmed() const;
 bool StepCustomPlayerCoverage();
 static bool GetWardrobeFooterButton(float L,float T,float W,float H,FBox2D& Bounds){
  if(!FMath::IsFinite(L)||!FMath::IsFinite(T)||!FMath::IsFinite(W)||!FMath::IsFinite(H)
     ||W<360.f||H<360.f)return false;
  Bounds=FBox2D(FVector2D(L+15.f,T+H-57.f),FVector2D(L+W-15.f,T+H-32.f));
  return true;
 }

 // Shared character header button geometry. Compact layout keeps title and close clear.
 static bool GetAppearanceHeaderButton(float PanelLeft, float PanelTop, float PanelWidth,
     int32 Slot, FBox2D& OutBounds)
 {
  if (!FMath::IsFinite(PanelLeft) || !FMath::IsFinite(PanelTop)
      || !FMath::IsFinite(PanelWidth) || PanelWidth < 360.f || (Slot != 3 && Slot != 10))
   return false;
  const float Width = PanelWidth < 600.f ? 80.f : 106.f;
  const float X = PanelLeft + PanelWidth - 56.f - Width - (Slot == 3 ? Width + 6.f : 0.f);
  const float Y = PanelTop + 14.f;
  OutBounds = FBox2D(FVector2D(X, Y), FVector2D(X + Width, Y + 28.f));
  return true;
 }

private:
 using FGarmentParts=TArray<USkeletalMeshComponent*,TInlineAllocator<8>>;
 bool CollectCustomPlayerGarments(FGarmentParts& Outer,FGarmentParts& Under) const;
 double WardrobeRevealUntil=-1.0;
 TArray<FMoonfallEquipmentVisualEntry> EquipmentVisualEntries;
 double NextEquipmentVisualRefreshAt = 0.0;
 bool IsOwnedEquipmentVisual(const UStaticMeshComponent* Visual) const;
 bool IsSafeEquipmentVisual(const UStaticMeshComponent* Visual) const;
 bool MatchesEquipmentVisualFit(const FMoonfallEquipmentVisualEntry& Entry) const;
 bool MatchesEquipmentVisualEntryCode(const FMoonfallEquipmentVisualEntry& Entry,int32 Code) const;
 bool RegisterEquipmentVisualEntry(UStaticMeshComponent* Visual,int32 Slot,int32 FirstCode,int32 LastCode,int32 MagicalStyle,FName CoverageGroup,int32 LayerPriority);
 bool CanAccessEquipmentAppearance() const;
 void RefreshEquipmentVisuals();
 // Optional material synchronization retries after mesh swaps and respawns.
 double NextImmersionVisualRefreshAt = 0.0;
 void RefreshImmersionVisual(bool bForce);
 // Independent, non-colliding cosmetic components; never replace the hero rig.
 UPROPERTY(Transient) UStaticMesh* MoralityAdornmentMesh=nullptr;
 UPROPERTY(Transient) TArray<UStaticMeshComponent*> MoralityAdornmentPieces;
 UPROPERTY(Transient) UPointLightComponent* MoralityCrownGlow=nullptr;
 UPROPERTY(Transient) UNiagaraComponent* MoralityCrownFire=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Morality|Appearance") UMaterialInterface* RadiantAdornmentMaterial=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Morality|Appearance") UMaterialInterface* AbyssalAdornmentMaterial=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Morality|Appearance") UNiagaraSystem* CrownFireSystem=nullptr;
 // Optional normalized 100-cm cosmetic meshes, local +Z from base toward tip.
 // Existing engine geometry remains the fallback; original hero art is untouched.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Morality|Appearance") UStaticMesh* SeraphFeatherMesh=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Morality|Appearance") UStaticMesh* SeraphCrownSpireMesh=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Morality|Appearance") UNiagaraSystem* SeraphCrownFireSystem=nullptr;
 double NextMoralityAdornmentRepairAt=0.0;
 int32 CurrentMoralityAdornmentStage=0;
 void RefreshMoralityAdornments();
 void ClearMoralityAdornments();

public:
 // Runtime navigation generated near the player, not over the full 30-dungeon
 // world at startup. Requires Dynamic Recast and level NavMeshBoundsVolumes.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Navigation")
 UNavigationInvokerComponent* DungeonNavigationInvoker;
 virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
 virtual void BeginPlay() override;
 virtual void PossessedBy(AController* NewController) override;
 virtual void UnPossessed() override;
 virtual bool TeleportTo(const FVector& DestLocation, const FRotator& DestRotation, bool bIsATest=false, bool bNoCheck=false) override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void CheckJumpInput(float DeltaTime) override;
 // Runtime water state; never serialized to character or checkpoint saves.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 float Oxygen = 100.f;
 // Runtime-derived from validated equipment; shared with the HUD.
 float WaterBreathScale = 1.f;
 float WaterBreathExertion = 1.f;
 float WaterTonicRemaining = 0.f;
 float WaterSwimScale = 1.f;
 MoonfallFishing::FSession Fishing;
 FVector FishingOrigin=FVector::ZeroVector;
 FVector FishingBobber=FVector::ZeroVector;
 TWeakObjectPtr<class APhysicsVolume> FishingWaterVolume;
 bool IsFishingWaterValid(bool bCheckSight) const;
 float FishingNoticeUntil=0.f;
 bool bFishingCaught=false;
 MoonfallFishing::EEndNotice FishingEndNotice=MoonfallFishing::EEndNotice::None;
 void CancelFishingWithFeedback();
 // Optional authored audio assets. No implicit playback or asset load.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Fishing") USoundBase* FishingCastSound=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Fishing") USoundBase* FishingBiteSound=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Fishing") USoundBase* FishingReelSound=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Fishing") USoundBase* FishingCatchSound=nullptr;
 UPROPERTY(BlueprintReadOnly, Transient, Category="Moonfall|Fishing") int32 FishingVisualStage=0;
 void SyncFishingPresentation(bool bCaught=false);
 int32 FishingSchoolId=-1;
 int32 FishingProvince=-1;
 int32 RegionalWaypoint=-1;
 FVector RegionalWaypointLocation=FVector::ZeroVector;
 uint32 RegionalWaypointAvailable=0;
 void RefreshRegionalWaypoints();
 void SelectRegionalWaypoint(int32 Id);
 void StepRegionalWaypoint(int32 Direction);
 bool HasRegionalWaypoint() const;
 int32 GetCurrentRegionalWaterProvince() const;
 bool bCharacterProfessionsPageOpen=false;
 int32 ProfessionScroll=0;
 void StepProfessionScroll(int32 Direction);
 bool HasWaterProfessionsPage() const;
 void StepCharacterPage(int32 Direction);
 struct FNearbyFishingSchool {
  FVector Position=FVector::ZeroVector;
  int32 Species=-1;
  int32 Remaining=0;
 };
 TArray<FNearbyFishingSchool> NearbyFishingSchools;
 float NextFishingSchoolScan=0.f;
 void RefreshFishingSchools(float Now);
 bool CanContinueFishing() const;
 bool TryFishingAction();
 bool TryMouseFishingAction();
 void FishingAction();
 TWeakObjectPtr<class APlayerController> FishingPointerOwner;
 void ReleaseFishingPointer();
 // Hold-to-show local gameplay pointer; separate from fishing and menu ownership.
 TWeakObjectPtr<class APlayerController> BackpackPointerOwner;
 bool CanUseBackpackPointer() const;
 void BeginBackpackPointer();
 void ReleaseBackpackPointer();
 void GetWaterTraversalBonuses(float& OutBreath, float& OutSwim) const;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 bool bWaterSwimming = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 bool bWaterSubmerged = false;
 // Camera depth drives presentation independently of the hero's breathing.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 float WaterCameraDepth = 0.f;
 // Eye depth for readable navigation, independent of camera placement.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 float WaterBreathingDepth = 0.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 float WaterStrokeSpeed = 0.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 float WaterVerticalSpeed = 0.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 float WaterCurrentStrength = 0.f;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Water")
 void OnSwimmingStateChanged(bool bSwimming, bool bSubmerged);
 // Optional presentation pivot for authored underwater effects. Never reparent
 // the original hero mesh or use this transform for hit detection.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Water")
 USceneComponent* SwimPoseAnchor=nullptr;
 void RefreshSwimPose();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category="Moonfall|Water")
 bool bInsideAirPocket = false;
 TArray<TWeakObjectPtr<class AMoonfallAirPocket>> NearbyAirPocketCandidates;
 // Scratch arrays retain capacity but never retain live query entries between frames.
 TArray<AActor*> AirPocketActorScratch;
 TArray<FOverlapResult> AirPocketOverlapScratch;
 FVector LastAirPocketQueryEye=FVector::ZeroVector;
 double LastAirPocketQueryTime=-1.0;
 // Advisory only; never grants breathing or moves the hero.
 TWeakObjectPtr<class AMoonfallAirPocket> GuidedAirPocket;
 double LastAirGuideTime=-1.0;
 void RefreshAirPocketGuide();
 bool GetAirPocketGuide(FVector& Direction,float& DistanceMeters) const;
 // Tap-to-toggle vertical swimming; no sustained key hold required.
 int32 WaterVerticalIntent = 0;
 bool CanSteerSwimming() const;
 float DrowningExposureSeconds = 0.f;
 bool bApplyingDrowningDamage = false;
 // One-shot, save-safe placement for arenas spawned after hero BeginPlay.
 void TryPlaceNewCharacterAtSanctuary();
 bool bStartingSanctuaryPlaced = false;
 // Fresh-character, optional onboarding only; not persisted in world saves.
 MoonfallFirstlightTutorial::FProgress FirstlightTutorial;
 void RecordFirstlightAction(MoonfallFirstlightTutorial::EAction Action);
 // Cache the authored sanctuary world position once on load, not per HUD frame.
 void CacheStartingSanctuaryAnchor();
 bool bHasStartingSanctuaryAnchor = false;
 FVector StartingSanctuaryAnchor = FVector::ZeroVector;
 bool IsNearStartingSanctuary() const;
 bool IsRecentlyInCombatForAmbientAI() const;
 AMoonfallEnemy* GetRecentCompanionAssistTarget(float& Age) const;
 // Original Moonfall set themes use existing Force/Ward/Focus traits
 // on three equipped slots. No changes to encoded item IDs or saved gear.
 // Twelve persistent fantasy ancestries. Choice locks on first selection.
 // Opt-in custom player only. Never tag Z, Nyra, or their original meshes.
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") bool HasCustomPlayerPhysique() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") float GetPlayerMuscle() const {return PlayerMuscle;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") float GetPlayerConditioning() const {return PlayerConditioning;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") float GetPlayerUpperBody() const {return PlayerUpperBody;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") float GetPlayerCore() const {return PlayerCore;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") float GetPlayerLegs() const {return PlayerLegs;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") FString GetPlayerPhysiqueSummary() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique") bool HasPlayerPhysiqueVisuals() const;
 // Game-thread read-only snapshot for custom AnimBlueprints. Never use the
 // pawn getter from a worker-thread animation evaluation.
 UFUNCTION(BlueprintPure, Category="Moonfall|Physique")
 bool GetPlayerPhysiquePresentation(float& UpperBody,float& Core,float& Legs,float& Conditioning) const;
 // Read-only copy to a separate explicitly tagged custom preview mesh.
 bool ApplyPlayerPhysiqueToPreview(USkeletalMeshComponent* Preview) const;
 // Call when the custom body mesh is assigned or replaced.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Physique") void RefreshPlayerPhysique();
 // Only an explicitly tagged player body may receive a reviewed compatible mesh.
 // Pure asset preflight shared by live assignment and native asset tests.
 static bool IsCompatibleCustomPlayerPhysiqueBody(const USkeletalMesh* Previous,const USkeletalMesh* NewBody,bool bHasAnimationInstance);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Physique") bool AssignCustomPlayerPhysiqueBody(USkeletalMesh* NewBody);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Race") int32 RaceId = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Race") bool bRaceChosen = false;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Race") bool ChooseRace(int32 NewRaceId);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool SaveCustomPlayerIdentity(const FString& Given,const FString& Surname,int32 Background);
 // Single transaction for the reviewed custom character; never locks ancestry on failure.
 bool FinalizeCustomCharacter(int32 NewRaceId,const FString& Given,const FString& Surname,int32 Background,
    const TArray<int32>& Draft,const TArray<int32>& Hair,const TArray<int32>& Markings,FString& Error);
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 UFUNCTION(BlueprintPure, Category="Moonfall|Character|Identity")
 FString GetSavedCharacterName(bool bFullName=true) const;
 FString GetCustomPlayerGivenName() const {return CustomPlayerGivenName;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 FString GetCustomPlayerSurname() const {return CustomPlayerSurname;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 int32 GetCustomPlayerBackground() const {return CustomPlayerBackground;}
 static bool ValidCustomPlayerIdentity(const FString& Given,const FString& Surname,int32 Background);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool SaveCustomAppearanceDraft(const TArray<int32>& Draft);
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 TArray<int32> GetCustomAppearanceDraft() const {return CustomAppearanceDraft;}
 static bool ValidCustomAppearanceDraft(const TArray<int32>& Draft);
 static bool ValidCustomCommittedShape(const TArray<int32>& Shape);
 TArray<int32> GetCustomCommittedShape() const {return CustomCommittedShape;}
 TArray<int32> GetCustomCommittedColors() const {return CustomCommittedColors;}
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool CommitCustomPlayerShape(const TArray<int32>& Draft);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 void RefreshCustomPlayerShape();
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 FString GetCustomGarmentFitSummary() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 FString GetCustomCreatorAssetSummary();
 void RefreshCustomGarmentFit();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool CommitCustomPlayerColors(const TArray<int32>& Draft);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 void RefreshCustomPlayerColors();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool CommitCustomPhysiqueBaseline(const TArray<int32>& Draft);
 static bool ValidCustomPhysiqueBaseline(const TArray<int32>& Values);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool CommitCustomHair(int32 Hair,int32 FacialHair);
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 TArray<int32> GetCustomHairChoices() const {return CustomHairChoices;}
 int32 GetCustomHairMask(int32 Group);
 void RefreshCustomHair();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool CommitCustomMarkings(const TArray<int32>& Choices);
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 TArray<int32> GetCustomMarkings() const {return CustomMarkings;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 TArray<int32> GetCustomPhysiqueBaseline() const {return CustomPhysiqueBaseline;}
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") FString GetRaceName() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") int32 GetRaceMightBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") int32 GetRaceInsightBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") int32 GetRaceResolveBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") float GetRaceStaminaRegenBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") float GetRaceManaRegenBonus() const;
 // Live 12-ancestry passives and active-power details for the C character sheet.
 // Read-only: no new saved IDs, no new ability cooldowns, no character art.
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") FString GetRacePassiveSummary() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") FString GetRacePowerDescription() const;
 // Pre-confirmation read-only snapshot from the SAME 12 canonical runtime
 // profiles used by ChooseRace and actual Might/Insight/Resolve/regen.
 UFUNCTION(BlueprintPure, Category="Moonfall|Race")
 static FString PreviewGameplayAncestry(int32 CandidateRaceId);
 // Each ancestry receives a distinct on-demand combat power; no artwork changes.
 // Target-focused context interaction: RMB on NPC; pad D-pad up near NPC.
 // Choice buttons are implemented by UI using ChooseResidentContextAction.
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC") void OpenFocusedResidentContext();
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC") void CastRightMouse();
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC") bool ChooseResidentContextAction(int32 Choice);
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC") void CloseResidentContext();
 // Runtime-only voice conversation; never saved or enabled automatically.
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Voice") void ToggleResidentVoice();
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Voice") void OpenResidentTextDialogue();
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Voice") void StopResidentVoice();
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Voice") FString GetResidentVoiceStatus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Voice") FString GetResidentVoiceCaption() const {return ResidentVoiceCaption;}
 bool CanUseResidentVoice() const;
 void TickResidentVoice();
 void BeginResidentConversationTicker();
 void HandleResidentPhrase(const FString& Phrase);
 void SubmitResidentText(const FString& Text);
 void CloseResidentTextOverlay();
 TSharedPtr<SWidget> ResidentTextOverlay;
 TWeakObjectPtr<UGameViewportClient> ResidentTextViewport;
 TWeakObjectPtr<APlayerController> ResidentTextController;
 FString ResidentTextNotice;
 TSharedPtr<FMoonfallLocalVoice> ResidentVoice;
 TSharedPtr<FMoonfallLocalDialogueAI> ResidentVoiceAI;
 TArray<FMoonfallLocalDialogueTurn> ResidentAIHistory;
 FString ResidentAIPendingQuestion;
 bool bResidentLastReplyGenerated=false;
 struct FResidentLocalAIMemory {
  TWeakObjectPtr<AMoonfallWorldNPC> Resident;
  TArray<FMoonfallLocalDialogueTurn> Turns;
 };
 TArray<FResidentLocalAIMemory> ResidentLocalAIMemory;
 void RestoreResidentLocalAI(const AMoonfallWorldNPC* Resident);
 void RememberResidentLocalAI(AMoonfallWorldNPC* Resident);
 void ForgetResidentLocalAI(const AMoonfallWorldNPC* Resident);
 MoonfallVoiceDialogue::FDivineQuestion ResidentLastDivineQuestion;
 void ClearResidentAIContext();
 TWeakObjectPtr<AMoonfallWorldNPC> VoiceResident;
 FString ResidentVoiceCaption;
 MoonfallVoiceDialogue::FConversation ResidentVoiceConversation;
 // Pawn-local recall of topics only; weak actor identity prevents NPC mixups.
 struct FResidentVoiceRecall {
  TWeakObjectPtr<AMoonfallWorldNPC> Resident;
  MoonfallVoiceDialogue::FRecall Memory;
 };
 TArray<FResidentVoiceRecall> ResidentVoiceRecall;
 // Durable topic snapshots only after an explicit spoken save request.
 TMap<FName,int32> ResidentVoiceSavedTopics;
 bool CanPersistResidentVoice(const AMoonfallWorldNPC* Resident) const;
 bool UpdateSavedResidentVoiceTopic(AMoonfallWorldNPC* Resident,MoonfallVoiceDialogue::ETopic Topic,unsigned Topics=0);
 void RememberResidentVoiceTopic(AMoonfallWorldNPC* Resident,MoonfallVoiceDialogue::ETopic Topic);
 void ForgetResidentVoiceTopic(AMoonfallWorldNPC* Resident);
 void ClearResidentVoiceRecall();
 MoonfallVoiceDialogue::FRecall FindResidentVoiceRecall(const AMoonfallWorldNPC* Resident) const;
 bool bResidentVoiceUnavailable=false;
 EMoonfallGeminiStatus ResidentGeminiStatus=EMoonfallGeminiStatus::Ready;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC") void OnResidentContextOpened(AMoonfallWorldNPC* Resident, FText ResidentName, int32 QuestState, int32 SalvageCost);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC") void OnResidentContextClosed();
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC") void TalkToNearestNPC();
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Quest") void InteractWithNearestResidentQuest();
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC") AMoonfallWorldNPC* GetNearestResidentNPC() const;
 UPROPERTY(Transient) TWeakObjectPtr<AMoonfallWorldNPC> FocusedResident;
 bool bResidentContextOpen = false;
 bool bResidentMoralMenu=false;
 int32 PendingResidentMoralChoice=INDEX_NONE;
 bool CanOfferResidentMoralChoice() const;
 bool ChooseResidentMoralOutcome(int32 Choice);
 bool bResidentCompanionMenu=false;
 bool bResidentMerchantMenu=false;
 bool bMerchantSaleInProgress=false;
 int32 MerchantSellIndex=0;
 int32 MerchantSellCode=0;
 bool CanOpenCoinMerchant() const;
 bool CanTradeNewMerchantStock() const;
 void SelectMerchantSaleItem(int32 Direction);
 int64 GetMerchantSaleQuote() const;
 FString GetMerchantSaleItemText() const;
 bool SellMerchantItem();
 int32 MerchantTradeMode=0,MerchantStockIndex=0,MerchantStockLevel=1,MerchantBuybackIndex=0;
 TMap<FName,MoonfallMoney::FBuybackHistory> MerchantBuybackRecords;
 const MoonfallMoney::FBuybackHistory& GetMerchantBuybackHistory() const;
 int32 GetMerchantBuybackCode() const;
 int32 MerchantStockFaction=0,MerchantStockStanding=0;
 TArray<int64> MerchantRestockUtc={0,0,0,0};
 bool IsMerchantSpecialtySelected() const;
 int64 GetMerchantSpecialtyWait() const;
 int32 GetMerchantStockCount() const;
 FString GetMerchantStandingText() const;
 int32 GetMerchantChronicleRegime() const;
 int32 GetMerchantDiplomaticDiscount() const;
 int32 GetMerchantSupplyPercent() const;
 MoonfallMoney::FMarketQuote GetMerchantMarketQuote(int32 Code) const;
 int32 GetMerchantStockCode() const;
 int64 GetMerchantTradeQuote() const;
 FString GetMerchantTradeItemText() const;
 FString GetMerchantTradeQuoteText() const;
 bool BuyMerchantItem();
 bool bMerchantConfirmPending=false;
 int32 MerchantConfirmMode=-1,MerchantConfirmCode=0,MerchantConfirmIndex=-1;
 int64 MerchantConfirmPrice=0;
 int64 MerchantConfirmWallet=-1;
 FName MerchantConfirmResident=NAME_None;
 uint32 MerchantConfirmRevision=0;
 double MerchantConfirmAfter=0.0;
 uint64 MerchantConfirmLoadout=0;
 void ClearMerchantConfirmation();
 bool IsMerchantConfirmationCurrent() const;
 FString GetMerchantTradeStatusText() const;
 bool bResidentCompanionTalents=false;
 bool bResidentCompanionTraining=false;
 bool bResidentCompanionGear=false;
 int32 GetResidentContextRowCount() const;
 int32 GetDiplomaticDelegateZone() const;
 int32 GetDiplomaticChoiceBorder(int32 Choice) const;
 FString GetDiplomaticChoiceText(int32 Choice) const;
 bool EndorseRegionalTreaty(int32 Border);
 float GetResidentContextPanelHeight(float ViewportHeight) const;
 float GetResidentContextRowPitch(float PanelHeight) const;
 int32 GetResidentContextVisualRowCount() const;
 bool NavigateResidentContextHorizontal(int32 Direction);
 FBox2D GetResidentContextActionBounds(int32 Row,float PanelWidth,float PanelHeight) const;
 bool HasResidentContextPointerSurface(float ViewportWidth, float ViewportHeight) const;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") int32 ResidentContextSelection = 0;
 // -1 merchant, -2 paged recipe list, nonnegative recipe detail ID.
 int32 OceanRecipePage = -1;
 int32 OceanRecipeListPage=0;
 int32 OceanGeneratedRecipe=12;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") bool bResidentTurnInPending = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") float ResidentTurnInConfirmUntil = 0.f;
 float ResidentTurnInConfirmAfter = 0.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") FString ResidentFeedbackMessage;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC") float ResidentFeedbackUntil = 0.f;
 // Mouse click is context-sensitive: inventory/menus first, otherwise combat.
 void ResidentContextMouseClick();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|NPC|Quest") void OnResidentQuestFeedback(FText Message, bool bSuccess);

 // Reputation is a permanent value for recognized world factions.
 // Signed morality; only verified progression transactions may change it.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Morality") int32 MoralityAlignment=0;
 UFUNCTION(BlueprintPure, Category="Moonfall|Morality") int32 GetMoralityAlignment() const { return MoralityAlignment; }
 bool IsResidentDeathRecorded(const AMoonfallWorldNPC* Resident) const;
 // Read-only personal memory from the existing save ledger; no new entries.
 int32 GetResidentDialogueOutcome(FName ResidentId) const;
 bool HasResidentContractMemory(FName ResidentId) const;
 // Derived local welfare for the resident's authored settlement; no extra save field.
 UFUNCTION(BlueprintPure, Category="Moonfall|Morality") int32 GetSettlementWelfareScore(FName ResidentId) const;
 int32 GetRegionalPoliticalWelfare(int32 Zone) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Morality") bool HasResolvedMoralityChoice(FName DecisionId) const {return ResolvedMoralityChoices.Contains(DecisionId);}
private:
 UPROPERTY() TMap<FName,int32> ResolvedMoralityChoices;
public:
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Faction") TMap<FName, int32> FactionReputation;
 UFUNCTION(BlueprintPure, Category="Moonfall|Faction") int32 GetFactionReputation(FName Faction) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Faction") bool ChangeFactionReputation(FName Faction, int32 Delta);
 // One save-slot relationship per authored resident ID, never per spawned actor instance.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Bond") TMap<FName, int32> ResidentBonds;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Bond") int32 GetResidentBond(FName ResidentId) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Bond") bool ChangeResidentBond(FName ResidentId, int32 Delta);
 uint32 GetCompanionProfile(FName ResidentId) const;
 const FMoonfallCompanionPartyRecord& GetCompanionParty() const {return CompanionParty;}
 bool IsCompanionPartyRestoreReady() const {return bWorldProgressInitialized&&!bWorldProgressLoadInProgress&&!bPersistentSaveWritesBlocked;}
 bool CommitCompanionParty(const FMoonfallCompanionPartyRecord& Next);
 void UpdateCompanionVitals(FName ResidentId,float NewHealth,int64 AbilityReadyUtc);
 int32 GetCompanionGearCode(FName ResidentId,int32 Slot) const;
 int32 GetCompanionGearTier(FName ResidentId,int32 Slot) const;
 bool TradeCompanionGear(AMoonfallWorldNPC* Resident,int32 Slot,bool bReturn);
 bool ReportScoutDeeds(AMoonfallWorldNPC* Resident);
 // Internal authoritative transaction used by the companion GameMode APIs.
 bool CommitCompanionProfile(FName ResidentId,uint32 Profile);
 // One-shot racial resident contracts: 0 unavailable, 1 accepted, 2 completed.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|NPC|Quest") TMap<FName, int32> ResidentQuestStates;
 // Read-only quest eligibility shared by dialogue and Canvas/Blueprint UI.
 // Unknown designer-spawned residents can talk but cannot create unsaveable quests.
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Quest") bool SupportsResidentContract(FName ResidentId) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|NPC|Quest") int32 GetResidentQuestState(FName ResidentId) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Quest") bool AcceptResidentQuest(FName ResidentId);
 UFUNCTION(BlueprintCallable, Category="Moonfall|NPC|Quest") bool CompleteResidentQuest(AMoonfallWorldNPC* Resident);



 UFUNCTION(BlueprintCallable, Category="Moonfall|Race") bool ActivateRacePower();
 // The already-bound controller Y button opens the spell book ONLY inside
 // inventory; gameplay still activates the same ancestry power.
 void TriggerRacePower() { if (bInventoryOpen) ToggleSpellBook(); else ActivateRacePower(); }
 UFUNCTION(BlueprintCallable, Category="Moonfall|Morality") bool ActivateMoralityAscension();
 UFUNCTION(BlueprintPure, Category="Moonfall|Morality") float GetAscensionCooldownRemaining() const;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Morality") void OnMoralityAscension(FName Path);
 void TriggerMoralityAscension(){ActivateMoralityAscension();}
 void ControllerMoralityPowerPressed();
 void ControllerMoralityPowerReleased();
 // Optional authored burst for Celestial, Abyssal, Twilight, in that order.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Morality|Appearance") TArray<TObjectPtr<UNiagaraSystem>> AscensionImpactSystems;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") FString GetRacePowerName() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") float GetRacePowerCooldownRemaining() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Race") float GetRacePowerDurationRemaining() const;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Race") void OnRacePowerActivated(FName PowerName);

 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Sets") int32 GetSetPieceCount(int32 Affix) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") int32 GetValidatedEquippedTier(int32 Slot) const;
 // Display-only validated worn code; unsupported slots remain empty.
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment") int32 GetEquipmentSlotCode(int32 Slot) const;
 // Display-only comparison score, never used for combat or save data.
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") int32 GetItemPower(int32 ItemCode) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") int32 GetEquipmentPower() const;
 // Shared one-pass snapshot for HUD, previews and ring-stat consumers.
 void GetValidatedEquipmentCodes(TArray<int32>& OutCodes) const;
 void RefreshValidatedEquipmentSnapshot() const;
 bool MatchesValidatedEquipmentSnapshot(const TArray<int32>& Codes) const;
 uint64 GetEquipmentLoadoutFingerprint() const;
 // Read-only mutation token for presentation caches; no inventory access.
 uint32 GetEquipmentInventoryRevision() const { return EquipmentInventoryRevision; }
 // Perks activate only on owned, correctly slotted legendary gear.
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Perks") bool HasLegendaryPerk(int32 Slot) const;
 // Read-only owned-item comparison and projected set totals.
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") int32 GetItemPowerDelta(int32 ItemCode) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Sets") int32 GetProjectedSetPieceCount(int32 Affix, int32 CandidateCode) const;
 // Derived primary attributes, no additional persistent save schema.
 MoonfallAttributes::FPrimary GetPrimaryAttributes() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") float GetSpeedBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") float GetLeechBonus() const;
 void ApplyConfirmedLeech(float Damage);
 float GetEffectiveWalkSpeed() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") int32 GetMight() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") int32 GetInsight() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") int32 GetResolve() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") float GetCriticalChance() const;
 // Read-only raw contribution from validated non-core, non-ring equipment.
 float GetExtraAffixBonus(int32 Trait) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") float GetHasteBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") float GetMasteryBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") float GetRingLuckBonus() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment|Stats") float GetVersatilityBonus() const;
 // Version 8: 30 stable dungeon entrances, six zones x five per zone.
 // Discovery is permanent, independent of shrine respawn progression.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon") int32 DiscoveredDungeonMask = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Boss")
 int32 DefeatedDungeonBossMask = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Chronicle") int32 RecordedChronicleEnding=0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Chronicle") TArray<int64> RegionalTreasuryCopper={0,0,0,0,0,0};
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Chronicle") TArray<int32> RegionalDevelopmentRanks={0,0,0,0,0,0};
 UPROPERTY() int32 RegionalTreatyMask=0;
 UPROPERTY() int32 RegionalEscortRewardMask=0;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Boss")
 bool HasDefeatedDungeonBoss(int32 Zone, int32 Dungeon) const;
 // Internal kill-path API only: never allow a generic Blueprint event
 // to persist a victory without the real dungeon boss death callback.
 bool MarkDungeonBossDefeated(AMoonfallEnemy* DefeatedBoss);
 // Read-only history for dialogue; records are added only by verified deaths.
 UFUNCTION(BlueprintPure, Category="Moonfall|Divine") bool HasDefeatedDivineGod(FName GodId) const;
 int32 GetDivineDefeatHistory() const {return DivineDefeatHistory;}
 void RecordDivineDefeat(const AMoonfallEnemy* DefeatedBoss);
 int32 GetDivineFamilyRecord(int32 Index) const;
 int32 GetDivineFamilyMemory(int32 Index) const;
 UFUNCTION(BlueprintPure,Category="Moonfall|Divine") int32 GetDivineTestimonyMask() const {return DivineTestimonyMask;}
 int32 GetDivineCouncilCursor() const {return DivineCouncilCursor;}
private:
 UPROPERTY(Transient) int32 DivineDefeatHistory=0;
 UPROPERTY(Transient) TArray<int32> DivineFamilyRecords;
 UPROPERTY(Transient) TArray<int32> DivineFamilyMemories;
 UPROPERTY(Transient) int32 DivineTestimonyMask=0;
 UPROPERTY(Transient) int32 DivineCouncilCursor=0;
 friend class AMoonfallDivineCouncil;
 bool SetDivineFamilyRecord(const AMoonfallDivineCouncil* Council,int32 Index,int32 Record,int32 Memory,int32 ExpectedCursor,int32 NextCursor);
 bool RecordDivineTestimony(const AMoonfallDivineCouncil* Council,int32 Speaker);
public:
 // Permanent WoW-style zone/campaign completion counters (not discovery).
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Boss")
 int32 GetDefeatedDungeonBossCount(int32 Zone) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Boss")
 int32 GetTotalDefeatedDungeonBosses() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Boss")
 int32 GetClearedDungeonZoneCount() const;
 // These fire only AFTER victory + its one-time salvage reward are saved.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Boss")
 void OnDungeonBossVictory(int32 Zone, int32 Dungeon, int32 SalvageEarned);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Boss")
 void OnDungeonZoneCleared(int32 Zone);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon|Boss")
 void OnAllDungeonsCleared();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Dungeon|Treasure") TArray<int32> DungeonTreasureStates;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon") bool HasDiscoveredDungeon(int32 Zone, int32 Dungeon) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon") int32 GetDiscoveredDungeonCount(int32 Zone) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon") int32 GetNextUnchartedDungeonZone() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon") int32 GetTotalDiscoveredDungeons() const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Dungeon|Treasure")
 int32 GetOrCreateDungeonTreasureCode(int32 Zone, int32 Dungeon, int32 Chamber, int32 LayoutSeed);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Dungeon|Treasure")
 bool CollectDungeonTreasureCode(int32 ItemCode, int32 Zone, int32 Dungeon, int32 Chamber);
 UFUNCTION(BlueprintPure, Category="Moonfall|Dungeon|Treasure")
 int32 GetDungeonTreasureState(int32 Zone, int32 Dungeon, int32 Chamber) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Dungeon") bool DiscoverDungeonEntrance(int32 Zone, int32 Dungeon);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon")
 void OnDungeonDiscovered(int32 Zone, int32 Dungeon);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Dungeon")
 void OnDungeonZoneCharted(int32 Zone);

 // Shrine discovery controls respawn. Regular two-minute saves keep progress
 // without moving the active checkpoint to every room crossed.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Shrines") FName ActiveShrineId = NAME_None;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Shrines") TArray<FName> DiscoveredShrineIds;
 UFUNCTION(BlueprintPure, Category="Moonfall|Shrines") bool HasDiscoveredShrine(FName ShrineId) const;
 // A previously discovered shrine is not the active respawn point when the
 // saved shrine was blocked and recovery moved the checkpoint to PlayerStart.
 bool IsCurrentRespawnLocation(const FVector& Location) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Shrines") bool DiscoverShrine(AMoonfallCheckpointShrine* Shrine);
 // In the isolated Northern preview only, touching ANY previously discovered
 // island shrine restores resources without touching the campaign save.
 void RestAtDiscoveredPreviewShrine(AMoonfallCheckpointShrine* Shrine);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Shrines") void OnShrineDiscovered(FName ShrineId);
 // A single permanent world checkpoint. Death never erases experience or items.
 UFUNCTION(BlueprintPure, Category="Moonfall|World") double GetCelestialClockSeconds() const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|World") bool TryWaitCelestialHours(int32 Hours);
 const MoonfallJourney::FProgress& GetJourneyProgress() const {return JourneyProgress;}
 bool TryRecordLunarDiscovery();
 void RecordLunarChampionDefeat(const AMoonfallEnemy* Boss);
 bool TryDeliverLunarChampionReward();
 bool TryAttuneLunarSanctuary(AMoonfallCheckpointShrine* Shrine);
 bool TryAttuneNearbyLunarSanctuary();
 int32 GetLunarSanctuarySealMask() const {return LunarSanctuarySealMask;}
 int32 GetLunarChampionWonMask() const {return LunarChampionWonMask;}
 int32 GetLunarChampionPaidMask() const {return LunarChampionPaidMask;}
 UFUNCTION(BlueprintCallable, Category="Moonfall|Journey") bool ClaimJourneyReward(int32 Milestone,int32 Choice);
 UFUNCTION(BlueprintPure, Category="Moonfall|Journey") int32 GetJourneyRewardCode(int32 Milestone,int32 Choice) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Journey") int32 GetJourneyAvailableMask() const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Persistence") bool SaveWorldProgress();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Persistence") bool LoadWorldProgress();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Persistence") void RespawnAtCheckpoint();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Combat") void ApplyMoonfallDamage(float Amount);
 // Enemy strikes provide an origin so guard only catches frontal blows.
 bool ApplyMoonfallDamageFrom(float Amount, const FVector& SourceLocation);
 // Reports only the health mutation caused by this specific sourced hit.
 bool ApplyMoonfallDamageFromMeasured(float Amount,const FVector& SourceLocation,float& ActualDamage,bool bRelicContact=false,int32 RelicProfile=0,FName* GuardFeedback=nullptr);
 bool ApplyMoonfallDodgeOnlyDamageFromMeasured(float Amount,const FVector& SourceLocation,float& ActualDamage);
 bool ApplyDirectionalSwordDamageFromMeasured(float Amount,const FVector& SourceLocation,int32 Angle,float& ActualDamage,FName* GuardFeedback=nullptr);
 bool ApplyDirectionalSwordDamageFrom(float Amount, const FVector& SourceLocation, int32 Angle);
 // Explicit dodge-only boss hit, preserving the normal attack API.
 bool ApplyMoonfallDodgeOnlyDamageFrom(float Amount, const FVector& SourceLocation);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Combat") void RewardPerfectDodge();
 // Returns true only when this specific attack consumed the perfect-dodge window.
 bool TryRewardPerfectDodge();
 // Native committed melee attackers alone can grant a target-bound execution opening.
 void RegisterDodgeExecutionOpening(AMoonfallEnemy* Attacker);
 UFUNCTION(BlueprintPure, Category="Moonfall|Combat") float GetParryCounterRemaining() const;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Combat") bool bGuarding = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Combat") float GuardBrokenUntil = 0.f;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnGuardBroken();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnGuardImpact(float DamageBlocked, bool bPerfectParry);
 // Optional directional guard animation; the existing guard input auto-matches.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnDirectionalGuardImpact(int32 Angle, bool bPerfectParry);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnHealthChanged(float NewHealth, float MaxHealth);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnDamageImpact(float DamageTaken);
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Accessibility") bool bReduceMotion = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Camera", meta=(ClampMin="60.0",ClampMax="120.0")) float CameraBaseFov=90.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Camera", meta=(ClampMin="0",ClampMax="3")) int32 CameraFovMode=2;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Camera", meta=(ClampMin="-1",ClampMax="1")) int32 CameraShoulder=0;
 // Optional authored systems indexed by the six existing spell schools.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX")
 TArray<TObjectPtr<UNiagaraSystem>> SpellImpactSystems;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX")
 bool bEnableAuthoredSpellVFX = true;
 // Shared optional incoming contact bank: Hit, Parry, Dodge, Cover, Miss, NoDamage, Guard, GuardBreak.
 // Optional Relic.Hit, Relic.Parry, Relic.Guard, Relic.GuardBreak override the same single voice.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TMap<FName,TObjectPtr<USoundBase>> EnemyImpactSounds;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TObjectPtr<USoundAttenuation> EnemyImpactAttenuation=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TObjectPtr<USoundConcurrency> EnemyImpactConcurrency=nullptr;
 // Optional priority attenuation overrides share the existing concurrency budget.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TObjectPtr<USoundAttenuation> ImportantImpactAttenuation=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TObjectPtr<USoundAttenuation> ExecutionImpactAttenuation=nullptr;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat|Audio", meta=(ClampMin="0.0",ClampMax="1.0"))
 float CombatImpactVolume=1.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat|Audio", meta=(ClampMin="0.0",ClampMax="1.0"))
 float AmbientContactVolume=1.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat|Audio", meta=(ClampMin="0.0",ClampMax="1.0"))
 float ImportantContactVolume=1.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat|Audio", meta=(ClampMin="0.0",ClampMax="1.0"))
 float ExecutionContactVolume=1.f;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX")
 TMap<FName,TObjectPtr<UNiagaraSystem>> EnemyImpactEffects;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX", meta=(ClampMin="0.15",ClampMax="2.0"))
 float EnemyImpactLifetime=.9f;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX", meta=(ClampMin="0.15",ClampMax="2.0"))
 float EnemyAmbientImpactLifetime=.45f;
 uint32 GetCombatLifecycleEpoch() const { return CombatLifecycleEpoch; }
 bool IsCombatLifecycleCurrent(uint32 Epoch) const { return Epoch==CombatLifecycleEpoch&&!bRespawnInProgress&&!bWorldProgressLoadInProgress; }
 void TryPlayEnemyContactFeedback(FName Outcome,const FVector& Point,bool bRelicContact=false,int32 RelicProfile=0,FName GuardFeedback=NAME_None);
 // Optional native sword-contact banks; missing special assets fall back to Hit.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TMap<FName,TObjectPtr<USoundBase>> PlayerMeleeImpactSounds;
 // Optional Style.Outcome keys; fall back to the original melee contact bank.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TMap<FName,TObjectPtr<USoundBase>> WeaponSpecificImpactSounds;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat|Audio")
 bool bEnableCombatSoundIdentity=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat|Audio", meta=(ClampMin="0.0",ClampMax="1.0"))
 float WeaponContactVolume=1.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat|Audio", meta=(ClampMin="0.0",ClampMax="1.0"))
 float SpellContactVolume=1.f;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX")
 TMap<FName,TObjectPtr<UNiagaraSystem>> PlayerMeleeImpactEffects;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX", meta=(ClampMin="0.15",ClampMax="2.0"))
 float PlayerMeleeImpactLifetime=.75f;
 // Keys use School.Outcome, e.g. Flame.Reaction, Frost.Kill, Restoration.Heal.
 // Missing variants fall back to School.Hit (hostile) and existing school VFX.
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|Audio")
 TMap<FName,TObjectPtr<USoundBase>> PlayerSpellContactSounds;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Combat|VFX")
 TMap<FName,TObjectPtr<UNiagaraSystem>> PlayerSpellContactEffects;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Accessibility") float CombatTextScale = 1.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Accessibility") float BossWarningScale = 1.f;
 const MoonfallPerformance::FSnapshot& GetPerformanceAudit() const { return PerformanceAudit.Snapshot; }
 double GetPerformanceSampleAge(double Now) const { return PerformanceAudit.SampleAge(Now); }
 // Cached RHI-reported bytes; negative means unavailable.
 const MoonfallPerformance::FStageAudit& GetStageAudit() const { return StageAudit; }
 int64 GetAuditDedicatedVideoMemory() const { return AuditDedicatedVideoMemory; }
 int64 GetAuditTextureMemory() const { return AuditTextureMemory; }
 int64 GetAuditTexturePool() const { return AuditTexturePool; }
 const FString& GetBugReportStatus() const { return BugReportStatus; }
 const FString& GetCharacterSaveStatus() const { return CharacterSaveStatus; }
 bool IsCharacterExitArmed() const;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Options") bool bOptionsOpen = false;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Options") int32 OptionsSelection = 0;
 bool bCelestialWaitOpen=false;
 int32 CelestialWaitHours=1;
 FString CelestialWaitStatus;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Options") int32 FrameGenerationPreference = 0;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Options") bool bFrameGenerationAvailable = false;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Options") bool bFrameGenerationPluginDetected = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat") float Mana = 100.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat") float MaxMana = 100.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0")) float Stamina = 100.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="1.0")) float MaxStamina = 100.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0")) float DodgeStaminaCost = 25.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat") float Health = 100.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Progression") float MaxHealth = 100.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Progression") float SpellPowerMultiplier = 1.f;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Progression") int32 Level = 1;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Progression") int32 Experience = 0;
 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Progression") int32 ExperienceToNextLevel = 100;
 // Canonical 141-node allocation. Persisted explicitly in V13 world saves.
 // Live talent bonuses are reconciled as validated resource deltas; saves
 // store base health capacity to avoid stacking rank bonuses on reload.
 MoonfallTalents::Ranks TalentRanks{};
 UFUNCTION(BlueprintPure, Category="Moonfall|Talents")
 int32 GetAvailableTalentPoints() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Talents")
 int32 GetTalentRank(int32 NodeIndex) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Talents")
 bool SpendTalentPoint(int32 NodeIndex);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Talents")
 bool RespecTalentPoints();
 // Shared atomic rank/resource update, with save rollback on failure.
 bool CommitTalentAllocation(const MoonfallTalents::Ranks& Candidate);
 // UI-only state. Never serialized: ranks are the single persistent authority.
 // Transient C-page state. The selection and all racial bonuses remain
 // owned by the canonical hero race, not by a second character UI catalog.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Race") bool bCharacterRacePageOpen = false;
 // Stats and equipped gear share the first read-only character page.
 // Saved faction standings are displayed on a third, read-only page.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Faction") bool bCharacterRepPageOpen = false;
 // Transient selected faction row, shared by mouse and controller; no save changes.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Faction") int32 CharacterRepSelection = 0;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Faction") void SelectCharacterReputation(int32 FactionIndex);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Race") void SelectCharacterPage(int32 Page);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Race") void ToggleCharacterRacePage();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Talents") bool bTalentWebOpen = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Talents") int32 TalentWebBranch = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Talents") int32 TalentWebSelected = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Talents") int32 TalentWebFirstTier = 1;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Talents") bool bTalentRespecArmed = false;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Talents") void ToggleTalentWeb();
 void TalentSpendSelected();
 void TalentConfirmRespec();
 void TalentCloseWeb();
 void TalentNextBranch();
 void TalentPreviousBranch();
 void TalentMove(int32 TierDirection, int32 RowDirection);
 void TalentChangeBranch(int32 Direction);
 void TalentPointerClick();
 // Every takedown plays native five-style choreography; authored montages layer over it.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Finishers") TArray<TObjectPtr<UAnimMontage>> FinisherMontages;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Finishers|Audio") TArray<TObjectPtr<USoundBase>> FinisherImpactSounds;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Finishers|Audio") TArray<TObjectPtr<USoundBase>> SpellFinisherImpactSounds;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Finishers|Audio") TObjectPtr<USoundBase> BossFinisherImpactSound=nullptr;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Finishers|Audio") TObjectPtr<USoundBase> ShatterFinisherImpactSound=nullptr;
 // Optional contact burst assets, keyed by Boss/Shatter, Spell school index
 // (Spell0 ... Spell5), or execution style index (Style1 ... Style5).
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Finishers|VFX") TMap<FName,TObjectPtr<UNiagaraSystem>> FinisherContactEffects;
 UPROPERTY(EditDefaultsOnly, Category="Moonfall|Finishers|VFX", meta=(ClampMin="0.15",ClampMax="2.0"))
 float FinisherContactLifetime=.9f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Finishers|Audio", meta=(ClampMin="0.0",ClampMax="1.0")) float FinisherImpactVolume=0.75f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Finishers", meta=(ClampMin="0.5", ClampMax="10.0")) float FinisherChainWindowSeconds = 4.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Finishers") int32 FinisherChainCount = 0;
 // Total kills in the current uninterrupted chain, independent of the capped
 // five-stage intensity. Styles rotate rather than repeating stage five.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Finishers") int32 FinisherSequenceCount = 0;
 // Finisher momentum restores combat resources and briefly strengthens offensive
 // spells. Health is never restored by a kill.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Finishers", meta=(ClampMin="0.0", ClampMax="25.0")) float FinisherStaminaRestore = 8.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Finishers", meta=(ClampMin="0.0", ClampMax="25.0")) float FinisherManaRestore = 6.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Finishers", meta=(ClampMin="1.0", ClampMax="1.5")) float FinisherMomentumDamageMultiplier = 1.15f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Finishers", meta=(ClampMin="1.0", ClampMax="12.0")) float FinisherMomentumDurationSeconds = 6.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Finishers") float FinisherMomentumUntil = -1.f;
 // Successful click attacks build a twelve-stage same-target combo with
 // bounded damage and posture milestones at hits 4/8/12. Misses, heals and
 // failed casts never advance the sequence.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.5", ClampMax="4.0")) float HitComboWindowSeconds = 2.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="0.12")) float HitComboDamagePerStage = 0.04f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Combat") int32 HitComboStage = 0;
 // The fourth connected hit adds posture pressure to THAT enemy only.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="30.0")) float HitComboFourthHitPosture = 12.f;
 // Optional authored animations, one slot per hit. Null slots keep gameplay working.
 // These do not replace or alter the original character art.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Combat") TArray<TObjectPtr<UAnimMontage>> ComboMontages;
 // Optional four angle-specific montages. Existing combo art remains the fallback.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Combat") TArray<TObjectPtr<UAnimMontage>> SwordAngleMontages;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnSuccessfulHitCombo(int32 Stage, bool bLeftHand);
 // A committed melee swing uses an automatic angle: high/right/low/left.
 // Optional Blueprint hook can play a montage or weapon trail for that angle.
 // Skyrim-inspired right-hand slot: weapon/unarmed or explicitly readied spell.
 // Defaults to weapon; right-click NPC interactions and spell hotkeys remain separate.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Combat|Hands") bool bRightHandSpellReadied = false;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Combat|Hands") void RightHandAction();
  UFUNCTION(BlueprintCallable, Category="Moonfall|Combat|Hands") bool ReadyRightHandSpell(int32 School);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Combat|Hands") void ReadyRightHandWeapon();
 // Favorites are equipped from Inventory, not a dedicated gameplay toggle.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Combat|Hands") bool EquipRightHandFavorite(int32 FavoriteIndex);
 int32 HitTestRightHandFavorite() const;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat|Hands") void OnRightHandLoadoutChanged(bool bUsingSpell, int32 SpellSchool);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Combat") void MeleeAttack();
private:
 void ResolveResidentMeleeHit(AMoonfallWorldNPC* Resident,float DamageScale,const FVector& ImpactPoint);
 float CommitResidentCombatDamage(AMoonfallWorldNPC* Resident,float Damage,bool& bLethal);
public:
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnMeleeSwing(int32 Angle, bool bConnected);
 // Optional directional sword VFX/audio. No cue for misses or absorbed hits.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat|Presentation")
 void OnMeleeImpact(int32 Angle, FVector ImpactPoint, float AppliedDamage,
   bool bRiposte, bool bKillingBlow);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Combat") int32 CurrentSwordAngle = -1;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Combat") int32 SwordFlowStep = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.1", ClampMax="1.5")) float MeleeAttackCooldown = 0.48f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="50.0")) float MeleeStaminaCost = 8.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="60.0", ClampMax="350.0")) float MeleeAttackRange = 225.f;
  UFUNCTION(BlueprintCallable, Category="Moonfall|Finishers") int32 RegisterFinisherKill(bool bShatterKill, bool bBossKill, FVector DefeatedLocation, AMoonfallEnemy* DefeatedEnemy);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Finishers") void OnFinisherChain(int32 ChainStep, bool bShatterKill, bool bBossKill);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Finishers") void OnContextualExecution(int32 Style, int32 WeaponStyle, FVector TargetLocation, float PresentationSeconds);
 // Cosmetic contact signal; reduced-motion consumers must avoid motion effects.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Finishers") void OnExecutionContact(int32 Style,int32 WeaponStyle,FVector TargetLocation,bool bBoss,bool bShatter,bool bReducedMotion);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Finishers") void OnSpellExecutionStarted(int32 School,FVector TargetLocation,float PresentationSeconds,bool bSecondary);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Finishers") void OnSpellExecutionContact(int32 School,FVector TargetLocation,bool bBoss,bool bShatter,bool bSecondary,bool bReducedMotion);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Progression") void AwardExperience(int32 Amount);
 // Read-only preview progression, distinct from the equipment Mastery stat.
 UFUNCTION(BlueprintPure, Category="Moonfall|Mastery") int32 GetSkillMasteryXP(int32 SkillIndex) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Mastery") int32 GetSkillMasteryRank(int32 SkillIndex) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Mastery") int32 GetElementMasteryXP(int32 School) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Mastery") int32 GetElementMasteryRank(int32 School) const;
 float ElementMasteryBonus(int32 School) const;
 unsigned GetSageDiscoveryBits() const {return SageDiscoveryBits;}
 uint64 GetSageEncounterBits() const {return SageEncounterBits;}
 bool HasSageTechnique(int32 Id) const;
 int32 GetEquippedSageTechnique(bool bLeftHand) const {return SageTechniques[bLeftHand?0:1];}
 void RecordSageDiscovery(int32 School,int32 Reaction,float ConfirmedAmount);
 void AwardElementVictory(int32 School,MoonfallSkillMastery::Challenge Challenge);
 UFUNCTION(BlueprintPure, Category="Moonfall|Mastery") int32 GetRegionMasteryOrbCount(int32 Region) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Mastery") int32 GetCompletedMasteryTrails(int32 Region) const;
 int32 GetMasteryTrailOrbCount(int32 Region,int32 Trail) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Loot") void AwardEquipmentDrop(bool bEliteEnemy, bool bBossEnemy);
 // Drop equipment in the world; only an explicit pickup moves it to inventory.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Loot") void SpawnGroundEquipmentDrop(bool bEliteEnemy, bool bBossEnemy, FVector DefeatedLocation);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Loot") bool CollectGroundEquipmentCode(int32 ItemCode);
 bool CollectPersistedGroundEquipmentCode(int32 ItemCode, const FGuid& DropId);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Loot") void PickupNearestGroundLoot();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Loot") void SetAutoLootEnabled(bool bEnabled);
 float AutoLootElapsed = 0.f;
 bool bAutoLootDispatch = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Loot") bool bAutoLootEnabled = true;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 EquipmentTier = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 Salvage = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Economy") int64 WalletCopper=0;
 bool AwardEnemyCoins(int32 EnemyLevel,bool bElite,bool bBoss);
 bool AwardSupplyEscortCoins(int32 Region,bool bRelief=false,bool* OutCommitted=nullptr);
 FString GetWalletText() const;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 LastLootRarity = 0;
 // Trait codes: 0 none, 1 force, 2 ward, 3 focus.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 LastLootAffix = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 WeaponAffix = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 ArmorAffix = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 AccessoryAffix = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 LastLootTier = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 LastLootSlot = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 LastLootUpgrade = 0;
 // Confirmed collection feedback is transient and independent of drop rolls.
 int32 LastCollectedEquipmentCode=0;
 int32 LastCollectedEquipmentGain=0;
 int32 LastCollectedRuneFormula=-1;
 int32 LastLearnedRuneFormula=-1;
 float LastCollectedEquipmentAt=-1000.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") TArray<int32> InventoryItemCodes;
 UFUNCTION(BlueprintPure, Category="Moonfall|Loot") int64 GetBagItemInstanceId(int32 Index) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Runes") int32 GetLooseRuneCount(int32 RuneId) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Runes") int32 GetJewelcraftingRank() const;
 int32 GetJewelcraftingRankProgress() const;
 int32 GetRunecraftingRecipeRankLimit() const;
 bool IsRuneFormulaKnown(int32 Id) const;
 bool IsRuneFormulaKnownAtRank(int32 Id,int32 LearnedRankLimit) const;
 int32 GetRecoveredRuneFormulaCount() const;
 FString GetRuneFormulaDiscoveryLabel(int32 Id) const;
 MoonfallRuneSockets::ForgeProgress GetRunecraftingProgress() const;
 int32 GetUnlockedRuneRecipeCount() const;
 int32 GetNextRuneUnlockRank() const;
 int32 GetCraftsUntilJewelcraftingRank(int32 Rank) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Runes") int32 GetBagSocketRune(int32 Index,int32 SocketIndex) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Runes") bool CraftRune(int32 RuneId);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Runes") bool CraftRuneBatch(int32 RuneId,int32 Count);
 UFUNCTION(BlueprintPure, Category="Moonfall|Runes") int32 GetGeneratedRuneFormulaCount() const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Runes") FString DescribeGeneratedRuneFormula(int32 FormulaId) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Runes") bool CraftGeneratedRuneFormula(int32 FormulaId,int32 Count);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Runes") bool ChangeBagRune(int32 Index,int64 ExpectedInstanceId,int32 SocketIndex,int32 RuneId);
 bool bRunePanelOpen=false,bRuneForgeMode=false,bRuneCraftableOnly=false,bRuneFormulaMode=false;
 int32 RuneFormulaId=0,RuneFormulaStep=0;
 int64 RunePanelInstance=0;
 int32 RunePanelSocket=0,RunePanelChoice=0;
 int32 RuneForgeQuantity=1;
 MoonfallRuneSockets::ForgePrepBookmark RunePrepBookmark{};
 int32 GetAvailableRuneForgeQuantity() const;
 MoonfallRuneSockets::ForgeBatchQuote GetRuneForgeQuote() const;
 FString RunePanelFeedback;
 bool IsRunePanelOpen() const;
 int32 GetRunePanelBagIndex() const;
 int32 GetRunePanelSocketColor(int32 Socket) const;
 bool CanOpenRunePanel() const;
 bool IsExactRuneItemWorn(int32 BagIndex) const;
 bool IsRuneMetaActiveOnBagItem(int32 BagIndex,int32 RuneId) const;
 void ToggleRunePanel();
 void StepRunePanelChoice(int32 Direction);
 void StepRunePanelSocket(int32 Direction);
 void ToggleRuneForgeMode(int32 Direction=1);
 void SetRunePanelMode(int32 Mode);
 void OpenRunePrerequisite();
 FString GetRunePanelActionBlocker() const;
 void ConfirmRunePanel();
 bool HandleRunePanelPointer();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") int32 BagCapacity=MoonfallMoney::BagStart;
 bool HasBagRoom() const {return MoonfallMoney::BagHasRoom(InventoryItemCodes.Num(),BagCapacity);}
 int32 PendingBagUpgradeCapacity=0;
 double BagUpgradeConfirmAfter=0.0;
 int64 PendingBagUpgradeWallet=-1;
 FString GetBagUpgradeText() const;
 bool IsBagUpgradeConfirmationCurrent() const;
 bool ConfirmBagUpgrade();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Loot") TArray<int32> VaultItemCodes;
 bool bResidentVaultMenu=false,bVaultWithdraw=false;
 int32 VaultSelection=0,PendingVaultCode=0,PendingVaultIndex=-1;
 uint32 PendingVaultRevision=0;
 uint64 PendingVaultLoadout=0;
 double VaultConfirmAfter=0.0;
 bool bPendingVaultWithdraw=false;
 bool CanTransferVaultItem() const;
 FString GetVaultTransferStatusText() const;
 bool IsVaultConfirmationCurrent() const;
 FString GetVaultSelectionText() const;
 bool ChooseVaultAction(int32 Choice);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") bool bAtlasOpen = false;
 // Transient atlas navigation, never written into save data.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") int32 AtlasSelectedRegion = 0;
 // Read-only lore navigation; these are never serialized with world progress.
 // -1 follows the region's automatically featured discovered chapter.
 UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas|Chronicle") int32 AtlasChronicleChapter = -1;
 UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas|Chronicle") bool bAtlasChronicleFocus = false;
 // Quest log reuses Atlas input and modal safety. Tracking preferences are session-only.
 bool bQuestLogOpen = false;
 bool bJourneyPageOpen=false;
 int32 JourneyMenuSelection=0;
 FString JourneyMenuFeedback;
 void ToggleJourneyPage();
 void ConfirmJourneySelection();
 bool bManualQuestTracking = false;
 MoonfallQuestJournal::FMask ManualQuestMask{};
 int32 QuestLogSelection = 0;
 int32 GetMoralityPathQuestProgress(int32 Path) const;
 int32 GetActiveDiplomaticQuest() const;
 MoonfallQuestJournal::FMask GetActiveQuestMask() const;
 MoonfallQuestJournal::FMask GetTrackedQuestMask() const;
 void ToggleQuestLog();
 void StepQuestLog(int32 Direction);
 void StepQuestLogPage(int32 Direction);
 void ToggleSelectedQuestTracking();
 void ResetQuestTracking();
 void ToggleAtlasChronicleFocus();
 void StepAtlasChronicle(int32 Direction);
 bool IsStrongholdTravelUnlocked(int32 Zone) const;
 bool CanRequestStrongholdTravel(int32 Zone) const;
 bool IsStrongholdTravelArmed() const;
 bool RequestStrongholdTravel();
 int32 PendingStrongholdTravelZone=INDEX_NONE;
 double StrongholdTravelConfirmAt=0.0;
 FString StrongholdTravelStatus;
 int32 StrongholdTravelStatusZone=INDEX_NONE;
 double StrongholdTravelStatusUntil=0.0;
 void ResetStrongholdTravelSelection();
 FString GetStrongholdTravelLabel(int32 Zone) const;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") float AtlasZoom = 1.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") float AtlasPanY = -2500.f;
 // Runtime-only shrine cache. Refresh once when the Atlas opens, never in DrawHUD.
 UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") TArray<FVector> AtlasDiscoveredShrineLocations;
 // Parallel names for the discovered-shrine cache. Never a persisted location leak.
 UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") TArray<FString> AtlasDiscoveredShrineNames;
 UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") FVector AtlasActiveRespawnShrineLocation = FVector::ZeroVector;
 UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") bool bAtlasHasActiveRespawnShrineLocation = false;
 // V12 permanent explored-world cells: six 8-by-7 grids, bounded to 56 bits each.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Atlas") TArray<int64> ExploredZoneFogMasks;
 UFUNCTION(BlueprintPure, Category="Moonfall|Atlas") bool HasExploredAtlasCell(int32 Zone, int32 Column, int32 Row) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Atlas") void ToggleAtlas();
 int32 GetMasterMenuPage() const;
 bool SelectMasterMenuPage(int32 Target);
 void PreviousMasterMenuPage();
 void NextMasterMenuPage();
 bool HandleMasterMenuPointer();
 int32 GetMasterMenuFocusPage() const;
 void ToggleMasterMenuFocus();
 void ClearMasterMenuFocus();
 bool StepMasterMenuFocus(int32 Direction);
 bool StepMasterMenuFocusVertical(int32 Direction);
 bool ConfirmMasterMenuFocus();
 bool HandleMasterMenuShortcut(int32 Target);
 int32 MasterMenuFocusOwner=INDEX_NONE,MasterMenuFocusSelection=INDEX_NONE;
 // Transient navigation bookmarks; never serialized with hero progression.
 int32 MasterMenuQuestBookmark=INDEX_NONE;
 int32 MasterMenuTalentBookmark=INDEX_NONE,MasterMenuTalentFirstTier=1;
 int32 MasterMenuCharacterBookmark=0,MasterMenuProfessionScroll=0;
 int32 MasterMenuChronicleRegion=INDEX_NONE,MasterMenuChronicleChapter=INDEX_NONE;
 bool bMasterMenuChronicleFocused=false;
 void RestoreMasterMenuBookmark(int32 Target);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Inventory") bool bInventoryOpen = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Inventory") bool bCharacterStatsOpen = false;
 // Separate spell book page inside the existing B/Select inventory modal.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|SpellBook") bool bSpellBookOpen = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|SpellBook") int32 SpellBookSelection = 0;
 UFUNCTION(BlueprintCallable, Category="Moonfall|SpellBook") void ToggleSpellBook();
 // Direct P shortcut: opens the grimoire from gameplay, closes it on repeat.
 UFUNCTION(BlueprintCallable, Category="Moonfall|SpellBook") void ToggleSpellBookShortcut();
 UFUNCTION(BlueprintCallable, Category="Moonfall|SpellBook") bool EquipSpellBookSelection(bool bLeftHand);
 // Read-only per-hand status. Target/line of sight is verified by TryCast
 // only when actually casting, never by the UI every frame.
 MoonfallSpellBook::FCastState GetSpellBookCastState(int32 School, bool bLeftHand) const;
 bool HandleSpellBookPointer();
 unsigned GetLearnedSageMask() const;

 UFUNCTION(BlueprintCallable, Category="Moonfall|Inventory") void ToggleCharacterStats();
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Inventory") int32 InventorySelection = 0;
 // Transient visible row offset; wheel scrolling never changes selection or equipment.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Inventory") int32 InventoryViewStart = 0;
 // Transient display mode: original order, rarity, then equipment slot.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Inventory") int32 InventorySortMode = 0;
 int32 InventoryRarityFilter=-1;
 FString InventorySearchText;
 void OpenInventorySearch();
 void ControllerSprintOrSearch();
 void ControllerSprintOrSearchRelease();
 bool bRuneSearchPress=false;
 double RuneSearchPressedAt=0.0;
 bool bInventorySearchControllerEntry=false;
 void CloseInventorySearch();
 void SetInventorySearchText(const FString& Text);
 bool CanOpenInventorySearch() const;
 bool HitTestInventorySearchButton() const;
 TSharedPtr<SWidget> InventorySearchOverlay;
 TWeakObjectPtr<UGameViewportClient> InventorySearchViewport;
 TWeakObjectPtr<APlayerController> InventorySearchController;
 bool MatchesInventoryFilter(int32 Index) const;
 bool IsInventorySelectionVisible() const;
 void CycleInventoryRarityFilter();
 void SetInventoryRarityFilter(int32 Rarity);
 void ResetInventoryFilters();
 FString GetInventoryFilterLabel() const;
 TArray<int32> GetInventoryDisplayOrder() const;
 bool HitTestInventorySortButton() const;
 bool HitTestInventoryEquipButton() const;
 int32 HitTestInventoryRingStrip() const;
 int32 GetFocusedRingIndex() const;
 int32 GetRingNavigationSwapSource() const;
 bool IsRingNavigationSwapInterrupted() const;
 bool HasRingNavigationFocus() const;
 int32 GetRingPointerDragCode() const;
 int32 GetRingPointerDragFinger() const { return RingDragFingerIndex; }
 bool CanDropDraggedRingOnFinger(int32 FingerIndex) const;
 // Pointer close button is independent of gear and sort hit regions.
 bool HitTestInventoryCloseButton() const;
 // Clickable scrollbar track changes only the transient display window.
 bool ScrollInventoryToMouseTrack();
 // Mouse drag is transient and cannot mutate inventory or equipped items.
 bool bInventoryScrollbarDragging = false;
 void ReleaseInventoryPointer();
 // Matches the Canvas inventory row capacity on the active viewport.
 int32 GetInventoryVisibleRows() const;
 void KeepInventorySelectionVisible();
 void ReconcileCraftedInventorySelection();
 void ReconcileRemovedInventorySelection(int32 RemovedIndex);
 // Read-only pointer hit test sharing the inventory Canvas row geometry.
 int32 HitTestInventoryRow() const;
 bool HitTestInventoryBagDropSurface() const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Inventory") void ToggleInventory();
 UFUNCTION(BlueprintCallable, Category="Moonfall|Inventory") void EquipSelectedInventoryItem();
 // Salvage only un-equipped entries. Returns false for invalid/protected gear.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Inventory") bool SalvageInventoryItem(int32 InventoryIndex);
 // Read-only currency-cap hint for the selected bag item.
 bool IsInventorySalvagePayoutCapped(int32 InventoryIndex) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Inventory") void SalvageSelectedInventoryItem();
 // Spend salvage to upgrade selected gear, including currently equipped pieces. Tier 25 cap.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Crafting") bool UpgradeInventoryItem(int32 InventoryIndex);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Crafting") void UpgradeSelectedInventoryItem();
 // One deliberate press applies up to five existing safe upgrades, stopping
 // on insufficient salvage or tier 25 without deleting any gear.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Crafting") int32 ForgeInventoryItemLevels(int32 InventoryIndex, int32 MaxLevels);
 void ForgeFiveSelectedInventoryItem();
 // Raise rarity one rank through explicit salvage crafting; worn stats update.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Crafting") bool AscendInventoryItemRarity(int32 InventoryIndex);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Crafting") void AscendSelectedInventoryItem();
 // Reforge a rare-or-better item to a different Force/Ward/Focus affix.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Crafting") bool ReforgeInventoryItemAffix(int32 InventoryIndex);
 void ReforgeSelectedInventoryItem();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Crafting") void OnEquipmentReforged(int32 NewItemCode, int32 SalvageSpent);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Crafting") void OnEquipmentAscended(int32 NewItemCode, int32 SalvageSpent);
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Crafting") void OnEquipmentCrafted(int32 NewItemCode, int32 SalvageSpent);
 // Equip a validated inventory entry by index; the item remains in inventory.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment") bool EquipInventoryItem(int32 InventoryIndex);
 // RingSlotIndex is zero-based in the stable ten-finger order.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment") bool EquipInventoryRing(int32 InventoryIndex, int32 RingSlotIndex);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment") bool MoveEquippedRing(int32 FromRingIndex,int32 ToRingIndex);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment") bool UnequipRing(int32 RingSlotIndex);
 // Explicit inventory action, never automatic on loot pickup.
 // Read-only advisor from #899. Never equips, sorts, saves or mutates the bag.
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment") int32 GetEquipmentUpgradeScore(int32 InventoryIndex) const;
 UFUNCTION(BlueprintPure, Category="Moonfall|Equipment") int32 GetRecommendedEquipmentIndex() const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Equipment") int32 EquipBestInventoryUpgrades();
 void EquipBestInventoryAction();
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Equipment") void OnBestLoadoutEquipped(int32 UpgradesEquipped);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 EquippedWeaponCode = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 EquippedArmorCode = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 EquippedAccessoryCode = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 WeaponTier = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 ArmorTier = 0;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Equipment") int32 AccessoryTier = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat") int32 LeftSpell = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat") int32 RightSpell = 1;
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat") void OnSpellCast(int32 School, bool bLeftHand);
 // Optional authored VFX/audio, emitted only after actual hostile HP damage.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Combat|Presentation")
 void OnSpellImpact(int32 School, bool bLeftHand, FVector ImpactPoint,
   float AppliedDamage, bool bCritical, bool bKillingBlow);
private:
 MoonfallJourney::FProgress JourneyProgress{};
 float NextLunarDiscoveryAttemptAt=0.f;
 int32 LunarChampionWonMask=0;
 int32 LunarChampionPaidMask=0;
 int32 LunarSanctuarySealMask=0;
 float NextLunarChampionRewardAt=0.f;
 float NextLunarAttunementAttemptAt=0.f;
 friend class AMoonfallMasteryOrb;
 AMoonfallUnrealGameMode* GetMasteryPreviewOwner() const;
 bool CanUseCampaignElementMastery() const;
 MoonfallSkillMastery::State CampaignElementMastery{};
 unsigned SageDiscoveryBits=0u;
 std::uint64_t SageEncounterBits=0;
 // Campaign loadout; ordinary school selection remains saved independently.
 int32 SageTechniques[2]={0,0};
 float NextRestorationMasteryAt=0.f;
 void AwardRestorationMastery(float ActualHeal,float Now,bool Combat);
 float SkillMasteryBonus(MoonfallSkillMastery::Skill Skill) const;
 bool TryCollectMasteryOrb(int32 Region,int32 Index,MoonfallSkillMastery::Orb Kind);
 void ReconcileMasteryOrbOverlaps();
 void AwardConfirmedSkillMastery(MoonfallSkillMastery::Action Action, MoonfallSkillMastery::Challenge Challenge=MoonfallSkillMastery::Challenge::Standard);
 float PlayerMuscle=0.f;
 FString CustomPlayerGivenName;
 FString CustomPlayerSurname;
 int32 CustomPlayerBackground=0;
 bool StageCommitCustomPlayerShape(const TArray<int32>& Draft,bool bStageOnly);
 bool StageCommitCustomPlayerColors(const TArray<int32>& Draft,bool bStageOnly);
 bool StageCommitCustomPhysiqueBaseline(const TArray<int32>& Draft,bool bStageOnly);
 bool StageCommitCustomHair(int32 Hair,int32 FacialHair,bool bStageOnly);
 bool StageCommitCustomMarkings(const TArray<int32>& Choices,bool bStageOnly);
 TArray<int32> CustomAppearanceDraft;
 TArray<int32> CustomCommittedShape;
 TArray<int32> CustomCommittedColors;
 TArray<int32> CustomPhysiqueBaseline;
 TArray<int32> CustomHairChoices;
 TArray<int32> CustomMarkings;
 UPROPERTY(Transient) TMap<int32,TObjectPtr<UMaterialInterface>> CustomColorSources;
 UPROPERTY(Transient) TMap<int32,TObjectPtr<UMaterialInstanceDynamic>> CustomColorInstances;
 void ReleaseCustomPlayerColors();
 float PlayerUpperBody=0.f;
 float PlayerCore=0.f;
 float PlayerLegs=0.f;
 float PlayerConditioning=0.f;
 float PlayerMovementTrainingSeconds[3]={0.f,0.f,0.f};
 float NextPhysiqueHitAt=0.f;
 float NextPhysiqueArmorRefreshAt=0.f;
 // Presentation only. The four earned values remain the save authority.
 float DisplayedPhysique[4]={0.f,0.f,0.f,0.f};
 float PhysiqueVisualSeconds=0.f;
 bool bPhysiquePresentationInitialized=false;
 TArray<TWeakObjectPtr<USkeletalMeshComponent>> PhysiqueArmorCache;
 int32 LastPhysiqueVisualStep=-1;
 TWeakObjectPtr<USkeletalMeshComponent> LastPhysiqueBody;
 TWeakObjectPtr<USkeletalMesh> LastPhysiqueAsset;
 void TickPlayerPhysique(float DeltaSeconds,bool bSprinting);
 void ApplyPhysiqueMorphs(USkeletalMeshComponent* Component,bool bUseEarnedSnapshot=false) const;
 void TickPhysiquePresentation(float DeltaSeconds);
 void RecordPlayerPhysiqueHit(float Now,bool bHeavy);
 bool CanTrainPlayerPhysique() const;
 void AdvancePlayerPhysique(float UpperGain,float CoreGain,float LegsGain,float ConditioningGain);
 // Raw worn references are for validation and ownership protection only.
 int32 GetRawEquipmentSlotCode(int32 Slot) const;
 int32 GetCraftEquipmentSlot(int32 Code) const;
 bool CanCraftEquipmentCopy(int32 Code,int32 Slot) const;
 bool CanEditEquippedRings() const;
 int32 RingNavigationIndex=INDEX_NONE;
 int32 RingNavigationSwapSource=INDEX_NONE;
 int32 RingNavigationSwapCode=0;
 uint32 RingNavigationSwapRevision=0;
 uint64 RingNavigationSwapFingerprint=0;
 bool bRingNavigationSwapInterrupted=false;
 void ClearRingNavigationSwap();
 void ClearRingNavigationFocus();
 void ArmOrCancelRingNavigationSwap();
 void ConfirmRingNavigationAction();
 bool CanFocusRingNavigation() const;
 void ClearRingPointerDrag();
 void BeginRingPointerDrag(int32 BagIndex,int32 FingerIndex);
 int32 RingDragBagIndex=INDEX_NONE;
 int32 RingDragFingerIndex=INDEX_NONE;
 int32 RingDragCode=0;
 uint32 RingDragInventoryRevision=0;
 uint64 RingDragLoadoutFingerprint=0;
 mutable std::array<int8,MoonfallEquipmentLayout::RingSlotCount> RingDragTargetCache{};
 int32 GetLootComparisonTier(int32 Slot) const;
 void MarkEquipmentInventoryDirty();
 TArray<int64> BagInstanceIds;
 TArray<int64> VaultInstanceIds;
 int64 NextInventoryInstanceId=1;
 MoonfallRuneSockets::Ledger RuneLedger;
 MoonfallRuneSockets::ForgeProgress Jewelcrafting;
 bool CanChangeRunes() const;
 bool HasSocketedBagItem(int32 Index) const;
 int64 WornRuneInstanceIds[MoonfallEquipmentLayout::FullSlotCount]{};
 bool IsExplicitlyWornBagItem(int32 Index) const;
 void BindWornRuneInstance(int32 Slot,int32 BagIndex);
 MoonfallRuneSockets::RuneBonuses GetEquippedRuneBonuses() const;
 void CollectEquippedRuneIds(std::vector<uint64_t>& Out) const;
 void RefreshRuneHealthCapacity();
 float AppliedRuneHealthCapacity=0.f;
 mutable uint32 CachedRuneRevision=0;
 mutable uint64 CachedRuneLoadout=0;
 mutable int32 CachedRuneBagCount=INDEX_NONE;
 mutable MoonfallRuneSockets::RuneBonuses CachedRuneBonuses{};
 static bool ValidateRuneOwnership(const MoonfallRuneSockets::Ledger& Ledger,
     const TArray<int32>& BagCodes,const TArray<int64>& BagIds,
     const TArray<int32>& VaultCodes,const TArray<int64>& VaultIds,int64 NextId);
 bool HasAlignedInventoryInstances() const;
 int64 AllocateInventoryInstanceId();
 void InitializeLegacyInventoryInstances();
 static bool ValidateInventoryInstances(const TArray<int64>& Bag,const TArray<int64>& Vault,
     int32 BagCount,int32 VaultCount,int64 Next);
 uint32 EquipmentInventoryRevision=1;
 mutable uint32 CachedInventoryOrderRevision=0;
 mutable int32 CachedInventoryOrderMode=-1;
 mutable int32 CachedInventoryFilter=-2;
 mutable FString CachedInventorySearchText;
 mutable FString ParsedInventorySearchText;
 mutable TArray<FString> ParsedInventorySearchTerms;
 mutable TArray<int32> CachedInventoryOrder;
 mutable TArray<int32> CachedInventoryOrderSource;
 mutable uint32 CachedValidatedInventoryRevision=0;
 mutable uint64 CachedValidatedLoadoutFingerprint=0;
 mutable int32 CachedValidatedBagCount=INDEX_NONE;
 mutable TArray<int32> CachedValidatedEquipmentCodes;
 mutable uint32 CachedRingBonusInventoryRevision=0;
 mutable uint64 CachedRingBonusLoadoutFingerprint=0;
 mutable int32 CachedRingBonusBagCount=INDEX_NONE;
 mutable MoonfallEquipmentLayout::FRingBonuses CachedNativeRingBonuses{};
 int32 EquipBestExpandedLoadout();
 MoonfallEquipmentLayout::FRingBonuses GetNativeRingBonuses() const;
 // Fixed storage for slot IDs 3–23. Public gameplay remains gated until
 // the expanded inventory, loot and equipment UI are integrated.
 int32 ExtraEquippedCodes[21] = {};
 void RefreshEquipmentTier();
 MoonfallPerformance::FAudit PerformanceAudit;
 MoonfallPerformance::FStageAudit StageAudit;
 double NextStageAuditAt=-1;
 double StageAuditWarmupUntil=-1;
 int64 AuditDedicatedVideoMemory=-1;
 int64 AuditTextureMemory=-1;
 int64 AuditTexturePool=-1;
 void RefreshGraphicsMemoryAudit();
 void ExportBugReport();
 void RequestCharacterSave();
 void RequestCharacterSaveExit();
 FString CharacterSaveStatus;
 double CharacterExitArmedAt=-1.0;
 FString BugReportStatus;
 MoonfallDiagnostics::FBreadcrumbs BugBreadcrumbs;
 double LastBugReportAt=-1;
 double NextRecoverySnapshotAt=-1;
 FString RecoverySnapshotPath;
 void UpdateRecoverySnapshot(double Now);
 // Fallback for levels without a usable PlayerStart. Capture the actual
 // authored spawn before the saved checkpoint is applied during BeginPlay.
 FTransform InitialSpawnTransform = FTransform::Identity;
 bool bHasInitialSpawnTransform = false;
 bool RestoreSafeSpawnLocation();
 FVector RespawnCheckpointLocation = FVector::ZeroVector;
 bool bHasRespawnCheckpointLocation = false;
 // Never write a shrine save before the initial persistent slot has loaded.
 bool bWorldProgressInitialized = false;
 double CelestialSavedPhase = 0.0;
 double CelestialSessionAnchor = 0.0;
 bool bCelestialWaitInProgress = false;
 // Mark the occupied XY cell; routine two-minute autosave persists discovery.
 void RevealAtlasAtWorldLocation();
 // Collision-aware teleport during load can fire shrine overlaps before all
 // progress has been restored. Never allow nested discovery saves in this phase.
 bool bWorldProgressLoadInProgress = false;
 bool bRespawnInProgress = false;
 bool bWorldProgressSaveInProgress = false;
 // Protect an existing unsupported or unreadable slot from routine autosaves.
 // Cleared only after a supported save has been loaded successfully.
 bool bPersistentSaveWritesBlocked = false;
 static constexpr float CharacterAutosaveIntervalSeconds = 120.f;
 static constexpr float CharacterAutosaveRetrySeconds = 2.f;
 float SecondsSinceLastWorldSave = 0.f;
 float DefeatElapsedSeconds = 0.f;
 // Delay routine checkpoint overwrites after respawning into danger.
 float NextSafeCheckpointAt = 0.f;
 float RacePowerReadyAt = 0.f;
 float AscensionReadyAt=0.f;
 double ControllerMoralityPressedAt=-1.0;
 float AscensionPresentationStartedAt=-100.f;
 int32 AscensionPresentationPath=0;
 bool bAscensionPoseApplied=false;
 float RacePowerActiveUntil = 0.f;
 UPROPERTY(VisibleAnywhere) USpringArmComponent* CameraBoom;
 UPROPERTY(VisibleAnywhere) UCameraComponent* FollowCamera;
 // Scoped primary contact only: incidental or secondary kills cannot inherit the style.
 TWeakObjectPtr<AMoonfallEnemy> ContextualFinisherTarget;
 int32 ContextualFinisherStyle = 0;
 int32 ContextualFinisherSchool = INDEX_NONE;
 bool bContextualFinisherSecondary = false;
 int32 ContextualFinisherWeapon = INDEX_NONE;
 int32 ContextualFinisherWeaponCode = INDEX_NONE;
 int64 ContextualFinisherWeaponInstance = 0;
 int32 NativeFinisherWeapon = INDEX_NONE;
 int32 NativeFinisherSchool = INDEX_NONE;
 bool bNativeFinisherSecondary = false;
 float NativeFinisherDuration = 0.78f;
 bool bExecutionImpactPlayed = true;
 void PlayExecutionImpactCue();
 TWeakObjectPtr<UAnimMontage> ActiveExecutionMontage;
 TWeakObjectPtr<AMoonfallEnemy> ActiveExecutionVictim;
 uint32 ExecutionPresentationEpoch = 0;
 bool ExecutionAlternateNext[40] = {};
 int32 NativeFinisherWeaponCode = INDEX_NONE;
 int64 NativeFinisherWeaponInstance = 0;
 void CancelExecutionPresentation();
 bool IsFinisherPresentationBlocked() const;
 float LastFinisherKillAt = -100.f;
 float NativeFinisherStartedAt = -100.f;
 FVector NativeFinisherTarget = FVector::ZeroVector;
 FVector NativeFinisherOrigin = FVector::ZeroVector;
 FVector NativeFinisherForward = FVector::ForwardVector;
 int32 NativeFinisherStyle = 1;
 bool bNativeFinisherShatter = false;
 bool bNativeFinisherBoss = false;
 // Bounded queue keeps nearby rapid kills from erasing unfinished choreography.
 struct FPendingFinisher {
  FVector Target = FVector::ZeroVector;
  TWeakObjectPtr<AMoonfallEnemy> Enemy;
  int32 Style = 1;
  int32 ChainStep = 1;
  int32 WeaponStyle = INDEX_NONE;
  int32 School = INDEX_NONE;
  bool bSecondary = false;
  int32 WeaponCode = INDEX_NONE;
  int64 WeaponInstance = 0;
  float RequestedAt = -1.f;
  FVector RequestedOrigin = FVector::ZeroVector;
  bool bShatter = false;
  bool bBoss = false;
 };
 TArray<FPendingFinisher> PendingFinishers;
 static constexpr int32 MaxPendingFinishers = 8;
 void StartFinisherPresentation(const FPendingFinisher& Pending);
 UPROPERTY(VisibleAnywhere, Category="Moonfall|Finishers") UStaticMeshComponent* FinisherSlashA = nullptr;
 UPROPERTY(VisibleAnywhere, Category="Moonfall|Finishers") UStaticMeshComponent* FinisherSlashB = nullptr;
 UPROPERTY(VisibleAnywhere, Category="Moonfall|Finishers") UPointLightComponent* FinisherFlash = nullptr;
 void UpdateNativeFinisher(float DeltaSeconds);
 void ResetMeleeHitCombo();
 MoonfallOmniattack::FFlow SwordFlow;
 int32 LastSwingWeaponCode = INDEX_NONE;
 int32 LastSwingWeaponStyle = INDEX_NONE;
 int64 LastSwingWeaponInstance = 0;
 MoonfallCombatInputBuffer::FSingleSwing SwordBuffer;
 int32 BufferedSwordWeaponCode = INDEX_NONE;
 int32 BufferedSwordWeaponStyle = INDEX_NONE;
 int64 BufferedSwordWeaponInstance = 0;
 float NextMeleeAttackAt = 0.f;
 TWeakObjectPtr<AMoonfallEnemy> LastHitComboTarget;
 FMoonfallCompanionPartyRecord CompanionParty;
 TMap<FName,int32> CompanionProfiles;
 TMap<FName,FMoonfallCompanionGearRecord> CompanionGear;
 TWeakObjectPtr<AMoonfallEnemy> RecentCompanionAssistTarget;
 float RecentCompanionAssistHitAt=-100.f;
 float LastSuccessfulHitAt = -100.f;
 float LastCastTime[2] = {-100.f,-100.f};
 float NextDodgeAt = 0.f;
 MoonfallCombatInputBuffer::FSingleSwing DodgeBuffer;
 FVector BufferedDodgeDirection = FVector::ZeroVector;
 bool bDispatchingBufferedDodge = false;
 FVector IncomingDamageSource = FVector::ZeroVector;
 bool bHasIncomingDamageSource = false;
 bool bIncomingDamageDodgeOnly = false;
 int32 IncomingSwordAngle = -1;
 bool bLastIncomingHitParried = false;
 // Transient stack-scoped result sink; consumed before damage callbacks.
 float* PendingIncomingDamageResult=nullptr;
 FName* PendingIncomingGuardFeedback=nullptr;
 bool bPendingIncomingRelicContact=false;
 int32 PendingIncomingRelicProfile=0;
 float ParryWindowEndsAt = -1.f;
 float NextParryAt = 0.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.05", ClampMax="0.3")) float ParryWindowSeconds = 0.18f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.3", ClampMax="2.0")) float ParryCooldownSeconds = 0.8f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0")) float GuardStaminaCost = 8.f;
 // Guard stance costs stamina over time, even without an incoming strike.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="30.0")) float GuardStaminaDrainPerSecond = 6.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="1.0")) float GuardImpactStaminaScale = 0.15f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0")) float PerfectParryStaminaReward = 12.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="5.0")) float ParryCounterWindowSeconds = 2.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="1.0", ClampMax="2.0")) float ParryCounterDamageMultiplier = 1.25f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="100.0")) float ParryCounterPostureDamage = 15.f;
 // Different offensive schools can pressure enemy stance differently.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="3.0")) float OffensiveSpellPostureMultiplier = 1.f;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Combat") float ParryCounterUntil = -1.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="3.0")) float GuardBreakRecoverySeconds = 1.0f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Movement", meta=(ClampMin="0.2", ClampMax="1.0")) float GuardMoveSpeedMultiplier = 0.65f;
 float DamageImmunityUntil = 0.f;
 float PerfectDodgeWindowStartedAt = -1.f;
 float PerfectDodgeWindowUntil = -1.f;
 float LastPerfectDodgeRewardAt = -100.f;
 TWeakObjectPtr<AMoonfallEnemy> DodgeExecutionTarget;
 float DodgeExecutionUntil = -1.f;
 float ImpactCameraOffset = 0.f;
 float CameraObstructionHold=0.f;
 // Coalesce wheel bursts into one settings write, including on teardown.
 bool bCameraPreferencesDirty=false;
 double CameraPreferencesFlushAt=0.0;
 void QueueCameraPreferenceSave();
 void FlushCameraPreferences();
 float LastOffensiveImpactAt = -100.f;
 // Prevent synchronous cosmetic callbacks from recursively resolving attacks.
 bool bResolvingCombatAction = false;
 void ApplyConfirmedHitFeedback(float Now, float Damage, bool bBoss, bool bLethal);
 // Gameplay mouse wheel zoom; does not alter the minimap or combat HUD.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Camera", meta=(ClampMin="250.0", ClampMax="850.0")) float CameraDistance = 450.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Combat") float ManaRegenPerSecond = 8.f;
  UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="20.0")) float MenuHealthRegenPerSecond = 2.f;
  UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="1.0", ClampMax="2.0")) float MenuRecoveryMultiplier = 1.5f;
  UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="10.0")) float MenuHealthRegenDelaySeconds = 3.f;
  float MenuHealthRegenStartsAt = 0.f;
  UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="12.0")) float CombatRecoverySeconds = 5.f;
  UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="1.0")) float CombatManaRegenMultiplier = 0.5f;
  UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0", ClampMax="15.0")) float PerfectParryManaReward = 5.f;
  float CombatRecoveryEndsAt = 0.f;
 // Nonpersistent, timestamped only when health actually decreases. Gives
 // open live-world menus a reliable hit cue without polling enemy actors.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Combat")
 float LastRealDamageAt = -100.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Combat", meta=(ClampMin="0.24", ClampMax="5.0")) float DodgeCooldown = 1.3f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Movement", meta=(ClampMin="250.0", ClampMax="1200.0")) float DodgeLaunchSpeed = 650.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0")) float StaminaRegenPerSecond = 24.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Combat", meta=(ClampMin="0.0")) float PerfectDodgeStaminaReward = 10.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Movement", meta=(ClampMin="0.0")) float SprintStaminaDrainPerSecond = 18.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Movement", meta=(ClampMin="1.0", ClampMax="2.5")) float SprintSpeedMultiplier = 1.45f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Movement", meta=(ClampMin="0.0")) float SprintRestartStamina = 30.f;
 UPROPERTY(EditAnywhere, Category="Moonfall|Movement", meta=(ClampMin="1.0", ClampMax="20.0")) float SprintAccelerationRate = 9.f;
 float NormalWalkSpeed = 600.f;
 bool bSprintHeld = false;
 bool bSprintExhausted = false;
 float StaminaRegenStartsAt = 0.f;
 virtual void StopJumping() override;
 void TryJump();
 void ControllerConfirm();
 void ControllerConfirmRelease();
 void ControllerBack();
 void ControllerLootOrSalvage();
 void ControllerLeftShoulder();
 void ControllerRightShoulder();
 void ControllerRightTrigger();
 void ControllerLeftTrigger();
 void MoveForward(float Amount);
 void MoveRight(float Amount);
 void Turn(float Amount);
 void LookUp(float Amount);
 void ZoomCameraIn();
 void ZoomCameraOut();
 void CastLeft();
 void CastRight();
 void CastBoth();
 void Dodge();
 void BeginSprint();
 void EndSprint();
 void BreakGuard();
 void BeginGuard();
 void EndGuard();
 void ControllerRightStickPress();
 void ControllerRightStickRelease();
 bool bControllerGuardStarted = false;
 bool bControllerJumpStarted = false;
 void InventorySalvage();
 void OpenOptions();
 void ConfirmCelestialWait();
 void AdjustCelestialWait(int32 Direction);
 void OptionsUp();
 void OptionsDown();
 void OptionsLeft();
 void OptionsRight();
 void AdjustOption(int32 Direction);
 void CycleGraphicsQuality();
 void ToggleDisplayMode();
 int32 RollEquipmentCode(bool bEliteEnemy, bool bBossEnemy);
 bool CollectGroundEquipmentCodeImpl(int32 ItemCode, int32 DungeonTreasureKey);
 TArray<FMoonfallWorldLootRecord> PendingWorldLoot;
 bool RegisterPersistentEquipmentDrops(const TArray<FMoonfallWorldLootRecord>& Drops,int32 RuneRewardId=0);
 void RestorePendingWorldEquipmentDrops();
 bool TryCast(int32 School, int32 Hand, float Multiplier);
 bool TryPlayAuthoredSpellImpact(int32 School, const FVector& Point, float Multiplier);
 bool TryPlayBoundedSpellFX(UNiagaraSystem* System,const FVector& Point,float Multiplier,bool bAmbientContact=false,float LifetimeSeconds=2.f);
 struct FActiveSpellFX {
  TWeakObjectPtr<UNiagaraComponent> Component;
  FTimerHandle Cleanup;
  bool bAmbientContact=false;
 };
 TArray<FActiveSpellFX,TInlineAllocator<4>> ActiveSpellImpactFX;
 bool bClearingSpellFX=false;
 bool bSpawningSpellFX=false;
 uint32 SpellFXEpoch=0;
 // Separate from graphics settings: only a new gameplay lifecycle invalidates incoming attacks.
 uint32 CombatLifecycleEpoch=0;
 void ClearActiveSpellFX();
 float LastFallbackSpellFXAt=-100.f;
 float LastEnemyImpactSoundAt=-100.f;
 float LastImportantEnemyImpactSoundAt=-100.f;
 bool bPublishingEnemyContactFeedback=false;
 void TryPlayCombatImpactSound(USoundBase* Sound,const FVector& Point,bool bImportant,float Now,
     float Volume=1.f,float Pitch=1.f,bool bExecution=false);
 void TryPlayPlayerMeleeFeedback(int32 Angle,const FVector& Point,float Damage,bool bCritical,bool bRiposte,bool bKill,bool bSecondary);
 bool TryPlayPlayerSpellFeedback(int32 School,const FVector& Point,float Amount,float Multiplier,
     bool bDual,bool bCritical,bool bRiposte,bool bReaction,bool bKill);
 bool bEquipmentCraftInProgress = false;
 bool bEquipBestInProgress = false;
 bool bTalentAllocationInProgress = false;
 // Session-only owned gear choices made at zero HP; never serialized as loot.
 int32 DefeatedEquipmentSelection[24] = {};
 bool EquipInventoryItemWithPreviousTier(int32 InventoryIndex, int32 PreviousTierOverride, int32 TargetSlot = INDEX_NONE);
};