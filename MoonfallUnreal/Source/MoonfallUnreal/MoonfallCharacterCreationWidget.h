#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "MoonfallRaceLibrary.h"
#include "MoonfallCreatorReview.h"
#include "MoonfallCharacterCreationWidget.generated.h"

class AMoonfallCharacterPreviewActor;
class UTextureRenderTarget2D;
class UHorizontalBox;
class USceneComponent;
class USpringArmComponent;
class UImage;
class UScrollBox;
class UTextBlock;
class UEditableTextBox;
class UTexture2D;
class UVerticalBox;

// A local, original Moonfall race tile. Its click event carries its race ID.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMoonfallRaceChoiceActivated, FName, RaceId);

UCLASS()
class MOONFALLUNREAL_API UMoonfallRaceChoiceButton : public UButton
{
 GENERATED_BODY()
public:
 UPROPERTY(BlueprintAssignable, Category="Moonfall|Character Creation")
 FMoonfallRaceChoiceActivated OnRaceActivated;

 void InitializeChoice(FName InRaceId);

private:
 UPROPERTY(Transient) FName ChoiceRaceId = NAME_None;
 UFUNCTION() void HandleChoiceClicked();
};

// World-of-Warcraft-inspired layout, using original Moonfall text and data:
// race list at left, prominent central preview, details and stats at right.
// The game supplies the optional preview texture; this class never replaces
// existing Z/Nyra images or introduces Warcraft assets or factions.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMoonfallRaceSelectionConfirmed, FName, RaceId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMoonfallGameplayAncestryConfirmed, int32, SavedRaceId);

class AMoonfallHeroPawn;

UCLASS(Blueprintable)
class MOONFALLUNREAL_API UMoonfallCharacterCreationWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 // Fired ONLY after the chosen gameplay ancestry was persisted by the
 // real hero. The legacy FName callback still identifies the creator variant.
 UPROPERTY(BlueprintAssignable, Category="Moonfall|Character Creation")
 FMoonfallRaceSelectionConfirmed OnRaceConfirmed;
 UPROPERTY(BlueprintAssignable, Category="Moonfall|Character Creation|Gameplay")
 FMoonfallGameplayAncestryConfirmed OnGameplayAncestryConfirmed;

 // Optional explicit binding for alternative player controllers/creation BPs.
 // NativeConstruct also finds the current possessed hero automatically.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation|Gameplay")
 void BindHeroForConfirmation(AMoonfallHeroPawn* Hero);

 // Present the creator in the full game viewport, not a floating panel.
 // The owning game retains responsibility for input mode and pause state.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool ShowFullscreenCreator();

 // Request the existing character image/model for this race. Owning game
 // decides whether to provide an original Moonfall portrait or preview.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Character Creation")
 void OnRacePreviewRequested(FName RaceId);

 // The owning Blueprint rotates/zooms its existing 3D preview actor or
 // SceneCapture. These events do not transform original sprites or art.
 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Character Creation|Mouse")
 void OnPreviewRotateRequested(float DeltaYaw);

 UFUNCTION(BlueprintImplementableEvent, Category="Moonfall|Character Creation|Mouse")
 void OnPreviewZoomRequested(float ZoomSteps);

 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 bool InitializeSelection(FName PreferredRaceId, float InBaseVitality,
                          float InBasePower, float InBaseSpeed);

 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation")
 void SetPreviewTexture(UTexture2D* ExistingMoonfallTexture);

 // Display the isolated Unreal 3D capture (never replace original art).
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation|Preview")
 void SetPreviewRenderTarget(UTextureRenderTarget2D* ExistingTarget);

 // One-call preview camera, rotation pivot and render target connection.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation|Preview")
 void BindPreviewActor(AMoonfallCharacterPreviewActor* PreviewActor);

 // Bind dedicated PREVIEW-ONLY scene components, never the live player hero.
 // When bound, dragging rotates the pivot and scrolling adjusts camera arm
 // distance directly; otherwise the existing Blueprint callbacks are used.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation|Mouse")
 void BindPreviewRig(USceneComponent* PreviewPivot, USpringArmComponent* PreviewArm);

 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Creation|Mouse")
 void ResetPreviewView();

 UFUNCTION(BlueprintPure, Category="Moonfall|Character Creation")
 FMoonfallRaceSelectionState GetSelectionState() const { return Selection; }

protected:
 virtual void NativeConstruct() override;
 virtual FReply NativeOnKeyDown(const FGeometry& InGeometry,
                                const FKeyEvent& InKeyEvent) override;
 virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry,
                                        const FPointerEvent& InMouseEvent) override;
 virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry,
                                      const FPointerEvent& InMouseEvent) override;
 virtual FReply NativeOnMouseMove(const FGeometry& InGeometry,
                                  const FPointerEvent& InMouseEvent) override;
 virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry,
                                   const FPointerEvent& InMouseEvent) override;
 virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

private:
 void BuildLayout();
 void RefreshCreatorPage(bool bResetScroll=false);
 void SelectCreatorPage(int32 Page);
 UFUNCTION() void HandlePreviousCreatorPage();
 UFUNCTION() void HandleNextCreatorPage();
 UFUNCTION() void HandleCreatorCategory(FName Id);
 UPROPERTY(Transient) TArray<TObjectPtr<UButton>> CreatorCategoryButtons;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> RaceListHeading;
 UPROPERTY(Transient) TObjectPtr<UVerticalBox> CreatorCategoryMenu;
 UPROPERTY(Transient) TObjectPtr<UScrollBox> CreatorCategoryScroll;
 int32 CreatorPage=0;
 UPROPERTY(Transient) TArray<TObjectPtr<UVerticalBox>> CreatorPages;
 UPROPERTY(Transient) TObjectPtr<UVerticalBox> CreatorPageNavigation;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> CreatorPageTitle;
 UPROPERTY(Transient) TObjectPtr<UScrollBox> CreatorPageScroll;
 void RefreshSelection();
 void RefreshBoundCustomPhysique();
 UFUNCTION() void HandleNextBodyPreview();
 UFUNCTION() void HandleResetBodyPreview();
 UFUNCTION() void HandleSculptChannel();
 UFUNCTION() void HandleSculptLess();
 UFUNCTION() void HandleSculptMore();
 void ChangeBodySculpt(int32 Delta);
 UFUNCTION() void HandleNextFaceFeature();
 UFUNCTION() void HandleFaceLess();
 UFUNCTION() void HandleFaceMore();
 UFUNCTION() void HandleResetFace();
 void ChangeFaceSculpt(int32 Delta);
 void RefreshFaceStatus(bool bApply);
 UFUNCTION() void HandleNextProportion();
 UFUNCTION() void HandleProportionLess();
 UFUNCTION() void HandleProportionMore();
 UFUNCTION() void HandleResetProportions();
 void ChangeProportion(int32 Delta);
 void RefreshProportionStatus(bool bApply);
 UFUNCTION() void HandleNextColorChannel();
 UFUNCTION() void HandleNextColor();
 UFUNCTION() void HandlePreviousColor();
 UFUNCTION() void HandleResetColors();
 void RefreshColorStatus(bool bApply);
 UFUNCTION() void HandleNextAnatomyFeature();
 UFUNCTION() void HandleAnatomyLess();
 UFUNCTION() void HandleAnatomyMore();
 UFUNCTION() void HandleResetAnatomy();
 void ChangeAnatomy(int32 Delta);
 void RefreshAnatomyStatus(bool bApply);
 void RefreshIdentity();
 UFUNCTION() void HandleSaveAppearanceDraft();
 UFUNCTION() void HandleCommitPlayerShape();
 UFUNCTION() void HandleCommitPlayerColors();
 UFUNCTION() void HandleCommitPhysiqueBaseline();
 UFUNCTION() void HandleNextHairStyle();
 UFUNCTION() void HandleNextFacialHairStyle();
 UFUNCTION() void HandleCommitHairStyles();
 void RefreshHairStyles(bool bApply);
 UPROPERTY(Transient) TObjectPtr<UTextBlock> GarmentFitStatus;
 UFUNCTION() void HandleNextMarkingChannel();
 UFUNCTION() void HandleNextMarkingStyle();
 UFUNCTION() void HandleCommitMarkings();
 UFUNCTION() void HandleClearMarkings();
 void RefreshMarkings(bool bApply);
 int32 MarkingChannel=0,MarkingMask=0;
 TArray<int32> MarkingChoices={0,0,0,0};
 UPROPERTY(Transient) TObjectPtr<UTextBlock> MarkingStatus;
 void CycleHairStyle(int32 Group);
 int32 HairChoices[2]={0,0};
 bool bHairPreviewEdited=false;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> HairStyleStatus;
 TArray<int32> BuildAppearanceDraft() const;
 UFUNCTION() void HandleRestoreAppearanceDraft();
 void RestoreAppearanceDraft();
 void RestoreCommittedAppearance();
 void LoadAppearanceValues(const TArray<int32>& D);
 void RefreshRestoredAppearance();
 UFUNCTION() void HandleRestoreCommittedAppearance();
 UPROPERTY(Transient) TObjectPtr<UTextBlock> AppearanceDraftStatus;
 UFUNCTION() void HandleNextBackground();
 UFUNCTION() void HandleSaveIdentity();
 int32 IdentityBackground=0;
 UPROPERTY(Transient) TObjectPtr<UEditableTextBox> GivenNameInput;
 UPROPERTY(Transient) TObjectPtr<UEditableTextBox> SurnameInput;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> BackgroundLabel;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> IdentityStatus;
 UPROPERTY(Transient) TObjectPtr<UVerticalBox> IdentityPanel;
 UFUNCTION() void HandleChestChoice();
 UFUNCTION() void HandleGroinChoice();
 int32 AnatomyChoices[2]={0,0};
 UPROPERTY(Transient) TObjectPtr<UTextBlock> AnatomyChoiceStatus;
 int32 AnatomyChannel=0;
 int32 AnatomyValues[3]={0,0,0};
 UPROPERTY(Transient) TObjectPtr<UTextBlock> AnatomyStatus;
 UPROPERTY(Transient) TObjectPtr<UVerticalBox> AnatomyPanel;
 void ChangeColor(int32 Delta);
 int32 ColorChannel=0;
 int32 ColorChoices[3]={0,0,0};
 int32 ColorMask=0;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> ColorStatus;
 int32 ProportionChannel=0;
 int32 ProportionValues[5]={0,0,0,0,0};
 UPROPERTY(Transient) TObjectPtr<UTextBlock> ProportionStatus;
 int32 FaceChannel=0;
 int32 FaceValues[6]={0,0,0,0,0,0};
 UPROPERTY(Transient) TObjectPtr<UTextBlock> FaceStatus;
 int32 SculptChannel=0;
 bool bCustomSculpt=false;
 int32 SculptValues[4]={0,0,0,0};
 UPROPERTY(Transient) TObjectPtr<UTextBlock> SculptStatus;
 int32 BodyPreviewPreset=0;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> BodyPreviewStatus;
 void RefreshRaceList();
 void AdvanceRace(bool bForward);
 void AdvanceFamily(bool bForward);
 void SelectRace(FName RaceId);
 bool IsOverPreview(const FVector2D& ScreenPosition) const;
 void RotatePreview(float DeltaYaw);
 void ZoomPreview(float ZoomSteps);

 UFUNCTION() void HandlePreviousRace();
 UFUNCTION() void HandleNextRace();
 UFUNCTION() void HandlePreviousFamily();
 UFUNCTION() void HandleNextFamily();
 UFUNCTION() void HandleRaceChoice(FName RaceId);
 UFUNCTION() void HandleConfirmRace();
 UFUNCTION() void HandleResetPreview();
 UFUNCTION() void HandleRotateLeft();
 UFUNCTION() void HandleRotateRight();
 UFUNCTION() void HandleZoomIn();
 UFUNCTION() void HandleZoomOut();
 UFUNCTION() void HandleCancelReview();
 void RefreshReviewState();
 MoonfallCreatorReview::FSnapshot CaptureReviewSnapshot() const;
 FString BuildReviewSummary() const;
 MoonfallCreatorReview::FSnapshot ReviewedSnapshot;
 TWeakObjectPtr<AMoonfallHeroPawn> ReviewedHero;
 UPROPERTY(Transient) TObjectPtr<UVerticalBox> ReviewPanel;
 UPROPERTY(Transient) TObjectPtr<UVerticalBox> EditPanel;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> ReviewSummary;
 bool bReviewPending=false;
 FName ReviewedRace=NAME_None;
 UPROPERTY(Transient) TObjectPtr<UButton> ConfirmButton;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> ConfirmLabel;
 UPROPERTY(Transient) TObjectPtr<UButton> CancelReviewButton;

 UPROPERTY(Transient) TObjectPtr<UScrollBox> RaceList;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> RaceTitle;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> FamilyTitle;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> StatDetails;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> ConfirmationStatus;
 TWeakObjectPtr<AMoonfallHeroPawn> ConfirmationHero;
 UPROPERTY(Transient) TObjectPtr<UTextBlock> PreviewCaption;
 UPROPERTY(Transient) TObjectPtr<UImage> PreviewImage;
 UPROPERTY(Transient) TObjectPtr<UTexture2D> PreviewTexture;
 UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> PreviewTarget;
 TWeakObjectPtr<AMoonfallCharacterPreviewActor> BoundPreviewActor;
 bool bDraggingPreview = false;
 // Keep the current list offset on selection changes, but reset for a new family.
 bool bRaceListInitialized = false;
 FName LastRenderedFamily = NAME_None;
 // Retain controls across selections so mouse/controller focus is not lost.
 UPROPERTY(Transient) TMap<FName, TObjectPtr<UTextBlock>> RaceChoiceLabels;
 TWeakObjectPtr<USceneComponent> PreviewRotationPivot;
 TWeakObjectPtr<USpringArmComponent> PreviewZoomArm;
 FRotator InitialPreviewRotation = FRotator::ZeroRotator;
 float InitialPreviewArmLength = 300.f;
 UPROPERTY(Transient) FMoonfallRaceSelectionState Selection;
 UPROPERTY(Transient) FName CurrentFamily = NAME_None;
 UPROPERTY(Transient) FName CurrentRaceId = NAME_None;
 UPROPERTY(Transient) float BaseVitality = 100.f;
 UPROPERTY(Transient) float BasePower = 10.f;
 UPROPERTY(Transient) float BaseSpeed = 1.f;
};
