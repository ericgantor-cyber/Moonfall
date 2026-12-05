#include "MoonfallDragonFoodSource.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AMoonfallDragonFoodSource::AMoonfallDragonFoodSource(){
 PrimaryActorTick.bCanEverTick=false;
 FoodMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FoodCache"));
 SetRootComponent(FoodMesh);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 if(Mesh.Succeeded())FoodMesh->SetStaticMesh(Mesh.Object);
 FoodMesh->SetRelativeScale3D(FVector(.45f,.3f,.25f));
 FoodMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 FoodMesh->SetGenerateOverlapEvents(false);
 Tags.AddUnique(FName(TEXT("MoonfallDragonFood")));
}
void AMoonfallDragonFoodSource::ConfigureFood(int32 FoodKind){
 if(!HasAuthority())return;
 Tags.Remove(FName(TEXT("MoonfallFoodFish")));
 Tags.Remove(FName(TEXT("MoonfallFoodEssence")));
 if(FoodKind==1)Tags.AddUnique(FName(TEXT("MoonfallFoodFish")));
 if(FoodKind==2)Tags.AddUnique(FName(TEXT("MoonfallFoodEssence")));
}

void AMoonfallDragonFoodSource::ConfigureProvision(int32 Diet,bool bShared){
 if(!HasAuthority()||Diet<0||Diet>4)return;
 ProvisionDiet=Diet;
 Tags.Remove(FName(TEXT("MoonfallDragonFood")));
 Tags.Remove(FName(TEXT("MoonfallFoodFish")));
 Tags.Remove(FName(TEXT("MoonfallFoodEssence")));
 Tags.AddUnique(FName(TEXT("MoonfallAIProvision")));
 if(bShared)Tags.AddUnique(FName(TEXT("MoonfallAISharedFood")));
 else Tags.Remove(FName(TEXT("MoonfallAISharedFood")));
 if(IsValid(FoodMesh))FoodMesh->SetRelativeScale3D(FVector(.25f,.2f,.15f));
}

void AMoonfallDragonFoodSource::ConfigureCarrion(){
 if(!HasAuthority())return;
 ConfigureProvision(1,true);
 Tags.AddUnique(FName(TEXT("MoonfallDragonFood")));
 Tags.AddUnique(FName(TEXT("MoonfallCarrion")));
 if(IsValid(FoodMesh))FoodMesh->SetRelativeScale3D(FVector(.45f,.3f,.15f));
}
