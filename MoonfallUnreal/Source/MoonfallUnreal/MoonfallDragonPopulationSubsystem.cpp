#include "MoonfallDragonPopulationSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
FMoonfallDragonPopulationState* UMoonfallDragonPopulationSubsystem::GetState(UWorld* World) {
 if(!World||World->GetNetMode()==NM_Client)return nullptr;
 auto* Subsystem=World->GetSubsystem<UMoonfallDragonPopulationSubsystem>();
 return IsValid(Subsystem)?&Subsystem->State:nullptr;
}
void UMoonfallDragonPopulationSubsystem::Deinitialize() {
 State.Flush();
 Super::Deinitialize();
}

void UMoonfallDragonPopulationSubsystem::RegisterRoost(AActor* Owner,int32 Region,const FVector& Location,bool bRequiresHunt) {
 if(!IsValid(Owner)||Owner->IsActorBeingDestroyed()||!Owner->HasAuthority()||!Owner->GetWorld()||
    Region<0||Region>=MoonfallDragonPopulation::RegionCount||Location.ContainsNaN())return;
 auto* S=Owner->GetWorld()->GetSubsystem<UMoonfallDragonPopulationSubsystem>();
 if(!IsValid(S))return;
 auto& R=S->Roosts[Region];
 if(R.Owner.IsValid()&&R.Owner.Get()!=Owner)return;
 R.Owner=Owner;R.Location=Location;R.bRequiresHunt=bRequiresHunt;
}
bool UMoonfallDragonPopulationSubsystem::ResolveRoost(UWorld* World,int32 Region,FVector& Location,bool& bRequiresHunt){
 if(!World||World->GetNetMode()==NM_Client||Region<0||Region>=MoonfallDragonPopulation::RegionCount)return false;
 const auto* S=World->GetSubsystem<UMoonfallDragonPopulationSubsystem>();
 if(!IsValid(S)||!S->State.bLoaded||S->State.bBlocked||S->State.Defeats.Next(Region)<0)return false;
 const auto& R=S->Roosts[Region];
 if(!R.Owner.IsValid()||R.Owner->IsActorBeingDestroyed()||R.Owner->GetWorld()!=World||R.Location.ContainsNaN())return false;
 Location=R.Location;bRequiresHunt=R.bRequiresHunt;return true;
}
