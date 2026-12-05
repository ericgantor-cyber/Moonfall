#include "MoonfallGrottoTreasure.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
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
    ChestMesh->SetRelativeScale3D(FVector(0.9f, 0.6f, 0.5f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) ChestMesh->SetStaticMesh(Cube.Object);
    LidHinge=CreateDefaultSubobject<USceneComponent>(TEXT("LidHinge"));
    LidHinge->SetupAttachment(PickupZone);
    LidHinge->SetRelativeLocation(FVector(0,-30,25));
    ChestLid=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestLid"));
    ChestLid->SetupAttachment(LidHinge);
    ChestLid->SetRelativeLocation(FVector(0,30,5));
    ChestLid->SetRelativeScale3D(FVector(.92,.62,.10));
    ChestLid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ChestLid->SetGenerateOverlapEvents(false);
    ChestLid->SetCanEverAffectNavigation(false);
    if(Cube.Succeeded())ChestLid->SetStaticMesh(Cube.Object);
    ChestLid->SetHiddenInGame(true);
}

void AMoonfallGrottoTreasure::BeginPlay()
{
    Super::BeginPlay();
    if(IsValid(ChestLid))ChestLid->SetHiddenInGame(ResourceIndex!=-1);
}
void AMoonfallGrottoTreasure::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(GetWorld())GetWorldTimerManager().ClearTimer(OpenTimer);
    Super::EndPlay(EndPlayReason);
}
void AMoonfallGrottoTreasure::AnimateChestOpen()
{
    const auto* Hero=OpeningHero.Get();
    if(!GetWorld()||IsActorBeingDestroyed())return;
    const double Age=GetWorld()->GetTimeSeconds()-OpenStartedAt;
    if(!IsValid(Hero)||Hero->bReduceMotion||!FMath::IsFinite(Age)||Age<0.0||Age>=.9){
        GetWorldTimerManager().ClearTimer(OpenTimer);Destroy();return;
    }
    const double T=FMath::Clamp(Age/.55,0.0,1.0);
    if(IsValid(LidHinge))LidHinge->SetRelativeRotation(FRotator(0,0,-100.0*T*T*(3.0-2.0*T)));
}

bool AMoonfallGrottoTreasure::TryClaim(AMoonfallHeroPawn* Hero, bool bManual)
{
    if (bResourceDepleted || !HasAuthority() || IsActorBeingDestroyed() || !GetWorld() || !IsValid(Hero)
        || Hero->GetWorld() != GetWorld() || !FMath::IsFinite(Hero->Health)
        || Hero->Health <= 0.f
        || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
        || Hero->bCharacterStatsOpen || Hero->bSpellBookOpen || Hero->bQuestLogOpen
        || Hero->bResidentContextOpen || Hero->bTalentWebOpen || Hero->FocusedResident.IsValid())
        return false;
    auto* Mode = GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
    if (!IsValid(Mode)) return false;
    const auto* Movement=Hero->GetCharacterMovement();
    if (ResourceIndex == -1) {
        if (!Hero->bWaterSwimming) return false;
    } else if (!MoonfallOceanGathering::CanCollect(ResourceIndex,Hero->bWaterSwimming,
        IsValid(Movement)&&Movement->IsMovingOnGround(),bManual)) return false;
    const FVector Start = Hero->GetActorLocation();
    const FVector End = GetActorLocation();
    if (Start.ContainsNaN() || End.ContainsNaN()
        || FVector::DistSquared(Start, End) > FMath::Square(250.f)) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallGrottoTreasureSight), false);
    Params.AddIgnoredActor(Hero);
    Params.AddIgnoredActor(this);
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) return false;
    if (ResourceIndex == -1) {
        if (!Mode->ClaimGrotto(GrottoIndex)) return false;
        if(IsActorBeingDestroyed())return true;
        bResourceDepleted=true;
        SetActorEnableCollision(false);
        if(GetNetMode()!=NM_DedicatedServer&&IsValid(Hero)&&Hero->IsLocallyControlled()&&!Hero->bReduceMotion&&IsValid(LidHinge)){
            OpeningHero=Hero;OpenStartedAt=GetWorld()->GetTimeSeconds();
            if(FMath::IsFinite(OpenStartedAt)){
                GetWorldTimerManager().SetTimer(OpenTimer,this,&AMoonfallGrottoTreasure::AnimateChestOpen,1.f/30.f,true);
                return true;
            }
        }
        Destroy();
        return true;
    }
    if (!Mode->CollectOceanResource(ResourceIndex)) return false;
    bResourceDepleted=true;
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
    FTimerHandle RespawnHandle;
    GetWorld()->GetTimerManager().SetTimer(RespawnHandle,this,&AMoonfallGrottoTreasure::RestoreResource,
        FMath::Max(0.01f,Mode->GetOceanResourceCooldown(ResourceIndex)),false);
    return true;
}

void AMoonfallGrottoTreasure::RestoreResource()
{
    if (!HasAuthority() || IsActorBeingDestroyed() || !bResourceDepleted) return;
    auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>():nullptr;
    if(!IsValid(Mode)) return;
    const float Remaining=Mode->GetOceanResourceCooldown(ResourceIndex);
    if(Remaining>0.f) {
        FTimerHandle Retry;
        GetWorld()->GetTimerManager().SetTimer(Retry,this,&AMoonfallGrottoTreasure::RestoreResource,FMath::Max(.01f,Remaining),false);
        return;
    }
    bResourceDepleted=false;
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
}
