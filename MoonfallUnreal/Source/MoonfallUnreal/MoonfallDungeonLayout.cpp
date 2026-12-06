#include "MoonfallDungeonLayout.h"
#include "MoonfallRoadLandmarks.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallEnemy.h"
#include "MoonfallPackTactics.h"
#include "MoonfallGroundLoot.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/RandomStream.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/PackageName.h"
#include "MoonfallOptionalArt.h"

namespace {
// Stable side selection independent of the chamber and loot RNG streams.
constexpr float CacheSide(int Zone,int Dungeon){return (Zone+Dungeon)%2==0?1.f:-1.f;}
constexpr float CacheDepth(bool Alcove){return Alcove?530.f:300.f;}
// Maximum wall extent is 650, leaving 50 units between adjacent expanded lanes.
static_assert(2*650.f<1350.f);
static_assert(CacheSide(0,0)==1.f&&CacheSide(0,1)==-1.f);
 // One rare captain at most, replacing the last existing elite in group 2.
 constexpr bool RareCaptainEligible(int Zone,int Group,int Member,int Size,int Roll){
  return Zone>=2&&Zone<6&&Group==2&&Size>=5&&Size<=11&&Member==Size-1&&Roll>=0&&Roll<20;
 }
 static_assert(RareCaptainEligible(2,2,4,5,19)&&!RareCaptainEligible(2,2,4,5,20)
    &&!RareCaptainEligible(1,2,4,5,0)&&!RareCaptainEligible(2,1,4,5,0)
    &&!RareCaptainEligible(5,2,3,5,0)&&!RareCaptainEligible(5,2,11,12,0));
}

AMoonfallDungeonLayout::AMoonfallDungeonLayout()
{
 PrimaryActorTick.bCanEverTick = false;
 USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("DungeonRoot"));
 SetRootComponent(Root);
 Floors = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonFloors"));
 Floors->SetupAttachment(Root);
 Walls = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonWalls"));
 Walls->SetupAttachment(Root);
 HazardPlates = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonHazardPlates"));
 HazardPlates->SetupAttachment(Root);
 HazardPlates->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 HazardPlates->SetGenerateOverlapEvents(false);
 HazardPlates->SetCanEverAffectNavigation(false);
 WallCrownArt = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonWallCrownArt"));
 WallCrownArt->SetupAttachment(Root);
 WallCrownArt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 WallCrownArt->SetCollisionResponseToAllChannels(ECR_Ignore);
 WallCrownArt->SetGenerateOverlapEvents(false);
 WallCrownArt->SetCastShadow(false);
 WallCrownArt->SetCanEverAffectNavigation(false);
 WallCrownArt->SetCullDistances(8000, 12000);

 // Imported decor never replaces blocking geometry or hazard indicators.
 ChamberCrystalArt=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonCrystalArt"));
 BossTotemArt=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonBossTotemArt"));
 TreasureUrnArt=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonTreasureUrnArt"));
 ShrineFocusArt=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonShrineFocusArt"));
 for(auto* Art:{ChamberCrystalArt,BossTotemArt,TreasureUrnArt,ShrineFocusArt}){
  Art->SetupAttachment(Root);
  Art->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Art->SetCollisionResponseToAllChannels(ECR_Ignore);
  Art->SetGenerateOverlapEvents(false);
  Art->SetCanEverAffectNavigation(false);
  Art->SetCastShadow(false);
  Art->SetCullDistances(6000,10000);
 }
 if(MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_CavernCrystalCluster"));})){
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Crystals(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_CavernCrystalCluster.SM_MF_CavernCrystalCluster"));
  if(Crystals.Succeeded())ChamberCrystalArt->SetStaticMesh(Crystals.Get());
 }
 if(MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_BossTotem"));})){
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Totem(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_BossTotem.SM_MF_BossTotem"));
  if(Totem.Succeeded())BossTotemArt->SetStaticMesh(Totem.Get());
 }
 if(MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_RelicUrn"));})){
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Urn(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_RelicUrn.SM_MF_RelicUrn"));
  if(Urn.Succeeded())TreasureUrnArt->SetStaticMesh(Urn.Get());
 }
 if(MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_RitualFocus"));})){
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Focus(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_RitualFocus.SM_MF_RitualFocus"));
  if(Focus.Succeeded())ShrineFocusArt->SetStaticMesh(Focus.Get());
 }
 // Visual-only instanced-mesh distance fade. Distant chambers do not need
 // rendering from the arena or neighboring zones. Keep collision intact:
 // actors, traps, loot and world traversal are never disabled by culling.
 Floors->SetCullDistances(24000, 34000);
 Walls->SetCullDistances(18000, 28000);
 HazardPlates->SetCullDistances(12000, 22000);
 CachePlateVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CachePlateVisual"));
 CachePlateVisual->SetupAttachment(Root);
 CachePlateVisual->SetMobility(EComponentMobility::Movable);
 CachePlateVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CachePlateVisual->SetGenerateOverlapEvents(false);
 CachePlateVisual->SetCanEverAffectNavigation(false);
 CachePlateVisual->SetHiddenInGame(true);
 ReturnShortcutMarker=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReturnShortcutMarker"));
 ReturnShortcutMarker->SetupAttachment(Root);
 ReturnShortcutMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 ReturnShortcutMarker->SetCollisionResponseToAllChannels(ECR_Ignore);
 ReturnShortcutMarker->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 ReturnShortcutMarker->SetGenerateOverlapEvents(false);
 ReturnShortcutMarker->SetCanEverAffectNavigation(false);
 ReturnShortcutMarker->SetHiddenInGame(true);
 CacheStoneDoor=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CacheStoneDoor"));
 CacheStoneDoor->SetupAttachment(Root);
 CacheStoneDoor->SetMobility(EComponentMobility::Movable);
 CacheStoneDoor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CacheStoneDoor->SetCollisionResponseToAllChannels(ECR_Block);
 CacheStoneDoor->SetGenerateOverlapEvents(false);
 CacheStoneDoor->SetCanEverAffectNavigation(false);
 CacheStoneDoor->SetHiddenInGame(true);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if (Cube.Succeeded()) {
  Floors->SetStaticMesh(Cube.Object);
  Walls->SetStaticMesh(Cube.Object);
  HazardPlates->SetStaticMesh(Cube.Object);
  WallCrownArt->SetStaticMesh(Cube.Object);
  CacheStoneDoor->SetStaticMesh(Cube.Object);
  ReturnShortcutMarker->SetStaticMesh(Cube.Object);
  CachePlateVisual->SetStaticMesh(Cube.Object);
 }
 // Instanced geometry supports physical collision without one actor per tile.
 Floors->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 Floors->SetCollisionResponseToAllChannels(ECR_Block);
 Walls->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 Walls->SetCollisionResponseToAllChannels(ECR_Block);

 HazardTriggerA = CreateDefaultSubobject<UBoxComponent>(TEXT("HazardTriggerA"));
 HazardTriggerB = CreateDefaultSubobject<UBoxComponent>(TEXT("HazardTriggerB"));
 HazardTriggerC = CreateDefaultSubobject<UBoxComponent>(TEXT("HazardTriggerC"));
 UBoxComponent* HazardTriggers[] = {HazardTriggerA, HazardTriggerB, HazardTriggerC};
 for (UBoxComponent* Trigger : HazardTriggers) {
  Trigger->SetupAttachment(Root);
  Trigger->InitBoxExtent(FVector(90.f, 90.f, 110.f));
  Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
  Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
  Trigger->SetGenerateOverlapEvents(true);
  Trigger->SetCanEverAffectNavigation(false);
 }

 HiddenCacheTrigger=CreateDefaultSubobject<UBoxComponent>(TEXT("HiddenCacheTrigger"));
 HiddenCacheTrigger->SetupAttachment(Root);
 HiddenCacheTrigger->InitBoxExtent(FVector(65.f,45.f,110.f));
 HiddenCacheTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 HiddenCacheTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
 HiddenCacheTrigger->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
 HiddenCacheTrigger->SetGenerateOverlapEvents(false);
 HiddenCacheTrigger->SetCanEverAffectNavigation(false);
 CacheSealTrigger=CreateDefaultSubobject<UBoxComponent>(TEXT("CacheSealTrigger"));
 CacheSealTrigger->SetupAttachment(Root);
 CacheSealTrigger->InitBoxExtent(FVector(65.f,55.f,110.f));
 CacheSealTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CacheSealTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
 CacheSealTrigger->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
 CacheSealTrigger->SetGenerateOverlapEvents(false);
 CacheSealTrigger->SetCanEverAffectNavigation(false);
 CacheRuneTrigger=CreateDefaultSubobject<UBoxComponent>(TEXT("CacheRuneTrigger"));
 CacheRuneTrigger->SetupAttachment(Root);
 CacheRuneTrigger->InitBoxExtent(FVector(65.f,55.f,110.f));
 CacheRuneTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CacheRuneTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
 CacheRuneTrigger->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
 CacheRuneTrigger->SetGenerateOverlapEvents(false);
 CacheRuneTrigger->SetCanEverAffectNavigation(false);
 CacheEchoRuneTrigger=CreateDefaultSubobject<UBoxComponent>(TEXT("CacheEchoRuneTrigger"));
 CacheEchoRuneTrigger->SetupAttachment(Root);
 CacheEchoRuneTrigger->InitBoxExtent(FVector(50.f,45.f,110.f));
 CacheEchoRuneTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CacheEchoRuneTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
 CacheEchoRuneTrigger->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
 CacheEchoRuneTrigger->SetGenerateOverlapEvents(false);
 CacheEchoRuneTrigger->SetCanEverAffectNavigation(false);
 CachePlateTrigger=CreateDefaultSubobject<UBoxComponent>(TEXT("CachePlateTrigger"));
 CachePlateTrigger->SetupAttachment(Root);
 CachePlateTrigger->InitBoxExtent(FVector(60.f,55.f,12.f));
 CachePlateTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CachePlateTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
 CachePlateTrigger->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
 CachePlateTrigger->SetGenerateOverlapEvents(false);
 CachePlateTrigger->SetCanEverAffectNavigation(false);
 CacheDoorApproach=CreateDefaultSubobject<UBoxComponent>(TEXT("CacheDoorApproach"));
 CacheDoorApproach->SetupAttachment(Root);
 CacheDoorApproach->InitBoxExtent(FVector(100.f,45.f,110.f));
 CacheDoorApproach->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CacheDoorApproach->SetCollisionResponseToAllChannels(ECR_Ignore);
 CacheDoorApproach->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
 CacheDoorApproach->SetGenerateOverlapEvents(false);
 CacheDoorApproach->SetCanEverAffectNavigation(false);

 EntranceTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("EntranceTrigger"));
 EntranceTrigger->SetupAttachment(Root);
 EntranceTrigger->InitBoxExtent(FVector(260.f, 240.f, 160.f));
 EntranceTrigger->SetRelativeLocation(FVector::ZeroVector);
 EntranceTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 EntranceTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
 EntranceTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
 EntranceTrigger->SetGenerateOverlapEvents(true);
 EntranceTrigger->SetCanEverAffectNavigation(false);

 FinalChamberTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("FinalChamberTrigger"));
 FinalChamberTrigger->SetupAttachment(Root);
 FinalChamberTrigger->InitBoxExtent(FVector(260.f, 240.f, 160.f));
 FinalChamberTrigger->SetRelativeLocation(
   FVector((ChamberCount - 1) * ChamberLength, 0.f, 150.f));
 FinalChamberTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 FinalChamberTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
 FinalChamberTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
 FinalChamberTrigger->SetGenerateOverlapEvents(true);
 FinalChamberTrigger->SetCanEverAffectNavigation(false);
 // Twelve interior room triggers, never entrance or final boss. Component
 // indices correspond to chamber 1..12 and do not Tick.
 for (int32 Chamber = 1; Chamber < ChamberCount - 1; ++Chamber) {
  UBoxComponent* Trigger = CreateDefaultSubobject<UBoxComponent>(
    FName(*FString::Printf(TEXT("ChamberTrigger_%02d"), Chamber)));
  Trigger->SetupAttachment(Root);
  Trigger->InitBoxExtent(FVector(220.f, 165.f, 140.f));
  Trigger->SetRelativeLocation(FVector(Chamber * ChamberLength, 0.f, 145.f));
  Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
  Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
  Trigger->SetGenerateOverlapEvents(true);
  Trigger->SetCanEverAffectNavigation(false);
  ChamberTriggers.Add(Trigger);
 }
}

int32 AMoonfallDungeonLayout::GetEffectiveLayoutSeed() const
{
 return LayoutSeed != 0 ? LayoutSeed
   : 1337 + FMath::Clamp(ZoneIndex, 0, 5) * 101
     + FMath::Clamp(DungeonIndex, 0, 4) * 37;
}

void AMoonfallDungeonLayout::BuildHazardChambers(int32 OutChambers[3]) const
{
 if (!bRandomizeChambers) {
  OutChambers[0] = 3; OutChambers[1] = 7; OutChambers[2] = 11;
  return;
 }
 // Unbiased partial Fisher-Yates of the twelve interior rooms.
 FRandomStream Stream(GetEffectiveLayoutSeed());
 int32 Candidates[12];
 for (int32 Index = 0; Index < 12; ++Index) Candidates[Index] = Index + 1;
 for (int32 Index = 0; Index < 3; ++Index) {
  const int32 Choice = Stream.RandRange(Index, 11);
  Swap(Candidates[Index], Candidates[Choice]);
  OutChambers[Index] = Candidates[Index];
 }
}

int32 AMoonfallDungeonLayout::GetChamberType(int32 ChamberIndex) const
{
 if (ChamberIndex < 0 || ChamberIndex >= ChamberCount) return INDEX_NONE;
 if (ChamberIndex == 0) return 0;
 if (ChamberIndex == ChamberCount - 1) return 6;
 int32 Hazards[3];
 BuildHazardChambers(Hazards);
 for (const int32 Hazard : Hazards)
  if (Hazard == ChamberIndex) return 5;
 if (!bRandomizeChambers) return 1 + ((ChamberIndex - 1) % 4);
 // Independent per-room roll: a new archetype does not re-seed hazards.
 FRandomStream RoomRandom(GetEffectiveLayoutSeed() ^ (ChamberIndex * 7919 + 0x41CD));
 return RoomRandom.RandRange(1, 4);
}

int32 AMoonfallDungeonLayout::GetRandomizedHazardChamber(int32 HazardIndex) const
{
 if (HazardIndex < 0 || HazardIndex >= 3) return INDEX_NONE;
 int32 Chambers[3];
 BuildHazardChambers(Chambers);
 return Chambers[HazardIndex];
}

int32 AMoonfallDungeonLayout::FindHiddenCacheChamber() const
{
 if(ZoneIndex<0||ZoneIndex>=6||DungeonIndex<0||DungeonIndex>=5)return INDEX_NONE;
 for(int32 Chamber=1;Chamber<ChamberCount-1;++Chamber)
  if(GetChamberType(Chamber)==4)return Chamber;
 return INDEX_NONE;
}

void AMoonfallDungeonLayout::OnConstruction(const FTransform& Transform)
{
 Super::OnConstruction(Transform);
 Floors->ClearInstances();
 Walls->ClearInstances();
 HazardPlates->ClearInstances();
 WallCrownArt->ClearInstances();

 ChamberCrystalArt->ClearInstances();
 BossTotemArt->ClearInstances();
 TreasureUrnArt->ClearInstances();
 ShrineFocusArt->ClearInstances();
 // A bounded overhead ornament fits entirely within the 40 cm side-wall
 // footprint. It cannot intrude into a hazard plate or chamber center.
 const auto AddWallOrnaments=[&](UInstancedStaticMeshComponent* Art,float X,float OnlySide=0.f){
  if(!IsValid(Art)||!IsValid(Art->GetStaticMesh())||ZoneIndex<0||ZoneIndex>=6)return;
  const FBox Bounds=Art->GetStaticMesh()->GetBoundingBox();
  const FVector Size=Bounds.GetSize();
  const double Span=Size.GetMax();
  if(!Bounds.IsValid||Bounds.Min.ContainsNaN()||Bounds.Max.ContainsNaN()
     ||Size.ContainsNaN()||Size.GetMin()<=0.1f||!FMath::IsFinite(Span)||Span>=100000.f)return;
  const FVector Scale(60.f/Size.X,32.f/Size.Y,65.f/Size.Z);
  const FVector Center=Bounds.GetCenter();
  for(float Side:{-1.f,1.f}){
   if(OnlySide!=0.f&&OnlySide!=Side)continue;
   const FVector Location(X+160.f-Center.X*Scale.X,Side*ChamberWidth*0.5f-Center.Y*Scale.Y,
       300.f-Bounds.Min.Z*Scale.Z);
   Art->AddInstance(FTransform(FRotator::ZeroRotator,Location,Scale));
  }
 };
 ChamberCrystalArt->PreAllocateInstancesMemory(2*(ChamberCount-2));
 BossTotemArt->PreAllocateInstancesMemory(2);
 TreasureUrnArt->PreAllocateInstancesMemory(2*(ChamberCount-2));
 ShrineFocusArt->PreAllocateInstancesMemory(2*(ChamberCount-2));
 // Collect the original transforms in bounded arrays, then submit one
 // instance batch per component rather than per-piece render/nav updates.
 TArray<FTransform> FloorBatch,WallBatch,HazardBatch,CrownBatch;
 FloorBatch.Reserve(ChamberCount+1);
 WallBatch.Reserve(6 * ChamberCount + 2 * (ChamberCount - 1) + 7);
 HazardBatch.Reserve(3);
 if (bEnableWallCrownArt && WallCrownArt->GetStaticMesh() && ZoneIndex>=0 && ZoneIndex<6)
  CrownBatch.Reserve(2 * ChamberCount);
 const int32 CacheChamber=FindHiddenCacheChamber();
 int32 HazardChambers[3];
 BuildHazardChambers(HazardChambers);
 FRandomStream LayoutRandom(GetEffectiveLayoutSeed() ^ 0x5A17);
 UBoxComponent* HazardTriggers[] = {HazardTriggerA, HazardTriggerB, HazardTriggerC};
 for (int32 Index = 0; Index < 3; ++Index) {
  const int32 Chamber = HazardChambers[Index];
  // Center 315, radius 90: closest point 225, outside the +/-180 center path.
  const float Side = LayoutRandom.RandRange(0, 1) == 0 ? -315.f : 315.f;
  HazardTriggers[Index]->SetRelativeLocation(
    FVector(Chamber * ChamberLength, Side, 105.f));
  HazardBatch.Add(FTransform(FRotator::ZeroRotator,
    FVector(Chamber * ChamberLength, Side, 8.f),
    FVector(1.8f, 1.8f, 0.1f)));
 }
 // All fourteen chambers share a continuous floor and central door opening.
 for (int32 Chamber = 0; Chamber < ChamberCount; ++Chamber) {
  const float X = Chamber * ChamberLength;
  if(Chamber==ChamberCount-1)AddWallOrnaments(BossTotemArt,X);
  else if(Chamber>0 && Chamber%2==0)AddWallOrnaments(ChamberCrystalArt,X);
  // Use the existing independent room-type calculation; no additional
  // draws from LayoutRandom and no changes to actual reward or shrine logic.
  const int32 RoomType=GetChamberType(Chamber);
  // A subtle wall-side urn clue; the central passage remains unchanged.
  if(Chamber==CacheChamber)AddWallOrnaments(TreasureUrnArt,X+(bEnableCacheAlcove?-120.f:80.f),CacheSide(ZoneIndex,DungeonIndex));
  // A contrasting ritual focus marks the seal on the opposite side.
  if(bEnableCacheAlcove&&Chamber==CacheChamber){
   AddWallOrnaments(ShrineFocusArt,X-160.f,-CacheSide(ZoneIndex,DungeonIndex));
   AddWallOrnaments(ChamberCrystalArt,X-400.f,CacheSide(ZoneIndex,DungeonIndex));
   if(ZoneIndex>=4)AddWallOrnaments(ChamberCrystalArt,X-400.f,-CacheSide(ZoneIndex,DungeonIndex));
  }
  if(RoomType==2)AddWallOrnaments(TreasureUrnArt,X-320.f);
  else if(RoomType==3)AddWallOrnaments(ShrineFocusArt,X-320.f);
  FloorBatch.Add(FTransform(FRotator::ZeroRotator,
    FVector(X, 0.f, -20.f),
    FVector(ChamberLength / 100.f, ChamberWidth / 100.f, 0.4f)));
  for (const float Side : {-1.f, 1.f}) {
   // Two small regional ornaments per chamber, on top of the outer wall.
   // Never change room RNG, collision, hazard readability or central routes.
   if (bEnableWallCrownArt && WallCrownArt->GetStaticMesh()
       && ZoneIndex>=0 && ZoneIndex<6) {
    const auto& Art=MoonfallRoadLandmarks::ArtProfiles[ZoneIndex];
    const float CrownScale=Art.CrownWidth*0.24f;
    CrownBatch.Add(FTransform(FRotator(0.f,Art.CrownYaw,0.f),
      FVector(X,Side*ChamberWidth*0.5f,300.f+Art.CrownHeight*50.f),
      FVector(CrownScale,CrownScale,Art.CrownHeight)));
   }
   if(bEnableCacheAlcove&&Chamber==CacheChamber&&Side==CacheSide(ZoneIndex,DungeonIndex)){
    // The original wall is split around a 320-wide entrance. Add a
    // continuous floor and three enclosing walls; no main-route changes.
    FloorBatch.Add(FTransform(FRotator::ZeroRotator,FVector(X+240.f,Side*530.f,-20.f),FVector(4.f,2.f,0.4f)));
    WallBatch.Add(FTransform(FRotator::ZeroRotator,FVector(X-260.f,Side*450.f,150.f),FVector(6.8f,0.4f,3.f)));
    WallBatch.Add(FTransform(FRotator::ZeroRotator,FVector(X+500.f,Side*450.f,150.f),FVector(2.f,0.4f,3.f)));
    for(const float Edge:{60.f,420.f})
     WallBatch.Add(FTransform(FRotator::ZeroRotator,FVector(X+Edge,Side*540.f,150.f),FVector(0.4f,1.8f,3.f)));
    WallBatch.Add(FTransform(FRotator::ZeroRotator,FVector(X+240.f,Side*630.f,150.f),FVector(4.f,0.4f,3.f)));
    WallBatch.Add(FTransform(FRotator::ZeroRotator,FVector(X+240.f,Side*450.f,270.f),FVector(3.2f,0.4f,0.6f)));
   }else{
    WallBatch.Add(FTransform(FRotator::ZeroRotator,
     FVector(X, Side * ChamberWidth * 0.5f, 150.f),
     FVector(ChamberLength / 100.f, 0.4f, 3.f)));
   }
   // Seeded variation affects only wall-side pillars, never the center route.
   const float OffsetJitter = bRandomizeChambers ? LayoutRandom.FRandRange(-55.f, 55.f) : 0.f;
   for (const float Offset : {-420.f, 420.f})
    WallBatch.Add(FTransform(FRotator::ZeroRotator,
      FVector(X + Offset + OffsetJitter, Side * 335.f, 150.f), FVector(0.7f, 0.7f, 3.f)));
  }
 }
 // Dividers leave a 360-unit center path without teleporting between rooms.
 for (int32 Chamber = 1; Chamber < ChamberCount; ++Chamber) {
  const float X = (Chamber - 0.5f) * ChamberLength;
  for (const float Side : {-1.f, 1.f})
   WallBatch.Add(FTransform(FRotator::ZeroRotator,
     FVector(X, Side * 315.f, 150.f), FVector(0.4f, 2.7f, 3.f)));
 }
 WallBatch.Add(FTransform(FRotator::ZeroRotator,
   FVector((ChamberCount - 0.5f) * ChamberLength, 0.f, 150.f),
   FVector(0.4f, ChamberWidth / 100.f, 3.f)));
 // Local-space transforms, no returned index array. Floors/walls still
 // notify navigation; the nonblocking visual components do not.
 Floors->AddInstances(FloorBatch,false,false,true);
 Walls->AddInstances(WallBatch,false,false,true);
 HazardPlates->AddInstances(HazardBatch,false,false,false);
 if(!CrownBatch.IsEmpty())WallCrownArt->AddInstances(CrownBatch,false,false,false);
}

void AMoonfallDungeonLayout::BeginPlay()
{
 Super::BeginPlay();
 if (ZoneIndex < 0 || ZoneIndex >= 6 || DungeonIndex < 0 || DungeonIndex >= 5) {
  EntranceTrigger->SetGenerateOverlapEvents(false);
  FinalChamberTrigger->SetGenerateOverlapEvents(false);
  for (UBoxComponent* Trigger : {HazardTriggerA, HazardTriggerB, HazardTriggerC})
   if (IsValid(Trigger)) Trigger->SetGenerateOverlapEvents(false);
  for (UBoxComponent* Trigger : ChamberTriggers)
   if (IsValid(Trigger)) Trigger->SetGenerateOverlapEvents(false);
  return;
 }
 if(bEnableCacheAlcove&&IsValid(ReturnShortcutMarker)&&IsValid(ReturnShortcutMarker->GetStaticMesh())){
  ReturnShortcutMarker->SetRelativeLocation(FVector((ChamberCount-1)*ChamberLength+240.f,0.f,90.f));
  ReturnShortcutMarker->SetRelativeScale3D(FVector(0.55f,0.55f,1.8f));
  ReturnShortcutMarker->SetHiddenInGame(false);
  ReturnShortcutMarker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 }
 HiddenCacheChamber=FindHiddenCacheChamber();
 if(IsValid(HiddenCacheTrigger)&&HiddenCacheChamber!=INDEX_NONE){
  HiddenCacheTrigger->SetRelativeLocation(FVector(HiddenCacheChamber*ChamberLength+240.f,CacheSide(ZoneIndex,DungeonIndex)*CacheDepth(bEnableCacheAlcove),110.f));
  HiddenCacheTrigger->OnComponentBeginOverlap.AddDynamic(this,&AMoonfallDungeonLayout::HandleHiddenCacheOverlap);
  HiddenCacheTrigger->SetGenerateOverlapEvents(true);
  HiddenCacheTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  if(bEnableCacheAlcove&&IsValid(CacheSealTrigger)){
   CacheSealTrigger->SetRelativeLocation(FVector(HiddenCacheChamber*ChamberLength,-CacheSide(ZoneIndex,DungeonIndex)*300.f,110.f));
   CacheSealTrigger->OnComponentBeginOverlap.AddDynamic(this,&AMoonfallDungeonLayout::HandleHiddenCacheOverlap);
   CacheSealTrigger->SetGenerateOverlapEvents(true);
   CacheSealTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   if(IsValid(CacheRuneTrigger)){
    CacheRuneTrigger->SetRelativeLocation(FVector(HiddenCacheChamber*ChamberLength-240.f,CacheSide(ZoneIndex,DungeonIndex)*300.f,110.f));
    CacheRuneTrigger->OnComponentBeginOverlap.AddDynamic(this,&AMoonfallDungeonLayout::HandleHiddenCacheOverlap);
    CacheRuneTrigger->SetGenerateOverlapEvents(true);
    CacheRuneTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   }
   if(ZoneIndex>=4&&IsValid(CacheEchoRuneTrigger)){
    CacheEchoRuneTrigger->SetRelativeLocation(FVector(HiddenCacheChamber*ChamberLength-240.f,-CacheSide(ZoneIndex,DungeonIndex)*300.f,110.f));
    CacheEchoRuneTrigger->OnComponentBeginOverlap.AddDynamic(this,&AMoonfallDungeonLayout::HandleHiddenCacheOverlap);
    bCacheEchoRuneRequired=true;
    CacheEchoRuneTrigger->SetGenerateOverlapEvents(true);
    CacheEchoRuneTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   }
   // Later provinces add a grounded pressure-plate step; missing optional
   // components must not make a puzzle impossible to complete.
   if(ZoneIndex>=3&&IsValid(CachePlateTrigger)&&IsValid(CachePlateVisual)&&IsValid(CachePlateVisual->GetStaticMesh())){
    const float X=HiddenCacheChamber*ChamberLength+240.f;
    const float Y=-CacheSide(ZoneIndex,DungeonIndex)*300.f;
    CachePlateVisual->SetRelativeLocation(FVector(X,Y,8.f));
    CachePlateVisual->SetRelativeScale3D(FVector(1.2f,1.1f,0.12f));
    CachePlateVisual->SetHiddenInGame(false);
    CachePlateTrigger->SetRelativeLocation(FVector(X,Y,12.f));
    CachePlateTrigger->OnComponentBeginOverlap.AddDynamic(this,&AMoonfallDungeonLayout::HandleHiddenCacheOverlap);
    bCachePlateRequired=true;
    CachePlateTrigger->SetGenerateOverlapEvents(true);
    CachePlateTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   }
   if(IsValid(CacheStoneDoor)&&IsValid(CacheDoorApproach)&&IsValid(CacheStoneDoor->GetStaticMesh())){
    const float X=HiddenCacheChamber*ChamberLength+240.f;
    const float Side=CacheSide(ZoneIndex,DungeonIndex);
    CacheStoneDoor->SetRelativeLocation(FVector(X,Side*450.f,120.f));
    CacheStoneDoor->SetRelativeScale3D(FVector(3.2f,0.36f,2.4f));
    CacheStoneDoor->SetHiddenInGame(false);
    CacheStoneDoor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CacheDoorApproach->SetRelativeLocation(FVector(X,Side*350.f,110.f));
    CacheDoorApproach->OnComponentBeginOverlap.AddDynamic(this,&AMoonfallDungeonLayout::HandleHiddenCacheOverlap);
    CacheDoorApproach->SetGenerateOverlapEvents(true);
    CacheDoorApproach->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   }
  }
 }
 EntranceTrigger->OnComponentBeginOverlap.AddDynamic(
   this, &AMoonfallDungeonLayout::HandleEntrance);
 FinalChamberTrigger->OnComponentBeginOverlap.AddDynamic(
   this, &AMoonfallDungeonLayout::HandleFinalChamber);
 for (UBoxComponent* Trigger : {HazardTriggerA, HazardTriggerB, HazardTriggerC})
  if (IsValid(Trigger))
   Trigger->OnComponentBeginOverlap.AddDynamic(
     this, &AMoonfallDungeonLayout::HandleHazardOverlap);
 for (UBoxComponent* Trigger : ChamberTriggers)
  if (IsValid(Trigger))
   Trigger->OnComponentBeginOverlap.AddDynamic(
     this, &AMoonfallDungeonLayout::HandleChamberOverlap);
}

int32 AMoonfallDungeonLayout::GetBonusGroupSize(int32 GroupIndex) const
{
 return bBonusEncounterActive && GroupIndex >= 0 && GroupIndex < 3
   ? BonusGroupSizes[GroupIndex] : 0;
}

int32 AMoonfallDungeonLayout::GetBonusGroupChamber(int32 GroupIndex) const
{
 return bBonusEncounterActive && GroupIndex >= 0 && GroupIndex < 3
   ? BonusGroupChambers[GroupIndex] : INDEX_NONE;
}

void AMoonfallDungeonLayout::PlanBonusEncounter()
{
 if (bBonusEncounterRolled) return;
 bBonusEncounterRolled = true;
 // Isolate the encounter roll from chamber RNG so treasure/elite outcomes
 // cannot be changed by bonus group planning.
 FRandomStream BonusRandom(GetEffectiveLayoutSeed() ^ 0x237B51);
 bBonusEncounterActive = BonusRandom.FRand() < 0.25f;
 if (bBonusEncounterActive) {
  for (int32 Group = 0; Group < 3; ++Group)
   BonusGroupSizes[Group] = BonusRandom.RandRange(5, 11);
  // Assign exactly three distinct interior targets without changing the
  // original chamber types, hazards, loot rolls, or boss encounter.
  // Prefer non-combat rooms so a bonus pack cannot collide with the
  // normal six-enemy chamber formation. Never replace hazards or bosses.
  // Every 14-chamber dungeon has twelve interior rooms, only three hazards.
  int32 Assigned = 0;
  // Shuffle eligible rooms with a separate seeded stream. Preserve chamber
  // generation and reward RNG, and prefer non-combat rooms before combat.
  FRandomStream PlacementRandom(GetEffectiveLayoutSeed() ^ 0x6D92F1);
  for (const int32 PreferredType : {4, 3, 2, 1}) {
   TArray<int32, TInlineAllocator<ChamberCount - 2>> Candidates;
   for (int32 Chamber = 1; Chamber < ChamberCount - 1; ++Chamber)
    if (GetChamberType(Chamber) == PreferredType) Candidates.Add(Chamber);
   for (int32 Index = 0; Index < Candidates.Num(); ++Index) {
    const int32 SwapWith = PlacementRandom.RandRange(Index, Candidates.Num() - 1);
    Candidates.Swap(Index, SwapWith);
   }
   for (const int32 Chamber : Candidates) {
    if (Assigned >= 3) break;
    BonusGroupChambers[Assigned++] = Chamber;
   }
   if (Assigned >= 3) break;
  }
  if (Assigned < 3) {
   // Fail closed rather than selecting a hazard or final boss chamber.
   bBonusEncounterActive = false;
   for (int32 Group = 0; Group < 3; ++Group) BonusGroupSizes[Group] = 0;
  }
 }
 // Planning never spawns an enemy or changes the existing chamber budget.
 OnBonusEncounterPlanned(bBonusEncounterActive,
   BonusGroupSizes[0], BonusGroupSizes[1], BonusGroupSizes[2]);
}

bool AMoonfallDungeonLayout::TrySpawnBonusGroup(
 AMoonfallHeroPawn* Hero, int32 ChamberIndex)
{
 if (!bBonusEncounterActive || !GetWorld() || !IsValid(Hero)
     || !Hero->IsPlayerControlled() || !FMath::IsFinite(Hero->Health)
     || Hero->Health <= 0.f || Hero->bOptionsOpen || Hero->bInventoryOpen
     || Hero->bAtlasOpen || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen)
  return false;
 int32 Group = INDEX_NONE;
 for (int32 Candidate = 0; Candidate < 3; ++Candidate) {
  if (BonusGroupChambers[Candidate] == ChamberIndex) {
   Group = Candidate;
   break;
  }
 }
 if (Group == INDEX_NONE) return false;
 const uint8 GroupBit = static_cast<uint8>(1u << Group);
 if ((SpawnedBonusGroupsMask & GroupBit) != 0u) return true;
 const int32 GroupSize = BonusGroupSizes[Group];
 const int32 Level = GetOrLockEncounterLevel(Hero);
 if (GroupSize < 5 || GroupSize > 11 || Level <= 0
     || ChamberIndex <= 0 || ChamberIndex >= ChamberCount - 1
     || GetChamberType(ChamberIndex) == 5) return false;

 UWorld* World = GetWorld();
 // Never add a bonus crowd during this dungeon's boss fight.
 // Other dungeons in the shared six-zone world remain independent.
 for (TActorIterator<AMoonfallEnemy> It(World); It; ++It) {
  if (IsValid(*It) && !It->IsActorBeingDestroyed()
      && It->GetOwner() == this && It->bBoss
      && FMath::IsFinite(It->Health) && It->Health > 0.f)
   return false;
 }
 // All legal bonus groups fit inline; no temporary heap allocation.
 TArray<AMoonfallEnemy*, TInlineAllocator<11>> GroupActors;
 FCollisionQueryParams CollisionParams(SCENE_QUERY_STAT(MoonfallDungeonBonusSpawn), false);
 // Keep dungeon walls and floors in collision checks, not ignored.
 bool bAllSpawned = true;
 // Two side lanes of up to six, all within the existing 1200 x 900
 // room. Never place a mob on the central doorway/overlap path (Y=0):
 // the entering hero otherwise blocks an entire pack on every retry.
 for (int32 Member = 0; Member < GroupSize; ++Member) {
  const int32 Column = Member / 2;
  const float X = (static_cast<float>(Column) - 2.5f) * 120.f;
  const float Y = (Member % 2 == 0) ? -240.f : 240.f;
  bool bSpawnedMember = false;
  // Bounded offsets stay inside the room's side lanes, away from Y=0.
  // Successful attempts stop immediately; never exceed GroupSize actors.
  for (int32 Attempt = 0; Attempt < 3; ++Attempt) {
   const float RetryX = Attempt == 0 ? 0.f : (Attempt == 1 ? 45.f : -45.f);
   const FVector Position = GetActorTransform().TransformPosition(
     FVector(ChamberIndex * ChamberLength + X + RetryX, Y, 110.f));
   if (World->OverlapBlockingTestByChannel(Position, FQuat::Identity,
         ECC_Pawn, FCollisionShape::MakeSphere(55.f), CollisionParams))
    continue;
   const FTransform SpawnTransform(GetActorRotation(), Position);
   AMoonfallEnemy* Enemy = World->SpawnActorDeferred<AMoonfallEnemy>(
     AMoonfallEnemy::StaticClass(), SpawnTransform, this, nullptr,
     ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
   if (!IsValid(Enemy)) continue;
   Enemy->bBoss = false;
   Enemy->bElite = Group > 0 && Member == GroupSize - 1;
   Enemy->EncounterLevelOverride = Level;
    Enemy->InitializeRegionalAffinity(ZoneIndex);
   Enemy->DungeonChamberIndex = ChamberIndex;
   Enemy->Health = Enemy->bElite ? 145.f : 75.f;
   Enemy->AttackDamage = Enemy->bElite ? 11.f : 7.f;
   // Independent seeded roll: retries do not reroll captains or disturb loot,
   // chamber plans, the existing pack size or global spawn budget.
   FRandomStream CaptainRandom(GetEffectiveLayoutSeed() ^ 0x4C17B3);
   if(Enemy->bElite&&RareCaptainEligible(ZoneIndex,Group,Member,GroupSize,CaptainRandom.RandRange(0,99))){
    Enemy->Health=175.f;
    Enemy->AttackDamage=13.f;
    Enemy->Tags.AddUnique(FName(TEXT("MoonfallDungeonRareCaptain")));
   }
   Enemy->Tags.AddUnique(FName(TEXT("MoonfallDungeonEncounter")));
   Enemy->Tags.AddUnique(FName(TEXT("MoonfallDungeonBonus")));
   const auto CombatRole=MoonfallPackTactics::RoleForEncounterSlot(Member,Enemy->bElite);
   if (MoonfallPackTactics::SupportSlot(Member,GroupSize,Enemy->bElite)){
    Enemy->Tags.AddUnique(FName(TEXT("MoonfallEnemyRole_Caster")));
    Enemy->Tags.AddUnique(FName(TEXT("MoonfallEnemyRole_Support")));
   } else if (CombatRole==MoonfallPackTactics::CombatRole::Scout)
    Enemy->Tags.AddUnique(FName(TEXT("DungeonScout")));
   else if (MoonfallPackTactics::IsCasterRole(CombatRole))
    Enemy->Tags.AddUnique(FName(TEXT("MoonfallEnemyRole_Caster")));
   else if (MoonfallPackTactics::IsRangedRole(CombatRole))
    Enemy->Tags.AddUnique(FName(TEXT("MoonfallEnemyRole_Ranged")));
   else if (CombatRole==MoonfallPackTactics::CombatRole::PackLeader)
    Enemy->Tags.AddUnique(FName(TEXT("DungeonPackLeader")));
   Enemy->FinishSpawning(SpawnTransform);
   // Deferred spawning can run Blueprint initialization that kills or rejects
   // this enemy. Never consume a bonus-pack slot for a dead/invalid actor.
   if (!IsValid(Enemy)) continue;
   if (Enemy->IsActorBeingDestroyed()
       || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {
    Enemy->Destroy();
    continue;
   }
   GroupActors.Add(Enemy);
   bSpawnedMember = true;
   break;
  }
  if (!bSpawnedMember) {
   bAllSpawned = false;
   break;
  }
 }
 // A later member's Blueprint initialization may invalidate an earlier
 // member. Revalidate the entire group before consuming its one-shot token.
 for (const AMoonfallEnemy* Member : GroupActors) {
  if (!IsValid(Member) || Member->IsActorBeingDestroyed() || Member->GetOwner() != this
      || !FMath::IsFinite(Member->Health) || Member->Health <= 0.f) {
   bAllSpawned = false;
   break;
  }
 }
 if (!bAllSpawned || GroupActors.Num() != GroupSize) {
  // A rejected member must never leave a partial 5..11 pack or consume
  // the one-shot token; re-entering this room can retry once space clears.
  for (AMoonfallEnemy* Enemy : GroupActors)
   if (IsValid(Enemy)) Enemy->Destroy();
  return false;
 }
 SpawnedBonusGroupsMask |= GroupBit;
 OnBonusGroupSpawned(Group, ChamberIndex, GroupSize);
 return true;
}

int32 AMoonfallDungeonLayout::GetOrLockEncounterLevel(const AMoonfallHeroPawn* Hero)
{
 if (LockedEncounterLevel <= 0 && IsValid(Hero) && Hero->IsPlayerControlled()
     && FMath::IsFinite(Hero->Health) && Hero->Health > 0.f) {
  const int32 MinLevel = FMath::Clamp(MinimumDungeonLevel, 1, 100);
  const int32 MaxLevel = FMath::Clamp(MaximumDungeonLevel, MinLevel, 100);
  LockedEncounterLevel = FMath::Clamp(Hero->Level, MinLevel, MaxLevel);
  PlanBonusEncounter();
 }
 return LockedEncounterLevel;
}

void AMoonfallDungeonLayout::HandleEntrance(
 UPrimitiveComponent* Overlapped, AActor* OtherActor,
 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
 const FHitResult& SweepResult)
{
 AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(OtherActor);
 if (!IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bAtlasOpen || Hero->bTalentWebOpen || Hero->bOptionsOpen
     || Hero->bInventoryOpen || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen) return;
 // First visit saves through the V8 ledger; later visits are already known.
 if (!Hero->HasDiscoveredDungeon(ZoneIndex, DungeonIndex)
     && !Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)) return;
 GetOrLockEncounterLevel(Hero);
}

void AMoonfallDungeonLayout::HandleFinalChamber(
 UPrimitiveComponent* Overlapped, AActor* OtherActor,
 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
 const FHitResult& SweepResult)
{
 AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(OtherActor);
 if (bFinalChamberNotified || !IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen) return;
 // Invalid/uninitialized save state does not permit a final-room event.
 if (!Hero->HasDiscoveredDungeon(ZoneIndex, DungeonIndex)
     && !Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)) return;
 // A failed spawn must not consume the final chamber event. Player can
 // retreat and retry when collision or the global population cap clears.
 if (!Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)
     && !StartFinalBossChamber(Hero)) return;
 bFinalChamberNotified = true;
 FinalChamberTrigger->SetGenerateOverlapEvents(false);
 OnFinalChamberEntered(Hero);
}

bool AMoonfallDungeonLayout::RestoreChamberVitals(AMoonfallHeroPawn* Hero, int32 ChamberIndex)
{
 if (!GetWorld() || IsActorBeingDestroyed() || !IsValid(Hero)
     || Hero->IsActorBeingDestroyed() || Hero->GetWorld() != GetWorld()
     || !Hero->IsPlayerControlled() || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen
     || ChamberIndex <= 0 || ChamberIndex >= ChamberCount - 1
     || GetChamberType(ChamberIndex) != 3
     || !FMath::IsFinite(ShrineManaRestore) || ShrineManaRestore < 0.f
     || !FMath::IsFinite(ShrineHealthRestore) || ShrineHealthRestore < 0.f
     || !FMath::IsFinite(Hero->MaxHealth) || Hero->MaxHealth < Hero->Health
     || !FMath::IsFinite(Hero->Mana) || !FMath::IsFinite(Hero->MaxMana)
     || Hero->MaxMana <= 0.f || Hero->Mana < 0.f || Hero->Mana > Hero->MaxMana) return false;
 // Use the live caps, including equipped gear, level and allocated talents.
 const double ManaGain = static_cast<double>(Hero->MaxMana)
     * (static_cast<double>(FMath::Clamp(ShrineManaRestore, 0.f, 100.f)) / 100.0);
 const double HealthGain = static_cast<double>(Hero->MaxHealth)
     * (static_cast<double>(FMath::Clamp(ShrineHealthRestore, 0.f, 100.f)) / 100.0);
 const double RestoredMana = static_cast<double>(Hero->Mana) + ManaGain;
 const double RestoredHealth = static_cast<double>(Hero->Health) + HealthGain;
 Hero->Mana = static_cast<float>(FMath::Clamp(RestoredMana, 0.0, static_cast<double>(Hero->MaxMana)));
 Hero->Health = static_cast<float>(FMath::Clamp(RestoredHealth, 0.0, static_cast<double>(Hero->MaxHealth)));
 return true;
}

void AMoonfallDungeonLayout::HandleChamberOverlap(
 UPrimitiveComponent* Overlapped, AActor* OtherActor,
 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
 const FHitResult& SweepResult)
{
 AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(OtherActor);
 // Normal rooms and final-room encounters must honor the same menu gate
 // already used for bonus packs. Do not consume the one-shot room bit.
 if (!IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen) return;
 // Require a durable entrance discovery before announcing room events.
 if (!Hero->HasDiscoveredDungeon(ZoneIndex, DungeonIndex)
     && !Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)) return;
 for (int32 Index = 0; Index < ChamberTriggers.Num(); ++Index) {
  if (ChamberTriggers[Index] != Overlapped) continue;
  const int32 ChamberIndex = Index + 1;
  const uint16 Bit = static_cast<uint16>(1u << ChamberIndex);
  // Bonus packs retry on re-entry, even after the primary room event.
  // On first entry, spawn the authored combat/treasure encounter BEFORE a
  // bonus pack: the bonus group must not occupy primary formation slots.
  if ((EnteredChambersMask & Bit) != 0u) {
   TrySpawnBonusGroup(Hero, ChamberIndex);
   return;
  }
  const int32 ChamberType = GetChamberType(ChamberIndex);
  // Failed primary spawns remain retryable with no bonus mob interference.
  if (ChamberType == 1 && !StartCombatChamber(Hero, ChamberIndex)) return;
  if (ChamberType == 2 && !SpawnTreasureChamber(Hero, ChamberIndex)) return;
  if (!IsValid(this) || IsActorBeingDestroyed() || !IsValid(Hero)
      || Hero->IsActorBeingDestroyed() || Hero->GetWorld() != GetWorld()) return;
  if (ChamberType == 3 && !RestoreChamberVitals(Hero, ChamberIndex)) return;
  EnteredChambersMask |= Bit;
  if (ChamberType == 3) {
   Hero->OnHealthChanged(Hero->Health, Hero->MaxHealth);
   if (!IsValid(this) || IsActorBeingDestroyed() || !IsValid(Hero)
       || Hero->IsActorBeingDestroyed() || Hero->GetWorld() != GetWorld()) return;
   OnShrineActivated(Hero, ChamberIndex);
  }
  if (!IsValid(this) || IsActorBeingDestroyed() || !IsValid(Hero)
      || Hero->IsActorBeingDestroyed() || Hero->GetWorld() != GetWorld()) return;
  OnChamberEntered(Hero, ChamberIndex, ChamberType);
  if (!IsValid(this) || IsActorBeingDestroyed() || !IsValid(Hero)
      || Hero->IsActorBeingDestroyed() || Hero->GetWorld() != GetWorld()) return;
  TrySpawnBonusGroup(Hero, ChamberIndex);
  return;
 }
}

void AMoonfallDungeonLayout::HandleHazardOverlap(
 UPrimitiveComponent* Overlapped, AActor* OtherActor,
 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
 const FHitResult& SweepResult)
{
 // Only the three bounded side traps may damage a living player.
 if (Overlapped != HazardTriggerA && Overlapped != HazardTriggerB
     && Overlapped != HazardTriggerC) return;
 AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(OtherActor);
 if (!IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen
     || !GetWorld() || !FMath::IsFinite(HazardDamage) || HazardDamage <= 0.f
     || !FMath::IsFinite(HazardCooldownSeconds)) return;
 // Never damage a player before their dungeon discovery is durably saved.
 if (!Hero->HasDiscoveredDungeon(ZoneIndex, DungeonIndex)
     && !Hero->DiscoverDungeonEntrance(ZoneIndex, DungeonIndex)) return;
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || Now < 0.f) return;
 // A corrupt cooldown or world-time reset must not disable the trap.
 const bool bClockRewound = FMath::IsFinite(LastHazardObservedTime)
   && LastHazardObservedTime >= 0.f && Now < LastHazardObservedTime;
 LastHazardObservedTime = Now;
 const float Remaining = NextHazardDamageAt - Now;
 if (!bClockRewound && FMath::IsFinite(Remaining)
     && Remaining > 0.f && Remaining <= 20.f) return;
 const float Next = Now + FMath::Clamp(HazardCooldownSeconds, 0.5f, 20.f);
 if (!FMath::IsFinite(Next) || Next <= Now) return;
 NextHazardDamageAt = Next;
 Hero->ApplyMoonfallDamage(FMath::Clamp(HazardDamage, 0.f, 100.f));
}

bool AMoonfallDungeonLayout::StartCombatChamber(AMoonfallHeroPawn* Hero, int32 ChamberIndex)
{
 if (!GetWorld() || !IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen
     || ChamberIndex <= 0 || ChamberIndex >= ChamberCount - 1
     || GetChamberType(ChamberIndex) != 1) return false;

 // Budget six enemies for each interior chamber, so earlier encounters do not
 // exhaust the dungeon budget before later rooms. Elites still spawn alone.
 const int32 MaxDungeonEncounterSpawns = (ChamberCount - 2) * 6;
 const int32 Remaining = FMath::Max(0, MaxDungeonEncounterSpawns - SpawnedEncounterCount);
 // An exhausted encounter budget is not a completed combat room.
 // Preserve the overlap retry path rather than consuming its one-shot bit.
 if (Remaining == 0) return false;
 // Encounter size is authored, not reduced by momentary frame rate.
 // Distant dungeon enemies already use lower-frequency AI simulation.
 FRandomStream EncounterRandom(
   GetEffectiveLayoutSeed() ^ (ChamberIndex * 19001 + 0x53A9));
 const bool bEliteEncounter = EncounterRandom.RandRange(0, 4) == 0;
 const int32 Requested = bEliteEncounter ? 1
   : EncounterRandom.RandRange(5, FMath::Clamp(EnemiesPerCombatChamber, 5, 6));
 // Never silently downgrade a regular 5-6-mob chamber to a smaller group.
 if (Remaining < Requested) return false;
 const int32 Count = Requested;
 const int32 EncounterLevel = GetOrLockEncounterLevel(Hero);
 if (EncounterLevel <= 0) return false;
 // The authored chamber limit is six, so rollback bookkeeping fits inline.
 TArray<AMoonfallEnemy*, TInlineAllocator<6>> SpawnedActors;
 int32 Spawned = 0;
 for (int32 Index = 0; Index < Count; ++Index) {
  // Two lanes of three enemies, spaced to fit within the chamber floor.
  const float Side = (Index % 2 == 0) ? -200.f : 200.f;
  const float OffsetX = (Index / 2 - 1) * 275.f
    + EncounterRandom.FRandRange(-40.f, 40.f);
  // Retry only slots blocked by collision, using bounded alternate points.
  // Keep the same seed, per-room target, and maximum total enemy count.
  for (int32 Attempt = 0; Attempt < 3; ++Attempt) {
   const float RetryX = Attempt == 0 ? 0.f : (Attempt == 1 ? 70.f : -70.f);
   const float RetrySide = Attempt == 0 ? 0.f : (Attempt == 1 ? -70.f : 70.f);
   const FVector Position = GetActorTransform().TransformPosition(
     FVector(ChamberIndex * ChamberLength + OffsetX + RetryX, Side + RetrySide, 100.f));
  const FTransform SpawnTransform(GetActorRotation(), Position);
  AMoonfallEnemy* Enemy = GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(
    AMoonfallEnemy::StaticClass(), SpawnTransform, this, nullptr,
    ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
  if (!IsValid(Enemy)) continue;
  // Set difficulty BEFORE BeginPlay performs the standard player-level scaling.
  Enemy->bElite = bEliteEncounter;
  Enemy->bBoss = false;
  Enemy->EncounterLevelOverride = EncounterLevel;
    Enemy->InitializeRegionalAffinity(ZoneIndex);
  Enemy->Health = bEliteEncounter ? 145.f : 75.f;
  Enemy->AttackDamage = bEliteEncounter ? 11.f : 7.f;
  Enemy->ChaseSpeed = bEliteEncounter ? 165.f : 185.f;
  // Record chamber before BeginPlay to isolate attack slots across rooms.
  Enemy->DungeonChamberIndex = ChamberIndex;
  Enemy->Tags.AddUnique(FName(TEXT("MoonfallDungeonEncounter")));
  // Roles follow successful spawn order, so collision-rejected slots cannot
  // accidentally remove the chamber's scout or ranged specialist.
  const auto CombatRole=MoonfallPackTactics::RoleForEncounterSlot(Spawned,bEliteEncounter);
  if (CombatRole==MoonfallPackTactics::CombatRole::Scout && Count > 1)
   Enemy->Tags.AddUnique(FName(TEXT("DungeonScout")));
  else if (MoonfallPackTactics::IsRangedRole(CombatRole))
   Enemy->Tags.AddUnique(FName(TEXT("MoonfallEnemyRole_Ranged")));
  else if (CombatRole==MoonfallPackTactics::CombatRole::PackLeader)
   Enemy->Tags.AddUnique(FName(TEXT("DungeonPackLeader")));
  Enemy->FinishSpawning(SpawnTransform);
  // Do not count or retain actors whose deferred spawn was rejected.
  // A valid but rejected actor must be cleaned up before another attempt.
  if (!IsValid(Enemy)) continue;
  if (Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {
   Enemy->Destroy();
   continue;
  }
  SpawnedActors.Add(Enemy);
  ++Spawned;
  break; // Successful slot: never produce more than Count enemies.
  }
 }
 // Commit the chamber only when every requested actor survived spawning.
 // A blocked slot must not permanently turn a 5-6-mob room into a partial room.
 bool bAllSurvived = Spawned == Count;
 for (const AMoonfallEnemy* Enemy : SpawnedActors) {
  if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetOwner() != this
      || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {
   bAllSurvived = false;
   break;
  }
 }
 if (!bAllSurvived) {
  for (AMoonfallEnemy* Enemy : SpawnedActors)
   if (IsValid(Enemy)) Enemy->Destroy();
  return false;
 }
 SpawnedEncounterCount += Spawned;
 OnChamberEncounterSpawned(Hero, ChamberIndex, Spawned, bEliteEncounter);
 return true;
}

bool AMoonfallDungeonLayout::IsReturnShortcutTarget(const UPrimitiveComponent* Component) const
{
 return bEnableCacheAlcove&&IsValid(ReturnShortcutMarker)&&Component==ReturnShortcutMarker;
}

bool AMoonfallDungeonLayout::TryReturnShortcut(AMoonfallHeroPawn* Hero)
{
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||IsActorBeingDestroyed()
    ||!bEnableCacheAlcove||!IsValid(ReturnShortcutMarker)||!IsValid(ReturnShortcutMarker->GetStaticMesh())
    ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()
    ||!Hero->IsLocallyControlled()||GetNetMode()!=NM_Standalone
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||Hero->bOptionsOpen||Hero->bInventoryOpen||Hero->bAtlasOpen||Hero->bTalentWebOpen
    ||Hero->bCharacterStatsOpen||Hero->bResidentContextOpen||Hero->bQuestLogOpen||Hero->bSpellBookOpen
    ||Hero->bWaterSwimming||Hero->FocusedResident.IsValid()||Hero->bPersistentSaveWritesBlocked
    ||Hero->bWorldProgressLoadInProgress||Hero->bWorldProgressSaveInProgress
    ||Hero->bMerchantSaleInProgress||Hero->bEquipmentCraftInProgress||Hero->bEquipBestInProgress
    ||Hero->bTalentAllocationInProgress||Hero->IsRecentlyInCombatForAmbientAI()
    ||!Hero->HasDiscoveredDungeon(ZoneIndex,DungeonIndex)
    ||!Hero->HasDefeatedDungeonBoss(ZoneIndex,DungeonIndex))return false;
 const FVector Origin=Hero->GetActorLocation(),Marker=ReturnShortcutMarker->GetComponentLocation();
 if(Origin.ContainsNaN()||Marker.ContainsNaN()||FVector::DistSquared(Origin,Marker)>FMath::Square(220.f))return false;
 auto* Movement=Hero->GetCharacterMovement();
 const auto* Capsule=Hero->GetCapsuleComponent();
 if(!IsValid(Movement)||!Movement->IsMovingOnGround()||!IsValid(Capsule)||Hero->GetActorQuat().ContainsNaN())return false;
 float Radius=0.f,HalfHeight=0.f;
 Capsule->GetScaledCapsuleSize(Radius,HalfHeight);
 if(!FMath::IsFinite(Radius)||!FMath::IsFinite(HalfHeight)||Radius<=0.f||HalfHeight<Radius)return false;
 const FVector Entrance=GetActorTransform().TransformPosition(FVector(0.f,0.f,0.f));
 if(Entrance.ContainsNaN())return false;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallDungeonReturn),false,Hero);
 FHitResult Floor;
 if(!GetWorld()->LineTraceSingleByChannel(Floor,Entrance+FVector(0,0,100),Entrance-FVector(0,0,100),ECC_Visibility,Params)
    ||Floor.GetComponent()!=Floors||!Floor.bBlockingHit||Floor.ImpactPoint.ContainsNaN()
    ||Floor.ImpactNormal.ContainsNaN()||Floor.ImpactNormal.Z<0.7f)return false;
 const FVector Target=Floor.ImpactPoint+FVector(0,0,HalfHeight+3.f);
 if(Target.ContainsNaN()||GetWorld()->OverlapBlockingTestByProfile(Target,Hero->GetActorQuat(),Capsule->GetCollisionProfileName(),FCollisionShape::MakeCapsule(Radius,HalfHeight),Params))return false;
 for(TActorIterator<AMoonfallEnemy> It(GetWorld());It;++It){
  const auto* Enemy=*It;
  if(!IsValid(Enemy)||Enemy->IsActorBeingDestroyed()||Enemy->Health<=0.f)continue;
  const FVector Position=Enemy->GetActorLocation();
  if(!FMath::IsFinite(Enemy->Health)||Position.ContainsNaN()
     ||FVector::DistSquared(Position,Origin)<=FMath::Square(1200.f)
     ||FVector::DistSquared(Position,Target)<=FMath::Square(1200.f))return false;
 }
 if(!Hero->TeleportTo(Target,Hero->GetActorRotation(),false,false))return false;
 Movement->StopMovementImmediately();
 return true;
}

void AMoonfallDungeonLayout::OpenCacheStoneDoor()
{
 if(!IsValid(CacheStoneDoor)||bCacheDoorReleased)return;
 // One-way release for this actor lifetime: never close on a player.
 bCacheDoorReleased=true;
 CacheStoneDoor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 if(!bEnableCacheAlcove||!GetWorld()||CacheStoneDoor->bHiddenInGame){
  CacheStoneDoor->SetHiddenInGame(true);
  return;
 }
 CacheDoorClosedLocation=CacheStoneDoor->GetRelativeLocation();
 if(CacheDoorClosedLocation.ContainsNaN()){
  CacheStoneDoor->SetHiddenInGame(true);
  return;
 }
 CacheDoorOpeningStep=0;
 GetWorldTimerManager().SetTimer(CacheDoorOpeningTimer,this,&AMoonfallDungeonLayout::AdvanceCacheDoorOpening,0.05f,true);
}

void AMoonfallDungeonLayout::AdvanceCacheDoorOpening()
{
 if(!GetWorld())return;
 if(!IsValid(CacheStoneDoor)||IsActorBeingDestroyed()){
  GetWorldTimerManager().ClearTimer(CacheDoorOpeningTimer);
  return;
 }
 // Twelve bounded visual steps; collision was released before animation.
 constexpr int32 Steps=12;
 const float T=static_cast<float>(++CacheDoorOpeningStep)/Steps;
 const float Alpha=FMath::Clamp(T,0.f,1.f);
 const float Smooth=Alpha*Alpha*(3.f-2.f*Alpha);
 CacheStoneDoor->SetRelativeLocation(CacheDoorClosedLocation+FVector(0.f,0.f,300.f*Smooth));
 if(CacheDoorOpeningStep>=Steps){
  CacheStoneDoor->SetHiddenInGame(true);
  GetWorldTimerManager().ClearTimer(CacheDoorOpeningTimer);
 }
}

void AMoonfallDungeonLayout::HandleHiddenCacheOverlap(
 UPrimitiveComponent* Overlapped,AActor* OtherActor,UPrimitiveComponent* OtherComp,
 int32 OtherBodyIndex,bool bFromSweep,const FHitResult& SweepResult)
{
 if(!HasAuthority()||IsActorBeingDestroyed()||!GetWorld()||(Overlapped!=HiddenCacheTrigger&&Overlapped!=CacheSealTrigger&&Overlapped!=CacheDoorApproach&&Overlapped!=CacheRuneTrigger&&Overlapped!=CachePlateTrigger&&Overlapped!=CacheEchoRuneTrigger)||HiddenCacheChamber==INDEX_NONE)return;
 auto* Hero=Cast<AMoonfallHeroPawn>(OtherActor);
 if(!IsValid(Hero)||!Hero->IsPlayerControlled()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||Hero->bOptionsOpen||Hero->bInventoryOpen||Hero->bAtlasOpen||Hero->bCharacterStatsOpen
    ||Hero->bResidentContextOpen||Hero->bTalentWebOpen||Hero->bQuestLogOpen)return;
 if(OtherComp!=Hero->GetCapsuleComponent()||Hero->GetWorld()!=GetWorld()||Hero->IsActorBeingDestroyed())return;
 if(!Hero->HasDiscoveredDungeon(ZoneIndex,DungeonIndex))return;
 // Previously revealed rewards are recoverable after reload without solving
 // the seal again. New rewards require the opposite-side ritual focus.
 const auto ShowPuzzleHint=[Hero,this](const TCHAR* Message){
  const double Now=GetWorld()->GetTimeSeconds();
  const FVector Origin=Hero->GetActorLocation();
  if(!FMath::IsFinite(Now)||Now<0.0||Origin.ContainsNaN())return;
  Hero->DungeonPuzzleHint=Message;
  Hero->DungeonPuzzleHintUntil=Now+5.0;
  Hero->DungeonPuzzleHintOrigin=Origin;
 };
 if(Overlapped==CacheRuneTrigger){
  if(bEnableCacheAlcove&&!bCacheSealActivated){
   bCacheRuneAwakened=true;
   ShowPuzzleHint(bCacheEchoRuneRequired&&!bCacheEchoRuneAwakened?TEXT("Rune awakened | Find its echo"):
    bCachePlateRequired&&!bCachePlatePressed?TEXT("Rune awakened | Find the pressure plate"):TEXT("Rune awakened | Seek the ritual focus"));
  }
  return;
 }
 if(Overlapped==CacheEchoRuneTrigger){
  if(!bCacheEchoRuneRequired||bCacheSealActivated)return;
  if(!bCacheRuneAwakened){
   ShowPuzzleHint(TEXT("Dormant echo | Awaken the first rune"));
   return;
  }
  bCacheEchoRuneAwakened=true;
  ShowPuzzleHint(bCachePlateRequired&&!bCachePlatePressed?TEXT("Echo awakened | Find the pressure plate"):TEXT("Echo awakened | Seek the ritual focus"));
  return;
 }
 if(Overlapped==CachePlateTrigger){
  if(!bCachePlateRequired||bCacheSealActivated)return;
  if(!bCacheRuneAwakened){
   ShowPuzzleHint(TEXT("Dormant plate | Awaken the ancient rune"));
   return;
  }
  if(bCacheEchoRuneRequired&&!bCacheEchoRuneAwakened){
   ShowPuzzleHint(TEXT("Dormant plate | Awaken the echo rune"));
   return;
  }
  const auto* Movement=Hero->GetCharacterMovement();
  if(!IsValid(Movement)||!Movement->IsMovingOnGround())return;
  bCachePlatePressed=true;
  if(IsValid(CachePlateVisual)){
   FVector Position=CachePlateVisual->GetRelativeLocation();
   Position.Z=3.f;
   CachePlateVisual->SetRelativeLocation(Position);
  }
  ShowPuzzleHint(TEXT("Plate engaged | Seek the ritual focus"));
  return;
 }
 if(Overlapped==CacheSealTrigger){
  if(bEnableCacheAlcove){
   if(!bCacheRuneAwakened&&!bCacheSealActivated
      &&Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)==0){
    ShowPuzzleHint(TEXT("Dormant seal | Awaken the ancient rune"));
    return;
   }
   if(bCacheEchoRuneRequired&&!bCacheEchoRuneAwakened&&!bCacheSealActivated
      &&Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)==0){
    ShowPuzzleHint(TEXT("Dormant seal | Awaken the echo rune"));
    return;
   }
   if(bCachePlateRequired&&!bCachePlatePressed&&!bCacheSealActivated
      &&Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)==0){
    ShowPuzzleHint(TEXT("Dormant seal | Engage the pressure plate"));
    return;
   }
   bCacheSealActivated=true;
   OpenCacheStoneDoor();
   ShowPuzzleHint(TEXT("Ritual seal awakened | Explore the alcove"));
  }
  return;
 }
 if(Overlapped==CacheDoorApproach){
  if(bCacheSealActivated||Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)!=0)OpenCacheStoneDoor();
  else ShowPuzzleHint(TEXT("Sealed doorway | Seek ancient runes"));
  return;
 }
 // A restored hero inside the optional chamber can always exit.
 OpenCacheStoneDoor();
 if(bEnableCacheAlcove&&!bCacheSealActivated
    &&Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber)==0){
  ShowPuzzleHint(TEXT("Sealed cache | Seek the ritual focus"));
  return;
 }
 const int32 Previous=Hero->GetDungeonTreasureState(ZoneIndex,DungeonIndex,HiddenCacheChamber);
 if(Previous==-1){ShowPuzzleHint(TEXT("Ancient cache already claimed"));return;}
 if(SpawnTreasureChamber(Hero,HiddenCacheChamber,true)&&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld())
  ShowPuzzleHint(TEXT("Ancient cache discovered"));
}

bool AMoonfallDungeonLayout::SpawnTreasureChamber(
 AMoonfallHeroPawn* Hero, int32 ChamberIndex, bool bHiddenCache)
{
 if (!GetWorld() || !IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen
     || ZoneIndex < 0 || ZoneIndex >= 6 || DungeonIndex < 0 || DungeonIndex >= 5
     || ChamberIndex <= 0 || ChamberIndex >= ChamberCount - 1
     || (bHiddenCache ? (ChamberIndex!=HiddenCacheChamber||GetChamberType(ChamberIndex)!=4)
                      : GetChamberType(ChamberIndex)!=2)) return false;
 // Only the saved reward record decides whether an item can be produced.
 const int32 Code = bHiddenCache
   ? Hero->GetOrCreateDungeonTreasureCodeInternal(ZoneIndex,DungeonIndex,ChamberIndex,GetEffectiveLayoutSeed(),true)
   : Hero->GetOrCreateDungeonTreasureCode(ZoneIndex, DungeonIndex, ChamberIndex, GetEffectiveLayoutSeed());
 if (Code <= 0) {
  // Claimed treasure is a successful, empty room; do not duplicate a pickup.
  return Hero->GetDungeonTreasureState(ZoneIndex, DungeonIndex, ChamberIndex) == -1;
 }
 if (SpawnedTreasure[ChamberIndex].IsValid()) return true;
 const FVector Position = GetActorTransform().TransformPosition(
   FVector(ChamberIndex * ChamberLength+(bHiddenCache?240.f:0.f), bHiddenCache?CacheSide(ZoneIndex,DungeonIndex)*CacheDepth(bEnableCacheAlcove):185.f, 55.f));
 if(Position.ContainsNaN()||!FMath::IsFinite(Position.SizeSquared()))return false;
 FActorSpawnParameters Params;
 Params.Owner = this;
 Params.SpawnCollisionHandlingOverride =
   ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 AMoonfallGroundLoot* Loot = GetWorld()->SpawnActor<AMoonfallGroundLoot>(
   AMoonfallGroundLoot::StaticClass(), Position, GetActorRotation(), Params);
 if (!IsValid(Loot)) return false;
 Loot->InitializeLoot(Code);
 if (Loot->GetItemCode() != Code) {
  Loot->Destroy();
  return false;
 }
 Loot->InitializeDungeonReward(ZoneIndex, DungeonIndex, ChamberIndex);
 // Initialization can reject invalid/reused reward identities; do not
 // register that actor as dungeon treasure or expose it as ordinary loot.
 if (!Loot->HasDungeonRewardIdentity(ZoneIndex, DungeonIndex, ChamberIndex)) {
  Loot->Destroy();
  return false;
 }
 SpawnedTreasure[ChamberIndex] = Loot;
 OnDungeonTreasureSpawned(Hero, ChamberIndex, Code);
 return true;
}

bool AMoonfallDungeonLayout::StartFinalBossChamber(AMoonfallHeroPawn* Hero)
{
 if (bFinalChamberNotified || !GetWorld() || !IsValid(Hero)
     || !Hero->IsPlayerControlled() || !FMath::IsFinite(Hero->Health)
     || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen
     || ZoneIndex < 0 || ZoneIndex >= 6
     || DungeonIndex < 0 || DungeonIndex >= 5) return false;
 // Existing saves must not respawn permanently defeated bosses.
 if (Hero->HasDefeatedDungeonBoss(ZoneIndex, DungeonIndex)) return true;
 // Final bosses use the level captured at dungeon entry, just like regular
 // chamber enemies and optional bonus packs. Leveling up between rooms
 // must not change this dungeon's authored boss difficulty.
 const int32 EncounterLevel = GetOrLockEncounterLevel(Hero);
 if (EncounterLevel <= 0) return false;
 // Bosses are not withheld by the regular-room performance spawn budget.
 // Their existing collision and save guards remain in force.
 // Final-room collision can reject a single authored spawn point.
 // Try at most two other nearby positions without moving the entry gate.
 // Keep the original Z and Nyra divine identifiers/art completely untouched.
 // The generic existing boss logic supplies phases, combat, XP and gear drops.
 // Six distinct regional styles use the existing melee, combo, parry,
 // posture and boss-phase implementation. Each of the five dungeons in a
 // region also rises in rank. No new effects or untested attack timers.
 struct FDungeonBossStyle {
  const TCHAR* Family;
  const TCHAR* Title;
  float Health;
  float Damage;
  float ChaseSpeed;
  float AttackRange;
  float AttackCooldown;
  float Posture;
 };
 static const FDungeonBossStyle Styles[6] = {
  {TEXT("Ashen"), TEXT("Ashen Warden"), 480.f, 17.f, 145.f, 170.f, 1.65f, 155.f},
  {TEXT("Verdant"), TEXT("Thorn Sentinel"), 420.f, 16.f, 190.f, 155.f, 1.15f, 115.f},
  {TEXT("Glacial"), TEXT("Frostbound Colossus"), 575.f, 22.f, 120.f, 190.f, 1.9f, 185.f},
  {TEXT("Storm"), TEXT("Tempest Stalker"), 375.f, 15.f, 225.f, 145.f, 1.0f, 105.f},
  {TEXT("Foundry"), TEXT("Forged Juggernaut"), 625.f, 21.f, 135.f, 175.f, 1.75f, 200.f},
  {TEXT("Eclipse"), TEXT("Eclipse Harbinger"), 510.f, 20.f, 195.f, 180.f, 1.3f, 165.f}
 };
 const FDungeonBossStyle& Style = Styles[ZoneIndex];
 const int32 Rank = DungeonIndex + 1;
 const float RankScale = 1.f + 0.12f * DungeonIndex;
 for (int32 Attempt = 0; Attempt < 3; ++Attempt) {
  // Probe independent axes, not two points on the same diagonal.
  // A blocked doorway edge should not invalidate every fallback.
  const float BossOffsetX = Attempt == 1 ? -160.f : 0.f;
  const float BossOffsetY = Attempt == 2 ? -160.f : 0.f;
  const FVector Position = GetActorTransform().TransformPosition(
    FVector((ChamberCount - 1) * ChamberLength + 270.f + BossOffsetX,
      190.f + BossOffsetY, 100.f));
  const FTransform SpawnTransform(GetActorRotation(), Position);
  AMoonfallEnemy* Boss = GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(
    AMoonfallEnemy::StaticClass(), SpawnTransform, this, nullptr,
    ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
  if (!IsValid(Boss)) continue;
 Boss->bElite = true;
 Boss->bBoss = true;
 Boss->EncounterLevelOverride = EncounterLevel;
    Boss->InitializeRegionalAffinity(ZoneIndex);
 Boss->RaceId = (ZoneIndex * 5 + DungeonIndex) % 12;
 Boss->DungeonBossFamily = FName(Style.Family);
 Boss->DungeonBossRank = Rank;
 Boss->DungeonBossTitle = FText::FromString(
   FString::Printf(TEXT("%s | Rank %d"), Style.Title, Rank));
 Boss->Health = Style.Health * RankScale;
 Boss->AttackDamage = Style.Damage * (1.f + 0.07f * DungeonIndex);
 Boss->ChaseSpeed = Style.ChaseSpeed;
 Boss->AttackRange = Style.AttackRange;
 Boss->AttackCooldown = Style.AttackCooldown;
 Boss->MaxPosture = Style.Posture * RankScale;
 Boss->DungeonChamberIndex = ChamberCount-1;
 Boss->Tags.AddUnique(FName(TEXT("MoonfallDungeonBoss")));
 Boss->Tags.AddUnique(FName(TEXT("MoonfallDungeonEncounter")));
 Boss->FinishSpawning(SpawnTransform);
 if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) continue;
 if (!FMath::IsFinite(Boss->Health) || Boss->Health <= 0.f) {
  Boss->Destroy();
  continue;
 }
 Boss->OnDungeonBossIdentityReady(
   Boss->DungeonBossFamily, Boss->DungeonBossTitle, Boss->DungeonBossRank);
 // Blueprint identity events are synchronous and can destroy or kill the boss.
 // Keep the final room retryable if initialization invalidates the encounter.
 if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) return false;
 if (!FMath::IsFinite(Boss->Health) || Boss->Health <= 0.f) {
  Boss->Destroy();
  return false;
 }
 OnDungeonBossSpawned(Hero, ZoneIndex, DungeonIndex);
 // Encounter callbacks can also invalidate a live boss synchronously.
 if (!IsValid(Boss) || Boss->IsActorBeingDestroyed()) return false;
 if (!FMath::IsFinite(Boss->Health) || Boss->Health <= 0.f) {
  Boss->Destroy();
  return false;
 }
 // Higher-rank dungeons add one vanguard and one ranged minion. These are
 // part of the boss encounter, not a separate room wave or spawn-budget cost.
 // If either spawn is blocked, roll both back and keep the boss fight intact.
 TArray<TWeakObjectPtr<AMoonfallEnemy>,TInlineAllocator<2>> BossMinions;
 const auto RollbackBossMinions=[&](){
  for (const auto& Ref:BossMinions)
   if (auto* Minion=Ref.Get()) Minion->Destroy();
 };
 const int32 BossRace=Boss->RaceId;
 if (HasAuthority()&&Rank>=3) {
  FCollisionQueryParams MinionCollisionParams(SCENE_QUERY_STAT(MoonfallBossMinionSpawn),false);
  bool bAllMinionsSpawned=true;
  for (int32 MinionIndex=0;MinionIndex<2;++MinionIndex) {
   bool bSpawnedMinion=false;
   for (int32 MinionAttempt=0;MinionAttempt<3;++MinionAttempt) {
    if (!IsValid(Boss)||Boss->IsActorBeingDestroyed()
        ||!FMath::IsFinite(Boss->Health)||Boss->Health<=0.f) break;
    const float RetryX=MinionAttempt==0?0.f:(MinionAttempt==1?-55.f:55.f);
    const FVector MinionPosition=GetActorTransform().TransformPosition(
      FVector((ChamberCount-1)*ChamberLength+120.f+RetryX,
        MinionIndex==0?300.f:-300.f,100.f));
    if (GetWorld()->OverlapBlockingTestByChannel(MinionPosition,FQuat::Identity,
        ECC_Pawn,FCollisionShape::MakeSphere(48.f),MinionCollisionParams)) continue;
    const FTransform MinionTransform(GetActorRotation(),MinionPosition);
    AMoonfallEnemy* Minion=GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(
      AMoonfallEnemy::StaticClass(),MinionTransform,this,nullptr,
      ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
    if (!IsValid(Minion)) continue;
    Minion->bElite=false;
    Minion->bBoss=false;
    Minion->RaceId=(BossRace+MinionIndex+1)%12;
    Minion->EncounterBoss=Boss;
    Minion->EncounterLevelOverride=EncounterLevel;
    Minion->InitializeRegionalAffinity(ZoneIndex);
    Minion->DungeonChamberIndex=ChamberCount-1;
    Minion->Health=60.f*FMath::Clamp(RankScale,1.f,1.5f);
    Minion->AttackDamage=5.f*(1.f+0.05f*(Rank-3));
    Minion->ChaseSpeed=155.f;
    Minion->AttackRange=145.f;
    Minion->AttackCooldown=MinionIndex==0?1.8f:2.1f;
    Minion->MaxPosture=70.f*RankScale;
    Minion->Tags.AddUnique(FName(TEXT("MoonfallDungeonEncounter")));
    Minion->Tags.AddUnique(FName(TEXT("MoonfallBossEncounter")));
    Minion->Tags.AddUnique(FName(TEXT("MoonfallBossMinion")));
    const auto MinionRole=MoonfallPackTactics::RoleForBossMinion(MinionIndex);
    if (MoonfallPackTactics::IsCasterRole(MinionRole))
     Minion->Tags.AddUnique(FName(TEXT("MoonfallEnemyRole_Caster")));
    else if (MoonfallPackTactics::IsRangedRole(MinionRole))
     Minion->Tags.AddUnique(FName(TEXT("MoonfallEnemyRole_Ranged")));
    Minion->FinishSpawning(MinionTransform);
    if (!IsValid(Minion)) continue;
    if (Minion->IsActorBeingDestroyed() || Minion->GetOwner()!=this
        || !FMath::IsFinite(Minion->Health) || Minion->Health<=0.f) {
     Minion->Destroy();
     continue;
    }
    BossMinions.Add(TWeakObjectPtr<AMoonfallEnemy>(Minion));
    bSpawnedMinion=true;
    break;
   }
   if (!bSpawnedMinion) {
    bAllMinionsSpawned=false;
    break;
   }
  }
  for (const auto& Ref:BossMinions){
   const auto* Minion=Ref.Get();
   if (!IsValid(Minion)||Minion->IsActorBeingDestroyed()||Minion->GetOwner()!=this
       ||!FMath::IsFinite(Minion->Health)||Minion->Health<=0.f) bAllMinionsSpawned=false;
  }
  if (!bAllMinionsSpawned || BossMinions.Num()!=2) RollbackBossMinions();
 }
 if (!IsValid(Boss)||Boss->IsActorBeingDestroyed()||!FMath::IsFinite(Boss->Health)||Boss->Health<=0.f){
  RollbackBossMinions();
  return false;
 }
 return true;
 }
 return false; // All collision-safe spawn positions were unavailable.
}
