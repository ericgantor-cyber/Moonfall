#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoonfallCheckpointShrine.generated.h"

class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class AMoonfallHeroPawn;

// Discover once by approaching; the most recently discovered shrine becomes
// the persistent respawn point. The visual supports optional imported art.
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallCheckpointShrine : public AActor
{
 GENERATED_BODY()
public:
 AMoonfallCheckpointShrine();
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 virtual void OnConstruction(const FTransform& Transform) override;
 // Update the status label when a shrine is discovered. No per-frame Tick.
 void RefreshShrineDisplay(const AMoonfallHeroPawn* Hero);
 // Human-readable name shared by Atlas and in-world sign; ShrineId stays stable.
 FString GetMapDisplayName() const;
 // Called once when the hero finishes loading, including when a save teleports
 // them onto an already-present shrine (no fresh overlap event is guaranteed).
 void CheckHeroAtSpawn(AMoonfallHeroPawn* Hero);

 // Set a unique authored ID per shrine. Never derive save identity from actor names.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Shrine") FName ShrineId = NAME_None;
 // Optional authored name for the Atlas; discovery continues to use ShrineId.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Shrine") FText MapDisplayName;
 // Optional side ornament, never a second interaction or checkpoint.
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Moonfall|Shrine|Art") bool bShowEclipseAltar = false;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Shrine") USphereComponent* DiscoveryRange = nullptr;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Shrine") UStaticMeshComponent* ShrineBase = nullptr;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Shrine") UStaticMeshComponent* ShrineBeacon = nullptr;
 // Static, shadow-free light: discovered shrines stay visibly awakened in dark areas.
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Moonfall|Shrine") UPointLightComponent* ShrineLight = nullptr;

 // Raise the character center above the plinth/floor. TeleportTo performs
 // collision checks before the saved point is used.
 FVector GetRespawnLocation() const { return GetActorLocation() + FVector(0.f, 0.f, 130.f); }

private:
 UPROPERTY(VisibleAnywhere) USceneComponent* SceneRoot = nullptr;
 UPROPERTY(VisibleAnywhere) UTextRenderComponent* ShrineLabel = nullptr;
 UPROPERTY(VisibleAnywhere) UInstancedStaticMeshComponent* ShrineCrownArt = nullptr;
 UPROPERTY(VisibleAnywhere) UStaticMeshComponent* EclipseAltarArt = nullptr;
 void RefreshEclipseAltarArt();

 UFUNCTION()
 void OnDiscoveryOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                         UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                         bool bFromSweep, const FHitResult& SweepResult);
 UFUNCTION()
 void OnDiscoveryEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                            UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
 void TryDiscoverOrQueueRetry(AMoonfallHeroPawn* Hero);
 void RetryPendingDiscovery();
 TWeakObjectPtr<AMoonfallHeroPawn> PendingDiscoveryHero;
 FTimerHandle DiscoveryRetryTimer;
 FTimerHandle ShrineAnimationTimer;
 TWeakObjectPtr<AMoonfallHeroPawn> ShrineAnimationHero;
 double ShrineAnimationStartedAt=-1.0;
 void BeginShrineAnimation(AMoonfallHeroPawn* Hero);
 void AnimateShrine();
 void StopShrineAnimation();
 int32 DiscoveryRetryAttempts = 0;
};
