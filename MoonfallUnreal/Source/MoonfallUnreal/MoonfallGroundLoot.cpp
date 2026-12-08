#include "MoonfallGroundLoot.h"
#include "Misc/GuardValue.h"
#include "MoonfallGearAdvisorPolicy.h"
#include "MoonfallLootPickupPolicy.h"
#include "MoonfallHeroPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "MoonfallOptionalArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"

AMoonfallGroundLoot::AMoonfallGroundLoot()
{
 PrimaryActorTick.bCanEverTick = false;
 SetActorEnableCollision(false);
 SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LootRoot"));
 SetRootComponent(SceneRoot);
 PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
 PickupMesh->SetupAttachment(SceneRoot);
 RarityBeacon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RarityBeacon"));
 RarityBeacon->SetupAttachment(SceneRoot);
 PickupDetailA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupDetailA"));
 PickupDetailA->SetupAttachment(SceneRoot);
 PickupDetailB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupDetailB"));
 PickupDetailB->SetupAttachment(SceneRoot);
 ItemLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ItemLabel"));
 ItemLabel->SetupAttachment(SceneRoot);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if (Sphere.Succeeded()) PickupMesh->SetStaticMesh(Sphere.Object);
 if (Cylinder.Succeeded()) RarityBeacon->SetStaticMesh(Cylinder.Object);
 if (Cube.Succeeded()) {
  PickupDetailA->SetStaticMesh(Cube.Object);
  PickupDetailB->SetStaticMesh(Cube.Object);
 }
 // Discover only packages actually present after the editor import. CDO
 // references keep them alive; missing source-only assets remain optional.
 if (MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightSword"));})) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> ImportedSword(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightSword.SM_MF_FirstlightSword"));
  ProductionSword=ImportedSword.Get();
 }
 if (MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightCuirass"));})) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> ImportedCuirass(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightCuirass.SM_MF_FirstlightCuirass"));
  ProductionCuirass=ImportedCuirass.Get();
 }
 if (MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_EclipseAmulet"));})) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> ImportedAmulet(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_EclipseAmulet.SM_MF_EclipseAmulet"));
  ProductionAmulet=ImportedAmulet.Get();
 }
 if (MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_WardenHelm"));})) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> ImportedHelm(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_WardenHelm.SM_MF_WardenHelm"));
  ProductionHelm=ImportedHelm.Get();
 }
 if (MoonfallOptionalArt::PackageAvailable([](){return FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightShield"));})) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> ImportedShield(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightShield.SM_MF_FirstlightShield"));
  ProductionShield=ImportedShield.Get();
 }
 PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 RarityBeacon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 PickupDetailA->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 PickupDetailB->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 // Render-only pickup pieces must never enter navmesh or overlap processing.
 for (UPrimitiveComponent* Visual : {static_cast<UPrimitiveComponent*>(PickupMesh),
      static_cast<UPrimitiveComponent*>(RarityBeacon), static_cast<UPrimitiveComponent*>(PickupDetailA),
      static_cast<UPrimitiveComponent*>(PickupDetailB), static_cast<UPrimitiveComponent*>(ItemLabel)}) {
  Visual->SetCanEverAffectNavigation(false);
  Visual->SetGenerateOverlapEvents(false);
 }
 ItemLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 // The rarity beam is a marker, not a physical shadow caster.
 RarityBeacon->SetCastShadow(false);
 PickupDetailA->SetCastShadow(false);
 PickupDetailB->SetCastShadow(false);
 PickupDetailA->SetHiddenInGame(true);
 PickupDetailB->SetHiddenInGame(true);
 PickupMesh->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.2f));
 RarityBeacon->SetRelativeLocation(FVector(0.f, 0.f, 170.f));
 RarityBeacon->SetRelativeScale3D(FVector(0.08f, 0.08f, 1.4f));
 ItemLabel->SetRelativeLocation(FVector(0.f, 0.f, 95.f));
 ItemLabel->SetWorldSize(26.f);
 ItemLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
 ItemLabel->SetText(FText::FromString(TEXT("LOOT")));
}

void AMoonfallGroundLoot::InitializeLoot(int32 InItemCode)
{
 // Never overwrite an existing or collected drop.
 if (ItemCode != 0 || bCollected || IsActorBeingDestroyed()) return;
 // Reject malformed spawned loot instead of leaving an uncollectable actor.
 const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(InItemCode);
 if (!MoonfallEquipmentLayout::CanOperateFull(InItemCode,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Equip))
 {
  Destroy();
  return;
 }
 const int32 Affix = Decoded.Trait;
 const int32 Slot = Decoded.Slot;
 const int32 Rarity = Decoded.Rarity;
 const int32 Tier = Decoded.Tier;
 const float SizeAccent = 1.f + 0.004f * FMath::Clamp(Tier - 1, 0, 24);
 ItemCode = InItemCode;
 // Slot changes silhouette without changing the item's code, drop location,
 // pickup collision rules, persistent ID, rarity, or seed-dependent roll.
 // Use engine-supplied primitives so art remains visible before texture import.
 // Reuse constructor-provided meshes; no disk lookups in InitializeLoot.
 UStaticMesh* GearCube = PickupDetailA->GetStaticMesh();
 UStaticMesh* GearSphere = PickupMesh->GetStaticMesh();
 if (Slot == 0) {
  // Long blade with a crossguard and a bottom grip.
  if (GearCube) PickupMesh->SetStaticMesh(GearCube);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,78.f));
  PickupMesh->SetRelativeScale3D(FVector(0.10f,0.09f,0.67f));
  PickupMesh->SetRelativeRotation(FRotator(0.f,0.f,0.f));
  PickupDetailA->SetRelativeLocation(FVector(0.f,0.f,50.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.52f,0.11f,0.08f));
  PickupDetailA->SetRelativeRotation(FRotator(0.f,0.f,-8.f));
  PickupDetailB->SetRelativeLocation(FVector(0.f,0.f,30.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.10f,0.10f,0.33f));
 } else if (Slot == 15) {
  // Shield plate and raised central boss; a distinct fallback without imported art.
  if (GearCube) PickupMesh->SetStaticMesh(GearCube);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,54.f));
  PickupMesh->SetRelativeScale3D(FVector(0.48f,0.10f,0.62f));
  PickupDetailA->SetRelativeLocation(FVector(0.f,-9.f,54.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.18f,0.09f,0.18f));
  PickupDetailB->SetRelativeLocation(FVector(0.f,0.f,19.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.25f,0.10f,0.12f));
  PickupDetailB->SetRelativeRotation(FRotator(0.f,0.f,45.f));
 } else if (Slot == 3) {
  // Helmet dome with cheek guards.
  if (GearSphere) PickupMesh->SetStaticMesh(GearSphere);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,64.f));
  PickupMesh->SetRelativeScale3D(FVector(0.43f,0.40f,0.42f));
  PickupDetailA->SetRelativeLocation(FVector(-16.f,0.f,44.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.10f,0.24f,0.25f));
  PickupDetailB->SetRelativeLocation(FVector(16.f,0.f,44.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.10f,0.24f,0.25f));
 } else if (Slot == 8 || Slot == 13 || Slot >= 16) {
  // A small band and setting distinguish rings from suspended amulets.
  if (GearSphere) PickupMesh->SetStaticMesh(GearSphere);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,57.f));
  PickupMesh->SetRelativeScale3D(FVector(0.20f,0.16f,0.20f));
  PickupDetailA->SetRelativeLocation(FVector(0.f,0.f,70.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.14f,0.14f,0.12f));
  PickupDetailA->SetRelativeRotation(FRotator(0.f,0.f,45.f));
  PickupDetailB->SetRelativeLocation(FVector(0.f,0.f,46.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.16f,0.10f,0.06f));
 } else if (Slot == 4) {
  // Paired pauldrons with a narrow connecting yoke.
  if (GearCube) PickupMesh->SetStaticMesh(GearCube);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,65.f));
  PickupMesh->SetRelativeScale3D(FVector(0.52f,0.12f,0.09f));
  PickupDetailA->SetRelativeLocation(FVector(-30.f,0.f,59.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.28f,0.32f,0.25f));
  PickupDetailA->SetRelativeRotation(FRotator(0.f,0.f,-22.f));
  PickupDetailB->SetRelativeLocation(FVector(30.f,0.f,59.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.28f,0.32f,0.25f));
  PickupDetailB->SetRelativeRotation(FRotator(0.f,0.f,22.f));
 } else if (Slot == 5) {
  // A single gauntlet: palm, angled thumb and protective cuff.
  if (GearCube) PickupMesh->SetStaticMesh(GearCube);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,61.f));
  PickupMesh->SetRelativeScale3D(FVector(0.23f,0.13f,0.38f));
  PickupDetailA->SetRelativeLocation(FVector(16.f,0.f,52.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.10f,0.12f,0.21f));
  PickupDetailA->SetRelativeRotation(FRotator(0.f,0.f,-32.f));
  PickupDetailB->SetRelativeLocation(FVector(0.f,0.f,38.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.30f,0.19f,0.12f));
 } else if (Slot == 6) {
  // Two greaves hanging from a waist plate, with a visible central gap.
  if (GearCube) PickupMesh->SetStaticMesh(GearCube);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,80.f));
  PickupMesh->SetRelativeScale3D(FVector(0.47f,0.22f,0.18f));
  PickupDetailA->SetRelativeLocation(FVector(-15.f,0.f,47.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.19f,0.19f,0.52f));
  PickupDetailB->SetRelativeLocation(FVector(15.f,0.f,47.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.19f,0.19f,0.52f));
 } else if (Slot == 7) {
  // A boot in profile: upright shaft, projecting toe and broad sole.
  if (GearCube) PickupMesh->SetStaticMesh(GearCube);
  PickupMesh->SetRelativeLocation(FVector(-9.f,0.f,57.f));
  PickupMesh->SetRelativeScale3D(FVector(0.22f,0.22f,0.43f));
  PickupDetailA->SetRelativeLocation(FVector(9.f,0.f,35.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.44f,0.24f,0.17f));
  PickupDetailB->SetRelativeLocation(FVector(9.f,0.f,24.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.48f,0.27f,0.06f));
 } else if (Slot == 1 || Slot == 10 || Slot == 11 || Slot == 12) {
  // Broad armor silhouette for chest and future armor pieces.
  if (GearCube) PickupMesh->SetStaticMesh(GearCube);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,49.f));
  PickupMesh->SetRelativeScale3D(FVector(0.43f,0.28f,0.52f));
  PickupDetailA->SetRelativeLocation(FVector(-29.f,0.f,70.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.29f,0.33f,0.19f));
  PickupDetailA->SetRelativeRotation(FRotator(0.f,0.f,-24.f));
  PickupDetailB->SetRelativeLocation(FVector(29.f,0.f,70.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.29f,0.33f,0.19f));
  PickupDetailB->SetRelativeRotation(FRotator(0.f,0.f,24.f));
 } else {
  // Gem in the center of two angled, suspended chain links.
  if (GearSphere) PickupMesh->SetStaticMesh(GearSphere);
  PickupMesh->SetRelativeLocation(FVector(0.f,0.f,63.f));
  PickupMesh->SetRelativeScale3D(FVector(0.25f,0.13f,0.32f));
  PickupDetailA->SetRelativeLocation(FVector(-22.f,0.f,89.f));
  PickupDetailA->SetRelativeScale3D(FVector(0.12f,0.10f,0.35f));
  PickupDetailA->SetRelativeRotation(FRotator(0.f,0.f,-30.f));
  PickupDetailB->SetRelativeLocation(FVector(22.f,0.f,89.f));
  PickupDetailB->SetRelativeScale3D(FVector(0.12f,0.10f,0.35f));
  PickupDetailB->SetRelativeRotation(FRotator(0.f,0.f,30.f));
 }
 // Prefer a reviewed imported mesh, but reject empty or corrupt bounds.
 // Scale into the existing loot display footprint regardless of import units.
 bool bUsingProductionMesh=false;
 UStaticMesh* Imported=Slot==0?ProductionSword:Slot==1?ProductionCuirass:
     (Slot==2||Slot==9)?ProductionAmulet:Slot==3?ProductionHelm:Slot==15?ProductionShield:nullptr;
 if (IsValid(Imported)) {
  const FBox Bounds=Imported->GetBoundingBox();
  const FVector Size=Bounds.GetSize();
  const float Span=static_cast<float>(Size.GetMax());
  if (Bounds.IsValid && !Bounds.Min.ContainsNaN() && !Bounds.Max.ContainsNaN()
      && FMath::IsFinite(Span) && Span>0.1f && Span<100000.f) {
   const float DisplaySpan=Slot==0?65.f:Slot==1?58.f:Slot==15?52.f:42.f;
   const float Scale=DisplaySpan/Span * SizeAccent;
   if (PickupMesh->SetStaticMesh(Imported)) {
    PickupMesh->SetRelativeRotation(FRotator::ZeroRotator);
    PickupMesh->SetRelativeScale3D(FVector(Scale));
    const FVector Center=Bounds.GetCenter();
    PickupMesh->SetRelativeLocation(FVector(-Center.X*Scale,-Center.Y*Scale,18.f-Bounds.Min.Z*Scale));
    bUsingProductionMesh=true;
   }
  }
 }
 // Visual variation is bounded and derived only from validated item data.
 // Collision stays disabled and pickup distances remain unchanged.
 // Imported meshes were already fitted with the tier-adjusted scale, so
 // applying it again would move off-center pivots away from the loot origin.
 if (!bUsingProductionMesh) {
  // Scale the entire fallback silhouette around its pickup origin so the
  // separate guards, settings and other parts retain their relative joins.
  for (UStaticMeshComponent* Piece : {PickupMesh,PickupDetailA,PickupDetailB}) {
   Piece->SetRelativeScale3D(Piece->GetRelativeScale3D() * SizeAccent);
   Piece->SetRelativeLocation(Piece->GetRelativeLocation() * SizeAccent);
  }
 }
 PickupDetailA->SetHiddenInGame(bUsingProductionMesh || !IsValid(PickupDetailA->GetStaticMesh()));
 PickupDetailB->SetHiddenInGame(bUsingProductionMesh || !IsValid(PickupDetailB->GetStaticMesh()));
 // Rarity changes beacon width/height, while text remains the accessible cue.
 const float BeaconWidth = 0.08f + 0.012f * Rarity;
 const float BeaconHeight = 1.25f + 0.11f * Rarity;
 RarityBeacon->SetRelativeScale3D(FVector(BeaconWidth,BeaconWidth,BeaconHeight));
 // Keep the label above the tallest tier-scaled silhouette, and the
 // beam above the label. BasicShapes cylinder is 100 units tall.
 ItemLabel->SetRelativeLocation(FVector(0.f,0.f,136.f));
 RarityBeacon->SetRelativeLocation(FVector(0.f,0.f,168.f + 50.f * BeaconHeight));
 const TCHAR* SlotNames[] = {TEXT("Weapon"), TEXT("Armor"), TEXT("Accessory"),
   TEXT("Head"), TEXT("Shoulders"), TEXT("Hands"), TEXT("Legs"), TEXT("Feet"), TEXT("Ring"),
   TEXT("Neck"), TEXT("Back"), TEXT("Wrists"), TEXT("Waist"), TEXT("Ring"), TEXT("Trinket"), TEXT("Off-hand"),
   TEXT("Ring"), TEXT("Ring"), TEXT("Ring"), TEXT("Ring"), TEXT("Ring"), TEXT("Ring"), TEXT("Ring"), TEXT("Ring")};
 static_assert(UE_ARRAY_COUNT(SlotNames)==MoonfallEquipmentLayout::FullSlotCount,"Gear label count must match slots");
 const TCHAR* QualityNames[] = {TEXT("Common"), TEXT("Uncommon"), TEXT("Rare"), TEXT("Epic"), TEXT("Emerald"), TEXT("Legendary")};
 const TCHAR* TraitNames[] = {TEXT(""), TEXT("Force "), TEXT("Ward "), TEXT("Focus ")};
 const FColor Colors[] = {FColor(230,230,230), FColor(65,175,255),
   FColor(245,201,63), FColor(183,89,244), FColor(58,214,107),
   FColor(255,132,32)};
 const FColor QualityColor = Colors[Rarity];
 ItemLabel->SetText(FText::FromString(FString::Printf(TEXT("%s %s%s  T%d  [F / X]"),
   QualityNames[Rarity], TraitNames[Affix], SlotNames[Slot], Tier)));
 ItemLabel->SetTextRenderColor(QualityColor);
 // Colored beacon and object communicate rarity without transient effects or tick.
 if (UMaterialInstanceDynamic* BeaconMaterial = RarityBeacon->CreateAndSetMaterialInstanceDynamic(0))
  BeaconMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(QualityColor));
 // Imported meshes retain their authored material slots; rarity remains
 // accessible through the original text and beacon.
 if (!bUsingProductionMesh)
 if (UMaterialInstanceDynamic* PickupMaterial = PickupMesh->CreateAndSetMaterialInstanceDynamic(0)) {
  PickupMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(QualityColor));
  if (IsValid(PickupDetailA) && IsValid(PickupDetailA->GetStaticMesh()))
   PickupDetailA->SetMaterial(0, PickupMaterial);
  if (IsValid(PickupDetailB) && IsValid(PickupDetailB->GetStaticMesh()))
   PickupDetailB->SetMaterial(0, PickupMaterial);
 }
}

void AMoonfallGroundLoot::SetPersistentDropId(const FGuid& InId)
{
 // World-drop identity is immutable and must never replace dungeon reward
 // coordinates. The existing spawn/restore call sites assign the ID first.
 if (!InId.IsValid() || bCollected || IsActorBeingDestroyed() || ItemCode != 0
     || PersistentDropId.IsValid() || RewardZone != INDEX_NONE
     || RewardDungeon != INDEX_NONE || RewardChamber != INDEX_NONE) return;
 PersistentDropId = InId;
}

void AMoonfallGroundLoot::InitializeDungeonReward(int32 Zone, int32 Dungeon, int32 Chamber)
{
 // The persisted reward identity is write-once. A second initialization
 // must not redirect an already spawned dungeon drop to a different claim.
 if (bCollected || IsActorBeingDestroyed() || RewardZone != INDEX_NONE
     || RewardDungeon != INDEX_NONE || RewardChamber != INDEX_NONE
     || PersistentDropId.IsValid()) return;
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5
     || Chamber <= 0 || Chamber >= 13 || ItemCode <= 0) return;
 RewardZone = Zone;
 RewardDungeon = Dungeon;
 RewardChamber = Chamber;
}

bool AMoonfallGroundLoot::IsReachableFrom(const AMoonfallHeroPawn* Hero) const
{
 if(!IsValid(Hero)||!GetWorld()||Hero->GetWorld()!=GetWorld()||Hero->IsActorBeingDestroyed()
    ||bCollected||IsActorBeingDestroyed()||ItemCode<=0)return false;
 // Enforce pickup reachability at the item boundary as well as in the hero's
 // candidate search. Blueprint or future callers must not collect distant loot.
 const FVector HeroPosition = Hero->GetActorLocation();
 const FVector LootPosition = GetActorLocation();
 // Extreme finite positions can still overflow the squared-distance result.
 // Never allow a nonfinite distance to bypass the pickup boundary.
 if (HeroPosition.ContainsNaN() || LootPosition.ContainsNaN()) return false;
 const FVector Delta=LootPosition-HeroPosition;
 double DistanceSq=0.0;
 if(!MoonfallLootPickup::TryReachDistance(Delta.X,Delta.Y,Delta.Z,DistanceSq))return false;
 FCollisionQueryParams SightParams(SCENE_QUERY_STAT(MoonfallGroundLootCollectSight), false);
 SightParams.AddIgnoredActor(Hero);
 SightParams.AddIgnoredActor(this);
 FHitResult SightHit;
 if (GetWorld()->LineTraceSingleByChannel(SightHit,
     HeroPosition + FVector(0.f, 0.f, 40.f),
     LootPosition + FVector(0.f, 0.f, 40.f),
     ECC_Visibility, SightParams)) return false;
 return true;
}

bool AMoonfallGroundLoot::TryCollect()
{
 if (bCollected || ItemCode <= 0 || IsActorBeingDestroyed()) return false;
 if (bCollectionInProgress || !HasAuthority() || !GetWorld() || GetWorld()->IsPaused()) return false;
 TGuardValue<bool> CollectionGuard(bCollectionInProgress,true);
 AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
 // Direct Blueprint/actor calls must respect the same modal and defeat
 // restrictions as the manual/automatic pickup search.
 if (!IsValid(Hero) || !GetWorld() || Hero->GetWorld()!=GetWorld()
     || !Hero->HasAuthority() || Hero->IsActorBeingDestroyed() || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bOptionsOpen || Hero->bInventoryOpen || Hero->bAtlasOpen
     || Hero->bCharacterStatsOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen
     || Hero->bCharacterRacePageOpen || Hero->bCharacterRepPageOpen
     || Hero->bCharacterProfessionsPageOpen || Hero->bQuestLogOpen || Hero->bSpellBookOpen) return false;
 if(!IsReachableFrom(Hero))return false;
 const bool bDungeonTreasure = RewardZone != INDEX_NONE;
 const bool bSaved = bDungeonTreasure
   ? Hero->CollectDungeonTreasureCode(ItemCode, RewardZone, RewardDungeon, RewardChamber)
   : (PersistentDropId.IsValid()
      ? Hero->CollectPersistedGroundEquipmentCode(ItemCode, PersistentDropId)
      : Hero->CollectGroundEquipmentCode(ItemCode));
 if (!bSaved) return false;
 if(!IsValid(this)||IsActorBeingDestroyed())return true;
 bCollected = true;
 Destroy();
 return true;
}
