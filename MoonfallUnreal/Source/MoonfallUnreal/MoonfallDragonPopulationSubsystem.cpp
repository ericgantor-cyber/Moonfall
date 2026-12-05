#include "MoonfallDragonPopulationSubsystem.h"
#include "Engine/World.h"
FMoonfallDragonPopulationState* UMoonfallDragonPopulationSubsystem::GetState(UWorld* World) {
 if(!World||World->GetNetMode()==NM_Client)return nullptr;
 auto* Subsystem=World->GetSubsystem<UMoonfallDragonPopulationSubsystem>();
 return IsValid(Subsystem)?&Subsystem->State:nullptr;
}
void UMoonfallDragonPopulationSubsystem::Deinitialize() {
 State.Flush();
 Super::Deinitialize();
}
