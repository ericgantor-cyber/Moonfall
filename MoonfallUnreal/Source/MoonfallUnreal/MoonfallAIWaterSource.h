#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PhysicsVolume.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "MoonfallAINutrition.h"

namespace MoonfallAIWaterSource {
inline bool Visible(AActor* Actor,const FVector& Bank){
 if(!IsValid(Actor)||!Actor->GetWorld()||Bank.ContainsNaN())return false;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallAIWaterSight),false,Actor);
 FHitResult Hit;
 return !Actor->GetWorld()->LineTraceSingleByChannel(Hit,Actor->GetActorLocation(),Bank,ECC_Visibility,Params);
}
inline bool BankStillValid(AActor* Source,const FVector& Bank){
 const auto* Volume=Cast<APhysicsVolume>(Source);
 if(!IsValid(Volume)||Volume->IsActorBeingDestroyed()||!Volume->bWaterVolume||Bank.ContainsNaN())return false;
 const FBox Box=Volume->GetComponentsBoundingBox(true);
 if(!Box.IsValid||Box.Min.ContainsNaN()||Box.Max.ContainsNaN())return false;
 const double X=FMath::Clamp(Bank.X,Box.Min.X,Box.Max.X);
 const double Y=FMath::Clamp(Bank.Y,Box.Min.Y,Box.Max.Y);
 const double Distance=FVector::Dist2D(Bank,FVector(X,Y,Bank.Z));
 return Distance>=30.0&&Distance<=100.0;
}
inline bool FindBank(AActor* Actor,const FVector& Home,float Radius,float Clearance,FVector& Out,APhysicsVolume*& Source){
 Source=nullptr;
 if(!IsValid(Actor)||!Actor->GetWorld()||Home.ContainsNaN()||!FMath::IsFinite(Radius)||Radius<=0.f||Radius>650.f)return false;
 const FVector Origin=Actor->GetActorLocation();
 if(Origin.ContainsNaN())return false;
 double Best=FMath::Square(double(Radius));
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallAIWaterBank),false,Actor);
 for(TActorIterator<APhysicsVolume> It(Actor->GetWorld());It;++It){
  auto* Volume=*It;
  if(!IsValid(Volume)||Volume->IsActorBeingDestroyed()||!Volume->bWaterVolume)continue;
  const FBox B=Volume->GetComponentsBoundingBox(true);
  if(!B.IsValid||B.Min.ContainsNaN()||B.Max.ContainsNaN()||B.GetSize().X<100.0||B.GetSize().Y<100.0)continue;
  const double X=FMath::Clamp(Origin.X,B.Min.X+30.0,B.Max.X-30.0);
  const double Y=FMath::Clamp(Origin.Y,B.Min.Y+30.0,B.Max.Y-30.0);
  const FVector Sites[]={FVector(B.Min.X-65.0,Y,B.Max.Z),FVector(B.Max.X+65.0,Y,B.Max.Z),FVector(X,B.Min.Y-65.0,B.Max.Z),FVector(X,B.Max.Y+65.0,B.Max.Z)};
  for(const FVector& Site:Sites){
   if(FVector::DistSquared2D(Site,Home)>FMath::Square(double(Radius))||FVector::DistSquared2D(Site,Origin)>Best)continue;
   FHitResult Floor;
   if(!Actor->GetWorld()->LineTraceSingleByChannel(Floor,Site+FVector(0,0,160),Site-FVector(0,0,70),ECC_Visibility,Params))continue;
   if(!MoonfallAINutrition::ValidBank(float(Floor.ImpactNormal.Z),float(Floor.ImpactPoint.Z),float(B.Max.Z)))continue;
   const FVector Candidate=Floor.ImpactPoint+FVector(0,0,Clearance);
   if(!BankStillValid(Volume,Candidate)||!Visible(Actor,Candidate))continue;
   if(Actor->GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(30.f),Params))continue;
   Best=FVector::DistSquared2D(Site,Origin);Out=Candidate;Source=Volume;
  }
 }
 return Source!=nullptr;
}
}
