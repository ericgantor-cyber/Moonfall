#include "MoonfallGrottoTreasure.h"
#include "MoonfallOceanPickupPolicy.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/GuardValue.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AMoonfallGrottoTreasure::AMoonfallGrottoTreasure()
{
    PrimaryActorTick.bCanEverTick = false;
    PickupZone = CreateDefaultSubobject<USphereComponent>(TEXT("PickupZone"));
    SetRootComponent(PickupZone);
    PickupZone->InitSphereRadius(180.f);
    PickupZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    PickupZone->SetCollisionObjectType(ECC_WorldDynamic);
    PickupZone->SetCollisionResponseToAllChannels(ECR_Ignore);
    PickupZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    PickupZone->SetGenerateOverlapEvents(true);
    ChestMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestMesh"));
    ChestMesh->SetupAttachment(PickupZone);
    ChestMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ChestMesh->SetCanEverAffectNavigation(false);
    ChestMesh->SetGenerateOverlapEvents(false);
    PickupZone->SetCanEverAffectNavigation(false);
    ChestMesh->SetRelativeScale3D(FVector(0.9f, 0.6f, 0.5f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) ChestMesh->SetStaticMesh(Cube.Object);
}

bool AMoonfallGrottoTreasure::TryClaim(AMoonfallHeroPawn* Hero, bool bManual)
{
    if (bResolvingClaim || bResourceDepleted || !HasAuthority() || IsActorBeingDestroyed() || !GetWorld()
        || GetWorld()->IsPaused() || !GetActorEnableCollision() || !IsValid(PickupZone)
        || !PickupZone->IsQueryCollisionEnabled() || !IsValid(Hero)
        || Hero->IsActorBeingDestroyed() || !Hero->HasAuthority()
        || Hero->GetWorld() != GetWorld() || UGameplayStatics::GetPlayerPawn(this,0)!=Hero
        || !Hero->IsPlayerControlled() || !FMath::IsFinite(GetWorld()->GetTimeSeconds())
        || !FMath::IsFinite(Hero->Health)
        || Hero->Health <= 0.f
        || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
        || Hero->bCharacterStatsOpen || Hero->bSpellBookOpen || Hero->bQuestLogOpen
        || Hero->bResidentContextOpen || Hero->bTalentWebOpen || Hero->FocusedResident.IsValid())
        return false;
    TGuardValue<bool> ClaimGuard(bResolvingClaim,true);
    auto* Mode = GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
    if (!IsValid(Mode)) return false;
    const auto* Movement=Hero->GetCharacterMovement();
    // Cached presentation state cannot authorize a claim after leaving native swimming.
    if (!IsValid(Movement) || !Movement->IsSwimming() || !Hero->bWaterSwimming) return false;
    if (ResourceIndex == -1) {
        if (GrottoIndex<0 || GrottoIndex>=6) return false;
    } else if (!MoonfallOceanGathering::CanCollect(ResourceIndex,true,false,bManual)) return false;
    const FVector Start = Hero->GetActorLocation();
    const FVector End = GetActorLocation();
    if (Start.ContainsNaN() || End.ContainsNaN()
        || !MoonfallOceanPickupPolicy::WithinReach(FVector::DistSquared(Start, End))) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallGrottoTreasureSight), false);
    Params.AddIgnoredActor(Hero);
    Params.AddIgnoredActor(this);
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) return false;
    if (ResourceIndex == -1) {
        if (!Mode->ClaimGrotto(GrottoIndex)) return false;
        if(IsValid(this)&&!IsActorBeingDestroyed())Destroy();
        return true;
    }
    const int32 ClaimedResource=ResourceIndex;
    if (!Mode->CollectOceanResource(ClaimedResource)) return false;
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
    // Publish the depleted identity before disabling collision, which can
    // synchronously dispatch overlap callbacks.
    bResourceDepleted=true;
    DepletedResourceIndex=ClaimedResource;
    SetActorEnableCollision(false);
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
    SetActorHiddenInGame(true);
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
    if(IsValid(Mode)&&!Mode->IsActorBeingDestroyed()&&Mode->GetWorld()==GetWorld())
        ScheduleResourceRestore(Mode->GetOceanResourceCooldown(DepletedResourceIndex));
    return true;
}

void AMoonfallGrottoTreasure::ScheduleResourceRestore(float Remaining)
{
    if (!GetWorld() || IsActorBeingDestroyed() || !bResourceDepleted) return;
    GetWorld()->GetTimerManager().SetTimer(ResourceRestoreTimer,this,
        &AMoonfallGrottoTreasure::RestoreResource,
        MoonfallOceanPickupPolicy::RetryDelay(Remaining),false);
}

void AMoonfallGrottoTreasure::RestoreResource()
{
    if (!HasAuthority() || IsActorBeingDestroyed() || !bResourceDepleted || !GetWorld()) return;
    TGuardValue<bool> RestoreGuard(bResolvingClaim,true);
    auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
    if (!IsValid(Mode) || !MoonfallOceanGathering::IsResource(DepletedResourceIndex)
        || DepletedResourceIndex!=ResourceIndex) return;
    const float Remaining=Mode->GetOceanResourceCooldown(DepletedResourceIndex);
    // An invalid clock or cooldown never makes a depleted node available.
    if (!MoonfallOceanPickupPolicy::CanRestore(GetWorld()->GetTimeSeconds(),Remaining)) {
        ScheduleResourceRestore(Remaining);
        return;
    }
    bResourceDepleted=false;
    DepletedResourceIndex=INDEX_NONE;
    SetActorHiddenInGame(false);
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
    SetActorEnableCollision(true);
}

void AMoonfallGrottoTreasure::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(ResourceRestoreTimer);
    Super::EndPlay(EndPlayReason);
}
