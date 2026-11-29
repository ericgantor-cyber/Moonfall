#include "MoonfallCharacterPreviewActor.h"
#include "MoonfallHeroPawn.h"

#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/SpringArmComponent.h"

AMoonfallCharacterPreviewActor::AMoonfallCharacterPreviewActor()
{
 PrimaryActorTick.bCanEverTick = false;
 StageRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PreviewStageRoot"));
 RootComponent = StageRoot;

 RotationPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RotationPivot"));
 RotationPivot->SetupAttachment(StageRoot);
 CharacterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("OriginalMoonfallCharacterMesh"));
 CharacterMesh->SetupAttachment(RotationPivot);
 CharacterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CharacterMesh->SetGenerateOverlapEvents(false);

 CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("PreviewCameraArm"));
 CameraArm->SetupAttachment(StageRoot);
 CameraArm->TargetArmLength = 300.f;
 CameraArm->bDoCollisionTest = false;
 CameraArm->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
 Capture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CharacterPreviewCapture"));
 Capture->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
 Capture->bCaptureEveryFrame = false;
 Capture->bCaptureOnMovement = false;
}

void AMoonfallCharacterPreviewActor::SetPreviewRenderTarget(
 UTextureRenderTarget2D* InRenderTarget)
{
 PreviewRenderTarget = InRenderTarget;
 Capture->TextureTarget = InRenderTarget;
 RefreshPreview();
}

void AMoonfallCharacterPreviewActor::RefreshPreview()
{
 if (!IsValid(Capture) || !IsValid(PreviewRenderTarget))
  return;
 if (Capture->TextureTarget != PreviewRenderTarget)
  Capture->TextureTarget = PreviewRenderTarget;
 Capture->CaptureScene();
}

bool AMoonfallCharacterPreviewActor::BindEmptyCustomPlayerBody(AMoonfallHeroPawn* Hero)
{
 if(!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||!Hero->HasPlayerPhysiqueVisuals()
     ||!IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()
     ||!CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))
     ||IsValid(CharacterMesh->GetSkeletalMeshAsset())||CharacterMesh->GetAnimInstance())return false;
 USkeletalMesh* Body=Hero->GetMesh()->GetSkeletalMeshAsset();
 if(!IsValid(Body))return false;
 CharacterMesh->SetSkeletalMesh(Body,true);
 if(CharacterMesh->GetSkeletalMeshAsset()!=Body)return false;
 return Hero->ApplyPlayerPhysiqueToPreview(CharacterMesh);
}

bool AMoonfallCharacterPreviewActor::RefreshCustomPlayerPhysique(AMoonfallHeroPawn* Hero)
{
 if(!IsValid(Hero))return false;
 if(!Hero->ApplyPlayerPhysiqueToPreview(CharacterMesh)&&!BindEmptyCustomPlayerBody(Hero))return false;
 RefreshPreview();
 return true;
}
