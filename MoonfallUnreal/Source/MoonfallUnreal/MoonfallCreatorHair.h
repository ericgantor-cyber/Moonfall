#pragma once
#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"

namespace MoonfallCreatorHair {
 constexpr int32 StyleCount=8;
 inline bool Valid(const TArray<int32>& Choices){
  return Choices.IsEmpty()||(Choices.Num()==2&&Choices[0]>=0&&Choices[0]<=StyleCount&&Choices[1]>=0&&Choices[1]<=StyleCount);
 }
 struct FPart { USkeletalMeshComponent* Component=nullptr; int32 Group=0; int32 Style=0; };
 // Only explicitly tagged, collision-free, directly attached cosmetic parts.
 inline bool Collect(AActor* Owner,USkeletalMeshComponent* Body,TArray<FPart>& Parts,int32 (&Masks)[2]){
  Parts.Reset();Masks[0]=Masks[1]=0;
  if(!IsInGameThread()||!IsValid(Owner)||!IsValid(Body)||Body->GetOwner()!=Owner)return false;
  const USkeletalMesh* Asset=Body->GetSkeletalMeshAsset();
  if(!IsValid(Asset)||!IsValid(Asset->GetSkeleton()))return false;
  TInlineComponentArray<USkeletalMeshComponent*> Components;
  Owner->GetComponents(Components);
  for(USkeletalMeshComponent* Part:Components){
   if(!IsValid(Part)||Part==Body)continue;
   int32 Group=-1,Style=0;
   for(int32 G=0;G<2;++G)for(int32 S=1;S<=StyleCount;++S){
    const FName Tag(*FString::Printf(TEXT("Moonfall.Custom%s.%d"),G==0?TEXT("Hair"):TEXT("FacialHair"),S));
    if(Part->ComponentHasTag(Tag)){if(Group!=-1)return false;Group=G;Style=S;}
   }
   if(Group<0)continue;
   const USkeletalMesh* PartAsset=Part->GetSkeletalMeshAsset();
   if(Parts.Num()>=32||Part->GetOwner()!=Owner||!Part->IsRegistered()||
      Part->GetAttachParent()!=Body||!Part->GetAttachChildren().IsEmpty()||
      Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Part->GetGenerateOverlapEvents()||
      Part->IsSimulatingPhysics()||!IsValid(PartAsset)||PartAsset->GetSkeleton()!=Asset->GetSkeleton())return false;
   Parts.Add({Part,Group,Style});Masks[Group]|=1<<Style;
  }
  for(int32 G=0;G<2;++G)if(Masks[G])Masks[G]|=1; // none
  return !Parts.IsEmpty();
 }
 inline bool Supports(const int32 (&Masks)[2],const TArray<int32>& Choices){
  if(!Valid(Choices)||Choices.IsEmpty())return false;
  for(int32 G=0;G<2;++G)if(Choices[G]!=0&&!(Masks[G]&(1<<Choices[G])))return false;
  return Masks[0]!=0||Masks[1]!=0;
 }
 inline void Apply(const TArray<FPart>& Parts,const TArray<int32>& Choices){
  for(const FPart& P:Parts)P.Component->SetVisibility(Choices[P.Group]==P.Style,false);
 }
}
