#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallCharacterPreviewActor.generated.h"

class USceneComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class AMoonfallHeroPawn;
class UMaterialInterface;
class UMaterialInstanceDynamic;

// Isolated 3D mannequin stage for the character creation menu.
// No model or image assets are created or modified by this actor.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallCharacterPreviewActor : public AActor
{
 GENERATED_BODY()
public:
 AMoonfallCharacterPreviewActor();

 UFUNCTION(BlueprintPure, Category="Moonfall|Character Preview")
 USceneComponent* GetPreviewPivot() const { return RotationPivot; }

 UFUNCTION(BlueprintPure, Category="Moonfall|Character Preview")
 USpringArmComponent* GetPreviewArm() const { return CameraArm; }

 UFUNCTION(BlueprintPure, Category="Moonfall|Character Preview")
 UTextureRenderTarget2D* GetPreviewRenderTarget() const { return PreviewRenderTarget; }

 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 void SetPreviewRenderTarget(UTextureRenderTarget2D* InRenderTarget);

 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 void RefreshPreview();
 bool PrepareCustomCreatorStage(AMoonfallHeroPawn* Hero);

 // Explicit custom preview only; does not assign or modify the original mesh.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool RefreshCustomPlayerPhysique(AMoonfallHeroPawn* Hero);
 // Presets affect only an explicitly tagged, compatible preview mesh.
 // Index zero restores the hero's earned physique; no save writes.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool PreviewPhysiquePreset(AMoonfallHeroPawn* Hero,int32 Preset);
 // Independent regional sculpting requires all four authored morphs.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool PreviewBodySculpt(AMoonfallHeroPawn* Hero,float Upper,float Core,float Legs,float Conditioning);
 // Opt-in cosmetic face morphs; return a bitmask of supported features.
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Preview")
 int32 GetFaceSculptMask(AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool PreviewFaceSculpt(AMoonfallHeroPawn* Hero,const TArray<float>& Values);
 // Authored signed morph pairs, preview-only, no capsule or movement changes.
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Preview")
 int32 GetProportionMask(AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool PreviewBodyProportions(AMoonfallHeroPawn* Hero,const TArray<float>& Values);
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 int32 PreviewColorPalette(AMoonfallHeroPawn* Hero,int32 Skin,int32 Eyes,int32 Hair);
 // Adult-only, clothed, explicitly authored fit preview. No live-body mutation.
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Preview")
 int32 GetAdultAnatomyMask(AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool PreviewAdultAnatomy(AMoonfallHeroPawn* Hero,const TArray<float>& Values);
 // Independent authored covered silhouette options: 0 default, 1 absent, 2 present.
 UFUNCTION(BlueprintPure, Category="Moonfall|Character Preview")
 int32 GetAdultAnatomyChoiceMask(AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool PreviewAdultAnatomyChoices(AMoonfallHeroPawn* Hero,int32 Chest,int32 Groin);
 int32 GetHairStyleMask(AMoonfallHeroPawn* Hero,int32 Group);
 bool PreviewHairStyles(AMoonfallHeroPawn* Hero,int32 Hair,int32 FacialHair);
 int32 PreviewMarkings(AMoonfallHeroPawn* Hero,const TArray<int32>& Choices);
private:
 bool bManualCreatorCamera=false;
 UPROPERTY(Transient) TMap<int32,TObjectPtr<UMaterialInterface>> PaletteSources;
 UPROPERTY(Transient) TMap<int32,TObjectPtr<UMaterialInstanceDynamic>> PaletteInstances;
public:

 // Explicit opt-in: a tagged empty custom preview may adopt the live custom
 // player's mesh. Never replace a pre-existing preview or original art.
 UFUNCTION(BlueprintCallable, Category="Moonfall|Character Preview")
 bool BindEmptyCustomPlayerBody(AMoonfallHeroPawn* Hero);

protected:
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Character Preview")
 TObjectPtr<USceneComponent> StageRoot;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Character Preview")
 TObjectPtr<USceneComponent> RotationPivot;

 // Attach Moonfall-approved original character meshes or Blueprint components.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Character Preview")
 TObjectPtr<USkeletalMeshComponent> CharacterMesh;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Character Preview")
 TObjectPtr<USpringArmComponent> CameraArm;

 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Character Preview")
 TObjectPtr<USceneCaptureComponent2D> Capture;

 UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moonfall|Character Preview")
 TObjectPtr<UTextureRenderTarget2D> PreviewRenderTarget;
};
