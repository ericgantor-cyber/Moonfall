#include "MoonfallIslandDragonRoost.h"
#include "MoonfallEnemy.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
namespace {
constexpr int IslandRegion=16;
const FVector RoostCenter(0,3400,0);
}
AMoonfallIslandDragonRoost::AMoonfallIslandDragonRoost(){
 PrimaryActorTick.bCanEverTick=false;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
 RoostFloors=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RoostFloors"));
 RoostFloors->SetupAttachment(GetRootComponent());
 RoostFloors->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 RoostFloors->SetCollisionResponseToAllChannels(ECR_Block);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(Cube.Succeeded())RoostFloors->SetStaticMesh(Cube.Object);
 EntranceSign=CreateDefaultSubobject<UTextRenderComponent>(TEXT("EntranceSign"));
 EntranceSign->SetupAttachment(GetRootComponent());
 EntranceSign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 EntranceSign->SetRelativeLocation(FVector(0,1600,200));
 EntranceSign->SetRelativeRotation(FRotator(0,-90,0));
 EntranceSign->SetWorldSize(42.f);
 EntranceSign->SetText(FText::FromString(TEXT("MOONWATCH DRAGON ROOST | 14 HUNTS")));
}
void AMoonfallIslandDragonRoost::OnConstruction(const FTransform& Transform){
 Super::OnConstruction(Transform);
 RoostFloors->ClearInstances();
 if(!RoostFloors->GetStaticMesh())return;
 // Origin is the northern edge of the dry island plateau, at its top surface.
 RoostFloors->AddInstance(FTransform(FRotator::ZeroRotator,FVector(0,1600,-20),FVector(8,34,.4f)));
 RoostFloors->AddInstance(FTransform(FRotator::ZeroRotator,RoostCenter-FVector(0,0,20),FVector(36,36,.4f)));
}
void AMoonfallIslandDragonRoost::BeginPlay(){
 Super::BeginPlay();
 if(!HasAuthority()||!GetWorld()||!GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()||
    UGameplayStatics::GetCurrentLevelName(this,true)!=TEXT("DeepWatersPreview")||
    RoostFloors->GetInstanceCount()!=2)return;
 for(TActorIterator<AMoonfallIslandDragonRoost> It(GetWorld());It;++It)
  if(*It!=this&&It->GetWorldTimerManager().IsTimerActive(It->EncounterTimer))return;
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared)return;
 Shared->Load(GetWorld());
 if(!Shared->bBlocked){
  UMoonfallDragonPopulationSubsystem::RegisterRoost(this,IslandRegion,GetActorTransform().TransformPosition(RoostCenter),false);
  GetWorldTimerManager().SetTimer(EncounterTimer,this,&AMoonfallIslandDragonRoost::UpdateEncounter,1.f,true);
 }
}
void AMoonfallIslandDragonRoost::EndPlay(const EEndPlayReason::Type Reason){
 if(GetWorld())GetWorldTimerManager().ClearTimer(EncounterTimer);
 if(auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld()))Shared->Flush();
 if(IsValid(ActiveDragon)&&!ActiveDragon->IsActorBeingDestroyed())ActiveDragon->Destroy();
 ActiveDragon=nullptr;
 Super::EndPlay(Reason);
}
void AMoonfallIslandDragonRoost::RecordDragonDefeat(AMoonfallEnemy* Enemy){
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared||!Shared->bLoaded)return;
 if(!HasAuthority()||!IsValid(Enemy)||Enemy!=ActiveDragon.Get()||Enemy->GetOwner()!=this||Enemy->Health>0.f)return;
 const auto D=MoonfallDragonPopulation::Get(Enemy->DragonPopulationId);
 if(D.Region==IslandRegion&&D.Species==Enemy->DragonProfileId&&Shared->Record(D.Id))bWaitForDeparture=true;
}
void AMoonfallIslandDragonRoost::UpdateEncounter(){
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared||!Shared->bLoaded)return;
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!Shared->Flush())return;
 auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!IsValid(Hero)||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f||Hero->bWaterSwimming||
    Hero->bInventoryOpen||Hero->bOptionsOpen||Hero->bAtlasOpen||Hero->bResidentContextOpen||
    Hero->bTalentWebOpen||Hero->bCharacterStatsOpen||Hero->bSpellBookOpen||Hero->bQuestLogOpen||
    Hero->bCharacterRacePageOpen||Hero->bCharacterRepPageOpen||Hero->bCharacterProfessionsPageOpen||
    Hero->FocusedResident.IsValid()||Hero->IsRecentlyInCombatForAmbientAI())return;
 const FVector Center=GetActorTransform().TransformPosition(RoostCenter);
 const float Distance=FVector::Dist2D(Center,Hero->GetActorLocation());
 if(!FMath::IsFinite(Distance)||FMath::Abs(Center.Z-Hero->GetActorLocation().Z)>250.f)return;
 if(bWaitForDeparture){if(Distance>2800.f)bWaitForDeparture=false;return;}
 if(IsValid(ActiveDragon)&&MoonfallDragonPopulation::CanRetire(Distance,ActiveDragon->Health,ActiveDragon->GetMaxHealthAtSpawn())){
  ActiveDragon->Destroy();ActiveDragon=nullptr;
 }
 if(IsValid(ActiveDragon)||Distance<1500.f||Distance>2400.f)return;
 const auto D=MoonfallDragonPopulation::Get(Shared->Defeats.Next(IslandRegion));
 if(D.Id<0)return;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallIslandDragonGround),false);
 Query.AddIgnoredActor(Hero);
 FHitResult Ground;
 if(!GetWorld()->LineTraceSingleByChannel(Ground,Center+FVector(0,0,300),Center-FVector(0,0,100),ECC_Visibility,Query)||
    Ground.GetComponent()!=RoostFloors.Get()||Ground.ImpactNormal.Z<.7f)return;
 const FVector Landing=Ground.ImpactPoint+FVector(0,0,100);
 if(GetWorld()->OverlapBlockingTestByChannel(Landing,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(75.f),Query))return;
 const FTransform Spawn(FRotator::ZeroRotator,Landing);
 auto* Enemy=GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(AMoonfallEnemy::StaticClass(),Spawn,this,nullptr,ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
 if(!IsValid(Enemy))return;
 Enemy->DragonProfileId=D.Species;
 Enemy->DragonPopulationId=D.Id;
 Enemy->EncounterLevelOverride=D.Level;
 Enemy->Tags.AddUnique(FName(TEXT("MoonfallPopulationDragon")));
 Enemy->FinishSpawning(Spawn);
 if(IsValid(Enemy))ActiveDragon=Enemy;
}
