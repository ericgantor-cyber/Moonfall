#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MoonfallCharacterPresentation.h"
#include "MoonfallCombatHUD.generated.h"
class AMoonfallHeroPawn;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class USkeletalMeshComponent;
class USkeletalMesh;
class UTexture2D;
class AMoonfallEnemy;
UCLASS()
class MOONFALLUNREAL_API AMoonfallCombatHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
 bool HandleCharacterPreviewPointer(const AMoonfallHeroPawn* Hero,float X,float Y,int32 Width,int32 Height);
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
 bool UpdateCharacterPreview(const AMoonfallHeroPawn* Hero);
 void ReleaseCharacterPreview();
 UTexture2D* ResolveDivineBossPortrait(const AMoonfallEnemy* Boss);
 // Cache both successful and missing lookups; no load attempt every frame.
 UPROPERTY(Transient) TMap<FName,TObjectPtr<UTexture2D>> DivinePortraitCache;
 UPROPERTY(Transient) USceneCaptureComponent2D* CharacterCapture=nullptr;
 UPROPERTY(Transient) UTextureRenderTarget2D* CharacterTarget=nullptr;
 TWeakObjectPtr<USkeletalMeshComponent> PreviewMesh;
 TWeakObjectPtr<USkeletalMesh> PreviewAsset;
 double NextCharacterCaptureAt=-1.0;
 uint64 PreviewLoadoutHash=0;
 MoonfallCharacterPresentation::View PortraitView{};
 bool bPortraitViewDirty=false;
 float DisplayHealth = -1.f;
 float DisplayMana = -1.f;
 float DisplayStamina = -1.f;
 float DisplayXP = -1.f;
 int32 LastShownLevel = -1;
 float LevelGlowUntil = 0.f;
 // Fixed-size presentation cache: no saved state or gameplay authority.
 bool bCurrencyLabelsCached=false;
 int64 CachedCurrencyCopper=0;
 int32 CachedCurrencySalvage=0;
 FString CachedCurrencyLabels[4];
 // Measure only when text, font, or viewport changes; layout still resolves live.
 bool bCurrencyMetricsCached=false;
 TWeakObjectPtr<class UFont> CachedCurrencyFont;
 FIntPoint CachedCurrencyViewport=FIntPoint::ZeroValue;
 FString CachedCurrencyPrefix;
 float CachedCurrencyWidths[5]={};
 float CachedCurrencyTextHeight=0.f;
 // Cache only the read-only selected-gear score, not the inventory itself.
 TWeakObjectPtr<const AMoonfallHeroPawn> CachedAdvisorHero;
 bool bAdvisorScoreCached = false;
 double AdvisorScoreUpdatedAt = -1.0;
 int32 CachedAdvisorCount = -1;
 int32 CachedAdvisorSelected = INDEX_NONE;
 int32 CachedAdvisorSelectedCode = 0;
 int32 CachedAdvisorWeapon = 0;
 int32 CachedAdvisorArmor = 0;
 int32 CachedAdvisorAccessory = 0;
 uint64 CachedAdvisorLoadoutHash = 0;
 uint32 CachedAdvisorInventoryRevision = 0;
 TArray<int32> CachedValidatedEquipmentCodes;
 int32 CachedAdvisorScore = 0;
 TWeakObjectPtr<const AMoonfallHeroPawn> CachedSetPreviewHero;
 uint64 CachedSetPreviewLoadout = 0;
 uint32 CachedSetPreviewRevision = 0;
 int32 CachedSetPreviewCode = 0;
 double SetPreviewUpdatedAt = -1.0;
 FString CachedSetPreviewLine;
 TWeakObjectPtr<const AMoonfallHeroPawn> CachedRingCopiesHero;
 TArray<int32> CachedRingCopiesSource,CachedRingCopiesLoadout;
 TMap<int32,int32> CachedWornRingCopies,CachedOwnedRingCopies;
};
