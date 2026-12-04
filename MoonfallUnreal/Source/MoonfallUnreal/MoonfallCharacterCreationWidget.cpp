#include "MoonfallCharacterCreationWidget.h"
#include "MoonfallCharacterPreviewActor.h"
#include "MoonfallHeroPawn.h"
#include "Kismet/GameplayStatics.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/SceneComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Styling/SlateBrush.h"
#include "InputCoreTypes.h"
#include "Input/Reply.h"

namespace
{
 UTextBlock* AddLabel(UWidgetTree* Tree, UVerticalBox* Panel,
                      const FString& Text, int32 FontSize = 18)
 {
  UTextBlock* Label = Tree->ConstructWidget<UTextBlock>();
  Label->SetText(FText::FromString(Text));
  FSlateFontInfo Font = Label->GetFont();
  Font.Size = FontSize;
  Label->SetFont(Font);
  Label->SetColorAndOpacity(FSlateColor(FLinearColor(0.91f, 0.78f, 0.50f, 1.f)));
  Panel->AddChildToVerticalBox(Label);
  return Label;
 }

 UButton* AddAction(UWidgetTree* Tree, UVerticalBox* Panel, const FString& Name)
 {
  UButton* Button = Tree->ConstructWidget<UButton>();
  UTextBlock* Text = Tree->ConstructWidget<UTextBlock>();
  Text->SetText(FText::FromString(Name));
  Button->SetBackgroundColor(FLinearColor(0.23f, 0.19f, 0.12f, 1.f));
  Button->SetContentPadding(FMargin(12.f, 9.f));
  FSlateFontInfo Font = Text->GetFont();
  Font.Size = 19;
  Text->SetFont(Font);
  Button->AddChild(Text);
  Panel->AddChildToVerticalBox(Button);
  return Button;
 }
}

void UMoonfallRaceChoiceButton::InitializeChoice(FName InRaceId)
{
 ChoiceRaceId = InRaceId;
 OnClicked.RemoveDynamic(this, &UMoonfallRaceChoiceButton::HandleChoiceClicked);
 OnClicked.AddDynamic(this, &UMoonfallRaceChoiceButton::HandleChoiceClicked);
}

void UMoonfallRaceChoiceButton::HandleChoiceClicked()
{
 OnRaceActivated.Broadcast(ChoiceRaceId);
}

void UMoonfallCharacterCreationWidget::NativeConstruct()
{
 Super::NativeConstruct();
 SetIsFocusable(true);
 if (WidgetTree && !WidgetTree->RootWidget)
  BuildLayout();
 if (!ConfirmationHero.IsValid())
  BindHeroForConfirmation(Cast<AMoonfallHeroPawn>(
    UGameplayStatics::GetPlayerPawn(this,0)));
 RefreshSelection();
}

void UMoonfallCharacterCreationWidget::BindHeroForConfirmation(AMoonfallHeroPawn* Hero)
{
 // Only a live, locally controlled player can commit a permanent ancestry.
 ConfirmationHero = IsValid(Hero) && Hero->IsPlayerControlled()
   ? Hero : nullptr;
 RefreshBoundCustomPhysique();
}

void UMoonfallCharacterCreationWidget::BuildLayout()
{
 if (!WidgetTree)
  return;

 UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
 Frame->SetBrushColor(FLinearColor(0.025f, 0.035f, 0.065f, 0.97f));
 Frame->SetPadding(FMargin(24.f));
 UHorizontalBox* Root = WidgetTree->ConstructWidget<UHorizontalBox>();
 Frame->AddChild(Root);
 WidgetTree->RootWidget = Frame;

 UVerticalBox* Left = WidgetTree->ConstructWidget<UVerticalBox>();
 UVerticalBox* Center = WidgetTree->ConstructWidget<UVerticalBox>();
 UVerticalBox* Right = WidgetTree->ConstructWidget<UVerticalBox>();
 UHorizontalBoxSlot* LeftSlot = Root->AddChildToHorizontalBox(Left);
 UHorizontalBoxSlot* CenterSlot = Root->AddChildToHorizontalBox(Center);
 UHorizontalBoxSlot* RightSlot = Root->AddChildToHorizontalBox(Right);
 LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 CenterSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 // Preview needs more space than either navigation rail, especially at 1080p.
 LeftSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
 CenterSlot->SetPadding(FMargin(8.f, 0.f));
 RightSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));

 AddLabel(WidgetTree, Left, TEXT("CHOOSE YOUR RACE"), 24);
 RaceList = WidgetTree->ConstructWidget<UScrollBox>();
 UVerticalBoxSlot* RaceSlot = Left->AddChildToVerticalBox(RaceList);
 RaceSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

 AddLabel(WidgetTree, Center, TEXT("MOONFALL"), 30);
 AddLabel(WidgetTree, Center, TEXT("CHOOSE YOUR HERO"), 22);
 UButton* ShowZ = AddAction(WidgetTree, Center, TEXT("View Z original art"));
 UButton* ShowNyra = AddAction(WidgetTree, Center, TEXT("View Nyra original art"));
 ShowZ->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleShowZPortrait);
 ShowNyra->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleShowNyraPortrait);
 UButton* BackToPreview = AddAction(WidgetTree, Center, TEXT("Return to character preview"));
 BackToPreview->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleClosePortrait);
 PreviewImage = WidgetTree->ConstructWidget<UImage>();
 // Reserve a usable interaction region before a portrait or render target loads.
 PreviewImage->SetDesiredSizeOverride(FVector2D(480.f, 600.f));
 UScaleBox* PreviewFit = WidgetTree->ConstructWidget<UScaleBox>();
 PreviewFit->SetStretch(EStretch::ScaleToFit);
 PreviewFit->SetStretchDirection(EStretchDirection::Both);
 PreviewFit->AddChild(PreviewImage);
 UVerticalBoxSlot* PortraitSlot = Center->AddChildToVerticalBox(PreviewFit);
 PortraitSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 PreviewCaption = AddLabel(WidgetTree, Center, TEXT("Original Moonfall preview supplied by game"), 16);
 AddLabel(WidgetTree, Center, TEXT("Drag to rotate | Mouse wheel to zoom | R to reset"), 15);
 UButton* PreviousRace = AddAction(WidgetTree, Center, TEXT("Previous Race"));
 UButton* NextRace = AddAction(WidgetTree, Center, TEXT("Next Race"));
 PreviousRace->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandlePreviousRace);
 NextRace->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleNextRace);
 UButton* Confirm = AddAction(WidgetTree, Center, TEXT("CONTINUE"));
 Confirm->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleConfirmRace);
 ConfirmationStatus = AddLabel(WidgetTree, Center,
   TEXT("Race not saved. Confirm a compatible gameplay lineage."),14);
 UButton* ResetView = AddAction(WidgetTree, Center, TEXT("RESET VIEW"));
 ResetView->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleResetPreview);

 AddLabel(WidgetTree, Right, TEXT("RACE DETAILS"), 24);
 AddLabel(WidgetTree, Right, TEXT("PgUp/PgDn: race | D-pad: race/family | Enter / A: continue"), 15);
 AddLabel(WidgetTree, Right, TEXT("Q/E or shoulder buttons: family | Mouse wheel: character zoom"), 15);
 RaceTitle = AddLabel(WidgetTree, Right, TEXT(""), 23);
 FamilyTitle = AddLabel(WidgetTree, Right, TEXT(""), 17);
 StatDetails = AddLabel(WidgetTree, Right, TEXT(""), 17);
 UButton* PreviousFamily = AddAction(WidgetTree, Right, TEXT("Previous Family"));
 UButton* NextFamily = AddAction(WidgetTree, Right, TEXT("Next Family"));
 PreviousFamily->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandlePreviousFamily);
 NextFamily->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleNextFamily);

 // Preserve a preview source bound before NativeConstruct rebuilt the layout.
 RefreshPreviewImage();
}

bool UMoonfallCharacterCreationWidget::InitializeSelection(
 FName PreferredRaceId, float InBaseVitality, float InBasePower, float InBaseSpeed)
{
 FMoonfallRaceSelectionState Next;
 if (!UMoonfallRaceLibrary::BuildPlayableRaceSelectionState(
      PreferredRaceId, NAME_None, InBaseVitality, InBasePower, InBaseSpeed, Next))
  return false;
 BaseVitality = InBaseVitality;
 BasePower = InBasePower;
 BaseSpeed = InBaseSpeed;
 CurrentRaceId = Next.RaceId;
 CurrentFamily = NAME_None;
 RefreshSelection();
 return true;
}

bool UMoonfallCharacterCreationWidget::ShowOriginalHeroPortrait(FName HeroName)
{
 const TCHAR* Path = nullptr;
 if(HeroName==FName(TEXT("Z"))) Path=TEXT("/Game/MoonfallProduction/OriginalHeroes/T_MF_Z_Original.T_MF_Z_Original");
 else if(HeroName==FName(TEXT("Nyra"))) Path=TEXT("/Game/MoonfallProduction/OriginalHeroes/T_MF_Nyra_Original.T_MF_Nyra_Original");
 if(!Path)return false;
 UTexture2D* Texture=LoadObject<UTexture2D>(nullptr,Path);
 if(!IsValid(Texture)){
  if(PreviewCaption)PreviewCaption->SetText(FText::FromString(TEXT("Original portrait not imported; existing preview retained.")));
  return false;
 }
 bDraggingPreview=false;
 OriginalPortraitTexture=Texture;
 OriginalPortraitName=HeroName;
 RefreshPreviewImage();
 return true;
}

void UMoonfallCharacterCreationWidget::HandleShowZPortrait(){ShowOriginalHeroPortrait(FName(TEXT("Z")));}
void UMoonfallCharacterCreationWidget::HandleShowNyraPortrait(){ShowOriginalHeroPortrait(FName(TEXT("Nyra")));}

void UMoonfallCharacterCreationWidget::HandleClosePortrait(){CloseOriginalHeroPortrait();}

void UMoonfallCharacterCreationWidget::CloseOriginalHeroPortrait()
{
 OriginalPortraitTexture=nullptr;
 OriginalPortraitName=NAME_None;
 bDraggingPreview=false;
 RefreshBoundCustomPhysique();
 RefreshPreviewImage();
}

void UMoonfallCharacterCreationWidget::SetPreviewTexture(UTexture2D* ExistingMoonfallTexture)
{
 PreviewTexture=ExistingMoonfallTexture;
 PreviewTarget=nullptr;
 RefreshPreviewImage();
}

void UMoonfallCharacterCreationWidget::SetPreviewRenderTarget(UTextureRenderTarget2D* ExistingTarget)
{
 PreviewTarget=ExistingTarget;
 PreviewTexture=nullptr;
 RefreshPreviewImage();
}

void UMoonfallCharacterCreationWidget::RefreshPreviewImage()
{
 if(!PreviewImage)return;
 UTexture2D* Texture=IsValid(OriginalPortraitTexture)?OriginalPortraitTexture.Get():PreviewTexture.Get();
 const bool bPortrait=IsValid(OriginalPortraitTexture);
 FSlateBrush Brush;
 FVector2D Size(480.f,600.f);
 FString Caption=TEXT("Character preview is configured by the game");
 if(IsValid(Texture)){
  Size=FVector2D(FMath::Max(1,Texture->GetSizeX()),FMath::Max(1,Texture->GetSizeY()));
  Brush.SetResourceObject(Texture);
  Caption=bPortrait?OriginalPortraitName.ToString()+TEXT(" | ORIGINAL MOONFALL ART"):TEXT("MOONFALL ORIGINAL CHARACTER ART");
 }else if(IsValid(PreviewTarget)){
  Size=FVector2D(FMath::Max(1,PreviewTarget->SizeX),FMath::Max(1,PreviewTarget->SizeY));
  Brush.SetResourceObject(PreviewTarget);
  Caption=TEXT("LIVE MOONFALL CHARACTER PREVIEW");
 }
 const double Fit=FMath::Min(480.0/Size.X,600.0/Size.Y);
 Brush.ImageSize=Size;
 PreviewImage->SetDesiredSizeOverride(Size*Fit);
 PreviewImage->SetBrush(Brush);
 PreviewImage->SetVisibility(Brush.GetResourceObject()?ESlateVisibility::Visible:ESlateVisibility::HitTestInvisible);
 if(PreviewCaption)PreviewCaption->SetText(FText::FromString(Caption));
}

void UMoonfallCharacterCreationWidget::BindPreviewActor(
 AMoonfallCharacterPreviewActor* PreviewActor)
{
 // Detach all controls first so an invalid actor cannot leave dangling
 // movement references or a stale image behind.
 bDraggingPreview = false;
 BoundPreviewActor.Reset();
 BindPreviewRig(nullptr, nullptr);
 SetPreviewRenderTarget(nullptr);
 if (!IsValid(PreviewActor))
  return;

 BindPreviewRig(PreviewActor->GetPreviewPivot(), PreviewActor->GetPreviewArm());
 BoundPreviewActor = PreviewActor;
 PreviewActor->SetPreviewRenderTarget(PreviewActor->GetPreviewRenderTarget());
 SetPreviewRenderTarget(PreviewActor->GetPreviewRenderTarget());
 // The rig can arrive after the race selection has already been initialized.
 // Re-request the selected race so the game can populate this new preview.
 if (!Selection.RaceId.IsNone())
  OnRacePreviewRequested(Selection.RaceId);
 RefreshBoundCustomPhysique();
}

void UMoonfallCharacterCreationWidget::RefreshBoundCustomPhysique()
{
 if(!BoundPreviewActor.IsValid())return;
 if(!BoundPreviewActor->RefreshCustomPlayerPhysique(ConfirmationHero.Get()))
  BoundPreviewActor->RefreshPreview();
}

void UMoonfallCharacterCreationWidget::BindPreviewRig(
 USceneComponent* PreviewPivot, USpringArmComponent* PreviewArm)
{
 // A custom rig overrides any previous actor binding; it cannot refresh
 // the old actor's camera or keep its render target alive by accident.
 BoundPreviewActor.Reset();
 PreviewRotationPivot = PreviewPivot;
 PreviewZoomArm = PreviewArm;
 if (PreviewRotationPivot.IsValid())
  InitialPreviewRotation = PreviewRotationPivot->GetRelativeRotation();
 if (PreviewZoomArm.IsValid())
  InitialPreviewArmLength = PreviewZoomArm->TargetArmLength;
}

void UMoonfallCharacterCreationWidget::RotatePreview(float DeltaYaw)
{
 if (OriginalPortraitTexture || !FMath::IsFinite(DeltaYaw) || FMath::IsNearlyZero(DeltaYaw))
  return;
 DeltaYaw = FMath::Clamp(DeltaYaw, -20.f, 20.f);
 if (PreviewRotationPivot.IsValid())
 {
  PreviewRotationPivot->AddLocalRotation(FRotator(0.f, DeltaYaw, 0.f));
  if (BoundPreviewActor.IsValid())
   RefreshBoundCustomPhysique();
  return;
 }
 OnPreviewRotateRequested(DeltaYaw);
}

void UMoonfallCharacterCreationWidget::ZoomPreview(float ZoomSteps)
{
 if (OriginalPortraitTexture || !FMath::IsFinite(ZoomSteps) || FMath::IsNearlyZero(ZoomSteps))
  return;
 ZoomSteps = FMath::Clamp(ZoomSteps, -1.f, 1.f);
 if (PreviewZoomArm.IsValid())
 {
  const float Distance = PreviewZoomArm->TargetArmLength;
  if (!FMath::IsFinite(Distance))
   return;
  PreviewZoomArm->TargetArmLength =
    FMath::Clamp(Distance - ZoomSteps * 40.f, 125.f, 650.f);
  if (BoundPreviewActor.IsValid())
   RefreshBoundCustomPhysique();
  return;
 }
 OnPreviewZoomRequested(ZoomSteps);
}

void UMoonfallCharacterCreationWidget::ResetPreviewView()
{
 bDraggingPreview = false;
 if (PreviewRotationPivot.IsValid())
  PreviewRotationPivot->SetRelativeRotation(InitialPreviewRotation);
 if (PreviewZoomArm.IsValid())
  PreviewZoomArm->TargetArmLength = InitialPreviewArmLength;
 if (BoundPreviewActor.IsValid())
  RefreshBoundCustomPhysique();
}

void UMoonfallCharacterCreationWidget::RefreshRaceList()
{
 if (!RaceList || !WidgetTree)
  return;
 const bool bSameFamily = bRaceListInitialized && LastRenderedFamily == CurrentFamily;
 const TArray<FMoonfallRaceProfile> Profiles = CurrentFamily.IsNone()
   ? UMoonfallRaceLibrary::GetPlayableRaceProfiles()
   : UMoonfallRaceLibrary::GetPlayableRaceProfilesByFamily(CurrentFamily);
 if (!bSameFamily || RaceChoiceLabels.Num() != Profiles.Num())
 {
  // Only recreate controls when the catalog/family changes. The selected
  // button retains keyboard/controller focus during normal navigation.
  const float PreviousScrollOffset = bSameFamily ? RaceList->GetScrollOffset() : 0.f;
  RaceChoiceLabels.Reset();
  RaceList->ClearChildren();
  for (const FMoonfallRaceProfile& Profile : Profiles)
  {
   UMoonfallRaceChoiceButton* Choice =
     WidgetTree->ConstructWidget<UMoonfallRaceChoiceButton>();
   Choice->InitializeChoice(Profile.RaceId);
   Choice->OnRaceActivated.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleRaceChoice);
   UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
   FSlateFontInfo ChoiceFont = Label->GetFont();
   ChoiceFont.Size = 20;
   Label->SetFont(ChoiceFont);
   Choice->SetContentPadding(FMargin(12.f, 12.f));
   Choice->AddChild(Label);
   RaceList->AddChild(Choice);
   RaceChoiceLabels.Add(Profile.RaceId, Label);
  }
  RaceList->SetScrollOffset(PreviousScrollOffset);
 }
 // Update the marker and accessible text without destroying clickable widgets.
 for (const FMoonfallRaceProfile& Profile : Profiles)
 {
  if (const TObjectPtr<UTextBlock>* Label = RaceChoiceLabels.Find(Profile.RaceId))
  {
   const bool bSelected = Profile.RaceId == Selection.RaceId;
   const FString Prefix = bSelected ? TEXT("[SELECTED] ") : TEXT("  ");
   (*Label)->SetText(FText::FromString(Prefix + Profile.DisplayName.ToString()));
   (*Label)->SetColorAndOpacity(FSlateColor(bSelected
      ? FLinearColor(1.f, 0.91f, 0.62f, 1.f)
      : FLinearColor(0.87f, 0.86f, 0.81f, 1.f)));
  }
 }
 LastRenderedFamily = CurrentFamily;
 bRaceListInitialized = true;
}

void UMoonfallCharacterCreationWidget::RefreshSelection()
{
 FMoonfallRaceSelectionState Next;
 if (!UMoonfallRaceLibrary::BuildPlayableRaceSelectionState(
      CurrentRaceId, CurrentFamily, BaseVitality, BasePower, BaseSpeed, Next))
  return;
 const bool bRaceChanged = Selection.RaceId != Next.RaceId;
 if (bRaceChanged && ConfirmationStatus)
  ConfirmationStatus->SetText(FText::FromString(TEXT("Race not yet saved.")));
 Selection = Next;
 CurrentRaceId = Next.RaceId;
 RefreshRaceList();
 if (bRaceChanged) {
  OnRacePreviewRequested(Next.RaceId);
  RefreshBoundCustomPhysique();
 }
 if (RaceTitle)
  RaceTitle->SetText(Next.Profile.DisplayName);
 if (FamilyTitle)
  FamilyTitle->SetText(FText::FromString(
   FString::Printf(TEXT("%s | Race %d of %d"), *Next.Profile.Family.ToString(),
                    Next.RacePosition, Next.RaceTotal)));
 if (StatDetails) {
  // Relative profile modifiers show the tradeoffs before confirmation.
  // These are selection previews only; gameplay ancestry and active racial
  // powers remain authoritative on the saved C character sheet.
  const float VitalityPercent=(Next.Profile.VitalityMultiplier-1.f)*100.f;
  const float PowerPercent=(Next.Profile.PowerMultiplier-1.f)*100.f;
  const float SpeedPercent=(Next.Profile.SpeedMultiplier-1.f)*100.f;
  int32 SavedAncestryId=-1;
  const bool bGameplayLineage=UMoonfallRaceLibrary::ResolveHeroAncestryId(
    Next.RaceId,SavedAncestryId);
  const FString LineageText=bGameplayLineage
    ? AMoonfallHeroPawn::PreviewGameplayAncestry(SavedAncestryId)
    : TEXT("NPC / CREATURE PROFILE ONLY. Not a playable saved ancestry.");
  StatDetails->SetText(FText::FromString(FString::Printf(
   TEXT("RACE TRAITS (PREVIEW)\nVitality: %.1f  (%+.0f%%)\nPower: %.1f  (%+.0f%%)\nSpeed: %.2f  (%+.0f%%)\n\n%s\n\nCONFIRM will save the displayed lineage.\nPress C again to display your saved passives."),
   Next.Stats.Vitality,VitalityPercent,
   Next.Stats.Power,PowerPercent,
   Next.Stats.Speed,SpeedPercent,*LineageText)));
 }
}

void UMoonfallCharacterCreationWidget::SelectRace(FName RaceId)
{
 FMoonfallRaceSelectionState Next;
 if (!UMoonfallRaceLibrary::BuildPlayableRaceSelectionState(
      RaceId, CurrentFamily, BaseVitality, BasePower, BaseSpeed, Next)
     || Next.RaceId != RaceId)
  return;
 CurrentRaceId = Next.RaceId;
 RefreshSelection();
}

void UMoonfallCharacterCreationWidget::AdvanceRace(bool bForward)
{
 FMoonfallRaceSelectionState Next;
 if (!UMoonfallRaceLibrary::StepPlayableRaceSelectionState(
      CurrentRaceId, CurrentFamily, bForward,
      BaseVitality, BasePower, BaseSpeed, Next))
  return;
 CurrentRaceId = Next.RaceId;
 RefreshSelection();
}

void UMoonfallCharacterCreationWidget::AdvanceFamily(bool bForward)
{
 FMoonfallRaceSelectionState Next;
 if (!UMoonfallRaceLibrary::StepPlayableRaceFamilySelectionState(
      CurrentRaceId, CurrentFamily, bForward,
      BaseVitality, BasePower, BaseSpeed, Next))
  return;
 CurrentFamily = Next.Family;
 CurrentRaceId = Next.RaceId;
 RefreshSelection();
}

bool UMoonfallCharacterCreationWidget::IsOverPreview(
 const FVector2D& ScreenPosition) const
{
 return PreviewImage && PreviewImage->GetCachedGeometry().IsUnderLocation(ScreenPosition);
}

FReply UMoonfallCharacterCreationWidget::NativeOnMouseButtonDown(
 const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
 if (!OriginalPortraitTexture && !PreviewTexture && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton
     && IsOverPreview(InMouseEvent.GetScreenSpacePosition()))
 {
  bDraggingPreview = true;
  return FReply::Handled().CaptureMouse(TakeWidget());
 }
 return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UMoonfallCharacterCreationWidget::NativeOnMouseButtonUp(
 const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
 if (bDraggingPreview && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
 {
  bDraggingPreview = false;
  return FReply::Handled().ReleaseMouseCapture();
 }
 return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UMoonfallCharacterCreationWidget::NativeOnMouseMove(
 const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
 if (bDraggingPreview)
 {
  if (!InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
  {
   bDraggingPreview = false;
   return FReply::Handled().ReleaseMouseCapture();
  }
  const float DeltaX = InMouseEvent.GetCursorDelta().X;
  if (FMath::IsFinite(DeltaX) && !FMath::IsNearlyZero(DeltaX))
   RotatePreview(DeltaX * 0.35f);
  return FReply::Handled();
 }
 return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UMoonfallCharacterCreationWidget::NativeOnMouseWheel(
 const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
 if (!OriginalPortraitTexture && !PreviewTexture && IsOverPreview(InMouseEvent.GetScreenSpacePosition()))
 {
  const float WheelDelta = InMouseEvent.GetWheelDelta();
  if (FMath::IsFinite(WheelDelta) && !FMath::IsNearlyZero(WheelDelta))
   ZoomPreview(WheelDelta);
  return FReply::Handled();
 }
 // Outside the preview, the race list retains normal wheel scrolling.
 return Super::NativeOnMouseWheel(InGeometry, InMouseEvent);
}

void UMoonfallCharacterCreationWidget::NativeOnMouseCaptureLost(
 const FCaptureLostEvent& CaptureLostEvent)
{
 bDraggingPreview = false;
 Super::NativeOnMouseCaptureLost(CaptureLostEvent);
}

void UMoonfallCharacterCreationWidget::HandleResetPreview() { ResetPreviewView(); }
void UMoonfallCharacterCreationWidget::HandlePreviousRace() { AdvanceRace(false); }
void UMoonfallCharacterCreationWidget::HandleNextRace() { AdvanceRace(true); }
void UMoonfallCharacterCreationWidget::HandlePreviousFamily() { AdvanceFamily(false); }
void UMoonfallCharacterCreationWidget::HandleNextFamily() { AdvanceFamily(true); }
void UMoonfallCharacterCreationWidget::HandleRaceChoice(FName RaceId) { SelectRace(RaceId); }
void UMoonfallCharacterCreationWidget::HandleConfirmRace()
{
 // No race may be confirmed by only broadcasting a UI event. A failed or
 // blocked checkpoint save must never pretend the selection was committed.
 int32 SavedAncestryId=-1;
 if (Selection.RaceId.IsNone() || !Selection.Profile.bPlayableCandidate
     || !UMoonfallRaceLibrary::ResolveHeroAncestryId(
           Selection.RaceId,SavedAncestryId)) {
  if (ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(
    TEXT("Race is not eligible for a saved playable ancestry.")));
  return;
 }
 if (!ConfirmationHero.IsValid())
  BindHeroForConfirmation(Cast<AMoonfallHeroPawn>(
    UGameplayStatics::GetPlayerPawn(this,0)));
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if (!IsValid(Hero) || !Hero->IsPlayerControlled()) {
  if (ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(
    TEXT("Cannot save race: no controlled hero. Creation remains unchanged.")));
  return;
 }
 if (Hero->bRaceChosen) {
  if (ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(
    TEXT("Ancestry already chosen and saved. Existing choice is permanent.")));
  return;
 }
 if (!Hero->ChooseRace(SavedAncestryId)) {
  if (ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(
    TEXT("Race not saved. Check the checkpoint/save and try again.")));
  return;
 }
 if (ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(
   TEXT("GAMEPLAY ANCESTRY SAVED. Your permanent racial passives are active.")));
 OnGameplayAncestryConfirmed.Broadcast(SavedAncestryId);
 OnRaceConfirmed.Broadcast(Selection.RaceId);
}

FReply UMoonfallCharacterCreationWidget::NativeOnKeyDown(
 const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
 const FKey Key = InKeyEvent.GetKey();
 if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
 { HandleConfirmRace(); return FReply::Handled(); }
 // Keyboard arrows are reserved for movement, including while menus exist.
 // PageUp/PageDown cycle races; Q/E cycle families; gamepad D-pad is unchanged.
 if (Key == EKeys::PageUp || Key == EKeys::Gamepad_DPad_Left)
 { AdvanceRace(false); return FReply::Handled(); }
 if (Key == EKeys::PageDown || Key == EKeys::Gamepad_DPad_Right)
 { AdvanceRace(true); return FReply::Handled(); }
 if (Key == EKeys::Gamepad_DPad_Up)
 { AdvanceFamily(false); return FReply::Handled(); }
 if (Key == EKeys::Gamepad_DPad_Down)
 { AdvanceFamily(true); return FReply::Handled(); }
 if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder)
 { AdvanceFamily(false); return FReply::Handled(); }
 if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder)
 { AdvanceFamily(true); return FReply::Handled(); }
 if (Key == EKeys::Gamepad_RightTrigger)
 { ZoomPreview(1.f); return FReply::Handled(); }
 if (Key == EKeys::Gamepad_LeftTrigger)
 { ZoomPreview(-1.f); return FReply::Handled(); }
 if (Key == EKeys::R || Key == EKeys::Home || Key == EKeys::Gamepad_FaceButton_Top)
 { ResetPreviewView(); return FReply::Handled(); }
 return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
