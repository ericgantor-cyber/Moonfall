#pragma once

#include "MoonfallHeroPawn.h"
#include "MoonfallCustomPlayerPawn.generated.h"

class USkeletalMesh;
class UBlendSpace1D;
class UAnimSequence;
class UAnimSingleNodeInstance;
class AController;
class APlayerController;
class UMoonfallCharacterCreationWidget;
class AMoonfallCharacterPreviewActor;

// Explicitly selected custom-character pawn. The existing default hero,
// authored roster characters, and original Z/Nyra assets stay unchanged.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallCustomPlayerPawn : public AMoonfallHeroPawn
{
 GENERATED_BODY()
public:
 AMoonfallCustomPlayerPawn();
 virtual void PossessedBy(AController* NewController) override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void UnPossessed() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 // Only the explicitly selected custom campaign uses this startup flow.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Creator")
 bool bOpenCreatorOnNewCampaign=true;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Creator")
 TSubclassOf<AMoonfallCharacterPreviewActor> CreatorPreviewClass;
 UFUNCTION(BlueprintCallable, Category="Moonfall|Custom Player|Creator")
 bool OpenNewCharacterCreator();
 virtual bool UsesCustomPlayerSaveSlot() const override { return true; }

 // Author a custom body with the four physique morphs and a compatible rig.
 // No asset is loaded automatically and no existing mesh is replaced.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player")
 TObjectPtr<USkeletalMesh> ConfiguredCustomBody;

 // Optional prototype playback: the authored mesh must already be playing
 // this exact asset in single-node mode. Never replaces an animation graph.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Pilot")
 TObjectPtr<UBlendSpace1D> ConfiguredPilotGroundBlendSpace;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Pilot")
 TObjectPtr<UAnimSequence> ConfiguredPilotFall;
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Pilot")
 TObjectPtr<UAnimSequence> ConfiguredPilotSwim;

 // Explicit prototype-only startup, never enabled by the native defaults.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Pilot")
 bool bAutoStartPilotLocomotion=false;
 // Only for the reviewed pilot body; authored character offsets are opt-out.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Pilot")
 bool bAlignPilotBodyToCapsule=false;
 // Class-default policy only; never switch save routes during possession.
 UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Moonfall|Custom Player|Pilot")
 bool bUsePilotTestSave=false;
 virtual bool UsesCustomPlayerPilotSaveSlot() const override { return bUsePilotTestSave; }
private:
 void CloseNewCharacterCreator();
 UFUNCTION() void HandleCreatorSaved(int32 SavedRaceId);
 bool bCreatorStartupAttempted=false;
 int32 CreatorStartupAttempts=0;
 double NextCreatorStartupAttempt=0.0;
 bool bCreatorOwnsPause=false;
 bool bCreatorPreviousCursor=false;
 UPROPERTY(Transient) TObjectPtr<UMoonfallCharacterCreationWidget> ActiveCreator;
 UPROPERTY(Transient) TObjectPtr<AMoonfallCharacterPreviewActor> ActiveCreatorPreview;
 TWeakObjectPtr<APlayerController> CreatorController;
 void TryStartPilotLocomotion();
 void AlignPilotBodyToCapsule();
 // Transient continuity for the isolated single-node pilot only.
 TWeakObjectPtr<UAnimSingleNodeInstance> PreviousPilotGroundInstance;
 TWeakObjectPtr<USkeletalMesh> PreviousPilotGroundBody;
 TWeakObjectPtr<UBlendSpace1D> PreviousPilotGroundAsset;
 float PreviousPilotGroundBlend=0.f;
};
