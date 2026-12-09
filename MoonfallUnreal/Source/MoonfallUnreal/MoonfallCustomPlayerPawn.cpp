#include "MoonfallCustomPlayerPawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MoonfallPhysiquePolicy.h"
#include "MoonfallCharacterCreationWidget.h"
#include "MoonfallCharacterPreviewActor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AMoonfallCustomPlayerPawn::AMoonfallCustomPlayerPawn()
{
 Tags.AddUnique(FName(TEXT("Moonfall.CustomPlayer")));
 if (USkeletalMeshComponent* Body=GetMesh())
  Body->ComponentTags.AddUnique(FName(TEXT("Moonfall.CustomPlayerBody")));
}

void AMoonfallCustomPlayerPawn::PossessedBy(AController* NewController)
{
 Super::PossessedBy(NewController);
 bCreatorStartupAttempted=false;CreatorStartupAttempts=0;NextCreatorStartupAttempt=0.0;
 // Repossession must never carry a previous controller's gait history.
 PreviousPilotGroundInstance.Reset();
 PreviousPilotGroundBody.Reset();
 PreviousPilotGroundAsset.Reset();
 PreviousPilotGroundBlend=0.f;
 if(!HasAuthority()||!HasCustomPlayerPhysique()||IsActorBeingDestroyed())return;
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body))return;
 // Never replace an authored body, even if it happens to share a skeleton.
 // The designer must choose the mesh in this subclass, not in the stock hero.
 if(IsValid(Body->GetSkeletalMeshAsset())){
  if(HasPlayerPhysiqueVisuals()){
   RefreshPlayerPhysique();
   AlignPilotBodyToCapsule();
   TryStartPilotLocomotion();
  }
  else UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player is using an authored body without compatible physique morphs; the body was preserved."));
  return;
 }
 // Fail visibly for an explicitly selected but incomplete custom pawn.
 if(!IsValid(ConfiguredCustomBody))
  UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player has no authored skeletal body; configure the custom pawn Blueprint."));
 else if(Body->GetAnimClass()||Body->GetAnimInstance())
  UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player body assignment blocked by an existing animation instance; author a compatible mesh and animation rig together."));
 if(!IsValid(ConfiguredCustomBody)||Body->GetAnimClass()||Body->GetAnimInstance())return;
 if(!AssignCustomPlayerPhysiqueBody(ConfiguredCustomBody))
  UE_LOG(LogTemp,Warning,TEXT("Moonfall custom player body was not assigned; verify the authored rig and four physique morphs."));
 else {
  AlignPilotBodyToCapsule();
  TryStartPilotLocomotion();
 }
}

void AMoonfallCustomPlayerPawn::AlignPilotBodyToCapsule()
{
 if(!bAlignPilotBodyToCapsule||!bUsePilotTestSave||!HasAuthority()||!IsLocallyControlled()
     ||GetNetMode()!=NM_Standalone||IsActorBeingDestroyed()||!HasPlayerPhysiqueVisuals())return;
 USkeletalMeshComponent* Body=GetMesh();
 const UCapsuleComponent* Capsule=GetCapsuleComponent();
 if(!IsValid(Body)||!IsValid(Capsule)||Body->GetAttachParent()!=Capsule
     ||!Body->GetAttachSocketName().IsNone()||!IsValid(ConfiguredCustomBody)
     ||Body->GetSkeletalMeshAsset()!=ConfiguredCustomBody.Get()
     ||Body->GetAnimClass()||Body->GetAnimInstance())return;
 // Work in the capsule's local coordinates. Preserve authored XY, rotation
 // and scale; the actual collision dimensions and actor location never change.
 const FTransform Relative=Body->GetRelativeTransform();
 if(Relative.ContainsNaN())return;
 const FVector Scale=Relative.GetScale3D();
 if(Scale.GetMin()<=0.0||Scale.GetMax()>10.0)return;
 const FTransform WithoutOffset(Relative.GetRotation(),FVector::ZeroVector,Scale);
 const FBox Box=ConfiguredCustomBody->GetBounds().GetBox().TransformBy(WithoutOffset);
 const double HalfHeight=Capsule->GetUnscaledCapsuleHalfHeight();
 const double Height=Box.Max.Z-Box.Min.Z;
 if(!Box.IsValid||Box.Min.ContainsNaN()||Box.Max.ContainsNaN()
     ||!FMath::IsFinite(HalfHeight)||HalfHeight<=0.0
     ||!FMath::IsFinite(Height)||Height<50.0||Height>350.0)return;
 const double TargetZ=-HalfHeight-Box.Min.Z;
 FVector Offset=Relative.GetTranslation();
 if(!FMath::IsFinite(TargetZ)||FMath::Abs(TargetZ-Offset.Z)>350.0)return;
 Offset.Z=TargetZ;
 Body->SetRelativeLocation(Offset);
}

void AMoonfallCustomPlayerPawn::TryStartPilotLocomotion()
{
 if(!bAutoStartPilotLocomotion||!IsLocallyControlled()||!HasAuthority()
     ||!FMath::IsFinite(Health)||Health<=0.f
     ||GetNetMode()!=NM_Standalone
     ||IsActorBeingDestroyed()||!HasPlayerPhysiqueVisuals()
     ||!IsValid(ConfiguredPilotGroundBlendSpace))return;
 USkeletalMeshComponent* Body=GetMesh();
 const USkeletalMesh* Mesh=Body->GetSkeletalMeshAsset();
 if(!IsValid(Mesh)||!IsValid(Mesh->GetSkeleton())
     ||Mesh!=ConfiguredCustomBody.Get()
     ||ConfiguredPilotGroundBlendSpace->GetSkeleton()!=Mesh->GetSkeleton())return;
 // This explicit pilot option must never take over an authored graph, even
 // when its instance has not yet initialized. Existing single-node playback
 // is also preserved. The regular tick never starts or replaces a mode.
 if(Body->GetAnimClass()||Body->GetAnimInstance())return;
 Body->PlayAnimation(ConfiguredPilotGroundBlendSpace.Get(),true);
 if(IsActorBeingDestroyed()||!IsValid(Body)||GetMesh()!=Body||Body->GetAnimClass()
     ||!IsValid(ConfiguredCustomBody)||Body->GetSkeletalMeshAsset()!=ConfiguredCustomBody.Get())return;
 UAnimSingleNodeInstance* Instance=Body->GetSingleNodeInstance();
 if(IsValid(Instance)&&Instance->GetCurrentAsset()==ConfiguredPilotGroundBlendSpace.Get())
  RefreshPlayerPhysique();
}

void AMoonfallCustomPlayerPawn::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 if(!bCreatorStartupAttempted&&bOpenCreatorOnNewCampaign&&!bUsePilotTestSave&&!bRaceChosen&&
    IsLocallyControlled()&&HasAuthority()&&GetNetMode()==NM_Standalone&&
    IsCompanionPartyRestoreReady()&&UGameplayStatics::GetPlayerPawn(this,0)==this&&GetWorld()&&!GetWorld()->IsPaused()){
  const double Now=FPlatformTime::Seconds();
  if(Now>=NextCreatorStartupAttempt){
   ++CreatorStartupAttempts;
   bCreatorStartupAttempted=OpenNewCharacterCreator()||CreatorStartupAttempts>=5;
   NextCreatorStartupAttempt=Now+1.0;
   if(bCreatorStartupAttempted&&!IsValid(ActiveCreator))
    UE_LOG(LogTemp,Warning,TEXT("Moonfall character creator startup failed; verify the custom body, preview and save configuration. Manual retry is available."));
  }
 }
 const auto PreviousInstance=PreviousPilotGroundInstance;
 const auto PreviousBody=PreviousPilotGroundBody;
 const auto PreviousAsset=PreviousPilotGroundAsset;
 const float PreviousBlend=PreviousPilotGroundBlend;
 // Every rejected or non-ground sample discards continuity.
 PreviousPilotGroundInstance.Reset();
 PreviousPilotGroundBody.Reset();
 PreviousPilotGroundAsset.Reset();
 PreviousPilotGroundBlend=0.f;
 if(!IsValid(ConfiguredPilotGroundBlendSpace)||!IsLocallyControlled()
     ||!HasAuthority()||!FMath::IsFinite(Health)||Health<=0.f
     ||GetNetMode()!=NM_Standalone
     ||IsActorBeingDestroyed()||!HasPlayerPhysiqueVisuals())return;
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body)||!IsValid(ConfiguredCustomBody)||Body->GetAnimClass())return;
 const USkeletalMesh* Mesh=Body->GetSkeletalMeshAsset();
 if(!IsValid(Mesh)||Mesh!=ConfiguredCustomBody.Get()||!IsValid(Mesh->GetSkeleton())
     ||ConfiguredPilotGroundBlendSpace->GetSkeleton()!=Mesh->GetSkeleton())return;
 // Only drive the exact asset deliberately configured in single-node mode.
 // Never call PlayAnimation or change animation mode/class in this tick.
 UAnimSingleNodeInstance* Instance=Body->GetSingleNodeInstance();
 if(!IsValid(Instance)||!Instance->IsPlaying())return;
 // Allow only reviewed, explicitly configured assets sharing the body rig.
 // If external code starts another animation, relinquish playback ownership.
 const auto Compatible=[Mesh](const UAnimationAsset* Asset){
  return IsValid(Asset)&&Asset->GetSkeleton()==Mesh->GetSkeleton();
 };
 UAnimationAsset* Current=Instance->GetCurrentAsset();
 const bool bFall=Compatible(ConfiguredPilotFall.Get());
 const bool bSwim=Compatible(ConfiguredPilotSwim.Get());
 if(Current!=ConfiguredPilotGroundBlendSpace.Get()
     &&!(bFall&&Current==ConfiguredPilotFall.Get())
     &&!(bSwim&&Current==ConfiguredPilotSwim.Get()))return;
 const UCharacterMovementComponent* Movement=GetCharacterMovement();
 if(!IsValid(Movement))return;
 UAnimationAsset* Desired=ConfiguredPilotGroundBlendSpace.Get();
 if(Movement->IsSwimming()&&bSwim)Desired=ConfiguredPilotSwim.Get();
 else if(Movement->IsFalling()&&bFall)Desired=ConfiguredPilotFall.Get();
 // Preserve paused preview playback, and never reset time on every frame.
 if(Current!=Desired){
  if(!Instance->IsPlaying())return;
  Instance->SetAnimationAsset(Desired,true,1.f);
  // Animation reinitialization can invalidate or replace presentation objects.
  if(IsActorBeingDestroyed()||!IsValid(Body)||GetMesh()!=Body||Body->GetAnimClass()
      ||Body->GetSkeletalMeshAsset()!=ConfiguredCustomBody.Get())return;
  if(!IsValid(Instance)||Body->GetSingleNodeInstance()!=Instance
      ||Instance->GetCurrentAsset()!=Desired||!IsValid(Desired)
      ||!HasAuthority()||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f
      ||!IsValid(ConfiguredCustomBody)||!IsValid(ConfiguredCustomBody->GetSkeleton())
      ||Desired->GetSkeleton()!=ConfiguredCustomBody->GetSkeleton())return;
  Instance->SetPlaying(true);
  RefreshPlayerPhysique();
 }
 if(Desired!=ConfiguredPilotGroundBlendSpace.Get())return;
 // RefreshPlayerPhysique may change presentation objects. Revalidate before
 // reading or writing the animation instance again.
 if(IsActorBeingDestroyed()||!IsValid(Body)||GetMesh()!=Body||Body->GetAnimClass()
     ||!IsValid(ConfiguredCustomBody)||Body->GetSkeletalMeshAsset()!=ConfiguredCustomBody.Get()
     ||!IsValid(ConfiguredPilotGroundBlendSpace)||!IsValid(Instance)
     ||Body->GetSingleNodeInstance()!=Instance||!Instance->IsPlaying()
     ||Instance->GetCurrentAsset()!=Desired)return;
 if(!HasAuthority()||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f
     ||!HasPlayerPhysiqueVisuals()||!IsValid(ConfiguredCustomBody->GetSkeleton())
     ||ConfiguredPilotGroundBlendSpace->GetSkeleton()!=ConfiguredCustomBody->GetSkeleton())return;
 Movement=GetCharacterMovement();
 if(!IsValid(Movement))return;
 const FVector Velocity=GetVelocity();
 const double Speed=Velocity.Size2D();
 const bool bValidGround=IsValid(Movement)&&Movement->IsMovingOnGround()
     &&!Velocity.ContainsNaN()&&FMath::IsFinite(Speed);
 const float Target=bValidGround
     ?MoonfallPhysique::GroundBlend(static_cast<float>(FMath::Min(Speed,100000.0)),600.f,870.f):0.f;
 const bool bSmooth=bUsePilotTestSave&&bValidGround;
 const bool bContinuous=bSmooth&&Current==Desired&&PreviousInstance.Get()==Instance
     &&PreviousBody.Get()==ConfiguredCustomBody.Get()&&PreviousAsset.Get()==ConfiguredPilotGroundBlendSpace.Get();
 const float Blend=bContinuous?MoonfallPhysique::SmoothGroundBlend(PreviousBlend,Target,DeltaSeconds):Target;
 if(bSmooth){
  PreviousPilotGroundInstance=Instance;
  PreviousPilotGroundBody=ConfiguredCustomBody.Get();
  PreviousPilotGroundAsset=ConfiguredPilotGroundBlendSpace.Get();
  PreviousPilotGroundBlend=Blend;
 }
 Instance->SetBlendSpacePosition(FVector(Blend,0.f,0.f));
}

bool AMoonfallCustomPlayerPawn::OpenNewCharacterCreator(){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||bUsePilotTestSave||bRaceChosen||
    !IsCompanionPartyRestoreReady()||!GetWorld()||GetWorld()->IsPaused()||GetNetMode()!=NM_Standalone||
    IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||!HasCustomPlayerPhysique()||
    !IsValid(GetMesh()->GetSkeletalMeshAsset())||UGameplayStatics::GetPlayerPawn(this,0)!=this||IsValid(ActiveCreator))return false;
 APlayerController* PC=Cast<APlayerController>(GetController());
 if(!IsValid(PC)||!PC->IsLocalController())return false;
 UMoonfallCharacterCreationWidget* Widget=CreateWidget<UMoonfallCharacterCreationWidget>(PC,UMoonfallCharacterCreationWidget::StaticClass());
 if(!IsValid(Widget))return false;
 // Do not affect the world until the screen and isolated preview are ready.
 UClass* StageClass=CreatorPreviewClass?CreatorPreviewClass.Get():AMoonfallCharacterPreviewActor::StaticClass();
 FActorSpawnParameters Params;Params.Owner=this;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 Params.ObjectFlags|=RF_Transient;
 AMoonfallCharacterPreviewActor* Stage=GetWorld()->SpawnActor<AMoonfallCharacterPreviewActor>(StageClass,GetActorLocation()+FVector(0,0,10000),FRotator::ZeroRotator,Params);
 if(!IsValid(Stage)||!Stage->PrepareCustomCreatorStage(this)){
  if(IsValid(Stage))Stage->Destroy();
  return false;
 }
 Widget->BindHeroForConfirmation(this);
 if(!Widget->InitializeSelection(FName(TEXT("human")),100.f,10.f,600.f)){
  Stage->Destroy();return false;
 }
 Widget->BindPreviewActor(Stage);
 if(!Widget->ShowFullscreenCreator()){
  Widget->RemoveFromParent();Stage->Destroy();return false;
 }
 if(!PC->SetPause(true)){
  Widget->RemoveFromParent();Stage->Destroy();return false;
 }
 ActiveCreator=Widget;ActiveCreatorPreview=Stage;CreatorController=PC;
 bCreatorOwnsPause=true;bCreatorPreviousCursor=PC->bShowMouseCursor;
 Widget->OnGameplayAncestryConfirmed.AddDynamic(this,&AMoonfallCustomPlayerPawn::HandleCreatorSaved);
 FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
 PC->SetInputMode(Mode);PC->bShowMouseCursor=true;
 Widget->SetKeyboardFocus();
 return true;
}
void AMoonfallCustomPlayerPawn::HandleCreatorSaved(int32 SavedRaceId){
 if(bRaceChosen&&RaceId==SavedRaceId)CloseNewCharacterCreator();
}
void AMoonfallCustomPlayerPawn::CloseNewCharacterCreator(){
 if(IsValid(ActiveCreator)){
  ActiveCreator->OnGameplayAncestryConfirmed.RemoveDynamic(this,&AMoonfallCustomPlayerPawn::HandleCreatorSaved);
  ActiveCreator->RemoveFromParent();
 }
 ActiveCreator=nullptr;
 if(IsValid(ActiveCreatorPreview))ActiveCreatorPreview->Destroy();
 ActiveCreatorPreview=nullptr;
 if(APlayerController* PC=CreatorController.Get()){
  if(bCreatorOwnsPause&&GetWorld()&&GetWorld()->IsPaused())PC->SetPause(false);
  FInputModeGameOnly Mode;PC->SetInputMode(Mode);PC->bShowMouseCursor=bCreatorPreviousCursor;
 }
 bCreatorOwnsPause=false;CreatorController.Reset();
}
void AMoonfallCustomPlayerPawn::UnPossessed(){
 CloseNewCharacterCreator();Super::UnPossessed();
}
void AMoonfallCustomPlayerPawn::EndPlay(const EEndPlayReason::Type EndPlayReason){
 CloseNewCharacterCreator();Super::EndPlay(EndPlayReason);
}
