#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "MoonfallAINutrition.h"
#include "MoonfallDragonFoodSource.h"

namespace MoonfallAIFoodSource {
inline void Release(AActor* Eater,TWeakObjectPtr<AActor>& Portion,bool& Generated){
 AActor* Source=Portion.Get();const bool bDestroy=Generated;
 Portion.Reset();Generated=false;
 if(IsValid(Source)&&!Source->IsActorBeingDestroyed()&&Source->GetOwner()==Eater){
  if(bDestroy)Source->Destroy();else Source->SetOwner(nullptr);
 }
}
inline bool Reachable(AActor* Eater,AMoonfallDragonFoodSource* Source){
 if(!IsValid(Eater)||!Eater->GetWorld()||!IsValid(Source)||Source->IsActorBeingDestroyed()||Source->GetWorld()!=Eater->GetWorld())return false;
 const FVector Start=Eater->GetActorLocation(),End=Source->GetActorLocation();
 if(Start.ContainsNaN()||End.ContainsNaN())return false;
 const FVector Offset=End-Start;
 if(!MoonfallAINutrition::FoodReach(float(Offset.Size2D()),float(Offset.Z),true))return false;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallAIProvisionSight),false,Eater);
 Query.AddIgnoredActor(Source);
 FHitResult Hit;
 return !Eater->GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Query);
}
inline bool Prepare(AActor* Eater,MoonfallAINutrition::FState& State,const MoonfallAINutrition::FPlan& Plan,float Now,bool Safe,bool Physical,TWeakObjectPtr<AActor>& Portion,bool& Generated){
 if(!Safe||!IsValid(Eater)||!Eater->GetWorld()||!std::isfinite(Now)){
  Release(Eater,Portion,Generated);return false;
 }
 if(State.Eating){
  if(Portion.IsStale()||(Generated&&!Portion.IsValid())){Release(Eater,Portion,Generated);return false;}
  if(auto* Source=Cast<AMoonfallDragonFoodSource>(Portion.Get())){
   if(Source->GetOwner()!=Eater||!Reachable(Eater,Source)){Release(Eater,Portion,Generated);return false;}
  }
  return true;
 }
 Release(Eater,Portion,Generated);
 if(!Physical||State.Due<0.f||Now<State.Due)return true;
 const FVector Origin=Eater->GetActorLocation();
 if(Origin.ContainsNaN())return false;
 AMoonfallDragonFoodSource* Best=nullptr;double BestDistance=FMath::Square(120.0);
 for(TActorIterator<AMoonfallDragonFoodSource> It(Eater->GetWorld());It;++It){
  auto* Source=*It;
  if(!IsValid(Source)||Source->IsActorBeingDestroyed()||Source->GetOwner()||!Source->IsAIProvision()||
    !Source->ActorHasTag(FName(TEXT("MoonfallAISharedFood")))||
    !MoonfallAINutrition::AcceptsFood(Plan.Diet,static_cast<MoonfallAINutrition::EDiet>(Source->GetProvisionDiet())))continue;
  const double Distance=FVector::DistSquared2D(Origin,Source->GetActorLocation());
  if(Distance<=BestDistance&&Reachable(Eater,Source)){Best=Source;BestDistance=Distance;}
 }
 if(IsValid(Best)){Best->SetOwner(Eater);Portion=Best;return true;}
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallAIProvisionPlacement),false,Eater);
 for(int Index=0;Index<4;++Index){
  const float Angle=float(Index)*PI*.5f;
  const FVector Probe=Origin+FVector(FMath::Cos(Angle)*65.f,FMath::Sin(Angle)*65.f,0.f);
  FHitResult Floor;
  if(!Eater->GetWorld()->LineTraceSingleByChannel(Floor,Probe+FVector(0,0,80),Probe-FVector(0,0,160),ECC_Visibility,Query)||Floor.ImpactNormal.Z<.7f)continue;
  const FVector Position=Floor.ImpactPoint+FVector(0,0,20.f);
  if(!MoonfallAINutrition::FoodReach(float(FVector::Dist2D(Position,Origin)),float(Position.Z-Origin.Z),true))continue;
  FHitResult Blocked;
  if(Eater->GetWorld()->LineTraceSingleByChannel(Blocked,Origin,Position,ECC_Visibility,Query)||
     Eater->GetWorld()->OverlapBlockingTestByChannel(Position,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(15.f),Query))continue;
  FActorSpawnParameters Params;Params.Owner=Eater;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  if(auto* Source=Eater->GetWorld()->SpawnActor<AMoonfallDragonFoodSource>(Position,FRotator::ZeroRotator,Params)){
   Source->ConfigureProvision(static_cast<int32>(Plan.Diet),false);Source->SetLifeSpan(30.f);
   Portion=Source;Generated=true;return true;
  }
 }
 return true; // No safe placement: consume ordinary carried supplies.
}
inline bool Finish(AActor* Eater,MoonfallAINutrition::FState& State,float Now,TWeakObjectPtr<AActor>& Portion,bool& Generated){
 if(!Portion.IsValid()&&!Portion.IsStale()&&!Generated)return true;
 auto* Source=Cast<AMoonfallDragonFoodSource>(Portion.Get());
 const bool bConsumed=IsValid(Source)&&!Source->IsActorBeingDestroyed()&&Source->GetOwner()==Eater&&Reachable(Eater,Source)&&Source->Destroy();
 Release(Eater,Portion,Generated);
 if(!bConsumed){if(State.Meals>0u)--State.Meals;State.Due=Now+5.f;}
 return bConsumed;
}
}
