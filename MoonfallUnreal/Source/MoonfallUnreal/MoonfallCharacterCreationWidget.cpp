#include "MoonfallCharacterCreationWidget.h"
#include "MoonfallCreatorRestore.h"
#include "MoonfallCreatorPages.h"
#include "MoonfallCharacterPreviewActor.h"
#include "MoonfallHeroPawn.h"
#include "Kismet/GameplayStatics.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelWidget.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScaleBox.h"
#include "GameFramework/PlayerController.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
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
  Label->SetAutoWrapText(true);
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
  Text->SetAutoWrapText(true);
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

bool UMoonfallCharacterCreationWidget::ShowFullscreenCreator(){
 APlayerController* Controller=GetOwningPlayer();
 if(!IsValid(Controller)||!Controller->IsLocalController()||GetParent())return false;
 if(!IsInViewport())AddToViewport(100);
 if(!IsInViewport())return false;
 SetAnchorsInViewport(FAnchors(0.f,0.f,1.f,1.f));
 SetAlignmentInViewport(FVector2D::ZeroVector);
 SetPositionInViewport(FVector2D::ZeroVector,false);
 SetDesiredSizeInViewport(FVector2D::ZeroVector);
 return true;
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
 bReviewPending=false;ReviewedRace=NAME_None;ReviewedHero.Reset();
 ConfirmationHero = IsValid(Hero) && Hero->IsPlayerControlled()
   ? Hero : nullptr;
 BodyPreviewPreset=0;
 bCustomSculpt=false;
 for(int32& Value:FaceValues)Value=0;
 FaceChannel=0;
 for(int32& Value:ProportionValues)Value=0;
 ProportionChannel=0;
 for(int32& Choice:ColorChoices)Choice=0;
 ColorChannel=0;ColorMask=0;
 for(int32& Value:AnatomyValues)Value=0;
 for(int32& Choice:AnatomyChoices)Choice=0;
 AnatomyChannel=0;
 bHairPreviewEdited=false;
 const TArray<int32> SavedHair=ConfirmationHero.IsValid()?ConfirmationHero->GetCustomHairChoices():TArray<int32>{};
 HairChoices[0]=SavedHair.Num()==2?SavedHair[0]:0;HairChoices[1]=SavedHair.Num()==2?SavedHair[1]:0;
 MarkingChoices=ConfirmationHero.IsValid()?ConfirmationHero->GetCustomMarkings():TArray<int32>{};
 if(MarkingChoices.Num()!=4)MarkingChoices.Init(0,4);
 MarkingChannel=0;MarkingMask=0;
 // Reopening a finalized character starts from actual committed choices.
 if(ConfirmationHero.IsValid()&&(ConfirmationHero->bRaceChosen||ConfirmationHero->GetCustomAppearanceDraft().IsEmpty()))
  RestoreCommittedAppearance();
 else RestoreAppearanceDraft();
 RefreshBoundCustomPhysique();
 RefreshFaceStatus(true);
 RefreshProportionStatus(true);
 RefreshColorStatus(true);
 RefreshAnatomyStatus(true);
 RefreshHairStyles(true);
 RefreshMarkings(true);
 RefreshIdentity();RefreshCreatorPage();RefreshReviewState();
}

void UMoonfallCharacterCreationWidget::BuildLayout()
{
 if (!WidgetTree)
  return;

 UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
 Frame->SetBrushColor(FLinearColor(0.025f, 0.035f, 0.065f, 1.f));
 Frame->SetPadding(FMargin(16.f));
 UVerticalBox* Screen=WidgetTree->ConstructWidget<UVerticalBox>();
 Frame->AddChild(Screen);
 WidgetTree->RootWidget = Frame;
 AddLabel(WidgetTree,Screen,TEXT("MOONFALL  |  CHARACTER CREATION"),26);
 UHorizontalBox* Root=WidgetTree->ConstructWidget<UHorizontalBox>();
 Screen->AddChildToVerticalBox(Root)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 UVerticalBox* Footer=WidgetTree->ConstructWidget<UVerticalBox>();
 Screen->AddChildToVerticalBox(Footer);
 UHorizontalBox* FooterActions=WidgetTree->ConstructWidget<UHorizontalBox>();
 Footer->AddChildToVerticalBox(FooterActions);
 const auto RowButton=[&](UHorizontalBox* Row,const FString& Name){
  UVerticalBox* Cell=WidgetTree->ConstructWidget<UVerticalBox>();
  UHorizontalBoxSlot* Slot=Row->AddChildToHorizontalBox(Cell);
  Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(3.f,0.f));
  return AddAction(WidgetTree,Cell,Name);
 };

 UVerticalBox* Left = WidgetTree->ConstructWidget<UVerticalBox>();
 UVerticalBox* Center = WidgetTree->ConstructWidget<UVerticalBox>();
 UVerticalBox* Right = WidgetTree->ConstructWidget<UVerticalBox>();
 UHorizontalBoxSlot* LeftSlot = Root->AddChildToHorizontalBox(Left);
 UHorizontalBoxSlot* CenterSlot = Root->AddChildToHorizontalBox(Center);
 UScrollBox* RightScroll=WidgetTree->ConstructWidget<UScrollBox>();
 UVerticalBox* RightContainer=WidgetTree->ConstructWidget<UVerticalBox>();
 RightScroll->AddChild(RightContainer);
 RightContainer->AddChildToVerticalBox(Right);
 EditPanel=Right;
 CreatorPageScroll=RightScroll;
 CreatorPageNavigation=WidgetTree->ConstructWidget<UVerticalBox>();
 Right->AddChildToVerticalBox(CreatorPageNavigation);
 CreatorPageTitle=AddLabel(WidgetTree,CreatorPageNavigation,TEXT("CATEGORY"),22);
 AddAction(WidgetTree,CreatorPageNavigation,TEXT("Previous category"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandlePreviousCreatorPage);
 AddAction(WidgetTree,CreatorPageNavigation,TEXT("Next category"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextCreatorPage);
 AddLabel(WidgetTree,CreatorPageNavigation,TEXT("1–9: direct categories | Select a category on the left"),14);
 CreatorPages.Reset();
 for(int32 I=0;I<MoonfallCreatorPages::Count;++I){
  UVerticalBox* Page=WidgetTree->ConstructWidget<UVerticalBox>();
  Right->AddChildToVerticalBox(Page);CreatorPages.Add(Page);
 }
 ReviewPanel=WidgetTree->ConstructWidget<UVerticalBox>();
 RightContainer->AddChildToVerticalBox(ReviewPanel);
 AddLabel(WidgetTree,ReviewPanel,TEXT("CHARACTER REVIEW"),24);
 ReviewSummary=AddLabel(WidgetTree,ReviewPanel,TEXT(""),16);
 ReviewSummary->SetAutoWrapText(true);
 AddAction(WidgetTree,ReviewPanel,TEXT("Return to customization"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleCancelReview);
 ReviewPanel->SetVisibility(ESlateVisibility::Collapsed);
 UHorizontalBoxSlot* RightSlot = Root->AddChildToHorizontalBox(RightScroll);
 FSlateChildSize LeftWidth(ESlateSizeRule::Fill);LeftWidth.Value=0.22f;
 FSlateChildSize PreviewWidth(ESlateSizeRule::Fill);PreviewWidth.Value=0.50f;
 FSlateChildSize RightWidth(ESlateSizeRule::Fill);RightWidth.Value=0.28f;
 LeftSlot->SetSize(LeftWidth);CenterSlot->SetSize(PreviewWidth);RightSlot->SetSize(RightWidth);
 // Preview needs more space than either navigation rail, especially at 1080p.
 LeftSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
 CenterSlot->SetPadding(FMargin(8.f, 0.f));
 RightSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));

 UVerticalBox* CategoryMenu=WidgetTree->ConstructWidget<UVerticalBox>();
 CreatorCategoryScroll=WidgetTree->ConstructWidget<UScrollBox>();
 CreatorCategoryScroll->AddChild(CategoryMenu);
 Left->AddChildToVerticalBox(CreatorCategoryScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 AddLabel(WidgetTree,CategoryMenu,TEXT("CUSTOMIZATION"),20);
 CreatorCategoryButtons.Reset();
 for(int32 I=0;I<MoonfallCreatorPages::Count;++I){
  UMoonfallRaceChoiceButton* Button=WidgetTree->ConstructWidget<UMoonfallRaceChoiceButton>();
  Button->InitializeChoice(MoonfallCreatorPages::PageId(I));
  Button->OnRaceActivated.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleCreatorCategory);
  Button->SetContentPadding(FMargin(10.f,6.f));
  UTextBlock* Label=WidgetTree->ConstructWidget<UTextBlock>();
  Label->SetText(FText::FromString(FString::Printf(TEXT("%d  %s"),I+1,MoonfallCreatorPages::Names[I])));
  Label->SetAutoWrapText(true);
  FSlateFontInfo Font=Label->GetFont();Font.Size=17;Label->SetFont(Font);
  Button->AddChild(Label);CategoryMenu->AddChildToVerticalBox(Button);
  CreatorCategoryButtons.Add(Button);
 }
 // The navigation parent is hidden for original heroes as a unit.
 CreatorCategoryMenu=CategoryMenu;
 RaceListHeading=AddLabel(WidgetTree, Left, TEXT("CHOOSE YOUR RACE"), 24);
 RaceList = WidgetTree->ConstructWidget<UScrollBox>();
 UVerticalBoxSlot* RaceSlot = Left->AddChildToVerticalBox(RaceList);
 RaceSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

 AddLabel(WidgetTree, Center, TEXT("CHOOSE YOUR HERO"), 22);
 PreviewImage = WidgetTree->ConstructWidget<UImage>();
 // Reserve a usable interaction region before a portrait or render target loads.
 PreviewImage->SetDesiredSizeOverride(FVector2D(480.f, 600.f));
 UScaleBox* PreviewScale=WidgetTree->ConstructWidget<UScaleBox>();
 PreviewScale->SetStretch(EStretch::ScaleToFit);
 PreviewScale->AddChild(PreviewImage);
 UVerticalBoxSlot* PortraitSlot=Center->AddChildToVerticalBox(PreviewScale);
 PortraitSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 PreviewCaption = AddLabel(WidgetTree, Center, TEXT("Original Moonfall preview supplied by game"), 16);
 AddLabel(WidgetTree, Center, TEXT("Drag to rotate | Mouse wheel to zoom | R to reset"), 15);
 UHorizontalBox* RaceActions=WidgetTree->ConstructWidget<UHorizontalBox>();
 Center->AddChildToVerticalBox(RaceActions);
 UButton* PreviousRace=RowButton(RaceActions,TEXT("Previous Race"));
 UButton* NextRace=RowButton(RaceActions,TEXT("Next Race"));
 PreviousRace->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandlePreviousRace);
 NextRace->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleNextRace);
 ConfirmButton=RowButton(FooterActions,TEXT("REVIEW ANCESTRY"));
 ConfirmLabel = Cast<UTextBlock>(ConfirmButton->GetChildAt(0));
 ConfirmButton->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleConfirmRace);
 CancelReviewButton=RowButton(FooterActions,TEXT("CANCEL REVIEW"));
 CancelReviewButton->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleCancelReview);
 ConfirmationStatus = AddLabel(WidgetTree, Footer,
   TEXT("Race not saved. Confirm a compatible gameplay lineage."),14);
 UHorizontalBox* CameraActions=WidgetTree->ConstructWidget<UHorizontalBox>();
 Center->AddChildToVerticalBox(CameraActions);
 UButton* ResetView=RowButton(CameraActions,TEXT("RESET VIEW"));
 ResetView->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleResetPreview);
 RowButton(CameraActions,TEXT("Rotate Left"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleRotateLeft);
 RowButton(CameraActions,TEXT("Rotate Right"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleRotateRight);
 RowButton(CameraActions,TEXT("Zoom In"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleZoomIn);
 RowButton(CameraActions,TEXT("Zoom Out"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleZoomOut);
 RefreshReviewState();

 IdentityPanel=WidgetTree->ConstructWidget<UVerticalBox>();
 CreatorPages[1]->AddChildToVerticalBox(IdentityPanel);
 AddLabel(WidgetTree,IdentityPanel,TEXT("CHARACTER IDENTITY"),20);
 AddLabel(WidgetTree,IdentityPanel,TEXT("First name"),16);
 GivenNameInput=WidgetTree->ConstructWidget<UEditableTextBox>();
 GivenNameInput->SetHintText(FText::FromString(TEXT("Required, up to 32 characters")));
 IdentityPanel->AddChildToVerticalBox(GivenNameInput);
 AddLabel(WidgetTree,IdentityPanel,TEXT("Surname (optional)"),16);
 SurnameInput=WidgetTree->ConstructWidget<UEditableTextBox>();
 SurnameInput->SetHintText(FText::FromString(TEXT("Up to 32 characters")));
 IdentityPanel->AddChildToVerticalBox(SurnameInput);
 BackgroundLabel=AddLabel(WidgetTree,IdentityPanel,TEXT("Background: Wanderer"),16);
 AddAction(WidgetTree,IdentityPanel,TEXT("Next Background"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextBackground);
 AddAction(WidgetTree,IdentityPanel,TEXT("Save Identity"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleSaveIdentity);
 IdentityStatus=AddLabel(WidgetTree,IdentityPanel,TEXT("Names and background are cosmetic."),15);
 AddAction(WidgetTree,IdentityPanel,TEXT("Save Appearance Draft"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleSaveAppearanceDraft);
 AddAction(WidgetTree,CreatorPages[4],TEXT("Apply Face & Proportions to Player"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleCommitPlayerShape);
 GarmentFitStatus=AddLabel(WidgetTree,CreatorPages[4],TEXT("Adaptive fit: compatible authored garments required"),15);
 AddAction(WidgetTree,CreatorPages[5],TEXT("Apply Colors to Player"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleCommitPlayerColors);
 AddAction(WidgetTree,CreatorPages[2],TEXT("Apply Starting Physique to Player"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleCommitPhysiqueBaseline);
 AddAction(WidgetTree,IdentityPanel,TEXT("Restore Saved Appearance Draft"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleRestoreAppearanceDraft);
 AddAction(WidgetTree,IdentityPanel,TEXT("Restore Current Player Appearance"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleRestoreCommittedAppearance);
 AppearanceDraftStatus=AddLabel(WidgetTree,Footer,TEXT("Saved drafts restore creator settings only."),15);
 RefreshIdentity();
 AddLabel(WidgetTree,CreatorPages[2], TEXT("CUSTOM BODY PREVIEW"), 20);
 BodyPreviewStatus=AddLabel(WidgetTree,CreatorPages[2],TEXT("Current physique (preview only)"),15);
 AddAction(WidgetTree,CreatorPages[2],TEXT("Next Body Preset"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextBodyPreview);
 AddAction(WidgetTree,CreatorPages[2],TEXT("Restore Current Body"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleResetBodyPreview);
 SculptStatus=AddLabel(WidgetTree,CreatorPages[2],TEXT("SCULPT: Upper body"),17);
 AddAction(WidgetTree,CreatorPages[2],TEXT("Next Body Region"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleSculptChannel);
 AddAction(WidgetTree,CreatorPages[2],TEXT("Decrease by 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleSculptLess);
 AddAction(WidgetTree,CreatorPages[2],TEXT("Increase by 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleSculptMore);
 AddLabel(WidgetTree,CreatorPages[3],TEXT("CUSTOM FACE PREVIEW"),20);
 FaceStatus=AddLabel(WidgetTree,CreatorPages[3],TEXT("Compatible face morphs required"),16);
 AddAction(WidgetTree,CreatorPages[3],TEXT("Next Facial Feature"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextFaceFeature);
 AddAction(WidgetTree,CreatorPages[3],TEXT("Face: Decrease 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleFaceLess);
 AddAction(WidgetTree,CreatorPages[3],TEXT("Face: Increase 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleFaceMore);
 AddAction(WidgetTree,CreatorPages[3],TEXT("Reset Face Preview"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleResetFace);
 AddLabel(WidgetTree,CreatorPages[4],TEXT("BODY PROPORTIONS"),20);
 ProportionStatus=AddLabel(WidgetTree,CreatorPages[4],TEXT("Compatible proportion morphs required"),16);
 AddAction(WidgetTree,CreatorPages[4],TEXT("Next Proportion"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextProportion);
 AddAction(WidgetTree,CreatorPages[4],TEXT("Proportion: Decrease 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleProportionLess);
 AddAction(WidgetTree,CreatorPages[4],TEXT("Proportion: Increase 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleProportionMore);
 AddAction(WidgetTree,CreatorPages[4],TEXT("Reset Proportions"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleResetProportions);
 AddLabel(WidgetTree,CreatorPages[5],TEXT("SKIN, EYES & HAIR"),20);
 ColorStatus=AddLabel(WidgetTree,CreatorPages[5],TEXT("Compatible color materials required"),16);
 AddAction(WidgetTree,CreatorPages[5],TEXT("Next Color Category"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextColorChannel);
 AddAction(WidgetTree,CreatorPages[5],TEXT("Previous Color"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandlePreviousColor);
 AddAction(WidgetTree,CreatorPages[5],TEXT("Next Color"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextColor);
 AddAction(WidgetTree,CreatorPages[5],TEXT("Restore Default Colors"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleResetColors);
 AddLabel(WidgetTree,CreatorPages[8],TEXT("Fitted previews require explicitly compatible adult body assets."),15);
 AnatomyPanel=WidgetTree->ConstructWidget<UVerticalBox>();
 CreatorPages[8]->AddChildToVerticalBox(AnatomyPanel);
 AddLabel(WidgetTree,AnatomyPanel,TEXT("ADULT BODY FIT"),20);
 AnatomyStatus=AddLabel(WidgetTree,AnatomyPanel,TEXT("Compatible fitted preview required"),16);
 AnatomyChoiceStatus=AddLabel(WidgetTree,AnatomyPanel,TEXT("Independent anatomy choices"),16);
 AddAction(WidgetTree,AnatomyPanel,TEXT("Cycle Breast Presence"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleChestChoice);
 AddAction(WidgetTree,AnatomyPanel,TEXT("Cycle Groin Presence"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleGroinChoice);
 AddAction(WidgetTree,AnatomyPanel,TEXT("Next Anatomy Feature"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextAnatomyFeature);
 AddAction(WidgetTree,AnatomyPanel,TEXT("Decrease 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleAnatomyLess);
 AddAction(WidgetTree,AnatomyPanel,TEXT("Increase 5%"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleAnatomyMore);
 AddAction(WidgetTree,AnatomyPanel,TEXT("Reset Adult Body Fit"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleResetAnatomy);
 AnatomyPanel->SetVisibility(ESlateVisibility::Collapsed);
 AddLabel(WidgetTree,CreatorPages[6],TEXT("HAIRSTYLES & FACIAL HAIR"),20);
 HairStyleStatus=AddLabel(WidgetTree,CreatorPages[6],TEXT("Compatible authored hair styles required"),16);
 AddAction(WidgetTree,CreatorPages[6],TEXT("Next Hairstyle"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextHairStyle);
 AddAction(WidgetTree,CreatorPages[6],TEXT("Next Facial Hair"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextFacialHairStyle);
 AddAction(WidgetTree,CreatorPages[6],TEXT("Apply Hair Styles"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleCommitHairStyles);
 AddLabel(WidgetTree,CreatorPages[7],TEXT("SCARS & TATTOOS"),20);
 MarkingStatus=AddLabel(WidgetTree,CreatorPages[7],TEXT("Compatible marking materials required"),16);
 AddAction(WidgetTree,CreatorPages[7],TEXT("Next Marking Region"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextMarkingChannel);
 AddAction(WidgetTree,CreatorPages[7],TEXT("Next Marking Style"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleNextMarkingStyle);
 AddAction(WidgetTree,CreatorPages[7],TEXT("Clear Markings"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleClearMarkings);
 AddAction(WidgetTree,CreatorPages[7],TEXT("Apply Markings to Player"))->OnClicked.AddDynamic(this,&UMoonfallCharacterCreationWidget::HandleCommitMarkings);
 AddLabel(WidgetTree,CreatorPages[0], TEXT("RACE DETAILS"), 24);
 AddLabel(WidgetTree,CreatorPages[0], TEXT("PgUp/PgDn: race | D-pad: race/family | Enter / A: continue"), 15);
 AddLabel(WidgetTree,CreatorPages[0], TEXT("Q/E or shoulder buttons: family | Mouse wheel: character zoom"), 15);
 RaceTitle = AddLabel(WidgetTree,CreatorPages[0], TEXT(""), 23);
 FamilyTitle = AddLabel(WidgetTree,CreatorPages[0], TEXT(""), 17);
 StatDetails = AddLabel(WidgetTree,CreatorPages[0], TEXT(""), 17);
 UButton* PreviousFamily = AddAction(WidgetTree,CreatorPages[0], TEXT("Previous Family"));
 UButton* NextFamily = AddAction(WidgetTree,CreatorPages[0], TEXT("Next Family"));
 PreviousFamily->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandlePreviousFamily);
 NextFamily->OnClicked.AddDynamic(this, &UMoonfallCharacterCreationWidget::HandleNextFamily);

 RefreshCreatorPage();
 // Preserve a preview source bound before NativeConstruct rebuilt the layout.
 if (PreviewTarget)
  SetPreviewRenderTarget(PreviewTarget);
 else
  SetPreviewTexture(PreviewTexture);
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

void UMoonfallCharacterCreationWidget::SetPreviewTexture(UTexture2D* ExistingMoonfallTexture)
{
 PreviewTexture = ExistingMoonfallTexture;
 PreviewTarget = nullptr;
 if (!PreviewImage)
  return;
 if (PreviewTexture)
 {
  PreviewImage->SetBrushFromTexture(PreviewTexture);
  if(PreviewTexture->GetSizeX()>0&&PreviewTexture->GetSizeY()>0)
   PreviewImage->SetDesiredSizeOverride(FVector2D(480.f,480.f*PreviewTexture->GetSizeY()/PreviewTexture->GetSizeX()));
  PreviewImage->SetVisibility(ESlateVisibility::Visible);
 }
 else
 {
  PreviewImage->SetBrush(FSlateBrush());
  PreviewImage->SetVisibility(ESlateVisibility::HitTestInvisible);
 }
 if (PreviewCaption)
  PreviewCaption->SetText(FText::FromString(
    PreviewTexture ? TEXT("MOONFALL ORIGINAL CHARACTER ART")
                   : TEXT("Character preview is configured by the game")));
}

void UMoonfallCharacterCreationWidget::SetPreviewRenderTarget(
 UTextureRenderTarget2D* ExistingTarget)
{
 PreviewTarget = ExistingTarget;
 PreviewTexture = nullptr;
 if (!PreviewImage)
  return;
 if (!PreviewTarget)
 {
  PreviewImage->SetBrush(FSlateBrush());
  PreviewImage->SetVisibility(ESlateVisibility::HitTestInvisible);
  if (PreviewCaption)
   PreviewCaption->SetText(FText::FromString(TEXT("Character preview is configured by the game")));
  return;
 }
 FSlateBrush Brush;
 Brush.SetResourceObject(PreviewTarget);
 Brush.ImageSize = FVector2D(PreviewTarget->SizeX, PreviewTarget->SizeY);
 if(PreviewTarget->SizeX>0&&PreviewTarget->SizeY>0)
  PreviewImage->SetDesiredSizeOverride(FVector2D(480.f,480.f*PreviewTarget->SizeY/PreviewTarget->SizeX));
 PreviewImage->SetBrush(Brush);
 PreviewImage->SetVisibility(ESlateVisibility::Visible);
 if (PreviewCaption)
  PreviewCaption->SetText(FText::FromString(TEXT("LIVE MOONFALL CHARACTER PREVIEW")));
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
 RefreshFaceStatus(true);
 RefreshProportionStatus(true);
 RefreshColorStatus(true);
 RefreshAnatomyStatus(true);
 RefreshHairStyles(true);
 RefreshMarkings(true);
}

void UMoonfallCharacterCreationWidget::RefreshBoundCustomPhysique()
{
 const bool bApplied=BoundPreviewActor.IsValid()&&(bCustomSculpt?
  BoundPreviewActor->PreviewBodySculpt(ConfirmationHero.Get(),SculptValues[0]/100.f,SculptValues[1]/100.f,SculptValues[2]/100.f,SculptValues[3]/100.f):
  BoundPreviewActor->PreviewPhysiquePreset(ConfirmationHero.Get(),BodyPreviewPreset));
 if(!bApplied){
  // Keep the draft even if the preview asset has not arrived or lacks morphs.
  if(BoundPreviewActor.IsValid())BoundPreviewActor->RefreshPreview();
 }
 if(BodyPreviewStatus){
  const TCHAR* Names[]={TEXT("Current physique"),TEXT("Lean"),TEXT("Athletic"),TEXT("Powerful")};
  BodyPreviewStatus->SetText(FText::FromString(bApplied?FString::Printf(TEXT("%s (preview only)"),bCustomSculpt?TEXT("Custom sculpt"):Names[BodyPreviewPreset]):FString(TEXT("Compatible custom preview required"))));
 }
 RefreshFaceStatus(false);
 RefreshProportionStatus(false);
 RefreshColorStatus(false);
 RefreshAnatomyStatus(false);
 RefreshHairStyles(false);
 RefreshMarkings(false);
 if(GarmentFitStatus&&ConfirmationHero.IsValid())GarmentFitStatus->SetText(FText::FromString(ConfirmationHero->GetCustomGarmentFitSummary()));
 if(SculptStatus){
  const TCHAR* Channels[]={TEXT("Upper body"),TEXT("Core"),TEXT("Legs"),TEXT("Conditioning")};
  SculptStatus->SetText(FText::FromString(FString::Printf(TEXT("SCULPT: %s | %s"),Channels[SculptChannel],bCustomSculpt?*FString::Printf(TEXT("%d%%"),SculptValues[SculptChannel]):TEXT("Adjust to customize"))));
 }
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
 if (!FMath::IsFinite(DeltaYaw) || FMath::IsNearlyZero(DeltaYaw))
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
 if (!FMath::IsFinite(ZoomSteps) || FMath::IsNearlyZero(ZoomSteps))
  return;
 ZoomSteps = FMath::Clamp(ZoomSteps, -1.f, 1.f);
 if (PreviewZoomArm.IsValid())
 {
  const float Distance = PreviewZoomArm->TargetArmLength;
  if (!FMath::IsFinite(Distance))
   return;
  PreviewZoomArm->TargetArmLength =
    FMath::Clamp(Distance - ZoomSteps * 40.f, 125.f, FMath::Max(650.f,InitialPreviewArmLength));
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
 if (bRaceChanged) {
  bReviewPending=false; ReviewedRace=NAME_None; RefreshReviewState();
  if(ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(TEXT("Race not yet saved.")));
 }
 Selection = Next;
 CurrentRaceId = Next.RaceId;
 RefreshRaceList();
 if (bRaceChanged) {
  OnRacePreviewRequested(Next.RaceId);
  RefreshBoundCustomPhysique();
  RefreshFaceStatus(true);
  RefreshProportionStatus(true);
  RefreshColorStatus(true);
  RefreshAnatomyStatus(true);
 RefreshHairStyles(true);
 RefreshMarkings(true);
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
   TEXT("RACE TRAITS (PREVIEW)\nVitality: %.1f  (%+.0f%%)\nPower: %.1f  (%+.0f%%)\nSpeed: %.2f  (%+.0f%%)\n\n%s\n\nReview and confirm to save the displayed lineage.\nPress C again to display your saved passives."),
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
 if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton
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
 if (IsOverPreview(InMouseEvent.GetScreenSpacePosition()))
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
void UMoonfallCharacterCreationWidget::HandleRotateLeft(){RotatePreview(-15.f);}
void UMoonfallCharacterCreationWidget::HandleRotateRight(){RotatePreview(15.f);}
void UMoonfallCharacterCreationWidget::HandleZoomIn(){ZoomPreview(1.f);}
void UMoonfallCharacterCreationWidget::HandleZoomOut(){ZoomPreview(-1.f);}
void UMoonfallCharacterCreationWidget::RefreshReviewState(){
 const AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Custom=IsValid(Hero)&&Hero->UsesCustomPlayerSaveSlot()&&Hero->HasCustomPlayerPhysique();
 if(ConfirmLabel) ConfirmLabel->SetText(FText::FromString(bReviewPending?(Custom?TEXT("FINALIZE CHARACTER"):TEXT("SAVE PERMANENT ANCESTRY")):(Custom?TEXT("REVIEW CHARACTER"):TEXT("REVIEW ANCESTRY"))));
 if(CancelReviewButton) CancelReviewButton->SetVisibility(bReviewPending?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 if(EditPanel)EditPanel->SetVisibility(bReviewPending?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
 if(ReviewPanel)ReviewPanel->SetVisibility(bReviewPending?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 if(bReviewPending&&ReviewSummary)ReviewSummary->SetText(FText::FromString(BuildReviewSummary()));
 RefreshCreatorPage();
}
void UMoonfallCharacterCreationWidget::HandleCancelReview(){
 bReviewPending=false; ReviewedRace=NAME_None;ReviewedHero.Reset(); RefreshReviewState();
 if(ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(TEXT("Review cancelled. Previously saved choices retained.")));
}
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
 // Missing custom assets must not route a custom save through the stock hero
 // ancestry-only path, which could permanently lock incomplete creation.
 if(Hero->UsesCustomPlayerSaveSlot()&&(!Hero->HasCustomPlayerPhysique()||!IsValid(Hero->GetMesh())||!IsValid(Hero->GetMesh()->GetSkeletalMeshAsset()))){
  bReviewPending=false;ReviewedRace=NAME_None;ReviewedHero.Reset();RefreshReviewState();
  if(ConfirmationStatus)ConfirmationStatus->SetText(FText::FromString(TEXT("Custom player body unavailable. Assign a compatible body before finalizing.")));
  return;
 }
 const MoonfallCreatorReview::FSnapshot Current=CaptureReviewSnapshot();
 if(!bReviewPending||ReviewedRace!=Selection.RaceId||ReviewedHero.Get()!=Hero||!(Current==ReviewedSnapshot)){
  bReviewPending=true; ReviewedRace=Selection.RaceId;ReviewedHero=Hero;ReviewedSnapshot=Current; RefreshReviewState();
  if(ConfirmationStatus) ConfirmationStatus->SetText(FText::FromString(FString::Printf(TEXT("Review %s. Confirm again to finalize the reviewed choices. Ancestry is permanent."),*Selection.Profile.DisplayName.ToString())));
  return;
 }
 bReviewPending=false; ReviewedRace=NAME_None;ReviewedHero.Reset(); RefreshReviewState();
 const bool Custom=Hero->UsesCustomPlayerSaveSlot();
 FString Error;
 const bool Saved=Custom?Hero->FinalizeCustomCharacter(SavedAncestryId,Current.Given,Current.Surname,Current.Background,
   Current.Appearance,Current.Hair,Current.Markings,Error):Hero->ChooseRace(SavedAncestryId);
 if(!Saved){
  if(ConfirmationStatus)ConfirmationStatus->SetText(FText::FromString(Custom?Error:FString(TEXT("Race not saved. Check the checkpoint/save and try again."))));
  return;
 }
 if(ConfirmationStatus)ConfirmationStatus->SetText(FText::FromString(Custom?
  TEXT("Character finalized. Compatible appearance and permanent ancestry saved. Anatomy remains draft-only."):
  TEXT("GAMEPLAY ANCESTRY SAVED. Your permanent racial passives are active.")));
 OnGameplayAncestryConfirmed.Broadcast(SavedAncestryId);
 OnRaceConfirmed.Broadcast(Selection.RaceId);
}

FReply UMoonfallCharacterCreationWidget::NativeOnKeyDown(
 const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
 if((GivenNameInput&&GivenNameInput->HasKeyboardFocus())||(SurnameInput&&SurnameInput->HasKeyboardFocus()))
  return Super::NativeOnKeyDown(InGeometry,InKeyEvent);
 const FKey Key = InKeyEvent.GetKey();
 const AMoonfallHeroPawn* PageHero=ConfirmationHero.Get();
 if(!bReviewPending&&IsValid(PageHero)&&PageHero->UsesCustomPlayerSaveSlot()&&PageHero->HasCustomPlayerPhysique()){
  const FKey PageKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
  for(int32 I=0;I<MoonfallCreatorPages::Count;++I)if(Key==PageKeys[I]){
   if(!InKeyEvent.IsRepeat())SelectCreatorPage(I);
   return FReply::Handled();
  }
 }
 const bool CustomPage=IsValid(PageHero)&&PageHero->UsesCustomPlayerSaveSlot()&&PageHero->HasCustomPlayerPhysique()&&CreatorPage!=0;
 // On editing pages, activation belongs to focused controls, not ancestry.
 // The central Review button remains explicitly available.
 if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
 {
  if(CustomPage&&!bReviewPending)return Super::NativeOnKeyDown(InGeometry,InKeyEvent);
  if(!InKeyEvent.IsRepeat()) HandleConfirmRace(); return FReply::Handled();
 }
 if(CustomPage&&!bReviewPending){
  if(Key==EKeys::Gamepad_LeftShoulder||Key==EKeys::Gamepad_RightShoulder){
   if(!InKeyEvent.IsRepeat()){if(Key==EKeys::Gamepad_LeftShoulder)HandlePreviousCreatorPage();else HandleNextCreatorPage();}
   return FReply::Handled();
  }
  if(Key==EKeys::Gamepad_DPad_Left||Key==EKeys::Gamepad_DPad_Right||
     Key==EKeys::Gamepad_DPad_Up||Key==EKeys::Gamepad_DPad_Down)
   return Super::NativeOnKeyDown(InGeometry,InKeyEvent);
 }
 if(bReviewPending&&(Key==EKeys::Escape||Key==EKeys::Gamepad_FaceButton_Right))
 { HandleCancelReview(); return FReply::Handled(); }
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

void UMoonfallCharacterCreationWidget::HandleNextBodyPreview(){
 bCustomSculpt=false;BodyPreviewPreset=(BodyPreviewPreset+1)%4;RefreshBoundCustomPhysique();
}
void UMoonfallCharacterCreationWidget::HandleResetBodyPreview(){
 bCustomSculpt=false;BodyPreviewPreset=0;RefreshBoundCustomPhysique();
}

void UMoonfallCharacterCreationWidget::HandleSculptChannel(){
 SculptChannel=(SculptChannel+1)%4;RefreshBoundCustomPhysique();
}
void UMoonfallCharacterCreationWidget::HandleSculptLess(){ChangeBodySculpt(-5);}
void UMoonfallCharacterCreationWidget::HandleSculptMore(){ChangeBodySculpt(5);}
void UMoonfallCharacterCreationWidget::ChangeBodySculpt(int32 Delta){
 if(!BoundPreviewActor.IsValid()||!ConfirmationHero.IsValid())return;
 if(!bCustomSculpt){
  const int32 Presets[3][4]={{15,15,15,35},{45,40,50,65},{80,65,75,55}};
  if(BodyPreviewPreset>0){for(int32 I=0;I<4;++I)SculptValues[I]=Presets[BodyPreviewPreset-1][I];}
  else {
   const TArray<int32> Current=ConfirmationHero->GetCustomPhysiqueBaseline();
   for(int32 I=0;I<4;++I)SculptValues[I]=Current.Num()==4?Current[I]:0;
  }
  bCustomSculpt=true;
 }
 SculptValues[SculptChannel]=FMath::Clamp(SculptValues[SculptChannel]+Delta,0,100);
 RefreshBoundCustomPhysique();
}

void UMoonfallCharacterCreationWidget::RefreshFaceStatus(bool bApply){
 const int32 Mask=BoundPreviewActor.IsValid()?BoundPreviewActor->GetFaceSculptMask(ConfirmationHero.Get()):0;
 if(bApply&&Mask){
  TArray<float> Values;Values.Reserve(6);
  for(int32 Value:FaceValues)Values.Add(Value/100.f);
  BoundPreviewActor->PreviewFaceSculpt(ConfirmationHero.Get(),Values);
 }
 if(!FaceStatus)return;
 const TCHAR* Labels[]={TEXT("Jaw width"),TEXT("Cheekbones"),TEXT("Nose width"),TEXT("Eye size"),TEXT("Brow"),TEXT("Lip fullness")};
 FaceStatus->SetText(FText::FromString(!Mask?FString(TEXT("Compatible face morphs required")):
  (Mask&(1<<FaceChannel))?FString::Printf(TEXT("%s: %d%% (preview only)"),Labels[FaceChannel],FaceValues[FaceChannel]):
  FString::Printf(TEXT("%s: unavailable on this model"),Labels[FaceChannel])));
}
void UMoonfallCharacterCreationWidget::HandleNextFaceFeature(){
 FaceChannel=(FaceChannel+1)%6;RefreshFaceStatus(false);
}
void UMoonfallCharacterCreationWidget::HandleFaceLess(){ChangeFaceSculpt(-5);}
void UMoonfallCharacterCreationWidget::HandleFaceMore(){ChangeFaceSculpt(5);}
void UMoonfallCharacterCreationWidget::ChangeFaceSculpt(int32 Delta){
 if(!BoundPreviewActor.IsValid()||!(BoundPreviewActor->GetFaceSculptMask(ConfirmationHero.Get())&(1<<FaceChannel)))return;
 FaceValues[FaceChannel]=FMath::Clamp(FaceValues[FaceChannel]+Delta,0,100);
 RefreshFaceStatus(true);
}
void UMoonfallCharacterCreationWidget::HandleResetFace(){
 for(int32& Value:FaceValues)Value=0;
 RefreshFaceStatus(true);
}

void UMoonfallCharacterCreationWidget::RefreshProportionStatus(bool bApply){
 const int32 Mask=BoundPreviewActor.IsValid()?BoundPreviewActor->GetProportionMask(ConfirmationHero.Get()):0;
 if(bApply&&Mask){
  TArray<float> Values;Values.Reserve(5);
  for(int32 Value:ProportionValues)Values.Add(Value/100.f);
  BoundPreviewActor->PreviewBodyProportions(ConfirmationHero.Get(),Values);
 }
 if(!ProportionStatus)return;
 const TCHAR* Labels[]={TEXT("Height"),TEXT("Shoulder width"),TEXT("Torso length"),TEXT("Leg length"),TEXT("Arm length")};
 ProportionStatus->SetText(FText::FromString(!Mask?FString(TEXT("Compatible proportion morphs required")):
  (Mask&(1<<ProportionChannel))?FString::Printf(TEXT("%s: %+d%% (preview only)"),Labels[ProportionChannel],ProportionValues[ProportionChannel]):
  FString::Printf(TEXT("%s: unavailable on this model"),Labels[ProportionChannel])));
}
void UMoonfallCharacterCreationWidget::HandleNextProportion(){
 ProportionChannel=(ProportionChannel+1)%5;RefreshProportionStatus(false);
}
void UMoonfallCharacterCreationWidget::HandleProportionLess(){ChangeProportion(-5);}
void UMoonfallCharacterCreationWidget::HandleProportionMore(){ChangeProportion(5);}
void UMoonfallCharacterCreationWidget::ChangeProportion(int32 Delta){
 if(!BoundPreviewActor.IsValid()||!(BoundPreviewActor->GetProportionMask(ConfirmationHero.Get())&(1<<ProportionChannel)))return;
 ProportionValues[ProportionChannel]=FMath::Clamp(ProportionValues[ProportionChannel]+Delta,-100,100);
 RefreshProportionStatus(true);
}
void UMoonfallCharacterCreationWidget::HandleResetProportions(){
 for(int32& Value:ProportionValues)Value=0;
 RefreshProportionStatus(true);
}

void UMoonfallCharacterCreationWidget::RefreshColorStatus(bool bApply){
 if(!BoundPreviewActor.IsValid())ColorMask=0;
 else if(bApply)ColorMask=BoundPreviewActor->PreviewColorPalette(ConfirmationHero.Get(),ColorChoices[0],ColorChoices[1],ColorChoices[2]);
 if(!ColorStatus)return;
 const TCHAR* Channels[]={TEXT("Skin"),TEXT("Eyes"),TEXT("Hair")};
 const TCHAR* Names[3][7]={
  {TEXT("Default"),TEXT("Light"),TEXT("Warm"),TEXT("Tan"),TEXT("Deep"),TEXT("Rich"),TEXT("Ash")},
  {TEXT("Default"),TEXT("Blue"),TEXT("Green"),TEXT("Brown"),TEXT("Amber"),TEXT("Violet"),TEXT("Silver")},
  {TEXT("Default"),TEXT("Black"),TEXT("Brown"),TEXT("Gold"),TEXT("Copper"),TEXT("Silver"),TEXT("Violet")}
 };
 ColorStatus->SetText(FText::FromString((ColorMask&(1<<ColorChannel))?
  FString::Printf(TEXT("%s: %s (preview only)"),Channels[ColorChannel],Names[ColorChannel][ColorChoices[ColorChannel]]):
  FString::Printf(TEXT("%s: compatible material required"),Channels[ColorChannel])));
}
void UMoonfallCharacterCreationWidget::HandleNextColorChannel(){ColorChannel=(ColorChannel+1)%3;RefreshColorStatus(false);}
void UMoonfallCharacterCreationWidget::HandleNextColor(){ChangeColor(1);}
void UMoonfallCharacterCreationWidget::HandlePreviousColor(){ChangeColor(-1);}
void UMoonfallCharacterCreationWidget::ChangeColor(int32 Delta){
 if(!(ColorMask&(1<<ColorChannel)))return;
 ColorChoices[ColorChannel]=(ColorChoices[ColorChannel]+Delta+7)%7;RefreshColorStatus(true);
}
void UMoonfallCharacterCreationWidget::HandleResetColors(){
 for(int32& Choice:ColorChoices)Choice=0;RefreshColorStatus(true);
}

void UMoonfallCharacterCreationWidget::RefreshAnatomyStatus(bool bApply){
 const int32 Mask=BoundPreviewActor.IsValid()?BoundPreviewActor->GetAdultAnatomyMask(ConfirmationHero.Get()):0;
 if(AnatomyPanel)AnatomyPanel->SetVisibility(Mask?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 if(!Mask)return;
 const int32 ChoiceMask=BoundPreviewActor->GetAdultAnatomyChoiceMask(ConfirmationHero.Get());
 if(AnatomyChoiceStatus){
  const TCHAR* Names[]={TEXT("Default"),TEXT("Absent"),TEXT("Present")};
  AnatomyChoiceStatus->SetText(FText::FromString(FString::Printf(TEXT("Breasts: %s | Groin: %s"),(ChoiceMask&1)?Names[AnatomyChoices[0]]:TEXT("Unavailable"),(ChoiceMask&2)?Names[AnatomyChoices[1]]:TEXT("Unavailable"))));
 }
 if(!(Mask&(1<<AnatomyChannel))){
  for(int32 I=0;I<3;++I)if(Mask&(1<<I)){AnatomyChannel=I;break;}
 }
 if(bApply){
  TArray<float> Values;Values.Reserve(3);
  for(int32 I=0;I<3;++I){
   const int32 Group=I<2?0:1;
   Values.Add((ChoiceMask&(1<<Group))&&AnatomyChoices[Group]==1?0.f:AnatomyValues[I]/100.f);
  }
  BoundPreviewActor->PreviewAdultAnatomy(ConfirmationHero.Get(),Values);
  if(ChoiceMask)BoundPreviewActor->PreviewAdultAnatomyChoices(ConfirmationHero.Get(),AnatomyChoices[0],AnatomyChoices[1]);
 }
 if(AnatomyStatus){
  const TCHAR* Labels[]={TEXT("Breast size"),TEXT("Breast shape"),TEXT("Groin fit")};
  AnatomyStatus->SetText(FText::FromString(FString::Printf(TEXT("%s: %d%% (fitted preview only)"),Labels[AnatomyChannel],AnatomyValues[AnatomyChannel])));
 }
}
void UMoonfallCharacterCreationWidget::HandleNextAnatomyFeature(){
 if(!BoundPreviewActor.IsValid())return;
 const int32 Mask=BoundPreviewActor->GetAdultAnatomyMask(ConfirmationHero.Get());
 for(int32 I=1;I<=3;++I){const int32 Next=(AnatomyChannel+I)%3;if(Mask&(1<<Next)){AnatomyChannel=Next;break;}}
 RefreshAnatomyStatus(false);
}
void UMoonfallCharacterCreationWidget::HandleAnatomyLess(){ChangeAnatomy(-5);}
void UMoonfallCharacterCreationWidget::HandleAnatomyMore(){ChangeAnatomy(5);}
void UMoonfallCharacterCreationWidget::ChangeAnatomy(int32 Delta){
 if(!BoundPreviewActor.IsValid()||!(BoundPreviewActor->GetAdultAnatomyMask(ConfirmationHero.Get())&(1<<AnatomyChannel)))return;
 AnatomyValues[AnatomyChannel]=FMath::Clamp(AnatomyValues[AnatomyChannel]+Delta,0,100);
 RefreshAnatomyStatus(true);
}
void UMoonfallCharacterCreationWidget::HandleResetAnatomy(){
 for(int32& Value:AnatomyValues)Value=0;
 for(int32& Choice:AnatomyChoices)Choice=0;
 RefreshAnatomyStatus(true);
}

void UMoonfallCharacterCreationWidget::HandleChestChoice(){
 if(!BoundPreviewActor.IsValid()||!(BoundPreviewActor->GetAdultAnatomyChoiceMask(ConfirmationHero.Get())&1))return;
 AnatomyChoices[0]=(AnatomyChoices[0]+1)%3;RefreshAnatomyStatus(true);
}
void UMoonfallCharacterCreationWidget::HandleGroinChoice(){
 if(!BoundPreviewActor.IsValid()||!(BoundPreviewActor->GetAdultAnatomyChoiceMask(ConfirmationHero.Get())&2))return;
 AnatomyChoices[1]=(AnatomyChoices[1]+1)%3;RefreshAnatomyStatus(true);
}

namespace {
 const TCHAR* CreatorBackgrounds[]={TEXT("Wanderer"),TEXT("Scholar"),TEXT("Artisan"),TEXT("Hunter"),TEXT("Merchant"),TEXT("Outcast")};
}
void UMoonfallCharacterCreationWidget::RefreshIdentity(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Eligible=IsValid(Hero)&&Hero->UsesCustomPlayerSaveSlot()&&Hero->HasCustomPlayerPhysique();
 if(IdentityPanel)IdentityPanel->SetVisibility(Eligible?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 if(!Eligible)return;
 IdentityBackground=FMath::Clamp(Hero->GetCustomPlayerBackground(),0,5);
 if(GivenNameInput)GivenNameInput->SetText(FText::FromString(Hero->GetCustomPlayerGivenName()));
 if(SurnameInput)SurnameInput->SetText(FText::FromString(Hero->GetCustomPlayerSurname()));
 if(BackgroundLabel)BackgroundLabel->SetText(FText::FromString(FString::Printf(TEXT("Background: %s"),CreatorBackgrounds[IdentityBackground])));
}
void UMoonfallCharacterCreationWidget::HandleNextBackground(){
 IdentityBackground=(IdentityBackground+1)%6;
 if(BackgroundLabel)BackgroundLabel->SetText(FText::FromString(FString::Printf(TEXT("Background: %s"),CreatorBackgrounds[IdentityBackground])));
 if(IdentityStatus)IdentityStatus->SetText(FText::FromString(TEXT("Identity not yet saved.")));
}
void UMoonfallCharacterCreationWidget::HandleSaveIdentity(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if(!IsValid(Hero)||!GivenNameInput||!SurnameInput)return;
 const FString Given=GivenNameInput->GetText().ToString().TrimStartAndEnd();
 const FString Surname=SurnameInput->GetText().ToString().TrimStartAndEnd();
 if(Given.IsEmpty()||!AMoonfallHeroPawn::ValidCustomPlayerIdentity(Given,Surname,IdentityBackground)){
  if(IdentityStatus)IdentityStatus->SetText(FText::FromString(TEXT("Enter a valid first name; use letters, single spaces, hyphens or apostrophes.")));
  return;
 }
 const bool Saved=Hero->SaveCustomPlayerIdentity(Given,Surname,IdentityBackground);
 if(Saved)RefreshIdentity();
 if(IdentityStatus)IdentityStatus->SetText(FText::FromString(Saved?TEXT("Identity saved."):TEXT("Identity not saved. Previous identity retained.")));
}

void UMoonfallCharacterCreationWidget::RestoreAppearanceDraft(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if(!IsValid(Hero)||!Hero->UsesCustomPlayerSaveSlot())return;
 const TArray<int32> D=Hero->GetCustomAppearanceDraft();
 if(D.IsEmpty())return;
 LoadAppearanceValues(D);
}
void UMoonfallCharacterCreationWidget::LoadAppearanceValues(const TArray<int32>& D){
 if(D.IsEmpty()||!AMoonfallHeroPawn::ValidCustomAppearanceDraft(D))return;
 BodyPreviewPreset=D[1];bCustomSculpt=D[2]!=0;
 int32 Index=3;
 const auto Restore=[&](int32* Values,int32 Count){
  for(int32 I=0;I<Count;++I){Values[I]=D.IsEmpty()?0:D[Index];++Index;}
 };
 Restore(SculptValues,4);Restore(FaceValues,6);Restore(ProportionValues,5);
 Restore(ColorChoices,3);Restore(AnatomyValues,3);Restore(AnatomyChoices,2);
}
void UMoonfallCharacterCreationWidget::RefreshRestoredAppearance(){
 bReviewPending=false;ReviewedRace=NAME_None;ReviewedHero.Reset();
 RefreshBoundCustomPhysique();RefreshFaceStatus(true);RefreshProportionStatus(true);
 RefreshColorStatus(true);RefreshAnatomyStatus(true);RefreshHairStyles(true);RefreshMarkings(true);
 RefreshReviewState();
}
void UMoonfallCharacterCreationWidget::RestoreCommittedAppearance(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if(!IsValid(Hero)||!Hero->UsesCustomPlayerSaveSlot())return;
 const TArray<int32> D=MoonfallCreatorRestore::Current(Hero->GetCustomAppearanceDraft(),
  Hero->GetCustomCommittedShape(),Hero->GetCustomCommittedColors(),Hero->GetCustomPhysiqueBaseline());
 LoadAppearanceValues(D);
 const TArray<int32> Hair=Hero->GetCustomHairChoices();
 bHairPreviewEdited=false;
 HairChoices[0]=Hair.Num()==2?Hair[0]:0;HairChoices[1]=Hair.Num()==2?Hair[1]:0;
 MarkingChoices=Hero->GetCustomMarkings();
 if(MarkingChoices.Num()!=4)MarkingChoices.Init(0,4);
}
void UMoonfallCharacterCreationWidget::HandleRestoreCommittedAppearance(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if(!IsValid(Hero)||!Hero->UsesCustomPlayerSaveSlot())return;
 RestoreCommittedAppearance();RefreshIdentity();RefreshRestoredAppearance();
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(TEXT("Current saved player choices restored. Anatomy remains a preview.")));
}
void UMoonfallCharacterCreationWidget::HandleRestoreAppearanceDraft(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if(!IsValid(Hero)||!Hero->UsesCustomPlayerSaveSlot()||Hero->GetCustomAppearanceDraft().IsEmpty()){
  if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(TEXT("No saved draft. Current choices retained.")));
  return;
 }
 RestoreAppearanceDraft();RefreshRestoredAppearance();
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(TEXT("Saved draft restored; identity, hair and markings unchanged.")));
}
TArray<int32> UMoonfallCharacterCreationWidget::BuildAppearanceDraft() const{
 TArray<int32> D={1,BodyPreviewPreset,bCustomSculpt?1:0};
 D.Append(SculptValues,4);D.Append(FaceValues,6);D.Append(ProportionValues,5);
 D.Append(ColorChoices,3);D.Append(AnatomyValues,3);D.Append(AnatomyChoices,2);
 return D;
}
void UMoonfallCharacterCreationWidget::HandleCommitPlayerShape(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Saved=IsValid(Hero)&&Hero->CommitCustomPlayerShape(BuildAppearanceDraft());
 if(GarmentFitStatus&&IsValid(Hero))GarmentFitStatus->SetText(FText::FromString(Hero->GetCustomGarmentFitSummary()));
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(Saved?
  TEXT("Face and proportions saved to player. Other settings remain draft only."):
  TEXT("Shape not applied: compatible opted-in body and working save required.")));
}
void UMoonfallCharacterCreationWidget::HandleSaveAppearanceDraft(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if(!IsValid(Hero))return;
 const bool Saved=Hero->SaveCustomAppearanceDraft(BuildAppearanceDraft());
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(Saved?
  TEXT("Appearance draft saved. Gameplay appearance unchanged."):
  TEXT("Appearance draft not saved; previous draft retained.")));
}

void UMoonfallCharacterCreationWidget::HandleCommitPlayerColors(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Saved=IsValid(Hero)&&Hero->CommitCustomPlayerColors(BuildAppearanceDraft());
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(Saved?
  TEXT("Player color choices saved."):
  TEXT("Colors not saved: compatible opted-in materials and working save required.")));
}

void UMoonfallCharacterCreationWidget::HandleCommitPhysiqueBaseline(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Saved=IsValid(Hero)&&Hero->CommitCustomPhysiqueBaseline(BuildAppearanceDraft());
 if(Saved){
  BodyPreviewPreset=0;bCustomSculpt=false;RefreshBoundCustomPhysique();
 }
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(Saved?
  TEXT("Starting physique saved; earned development preserved."):
  TEXT("Physique not saved: compatible opted-in body and working save required.")));
}

void UMoonfallCharacterCreationWidget::RefreshHairStyles(bool bApply){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const int32 Masks[2]={BoundPreviewActor.IsValid()?BoundPreviewActor->GetHairStyleMask(Hero,0):0,
  BoundPreviewActor.IsValid()?BoundPreviewActor->GetHairStyleMask(Hero,1):0};
 if(bApply&&BoundPreviewActor.IsValid()&&IsValid(Hero)&&(bHairPreviewEdited||Hero->GetCustomHairChoices().Num()==2))
  BoundPreviewActor->PreviewHairStyles(Hero,HairChoices[0],HairChoices[1]);
 if(HairStyleStatus){
  const FString Hair=Masks[0]?(HairChoices[0]?FString::Printf(TEXT("Style %d"),HairChoices[0]):FString(TEXT("None"))):FString(TEXT("Unavailable"));
  const FString Facial=Masks[1]?(HairChoices[1]?FString::Printf(TEXT("Style %d"),HairChoices[1]):FString(TEXT("None"))):FString(TEXT("Unavailable"));
  HairStyleStatus->SetText(FText::FromString(FString::Printf(TEXT("Hair: %s | Facial hair: %s"),*Hair,*Facial)));
 }
}
void UMoonfallCharacterCreationWidget::CycleHairStyle(int32 Group){
 if(!BoundPreviewActor.IsValid()||Group<0||Group>1)return;
 const int32 Mask=BoundPreviewActor->GetHairStyleMask(ConfirmationHero.Get(),Group);
 for(int32 I=1;I<=9;++I){
  const int32 Next=(HairChoices[Group]+I)%9;
  if(Mask&(1<<Next)){HairChoices[Group]=Next;bHairPreviewEdited=true;break;}
 }
 BoundPreviewActor->PreviewHairStyles(ConfirmationHero.Get(),HairChoices[0],HairChoices[1]);RefreshHairStyles(false);
}
void UMoonfallCharacterCreationWidget::HandleNextHairStyle(){CycleHairStyle(0);}
void UMoonfallCharacterCreationWidget::HandleNextFacialHairStyle(){CycleHairStyle(1);}
void UMoonfallCharacterCreationWidget::HandleCommitHairStyles(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Saved=IsValid(Hero)&&Hero->CommitCustomHair(HairChoices[0],HairChoices[1]);
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(Saved?
  TEXT("Hair styles saved to player."):TEXT("Hair styles not saved: compatible authored parts and working save required.")));
}

void UMoonfallCharacterCreationWidget::RefreshMarkings(bool bApply){
 if(!BoundPreviewActor.IsValid())MarkingMask=0;
 else if(bApply)MarkingMask=BoundPreviewActor->PreviewMarkings(ConfirmationHero.Get(),MarkingChoices);
 if(!MarkingStatus)return;
 const TCHAR* Names[]={TEXT("Face scars"),TEXT("Body scars"),TEXT("Face tattoos"),TEXT("Body tattoos")};
 const FString Style=MarkingChoices[MarkingChannel]?FString::Printf(TEXT("Style %d"),MarkingChoices[MarkingChannel]):FString(TEXT("None"));
 MarkingStatus->SetText(FText::FromString(FString::Printf(TEXT("%s: %s"),Names[MarkingChannel],(MarkingMask&(1<<MarkingChannel))?*Style:TEXT("Unavailable"))));
}
void UMoonfallCharacterCreationWidget::HandleNextMarkingChannel(){
 MarkingChannel=(MarkingChannel+1)%4;RefreshMarkings(false);
}
void UMoonfallCharacterCreationWidget::HandleNextMarkingStyle(){
 if(!(MarkingMask&(1<<MarkingChannel)))return;
 MarkingChoices[MarkingChannel]=(MarkingChoices[MarkingChannel]+1)%7;RefreshMarkings(true);
}
void UMoonfallCharacterCreationWidget::HandleClearMarkings(){MarkingChoices.Init(0,4);RefreshMarkings(true);}
void UMoonfallCharacterCreationWidget::HandleCommitMarkings(){
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Saved=IsValid(Hero)&&Hero->CommitCustomMarkings(MarkingChoices);
 if(AppearanceDraftStatus)AppearanceDraftStatus->SetText(FText::FromString(Saved?
  TEXT("Scars and tattoos saved to player."):TEXT("Markings not saved: compatible material layers and working save required.")));
}

MoonfallCreatorReview::FSnapshot UMoonfallCharacterCreationWidget::CaptureReviewSnapshot() const{
 MoonfallCreatorReview::FSnapshot S;S.Race=Selection.RaceId;
 if(GivenNameInput)S.Given=GivenNameInput->GetText().ToString().TrimStartAndEnd();
 if(SurnameInput)S.Surname=SurnameInput->GetText().ToString().TrimStartAndEnd();
 S.Background=IdentityBackground;S.Appearance=BuildAppearanceDraft();
 S.Hair={HairChoices[0],HairChoices[1]};S.Markings=MarkingChoices;
 return S;
}
FString UMoonfallCharacterCreationWidget::BuildReviewSummary() const{
 using namespace MoonfallCreatorReview;
 FString Result=FString::Printf(TEXT("ANCESTRY: %s\nPermanent after confirmation.\n"),*Selection.Profile.DisplayName.ToString());
 AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 if(!IsValid(Hero)||!Hero->UsesCustomPlayerSaveSlot()||!Hero->HasCustomPlayerPhysique())return Result+TEXT("\nOriginal hero appearance is preserved.");
 const FSnapshot S=CaptureReviewSnapshot();
 const bool IdentitySaved=!Hero->GetCustomPlayerGivenName().IsEmpty();
 const bool IdentityMatch=S.Given==Hero->GetCustomPlayerGivenName()&&S.Surname==Hero->GetCustomPlayerSurname()&&S.Background==Hero->GetCustomPlayerBackground();
 Result+=FString::Printf(TEXT("\nIDENTITY\n%s %s\nBackground: %s\n%s\n"),
  S.Given.IsEmpty()?TEXT("(Unnamed)"):*S.Given,*S.Surname,
  CreatorBackgrounds[FMath::Clamp(S.Background,0,5)],*State(IdentityMatch,IdentitySaved));
 const auto Compare=[](const TArray<int32>& Selected,const TArray<int32>& Saved){
  if(Saved.IsEmpty()){
   bool AllZero=true;for(int32 V:Selected)AllZero&=V==0;
   return State(AllZero,false);
  }
  return State(Selected==Saved,true);
 };
 const TArray<int32> Shape=Slice(S.Appearance,7,11),Colors=Slice(S.Appearance,18,3);
 TArray<int32> Baseline;
 if(bCustomSculpt)Baseline=Slice(S.Appearance,3,4);
 else if(BodyPreviewPreset>0){
  const int32 Presets[3][4]={{15,15,15,35},{45,40,50,65},{80,65,75,55}};
  Baseline.Append(Presets[BodyPreviewPreset-1],4);
 }else Baseline=Hero->GetCustomPhysiqueBaseline();
 Result+=FString::Printf(TEXT("\nAPPEARANCE\nFace and proportions: %s\nColors: %s\nStarting physique: %s\nHair: %s\nScars and tattoos: %s\n"),
  *Compare(Shape,Hero->GetCustomCommittedShape()),*Compare(Colors,Hero->GetCustomCommittedColors()),
  *Compare(Baseline,Hero->GetCustomPhysiqueBaseline()),*Compare(S.Hair,Hero->GetCustomHairChoices()),
  *Compare(S.Markings,Hero->GetCustomMarkings()));
 Result+=S.Appearance==Hero->GetCustomAppearanceDraft()?TEXT("Appearance draft: saved\n"):TEXT("Appearance draft: not saved or changed\n");
 Result+=TEXT("Adult anatomy: preview only; not applied to player.\n");
 Result+=Hero->GetCustomGarmentFitSummary();
 Result+=TEXT("\n\n");Result+=Hero->GetCustomCreatorAssetSummary();
 Result+=TEXT("\n\nFinalize saves identity, supported appearance and permanent ancestry together. Anatomy remains a saved preview. If a selected asset is incompatible or the save fails, nothing new is committed.");
 return Result;
}

void UMoonfallCharacterCreationWidget::RefreshCreatorPage(bool bResetScroll){
 const AMoonfallHeroPawn* Hero=ConfirmationHero.Get();
 const bool Custom=IsValid(Hero)&&Hero->UsesCustomPlayerSaveSlot()&&Hero->HasCustomPlayerPhysique();
 CreatorPage=MoonfallCreatorPages::Normalize(CreatorPage,Custom);
 if(CreatorPageNavigation)CreatorPageNavigation->SetVisibility(Custom?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 for(int32 I=0;I<CreatorPages.Num();++I)if(CreatorPages[I])
  CreatorPages[I]->SetVisibility(I==CreatorPage?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 if(CreatorCategoryMenu)CreatorCategoryMenu->SetVisibility(Custom&&!bReviewPending?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 if(CreatorCategoryScroll)CreatorCategoryScroll->SetVisibility(Custom&&!bReviewPending?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 const bool ShowRace=CreatorPage==0&&!bReviewPending;
 if(RaceListHeading)RaceListHeading->SetVisibility(ShowRace?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 if(RaceList)RaceList->SetVisibility(ShowRace?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
 for(int32 I=0;I<CreatorCategoryButtons.Num();++I)if(CreatorCategoryButtons[I]){
  CreatorCategoryButtons[I]->SetBackgroundColor(I==CreatorPage?FLinearColor(.48f,.27f,.12f,1.f):FLinearColor(.23f,.19f,.12f,1.f));
  CreatorCategoryButtons[I]->SetToolTipText(FText::FromString(I==CreatorPage?TEXT("Current category"):TEXT("Open category")));
 }
 if(CreatorPageTitle)CreatorPageTitle->SetText(FText::FromString(FString::Printf(TEXT("%d / %d  %s"),CreatorPage+1,MoonfallCreatorPages::Count,MoonfallCreatorPages::Names[CreatorPage])));
 if(bResetScroll&&CreatorPageScroll)CreatorPageScroll->ScrollToStart();
}
void UMoonfallCharacterCreationWidget::SelectCreatorPage(int32 Page){
 if(bReviewPending)return;
 CreatorPage=Page;RefreshCreatorPage(true);
}
void UMoonfallCharacterCreationWidget::HandlePreviousCreatorPage(){
 SelectCreatorPage(MoonfallCreatorPages::Step(CreatorPage,-1,true));
}
void UMoonfallCharacterCreationWidget::HandleNextCreatorPage(){
 SelectCreatorPage(MoonfallCreatorPages::Step(CreatorPage,1,true));
}

void UMoonfallCharacterCreationWidget::HandleCreatorCategory(FName Id){
 const int32 Page=MoonfallCreatorPages::Resolve(Id);
 if(Page!=INDEX_NONE)SelectCreatorPage(Page);
}
