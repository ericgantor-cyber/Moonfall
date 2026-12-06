#include "MoonfallArena.h"
#include "MoonfallEnemy.h"
#include "MoonfallCampaignDragonSites.h"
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
 CampaignDragonFloors=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("CampaignDragonFloors"));
 CampaignDragonFloors->SetupAttachment(GetRootComponent());
 CampaignDragonFloors->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 CampaignDragonFloors->SetCollisionResponseToAllChannels(ECR_Block);
 CampaignDragonFloors->SetCullDistances(16000,26000);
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
  CampaignDragonFloors->SetStaticMesh(Cube.Object);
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
 if(GetWorld())GetWorldTimerManager().ClearTimer(CampaignDragonTimer);
 if(auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld()))Shared->Flush();
 for(const auto& Enemy:CampaignDragons)if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())Enemy->Destroy();
 CampaignDragons.Reset();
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
void AMoonfallArena::BeginPlay() {
 Super::BeginPlay();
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
 BuildCampaignDragonRoosts();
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
  const bool bInnkeeper=FName(Resident.Role)==FName(TEXT("Innkeeper"));
  const FTransform ResidentTransform(FRotator::ZeroRotator, GetActorLocation()+Resident.Offset);
  // Only Pip can select this authored appearance. Configure identity before BeginPlay.
  UClass* ResidentClass=AMoonfallWorldNPC::StaticClass();
  if(bInnkeeper && CrossroadsInnkeeperClass && !CrossroadsInnkeeperClass->HasAnyClassFlags(CLASS_Abstract))
   ResidentClass=CrossroadsInnkeeperClass.Get();
  AMoonfallWorldNPC* Person=bInnkeeper
   ? GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(ResidentClass,ResidentTransform)
   : GetWorld()->SpawnActor<AMoonfallWorldNPC>(AMoonfallWorldNPC::StaticClass(),GetActorLocation()+Resident.Offset,FRotator::ZeroRotator);
  if(Person) {
   Person->DisplayName = FText::FromString(Resident.Name);
   Person->ResidentId = FName(FString(Resident.Name).Replace(TEXT(" "), TEXT("")));
   Person->RaceId = Resident.Race;
   Person->FactionId = FName(Resident.Faction);
   Person->SettlementId = FName(TEXT("Crossroads"));
   Person->SocialRole = FName(Resident.Role);
   if(bInnkeeper) {
    Person->Greeting=FText::FromString(TEXT("Welcome to The Moonfall Inn, traveler. Take a seat by the fire; you look like you could use a proper meal."));
    Person->FinishSpawning(ResidentTransform);
   }
  }
 }
 // Dedicated kitchen staff use stable service IDs, not persistent quest contracts.
 const auto SpawnInnCook=[this](const FString& InnId,const TCHAR* Name,const FName Settlement,
                              const FName Faction,int32 Race,const FVector& Position){
  if(!GetWorld())return;
  const FName CookId(*(InnId+TEXT("_cook")));
  UClass* CookClass=AMoonfallWorldNPC::StaticClass();
  if(const auto* Authored=RegionalInnkeeperClasses.Find(CookId)){
   if(Authored->Get()&&!Authored->Get()->HasAnyClassFlags(CLASS_Abstract))CookClass=Authored->Get();
  }
  const FTransform Pose(GetActorRotation(),Position);
  auto* Cook=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(CookClass,Pose,this);
  if(!IsValid(Cook))return;
  Cook->ResidentId=CookId;
  Cook->DisplayName=FText::FromString(Name);
  Cook->Greeting=FText::FromString(TEXT("Fresh food and arcane nourishment from the kitchen. Ask me about magical meals or visit the innkeeper for lodging and drinks."));
  Cook->SettlementId=Settlement;
  Cook->FactionId=Faction;
  Cook->RaceId=Race;
  Cook->SocialRole=FName(TEXT("Cook"));
  Cook->InteractRange=300.f;
  Cook->FinishSpawning(Pose);
 };
 SpawnInnCook(TEXT("PipHearthfoot"),TEXT("Elsie Hearth"),FName(TEXT("Crossroads")),
    FName(TEXT("Wanderers")),4,GetActorLocation()+FVector(-850.f,-680.f,60.f));
 // Housekeeping staff have stable service identities, independent of quest saves.
 const auto SpawnInnMaid=[this](const FString& InnId,int32 Index,const TCHAR* Name,FName Settlement,
                               FName Faction,int32 Race,const FVector& Position){
  if(!GetWorld())return;
  const FName MaidId(*FString::Printf(TEXT("%s_maid_%d"),*InnId,Index+1));
  UClass* MaidClass=AMoonfallWorldNPC::StaticClass();
  if(const auto* Authored=RegionalInnkeeperClasses.Find(MaidId)){
   if(Authored->Get()&&!Authored->Get()->HasAnyClassFlags(CLASS_Abstract))MaidClass=Authored->Get();
  }
  const FTransform Pose(GetActorRotation(),Position);
  auto* Maid=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(MaidClass,Pose,this,nullptr,
       ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
  if(!IsValid(Maid))return;
  Maid->ResidentId=MaidId;
  Maid->DisplayName=FText::FromString(Name);
  Maid->Greeting=FText::FromString(TEXT("I'll make sure the tables and guest rooms are ready for you."));
  Maid->SettlementId=Settlement;
  Maid->FactionId=Faction;
  Maid->RaceId=Race;
  Maid->SocialRole=FName(TEXT("Maid"));
  Maid->InteractRange=300.f;
  Maid->FinishSpawning(Pose);
 };
 static const TCHAR* CrossroadsMaidNames[]={TEXT("Ada Hearth"),TEXT("Bess Willow"),TEXT("Clara Reed")};
 for(int32 I=0;I<3;++I)
  SpawnInnMaid(TEXT("PipHearthfoot"),I,CrossroadsMaidNames[I],FName(TEXT("Crossroads")),
    FName(TEXT("Wanderers")),4,GetActorLocation()+FVector(-350.f,-1050.f+350.f*I,60.f));
 // Named guests are ordinary non-contract residents; their home is a lodging spot.
 const auto SpawnInnGuest=[this](const FString& InnId,int32 Index,const TCHAR* Name,FName Settlement,int32 Race,const FVector& Position){
  if(!GetWorld())return;
  const FName GuestId(*FString::Printf(TEXT("%s_guest_%d"),*InnId,Index+1));
  UClass* GuestClass=AMoonfallWorldNPC::StaticClass();
  if(const auto* Authored=RegionalInnkeeperClasses.Find(GuestId)){
   if(Authored->Get()&&!Authored->Get()->HasAnyClassFlags(CLASS_Abstract))GuestClass=Authored->Get();
  }
  const FTransform Pose(GetActorRotation(),Position);
  auto* Guest=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(GuestClass,Pose,this,nullptr,
      ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
  if(!IsValid(Guest))return;
  Guest->ResidentId=GuestId;
  Guest->DisplayName=FText::FromString(Name);
  static const TCHAR* Lines[]={TEXT("I'm traveling to the next settlement. A warm meal makes the road easier."),
    TEXT("I trade stories with the other guests when the day's work is done."),
    TEXT("I've come to rest after exploring the ruins. There are strange things out there.")};
  Guest->Greeting=FText::FromString(Lines[Index%3]);
  Guest->SettlementId=Settlement;
  Guest->FactionId=FName(TEXT("Wanderers"));
  Guest->RaceId=Race;
  Guest->SocialRole=FName(TEXT("Guest"));
  // Six adult guests have distinct wardrobe profiles for lodging and common rooms.
  // These are art authoring metadata only; existing native fallback remains intact.
  static const FName PrivateWardrobeGuests[]={
   FName(TEXT("PipHearthfoot_guest_1")), FName(TEXT("PipHearthfoot_guest_2")),
   FName(TEXT("inn_ashen_ember_guest_1")), FName(TEXT("inn_ashen_ember_guest_2")),
   FName(TEXT("inn_moonveil_leaf_guest_2")), FName(TEXT("inn_moonveil_leaf_guest_3"))
  };
  for(const FName Id:PrivateWardrobeGuests)
   if(GuestId==Id){
    Guest->bAdultRomanticCharacter=true;
    Guest->bOpenToHeroRomance=true;
    Guest->PrivateGuestWardrobeProfile=FName(TEXT("AdultPrivateTopless"));
    Guest->CommonRoomGuestWardrobeProfile=FName(TEXT("AdultCommonRoomTopless"));
    break;
   }

  // An authored adult couple, not a romance inferred from ordinary friendship.
  if(GuestId==FName(TEXT("PipHearthfoot_guest_1"))||GuestId==FName(TEXT("PipHearthfoot_guest_2"))){
   Guest->bOpenToHeroRomance=false;
   Guest->RomanticPartnerId=GuestId==FName(TEXT("PipHearthfoot_guest_1"))
       ?FName(TEXT("PipHearthfoot_guest_2")):FName(TEXT("PipHearthfoot_guest_1"));
  }
  Guest->InteractRange=300.f;
  Guest->FinishSpawning(Pose);
 };
 static const TCHAR* CrossroadsGuestNames[]={TEXT("Tobin Wayfarer"),TEXT("Mae Briar"),TEXT("Elias Vale")};
 for(int32 I=0;I<3;++I)
  SpawnInnGuest(TEXT("PipHearthfoot"),I,CrossroadsGuestNames[I],FName(TEXT("Crossroads")),I,
     GetActorLocation()+FVector(-150.f,-700.f+350.f*I,60.f));
 // Pip's original Crossroads inn retains its identity and existing resident
 // positions. Furniture is a nonblocking greybox batch on the arena floor.
 if(DungeonRoad&&DungeonRoad->GetStaticMesh()){
  auto* PipFurniture=NewObject<UInstancedStaticMeshComponent>(this,TEXT("CrossroadsInnFurniture"));
  if(IsValid(PipFurniture)){
   PipFurniture->SetupAttachment(GetRootComponent());
   PipFurniture->SetStaticMesh(DungeonRoad->GetStaticMesh());
   PipFurniture->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   PipFurniture->SetGenerateOverlapEvents(false);
   PipFurniture->SetCanEverAffectNavigation(false);
   PipFurniture->SetCullDistances(5000,9000);
   PipFurniture->RegisterComponent();
   // Original central NPC positions remain in the western resident quarter.
   // Preserve the central north/south travel corridor (X=-200..200).
   const auto Piece=[PipFurniture](const FVector& At,const FVector& Scale){
    PipFurniture->AddInstance(FTransform(FRotator::ZeroRotator,At,Scale));
   };
   // Bar on the west side of Pip's service position, outside the NPC row.
   Piece(FVector(-1290,-540,45),FVector(.6,2.5,.9));
   Piece(FVector(-1290,-540,94),FVector(.8,2.7,.08));
   for(float Y:{-620.f,-540.f,-460.f})
    Piece(FVector(-1290,Y,104),FVector(.12,.12,.12));
   // Two common-room tables, offset from the main walking corridor.
   for(float X:{-1050.f,-650.f}){
    Piece(FVector(X,-560,78),FVector(1.3,1.2,.12));
    for(float DX:{-48.f,48.f})
     for(float DY:{-45.f,45.f})
      Piece(FVector(X+DX,-560+DY,36),FVector(.12,.12,.72));
   }
   Piece(FVector(-1120,-780,45),FVector(1.2,.6,.9));
   Piece(FVector(-1120,-780,94),FVector(1.3,.75,.08));
   // Three bed silhouettes are outside the central path. They remain
   // visual placeholders until enclosed authored lodging is available.
   for(float Y:{-1100.f,-700.f,-300.f}){
    Piece(FVector(-1350,Y,30),FVector(.9,1.6,.6));
    Piece(FVector(-1350,Y+50,65),FVector(.8,.45,.12));
   }
  }
  auto* PipSign=NewObject<UTextRenderComponent>(this,TEXT("CrossroadsInnSign"));
  if(IsValid(PipSign)){
   PipSign->SetupAttachment(GetRootComponent());
   PipSign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   PipSign->SetGenerateOverlapEvents(false);
   PipSign->SetCanEverAffectNavigation(false);
   PipSign->SetText(FText::FromString(TEXT("THE MOONFALL INN\nFOOD | DRINK | REST")));
   PipSign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
   PipSign->SetWorldSize(32.f);
   PipSign->SetTextRenderColor(FColor(255,216,148));
   PipSign->SetRelativeLocation(FVector(-850,-350,260));
   PipSign->RegisterComponent();
  }
 }
 // Eleven new mainland hospitality stops plus existing Pip (Hollow Depths).
 // Use the road's existing collision-backed surface; shelters are nonblocking.
 if(bEnableRegionalWaystations && GetWorld() && IsValid(DungeonRoad) && DungeonRoad->GetStaticMesh()){
  struct FInnSite {int32 Zone; int32 Slot; const TCHAR* Id; const TCHAR* Name;
   const TCHAR* Keeper; const TCHAR* Settlement; const TCHAR* Faction; int32 Race;};
  static const FInnSite Inns[]={
   {0,0,TEXT("inn_ashen_ember"),TEXT("The Ember Hearth"),TEXT("Bram Ashford"),TEXT("waystation_ashen"),TEXT("AshenClans"),0},
   {0,1,TEXT("inn_ashen_cinder"),TEXT("The Cinder Cup"),TEXT("Mara Cinder"),TEXT("inn_ashen_cinder"),TEXT("AshenClans"),5},
   {1,0,TEXT("inn_moonveil_leaf"),TEXT("The Silver Leaf"),TEXT("Liora Fern"),TEXT("waystation_moonveil"),TEXT("VerdantCircle"),2},
   {1,1,TEXT("inn_moonveil_stag"),TEXT("The Wandering Stag"),TEXT("Rowan Greenbough"),TEXT("inn_moonveil_stag"),TEXT("VerdantCircle"),0},
   {2,0,TEXT("inn_hollows_stone"),TEXT("The Deep Lantern"),TEXT("Dorian Flint"),TEXT("waystation_hollows"),TEXT("StoneHearth"),3},
   {3,0,TEXT("inn_foundry_anvil"),TEXT("The Copper Anvil"),TEXT("Hilda Copper"),TEXT("waystation_foundry"),TEXT("StoneHearth"),3},
   {3,1,TEXT("inn_foundry_spark"),TEXT("The Soot and Spark"),TEXT("Ronan Forge"),TEXT("inn_foundry_spark"),TEXT("StoneHearth"),0},
   {4,0,TEXT("inn_frost_glass"),TEXT("The Winter Hearth"),TEXT("Freya Snow"),TEXT("waystation_frost"),TEXT("MoonCoven"),10},
   {4,1,TEXT("inn_frost_wolf"),TEXT("The White Wolf"),TEXT("Torin Frost"),TEXT("inn_frost_wolf"),TEXT("MoonCoven"),0},
   {5,0,TEXT("inn_eclipse_moon"),TEXT("The Last Moon"),TEXT("Selene Dusk"),TEXT("waystation_eclipse"),TEXT("MoonCoven"),9},
   {5,1,TEXT("inn_eclipse_raven"),TEXT("The Black Raven"),TEXT("Lucan Night"),TEXT("inn_eclipse_raven"),TEXT("MoonCoven"),0}
  };
  static const TCHAR* CookNames[]={TEXT("Tessa Coal"),TEXT("Oric Pepper"),TEXT("Nessa Thyme"),
   TEXT("Galen Moss"),TEXT("Bera Flint"),TEXT("Merrin Brass"),TEXT("Jory Soot"),
   TEXT("Astrid Snow"),TEXT("Borin Frost"),TEXT("Vela Dusk"),TEXT("Corvin Ash")};
  static_assert(UE_ARRAY_COUNT(CookNames)==UE_ARRAY_COUNT(Inns),"One cook per regional inn");
  // Large regional inns employ three; roadside inns employ two.
  static const TCHAR* MaidNames[][3]={
   {TEXT("Alba Coal"),TEXT("Brina Ash"),TEXT("Celia Flint")},
   {TEXT("Della Ember"),TEXT("Etta Cinder"),nullptr},
   {TEXT("Faye Fern"),TEXT("Gwen Leaf"),TEXT("Hana Moss")},
   {TEXT("Iris Brook"),TEXT("Jessa Vale"),nullptr},
   {TEXT("Kira Stone"),TEXT("Lena Quartz"),TEXT("Mina Deep")},
   {TEXT("Nora Brass"),TEXT("Orla Steel"),TEXT("Pella Copper")},
   {TEXT("Rina Soot"),TEXT("Sera Spark"),nullptr},
   {TEXT("Talia Snow"),TEXT("Una Ice"),TEXT("Vera Glass")},
   {TEXT("Willa Frost"),TEXT("Yara Pine"),nullptr},
   {TEXT("Zella Moon"),TEXT("Anya Dusk"),TEXT("Bryn Night")},
   {TEXT("Cora Raven"),TEXT("Dina Shade"),nullptr}
  };
  static_assert(UE_ARRAY_COUNT(MaidNames)==UE_ARRAY_COUNT(Inns),"Match housekeeping roster");
  static const TCHAR* GuestNames[][3]={
   {TEXT("Rafe Ember"),TEXT("Lina Flint"),TEXT("Oren Ash")},
   {TEXT("Milo Cinder"),TEXT("Vessa Road"),nullptr},
   {TEXT("Eryn Leaf"),TEXT("Fenn Grove"),TEXT("Lyra Fern")},
   {TEXT("Tarin Brook"),TEXT("Carys Vale"),nullptr},
   {TEXT("Dain Stone"),TEXT("Mira Quartz"),TEXT("Hale Deep")},
   {TEXT("Bram Brass"),TEXT("Sina Steel"),TEXT("Kell Copper")},
   {TEXT("Jax Soot"),TEXT("Nia Spark"),nullptr},
   {TEXT("Alrik Snow"),TEXT("Sari Ice"),TEXT("Fen Glass")},
   {TEXT("Rurik Frost"),TEXT("Mara Pine"),nullptr},
   {TEXT("Iven Moon"),TEXT("Luna Dusk"),TEXT("Cai Night")},
   {TEXT("Daren Raven"),TEXT("Esme Shade"),nullptr}
  };
  static_assert(UE_ARRAY_COUNT(GuestNames)==UE_ARRAY_COUNT(Inns),"Match guest roster");
  int32 CookIndex=0;
  auto* Shelter=NewObject<UInstancedStaticMeshComponent>(this,TEXT("RegionalInnShelters"));
  if(IsValid(Shelter)){
   Shelter->SetupAttachment(GetRootComponent());
   Shelter->SetStaticMesh(DungeonRoad->GetStaticMesh());
   Shelter->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Shelter->SetGenerateOverlapEvents(false);
   Shelter->SetCanEverAffectNavigation(false);
   Shelter->SetCullDistances(7000,13000);
   Shelter->RegisterComponent();
  }
  // Add a walkable lodging apron at every regional inn. It joins the road
  // at the same elevation and ends south of the existing shrine plaza.
  auto* LodgingFloor=NewObject<UInstancedStaticMeshComponent>(this,TEXT("RegionalInnLodgingFloors"));
  if(IsValid(LodgingFloor)){
   LodgingFloor->SetupAttachment(GetRootComponent());
   LodgingFloor->SetStaticMesh(DungeonRoad->GetStaticMesh());
   LodgingFloor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
   LodgingFloor->SetCollisionResponseToAllChannels(ECR_Block);
   LodgingFloor->SetGenerateOverlapEvents(false);
   LodgingFloor->SetCullDistances(7000,13000);
   LodgingFloor->RegisterComponent();
  }
  for(const auto& Inn:Inns){
   const TCHAR* CookName=CookNames[CookIndex++];
   const float Center=(static_cast<float>(Inn.Zone*5+2)-14.5f)*1350.f;
   const FVector Local(Center+(Inn.Slot==0?0.f:1350.f),Inn.Slot==0?-2100.f:-2300.f,60.f);
   const FTransform Pose(GetActorRotation(),GetActorTransform().TransformPosition(Local));
   UClass* KeeperClass=AMoonfallWorldNPC::StaticClass();
   if(const auto* Authored=RegionalInnkeeperClasses.Find(FName(Inn.Id))){
    if(Authored->Get()&&!Authored->Get()->HasAnyClassFlags(CLASS_Abstract))
     KeeperClass=Authored->Get();
   }
   auto* Keeper=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(KeeperClass,Pose,this);
   if(!IsValid(Keeper))continue;
   Keeper->ResidentId=FName(Inn.Id);
   Keeper->DisplayName=FText::FromString(Inn.Keeper);
   Keeper->Greeting=FText::FromString(FString::Printf(TEXT("Welcome to %s. Rest your feet and share a story."),Inn.Name));
   Keeper->RaceId=Inn.Race;
   Keeper->SettlementId=FName(Inn.Settlement);
   Keeper->FactionId=FName(Inn.Faction);
   Keeper->SocialRole=FName(TEXT("Innkeeper"));
   Keeper->InteractRange=300.f;
   Keeper->FinishSpawning(Pose);
   SpawnInnCook(Inn.Id,CookName,FName(Inn.Settlement),FName(Inn.Faction),Inn.Race,
      GetActorTransform().TransformPosition(Local+FVector(-220.f,-200.f,0.f)));
   const int32 MaidCount=Inn.Slot==0?3:2;
   for(int32 I=0;I<MaidCount;++I){
    const FVector MaidOffset(-440.f+440.f*I,-440.f,0.f);
    SpawnInnMaid(Inn.Id,I,MaidNames[CookIndex-1][I],FName(Inn.Settlement),FName(Inn.Faction),Inn.Race,
       GetActorTransform().TransformPosition(Local+MaidOffset));
   }
   const int32 GuestCount=Inn.Slot==0?3:2;
   // Resting stations lie outside the eight southern dining positions.
   const FVector GuestOffsets[]={FVector(-440.f,0.f,0.f),FVector(440.f,0.f,0.f),FVector(0.f,110.f,0.f)};
   if(IsValid(LodgingFloor)){
    // Existing road ends at -2050; the annex overlaps it by 80cm.
    LodgingFloor->AddInstance(FTransform(FRotator::ZeroRotator,
       FVector(Local.X,-1930.f,-20.f),FVector(10.8f,4.f,.4f)));
   }
   // Low-cost bed silhouettes mark sleeping locations. These are placeholders,
   // not enclosed rooms or interactable furniture; keep approach lanes clear.
   if(IsValid(Shelter)){
    for(int32 I=0;I<GuestCount;++I){
     const FVector Bed=Local+GuestOffsets[I]+FVector(0,Inn.Slot==1?320.f:100.f,-60.f);
     Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Bed+FVector(0,0,30),FVector(.9f,1.6f,.6f)));
     Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Bed+FVector(0,50,65),FVector(.8f,.45f,.12f)));
    }
   }
   for(int32 I=0;I<GuestCount;++I)
    SpawnInnGuest(Inn.Id,I,GuestNames[CookIndex-1][I],FName(Inn.Settlement),(Inn.Race+I+1)%12,
       GetActorTransform().TransformPosition(Local+GuestOffsets[I]));
   // Independent roadside settlements otherwise have no eligible patrons.
   // Emberwatch's existing scout/merchant are excluded by hospitality policy.
   if(Inn.Slot==1 || Inn.Zone==0){
    const FVector PatronLocal=Local+FVector(260.f,-180.f,0.f);
    const FTransform PatronPose(GetActorRotation(),GetActorTransform().TransformPosition(PatronLocal));
    auto* Patron=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(AMoonfallWorldNPC::StaticClass(),PatronPose,this);
    if(IsValid(Patron)){
     Patron->ResidentId=FName(*FString::Printf(TEXT("%s_patron"),Inn.Id));
     Patron->DisplayName=FText::FromString(TEXT("Local Traveler"));
     Patron->Greeting=FText::FromString(TEXT("I stop here for a hot meal and company."));
     Patron->RaceId=Inn.Race;
     Patron->SettlementId=FName(Inn.Settlement);
     Patron->FactionId=FName(Inn.Faction);
     Patron->SocialRole=FName(TEXT("Citizen"));
     Patron->FinishSpawning(PatronPose);
    }
   }
   if(IsValid(Shelter)){
    Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Local+FVector(0,0,220),FVector(4.f,2.6f,.2f)));
    for(float Side:{-175.f,175.f})
     Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Local+FVector(Side,100,80),FVector(.25f,.25f,2.8f)));
   }
   // Two simple common-room tables align with the eight bounded AI stations.
   // Greybox silhouettes deliberately have no collision; authored furniture
   // and actual seated animations can replace them later.
   if(IsValid(Shelter)){
    for(float TableX:{-200.f,200.f}){
     const FVector TableCenter=Local+FVector(TableX,-210.f,0.f);
     Shelter->AddInstance(FTransform(FRotator::ZeroRotator,TableCenter+FVector(0,0,78.f),FVector(1.45f,1.45f,.12f)));
     for(float LegX:{-58.f,58.f})
      for(float LegY:{-58.f,58.f})
       Shelter->AddInstance(FTransform(FRotator::ZeroRotator,TableCenter+FVector(LegX,LegY,36.f),FVector(.12f,.12f,.72f)));
    }
   }
   // Service furniture remains separate from dining stations and guest homes.
   // These silhouettes share the existing nonblocking instanced mesh batch.
   if(IsValid(Shelter)){
    const FVector Bar=Local+FVector(210.f,210.f,-60.f);
    Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Bar+FVector(0,0,45),FVector(2.8f,.55f,.9f)));
    Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Bar+FVector(0,0,94),FVector(3.f,.75f,.08f)));
    for(float MugX:{-90.f,0.f,90.f})
     Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Bar+FVector(MugX,0,104),FVector(.12f,.12f,.12f)));
    // Kitchen worktop beside the cook station; no new collision or path blockers.
    const FVector Kitchen=Local+FVector(-350.f,-190.f,-60.f);
    Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Kitchen+FVector(0,0,42),FVector(.6f,1.15f,.84f)));
    Shelter->AddInstance(FTransform(FRotator::ZeroRotator,Kitchen+FVector(0,0,88),FVector(.75f,1.3f,.08f)));
   }
   auto* Sign=NewObject<UTextRenderComponent>(this,FName(*FString::Printf(TEXT("InnSign_%s"),Inn.Id)));
   if(IsValid(Sign)){
    Sign->SetupAttachment(GetRootComponent());
    Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sign->SetGenerateOverlapEvents(false);
    Sign->SetCanEverAffectNavigation(false);
    Sign->SetText(FText::FromString(FString::Printf(TEXT("%s\nINNKEEPER"),Inn.Name)));
    Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Sign->SetWorldSize(32.f);
    Sign->SetTextRenderColor(FColor(255,216,148));
    Sign->SetRelativeLocation(Local+FVector(0,0,250));
    Sign->RegisterComponent();
   }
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

void AMoonfallArena::BuildCampaignDragonRoosts() {
 if(!bEnableCampaignDragonRoosts||!HasAuthority()||!GetWorld()||
    !GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>()||
    !IsValid(CampaignDragonFloors)||!CampaignDragonFloors->GetStaticMesh()||CampaignDragons.Num()>0)return;
 using namespace MoonfallCampaignDragons;
 for(TActorIterator<AMoonfallArena> It(GetWorld());It;++It)
  if(*It!=this&&It->CampaignDragonFloors&&It->CampaignDragonFloors->GetInstanceCount()>0)return;
 CampaignDragonFloors->ClearInstances();
 for(int32 Zone=0;Zone<Count;++Zone) {
  const auto* Site=Get(Zone);
  const float X=CenterX(Zone);
  CampaignDragonFloors->AddInstance(FTransform(FRotator::ZeroRotator,FVector(X,LairY,-20),FVector(36,36,.4f)));
  CampaignDragonFloors->AddInstance(FTransform(FRotator::ZeroRotator,FVector(X,(LairY+RoadY)*.5f,-20),FVector(6,45,.4f)));
  auto* Sign=NewObject<UTextRenderComponent>(this);
  if(IsValid(Sign)) {
   Sign->SetupAttachment(GetRootComponent());
   Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Sign->SetGenerateOverlapEvents(false);
   Sign->SetText(FText::FromString(FString::Printf(TEXT("%s | LV %d"),UTF8_TO_TCHAR(Site->Lair),Site->Level)));
   Sign->SetWorldSize(44.f);
   Sign->SetRelativeLocation(FVector(X,LairY-1500.f,200));
   Sign->SetRelativeRotation(FRotator(0,-90,0));
   Sign->RegisterComponent();
   CampaignDragonSigns.Add(Sign);
  }
 }
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared)return;
 Shared->Load(GetWorld());
 if(Shared->bBlocked)return;
 for(int32 Zone=0;Zone<Count;++Zone)
  UMoonfallDragonPopulationSubsystem::RegisterRoost(this,Zone,GetActorTransform().TransformPosition(FVector(CenterX(Zone),LairY,0)),false);
 CampaignDragons.SetNum(Count);
 GetWorldTimerManager().SetTimer(CampaignDragonTimer,this,&AMoonfallArena::UpdateCampaignDragonPopulation,1.f,true);
}
void AMoonfallArena::RecordCampaignDragonDefeat(AMoonfallEnemy* Enemy) {
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared||!Shared->bLoaded)return;
 if(!HasAuthority()||!IsValid(Enemy)||Enemy->GetOwner()!=this||Enemy->Health>0.f)return;
 const auto D=MoonfallDragonPopulation::Get(Enemy->DragonPopulationId);
 if(D.Id<0||D.Region<0||D.Region>=MoonfallCampaignDragons::Count||
    !CampaignDragons.IsValidIndex(D.Region)||CampaignDragons[D.Region].Get()!=Enemy||
    D.Species!=Enemy->DragonProfileId)return;
 if(Shared->Record(D.Id))bDragonWaitForDeparture[D.Region]=true;
}
void AMoonfallArena::UpdateCampaignDragonPopulation() {
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared||!Shared->bLoaded)return;
 using namespace MoonfallCampaignDragons;
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!IsValid(CampaignDragonFloors)||CampaignDragons.Num()!=Count)return;
 if(!Shared->Flush())return;
 auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!IsValid(Hero)||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f||Hero->IsNearStartingSanctuary())return;
 if(Hero->bInventoryOpen||Hero->bOptionsOpen||Hero->bAtlasOpen||Hero->bResidentContextOpen||
    Hero->bTalentWebOpen||Hero->bCharacterStatsOpen||Hero->bSpellBookOpen||Hero->bQuestLogOpen||
    Hero->bCharacterRacePageOpen||Hero->bCharacterRepPageOpen||Hero->bCharacterProfessionsPageOpen||Hero->FocusedResident.IsValid()||
    Hero->IsRecentlyInCombatForAmbientAI())return;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallCampaignDragonGround),false);
 Query.AddIgnoredActor(Hero);
 for(int32 Zone=0;Zone<Count;++Zone) {
  const FVector Center=GetActorTransform().TransformPosition(FVector(CenterX(Zone),LairY,0));
  const float Distance=FVector::Dist2D(Center,Hero->GetActorLocation());
  if(!FMath::IsFinite(Distance))continue;
  if(bDragonWaitForDeparture[Zone]) {
   if(Distance>2800.f)bDragonWaitForDeparture[Zone]=false;
   continue;
  }
 if(IsValid(CampaignDragons[Zone])&&MoonfallDragonPopulation::CanRetire(Distance,CampaignDragons[Zone]->Health,CampaignDragons[Zone]->GetMaxHealthAtSpawn())){
  CampaignDragons[Zone]->Destroy();CampaignDragons[Zone]=nullptr;
 }
  if(IsValid(CampaignDragons[Zone])||Distance>2400.f||Distance<1500.f)continue;
  const auto D=MoonfallDragonPopulation::Get(Shared->Defeats.Next(Zone));
  if(D.Id<0)continue;
  FHitResult Ground;
  if(Center.ContainsNaN()||!GetWorld()->LineTraceSingleByChannel(Ground,Center+FVector(0,0,300),Center-FVector(0,0,100),ECC_Visibility,Query)||
     Ground.GetComponent()!=CampaignDragonFloors.Get()||Ground.ImpactNormal.Z<.7f)continue;
  const FVector Landing=Ground.ImpactPoint+FVector(0,0,100);
  if(GetWorld()->OverlapBlockingTestByChannel(Landing,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(75.f),Query))continue;
  const FTransform Spawn(FRotator::ZeroRotator,Landing);
  auto* Enemy=GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(AMoonfallEnemy::StaticClass(),Spawn,this,nullptr,ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
  if(!IsValid(Enemy))continue;
  Enemy->DragonProfileId=D.Species;
  Enemy->DragonPopulationId=D.Id;
  Enemy->EncounterLevelOverride=D.Level;
  Enemy->Tags.AddUnique(FName(TEXT("MoonfallCampaignDragon")));
  Enemy->FinishSpawning(Spawn);
  if(IsValid(Enemy))CampaignDragons[Zone]=Enemy;
  break; // one spawn per pulse; no simultaneous population burst
 }
}
