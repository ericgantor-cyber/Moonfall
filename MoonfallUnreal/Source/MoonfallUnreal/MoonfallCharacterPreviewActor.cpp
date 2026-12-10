#include "MoonfallCharacterPreviewActor.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallPhysiquePolicy.h"
#include "MoonfallCreatorPalette.h"
#include "MoonfallCreatorHair.h"
#include "MoonfallCreatorMarkings.h"

#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/EngineTypes.h"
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
 // Paused worlds may not update spring-arm sockets before a manual capture.
 if(bManualCreatorCamera&&IsValid(CameraArm)){
  const FRotator Rotation=CameraArm->GetComponentRotation();
  const float Distance=CameraArm->TargetArmLength;
  if(!Rotation.ContainsNaN()&&FMath::IsFinite(Distance)&&Distance>0.f)
   Capture->SetWorldLocationAndRotation(CameraArm->GetComponentLocation()-Rotation.Vector()*Distance,Rotation);
 }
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
 const auto& Base=Builds[Preset-1];
 const float B[]={MoonfallPhysique::BaselineVisual(Base[0],Hero->GetPlayerUpperBody()),MoonfallPhysique::BaselineVisual(Base[1],Hero->GetPlayerCore()),MoonfallPhysique::BaselineVisual(Base[2],Hero->GetPlayerLegs()),MoonfallPhysique::BaselineVisual(Base[3],Hero->GetPlayerConditioning())};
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
 const float Earned[]={Hero->GetPlayerUpperBody(),Hero->GetPlayerCore(),Hero->GetPlayerLegs(),Hero->GetPlayerConditioning()};
 for(int32 I=0;I<4;++I)CharacterMesh->SetMorphTarget(Names[I],MoonfallPhysique::BaselineVisual(Values[I],Earned[I]));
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

int32 AMoonfallCharacterPreviewActor::PreviewColorPalette(AMoonfallHeroPawn* Hero,int32 Skin,int32 Eyes,int32 Hair)
{
 const int32 Choices[]={Skin,Eyes,Hair};
 for(int32 Choice:Choices)if(Choice<0||Choice>6)return 0;
 if(!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||!IsValid(Hero->GetMesh())||
    !IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomColorPreview")))||
    !IsValid(CharacterMesh->GetSkeletalMeshAsset())||
    CharacterMesh->GetSkeletalMeshAsset()!=Hero->GetMesh()->GetSkeletalMeshAsset())return 0;
 using namespace MoonfallCreatorPalette;
 int32 Mask=0;bool Changed=false;
 for(int32 Slot=0;Slot<CharacterMesh->GetNumMaterials();++Slot){
  UMaterialInterface* Current=CharacterMesh->GetMaterial(Slot);
  if(!IsValid(Current))continue;
  UMaterialInstanceDynamic* Instance=PaletteInstances.FindRef(Slot).Get();
  UMaterialInterface* Source=PaletteSources.FindRef(Slot).Get();
  if(Current!=Instance||!IsValid(Source)){
   PaletteInstances.Remove(Slot);PaletteSources.Remove(Slot);Instance=nullptr;Source=Current;
   // Do not mutate or derive from externally supplied dynamic instances.
   if(Cast<UMaterialInstanceDynamic>(Source))continue;
  }
  FLinearColor Defaults[3];int32 SlotMask=0;
  for(int32 I=0;I<3;++I)if(Source->GetVectorParameterValue(FMaterialParameterInfo(Parameters[I]),Defaults[I]))SlotMask|=1<<I;
  if(!SlotMask)continue;
  if(!Instance){
   Instance=UMaterialInstanceDynamic::Create(Source,this);
   if(!IsValid(Instance))continue;
   CharacterMesh->SetMaterial(Slot,Instance);
   PaletteSources.Add(Slot,Source);PaletteInstances.Add(Slot,Instance);
  }
  Mask|=SlotMask;
  for(int32 I=0;I<3;++I)if(SlotMask&(1<<I)){
   Instance->SetVectorParameterValue(Parameters[I],Choices[I]?Colors[I][Choices[I]-1]:Defaults[I]);Changed=true;
  }
 }
 if(Changed)RefreshPreview();
 return Mask;
}

namespace {
 const FName AdultFitMorphs[]={FName(TEXT("MF_AdultBustSize")),FName(TEXT("MF_AdultBustShape")),FName(TEXT("MF_AdultGroinFit"))};
}
int32 AMoonfallCharacterPreviewActor::GetAdultAnatomyMask(AMoonfallHeroPawn* Hero) const
{
 if(!IsInGameThread()||!IsValid(Hero)||!Hero->IsLocallyControlled()||!Hero->bEnableAdultModularWardrobe||
    !Hero->HasCustomPlayerPhysique()||!IsValid(Hero->GetMesh())||
    !Hero->GetMesh()->ComponentHasTag(FName(TEXT("Moonfall.ModularAdultBody")))||
    !IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.AdultFittedAnatomyPreview"))))return 0;
 const USkeletalMesh* Asset=CharacterMesh->GetSkeletalMeshAsset();
 if(!IsValid(Asset)||Asset!=Hero->GetMesh()->GetSkeletalMeshAsset())return 0;
 // Explicit content-author tags confirm that this is a fitted, covered preview.
 // Never remove clothing or infer adult eligibility from shape or appearance.
 int32 Mask=0;
 for(int32 I=0;I<3;++I)if(Asset->FindMorphTarget(AdultFitMorphs[I]))Mask|=1<<I;
 return Mask;
}
bool AMoonfallCharacterPreviewActor::PreviewAdultAnatomy(AMoonfallHeroPawn* Hero,const TArray<float>& Values)
{
 if(Values.Num()!=3)return false;
 for(float Value:Values)if(!FMath::IsFinite(Value)||Value<0.f||Value>1.f)return false;
 const int32 Mask=GetAdultAnatomyMask(Hero);
 if(!Mask)return false;
 for(int32 I=0;I<3;++I)if(Mask&(1<<I))CharacterMesh->SetMorphTarget(AdultFitMorphs[I],Values[I]);
 RefreshPreview();return true;
}

namespace {
 const FName AnatomyAbsent[]={FName(TEXT("MF_AdultBustAbsent")),FName(TEXT("MF_AdultGroinAbsent"))};
 const FName AnatomyPresent[]={FName(TEXT("MF_AdultBustPresent")),FName(TEXT("MF_AdultGroinPresent"))};
}
int32 AMoonfallCharacterPreviewActor::GetAdultAnatomyChoiceMask(AMoonfallHeroPawn* Hero) const
{
 // Reuse the existing explicit adult, fitted and matching-preview guard.
 if(!GetAdultAnatomyMask(Hero))return 0;
 const USkeletalMesh* Asset=CharacterMesh->GetSkeletalMeshAsset();
 int32 Mask=0;
 for(int32 I=0;I<2;++I)
  if(Asset->FindMorphTarget(AnatomyAbsent[I])&&Asset->FindMorphTarget(AnatomyPresent[I]))Mask|=1<<I;
 return Mask;
}
bool AMoonfallCharacterPreviewActor::PreviewAdultAnatomyChoices(AMoonfallHeroPawn* Hero,int32 Chest,int32 Groin)
{
 if(Chest<0||Chest>2||Groin<0||Groin>2)return false;
 const int32 Mask=GetAdultAnatomyChoiceMask(Hero);
 if(!Mask)return false;
 const int32 Choices[]={Chest,Groin};
 for(int32 I=0;I<2;++I)if(Mask&(1<<I)){
  CharacterMesh->SetMorphTarget(AnatomyAbsent[I],Choices[I]==1?1.f:0.f);
  CharacterMesh->SetMorphTarget(AnatomyPresent[I],Choices[I]==2?1.f:0.f);
 }
 RefreshPreview();return true;
}

int32 AMoonfallCharacterPreviewActor::GetHairStyleMask(AMoonfallHeroPawn* Hero,int32 Group){
 if(Group<0||Group>1||!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||!IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomHairPreview")))||
    CharacterMesh->GetSkeletalMeshAsset()!=Hero->GetMesh()->GetSkeletalMeshAsset())return 0;
 TArray<MoonfallCreatorHair::FPart> Parts;int32 Masks[2];
 return MoonfallCreatorHair::Collect(this,CharacterMesh,Parts,Masks)?Masks[Group]&Hero->GetCustomHairMask(Group):0;
}
bool AMoonfallCharacterPreviewActor::PreviewHairStyles(AMoonfallHeroPawn* Hero,int32 Hair,int32 FacialHair){
 const TArray<int32> Choices={Hair,FacialHair};
 const int32 Common[2]={GetHairStyleMask(Hero,0),GetHairStyleMask(Hero,1)};
 if(!MoonfallCreatorHair::Supports(Common,Choices))return false;
 TArray<MoonfallCreatorHair::FPart> Parts;int32 Masks[2];
 if(!MoonfallCreatorHair::Collect(this,CharacterMesh,Parts,Masks))return false;
 MoonfallCreatorHair::Apply(Parts,Choices);RefreshPreview();return true;
}

int32 AMoonfallCharacterPreviewActor::PreviewMarkings(AMoonfallHeroPawn* Hero,const TArray<int32>& Choices){
 if(!MoonfallCreatorMarkings::Valid(Choices)||Choices.IsEmpty()||!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||
    !IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))||
    !CharacterMesh->ComponentHasTag(FName(TEXT("Moonfall.CustomMarkingsPreview")))||
    !IsValid(CharacterMesh->GetSkeletalMeshAsset())||
    CharacterMesh->GetSkeletalMeshAsset()!=Hero->GetMesh()->GetSkeletalMeshAsset())return 0;
 int32 Mask=0;
 for(int32 Slot=0;Slot<CharacterMesh->GetNumMaterials();++Slot){
  UMaterialInterface* Current=CharacterMesh->GetMaterial(Slot);
  if(!IsValid(Current))continue;
  UMaterialInterface* Source=PaletteSources.FindRef(Slot).Get();
  UMaterialInstanceDynamic* Instance=PaletteInstances.FindRef(Slot).Get();
  if(Current!=Instance||!IsValid(Source)){
   PaletteInstances.Remove(Slot);PaletteSources.Remove(Slot);Instance=nullptr;Source=Current;
   if(Cast<UMaterialInstanceDynamic>(Source))continue;
  }
  const int32 SlotMask=MoonfallCreatorMarkings::Mask(Source);
  if(!SlotMask)continue;
  if(!Instance){
   Instance=UMaterialInstanceDynamic::Create(Source,this);
   if(!IsValid(Instance))continue;
   CharacterMesh->SetMaterial(Slot,Instance);PaletteSources.Add(Slot,Source);PaletteInstances.Add(Slot,Instance);
  }
  Mask|=SlotMask;MoonfallCreatorMarkings::Apply(Instance,Source,Choices);
 }
 if(Mask)RefreshPreview();
 return Mask;
}

bool AMoonfallCharacterPreviewActor::PrepareCustomCreatorStage(AMoonfallHeroPawn* Hero){
 if(!IsInGameThread()||!IsValid(Hero)||!Hero->HasCustomPlayerPhysique()||!Hero->IsLocallyControlled()||
    !IsValid(CharacterMesh)||CharacterMesh==Hero->GetMesh()||!IsValid(Capture)||!IsValid(CameraArm))return false;
 USkeletalMesh* Body=Hero->GetMesh()->GetSkeletalMeshAsset();
 if(!IsValid(Body))return false;
 // An authored preview rig may provide modular attachments, but may never
 // replace the live custom mesh or import a different original hero.
 if(IsValid(CharacterMesh->GetSkeletalMeshAsset())&&CharacterMesh->GetSkeletalMeshAsset()!=Body)return false;
 CharacterMesh->ComponentTags.AddUnique(FName(TEXT("Moonfall.CustomPlayerPreview")));
 if(!CharacterMesh->GetSkeletalMeshAsset()&&!BindEmptyCustomPlayerBody(Hero))return false;
 if(CharacterMesh->GetSkeletalMeshAsset()!=Body)return false;
 const TCHAR* LiveTags[]={TEXT("Moonfall.CustomCommittedShape"),TEXT("Moonfall.CustomCommittedShape"),TEXT("Moonfall.CustomCommittedColors"),TEXT("Moonfall.CustomMarkings")};
 const TCHAR* PreviewTags[]={TEXT("Moonfall.CustomFacePreview"),TEXT("Moonfall.CustomProportionPreview"),TEXT("Moonfall.CustomColorPreview"),TEXT("Moonfall.CustomMarkingsPreview")};
 for(int32 I=0;I<4;++I)if(Hero->GetMesh()->ComponentHasTag(FName(LiveTags[I])))CharacterMesh->ComponentTags.AddUnique(FName(PreviewTags[I]));
 // This automatic path never adds the separate adult preview opt-in tag.
 Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
 Capture->ShowOnlyActorComponents(this);
 Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;
 // Detach only the capture of this explicitly initialized isolated stage.
 // Manual camera updates need no actor tick or paused spring-arm tick.
 Capture->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
 bManualCreatorCamera=true;
 if(!IsValid(PreviewRenderTarget)){
  UTextureRenderTarget2D* Target=NewObject<UTextureRenderTarget2D>(this,NAME_None,RF_Transient);
  if(!IsValid(Target))return false;
  Target->ClearColor=FLinearColor(.025f,.035f,.065f,1.f);
  Target->InitAutoFormat(768,1024);
  PreviewRenderTarget=Target;
 }
 // Native camera framing follows authored bounds without changing the mesh.
 const FBoxSphereBounds Bounds=Body->GetBounds().TransformBy(CharacterMesh->GetComponentTransform());
 if(!Bounds.Origin.ContainsNaN()&&FMath::IsFinite(Bounds.BoxExtent.Z)&&Bounds.BoxExtent.Z>0.f){
  CameraArm->SetWorldLocation(Bounds.Origin);
  CameraArm->TargetArmLength=FMath::Clamp(static_cast<float>(Bounds.BoxExtent.Z)*3.5f,180.f,900.f);
 }
 SetPreviewRenderTarget(PreviewRenderTarget);
 Hero->ApplyPlayerPhysiqueToPreview(CharacterMesh);
 RefreshPreview();return true;
}
