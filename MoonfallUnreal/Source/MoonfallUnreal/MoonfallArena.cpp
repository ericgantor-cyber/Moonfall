#include "MoonfallArena.h"
#include "MoonfallAscendant.h"
#include "MoonfallDamnationDistrictQuest.h"
#include "MoonfallDamnationPolitics.h"
#include "MoonfallEnemy.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallChronicle.h"
#include "MoonfallMoney.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallCheckpointShrine.h"
#include "MoonfallMasteryOrb.h"
#include "MoonfallSkillMastery.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "MoonfallSanctuaryArchitecture.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallRoadLandmarks.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/ConstructorHelpers.h"
AMoonfallArena::AMoonfallArena() {
 PrimaryActorTick.bCanEverTick = false;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
 DungeonRoad = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DungeonRoad"));
 DungeonRoad->SetupAttachment(GetRootComponent());
 RegionalWaystationFloors = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RegionalWaystationFloors"));
 RegionalWaystationFloors->SetupAttachment(GetRootComponent());
 RegionalWaystationFloors->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 RegionalWaystationFloors->SetCollisionResponseToAllChannels(ECR_Block);
 RegionalWaystationFloors->SetCullDistances(16000, 26000);
 RegionalWaystationRuins = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RegionalWaystationRuins"));
 RegionalWaystationRuins->SetupAttachment(GetRootComponent());
 RegionalWaystationRuins->SetMobility(EComponentMobility::Movable);
 RegionalWaystationRuins->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 RegionalWaystationRuins->SetGenerateOverlapEvents(false);
 RegionalWaystationRuins->SetCastShadow(false);
 RegionalWaystationRuins->SetCanEverAffectNavigation(false);
 RegionalWaystationRuins->SetCullDistances(7000, 13000);
 DungeonRoad->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 DungeonRoad->SetCollisionResponseToAllChannels(ECR_Block);
 // Cull distant road tiles visually while their physical collision and
 // NavMesh geometry remain intact for uninterrupted travel across zones.
 DungeonRoad->SetCullDistances(24000, 34000);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if (Cube.Succeeded()) {
  DungeonRoad->SetStaticMesh(Cube.Object);
  RegionalWaystationFloors->SetStaticMesh(Cube.Object);
  RegionalWaystationRuins->SetStaticMesh(Cube.Object);
 }
 if (FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_GothicColumn"))) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Column(
     TEXT("/Game/MoonfallProduction/Meshes/SM_MF_GothicColumn.SM_MF_GothicColumn"));
  ProductionColumn=Column.Get();
 }
 if (FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightShield"))) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Shield(
     TEXT("/Game/MoonfallProduction/Meshes/SM_MF_FirstlightShield.SM_MF_FirstlightShield"));
  ProductionShield=Shield.Get();
 }
 if (FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_MoonlitLantern"))) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Lantern(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_MoonlitLantern.SM_MF_MoonlitLantern"));
  ProductionLantern=Lantern.Get();
 }
 if (FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_MoonstoneObelisk"))) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Obelisk(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_MoonstoneObelisk.SM_MF_MoonstoneObelisk"));
  ProductionObelisk=Obelisk.Get();
 }
 if (FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_SanctuaryBrazier"))) {
  static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Brazier(
    TEXT("/Game/MoonfallProduction/Meshes/SM_MF_SanctuaryBrazier.SM_MF_SanctuaryBrazier"));
  ProductionBrazier=Brazier.Get();
 }
}
void AMoonfallArena::CreateBlock(FVector Position, FVector Scale) {
 // Reuse the mesh already loaded for the instanced dungeon road rather
 // than issuing a second asset lookup for every sanctuary wall and plinth.
 UStaticMesh* Cube = DungeonRoad ? DungeonRoad->GetStaticMesh() : nullptr;
 if (!Cube) {
  UE_LOG(LogTemp, Warning, TEXT("Moonfall arena block skipped: cube mesh unavailable"));
  return;
 }
 UStaticMeshComponent* Block = NewObject<UStaticMeshComponent>(this);
 if (!IsValid(Block)) return;
 Block->SetupAttachment(GetRootComponent());
 Block->SetStaticMesh(Cube);
 Block->SetRelativeLocation(Position);
 Block->SetRelativeScale3D(Scale);
 Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 Block->SetCollisionResponseToAllChannels(ECR_Block);
 // Register once after setting the initial transform, mesh and collision.
 // This avoids repeated render/physics rebuilds during world generation.
 Block->RegisterComponent();
}
FVector AMoonfallArena::GetStartingSanctuaryLocation() const {
 if(FeaturedDivineBossId==FName(TEXT("heaven_hell_ascendant")))
  return GetActorTransform().TransformPosition(FVector(0.f,-1150.f,120.f));
 return GetActorTransform().TransformPosition(FVector(0.f, 3500.f, 120.f));
}
void AMoonfallArena::CreateSanctuaryAtmosphere() {
 if (!bEnableStartingSanctuary || !bEnableSanctuaryAtmosphere || !DungeonRoad) return;
 UStaticMesh* StoneMesh = DungeonRoad->GetStaticMesh();
 if (!StoneMesh) return;
 // Both catalogs are fixed C++17 layouts and share the existing cube mesh.
 // Batch all transforms before registration: two instancing components
 // instead of dozens of ticking scene actors or per-block draw components.
 using MoonfallSanctuaryArchitecture::FPiece;
 // Substitute only the tall sanctuary pillars. The physical arena, road,
 // relics and horizontal arch spans retain their original geometry.
 UInstancedStaticMeshComponent* ImportedColumns=nullptr;
 FBox ColumnBounds(ForceInit);
 if (IsValid(ProductionColumn)) {
  ColumnBounds=ProductionColumn->GetBoundingBox();
  const FVector Size=ColumnBounds.GetSize();
  if (ColumnBounds.IsValid && !ColumnBounds.Min.ContainsNaN() && !ColumnBounds.Max.ContainsNaN()
      && !Size.ContainsNaN() && Size.GetMin()>0.1f && Size.GetMax()<100000.f) {
   ImportedColumns=NewObject<UInstancedStaticMeshComponent>(this,TEXT("SanctuaryImportedColumns"));
   if (IsValid(ImportedColumns)) {
    ImportedColumns->SetupAttachment(GetRootComponent());
    ImportedColumns->SetStaticMesh(ProductionColumn);
    ImportedColumns->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ImportedColumns->SetCollisionResponseToAllChannels(ECR_Ignore);
    ImportedColumns->SetGenerateOverlapEvents(false);
    ImportedColumns->SetCastShadow(false);
    ImportedColumns->SetCanEverAffectNavigation(false);
    ImportedColumns->SetCullDistances(14000,22000);
   }
  }
 }
 const auto BuildDetails = [&](const TCHAR* Name, const FPiece* Pieces,
                               int32 Count) -> UInstancedStaticMeshComponent* {
  UInstancedStaticMeshComponent* Details =
      NewObject<UInstancedStaticMeshComponent>(this, FName(Name));
  if (!IsValid(Details)) return nullptr;
  Details->SetupAttachment(GetRootComponent());
  Details->SetStaticMesh(StoneMesh);
  Details->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Details->SetCollisionResponseToAllChannels(ECR_Ignore);
  Details->SetGenerateOverlapEvents(false);
  Details->SetCastShadow(false);
  Details->SetCanEverAffectNavigation(false);
  Details->SetCullDistances(14000, 22000);
  Details->PreAllocateInstancesMemory(Count);
  for (int32 Index = 0; Index < Count; ++Index) {
   const FPiece& Piece = Pieces[Index];
   if (IsValid(ImportedColumns) && Pieces==MoonfallSanctuaryArchitecture::GothicStone
       && Piece.ScaleZ>=4.9f && Piece.ScaleX<=1.f && Piece.ScaleY<=1.f
       && Piece.YawDegrees==0.f) {
    const FVector Size=ColumnBounds.GetSize();
    const FVector Scale(100.f*Piece.ScaleX/Size.X,100.f*Piece.ScaleY/Size.Y,100.f*Piece.ScaleZ/Size.Z);
    const FVector Location=FVector(Piece.X,Piece.Y,Piece.Z)-ColumnBounds.GetCenter()*Scale;
    if (ImportedColumns->AddInstance(FTransform(FRotator::ZeroRotator,Location,Scale))!=INDEX_NONE)
     continue;
   }
   Details->AddInstance(FTransform(
       FRotator(0.f, Piece.YawDegrees, 0.f),
       FVector(Piece.X, Piece.Y, Piece.Z),
       FVector(Piece.ScaleX, Piece.ScaleY, Piece.ScaleZ)));
  }
  AddInstanceComponent(Details);
  Details->RegisterComponent();
  return Details;
 };
 SanctuaryGothicDetails = BuildDetails(TEXT("SanctuaryGothicDetails"),
     MoonfallSanctuaryArchitecture::GothicStone,
     static_cast<int32>(MoonfallSanctuaryArchitecture::GothicCount));
 if (IsValid(ImportedColumns)) {
  AddInstanceComponent(ImportedColumns);
  ImportedColumns->RegisterComponent();
 }
 SanctuaryMoonstoneDetails = BuildDetails(TEXT("SanctuaryMoonstoneDetails"),
     MoonfallSanctuaryArchitecture::MoonstoneRelics,
     static_cast<int32>(MoonfallSanctuaryArchitecture::RelicCount));

 // Imported heraldry is display-only, mounted on the existing outer pillars.
 // No shield equipment, guard mechanics, collision or navigation changes.
 if (IsValid(ProductionShield)) {
  const FBox Bounds=ProductionShield->GetBoundingBox();
  const FVector Size=Bounds.GetSize();
  const double Span=Size.GetMax();
  if (Bounds.IsValid && !Bounds.Min.ContainsNaN() && !Bounds.Max.ContainsNaN()
      && !Size.ContainsNaN() && Size.GetMin()>0.1f && Span<100000.f) {
   UInstancedStaticMeshComponent* Shields=NewObject<UInstancedStaticMeshComponent>(this,TEXT("SanctuaryShieldHeraldry"));
   if (IsValid(Shields)) {
    Shields->SetupAttachment(GetRootComponent());
    Shields->SetStaticMesh(ProductionShield);
    Shields->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shields->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shields->SetGenerateOverlapEvents(false);
    Shields->SetCastShadow(false);
    Shields->SetCanEverAffectNavigation(false);
    Shields->SetCullDistances(8000,12000);
    Shields->PreAllocateInstancesMemory(8);
    const float Scale=60.f/static_cast<float>(Span);
    const FRotator Rotation(90.f,0.f,0.f);
    const FVector Offset=Rotation.RotateVector(Bounds.GetCenter()*Scale);
    for (float X : {-760.f,760.f})
     for (float Y : {2670.f,3170.f,3870.f,4370.f})
      Shields->AddInstance(FTransform(Rotation,FVector(X+50.f,Y,210.f)-Offset,FVector(Scale)));
    AddInstanceComponent(Shields);
    Shields->RegisterComponent();
   }
  }
 }
 // Four soft moon-blue beacons. No shadow casters, extra ticking or FX systems.
 // Lights and all stonework inherit the arena transform if a map is rotated.
 const FVector Lanterns[] = {
  FVector(-465.f, 3480.f, 260.f), FVector(465.f, 3480.f, 260.f),
  FVector(-760.f, 4160.f, 310.f), FVector(760.f, 4160.f, 310.f)
 };
 // Optional static ornament batches, independent of the original lights.
 // Keep the central walking corridor and all existing geometry intact.
 const auto AddSanctuaryOrnaments=[&](UStaticMesh* Mesh,const TCHAR* Name,
     const FVector* Positions,int32 Count,float MaxSpan){
  if(!IsValid(Mesh)||Count<=0||Count>4)return;
  const FBox Bounds=Mesh->GetBoundingBox();
  const FVector Size=Bounds.GetSize();
  const double Span=Size.GetMax();
  if(!Bounds.IsValid||Bounds.Min.ContainsNaN()||Bounds.Max.ContainsNaN()
     ||Size.ContainsNaN()||Size.GetMin()<=0.1f||!FMath::IsFinite(Span)||Span>=100000.f)return;
  const float Scale=MaxSpan/static_cast<float>(Span);
  UInstancedStaticMeshComponent* Ornaments=NewObject<UInstancedStaticMeshComponent>(this,FName(Name));
  if(!IsValid(Ornaments))return;
  Ornaments->SetupAttachment(GetRootComponent());
  Ornaments->SetStaticMesh(Mesh);
  Ornaments->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Ornaments->SetCollisionResponseToAllChannels(ECR_Ignore);
  Ornaments->SetGenerateOverlapEvents(false);
  Ornaments->SetCanEverAffectNavigation(false);
  Ornaments->SetCastShadow(false);
  Ornaments->SetCullDistances(8000,12000);
  Ornaments->PreAllocateInstancesMemory(Count);
  for(int32 I=0;I<Count;++I){
   const FVector Location=Positions[I]-Bounds.GetCenter()*Scale;
   Ornaments->AddInstance(FTransform(FRotator::ZeroRotator,Location,FVector(Scale)));
  }
  AddInstanceComponent(Ornaments);
  Ornaments->RegisterComponent();
 };
 AddSanctuaryOrnaments(ProductionLantern,TEXT("SanctuaryProductionLanterns"),
     Lanterns,UE_ARRAY_COUNT(Lanterns),42.f);
 const FVector Obelisks[]={
  FVector(-910.f,2950.f,82.f),FVector(910.f,2950.f,82.f),
  FVector(-910.f,4070.f,82.f),FVector(910.f,4070.f,82.f)
 };
 AddSanctuaryOrnaments(ProductionObelisk,TEXT("SanctuaryProductionObelisks"),
     Obelisks,UE_ARRAY_COUNT(Obelisks),164.f);
 // Four grounded decorative braziers flank the route. Do not add flames
 // or light sources; the existing sanctuary lighting remains authoritative.
 const FVector Braziers[]={
  FVector(-610.f,3100.f,45.f),FVector(610.f,3100.f,45.f),
  FVector(-610.f,3990.f,45.f),FVector(610.f,3990.f,45.f)
 };
 AddSanctuaryOrnaments(ProductionBrazier,TEXT("SanctuaryProductionBraziers"),
     Braziers,UE_ARRAY_COUNT(Braziers),90.f);
 for (const FVector& Position : Lanterns) {
  UPointLightComponent* MoonLight = NewObject<UPointLightComponent>(this);
  if (!IsValid(MoonLight)) continue;
  MoonLight->SetupAttachment(GetRootComponent());
  MoonLight->SetRelativeLocation(Position);
  MoonLight->SetLightColor(FLinearColor(0.32f, 0.56f, 0.92f));
  MoonLight->SetIntensity(550.f);
  MoonLight->SetAttenuationRadius(660.f);
  MoonLight->SetCastShadows(false);
  AddInstanceComponent(MoonLight);
  MoonLight->RegisterComponent();
  SanctuaryMoonLights.Add(MoonLight);
 }

 // Optional lore is readable in the world, never a forced blocking tutorial.
 struct FStoryPlaque { const TCHAR* Id; const TCHAR* Caption; FVector At; };
 const FStoryPlaque Plaques[] = {
  {TEXT("FirstlightOath"), TEXT("THE FIRSTLIGHT OATH\nTHE SIX ROADS HOLD DIFFERENT TRUTHS"),
      FVector(560.f, 3850.f, 180.f)},
  {TEXT("FirstlightWarden"), TEXT("A BROKEN GATE, AN OPEN ROAD\nFOLLOW THE SOUTHERN PASS"),
      FVector(-560.f, 2940.f, 165.f)},
  {TEXT("FirstlightMoon"), TEXT("THE MOON IS SHATTERED\nLET THE WITNESSES SPEAK"),
      FVector(570.f, 4430.f, 165.f)}
 };
 for (const FStoryPlaque& Plaque : Plaques) {
  UTextRenderComponent* LoreMarker =
      NewObject<UTextRenderComponent>(this, FName(Plaque.Id));
  if (!IsValid(LoreMarker)) continue;
  LoreMarker->SetupAttachment(GetRootComponent());
  LoreMarker->SetText(FText::FromString(Plaque.Caption));
  LoreMarker->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
  LoreMarker->SetWorldSize(29.f);
  LoreMarker->SetTextRenderColor(FColor(172, 215, 246));
  LoreMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  LoreMarker->SetGenerateOverlapEvents(false);
  LoreMarker->SetCanEverAffectNavigation(false);
  LoreMarker->SetRelativeLocation(Plaque.At);
  LoreMarker->RegisterComponent();
  SanctuaryGuideSigns.Add(LoreMarker);
 }
}

void AMoonfallArena::CreateRegionalLandmarks() {
 if (!bEnableRegionalLandmarks || !IsValid(DungeonRoad)) return;
 UStaticMesh* Cube=DungeonRoad->GetStaticMesh();
 if (!Cube) return;
 // One mesh batch for six region-specific skylines. Every piece is beyond
 // the road's walkable Y strip, so combat lines and all 30 entrances remain.
 UInstancedStaticMeshComponent* Details=
   NewObject<UInstancedStaticMeshComponent>(this,TEXT("RegionLandmarkDetails"));
 if (!IsValid(Details)) return;
 Details->SetupAttachment(GetRootComponent());
 Details->SetStaticMesh(Cube);
 Details->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Details->SetCollisionResponseToAllChannels(ECR_Ignore);
 Details->SetGenerateOverlapEvents(false);
 Details->SetCastShadow(false);
 Details->SetCanEverAffectNavigation(false);
 Details->SetCullDistances(18000,28000);
 Details->PreAllocateInstancesMemory(6 * 3 * UE_ARRAY_COUNT(MoonfallRoadLandmarks::Placements));
 for (int32 Zone=0;Zone<6;++Zone) {
  const float CenterX=(static_cast<float>(Zone*5+2)-14.5f)*1350.f;
  // Forest spires, foundry stacks, frost monoliths, fractured ash towers:
  // authored silhouettes, not procedural collision terrain.
  const float Height=Zone==1?5.2f:(Zone==3?3.6f:(Zone==4?4.8f:2.7f));
  const float Width=Zone==2?2.7f:(Zone==5?1.1f:1.5f);
  // Every instance sits in an authored side gap between dungeon lanes.
  // Compile-time guards forbid future offsets from entering any chamber.
  for (const MoonfallRoadLandmarks::FPlacement& Spec:
       MoonfallRoadLandmarks::Placements) {
   const float H=FMath::Clamp(Height*Spec.Height,1.f,7.f);
   Details->AddInstance(FTransform(FRotator::ZeroRotator,
      FVector(CenterX+Spec.X,Spec.Y,H*50.f),
      FVector(Width,Width,H)));
   // Two sculpted crown tiers per landmark; no new actors, lights or mesh batch.
   const auto& Art=MoonfallRoadLandmarks::ArtProfiles[Zone];
   const float Top=H*100.f;
   Details->AddInstance(FTransform(FRotator(0.f,Art.CrownYaw,0.f),
      FVector(CenterX+Spec.X,Spec.Y,Top+Art.CrownHeight*50.f),
      FVector(Art.CrownWidth,Art.CrownWidth,Art.CrownHeight)));
   Details->AddInstance(FTransform(FRotator::ZeroRotator,
      FVector(CenterX+Spec.X,Spec.Y,Top+Art.CrownHeight*100.f+Art.TipHeight*50.f),
      FVector(Art.TipWidth,Art.TipWidth,Art.TipHeight)));
  }
 }
 AddInstanceComponent(Details);
 Details->RegisterComponent();
 RegionLandmarkDetails=Details;
 // Six bounded, shadow-free weather lights (one per connected region).
 // Preserve zone identity even if creation of an earlier light fails.
 RegionWeatherLights.SetNum(6);
 LastRegionWeatherPhase=-1;
 LastRegionalCelestialHour=-1;
 for (int32& WeatherId : AppliedRegionWeather) WeatherId=INDEX_NONE;
 for (int32 Zone=0;Zone<6;++Zone) {
  UPointLightComponent* Light=NewObject<UPointLightComponent>(this);
  if (!IsValid(Light)) continue;
  Light->SetupAttachment(GetRootComponent());
  Light->SetRelativeLocation(FVector(
      (static_cast<float>(Zone*5+2)-14.5f)*1350.f,-2500.f,420.f));
  Light->SetAttenuationRadius(3000.f);
  Light->SetCastShadows(false);
  Light->SetIntensity(300.f);
  AddInstanceComponent(Light);
  Light->RegisterComponent();
  RegionWeatherLights[Zone]=Light;
 }
 UpdateRegionWeather(0.f);
}
void AMoonfallArena::UpdateCelestialGlobalLighting(double CelestialTime) {
 if(!bEnableCelestialGlobalLighting||!GetWorld()||!FMath::IsFinite(CelestialTime)||CelestialTime<0.0)return;
 if(!bCelestialLightResolved){
  bCelestialLightResolved=true;
  UDirectionalLightComponent* Selected=nullptr;
  int32 TaggedCount=0;
  // Never create another sun or modify an untagged authored light.
  for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It){
   if(!IsValid(*It)||It->IsActorBeingDestroyed()||!It->ActorHasTag(FName(TEXT("MoonfallCelestial"))))continue;
   ++TaggedCount;
   auto* Light=Cast<UDirectionalLightComponent>(It->GetLightComponent());
   if(IsValid(Light)&&Light->Mobility==EComponentMobility::Movable)Selected=Light;
  }
  if(TaggedCount==1&&IsValid(Selected)&&FMath::IsFinite(Selected->Intensity)&&Selected->Intensity>=0.f){
   CelestialDirectionalLight=Selected;
   CelestialBaseIntensity=Selected->Intensity;
  }
 }
 auto* Light=CelestialDirectionalLight.Get();
 if(!IsValid(Light)||!Light->IsRegistered()||Light->Mobility!=EComponentMobility::Movable)return;
 const int32 Bucket=MoonfallLivingSimulation::CelestialLightBucket(MoonfallLivingSimulation::CelestialMinute(CelestialTime));
 if(LastGlobalLightBucket==Bucket)return;
 LastGlobalLightBucket=Bucket;
 Light->SetIntensity(CelestialBaseIntensity*MoonfallLivingSimulation::GlobalCelestialLightScale(Bucket));
 bCelestialLightApplied=true;
}
void AMoonfallArena::EndPlay(const EEndPlayReason::Type EndPlayReason){
 if(auto* Light=CelestialDirectionalLight.Get()){
  if(bCelestialLightApplied&&IsValid(Light)&&Light->Mobility==EComponentMobility::Movable)
   Light->SetIntensity(CelestialBaseIntensity);
 }
 CelestialDirectionalLight.Reset();
 Super::EndPlay(EndPlayReason);
}
void AMoonfallArena::UpdateWaystationWelfare(const AMoonfallHeroPawn* Hero){
 if(GetNetMode()==NM_DedicatedServer||!bEnableRegionalWaystations||!IsValid(Hero)
    ||Hero->GetWorld()!=GetWorld()||!Hero->IsCompanionPartyRestoreReady()
    ||!IsValid(RegionalWaystationRuins)||RegionalWaystationRuins->GetInstanceCount()!=24)return;
 static const TCHAR* ResidentIds[6]={TEXT("waystation_ashen_scout"),TEXT("waystation_moonveil_scout"),
    TEXT("waystation_hollows_scout"),TEXT("waystation_foundry_scout"),TEXT("waystation_frost_scout"),TEXT("waystation_eclipse_scout")};
 static const TCHAR* Names[6]={TEXT("EMBERWATCH CAMP"),TEXT("SILVERLEAF REFUGE"),TEXT("DEEPSTONE HAVEN"),
    TEXT("SPARKFALL RELAY"),TEXT("WINTERGLASS LODGE"),TEXT("DUSKWATCH REFUGE")};
 const FVector LocalHero=GetActorTransform().InverseTransformPosition(Hero->GetActorLocation());
 if(LocalHero.ContainsNaN())return;
 using namespace MoonfallWorldPolicy;
 for(int32 Zone=0;Zone<6;++Zone){
  const float Center=(static_cast<float>(Zone*5+2)-14.5f)*1350.f;
  if(FVector::DistSquared2D(LocalHero,FVector(Center,-1800.f,0.f))>FMath::Square(2400.f))continue;
  const auto Welfare=WelfareForDeeds(Hero->GetSettlementWelfareScore(FName(ResidentIds[Zone]))+Hero->GetRegionalPoliticalWelfare(Zone));
  const int32 Tier=static_cast<int32>(Welfare);
  const auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>();
  const int32 Government=MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
    static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))?Hero->RecordedChronicleEnding:0;
  const int32 Development=Hero->RegionalDevelopmentRanks.IsValidIndex(Zone)?Hero->RegionalDevelopmentRanks[Zone]:0;
  const int32 Works=MoonfallMoney::DevelopmentWelfare(Development,Government);
  using namespace MoonfallLivingSimulation;
  const auto Security=RegionalSecurity(Government,Zone,IsValid(Mode)?Mode->GetRegionalDanger(Zone):-1,Hero->RegionalTreatyMask,Works,Hero->RegionalEscortRewardMask);
  const auto Outpost=OutpostStage(TerritoryControl(Government,Zone,Security,Hero->RegionalTreatyMask,Works,Hero->RegionalEscortRewardMask));
  const int32 OutpostTier=static_cast<int32>(Outpost);
  if(AppliedWaystationWelfare[Zone]==Tier&&AppliedWaystationOutpost[Zone]==OutpostTier)continue;
  bool bUpdated=true;
  int32 Index=Zone*4;
  for(int32 Side=-1;Side<=1;Side+=2){
   for(int32 End=-1;End<=1;End+=2){
    const float Height=(2.3f+0.14f*Zone+(End==1?0.35f:0.f))*WelfarePillarScale(Welfare)*OutpostPillarScale(Outpost);
    const FTransform Pose(FRotator::ZeroRotator,FVector(Center+300.f*Side,-1800.f+290.f*End,Height*50.f),FVector(0.8f,0.8f,Height));
    bUpdated=RegionalWaystationRuins->UpdateInstanceTransform(Index,Pose,false,Index==Zone*4+3,false)&&bUpdated;
    ++Index;
   }
  }
  if(!bUpdated)continue;
  AppliedWaystationWelfare[Zone]=Tier;
  AppliedWaystationOutpost[Zone]=OutpostTier;
  if(WaystationWelfareSigns.IsValidIndex(Zone)&&IsValid(WaystationWelfareSigns[Zone])){
   const TCHAR* Label=TEXT("STABLE");
   FColor Tint(180,225,245);
   switch(Welfare){
    case SettlementWelfare::Distressed:Label=TEXT("DISTRESSED");Tint=FColor(235,120,110);break;
    case SettlementWelfare::Strained:Label=TEXT("STRAINED");Tint=FColor(240,175,100);break;
    case SettlementWelfare::Recovering:Label=TEXT("RECOVERING");Tint=FColor(150,220,170);break;
    case SettlementWelfare::Thriving:Label=TEXT("THRIVING");Tint=FColor(255,220,130);break;
    default:break;
   }
   const FString Status=Outpost==EOutpost::Unrecorded?FString(Label):FString::Printf(TEXT("%s | %s"),Label,UTF8_TO_TCHAR(OutpostLabel(Outpost)));
   WaystationWelfareSigns[Zone]->SetText(FText::FromString(FString::Printf(TEXT("%s\nSHRINE | RESIDENTS | CONTRACTS\n%s"),Names[Zone],*Status)));
   WaystationWelfareSigns[Zone]->SetTextRenderColor(Tint);
  }
 }
}
void AMoonfallArena::UpdateRegionWeather(float WorldTime,double CelestialTime) {
 if (!FMath::IsFinite(WorldTime) || WorldTime<0.f) return;
 const int32 Phase=MoonfallLivingSimulation::Phase(WorldTime,360.f);
 const int32 Hour=MoonfallLivingSimulation::CelestialHour(MoonfallLivingSimulation::CelestialMinute(CelestialTime));
 const bool bHourChanged=LastRegionalCelestialHour!=Hour;
 if (LastRegionWeatherPhase==Phase && !bHourChanged) return;
 LastRegionWeatherPhase=Phase;
 LastRegionalCelestialHour=Hour;
 for (int32 Zone=0;Zone<RegionWeatherLights.Num() && Zone<6;++Zone) {
  UPointLightComponent* Light=RegionWeatherLights[Zone];
  if (!IsValid(Light)) continue;
  const auto Weather=MoonfallLivingSimulation::WeatherFor(Zone,Phase);
  const int32 WeatherId=static_cast<int32>(Weather);
  // Adjacent phases often share the same weather. Avoid redundant render
  // state updates without changing the authored lighting or phase schedule.
  if (AppliedRegionWeather[Zone]==WeatherId && !bHourChanged) continue;
  FLinearColor Tint(0.66f,0.78f,0.89f);
  float Intensity=300.f;
  switch (Weather) {
   case MoonfallLivingSimulation::EWeather::Ash:
    Tint=FLinearColor(0.94f,0.36f,0.18f);Intensity=420.f;break;
   case MoonfallLivingSimulation::EWeather::Storm:
    Tint=FLinearColor(0.33f,0.43f,0.78f);Intensity=260.f;break;
   case MoonfallLivingSimulation::EWeather::Snow:
    Tint=FLinearColor(0.63f,0.85f,1.f);Intensity=440.f;break;
   case MoonfallLivingSimulation::EWeather::Fog:
    Tint=FLinearColor(0.58f,0.72f,0.78f);Intensity=210.f;break;
   case MoonfallLivingSimulation::EWeather::Rain:
    Tint=FLinearColor(0.42f,0.65f,0.93f);Intensity=310.f;break;
   case MoonfallLivingSimulation::EWeather::Clear:
    Tint=FLinearColor(0.9f,0.78f,0.54f);Intensity=320.f;break;
  }
  // Hour-only updates need not submit an unchanged color to the renderer.
  if(AppliedRegionWeather[Zone]!=WeatherId)Light->SetLightColor(Tint);
  Light->SetIntensity(Intensity*MoonfallLivingSimulation::RegionalCelestialLightScale(Hour));
  AppliedRegionWeather[Zone]=WeatherId;
 }
}
void AMoonfallArena::CreateDamnationScenery(){
 if(GetNetMode()==NM_DedicatedServer||!DungeonRoad||!DungeonRoad->GetStaticMesh()||!DamnationScenery.IsEmpty())return;
 DamnationScenery.SetNum(4);
 for(int32 Phase=1;Phase<=4;++Phase){
  auto* Group=NewObject<UInstancedStaticMeshComponent>(this,FName(*FString::Printf(TEXT("DamnationScenery_%d"),Phase)));
  if(!IsValid(Group))continue;
  Group->SetupAttachment(GetRootComponent());
  Group->SetMobility(EComponentMobility::Movable);
  Group->SetStaticMesh(DungeonRoad->GetStaticMesh());
  Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Group->SetGenerateOverlapEvents(false);
  Group->SetCanEverAffectNavigation(false);
  Group->SetCastShadow(false);
  Group->SetVisibility(false);
  Group->PreAllocateInstancesMemory(MoonfallAscendant::RealmPieceCount);
  for(int32 I=0;I<MoonfallAscendant::RealmPieceCount;++I){
   const auto P=MoonfallAscendant::RealmPiece(Phase,I);
   Group->AddInstance(FTransform(FRotator(P.Pitch,P.Yaw,P.Roll),FVector(P.X,P.Y,P.Z),FVector(P.SX,P.SY,P.SZ)));
  }
  DamnationScenery[Phase-1]=Group;
  AddInstanceComponent(Group);
  Group->RegisterComponent();
 }
}
bool AMoonfallArena::CreateDamnationDistricts(){
 if(!bExpandDamnationDistricts||!GetWorld()||!DungeonRoad||!DungeonRoad->GetStaticMesh())return false;
 using namespace MoonfallAscendant;
 // One static collision batch for all district floors and architecture.
 auto* Blocks=NewObject<UInstancedStaticMeshComponent>(this,TEXT("DamnationDistrictBlocks"));
 if(!IsValid(Blocks))return false;
 Blocks->SetupAttachment(GetRootComponent());
 Blocks->SetMobility(EComponentMobility::Static);
 Blocks->SetStaticMesh(DungeonRoad->GetStaticMesh());
 Blocks->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 Blocks->SetCollisionResponseToAllChannels(ECR_Block);
 Blocks->PreAllocateInstancesMemory(DistrictCount+DistrictWallCount-3+ReliquaryBlockCount);
 for(const auto& D:Districts)
  Blocks->AddInstance(FTransform(FRotator::ZeroRotator,FVector(D.X,D.Y,-60),FVector(D.SX,D.SY,1)));
 for(int i=0;i<DistrictWallCount;++i){
  if(!RetainDistrictWall(i,true))continue;
  const auto& B=DistrictWalls[i];
  Blocks->AddInstance(FTransform(FRotator::ZeroRotator,FVector(B.X,B.Y,B.Z),FVector(B.SX,B.SY,B.SZ)));
 }
 for(const auto& B:ReliquaryBlocks)
  Blocks->AddInstance(FTransform(FRotator::ZeroRotator,FVector(B.X,B.Y,B.Z),FVector(B.SX,B.SY,B.SZ)));
 AddInstanceComponent(Blocks);Blocks->RegisterComponent();
 if(!Blocks->IsRegistered()||Blocks->GetInstanceCount()!=DistrictCount+DistrictWallCount-3+ReliquaryBlockCount){
  Blocks->DestroyComponent();return false;
 }
 bDamnationReliquariesReady=true;
 if(GetNetMode()!=NM_DedicatedServer){
  for(int i=0;i<DistrictCount;++i){
   const auto& D=Districts[i];
   auto* Sign=NewObject<UTextRenderComponent>(this,FName(*FString::Printf(TEXT("DamnationDistrictSign_%d"),i)));
   if(!IsValid(Sign))continue;
   Sign->SetupAttachment(GetRootComponent());
   Sign->SetRelativeLocation(FVector(D.X,D.Y+1900.f,360.f));
   Sign->SetRelativeRotation(FRotator(0,-90,0));
   Sign->SetHorizontalAlignment(EHTA_Center);
   Sign->SetWorldSize(70.f);
   Sign->SetText(FText::FromString(UTF8_TO_TCHAR(D.Name)));
   Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Sign->SetCanEverAffectNavigation(false);
   AddInstanceComponent(Sign);Sign->RegisterComponent();
  }
 }
 return true;
}
void AMoonfallArena::CreateDamnationForecourt(){
 if(!bEnableDamnationForecourt||bDamnationForecourtReady||DamnationEntranceAnchor||DamnationReturnAnchor
    ||!GetWorld()||!DungeonRoad||!DungeonRoad->GetStaticMesh())return;
 // The floor must satisfy the same static walkable-surface check as an
 // authored return anchor. All other pieces reuse fixed block geometry.
 auto* Floor=NewObject<UStaticMeshComponent>(this,TEXT("DamnationForecourtFloor"));
 if(!IsValid(Floor))return;
 const auto& P=MoonfallAscendant::ForecourtBlocks[0];
 Floor->SetupAttachment(GetRootComponent());
 Floor->SetStaticMesh(DungeonRoad->GetStaticMesh());
 Floor->SetRelativeLocation(FVector(P.X,P.Y,P.Z));
 Floor->SetRelativeScale3D(FVector(P.SX,P.SY,P.SZ));
 Floor->SetMobility(EComponentMobility::Static);
 Floor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 Floor->SetCollisionResponseToAllChannels(ECR_Block);
 AddInstanceComponent(Floor);Floor->RegisterComponent();
 if(!Floor->IsRegistered())return;
 const bool bExpanded=CreateDamnationDistricts();
 for(int i=1;i<MoonfallAscendant::ForecourtBlockCount;++i){
  if(!MoonfallAscendant::RetainForecourtBlock(i,bExpanded))continue;
  const auto& B=MoonfallAscendant::ForecourtBlocks[i];
  CreateBlock(FVector(B.X,B.Y,B.Z),FVector(B.SX,B.SY,B.SZ));
 }
 bDamnationForecourtReady=true;
 if(bExpanded)PopulateDamnationDistricts();
 if(GetNetMode()!=NM_DedicatedServer){
  auto* Sign=NewObject<UTextRenderComponent>(this,TEXT("DamnationForecourtSign"));
  if(IsValid(Sign)){
   Sign->SetupAttachment(GetRootComponent());
   Sign->SetRelativeLocation(FVector(0,-6000,450));
   Sign->SetRelativeRotation(FRotator(0,-90,0));
   Sign->SetHorizontalAlignment(EHTA_Center);
   Sign->SetWorldSize(65.f);
   Sign->SetText(FText::FromString(TEXT("DOM THE HELL KING | GATE OF DAMNATION")));
   Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Sign->SetCanEverAffectNavigation(false);
   AddInstanceComponent(Sign);Sign->RegisterComponent();
  }
 }
}
void AMoonfallArena::PopulateDamnationDistricts(){
 if(!HasAuthority()||!GetWorld()||GetNetMode()!=NM_Standalone||!bDamnationForecourtReady)return;
 namespace D=MoonfallDamnationDistrictQuest;
 for(int i=0;i<3;++i){
  const auto& Site=D::Sites[i];
  if(bDamnationReliquariesReady&&!DistrictReliquaries[i].IsValid()){
   const auto& R=D::Reliquaries[i];
   if(MoonfallAscendant::ReliquaryPathClear(R.X,R.Y)){
    const FTransform Spawn(GetActorRotation(),GetActorTransform().TransformPosition(FVector(R.X,R.Y,60.f)));
    auto* NPC=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(AMoonfallWorldNPC::StaticClass(),Spawn,this,nullptr,
      ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
    if(IsValid(NPC)){
     NPC->DisplayName=FText::FromString(FString::Printf(TEXT("%s Keeper"),UTF8_TO_TCHAR(R.Name)));
     NPC->Greeting=FText::FromString(TEXT("Only the witness's testimony reveals this relic's meaning."));
     NPC->ResidentId=FName(*FString::Printf(TEXT("DamnationReliquary_%d"),i));
     NPC->SocialRole=FName(TEXT("QuestGiver"));NPC->bEssentialQuestGiver=true;
     NPC->bUsePersonalityRoutines=false;NPC->bAllowLocalScoutGuidance=false;NPC->InteractRange=250.f;
     NPC->Tags.AddUnique(FName(TEXT("MoonfallDamnationDistrictResident")));
     DistrictReliquaries[i]=NPC;NPC->FinishSpawning(Spawn);
    }
   }
  }
  for(int witness=0;witness<2;++witness){
   auto& Slot=witness?DistrictWitnesses[i]:DistrictKeepers[i];
   if(Slot.IsValid())continue;
   const FVector Local(witness?Site.WX:Site.KX,witness?Site.WY:Site.KY,60.f);
   if(!MoonfallAscendant::DistrictPathClear(Local.X,Local.Y))continue;
   const FTransform Spawn(GetActorRotation(),GetActorTransform().TransformPosition(Local));
   auto* NPC=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(AMoonfallWorldNPC::StaticClass(),Spawn,this,nullptr,
       ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
   if(!IsValid(NPC))continue;
   NPC->DisplayName=FText::FromString(UTF8_TO_TCHAR(witness?Site.Witness:Site.Keeper));
   NPC->Greeting=FText::FromString(UTF8_TO_TCHAR(witness?"There is more to Dom's history than his crown.":Site.Clue));
   NPC->ResidentId=FName(*FString::Printf(TEXT("DamnationDistrict_%d_%d"),i,witness));
   NPC->SocialRole=FName(TEXT("QuestGiver"));NPC->bEssentialQuestGiver=true;
   NPC->bUsePersonalityRoutines=false;NPC->bAllowLocalScoutGuidance=false;NPC->InteractRange=300.f;
   NPC->Tags.AddUnique(FName(TEXT("MoonfallDamnationDistrictResident")));
   Slot=NPC;NPC->FinishSpawning(Spawn);
  }
 }
}
bool AMoonfallArena::IsDamnationDistrictEvidenceAuthorized(int32 District,int32 Evidence) const{
 return HasAuthority()&&bDamnationForecourtReady&&bExpandDamnationDistricts&&
     FeaturedDivineBossId==FName(TEXT("heaven_hell_ascendant"))&&District>=0&&District<3&&Evidence>=0&&Evidence<=2&&
     AuthorizedDistrict==District&&AuthorizedEvidence==Evidence;
}
bool AMoonfallArena::IsDamnationTreasureAuthorized(int32 District) const{
 return HasAuthority()&&bDamnationForecourtReady&&bDamnationReliquariesReady&&
  FeaturedDivineBossId==FName(TEXT("heaven_hell_ascendant"))&&District>=0&&District<3&&AuthorizedTreasure==District;
}
bool AMoonfallArena::CanBrokerDamnationAccord(const AMoonfallWorldNPC* Resident,const AMoonfallHeroPawn* Hero) const{
 return HasAuthority()&&bDamnationForecourtReady&&bExpandDamnationDistricts&&IsValid(Resident)&&
  Resident==DistrictKeepers[2].Get()&&IsValid(Hero)&&Hero->GetWorld()==GetWorld()&&
  Hero->DamnationAllegiance==0&&MoonfallDamnationDistrictQuest::Completed(Hero->GetDamnationDistrictEvidence())==3;
}
bool AMoonfallArena::IsDamnationAllegianceAuthorized(int32 Choice) const{
 return HasAuthority()&&bDamnationForecourtReady&&bExpandDamnationDistricts&&Choice>=1&&Choice<=3&&AuthorizedAllegiance==Choice;
}
bool AMoonfallArena::ChooseDamnationAllegiance(AMoonfallWorldNPC* Resident,AMoonfallHeroPawn* Hero,int32 Choice){
 if(!CanBrokerDamnationAccord(Resident,Hero)||!Resident->CanHeroInteract(Hero)||
   UGameplayStatics::GetPlayerPawn(this,0)!=Hero||Choice<1||Choice>3)return false;
 TGuardValue<int32> Guard(AuthorizedAllegiance,Choice);
 return Hero->CommitDamnationAllegiance(this,Choice);
}
bool AMoonfallArena::TalkDamnationDistrict(AMoonfallWorldNPC* Resident,AMoonfallHeroPawn* Hero,FText& Reply){
 namespace D=MoonfallDamnationDistrictQuest;
 if(!HasAuthority()||!GetWorld()||GetNetMode()!=NM_Standalone||!IsValid(Resident)||!IsValid(Hero)||
    Resident->GetOwner()!=this||Hero->GetWorld()!=GetWorld()||!Resident->CanHeroInteract(Hero)||
    UGameplayStatics::GetPlayerPawn(this,0)!=Hero||!bDamnationForecourtReady||!bExpandDamnationDistricts)return false;
 for(int i=0;i<3;++i){
  if(DistrictReliquaries[i].Get()==Resident){
   const auto& R=D::Reliquaries[i];
   if(!D::Has(Hero->GetDamnationDistrictEvidence(),i,D::Evidence::Testimony))
    Reply=FText::FromString(TEXT("First uncover this district's testimony."));
   else if(Hero->DamnationTreasureMask&(1<<i))Reply=FText::FromString(UTF8_TO_TCHAR(R.Lore));
   else {
    TGuardValue<int32> G(AuthorizedTreasure,i);
    if(Hero->ClaimDamnationTreasure(this,i))Reply=FText::FromString(FString(UTF8_TO_TCHAR(R.Lore))+TEXT(" | Reliquary recovered."));
    else Reply=FText::FromString(TEXT("The reward could not be saved. Speak again."));
   }
   return true;
  }
  const bool keeper=DistrictKeepers[i].Get()==Resident,witness=DistrictWitnesses[i].Get()==Resident;
  if(!keeper&&!witness)continue;
  const auto Commit=[&](D::Evidence E){
   TGuardValue<int32> G1(AuthorizedDistrict,i),G2(AuthorizedEvidence,int(E));
   return Hero->CommitDamnationDistrictEvidence(this,i,int(E));
  };
  const auto& Site=D::Sites[i];
  int Mask=Hero->GetDamnationDistrictEvidence();
  if(keeper&&!D::Has(Mask,i,D::Evidence::Clue)){
   if(!Commit(D::Evidence::Clue)){Reply=FText::FromString(TEXT("Your investigation could not be saved. Speak again."));return true;}
   Mask=Hero->GetDamnationDistrictEvidence();
  }
  if((DistrictDefeatedRuntime&(1<<i))&&!D::Has(Mask,i,D::Evidence::Guard)){
   Commit(D::Evidence::Guard);Mask=Hero->GetDamnationDistrictEvidence();
  }
  if(witness&&D::Has(Mask,i,D::Evidence::Clue)&&D::Has(Mask,i,D::Evidence::Guard)&&!D::Has(Mask,i,D::Evidence::Testimony)){
   if(!Commit(D::Evidence::Testimony)){Reply=FText::FromString(TEXT("Your testimony could not be saved. Speak again."));return true;}
   Mask=Hero->GetDamnationDistrictEvidence();
  }
  if(keeper&&D::Has(Mask,i,D::Evidence::Clue)&&!D::Has(Mask,i,D::Evidence::Guard)&&
     !(DistrictDefeatedRuntime&(1<<i))&&!DistrictGuardians[i].IsValid()){
   const FVector Local(Site.GX,Site.GY,60.f);
   if(MoonfallAscendant::DistrictPathClear(Local.X,Local.Y)){
    const FTransform Spawn(GetActorRotation(),GetActorTransform().TransformPosition(Local));
    auto* Enemy=GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(AMoonfallEnemy::StaticClass(),Spawn,this,nullptr,
       ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
    if(IsValid(Enemy)){
     Enemy->bElite=true;Enemy->bBoss=false;Enemy->RaceId=3+i;Enemy->TacticalPersonality=i+1;
     Enemy->Health*=1.4f;Enemy->Tags.AddUnique(FName(TEXT("MoonfallDamnationDistrictGuardian")));
     DistrictGuardians[i]=Enemy;Enemy->FinishSpawning(Spawn);
    }
   }
  }
  if(D::Has(Mask,i,D::Evidence::Testimony)){
   FString Line=UTF8_TO_TCHAR(Site.Secret);
   if(bDamnationReliquariesReady)Line+=FString(TEXT(" "))+UTF8_TO_TCHAR(D::Reliquaries[i].Hint);
   if(D::Completed(Mask)==3)Line+=TEXT(" The three accounts are united. Dom's broken oath binds all three districts.");
   const int Choice=Hero->DamnationAllegiance;
   if(Choice>=1&&Choice<=3)Line+=FString(TEXT(" "))+UTF8_TO_TCHAR(MoonfallDamnationPolitics::Reaction(Choice,i));
   else if(D::Completed(Mask)==3)Line+=TEXT(" Speak to the Crown Chronicler to decide the oath's future.");
   Reply=FText::FromString(Line);
  }else if(D::Has(Mask,i,D::Evidence::Guard))Reply=FText::FromString(TEXT("The guardian has fallen. Seek the district witness."));
  else if(witness&&!D::Has(Mask,i,D::Evidence::Clue))Reply=FText::FromString(TEXT("Speak to the district keeper first."));
  else Reply=FText::FromString(UTF8_TO_TCHAR(Site.Clue));
  return true;
 }
 return false;
}
void AMoonfallArena::NotifyDamnationDistrictDefeat(const AMoonfallEnemy* Enemy){
 if(!HasAuthority()||!GetWorld()||!IsValid(Enemy)||Enemy->GetOwner()!=this||
    !FMath::IsFinite(Enemy->Health)||Enemy->Health>0.f)return;
 for(int i=0;i<3;++i){
  if(DistrictGuardians[i].Get()!=Enemy)continue;
  DistrictDefeatedRuntime|=1<<i;
  if(auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0))){
   TGuardValue<int32> G1(AuthorizedDistrict,i),G2(AuthorizedEvidence,1);
   Hero->CommitDamnationDistrictEvidence(this,i,1);
  }
  return;
 }
}
bool AMoonfallArena::GetDamnationPortalPoints(FVector& Entrance,FVector& ReturnPoint) const{
 Entrance=ReturnPoint=FVector::ZeroVector;
 if(!GetWorld()||FeaturedDivineBossId!=FName(TEXT("heaven_hell_ascendant")))return false;
 if(IsValid(DamnationEntranceAnchor.Get())&&IsValid(DamnationReturnAnchor.Get())&&
    DamnationEntranceAnchor->GetWorld()==GetWorld()&&DamnationReturnAnchor->GetWorld()==GetWorld()){
  Entrance=DamnationEntranceAnchor->GetActorLocation();ReturnPoint=DamnationReturnAnchor->GetActorLocation();
 }else if(bDamnationForecourtReady&&!DamnationEntranceAnchor&&!DamnationReturnAnchor){
  Entrance=GetActorTransform().TransformPosition(FVector(0,MoonfallAscendant::ForecourtEntranceY,120));
  ReturnPoint=GetActorTransform().TransformPosition(FVector(0,MoonfallAscendant::ForecourtReturnY,120));
 }else return false;
 return !Entrance.ContainsNaN()&&!ReturnPoint.ContainsNaN();
}
void AMoonfallArena::CreateDamnationRealm(){
 if(!GetWorld()||!DungeonRoad||!DungeonRoad->GetStaticMesh())return;
 // Dedicated realm geometry stays fixed, including static portal floors.
 if(bEnableDamnationForecourt&&GetRootComponent())GetRootComponent()->SetMobility(EComponentMobility::Static);
 // Fixed, fully enclosed arena; collision never shifts under the player.
 CreateBlock(FVector(0,0,-60),FVector(36,36,1));
 CreateBlock(FVector(-1800,0,150),FVector(1,36,4.2f));
 CreateBlock(FVector(1800,0,150),FVector(1,36,4.2f));
 CreateBlock(FVector(0,-1800,150),FVector(36,1,4.2f));
 CreateBlock(FVector(0,1800,150),FVector(36,1,4.2f));
 for(int Side:{-1,1}){
  for(int End:{-1,1}){
   CreateBlock(FVector(Side*1050.f,End*950.f,180.f),FVector(1.5f,1.5f,3.8f));
   CreateBlock(FVector(Side*1450.f,End*1450.f,270.f),FVector(1.1f,1.1f,5.6f));
  }
 }
 CreateDamnationForecourt();
 // One visual theme per phase, without changing combat collision.
 CreateDamnationScenery();
 if(GetNetMode()!=NM_DedicatedServer){
  for(int32 I=0;I<4;++I){
   auto* Light=NewObject<UPointLightComponent>(this,FName(*FString::Printf(TEXT("DamnationLight_%d"),I)));
   if(!IsValid(Light))continue;
   Light->SetupAttachment(GetRootComponent());
   Light->SetRelativeLocation(FVector(I%2==0?-1100.f:1100.f,I<2?-1100.f:1100.f,320.f));
   Light->SetMobility(EComponentMobility::Movable);
   Light->SetCastShadows(false);
   Light->SetAttenuationRadius(1650.f);
   Light->SetIntensity(0.f);
   AddInstanceComponent(Light);
   Light->RegisterComponent();
   DamnationLights.Add(Light);
  }
  auto* Sign=NewObject<UTextRenderComponent>(this,TEXT("DamnationStage"));
  if(IsValid(Sign)){
   Sign->SetupAttachment(GetRootComponent());
   Sign->SetRelativeLocation(FVector(0.f,1660.f,350.f));
   Sign->SetRelativeRotation(FRotator(0.f,-90.f,0.f));
   Sign->SetHorizontalAlignment(EHTA_Center);
   Sign->SetWorldSize(65.f);
   Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Sign->SetCanEverAffectNavigation(false);
   Sign->SetText(FText::FromString(TEXT("THE GATE OF DAMNATION")));
   AddInstanceComponent(Sign);
   Sign->RegisterComponent();
   DamnationStageSign=Sign;
  }
 }
 if(!HasAuthority())return;
 const FTransform SpawnTransform(GetActorRotation(),GetActorTransform().TransformPosition(FVector(0.f,420.f,60.f)));
 auto* Enemy=GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(AMoonfallEnemy::StaticClass(),SpawnTransform,this,nullptr,
   ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
 if(!IsValid(Enemy))return;
 Enemy->bElite=true;
 Enemy->bBoss=true;
 Enemy->DivineBossId=FName(TEXT("heaven_hell_ascendant"));
 Enemy->DivineBossTitle=FText::FromString(TEXT("Dom the Hell King"));
 Enemy->DivineBossRegion=FName(UTF8_TO_TCHAR(MoonfallAscendant::RealmId));
 Enemy->Tags.Add(FName(TEXT("DivineWorldBoss")));
 Enemy->Health*=5.f;
 Enemy->AttackCooldown*=1.15f;
 Enemy->DivineRealmOwner=this;
 DamnationBoss=Enemy;
 Enemy->FinishSpawning(SpawnTransform);
}
void AMoonfallArena::ApplyDamnationPhase(const AMoonfallEnemy* Boss,int32 Phase){
 if(!IsValid(Boss)||DamnationBoss.Get()!=Boss||!Boss->IsAscendantBoss()
    ||bDamnationDefeated||Phase<1||Phase>4||Phase<=DamnationPhase)return;
 DamnationPhase=Phase;
 if(Phase>=2)
  if(auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0)))
   Hero->AdvanceDamnationQuest(this,Phase+1);
 for(int32 I=0;I<DamnationScenery.Num();++I)
  if(auto* Group=DamnationScenery[I].Get())Group->SetVisibility(I==Phase-1);
 for(int32 I=0;I<DamnationLights.Num();++I){
  auto* Light=DamnationLights[I].Get();
  if(!IsValid(Light))continue;
  const auto V=MoonfallAscendant::RealmLight(Phase,I);
  Light->SetLightColor(FLinearColor(V.R,V.G,V.B));
  Light->SetIntensity(V.Intensity);
 }
 if(IsValid(DamnationStageSign))
  DamnationStageSign->SetText(FText::FromString(FString::Printf(TEXT("THE GATE OF DAMNATION | %s"),
    UTF8_TO_TCHAR(MoonfallAscendant::RealmStage(Phase)))));
}
void AMoonfallArena::NotifyDamnationVictory(const AMoonfallEnemy* Boss){
 if(!HasAuthority()||!IsValid(Boss)||DamnationBoss.Get()!=Boss||!Boss->IsAscendantBoss()
    ||bDamnationDefeated||!FMath::IsFinite(Boss->Health)||Boss->Health>0.f)return;
 bDamnationDefeated=true;
 ApplyDamnationVictoryPresentation();
 if(auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0)))
  Hero->RecordDamnationVictory(this);
}
void AMoonfallArena::ApplyDamnationVictoryPresentation(){
 for(auto& Group:DamnationScenery)
  if(IsValid(Group.Get()))Group->SetVisibility(false);
 for(auto& Entry:DamnationLights)
  if(auto* Light=Entry.Get()){
   Light->SetLightColor(FLinearColor(.8f,.72f,.55f));
   Light->SetIntensity(650.f);
  }
 if(IsValid(DamnationStageSign))
  DamnationStageSign->SetText(FText::FromString(TEXT("THE GATE OF DAMNATION | DOM DEFEATED")));
}
bool AMoonfallArena::TryEnterDamnation(AMoonfallHeroPawn* Hero){
 return TryDamnationTravel(Hero,false);
}
bool AMoonfallArena::TryLeaveDamnation(AMoonfallHeroPawn* Hero){
 return TryDamnationTravel(Hero,true);
}
bool AMoonfallArena::TryClaimDamnationLegendary(AMoonfallHeroPawn* Hero){
 if(!HasAuthority()||!IsValid(Hero)||Hero->GetWorld()!=GetWorld()
    ||FeaturedDivineBossId!=FName(TEXT("heaven_hell_ascendant"))||!Hero->HasDamnationVictory())return false;
 const bool bNearInside=MoonfallAscendant::PortalNear(FVector::DistSquared(Hero->GetActorLocation(),GetStartingSanctuaryLocation()));
 FVector Entrance,ReturnPoint;
 const bool bNearOutside=GetDamnationPortalPoints(Entrance,ReturnPoint)&&
    MoonfallAscendant::PortalNear(FVector::DistSquared(Hero->GetActorLocation(),Entrance));
 if(!bNearInside&&!bNearOutside)return false;
 if(!bDamnationDefeated){
  bDamnationDefeated=true;
  if(auto* Boss=DamnationBoss.Get())Boss->Destroy();
  DamnationBoss.Reset();
  ApplyDamnationVictoryPresentation();
 }
 return Hero->ClaimDamnationLegendary(this);
}
bool AMoonfallArena::TryDamnationTravel(AMoonfallHeroPawn* Hero,bool bExit){
 if(!HasAuthority()||!GetWorld()||GetNetMode()!=NM_Standalone||!IsValid(Hero)
    ||Hero->GetWorld()!=GetWorld())return false;
 FVector Entrance,Outside;
 if(!GetDamnationPortalPoints(Entrance,Outside))return false;
 if(FeaturedDivineBossId!=FName(TEXT("heaven_hell_ascendant")))return false;
 if(Hero->HasDamnationVictory()&&!bDamnationDefeated){
  bDamnationDefeated=true;
  if(auto* Boss=DamnationBoss.Get())Boss->Destroy();
  DamnationBoss.Reset();
  ApplyDamnationVictoryPresentation();
 }
 const bool bRealmReady=FeaturedDivineBossId==FName(TEXT("heaven_hell_ascendant"))
    &&(DamnationBoss.IsValid()||bDamnationDefeated);
 const FVector Inside=GetStartingSanctuaryLocation();
 const FVector Approach=bExit?Inside:Entrance;
 if(Inside.ContainsNaN()||Outside.ContainsNaN()||Approach.ContainsNaN()
    ||FVector::DistSquared(Inside,Outside)<FMath::Square(4000.f)
    ||FVector::DistSquared(Inside,Entrance)<FMath::Square(4000.f))return false;
 const bool bNear=MoonfallAscendant::PortalNear(FVector::DistSquared(Hero->GetActorLocation(),Approach));
 if(!MoonfallAscendant::PortalAllowed(bExit,bRealmReady,bDamnationDefeated,Hero->CanUseDamnationPortal(),bNear))return false;
 if(!bExit){
  Hero->AdvanceDamnationQuest(this,1);
  if(Hero->GetDamnationSealCount()<MoonfallAscendant::RequiredSeals)return false;
 }
 // Retry a failed completion save, but never trap the player if disk writes fail.
 if(bExit&&bDamnationDefeated){
  Hero->RecordDamnationVictory(this);
  TryClaimDamnationLegendary(Hero);
 }
 if(!Hero->TryDamnationPortalTravel(bExit?Outside:Inside))return false;
 if(IsValid(Hero)&&!Hero->IsActorBeingDestroyed()){
  if(!bExit)Hero->AdvanceDamnationQuest(this,2);
  else if(bDamnationDefeated)Hero->AdvanceDamnationQuest(this,6);
 }
 return true;
}
void AMoonfallArena::BeginPlay() {
 Super::BeginPlay();
 if(FeaturedDivineBossId==FName(TEXT("heaven_hell_ascendant"))){
  CreateDamnationRealm();
  return;
 }
 CreateBlock(FVector(0,0,-60),FVector(30,30,1));
 CreateBlock(FVector(1500,0,200),FVector(1,30,5));
 CreateBlock(FVector(-1500,0,200),FVector(1,30,5));
 // The northern gate only opens if there is actual sanctuary terrain.
 // Opted-out authored arenas must retain their original solid northern wall.
 if (bEnableStartingSanctuary) {
  // Two wall segments leave the same 400-unit walking corridor as the south gate.
  CreateBlock(FVector(-850,1500,200),FVector(13,1,5));
  CreateBlock(FVector(850,1500,200),FVector(13,1,5));
  // One continuous walkable surface, with no level transition or loading door.
  CreateBlock(FVector(0,1850,-20),FVector(5,10,0.4f));
  CreateBlock(FVector(0,3500,-60),FVector(24,23,1));
  // Ruined outer walls stop before the central exit toward the old Crossroads.
  CreateBlock(FVector(-1200,3500,130),FVector(1,23,3.6f));
  CreateBlock(FVector(1200,3500,130),FVector(1,23,3.6f));
  CreateBlock(FVector(-650,4600,130),FVector(10,1,3.6f));
  CreateBlock(FVector(650,4600,130),FVector(10,1,3.6f));
  // Four moonstone relic plinths frame the initial shrine without collision
  // near the new-player spawn. Geometry is static and never ticks.
  CreateBlock(FVector(-900,3850,60),FVector(1.3f,1.3f,2.4f));
  CreateBlock(FVector(900,3850,60),FVector(1.3f,1.3f,2.4f));
  CreateBlock(FVector(-900,2800,60),FVector(1.3f,1.3f,2.4f));
  CreateBlock(FVector(900,2800,60),FVector(1.3f,1.3f,2.4f));
  CreateSanctuaryAtmosphere();
 } else {
  // Avoid an exit into empty world space when the sanctuary is disabled.
  CreateBlock(FVector(0,1500,200),FVector(30,1,5));
 }
 // Southern gate: a 400-unit opening aligns with the walkable dungeon road.
 // Split only this boundary; retain divine encounters, NPCs and shrine layout.
 CreateBlock(FVector(-850,-1500,200),FVector(13,1,5));
 CreateBlock(FVector(850,-1500,200),FVector(13,1,5));
 // Ground bridge between arena Y=-1500 and first dungeon floor edge Y=-2500.
 // Same top surface (Z=0) as the dungeon; no teleport or level load.
 CreateBlock(FVector(0,-2000,-20),FVector(5,10,0.4f));
 // Instanced, flat east/west road. Every one of the 30 entrances overlaps
 // the road by 200 units; the south arena bridge joins it at the center.
 // Only 30 mesh instances, not 30 extra actors or dynamic pathfinding ticks.
 DungeonRoad->ClearInstances();
 DungeonRoad->PreAllocateInstancesMemory(30);
 for (int32 Slot = 0; Slot < 30; ++Slot) {
  const float X = (static_cast<float>(Slot) - 14.5f) * 1350.f;
  DungeonRoad->AddInstance(FTransform(FRotator::ZeroRotator,
    FVector(X, -2500.f, -20.f), FVector(13.5f, 9.f, 0.4f)));
 }
 // Bounded silhouette landmarks and nonshadow weather lights, outside the road.
 CreateRegionalLandmarks();
 // One readable sign for each five-dungeon zone. UI/map code can also obtain
 // exact entrance positions from the game mode without scanning actors.
 // Noncolliding components cost no Tick and do not obstruct the road.
 for (int32 Zone = 0; Zone < 6; ++Zone) {
  UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(
    this, FName(*FString::Printf(TEXT("DungeonZoneSign_%d"), Zone + 1)));
  if (!IsValid(Sign)) continue;
  Sign->SetupAttachment(GetRootComponent());
  Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Sign->SetGenerateOverlapEvents(false);
  Sign->SetCanEverAffectNavigation(false);
  static const TCHAR* RegionNames[6] = {TEXT("ASHEN WILDS"), TEXT("MOONVEIL FOREST"), TEXT("HOLLOW DEPTHS"), TEXT("IRON FOUNDRY"), TEXT("FROSTBOUND REACH"), TEXT("ECLIPSE WASTES")};
  Sign->SetText(FText::FromString(FString::Printf(TEXT("%s | DUNGEONS %d-%d"), RegionNames[Zone], Zone * 5 + 1, Zone * 5 + 5)));
  Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
  Sign->SetWorldSize(65.f);
  Sign->SetTextRenderColor(FColor(114, 210, 236));
  const float ZoneCenterX = (static_cast<float>(Zone * 5 + 2) - 14.5f) * 1350.f;
  Sign->SetRelativeLocation(FVector(ZoneCenterX, -2500.f, 120.f));
  // Initialize before registration to avoid a post-register transform update.
  Sign->RegisterComponent();
  DungeonZoneSigns.Add(Sign);
 }
 // Six optional regional waystations share the dungeon road instead of
 // creating isolated maps, fast-travel loading screens or per-frame ticks.
 // Platform north edge stays safely away from the southern dungeon entrances;
 // its south edge overlaps the road by 230 units at the same floor height.
 if (bEnableRegionalWaystations && GetWorld() && RegionalWaystationFloors
     && RegionalWaystationRuins && RegionalWaystationFloors->GetStaticMesh()) {
  struct FWaystationSite {
   const TCHAR* Name;
   const TCHAR* ShrineId;
   const TCHAR* ShrineTitle;
   const TCHAR* ScoutId;
   const TCHAR* ScoutName;
   const TCHAR* CompanionId;
   const TCHAR* CompanionName;
   const TCHAR* Faction;
   const TCHAR* CompanionRole;
   const TCHAR* ScoutGreeting;
   const TCHAR* CompanionGreeting;
   int32 ScoutRace;
   int32 CompanionRace;
  };
  // Stable IDs deliberately differ from the four pre-existing shrines and
  // from the twelve Crossroads residents. Their existing persisted quest
  // and bond maps can store these residents without a new save version.
  static const FWaystationSite Sites[6] = {
   {TEXT("EMBERWATCH CAMP"), TEXT("waystation_ashen"), TEXT("Emberwatch Shrine"),
    TEXT("waystation_ashen_scout"), TEXT("Cinder Runner"),
    TEXT("waystation_ashen_artisan"), TEXT("Ashforge Keeper"),
    TEXT("AshenClans"), TEXT("Merchant"),
    TEXT("Ashen paths are unsafe beyond the third dungeon. Stay near the beacons."),
    TEXT("Trade salvage here before the ash storms return."), 5, 3},
   {TEXT("SILVERLEAF REFUGE"), TEXT("waystation_moonveil"), TEXT("Silverleaf Shrine"),
    TEXT("waystation_moonveil_scout"), TEXT("Mira Fernstep"),
    TEXT("waystation_moonveil_scholar"), TEXT("Selune Whisper"),
    TEXT("VerdantCircle"), TEXT("Scholar"),
    TEXT("The forest remembers each traveler who leaves the road."),
    TEXT("I study the old moon-runes hidden in these groves."), 2, 1},
   {TEXT("DEEPSTONE HAVEN"), TEXT("waystation_hollows"), TEXT("Deepstone Shrine"),
    TEXT("waystation_hollows_scout"), TEXT("Nox Tunnelwatch"),
    TEXT("waystation_hollows_tinker"), TEXT("Dara Flint"),
    TEXT("StoneHearth"), TEXT("Tinker"),
    TEXT("Deep tunnels shift. Return here before the lanterns fade."),
    TEXT("I can repair your kit when my workshop opens."), 3, 6},
   {TEXT("SPARKFALL RELAY"), TEXT("waystation_foundry"), TEXT("Sparkfall Shrine"),
    TEXT("waystation_foundry_scout"), TEXT("Kora Spark"),
    TEXT("waystation_foundry_tinker"), TEXT("Mek Ironhand"),
    TEXT("StoneHearth"), TEXT("Tinker"),
    TEXT("The foundry roars again. Mind the broken machinery."),
    TEXT("Bring me salvage from the ironworks when you return."), 6, 3},
   {TEXT("WINTERGLASS LODGE"), TEXT("waystation_frost"), TEXT("Winterglass Shrine"),
    TEXT("waystation_frost_scout"), TEXT("Eira Froststep"),
    TEXT("waystation_frost_scholar"), TEXT("Orin Snowbind"),
    TEXT("MoonCoven"), TEXT("Scholar"),
    TEXT("The frozen trail is safe only near these lights."),
    TEXT("The ice preserves stories older than our shrines."), 10, 1},
   {TEXT("DUSKWATCH REFUGE"), TEXT("waystation_eclipse"), TEXT("Duskwatch Shrine"),
    TEXT("waystation_eclipse_scout"), TEXT("Sable Nightroad"),
    TEXT("waystation_eclipse_elder"), TEXT("Vesper Rune"),
    TEXT("MoonCoven"), TEXT("Elder"),
    TEXT("The eclipse frontier begins beyond this last refuge."),
    TEXT("Return from the wastes and tell me what survived."), 9, 11}
  };
  RegionalWaystationFloors->ClearInstances();
  RegionalWaystationRuins->ClearInstances();
  WaystationWelfareSigns.SetNum(6);
  for(int32& Tier:AppliedWaystationWelfare)Tier=INDEX_NONE;
  for (int32 Zone = 0; Zone < 6; ++Zone) {
   const FWaystationSite& Site = Sites[Zone];
   // The third of each five-dungeon region is the center of its road segment.
   const float ZoneCenterX = (static_cast<float>(Zone * 5 + 2) - 14.5f) * 1350.f;
   RegionalWaystationFloors->AddInstance(FTransform(FRotator::ZeroRotator,
     FVector(ZoneCenterX, -1800.f, -20.f), FVector(7.4f, 9.6f, 0.4f)));
   // Four non-colliding pillars per camp, instanced in a single mesh draw.
   // Do not obstruct the 400-unit center walking route to the shrine.
   for (int32 Side = -1; Side <= 1; Side += 2) {
    for (int32 End = -1; End <= 1; End += 2) {
     const float Height = 2.3f + 0.14f * Zone + (End == 1 ? 0.35f : 0.f);
     RegionalWaystationRuins->AddInstance(FTransform(FRotator::ZeroRotator,
       FVector(ZoneCenterX + 300.f * Side, -1800.f + 290.f * End,
         Height * 50.f), FVector(0.8f, 0.8f, Height)));
    }
   }
   UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(
     this, FName(*FString::Printf(TEXT("RegionalWaystationSign_%d"), Zone)));
   if (IsValid(Sign)) {
    Sign->SetupAttachment(GetRootComponent());
    Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sign->SetGenerateOverlapEvents(false);
    Sign->SetCanEverAffectNavigation(false);
    Sign->SetText(FText::FromString(FString::Printf(
      TEXT("%s\nSHRINE | RESIDENTS | CONTRACTS"), Site.Name)));
    Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Sign->SetWorldSize(44.f);
    Sign->SetTextRenderColor(FColor(180, 225, 245));
    Sign->SetRelativeLocation(FVector(ZoneCenterX, -1590.f, 155.f));
    Sign->RegisterComponent();
    RegionalWaystationSigns.Add(Sign);
    WaystationWelfareSigns[Zone]=Sign;
   }
   // A separate road-facing cue is visible before the player turns north.
   // It never blocks movement or relies on a colored map pin.
   UTextRenderComponent* RoadGuide = NewObject<UTextRenderComponent>(
     this, FName(*FString::Printf(TEXT("RegionalRoadGuideSign_%d"), Zone)));
   if (IsValid(RoadGuide)) {
    RoadGuide->SetupAttachment(GetRootComponent());
    RoadGuide->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RoadGuide->SetGenerateOverlapEvents(false);
    RoadGuide->SetCanEverAffectNavigation(false);
    RoadGuide->SetText(FText::FromString(FString::Printf(
      TEXT("NORTH: %s\nSHRINE + CONTRACTS"), Site.Name)));
    RoadGuide->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    RoadGuide->SetWorldSize(32.f);
    RoadGuide->SetTextRenderColor(FColor(255, 216, 148));
    RoadGuide->SetRelativeLocation(FVector(ZoneCenterX, -2150.f, 170.f));
    RoadGuide->RegisterComponent();
    RegionalWaystationSigns.Add(RoadGuide);
   }
   const FVector ShrineLocation = GetActorTransform().TransformPosition(
     FVector(ZoneCenterX, -1500.f, 0.f));
   const FTransform ShrineTransform(FRotator::ZeroRotator, ShrineLocation);
   AMoonfallCheckpointShrine* Shrine =
     GetWorld()->SpawnActorDeferred<AMoonfallCheckpointShrine>(
       AMoonfallCheckpointShrine::StaticClass(), ShrineTransform, this, nullptr,
       ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
   if (IsValid(Shrine)) {
    Shrine->ShrineId = FName(Site.ShrineId);
    Shrine->MapDisplayName = FText::FromString(Site.ShrineTitle);
    Shrine->FinishSpawning(ShrineTransform);
   }
   // These NPCs use the existing mouse/controller conversation, reputation,
   // one-time salvage contract, resident-bond and save pathways.
   for (int32 Resident = 0; Resident < 2; ++Resident) {
    const FVector Local(ZoneCenterX + (Resident == 0 ? -180.f : 180.f),
                        -1890.f, 60.f);
    const FTransform NpcTransform(FRotator::ZeroRotator,
      GetActorTransform().TransformPosition(Local));
    AMoonfallWorldNPC* Person = GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(
      AMoonfallWorldNPC::StaticClass(), NpcTransform, this, nullptr,
      ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!IsValid(Person)) continue;
    Person->ResidentId = FName(Resident == 0 ? Site.ScoutId : Site.CompanionId);
    Person->DisplayName = FText::FromString(
      Resident == 0 ? Site.ScoutName : Site.CompanionName);
    Person->Greeting = FText::FromString(
      Resident == 0 ? Site.ScoutGreeting : Site.CompanionGreeting);
    Person->RaceId = Resident == 0 ? Site.ScoutRace : Site.CompanionRace;
    Person->FactionId = FName(Site.Faction);
    Person->SettlementId = FName(Site.ShrineId);
    Person->SocialRole = FName(Resident == 0 ? TEXT("Scout") : Site.CompanionRole);
    Person->InteractRange = 300.f;
    Person->FinishSpawning(NpcTransform);
   }
  }
 }
 if (bEnableStartingSanctuary) {
  // Clear, readable world-space directions instead of forced modal tutorials.
  // Static text never ticks, does not block combat, and requires no new input.
  struct FStarterSign { const TCHAR* Name; const TCHAR* Message; FVector Position; };
  const FStarterSign Signs[] = {
   {TEXT("SanctuaryWelcome"), TEXT("SHATTERED SANCTUARY\nFIRSTLIGHT SHRINE"), FVector(0.f, 3900.f, 140.f)},
   {TEXT("SanctuaryGuide"), TEXT("MEET THE GUIDE\nRIGHT-CLICK TO TALK"), FVector(100.f, 3290.f, 140.f)},
   {TEXT("SanctuaryControls"), TEXT("LEFT CLICK: ATTACK   RIGHT CLICK: TALK / SPELL\nB: INVENTORY   C: CHARACTER   J: ATLAS   ESC: SETTINGS"), FVector(-520.f, 3000.f, 150.f)},
   {TEXT("SanctuaryPractice"), TEXT("PRACTICE SENTRIES: NORTH CORNERS\nAPPROACH TO TRAIN DODGE AND ATTACK"), FVector(0.f, 4180.f, 140.f)},
   {TEXT("SanctuaryExit"), TEXT("SOUTH GATE: CROSSROADS\nFOLLOW THE ROAD TO ALL SIX REGIONS"), FVector(0.f, 2430.f, 140.f)}
  };
  // Two forgiving practice opponents at the far northern corners.
  // They cannot approach the spawn or shrine: their AI only activates when
  // the hero voluntarily comes close, and they have no pursuit speed.
  const FVector StarterPracticeOffsets[] = {
   FVector(-790.f, 4380.f, 60.f), FVector(790.f, 4380.f, 60.f)
  };
  for (int32 PracticeIndex = 0; PracticeIndex < 2; ++PracticeIndex) {
   const FTransform PracticeTransform(FRotator::ZeroRotator,
     GetActorTransform().TransformPosition(StarterPracticeOffsets[PracticeIndex]));
   AMoonfallEnemy* PracticeEnemy = GetWorld()
     ? GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(
         AMoonfallEnemy::StaticClass(), PracticeTransform, this, nullptr,
         ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding)
     : nullptr;
   if (!IsValid(PracticeEnemy)) continue;
   PracticeEnemy->bBoss = false;
   PracticeEnemy->bElite = false;
   PracticeEnemy->RaceId = PracticeIndex;
   PracticeEnemy->Health = 35.f;
   PracticeEnemy->AttackDamage = 2.f;
   PracticeEnemy->AttackCooldown = 2.f;
   PracticeEnemy->ChaseSpeed = 0.f;
   PracticeEnemy->Tags.AddUnique(FName(TEXT("MoonfallSanctuaryPractice")));
   PracticeEnemy->FinishSpawning(PracticeTransform);
  }
  for (const FStarterSign& Entry : Signs) {
   UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(this, FName(Entry.Name));
   if (!IsValid(Sign)) continue;
   Sign->SetupAttachment(GetRootComponent());
   Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Sign->SetGenerateOverlapEvents(false);
   Sign->SetCanEverAffectNavigation(false);
   Sign->SetText(FText::FromString(Entry.Message));
   Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
   Sign->SetWorldSize(36.f);
   Sign->SetTextRenderColor(FColor(180, 225, 245));
   Sign->SetRelativeLocation(Entry.Position);
   Sign->RegisterComponent();
   SanctuaryGuideSigns.Add(Sign);
  }
 }
 if (!GetWorld()) return;
 // World shrines are discovered by walking into their proximity, not by
 // defeating a boss or using an attack key. Stable IDs persist between saves.
 struct FShrinePlacement { const TCHAR* Id; FVector Offset; };
 const FShrinePlacement Shrines[] = {
  {TEXT("crossroads_west"), FVector(-1120.f, -720.f, 0.f)},
  {TEXT("crimson_path"), FVector(1080.f, -750.f, 0.f)},
  {TEXT("moonlit_path"), FVector(1040.f, 800.f, 0.f)},
  {TEXT("sanctuary_firstlight"), FVector(0.f, 3650.f, 0.f)}
 };
 for (const FShrinePlacement& Placement : Shrines) {
  if (!bEnableStartingSanctuary && FCString::Strcmp(Placement.Id, TEXT("sanctuary_firstlight")) == 0)
   continue;
  // Only the new sanctuary shrine uses the arena's local coordinates.
  // Keep the legacy region shrine positions exactly as before.
  const bool bFirstlight = FCString::Strcmp(Placement.Id, TEXT("sanctuary_firstlight")) == 0;
  const FVector ShrinePosition = bFirstlight
    ? GetActorTransform().TransformPosition(Placement.Offset)
    : GetActorLocation() + Placement.Offset;
  const FTransform SpawnTransform(FRotator::ZeroRotator, ShrinePosition);
  AMoonfallCheckpointShrine* Shrine = Cast<AMoonfallCheckpointShrine>(
      UGameplayStatics::BeginDeferredActorSpawnFromClass(
          this, AMoonfallCheckpointShrine::StaticClass(), SpawnTransform));
  if (Shrine) {
   Shrine->ShrineId = FName(Placement.Id);
   UGameplayStatics::FinishSpawningActor(Shrine, SpawnTransform);
  }
 }
 const bool bZEncounter = FeaturedDivineBossId == FName(TEXT("z_void_reaper"));
 const bool bNyraEncounter = FeaturedDivineBossId == FName(TEXT("nyra_eclipse_queen"));
 const bool bSingleDivineEncounter = bZEncounter || bNyraEncounter;
 if (bSingleDivineEncounter) {
  // Sparse, fixed arena cover: preserves the open central fighting area.
  // Pillars break sight for ranged spells and offer deliberate positioning.
  // No tick, procedural allocation storm, or destructible prop simulation.
  const float CoverOffset = bZEncounter ? 850.f : 700.f;
  const FVector CoverScale = bZEncounter ? FVector(1.8f,1.8f,3.2f) : FVector(1.3f,2.4f,3.2f);
  CreateBlock(FVector(CoverOffset, CoverOffset, 160.f), CoverScale);
  CreateBlock(FVector(-CoverOffset, CoverOffset, 160.f), CoverScale);
  CreateBlock(FVector(CoverOffset,-CoverOffset, 160.f), CoverScale);
  CreateBlock(FVector(-CoverOffset,-CoverOffset,160.f), CoverScale);
 }
 // Fixed showcase NPC in the existing world. No separate gameplay mode.
 // The player or an interaction UI calls TryTalk; the actor never ticks.
 const FVector GuidePosition = bEnableStartingSanctuary
   ? GetActorTransform().TransformPosition(FVector(260.f, 3320.f, 60.f))
   : GetActorLocation() + FVector(-350.f, 650.f, 60.f);
 if (AMoonfallWorldNPC* Guide = GetWorld()->SpawnActor<AMoonfallWorldNPC>(
     AMoonfallWorldNPC::StaticClass(), GuidePosition, FRotator::ZeroRotator)) {
  Guide->RaceId = 2; // Wood Elf
  Guide->SettlementId = FName(TEXT("Crossroads"));
  Guide->ResidentId = FName(TEXT("CrossroadsGuide"));
  Guide->FactionId = FName(TEXT("Wanderers"));
  Guide->SocialRole = FName(TEXT("Guide"));
  Guide->DisplayName = FText::FromString(TEXT("Wandering Guide"));
  Guide->Greeting = FText::FromString(TEXT("The Sanctuary is safe. Follow the southern gate to the Crossroads, then the road to all six regions."));
 }
 // Two stable, no-Tick sanctuary residents add role-based conversations
 // and use the existing resident contract/bond system without new save fields.
 if (bEnableStartingSanctuary) {
  struct FSanctuaryResident {
   const TCHAR* Id; const TCHAR* Name; const TCHAR* Role;
   const TCHAR* Faction; const TCHAR* Greeting; int32 Race; FVector Position;
  };
  const FSanctuaryResident People[] = {
   {TEXT("FirstlightArchivist"), TEXT("Archivist Veyra"), TEXT("Scholar"),
    TEXT("MoonCoven"), TEXT("Every road remembers a different fragment of the broken oath."),
    1, FVector(510.f, 4040.f, 60.f)},
   {TEXT("FirstlightWatchkeeper"), TEXT("Warden Cael"), TEXT("Guard"),
    TEXT("The northern sentries are for practice. The southern gate leads to the Crossroads."),
    0, FVector(-515.f, 3220.f, 60.f)}
  };
  for (const FSanctuaryResident& Entry : People) {
   const FVector WorldPosition = GetActorTransform().TransformPosition(Entry.Position);
   if (AMoonfallWorldNPC* Person = GetWorld()->SpawnActor<AMoonfallWorldNPC>(
       AMoonfallWorldNPC::StaticClass(), WorldPosition, GetActorRotation())) {
    Person->ResidentId = FName(Entry.Id);
    Person->DisplayName = FText::FromString(Entry.Name);
    Person->SocialRole = FName(Entry.Role);
    Person->FactionId = FName(Entry.Faction);
    Person->SettlementId = FName(TEXT("Firstlight"));
    Person->RaceId = Entry.Race;
    Person->Greeting = FText::FromString(Entry.Greeting);
   }
  }
 }
 // Twelve fixed representatives from every playable ancestry, coexisting
 // in one Crossroads settlement. No NPC tick, random spawn or new game mode.
 // Gameplay identity is data-driven; appearance art is left untouched.
 struct FResident { const TCHAR* Name; int32 Race; const TCHAR* Faction;
   const TCHAR* Role; FVector Offset; };
 const FResident Residents[] = {
  {TEXT("Alden"), 0, TEXT("Wanderers"), TEXT("Guard"), FVector(-1100.f,-1050.f,60.f)},
  {TEXT("Starweaver"), 1, TEXT("MoonCoven"), TEXT("Scholar"), FVector(-850.f,-1050.f,60.f)},
  {TEXT("Leafwhisper"), 2, TEXT("VerdantCircle"), TEXT("Scout"), FVector(-600.f,-1050.f,60.f)},
  {TEXT("Anvilkeeper"), 3, TEXT("StoneHearth"), TEXT("Blacksmith"), FVector(-1100.f,-350.f,60.f)},
  {TEXT("Pip Hearthfoot"), 4, TEXT("Wanderers"), TEXT("Innkeeper"), FVector(-850.f,-350.f,60.f)},
  {TEXT("Ember Scout"), 5, TEXT("AshenClans"), TEXT("Scout"), FVector(-600.f,-350.f,60.f)},
  {TEXT("Geargrin"), 6, TEXT("Wanderers"), TEXT("Tinker"), FVector(-1100.f,350.f,60.f)},
  {TEXT("Mossfang"), 7, TEXT("AshenClans"), TEXT("Guard"), FVector(-850.f,350.f,60.f)},
  {TEXT("Birchroot"), 8, TEXT("VerdantCircle"), TEXT("Elder"), FVector(-600.f,350.f,60.f)},
  {TEXT("Duskveil"), 9, TEXT("MoonCoven"), TEXT("Scholar"), FVector(-1100.f,1050.f,60.f)},
  {TEXT("Silverwatch"), 10, TEXT("MoonCoven"), TEXT("Guard"), FVector(-850.f,1050.f,60.f)},
  {TEXT("Ashscale"), 11, TEXT("AshenClans"), TEXT("Elder"), FVector(-600.f,1050.f,60.f)}
 };
 for (const FResident& Resident : Residents) {
  if (AMoonfallWorldNPC* Person = GetWorld()->SpawnActor<AMoonfallWorldNPC>(
      AMoonfallWorldNPC::StaticClass(), GetActorLocation() + Resident.Offset, FRotator::ZeroRotator)) {
   Person->DisplayName = FText::FromString(Resident.Name);
   Person->ResidentId = FName(FString(Resident.Name).Replace(TEXT(" "), TEXT("")));
   Person->RaceId = Resident.Race;
   Person->FactionId = FName(Resident.Faction);
   Person->SettlementId = FName(TEXT("Crossroads"));
   Person->SocialRole = FName(Resident.Role);
  }
 }
 const int32 Count = FMath::Clamp(EnemyCount,0,12);
 for (int32 i=0;i<Count;++i) {
  float Angle = 2.f * PI * i / FMath::Max(1,Count);
  FVector Position = GetActorLocation() + FVector(450.f*FMath::Cos(Angle),450.f*FMath::Sin(Angle),60.f);
  // Defer BeginPlay until elite/boss properties are configured.
  const FTransform SpawnTransform(FRotator::ZeroRotator, Position);
  AMoonfallEnemy* Enemy = Cast<AMoonfallEnemy>(UGameplayStatics::BeginDeferredActorSpawnFromClass(
    this, AMoonfallEnemy::StaticClass(), SpawnTransform));
  if (!Enemy) continue;
  // Each ordinary combatant has a stable racial origin; boss IDs/art are unaffected.
  Enemy->RaceId = i % 12;
  // The selected preset spawns only the corresponding divine boss in
  // the final slot. NAME_None retains the previous two-god test showcase.
  // Actual regional encounter placement is deferred to world migration.
  const bool bNamedGodSlot = bSingleDivineEncounter && i == Count - 1;
  const bool bLegacyGodSlot = !bSingleDivineEncounter && Count >= 5
    && (i == Count - 2 || i == Count - 1);
  if (bNamedGodSlot || bLegacyGodSlot) {
   const bool bZ = bNamedGodSlot ? bZEncounter : i == Count - 2;
   Enemy->bElite = true;
   Enemy->bBoss = true;
   Enemy->DivineBossId = bZ ? FName(TEXT("z_void_reaper")) : FName(TEXT("nyra_eclipse_queen"));
   Enemy->DivineBossTitle = bZ ? FText::FromString(TEXT("Z, Void Reaper"))
                              : FText::FromString(TEXT("Nyra, Eclipse Queen"));
   Enemy->DivineBossRegion = bZ ? FName(TEXT("ShatteredRuins")) : FName(TEXT("EclipseCitadel"));
   Enemy->Tags.Add(FName(TEXT("DivineWorldBoss")));
   Enemy->Health *= bZ ? 4.f : 4.5f;
   Enemy->AttackCooldown *= 1.15f;
  } else if (!bSingleDivineEncounter && Count == 4 && i == Count - 1) {
   // Keep the old four-enemy prototype setup valid.
   Enemy->bElite = true;
   Enemy->bBoss = true;
   Enemy->Health *= 4.f;
   Enemy->AttackCooldown *= 1.15f;
  }
  UGameplayStatics::FinishSpawningActor(Enemy, SpawnTransform);
 }
#if WITH_EDITOR
 // Stable, bounded preview route; reject missing or obstructed terrain.
 if(GetWorld()&&GetWorld()->GetNetMode()==NM_Standalone&&HasAuthority()
    &&FParse::Param(FCommandLine::Get(),TEXT("MoonfallMasteryPreview"))){
  const auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>();
  if(IsValid(Mode)&&!Mode->IsA(AMoonfallNorthPreviewGameMode::StaticClass())){
   namespace M=MoonfallSkillMastery;
   FCollisionQueryParams OrbTrace(SCENE_QUERY_STAT(MoonfallMasteryRoute),false);
   for(int32 I=0;I<M::WorldRouteCount;++I){
    const auto P=M::RoutePlacement(I);
    if(P.Region==6&&!bEnableStartingSanctuary)continue;
    const FVector Origin=GetActorTransform().TransformPosition(FVector(P.X,P.Y,0.f));
    // Never submit malformed or unreasonably distant coordinates to physics.
    if(Origin.ContainsNaN()||Origin.SizeSquared()>=1.0e14)continue;
    FHitResult Ground;
    if(!GetWorld()->LineTraceSingleByChannel(Ground,Origin+FVector(0,0,250),
        Origin-FVector(0,0,100),ECC_Visibility,OrbTrace))continue;
    if(!Ground.IsValidBlockingHit()||Ground.GetActor()!=this||
       Ground.ImpactPoint.ContainsNaN()||Ground.ImpactNormal.ContainsNaN()||
       Ground.ImpactNormal.Z<0.7f)continue;
    const FVector Location=Ground.ImpactPoint+FVector(0,0,100.f);
    if(Location.ContainsNaN()||GetWorld()->OverlapBlockingTestByChannel(Location,
        FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(40.f),OrbTrace))continue;
    const FTransform Transform(FRotator::ZeroRotator,Location);
    auto* Orb=GetWorld()->SpawnActorDeferred<AMoonfallMasteryOrb>(
        AMoonfallMasteryOrb::StaticClass(),Transform,this,nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if(!IsValid(Orb))continue;
    if(!Orb->InitializeRouteIdentity(P.Region,P.Index,P.Kind==M::Orb::Hidden)){
     Orb->Destroy();continue;
    }
    Orb->FinishSpawning(Transform);
   }
  }
 }
#endif
}
