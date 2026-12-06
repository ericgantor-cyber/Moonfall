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
 // Personal and explicitly shared portions never masquerade as dragon caches.
 UFUNCTION(BlueprintCallable, Category="Moonfall|AI|Nutrition")
 void ConfigureProvision(int32 Diet,bool bShared);
 int32 GetProvisionDiet() const { return ProvisionDiet; }
 bool IsAIProvision() const { return ProvisionDiet>=0; }
 void ConfigureCarrion();
private:
 int32 ProvisionDiet=-1;
private:
 UPROPERTY(VisibleAnywhere, Category="Dragon Food")
 TObjectPtr<UStaticMeshComponent> FoodMesh;
};
