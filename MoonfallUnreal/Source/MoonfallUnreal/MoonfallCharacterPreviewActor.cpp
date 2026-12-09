#include "MoonfallCharacterPreviewActor.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallPhysiquePolicy.h"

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

bool AMoonfallCharacterPreviewActor::PreviewPhysiquePreset(AMoonfallHeroPawn* Hero,int32 Preset)
{
 if(Preset<0||Preset>3||!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||
    !IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh())return false;
 if(!Hero->ApplyPlayerPhysiqueToPreview(CharacterMesh)&&!BindEmptyCustomPlayerBody(Hero))return false;
 if(Preset==0){RefreshPreview();return true;}
 const USkeletalMesh* Asset=CharacterMesh->GetSkeletalMeshAsset();
 if(!IsValid(Asset))return false;
 const FName Whole(TEXT("MF_PlayerMuscle")),Upper(TEXT("MF_PlayerUpperBody")),
     Core(TEXT("MF_PlayerCore")),Legs(TEXT("MF_PlayerLegs")),Conditioning(TEXT("MF_PlayerConditioning"));
 const bool Regional=Asset->FindMorphTarget(Upper)&&Asset->FindMorphTarget(Core)&&Asset->FindMorphTarget(Legs);
 const bool HasWhole=Asset->FindMorphTarget(Whole)!=nullptr;
 if(!Regional&&!HasWhole){RefreshPreview();return false;}
 const float Builds[3][4]={{0.15f,0.15f,0.15f,0.35f},{0.45f,0.40f,0.50f,0.65f},{0.80f,0.65f,0.75f,0.55f}};
 const auto& B=Builds[Preset-1];
 const auto Set=[&](FName Name,float Weight){if(Asset->FindMorphTarget(Name))CharacterMesh->SetMorphTarget(Name,Weight);};
 const bool UseWhole=MoonfallPhysique::UseWholeBody(Regional,HasWhole);
 Set(Whole,UseWhole?MoonfallPhysique::WholeBody(B[0],B[1],B[2]):0.f);
 Set(Upper,UseWhole?0.f:B[0]);Set(Core,UseWhole?0.f:B[1]);Set(Legs,UseWhole?0.f:B[2]);Set(Conditioning,B[3]);
 RefreshPreview();return true;
}

bool AMoonfallCharacterPreviewActor::PreviewBodySculpt(AMoonfallHeroPawn* Hero,float Upper,float Core,float Legs,float Conditioning)
{
 const float Values[]={Upper,Core,Legs,Conditioning};
 for(float Value:Values)if(!FMath::IsFinite(Value)||Value<0.f||Value>1.f)return false;
 if(!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||!IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh())return false;
 if(!Hero->ApplyPlayerPhysiqueToPreview(CharacterMesh)&&!BindEmptyCustomPlayerBody(Hero))return false;
 const USkeletalMesh* Asset=CharacterMesh->GetSkeletalMeshAsset();
 if(!IsValid(Asset))return false;
 const FName Names[]={FName(TEXT("MF_PlayerUpperBody")),FName(TEXT("MF_PlayerCore")),FName(TEXT("MF_PlayerLegs")),FName(TEXT("MF_PlayerConditioning"))};
 for(FName Name:Names)if(!Asset->FindMorphTarget(Name)){RefreshPreview();return false;}
 const FName Whole(TEXT("MF_PlayerMuscle"));
 if(Asset->FindMorphTarget(Whole))CharacterMesh->SetMorphTarget(Whole,0.f);
 for(int32 I=0;I<4;++I)CharacterMesh->SetMorphTarget(Names[I],Values[I]);
 RefreshPreview();return true;
}

namespace {
 const FName FaceSculptMorphs[]={FName(TEXT("MF_FaceJawWidth")),FName(TEXT("MF_FaceCheekbones")),
  FName(TEXT("MF_FaceNoseWidth")),FName(TEXT("MF_FaceEyeSize")),FName(TEXT("MF_FaceBrow")),FName(TEXT("MF_FaceLipFullness"))};
}
int32 AMoonfallCharacterPreviewActor::GetFaceSculptMask(AMoonfallHeroPawn* Hero) const
{
 if(!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||!IsValid(Hero->GetMesh())||
    !IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomFacePreview"))))return 0;
 const USkeletalMesh* Asset=CharacterMesh->GetSkeletalMeshAsset();
 if(!IsValid(Asset)||Asset!=Hero->GetMesh()->GetSkeletalMeshAsset())return 0;
 int32 Mask=0;
 for(int32 I=0;I<6;++I)if(Asset->FindMorphTarget(FaceSculptMorphs[I]))Mask|=1<<I;
 return Mask;
}
bool AMoonfallCharacterPreviewActor::PreviewFaceSculpt(AMoonfallHeroPawn* Hero,const TArray<float>& Values)
{
 if(Values.Num()!=6)return false;
 for(float Value:Values)if(!FMath::IsFinite(Value)||Value<0.f||Value>1.f)return false;
 const int32 Mask=GetFaceSculptMask(Hero);
 if(!Mask)return false;
 for(int32 I=0;I<6;++I)if(Mask&(1<<I))CharacterMesh->SetMorphTarget(FaceSculptMorphs[I],Values[I]);
 RefreshPreview();return true;
}

namespace {
 const FName ProportionPositive[]={FName(TEXT("MF_HeightTall")),FName(TEXT("MF_ShouldersWide")),FName(TEXT("MF_TorsoLong")),FName(TEXT("MF_LegsLong")),FName(TEXT("MF_ArmsLong"))};
 const FName ProportionNegative[]={FName(TEXT("MF_HeightShort")),FName(TEXT("MF_ShouldersNarrow")),FName(TEXT("MF_TorsoShort")),FName(TEXT("MF_LegsShort")),FName(TEXT("MF_ArmsShort"))};
}
int32 AMoonfallCharacterPreviewActor::GetProportionMask(AMoonfallHeroPawn* Hero) const
{
 if(!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||!IsValid(Hero->GetMesh())||
    !IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomProportionPreview"))))return 0;
 const USkeletalMesh* Asset=CharacterMesh->GetSkeletalMeshAsset();
 if(!IsValid(Asset)||Asset!=Hero->GetMesh()->GetSkeletalMeshAsset())return 0;
 int32 Mask=0;
 for(int32 I=0;I<5;++I)
  if(Asset->FindMorphTarget(ProportionPositive[I])&&Asset->FindMorphTarget(ProportionNegative[I]))Mask|=1<<I;
 return Mask;
}
bool AMoonfallCharacterPreviewActor::PreviewBodyProportions(AMoonfallHeroPawn* Hero,const TArray<float>& Values)
{
 if(Values.Num()!=5)return false;
 for(float Value:Values)if(!FMath::IsFinite(Value)||Value<-1.f||Value>1.f)return false;
 const int32 Mask=GetProportionMask(Hero);
 if(!Mask)return false;
 for(int32 I=0;I<5;++I)if(Mask&(1<<I)){
  CharacterMesh->SetMorphTarget(ProportionPositive[I],FMath::Max(0.f,Values[I]));
  CharacterMesh->SetMorphTarget(ProportionNegative[I],FMath::Max(0.f,-Values[I]));
 }
 RefreshPreview();return true;
}
