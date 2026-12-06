#include "MoonfallActorRigComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

FMoonfallRigMotionSample FMoonfallRigMotionSample::FromVelocity(const FVector& WorldVelocity, double ActorYaw)
{
 FMoonfallRigMotionSample Sample;
 if (WorldVelocity.ContainsNaN() || !FMath::IsFinite(ActorYaw))
  return Sample;
 const double Speed = WorldVelocity.Size2D();
 // Reject invalid or unrepresentable animation inputs.
 if (!FMath::IsFinite(Speed) || Speed > static_cast<double>(TNumericLimits<float>::Max()))
  return Sample;
 const FVector Local = FRotator(0.0, FRotator::NormalizeAxis(ActorYaw), 0.0).UnrotateVector(WorldVelocity);
 if (Local.ContainsNaN()) return Sample;
 Sample.bValid = true;
 Sample.LocalVelocity = Local;
 Sample.GroundSpeed = static_cast<float>(Speed);
 Sample.bMoving = Speed > 3.0;
 return Sample;
}

FMoonfallRigMotionSample UMoonfallActorRigComponent::GetRigMotionSample() const
{
 if (!IsInGameThread()) return FMoonfallRigMotionSample();
 const AActor* Owner = GetOwner();
 if (!IsValid(Owner)) return FMoonfallRigMotionSample();
 FVector Velocity=Owner->GetVelocity();
 // AActor residents and enemies move through swept offsets, not CharacterMovement.
 // Use the measured sample only while fresh; never infer speed from a teleport.
 if(!Cast<ACharacter>(Owner)&&Owner->GetWorld()&&AnimationSampleAt>=0.0){
  const double Age=Owner->GetWorld()->GetTimeSeconds()-AnimationSampleAt;
  if(FMath::IsFinite(Age)&&Age>=0.0&&Age<=1.0)Velocity=AnimationSampleVelocity;
 }
 FMoonfallRigMotionSample Sample = FMoonfallRigMotionSample::FromVelocity(Velocity, Owner->GetActorRotation().Yaw);
 if (!Sample.bValid) return Sample;
 if (const ACharacter* Character = Cast<ACharacter>(Owner))
 {
  if (const UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
  {
   Sample.bFalling = Movement->IsFalling();
   Sample.bSwimming = Movement->IsSwimming();
   Sample.bCrouching = Movement->IsCrouching();
  }
 }
 return Sample;
}

void UMoonfallActorRigComponent::SampleAnimationMotion(double Now){
 if(!IsInGameThread())return;
 const auto* Owner=GetOwner();
 if(!IsValid(Owner)||Owner->IsActorBeingDestroyed()||Owner->GetNetMode()==NM_DedicatedServer||!FMath::IsFinite(Now)||Now<0.0)return;
 const FVector Location=Owner->GetActorLocation();
 if(Location.ContainsNaN()){AnimationSampleAt=-1.0;AnimationSampleVelocity=FVector::ZeroVector;return;}
 const double Delta=Now-AnimationSampleAt;
 if(AnimationSampleAt>=0.0&&Delta>=0.0&&Delta<.025)return;
 AnimationSampleVelocity=FVector::ZeroVector;
 if(AnimationSampleAt>=0.0&&Delta>=.025&&Delta<=1.0){
  const FVector Displacement=Location-AnimationSampleLocation;
  const FVector Candidate=Displacement/Delta;
  if(!Candidate.ContainsNaN()&&Displacement.SizeSquared()<=FMath::Square(300.0)&&Candidate.SizeSquared()<=FMath::Square(2400.0))
   AnimationSampleVelocity=Candidate;
 }
 AnimationSampleLocation=Location;AnimationSampleAt=Now;
}
void UMoonfallActorRigComponent::RecordAnimationStep(const FVector& Before,double Now,double StepSeconds){
 const auto* Owner=GetOwner();
 if(!IsInGameThread()||!IsValid(Owner)||Owner->IsActorBeingDestroyed()||Owner->GetNetMode()==NM_DedicatedServer
    ||!FMath::IsFinite(Now)||Now<0.0||!FMath::IsFinite(StepSeconds)||StepSeconds<.025||StepSeconds>1.0)return;
 const FVector Location=Owner->GetActorLocation();
 if(Location.ContainsNaN()||Before.ContainsNaN())return;
 const FVector Displacement=Location-Before;
 const FVector Candidate=Displacement/StepSeconds;
 AnimationSampleVelocity=!Candidate.ContainsNaN()&&Displacement.SizeSquared()<=FMath::Square(300.0)
    &&Candidate.SizeSquared()<=FMath::Square(2400.0)?Candidate:FVector::ZeroVector;
 AnimationSampleLocation=Location;AnimationSampleAt=Now;
}
void UMoonfallActorRigComponent::SetAnimationState(EMoonfallAnimationState State,double Now){
 if(!IsInGameThread()||!IsValid(GetOwner())||GetOwner()->GetNetMode()==NM_DedicatedServer||!FMath::IsFinite(Now)||Now<0.0)return;
 if(AnimationState!=State||AnimationStateSince<0.0||Now<AnimationStateSince){AnimationState=State;AnimationStateSince=Now;}
}
float UMoonfallActorRigComponent::GetAnimationStateSeconds() const{
 const auto* Owner=GetOwner();
 if(!IsInGameThread()||!IsValid(Owner)||!Owner->GetWorld()||AnimationStateSince<0.0)return 0.f;
 const double Age=Owner->GetWorld()->GetTimeSeconds()-AnimationStateSince;
 return FMath::IsFinite(Age)?static_cast<float>(FMath::Clamp(Age,0.0,3600.0)):0.f;
}
void UMoonfallActorRigComponent::UpdateAmbientAnimationCue(FName Cue){
 if(!IsInGameThread()||!GetCurrentRig()||VisualTier==EMoonfallRigVisualTier::Minimal)return;
 if(Cue==LastAmbientAnimationCue)return;
 // Record once per transition; never interrupt an existing montage or retry every pulse.
 LastAmbientAnimationCue=Cue;
 if(!Cue.IsNone()&&HasPresentationCue(Cue))PlayPresentationCue(Cue);
}
FMoonfallRigLookSample FMoonfallRigLookSample::FromDirection(const FVector& Direction, double ActorYaw, float MaxYaw, float MaxPitch)
{
 FMoonfallRigLookSample Sample;
 if (Direction.ContainsNaN() || !FMath::IsFinite(ActorYaw)
     || !FMath::IsFinite(MaxYaw) || !FMath::IsFinite(MaxPitch)
     || MaxYaw < 0.f || MaxYaw > 90.f || MaxPitch < 0.f || MaxPitch > 90.f)
  return Sample;
 const double LengthSquared = Direction.SizeSquared();
 if (!FMath::IsFinite(LengthSquared) || LengthSquared < UE_SMALL_NUMBER)
  return Sample;
 const FVector Local = FRotator(0.0, FRotator::NormalizeAxis(ActorYaw), 0.0)
     .UnrotateVector(Direction / FMath::Sqrt(LengthSquared));
 if (Local.ContainsNaN()) return Sample;
 const double Horizontal = Local.Size2D();
 const double YawDegrees = Horizontal > UE_SMALL_NUMBER
     ? FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X)) : 0.0;
 const double PitchDegrees = FMath::RadiansToDegrees(FMath::Atan2(Local.Z, Horizontal));
 Sample.bValid = true;
 Sample.bWithinLimits = FMath::Abs(YawDegrees) <= MaxYaw && FMath::Abs(PitchDegrees) <= MaxPitch;
 Sample.Yaw = static_cast<float>(FMath::Clamp(YawDegrees, -static_cast<double>(MaxYaw), static_cast<double>(MaxYaw)));
 Sample.Pitch = static_cast<float>(FMath::Clamp(PitchDegrees, -static_cast<double>(MaxPitch), static_cast<double>(MaxPitch)));
 return Sample;
}

FMoonfallRigLookSample UMoonfallActorRigComponent::GetRigLookSample(const FVector& WorldTarget, float MaxYaw, float MaxPitch) const
{
 if (!IsInGameThread()) return FMoonfallRigLookSample();
 const AActor* Owner = GetOwner();
 if (!IsValid(Owner) || WorldTarget.ContainsNaN()) return FMoonfallRigLookSample();
 FVector EyeLocation;
 FRotator EyeRotation;
 Owner->GetActorEyesViewPoint(EyeLocation, EyeRotation);
 return FMoonfallRigLookSample::FromDirection(WorldTarget - EyeLocation, Owner->GetActorRotation().Yaw, MaxYaw, MaxPitch);
}

void UMoonfallActorRigComponent::SetSocialAttention(AActor* Target,double DurationSeconds)
{
 if(!IsInGameThread())return;
 SocialAttentionTarget.Reset();SocialAttentionUntil=-1.0;
 const AActor* Owner=GetOwner();
 if(!IsValid(Owner)||Owner->IsActorBeingDestroyed()||Owner->GetNetMode()==NM_DedicatedServer
    ||!GetCurrentRig()||VisualTier==EMoonfallRigVisualTier::Minimal
    ||!IsValid(Target)||Target==Owner||Target->IsActorBeingDestroyed()
    ||!Owner->GetWorld()||Target->GetWorld()!=Owner->GetWorld()
    ||!FMath::IsFinite(DurationSeconds)||DurationSeconds<=0.0)return;
 const double Now=Owner->GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.0)return;
 SocialAttentionTarget=Target;
 SocialAttentionUntil=Now+FMath::Min(DurationSeconds,5.0);
}

FMoonfallRigLookSample UMoonfallActorRigComponent::GetSocialAttentionSample() const
{
 if(!IsInGameThread()||!GetCurrentRig()||VisualTier==EMoonfallRigVisualTier::Minimal)return {};
 const AActor* Owner=GetOwner();
 const AActor* Target=SocialAttentionTarget.Get();
 if(!IsValid(Owner)||Owner->GetNetMode()==NM_DedicatedServer||!Owner->GetWorld()
    ||!IsValid(Target)||Target->IsActorBeingDestroyed()||Target->IsHidden()
    ||Target->GetWorld()!=Owner->GetWorld())return {};
 if(AnimationState!=EMoonfallAnimationState::Idle&&AnimationState!=EMoonfallAnimationState::Social
    &&AnimationState!=EMoonfallAnimationState::Work)return {};
 if(GetRigMotionSample().bMoving)return {};
 const double Now=Owner->GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.0||Now>=SocialAttentionUntil||SocialAttentionUntil-Now>5.0)return {};
 const FVector From=Owner->GetActorLocation(),To=Target->GetActorLocation();
 if(From.ContainsNaN()||To.ContainsNaN()||FVector::DistSquared(From,To)>FMath::Square(400.0)
    ||FMath::Abs(From.Z-To.Z)>120.0)return {};
 FVector EyeLocation;FRotator EyeRotation;
 Target->GetActorEyesViewPoint(EyeLocation,EyeRotation);
 const auto Sample=GetRigLookSample(EyeLocation,55.f,25.f);
 return Sample.bWithinLimits?Sample:FMoonfallRigLookSample();
}

UMoonfallActorRigComponent::UMoonfallActorRigComponent()
{
 PrimaryComponentTick.bCanEverTick = false;
}

void UMoonfallActorRigComponent::BeginPlay()
{
 Super::BeginPlay();
 RefreshRig();
}

void UMoonfallActorRigComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
 ReleaseOwnedMaterials(RigMesh.Get());
 RigMesh.Reset();
 ActiveRigMesh = nullptr;
 ObservedRigAsset.Reset();
 ObservedPreferredRigMesh.Reset();
 bRigAvailable = false;
 bLastCuePlayed = false;
 Super::EndPlay(EndPlayReason);
}

USkeletalMeshComponent* UMoonfallActorRigComponent::GetCurrentRig() const
{
 if (!IsInGameThread()) return nullptr;
 const AActor* Owner = GetOwner();
 USkeletalMeshComponent* Mesh = RigMesh.Get();
 if (!IsValid(Owner) || Owner->IsTemplate() || Owner->IsActorBeingDestroyed() || !IsValid(Mesh)
     || Mesh->GetOwner() != Owner || !Mesh->IsRegistered()
     || PreferredRigMesh.Get() != ObservedPreferredRigMesh.Get()
     || (PreferredRigMesh != nullptr && PreferredRigMesh.Get() != Mesh)
     || !IsValid(Mesh->GetSkeletalMeshAsset())
     || Mesh->GetSkeletalMeshAsset() != ObservedRigAsset.Get())
  return nullptr;
 return Mesh;
}

USkeletalMeshComponent* UMoonfallActorRigComponent::ResolveCurrentRig()
{
 if (!IsInGameThread()) return nullptr;
 if (USkeletalMeshComponent* Mesh = GetCurrentRig()) return Mesh;
 RefreshRig();
 return GetCurrentRig();
}

void UMoonfallActorRigComponent::RefreshRig()
{
 if (!IsInGameThread()) return;
 const TWeakObjectPtr<USkeletalMeshComponent> PreviousMesh = RigMesh;
 RigMesh.Reset();
 ActiveRigMesh = nullptr;
 AActor* Owner = GetOwner();
 if (IsValid(Owner) && !Owner->IsTemplate() && !Owner->IsActorBeingDestroyed())
 {
  // An explicitly selected rig must belong to the same actor. A rig
  // reference on another actor is never safe to animate from this component.
  if (PreferredRigMesh != nullptr)
  {
   if (IsValid(PreferredRigMesh)
       && PreferredRigMesh->IsRegistered() && PreferredRigMesh->GetOwner() == Owner
       && IsValid(PreferredRigMesh->GetSkeletalMeshAsset()))
    RigMesh = PreferredRigMesh;
   // Fail closed for invalid explicit selections rather than silently
   // animating an unrelated mesh such as an NPC's clothing or equipment.
  }
  else
  {
   // ACharacter actors have a canonical body mesh. Prefer it to clothing,
   // weapon or cosmetic skeletal components found earlier in component order.
   if (const ACharacter* Character = Cast<ACharacter>(Owner))
   {
    USkeletalMeshComponent* MainMesh = Character->GetMesh();
    if (IsValid(MainMesh) && MainMesh->IsRegistered() && MainMesh->GetOwner() == Owner
        && IsValid(MainMesh->GetSkeletalMeshAsset()))
     RigMesh = MainMesh;
   }
   // Non-Character actors may discover a single valid skeletal mesh.
   // Multiple candidates require explicit author selection. Never fall
   // back to a character's clothing when its canonical body is missing.
   else
   {
    TArray<USkeletalMeshComponent*> Candidates;
    Owner->GetComponents<USkeletalMeshComponent>(Candidates);
    for (USkeletalMeshComponent* Mesh : Candidates)
    {
     if (IsValid(Mesh) && Mesh->IsRegistered() && Mesh->GetOwner() == Owner
         && IsValid(Mesh->GetSkeletalMeshAsset()))
     {
      if (RigMesh.IsValid())
      {
       RigMesh.Reset();
       break;
      }
      RigMesh = Mesh;
     }
    }
   }
  }
 }
 if (PreviousMesh != RigMesh
     || (RigMesh.IsValid() && RigMesh->GetSkeletalMeshAsset() != ObservedRigAsset.Get()))
 {
  // Restore original slots or clear our lingering override on a new asset.
  // Never carry an old material over to a different skeletal asset.
  ReleaseOwnedMaterials(PreviousMesh.Get());
 }
 ActiveRigMesh = RigMesh.Get();
 ObservedPreferredRigMesh = PreferredRigMesh;
 ObservedRigAsset = RigMesh.IsValid() ? RigMesh->GetSkeletalMeshAsset() : nullptr;
 bRigAvailable = GetCurrentRig() != nullptr;
 if(PreviousMesh!=RigMesh)LastAmbientAnimationCue=NAME_None;
 bLastCuePlayed = false;
}

bool UMoonfallActorRigComponent::HasRigCue(FName CueId) const
{
 // A cue is available only when it can run on the currently observed rig.
 // Keep this BlueprintPure query side-effect free; PlayRigCue refreshes
 // after a mesh swap before attempting to play anything.
 if (CueId.IsNone()) return false;
 const USkeletalMeshComponent* Mesh = GetCurrentRig();
 if (!Mesh) return false;
 const TObjectPtr<UAnimMontage>* Entry = MontageCues.Find(CueId);
 return Entry && IsValid(Entry->Get()) && IsValid(Entry->Get()->GetSkeleton())
     && Entry->Get()->GetSkeleton() == RigMesh->GetSkeletalMeshAsset()->GetSkeleton();
}

TArray<FName> UMoonfallActorRigComponent::GetRigCueIds() const
{
 TArray<FName> Result;
 if (!GetCurrentRig()) return Result;
 Result.Reserve(MontageCues.Num());
 for (const auto& Pair : MontageCues)
  if (HasRigCue(Pair.Key))
   Result.Add(Pair.Key);
 Result.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
 return Result;
}

bool UMoonfallActorRigComponent::IsRigCuePlaying(FName CueId) const
{
 if (!HasRigCue(CueId)) return false;
 const UAnimInstance* Anim = RigMesh->GetAnimInstance();
 return IsValid(Anim) && Anim->Montage_IsPlaying(MontageCues.FindChecked(CueId).Get());
}

bool UMoonfallActorRigComponent::PlayRigCue(FName CueId)
{
 if (!IsInGameThread()) return false;
 // Refresh on demand after swapping an NPC mesh or the preferred rig.
 // This component never polls, spawns geometry, or alters imported assets.
 AActor* Owner = GetOwner();
 ResolveCurrentRig();
 bLastCuePlayed = false;
 // Fail closed on an absent rig or cue but always notify the Blueprint.
 if (!CueId.IsNone() && IsValid(Owner) && GetCurrentRig())
 {
  const TObjectPtr<UAnimMontage>* Entry = MontageCues.Find(CueId);
  if (Entry && IsValid(Entry->Get())
      && IsValid(Entry->Get()->GetSkeleton())
      && Entry->Get()->GetSkeleton() == RigMesh->GetSkeletalMeshAsset()->GetSkeleton())
  {
   // A montage authored for a different skeleton must not be played on
   // this rig. Use an explicitly compatible animation asset instead.
   // Animation instances may be pending destruction during a rig hot-swap.
   // Check UObject validity before calling into Montage_Play.
   UAnimInstance* Anim = RigMesh->GetAnimInstance();
   if (IsValid(Anim))
   {
    const float Duration = Anim->Montage_Play(Entry->Get(), 1.f);
    bLastCuePlayed = FMath::IsFinite(Duration) && Duration > 0.f;
   }
  }
 }
 // Blueprint callbacks may replace or destroy their owning actor.
 // Capture the outcome first and do not access this component afterward.
 const bool bPlayed = bLastCuePlayed;
 OnRigCue(CueId, bPlayed);
 return bPlayed;
}

EMoonfallRigVisualTier UMoonfallActorRigComponent::ChooseVisualTier(float DistanceCm, EMoonfallRigVisualTier PreviousTier, bool bImportantCharacter)
{
 if (!FMath::IsFinite(DistanceCm) || DistanceCm < 0.f)
  return EMoonfallRigVisualTier::Full;
 return ChooseVisualTierSquared(FMath::Square(static_cast<double>(DistanceCm)), PreviousTier, bImportantCharacter);
}

EMoonfallRigVisualTier UMoonfallActorRigComponent::ChooseVisualTierSquared(double DistanceSquaredCm, EMoonfallRigVisualTier PreviousTier, bool bImportantCharacter)
{
 // Unknown distances retain full fidelity instead of suppressing cues.
 if (bImportantCharacter || !FMath::IsFinite(DistanceSquaredCm) || DistanceSquaredCm < 0.0)
  return EMoonfallRigVisualTier::Full;
 // Preserve the existing 17/23 m and 45/55 m hysteresis boundaries.
 constexpr double NearEnter = 1700.0 * 1700.0;
 constexpr double NearExit = 2300.0 * 2300.0;
 constexpr double FarEnter = 5500.0 * 5500.0;
 constexpr double FarExit = 4500.0 * 4500.0;
 switch (PreviousTier)
 {
 case EMoonfallRigVisualTier::Full:
  if (DistanceSquaredCm >= FarEnter) return EMoonfallRigVisualTier::Minimal;
  return DistanceSquaredCm >= NearExit ? EMoonfallRigVisualTier::Reduced : EMoonfallRigVisualTier::Full;
 case EMoonfallRigVisualTier::Reduced:
  if (DistanceSquaredCm <= NearEnter) return EMoonfallRigVisualTier::Full;
  return DistanceSquaredCm >= FarEnter ? EMoonfallRigVisualTier::Minimal : EMoonfallRigVisualTier::Reduced;
 case EMoonfallRigVisualTier::Minimal:
  if (DistanceSquaredCm <= NearEnter) return EMoonfallRigVisualTier::Full;
  return DistanceSquaredCm <= FarExit ? EMoonfallRigVisualTier::Reduced : EMoonfallRigVisualTier::Minimal;
 default:
  return EMoonfallRigVisualTier::Full;
 }
}

void UMoonfallActorRigComponent::UpdateVisualTierFromObserver(const FVector& ObserverLocation, bool bImportantCharacter)
{
 // No asset discovery on frequent actor updates; authored rig changes
 // still use RefreshRig. Dedicated servers have no presentation budget.
 if (!GetCurrentRig()) return;
 const AActor* Owner = GetOwner();
 if (Owner->GetNetMode() == NM_DedicatedServer) return;
 const double DistanceSquared = bImportantCharacter ? 0.0
     : FVector::DistSquared(ObserverLocation, Owner->GetActorLocation());
 const auto Next = ChooseVisualTierSquared(DistanceSquared, VisualTier, bImportantCharacter);
 if (Next != VisualTier) SetRigVisualTier(Next);
}

bool UMoonfallActorRigComponent::SetRigVisualTier(EMoonfallRigVisualTier NewTier)
{
 if (!IsInGameThread() || !IsValid(GetOwner())) return false;
 switch (NewTier)
 {
 case EMoonfallRigVisualTier::Full:
 case EMoonfallRigVisualTier::Reduced:
 case EMoonfallRigVisualTier::Minimal:
  VisualTier = NewTier;
  return true;
 default:
  return false;
 }
}

UAnimMontage* UMoonfallActorRigComponent::FindCompatiblePresentationCue(FName CueId, const USkeletalMeshComponent* Mesh) const
{
 if (CueId.IsNone() || !Mesh || Mesh != GetCurrentRig()) return nullptr;
 const TObjectPtr<UAnimMontage>* Entry = PresentationCues.Find(CueId);
 UAnimMontage* Montage = Entry ? Entry->Get() : nullptr;
 if (!IsValid(Montage) || Montage->HasRootMotion()
     || !IsValid(Montage->GetSkeleton()) || Montage->GetSkeleton() != Mesh->GetSkeletalMeshAsset()->GetSkeleton())
  return nullptr;
 // Cosmetic assets are explicitly exclusive to the presentation system.
 for (const auto& Pair : MontageCues)
  if (Pair.Value.Get() == Montage) return nullptr;
 return Montage;
}

bool UMoonfallActorRigComponent::HasPresentationCue(FName CueId) const
{
 return FindCompatiblePresentationCue(CueId, GetCurrentRig()) != nullptr;
}

bool UMoonfallActorRigComponent::IsPresentationCuePlaying(FName CueId) const
{
 if(!IsInGameThread()||CueId.IsNone())return false;
 const AActor* Owner=GetOwner();
 if(!IsValid(Owner)||Owner->IsActorBeingDestroyed()||Owner->GetNetMode()==NM_DedicatedServer)return false;
 USkeletalMeshComponent* Mesh=GetCurrentRig();
 UAnimMontage* Montage=FindCompatiblePresentationCue(CueId,Mesh);
 if(!Montage)return false;
 const UAnimInstance* Anim=Mesh->GetAnimInstance();
 return IsValid(Anim)&&Anim->Montage_IsPlaying(Montage);
}

bool UMoonfallActorRigComponent::StopPresentationCue(FName CueId, float BlendOutSeconds)
{
 if (!IsInGameThread() || !FMath::IsFinite(BlendOutSeconds) || BlendOutSeconds < 0.f)
  return false;
 USkeletalMeshComponent* Mesh = GetCurrentRig();
 UAnimMontage* Montage = FindCompatiblePresentationCue(CueId, Mesh);
 if (!Montage) return false;
 UAnimInstance* Anim = Mesh->GetAnimInstance();
 if (!IsValid(Anim) || !Anim->Montage_IsPlaying(Montage)) return false;
 Anim->Montage_Stop(BlendOutSeconds, Montage);
 return true;
}

bool UMoonfallActorRigComponent::PlayPresentationCue(FName CueId, float PlayRate)
{
 // Bound visual playback; malformed rates must not freeze or reverse a rig.
 if (!IsInGameThread() || CueId.IsNone() || !FMath::IsFinite(PlayRate) || PlayRate < 0.25f || PlayRate > 2.f)
  return false;
 AActor* Owner = GetOwner();
 if (!IsValid(Owner) || Owner->GetNetMode() == NM_DedicatedServer) return false;
 USkeletalMeshComponent* Mesh = ResolveCurrentRig();
 if (!IsValid(Mesh) || !Mesh->IsRegistered() || !IsValid(Mesh->GetSkeletalMeshAsset()))
  return false;
 UAnimMontage* Montage = FindCompatiblePresentationCue(CueId, Mesh);
 UAnimInstance* Anim = Mesh->GetAnimInstance();
 if (!Montage || !IsValid(Anim)) return false;
 // Repeated requests should not restart a gesture or idle variation.
 if (Anim->Montage_IsPlaying(Montage)) return true;
 // Distant actors can skip new optional cues, but never stop active ones.
 if (VisualTier == EMoonfallRigVisualTier::Minimal) return false;
 // Preserve currently active montages, including those in the same slot
 // group. Cosmetic requests must yield to gameplay animation.
 if (Anim->IsAnyMontagePlaying() || Anim->GetCurrentActiveMontage() != nullptr) return false;
 const float Duration = Anim->Montage_Play(Montage, PlayRate,
     EMontagePlayReturnType::MontageLength, 0.f, false);
 return FMath::IsFinite(Duration) && Duration > 0.f;
}

bool UMoonfallActorRigComponent::SetRigExpression(FName ExpressionId, float Weight)
{
 // Explicit authoring only. Do not guess morph names or synthesize geometry.
 if (!IsInGameThread() || ExpressionId.IsNone() || !FMath::IsFinite(Weight) || Weight < 0.f || Weight > 1.f)
  return false;
 const FName* MorphName = ExpressionMorphs.Find(ExpressionId);
 if (!MorphName || MorphName->IsNone()) return false;
 // Two expression aliases must not silently overwrite or clear one target.
 for (const auto& Pair : ExpressionMorphs)
  if (Pair.Key != ExpressionId && Pair.Value == *MorphName) return false;
 AActor* Owner = GetOwner();
 if (!IsValid(Owner) || Owner->GetNetMode() == NM_DedicatedServer) return false;
 USkeletalMeshComponent* Mesh = ResolveCurrentRig();
 if (!IsValid(Mesh) || !Mesh->IsRegistered() || !IsValid(Mesh->GetSkeletalMeshAsset())
     || !Mesh->GetSkeletalMeshAsset()->FindMorphTarget(*MorphName))
  return false;
 // This changes a runtime instance only. An authored animation curve
 // may also drive the target; the animation blueprint owns that policy.
 Mesh->SetMorphTarget(*MorphName, Weight, true);
 return true;
}

bool UMoonfallActorRigComponent::ClearRigExpression(FName ExpressionId)
{
 return SetRigExpression(ExpressionId, 0.f);
}

bool UMoonfallActorRigComponent::StopRigCue(FName CueId, float BlendOutSeconds)
{
 // Never stop a cue on a stale or newly discovered rig.
 if (!HasRigCue(CueId) || !FMath::IsFinite(BlendOutSeconds) || BlendOutSeconds < 0.f)
  return false;
 UAnimInstance* Anim = RigMesh->GetAnimInstance();
 UAnimMontage* Montage = MontageCues.FindChecked(CueId).Get();
 if (!IsValid(Anim) || !Anim->Montage_IsPlaying(Montage)) return false;
 Anim->Montage_Stop(BlendOutSeconds, Montage);
 return true;
}

bool UMoonfallActorRigComponent::SetRigMaterialScalar(FName ControlId, float Value)
{
 if (!IsInGameThread() || ControlId.IsNone() || !FMath::IsFinite(Value) || Value < 0.f || Value > 1.f)
  return false;
 const FMoonfallRigMaterialBinding* Binding = MaterialScalars.Find(ControlId);
 if (!Binding || Binding->MaterialSlot < 0 || Binding->Parameter.IsNone()) return false;
 for (const auto& Pair : MaterialScalars)
  if (Pair.Key != ControlId && Pair.Value.MaterialSlot == Binding->MaterialSlot
      && Pair.Value.Parameter == Binding->Parameter) return false;
 AActor* Owner = GetOwner();
 if (!IsValid(Owner) || Owner->GetNetMode() == NM_DedicatedServer) return false;
 USkeletalMeshComponent* Mesh = ResolveCurrentRig();
 if (!IsValid(Mesh) || !Mesh->IsRegistered() || !IsValid(Mesh->GetSkeletalMeshAsset())
     || Binding->MaterialSlot >= Mesh->GetNumMaterials())
  return false;
 const int32 Slot = Binding->MaterialSlot;
 const FName Parameter = Binding->Parameter;
 UMaterialInterface* Material = Mesh->GetMaterial(Slot);
 float ExistingValue = 0.f;
 if (!IsValid(Material) || !Material->GetScalarParameterValue(FMaterialParameterInfo(Parameter), ExistingValue))
  return false;
 // Reject dynamic instances owned by another system. Only mutate instances
 // created by this adapter for this mesh and still installed in this slot.
 UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Material);
 if (Instance)
 {
  const TWeakObjectPtr<UMaterialInstanceDynamic>* Previous = PrivateMaterialInstances.Find(Slot);
  if (!Previous || Previous->Get() != Instance || Instance->GetOuter() != Mesh)
   return false;
  if (FMath::IsNearlyEqual(ExistingValue, Value)) return true;
 }
 else
 {
  // A request matching the original material needs no allocation.
  if (FMath::IsNearlyEqual(ExistingValue, Value)) return true;
  Instance = Mesh->CreateDynamicMaterialInstance(Slot, Material);
  if (!IsValid(Instance)) return false;
  PrivateMaterialInstances.Add(Slot, Instance);
  OriginalMaterials.Add(Slot, Material);
 }
 Instance->SetScalarParameterValue(Parameter, Value);
 return true;
}

bool UMoonfallActorRigComponent::RestoreRigMaterialSlot(int32 MaterialSlot)
{
 // Do not resolve to another mesh or touch a slot replaced by other systems.
 return RestoreOwnedMaterialSlot(GetCurrentRig(), MaterialSlot);
}

bool UMoonfallActorRigComponent::PrepareRigForAssetChange()
{
 USkeletalMeshComponent* Mesh = GetCurrentRig();
 if (!Mesh) return false;
 TArray<int32> Slots;
 PrivateMaterialInstances.GetKeys(Slots);
 bool bAllRestored = true;
 for (int32 Slot : Slots)
 {
  const auto* Recorded = PrivateMaterialInstances.Find(Slot);
  UMaterialInstanceDynamic* Instance = Recorded ? Recorded->Get() : nullptr;
  // A replaced or removed slot is no longer ours to restore. Discard
  // stale bookkeeping rather than blocking every future asset change.
  if (!IsValid(Instance) || Slot < 0 || Slot >= Mesh->GetNumMaterials()
      || Mesh->GetMaterial(Slot) != Instance)
  {
   PrivateMaterialInstances.Remove(Slot);
   OriginalMaterials.Remove(Slot);
   continue;
  }
  if (!RestoreOwnedMaterialSlot(Mesh, Slot))
   bAllRestored = false;
 }
 return bAllRestored;
}

bool UMoonfallActorRigComponent::RestoreOwnedMaterialSlot(USkeletalMeshComponent* Mesh, int32 MaterialSlot)
{
 if (!IsInGameThread() || !IsValid(Mesh) || !IsValid(GetOwner())
     || GetOwner()->IsTemplate() || GetOwner()->IsActorBeingDestroyed()
     || Mesh->GetOwner() != GetOwner() || !Mesh->IsRegistered()
     || !ObservedRigAsset.IsValid() || Mesh->GetSkeletalMeshAsset() != ObservedRigAsset.Get()
     || MaterialSlot < 0 || MaterialSlot >= Mesh->GetNumMaterials())
  return false;
 const auto* InstanceRef = PrivateMaterialInstances.Find(MaterialSlot);
 const auto* OriginalRef = OriginalMaterials.Find(MaterialSlot);
 UMaterialInstanceDynamic* Instance = InstanceRef ? InstanceRef->Get() : nullptr;
 UMaterialInterface* Original = OriginalRef ? OriginalRef->Get() : nullptr;
 if (!IsValid(Instance) || !IsValid(Original) || Instance->GetOuter() != Mesh
     || Mesh->GetMaterial(MaterialSlot) != Instance)
  return false;
 Mesh->SetMaterial(MaterialSlot, Original);
 PrivateMaterialInstances.Remove(MaterialSlot);
 OriginalMaterials.Remove(MaterialSlot);
 return true;
}

void UMoonfallActorRigComponent::ReleaseOwnedMaterials(USkeletalMeshComponent* Mesh)
{
 if (!IsInGameThread()) return;
 // Copy keys because successful restoration removes the corresponding records.
 TArray<int32> Slots;
 PrivateMaterialInstances.GetKeys(Slots);
 for (int32 Slot : Slots)
 {
  if (RestoreOwnedMaterialSlot(Mesh, Slot)) continue;
  // In-place asset swap: remove only our exact lingering override, letting
  // the new asset supply its own material. Never install an old material.
  if (!IsValid(Mesh) || !IsValid(GetOwner()) || GetOwner()->IsTemplate()
      || GetOwner()->IsActorBeingDestroyed() || Mesh->GetOwner() != GetOwner()
      || !Mesh->IsRegistered() || !IsValid(Mesh->GetSkeletalMeshAsset())
      || Mesh->GetSkeletalMeshAsset() == ObservedRigAsset.Get()
      || Slot < 0 || Slot >= Mesh->GetNumMaterials()) continue;
  const auto* Recorded = PrivateMaterialInstances.Find(Slot);
  UMaterialInstanceDynamic* Instance = Recorded ? Recorded->Get() : nullptr;
  if (IsValid(Instance) && Instance->GetOuter() == Mesh
      && Mesh->GetMaterial(Slot) == Instance)
   Mesh->SetMaterial(Slot, nullptr);
 }
 // Invalid or externally replaced slots are deliberately relinquished.
 PrivateMaterialInstances.Reset();
 OriginalMaterials.Reset();
}

bool UMoonfallActorRigComponent::AttachRigCosmetic(UPrimitiveComponent* Cosmetic, FName SocketName)
{
 if (!IsInGameThread()) return false;
 AActor* Owner = GetOwner();
 if (!IsValid(Owner) || !IsValid(Cosmetic) || Cosmetic->GetOwner() != Owner
     || Cosmetic == Owner->GetRootComponent() || SocketName.IsNone()
     || Cosmetic->GetCollisionEnabled() != ECollisionEnabled::NoCollision
     || Cosmetic->GetGenerateOverlapEvents() || Cosmetic->IsSimulatingPhysics()
     || Cosmetic->GetAttachChildren().Num() != 0)
  return false;
 USkeletalMeshComponent* Mesh = ResolveCurrentRig();
 if (!IsValid(Mesh) || Mesh == Cosmetic || !IsValid(Mesh->GetSkeletalMeshAsset())
     || !Mesh->DoesSocketExist(SocketName) || !Mesh->IsRegistered() || !Cosmetic->IsRegistered()
     || Mesh->IsAttachedTo(Cosmetic))
  return false;
 // No gameplay transforms, collision settings, mesh assets or materials are modified.
 return Cosmetic->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
}

bool UMoonfallActorRigComponent::SetRigClothSuspended(bool bSuspended)
{
 if (!IsInGameThread()) return false;
 AActor* Owner = GetOwner();
 if (!IsValid(Owner) || Owner->GetNetMode() == NM_DedicatedServer) return false;
 USkeletalMeshComponent* Mesh = ResolveCurrentRig();
 if (!IsValid(Mesh) || !IsValid(Mesh->GetSkeletalMeshAsset()) || !Mesh->IsRegistered())
  return false;
 if (bSuspended)
  Mesh->SuspendClothingSimulation();
 else
  Mesh->ResumeClothingSimulation();
 return true; // Request accepted; not evidence of authored cloth on this mesh.
}
