#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MoonfallDragonHuntSave.generated.h"

UCLASS()
class MOONFALLUNREAL_API UMoonfallDragonHuntSave : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY() int32 Version=10;
 UPROPERTY() int64 Sequence=0;
 UPROPERTY() int32 Discovered=0;
 UPROPERTY() int32 Defeated=0;
 UPROPERTY() int32 Accepted=0;
 UPROPERTY() int32 Reported=0;
 UPROPERTY() int32 Investigated=0;
 UPROPERTY() int32 Crafted=0;
 // Keep old int32 property names for UE SaveGame deserialization.
 UPROPERTY() int64 Discovered64=0;
 UPROPERTY() int64 Defeated64=0;
 UPROPERTY() int64 Accepted64=0;
 UPROPERTY() int64 Reported64=0;
 UPROPERTY() int64 Investigated64=0;
 UPROPERTY() int64 Crafted64=0;
 UPROPERTY() int32 Equipped=-1;
 UPROPERTY() FString MapIdentity;
};
