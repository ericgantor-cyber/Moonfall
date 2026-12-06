#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MoonfallActorRigComponent.generated.h"

class USkeletalMeshComponent;
class UAnimMontage;
class UPrimitiveComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

// Read-only locomotion input for authored animation blueprints. Unreal units
// are cm/s; the local frame follows actor yaw, not a camera or mesh offset.
USTRUCT(BlueprintType)
struct MOONFALLUNREAL_API FMoonfallRigMotionSample
{
 GENERATED_BODY()

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 bool bValid = false;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 FVector LocalVelocity = FVector::ZeroVector;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 float GroundSpeed = 0.f;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 bool bMoving = false;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 bool bFalling = false;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 bool bSwimming = false;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 bool bCrouching = false;

 static FMoonfallRigMotionSample FromVelocity(const FVector& WorldVelocity, double ActorYaw);
};

// Cosmetic look-at angles in the actor's yaw-relative frame. The caller
// chooses an attention target; this never rotates the actor or controller.
USTRUCT(BlueprintType)
struct MOONFALLUNREAL_API FMoonfallRigLookSample
{
 GENERATED_BODY()

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 bool bValid = false;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 bool bWithinLimits = false;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 float Yaw = 0.f;

 UPROPERTY(BlueprintReadOnly, Category="Moonfall|Rig")
 float Pitch = 0.f;

 static FMoonfallRigLookSample FromDirection(const FVector& Direction, double ActorYaw, float MaxYaw, float MaxPitch);
};

// Explicit material binding. Only existing normalized scalar parameters
// authored for this actor may be changed (e.g. wetness or surface dirt).
USTRUCT(BlueprintType)
struct MOONFALLUNREAL_API FMoonfallRigMaterialBinding
{
 GENERATED_BODY()

 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Rig")
 int32 MaterialSlot = INDEX_NONE;

 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Rig")
 FName Parameter = NAME_None;
};

// Optional cosmetic budget. Gameplay animations, collision and visibility
// are never changed by these tiers.
UENUM(BlueprintType)
enum class EMoonfallRigVisualTier : uint8
{
 Full,
 Reduced,
 Minimal
};

UENUM(BlueprintType)
enum class EMoonfallAnimationState : uint8
{
 Idle, Walk, Sprint, Swim, Airborne, Work, Social, Alert, Attack, Defeated, Transform, Stagger, Recover
};

// Optional adapter for Blueprint NPCs and other actors. Unlike combat pawns,
// it never replaces an imported mesh, skeleton, material or animation asset.
UCLASS(ClassGroup=(Moonfall), meta=(BlueprintSpawnableComponent))
class MOONFALLUNREAL_API UMoonfallActorRigComponent : public UActorComponent
{
 GENERATED_BODY()
public:
 UMoonfallActorRigComponent();

 // For actors with multiple skeletal meshes, choose the intended rig
 // explicitly. When unset, auto-discovery selects the first valid mesh.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Rig")
 TObjectPtr<USkeletalMeshComponent> PreferredRigMesh = nullptr;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Rig")
 TObjectPtr<USkeletalMeshComponent> ActiveRigMesh = nullptr;

 // Assign montages in the actor Blueprint; missing cues do not affect gameplay.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Rig")
 TMap<FName, TObjectPtr<UAnimMontage>> MontageCues;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Rig")
 bool bRigAvailable = false;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Rig")
 bool bLastCuePlayed = false;

 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig")
 void RefreshRig();

 // These helpers expose available cues to Blueprint UI/AI without Tick.
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig")
 bool HasRigCue(FName CueId) const;

 UFUNCTION(BlueprintPure, Category="Moonfall|Rig")
 TArray<FName> GetRigCueIds() const;

 // Report actual montage playback for AI transitions and UI without polling.
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig")
 bool IsRigCuePlaying(FName CueId) const;

 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig")
 bool PlayRigCue(FName CueId);

 // Sample once on the game thread when updating animation state.
 // Does not modify movement, mesh, animation mode, or gameplay.
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig|Presentation")
 FMoonfallRigMotionSample GetRigMotionSample() const;

 // Caller-driven state and displacement sampling. No new timer or Tick.
 void SampleAnimationMotion(double Now);
 void RecordAnimationStep(const FVector& Before,double Now,double StepSeconds);
 void SetAnimationState(EMoonfallAnimationState State,double Now);
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Rig|Animation")
 EMoonfallAnimationState AnimationState=EMoonfallAnimationState::Idle;
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig|Animation")
 float GetAnimationStateSeconds() const;
 // Optional authored ambient state or reaction cue, retried only on state change.
 void UpdateAmbientAnimationCue(FName Cue);

 // Read on the game thread; authored animation graphs may blend these
 // angles into head/neck motion. No automatic target acquisition.
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig|Presentation")
 FMoonfallRigLookSample GetRigLookSample(const FVector& WorldTarget, float MaxYaw = 65.f, float MaxPitch = 35.f) const;

 // A short-lived cosmetic attention target from an existing social event.
 void SetSocialAttention(AActor* Target, double DurationSeconds);
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig|Presentation")
 FMoonfallRigLookSample GetSocialAttentionSample() const;

 // Separate explicit allowlist: never resolve cosmetic requests through
 // combat MontageCues. Author only presentation-safe animation assets
 // (including their notifies and referenced animation sequences).
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Rig|Presentation")
 TMap<FName, TObjectPtr<UAnimMontage>> PresentationCues;

 // Cosmetic cues (gestures, idle variations, facial montages) must not
 // introduce root motion or interrupt unrelated montage groups.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Presentation")
 bool PlayPresentationCue(FName CueId, float PlayRate = 1.f);

 // Read-only discovery and targeted cancellation for authored cosmetic cues.
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig|Presentation")
 bool HasPresentationCue(FName CueId) const;

 UFUNCTION(BlueprintPure, Category="Moonfall|Rig|Presentation")
 bool IsPresentationCuePlaying(FName CueId) const;

 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Presentation")
 bool StopPresentationCue(FName CueId, float BlendOutSeconds = 0.2f);

 // Per-character expression aliases resolve only to existing, authored
 // morph targets. Empty maps leave the character's appearance untouched.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Rig|Presentation")
 TMap<FName, FName> ExpressionMorphs;

 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Presentation")
 bool SetRigExpression(FName ExpressionId, float Weight);

 // Only clears this expression's target. Ambiguous aliases are rejected.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Presentation")
 bool ClearRigExpression(FName ExpressionId);

 // Stop only the requested montage, never unrelated hero/NPC animations.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig")
 bool StopRigCue(FName CueId, float BlendOutSeconds = 0.2f);

 // Caller-driven distance budget, with hysteresis to avoid tier flicker.
 // Distances are centimeters. Important characters always retain Full.
 UFUNCTION(BlueprintPure, Category="Moonfall|Rig|Presentation")
 static EMoonfallRigVisualTier ChooseVisualTier(float DistanceCm, EMoonfallRigVisualTier PreviousTier, bool bImportantCharacter = false);

 // Native callers can avoid a square root and duplicate distance policy.
 static EMoonfallRigVisualTier ChooseVisualTierSquared(double DistanceSquaredCm, EMoonfallRigVisualTier PreviousTier, bool bImportantCharacter);

 // Update only an already registered rig, using an existing actor update.
 // Does not discover meshes or add a timer.
 void UpdateVisualTierFromObserver(const FVector& ObserverLocation, bool bImportantCharacter);

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Rig|Presentation")
 EMoonfallRigVisualTier VisualTier = EMoonfallRigVisualTier::Full;

 // Minimal suppresses new cosmetic cues only. Existing animations are
 // never interrupted. No automatic distance polling is introduced.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Presentation")
 bool SetRigVisualTier(EMoonfallRigVisualTier NewTier);

 // Explicit per-character visual controls; empty by default.
 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Rig|Cosmetics")
 TMap<FName, FMoonfallRigMaterialBinding> MaterialScalars;

 // Shared bounded visual signal. Invalid input leaves the output untouched.
 static bool TryQuantizeResourceVisual(float Current, float Maximum, bool bInvert, float& OutValue)
 {
  if (!FMath::IsFinite(Current) || !FMath::IsFinite(Maximum) || Maximum < 1.f) return false;
  const float Fraction = FMath::Clamp(Current, 0.f, Maximum) / Maximum;
  const float Signal = bInvert ? 1.f - Fraction : Fraction;
  OutValue = float(FMath::RoundToInt(Signal * 10.f)) / 10.f;
  return true;
 }

 // Sets a normalized existing material scalar on a private runtime instance.
 // Does not change texture assets, global materials or gameplay state.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Cosmetics")
 bool SetRigMaterialScalar(FName ControlId, float Value);

 // Releases only a material slot still owned by this adapter. Restores
 // its original material, including all authored default parameters.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Cosmetics")
 bool RestoreRigMaterialSlot(int32 MaterialSlot);

 // Call before an authored in-place skeletal asset swap. Returns false if
 // any still-owned slot cannot be restored; do not proceed in that case.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Cosmetics")
 bool PrepareRigForAssetChange();

 // Optional visual-only equipment (armor, weapons, accessories) authored on
 // the same actor. Never spawns or replaces artwork or changes collision.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Cosmetics")
 bool AttachRigCosmetic(UPrimitiveComponent* Cosmetic, FName SocketName);

 // Suspend or resume existing authored cloth simulation; never creates cloth.
 // Call only when the presentation budget changes, not every frame.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Rig|Cosmetics")
 bool SetRigClothSuspended(bool bSuspended);

 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Rig")
 void OnRigCue(FName CueId, bool bPlayed);

protected:
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
 // Pure reads never refresh; mutations use one shared validation path.
 USkeletalMeshComponent* GetCurrentRig() const;
 UAnimMontage* FindCompatiblePresentationCue(FName CueId, const USkeletalMeshComponent* Mesh) const;
 USkeletalMeshComponent* ResolveCurrentRig();
 // Cleanup only a recorded mesh/asset pair and its still-owned slots.
 bool RestoreOwnedMaterialSlot(USkeletalMeshComponent* Mesh, int32 MaterialSlot);
 void ReleaseOwnedMaterials(USkeletalMeshComponent* Mesh);
 FVector AnimationSampleLocation=FVector::ZeroVector;
 FVector AnimationSampleVelocity=FVector::ZeroVector;
 double AnimationSampleAt=-1.0;
 double AnimationStateSince=-1.0;
 FName LastAmbientAnimationCue=NAME_None;
 TWeakObjectPtr<AActor> SocialAttentionTarget;
 double SocialAttentionUntil=-1.0;
 TWeakObjectPtr<USkeletalMeshComponent> RigMesh;
 TMap<int32, TWeakObjectPtr<UMaterialInstanceDynamic>> PrivateMaterialInstances;
 TMap<int32, TWeakObjectPtr<UMaterialInterface>> OriginalMaterials;
 // Detect a changed skeletal mesh on the next requested cue, without Tick.
 TWeakObjectPtr<UObject> ObservedRigAsset;
 TWeakObjectPtr<USkeletalMeshComponent> ObservedPreferredRigMesh;
};
