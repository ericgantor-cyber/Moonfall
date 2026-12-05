#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonfallDragonFoodSource.generated.h"
class UStaticMeshComponent;
UCLASS()
class MOONFALLUNREAL_API AMoonfallDragonFoodSource : public AActor {
 GENERATED_BODY()
public:
 AMoonfallDragonFoodSource();
 void ConfigureFood(int32 FoodKind);
private:
 UPROPERTY(VisibleAnywhere, Category="Dragon Food")
 TObjectPtr<UStaticMeshComponent> FoodMesh;
};
