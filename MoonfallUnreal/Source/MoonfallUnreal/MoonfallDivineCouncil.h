#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MoonfallCouncilPolicy.h"
#include "MoonfallDivineCouncil.generated.h"
class AMoonfallWorldNPC;
class AMoonfallHeroPawn;
class UTextRenderComponent;
UCLASS(Blueprintable)
class MOONFALLUNREAL_API AMoonfallDivineCouncil : public AActor {
 GENERATED_BODY()
public:
 AMoonfallDivineCouncil();
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 FText TalkToGod(const AMoonfallWorldNPC* Participant,const AMoonfallHeroPawn* Hero) const;
 UFUNCTION(BlueprintPure,Category="Moonfall|Divine Council") int32 GetRelationship(int32 First,int32 Second) const;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Moonfall|Divine Council") FText CurrentExchange;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Moonfall|Divine Council") FText CurrentStanding;
 // Canonical family status is read-only and cannot be overridden in Blueprints.
 UFUNCTION(BlueprintPure,Category="Moonfall|Divine Council|Relationships") FText GetPersonalBond(int32 First,int32 Second) const;
private:
 UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> CouncilText;
 UPROPERTY(Transient) TArray<TObjectPtr<AMoonfallWorldNPC>> Participants;
 FTimerHandle CouncilTimer;
 int32 LastHistory=0;
 int32 NextIndex=0, Round=0;
 void AdvanceCouncil();
};
