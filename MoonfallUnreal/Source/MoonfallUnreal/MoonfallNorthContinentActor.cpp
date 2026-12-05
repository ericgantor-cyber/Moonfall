#include "MoonfallNorthContinentActor.h"
#include "MoonfallNorthContinentLayout.h"
#include "MoonfallDragonProfiles.h"
#include "MoonfallDragonLairDesign.h"
#include "MoonfallEnemy.h"
#include "MoonfallHeroPawn.h"
#include "Kismet/GameplayStatics.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "CollisionQueryParams.h"
#include "Containers/ArrayView.h"
namespace {
struct FDragonSite { int32 Id,Province,X,Y; };
constexpr FDragonSite DragonSites[]={{0,3,-4000,0},{1,5,-4000,0},{2,6,4000,0},{3,3,4000,0},{4,8,4000,0},{6,7,-4000,0},{7,6,-4000,0},{8,4,-4000,0},{9,2,4000,0},{10,1,-4000,0},{11,7,4000,0},{12,5,4000,0},{13,0,-4000,0},{14,8,-4000,0},{16,0,4000,0},{17,1,4000,0},{18,2,-4000,0},{19,4,4000,0},{20,2,0,4000},{21,4,0,4000},{24,1,0,4000},{25,3,0,4000},{26,5,0,4000},{27,6,0,-4000},{28,7,0,4000},{29,8,0,4000},{30,0,0,4000},{31,1,0,-4000},{32,2,0,-4000},{33,3,0,-4000},{34,4,0,-4000},{35,5,0,-4000},{36,6,0,4000},{37,8,0,-4000},{38,0,0,-4000},{39,1,-4000,-4000},{40,2,4000,4000},{41,3,-4000,4000},{42,4,-4000,-4000},{43,5,-4000,4000},{44,7,0,-4000}};
// Infernal is exclusive to the separate Hellforge sandbox, not a northern province.
constexpr FDragonSite HellforgeSites[]={{5,0,4000,0},{15,0,-4000,0},{22,0,0,4000},{23,0,0,-4000},{45,0,4000,4000}};
constexpr bool ValidDragonSites() {
 uint64 Seen=0;
 for(const auto& S:DragonSites) {
  if(!MoonfallDragons::Profile(S.Id)||S.Province<0||S.Province>=MoonfallNorth::ZoneCount||!((S.X==0||S.X==4000||S.X==-4000)&&(S.Y==0||S.Y==4000||S.Y==-4000)&&(S.X!=0||S.Y!=0)))return false;
  if(MoonfallDragons::Equal(MoonfallDragons::Profiles[S.Id].Region,"dom_kingdom")||(Seen&(uint64{1}<<S.Id)))return false;
  Seen|=uint64{1}<<S.Id;
  for(const auto& Other:DragonSites)if(S.Id!=Other.Id) {
   const auto& A=MoonfallNorth::ContinentCenters[S.Province];
   const auto& B=MoonfallNorth::ContinentCenters[Other.Province];
   const int DX=A.Xcm+S.X-B.Xcm-Other.X;
   const int DY=A.Ycm+S.Y-B.Ycm-Other.Y;
   // All lair pads are 3600 cm square; preserve separation even across provinces.
   if(DX>-3600&&DX<3600&&DY>-3600&&DY<3600)return false;
  }
 }
 for(const auto& S:HellforgeSites) {
  if(!MoonfallDragons::Profile(S.Id)||S.Province!=0||!((S.X==0||S.X==4000||S.X==-4000)&&(S.Y==0||S.Y==4000||S.Y==-4000)&&(S.X!=0||S.Y!=0)))return false;
  if(!MoonfallDragons::Equal(MoonfallDragons::Profiles[S.Id].Region,"dom_kingdom")||(Seen&(uint64{1}<<S.Id)))return false;
  Seen|=uint64{1}<<S.Id;
  for(const auto& Other:HellforgeSites)if(S.Id!=Other.Id&&S.X==Other.X&&S.Y==Other.Y)return false;
 }
 return Seen==((uint64{1}<<MoonfallDragons::Count)-1u);
}
static_assert(ValidDragonSites(),"Every dragon must have exactly one distinct lair");
TArrayView<const FDragonSite> ActiveDragonSites(bool bHellforge) {
 return bHellforge?TArrayView<const FDragonSite>(HellforgeSites,UE_ARRAY_COUNT(HellforgeSites)):
                   TArrayView<const FDragonSite>(DragonSites,UE_ARRAY_COUNT(DragonSites));
}
FVector SiteDirection(const FDragonSite& S) { return FVector(S.X,S.Y,0).GetSafeNormal2D(); }
FVector SitePosition(const FDragonSite& S) {
 const auto& P=MoonfallNorth::ContinentCenters[S.Province];
 return FVector(P.Xcm+S.X,P.Ycm+S.Y,0.f);
}
}
#include "MoonfallNorthLandmarks.h"
#include "MoonfallNorthClimate.h"
#include "MoonfallNorthBiomeTones.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

AMoonfallNorthContinentActor::AMoonfallNorthContinentActor() {
 PrimaryActorTick.bCanEverTick=false;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("NorthernContinentRoot")));
 ProvincePads=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ProvincePads"));
 ProvincePads->SetupAttachment(GetRootComponent());
 ProvinceRoads=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ProvinceRoads"));
 ProvinceRoads->SetupAttachment(GetRootComponent());
 DragonLairFloors=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DragonLairFloors"));
 DragonLairFloors->SetupAttachment(GetRootComponent());
 DragonLairFloors->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 DragonLairFloors->SetCollisionResponseToAllChannels(ECR_Block);
 DragonLairRuins=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DragonLairRuins"));
 DragonLairRuins->SetupAttachment(GetRootComponent());
 DragonLairRuins->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 DragonLairRuins->SetGenerateOverlapEvents(false);
 DragonLairRuins->SetCanEverAffectNavigation(false);
 DragonLairRuins->SetCullDistances(4500,6500);
 for(int32 I=0;I<UE_ARRAY_COUNT(DragonSites);++I) {
  auto* Sign=CreateDefaultSubobject<UTextRenderComponent>(FName(*FString::Printf(TEXT("DragonLairSign_%d"),I)));
  Sign->SetupAttachment(GetRootComponent());
  Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Sign->SetGenerateOverlapEvents(false);
  Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
  Sign->SetWorldSize(55.f);
  DragonLairSigns.Add(Sign);
 }
 ProvinceLandmarks=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ProvinceLandmarks"));
 ProvinceLandmarks->SetupAttachment(GetRootComponent());
 // One cheap surface group per biome keeps material color independent
 // without changing the original collision-enabled pad meshes.
 for (int32 Zone=0;Zone<MoonfallNorth::ZoneCount;++Zone) {
  UInstancedStaticMeshComponent* Overlay=CreateDefaultSubobject<UInstancedStaticMeshComponent>(
   FName(*FString::Printf(TEXT("NorthernBiomeSurface_%d"),Zone)));
  Overlay->SetupAttachment(GetRootComponent());
  Overlay->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Overlay->SetGenerateOverlapEvents(false);
  Overlay->SetCastShadow(false);
  BiomeSurfaceOverlays.Add(Overlay);
 }
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if (Cube.Succeeded()) {
  DragonLairFloors->SetStaticMesh(Cube.Object);
  DragonLairRuins->SetStaticMesh(Cube.Object);
  ProvincePads->SetStaticMesh(Cube.Object);
  ProvinceRoads->SetStaticMesh(Cube.Object);
  ProvinceLandmarks->SetStaticMesh(Cube.Object);
  for(UInstancedStaticMeshComponent* Overlay : BiomeSurfaceOverlays)
   if(IsValid(Overlay)) Overlay->SetStaticMesh(Cube.Object);
 }
 ProvincePads->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 ProvinceRoads->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 ProvincePads->SetCollisionResponseToAllChannels(ECR_Block);
 ProvinceRoads->SetCollisionResponseToAllChannels(ECR_Block);
 // Decorative biome silhouettes must never obstruct navigation or combat.
 ProvinceLandmarks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 ProvinceLandmarks->SetGenerateOverlapEvents(false);
 // Fixed-size non-ticking sign components. Never create components per frame.
 for (int32 Zone=0; Zone<MoonfallNorth::ZoneCount; ++Zone) {
  UTextRenderComponent* Sign=CreateDefaultSubobject<UTextRenderComponent>(
    FName(*FString::Printf(TEXT("NorthernZoneSign_%d"), Zone)));
  Sign->SetupAttachment(GetRootComponent());
  Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Sign->SetGenerateOverlapEvents(false);
  Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
  Sign->SetWorldSize(86.f);
  ProvinceSigns.Add(Sign);
 }
 for(int32 I=0;I<2*MoonfallNorth::RoadEdgeCount();++I) {
  auto* Sign=CreateDefaultSubobject<UTextRenderComponent>(FName(*FString::Printf(TEXT("NorthernRoadDirection_%d"),I)));
  Sign->SetupAttachment(GetRootComponent());
  Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Sign->SetGenerateOverlapEvents(false);
  Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
  Sign->SetWorldSize(65.f);
  Sign->SetTextRenderColor(FColor(239,222,176));
  RoadDirectionSigns.Add(Sign);
 }
}
void AMoonfallNorthContinentActor::OnConstruction(const FTransform& Transform) {
 Super::OnConstruction(Transform);
 if (!IsValid(ProvincePads) || !IsValid(ProvinceRoads) || !IsValid(ProvinceLandmarks)) return;
 ProvincePads->ClearInstances();
 if(IsValid(DragonLairFloors)) DragonLairFloors->ClearInstances();
 if(IsValid(DragonLairRuins)) DragonLairRuins->ClearInstances();
 for(const auto& Sign:DragonLairSigns)if(IsValid(Sign))Sign->SetText(FText::GetEmpty());
 ProvinceRoads->ClearInstances();
 ProvinceLandmarks->ClearInstances();
 for(UInstancedStaticMeshComponent* Overlay : BiomeSurfaceOverlays)
  if(IsValid(Overlay)) Overlay->ClearInstances();
 for (UTextRenderComponent* Sign : ProvinceSigns)
  if (IsValid(Sign)) Sign->SetText(FText::GetEmpty());
 if (!ProvincePads->GetStaticMesh() || !ProvinceRoads->GetStaticMesh()
     || !ProvinceLandmarks->GetStaticMesh()
     || !MoonfallNorth::ValidContinentCenters()
     || !MoonfallNorth::ValidLandmarks()
     || ProvinceSigns.Num() != MoonfallNorth::ZoneCount
     || BiomeSurfaceOverlays.Num() != MoonfallNorth::ZoneCount
     || !MoonfallNorth::ValidBiomeTones()) return;
 // Optional disconnected-from-towns lair pads connected by flat walkable trails.
 if(bEnableDragonLairs && IsValid(DragonLairFloors) && DragonLairFloors->GetStaticMesh()) {
  int32 LairIndex=0;
  for(const auto& S:ActiveDragonSites(bHellforgePreview)) {
   const FVector Center=SitePosition(S);
   const auto* D=MoonfallDragonLairs::Design(S.Id);
   const auto* Profile=MoonfallDragons::Profile(S.Id);
   if(D&&Profile&&IsValid(DragonLairRuins)&&DragonLairRuins->GetStaticMesh()) {
    // Leave the central combat area and entrance trail open; scenery is nonblocking.
    for(int32 I=0;I<D->Pillars;++I) {
     const float Angle=2.f*PI*float(I)/float(D->Pillars);
     const float H=float(D->Height)*(I%2==0?1.f:.65f);
     const FVector At=Center+FVector(FMath::Cos(Angle)*D->Radius,FMath::Sin(Angle)*D->Radius,H*.5f);
     DragonLairRuins->AddInstance(FTransform(FRotator(0,Angle*180.f/PI,0),At,FVector(1.2f,1.2f,H/100.f)));
    }
    if(DragonLairSigns.IsValidIndex(LairIndex)&&IsValid(DragonLairSigns[LairIndex])) {
     auto* Sign=DragonLairSigns[LairIndex].Get();
     Sign->SetText(FText::FromString(FString::Printf(TEXT("%s\n%s"),UTF8_TO_TCHAR(Profile->Lair),UTF8_TO_TCHAR(D->Clue))));
     Sign->SetTextRenderColor(FColor(D->Red,D->Green,D->Blue));
     Sign->SetRelativeLocation(Center-SiteDirection(S)*1550.f+FVector(0,0,200));
     Sign->SetRelativeRotation((-SiteDirection(S)).Rotation());
    }
   }
   ++LairIndex;
   DragonLairFloors->AddInstance(FTransform(FRotator::ZeroRotator,Center+FVector(0,0,-20),FVector(36.f,36.f,.4f)));
   const auto& P=MoonfallNorth::ContinentCenters[S.Province];
   const FVector Mid=(Center+FVector(P.Xcm,P.Ycm,0))*.5f;
   DragonLairFloors->AddInstance(FTransform(SiteDirection(S).Rotation(),Mid+FVector(0,0,-20),FVector(FVector(S.X,S.Y,0).Size2D()/100.f,8.f,.4f)));
  }
 }
 // Hellforge uses only its own arrival court, trail and lair, not the northern continent.
 if(bHellforgePreview) {
  for(const auto& Sign:RoadDirectionSigns)if(IsValid(Sign))Sign->SetText(FText::GetEmpty());
  if(!bEnableDragonLairs)return;
  const auto& Hub=MoonfallNorth::ContinentCenters[0];
  const FVector Center(Hub.Xcm,Hub.Ycm,0);
  ProvincePads->AddInstance(FTransform(FRotator::ZeroRotator,Center+FVector(0,0,-20),FVector(30,30,.4f)));
  if(IsValid(ProvinceSigns[0])) {
   ProvinceSigns[0]->SetText(FText::FromString(TEXT("DOM'S HELLFORGE\nTHE HELL KING'S WYRM")));
   ProvinceSigns[0]->SetTextRenderColor(FColor(242,100,48));
   ProvinceSigns[0]->SetRelativeLocation(Center+FVector(0,-900,240));
  }
  // Nonblocking forge spires, framing the arrival court and its exit.
  for(int32 I=0;I<6;++I) {
   const float Y=-1150.f+460.f*I;
   ProvinceLandmarks->AddInstance(FTransform(FRotator::ZeroRotator,Center+FVector(-1200,Y,250),FVector(1.8f,1.8f,5.f)));
  }
  return;
 }
 // One static plaza per zone, all with the same walkable Z=0 top face.
 for (int32 Zone=0; Zone<MoonfallNorth::ZoneCount; ++Zone) {
  const auto& P=MoonfallNorth::ContinentCenters[Zone];
  const float Half=static_cast<float>(MoonfallNorth::ProvincePadHalfSizeCm);
  ProvincePads->AddInstance(FTransform(FRotator::ZeroRotator,
    FVector(static_cast<float>(P.Xcm),static_cast<float>(P.Ycm),-20.f),
    FVector(Half/50.f,Half/50.f,0.4f)));
  // Thin decorative skin above the original slab: no collision and
  // never alters road height, traversal, divine models or gameplay.
  if(UInstancedStaticMeshComponent* Overlay=BiomeSurfaceOverlays[Zone]) {
   if(bEnableBiomeSurfacePreview && Overlay->GetStaticMesh()) {
    const float SurfaceHalf=Half-100.f;
    Overlay->AddInstance(FTransform(FRotator::ZeroRotator,
     FVector(static_cast<float>(P.Xcm),static_cast<float>(P.Ycm),2.f),
     FVector(SurfaceHalf/50.f,SurfaceHalf/50.f,0.03f)));
    const auto& Tone=MoonfallNorth::BiomeTones[Zone];
    if(UMaterialInstanceDynamic* MID=Overlay->CreateAndSetMaterialInstanceDynamic(0)) {
     MID->SetVectorParameterValue(TEXT("Color"),FLinearColor(
      FColor(static_cast<uint8>(Tone.Red),static_cast<uint8>(Tone.Green),
       static_cast<uint8>(Tone.Blue))));
    }
   }
  }
  if (UTextRenderComponent* Sign=ProvinceSigns[Zone]) {
   const auto& Region=MoonfallNorth::Zones[Zone];
   // Text first: climate remains legible without perceiving tint alone.
   // Does not alter actual UE5 sky, fog, weather particles or damage.
   const MoonfallNorth::FClimate* Climate=MoonfallNorth::ClimateFor(Zone);
   if (!Climate) continue;
   Sign->SetText(FText::FromString(FString::Printf(
     TEXT("%s | LVL %d\n%s\n%s"),
     UTF8_TO_TCHAR(Region.Name), Region.SuggestedLevel,
     UTF8_TO_TCHAR(Region.Hub), UTF8_TO_TCHAR(Climate->Name))));
   Sign->SetTextRenderColor(FColor(Climate->Red, Climate->Green, Climate->Blue));
   Sign->SetRelativeLocation(FVector(
     static_cast<float>(P.Xcm),static_cast<float>(P.Ycm),220.f));
  }
 }
 for(UTextRenderComponent* Sign:RoadDirectionSigns) if(IsValid(Sign)) Sign->SetText(FText::GetEmpty());
 int32 DirectionIndex=0;
 // One road per undirected graph edge: no duplicated bridges or actor ticks.
 for (int32 A=0; A<MoonfallNorth::ZoneCount; ++A) {
  for (int32 B=A+1; B<MoonfallNorth::ZoneCount; ++B) {
   if (!MoonfallNorth::Linked(A,B)) continue;
   const auto& PA=MoonfallNorth::ContinentCenters[A];
   const auto& PB=MoonfallNorth::ContinentCenters[B];
   const float DX=static_cast<float>(PB.Xcm-PA.Xcm);
   const float DY=static_cast<float>(PB.Ycm-PA.Ycm);
   const float Length=FMath::Sqrt(DX*DX+DY*DY);
   if (!FMath::IsFinite(Length) || Length<1.f) continue;
   const FVector Midpoint((PA.Xcm+PB.Xcm)*0.5f,
     (PA.Ycm+PB.Ycm)*0.5f,-20.f);
   const FRotator Rotation(0.f,FMath::RadiansToDegrees(FMath::Atan2(DY,DX)),0.f);
   ProvinceRoads->AddInstance(FTransform(Rotation,Midpoint,
     FVector(Length/100.f,MoonfallNorth::RoadHalfWidthCm/50.f,0.4f)));
   for(int32 Side=0;Side<2;++Side) {
    const int32 From=Side==0?A:B,To=Side==0?B:A;
    const auto Cue=MoonfallNorth::RoadSign(From,To);
    const int32 Index=DirectionIndex++;
    if(!bEnableRoadDirections||!RoadDirectionSigns.IsValidIndex(Index)) continue;
    if(auto* Sign=RoadDirectionSigns[Index].Get()) {
     const FVector Along=FVector(Cue.DX,Cue.DY,0).GetSafeNormal();
     const FVector Across(-Along.Y,Along.X,0);
     Sign->SetRelativeLocation(FVector(Cue.X,Cue.Y,250)+Across*320.f);
     Sign->SetRelativeRotation((-Along).Rotation());
     Sign->SetText(FText::FromString(FString::Printf(TEXT("ROAD TO %s\n%s"),UTF8_TO_TCHAR(MoonfallNorth::Zones[To].Name),UTF8_TO_TCHAR(MoonfallNorth::Zones[To].Hub))));
    }
   }
  }
 }
 // Fixed decorative silhouettes per biome: 18 non-colliding instances total.
 // Replace these cubes with authored environmental meshes/materials in the editor.
 for (int32 Index=0; Index<MoonfallNorth::LandmarkCount; ++Index) {
  const auto& L=MoonfallNorth::Landmarks[Index];
  const auto& P=MoonfallNorth::ContinentCenters[L.Province];
  const float HalfHeight=static_cast<float>(L.HeightCm)*0.5f;
  ProvinceLandmarks->AddInstance(FTransform(FRotator::ZeroRotator,
    FVector(static_cast<float>(P.Xcm+L.OffsetXcm),
      static_cast<float>(P.Ycm+L.OffsetYcm),HalfHeight),
    FVector(static_cast<float>(L.HalfWidthCm)/50.f,
      static_cast<float>(L.HalfWidthCm)/50.f,HalfHeight/50.f)));
 }
}
FVector AMoonfallNorthContinentActor::GetProvinceCenterWorldLocation(int32 ProvinceIndex) const {
 if (!MoonfallNorth::ValidZone(ProvinceIndex)) return GetActorLocation();
 const auto& P=MoonfallNorth::ContinentCenters[ProvinceIndex];
 return GetActorTransform().TransformPosition(
  FVector(static_cast<float>(P.Xcm),static_cast<float>(P.Ycm),100.f));
}

void AMoonfallNorthContinentActor::BeginPlay() {
 Super::BeginPlay();
 if(!bEnableDragonLairs||!HasAuthority()||!GetWorld()||!GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()
    ||!IsValid(DragonLairFloors)||DragonLairFloors->GetInstanceCount()!=2*ActiveDragonSites(bHellforgePreview).Num()) return;
 auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
 if(!IsValid(Preview))return;
 Preview->EnsureDragonHuntsLoaded();
 // A corrupt or future-version save must not silently become a fresh hunt.
 if(Preview->IsDragonSaveBlocked())return;
 // Avoid duplicate populations if a second continent preview is accidentally placed.
 for(TActorIterator<AMoonfallNorthContinentActor> It(GetWorld());It;++It)
  if(*It!=this && (It->PreviewDragons.Num()>0||It->PreviewDragonWardens.Num()>0)) return;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallDragonLairGround),false);
 for(const auto& S:ActiveDragonSites(bHellforgePreview)) {
  const auto* P=MoonfallDragons::Profile(S.Id);
  if(!P)continue;
  const auto& Hub=MoonfallNorth::ContinentCenters[S.Province];
  const FVector WardenLocation=GetActorTransform().TransformPosition(FVector(Hub.Xcm,Hub.Ycm,80.f)+SiteDirection(S)*1150.f+FVector(-SiteDirection(S).Y,SiteDirection(S).X,0)*150.f);
  const FTransform WardenTransform(FRotator::ZeroRotator,WardenLocation);
  auto* Warden=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(AMoonfallWorldNPC::StaticClass(),WardenTransform,this,nullptr,
    ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
  if(IsValid(Warden)) {
   Warden->DragonContractId=S.Id;
   Warden->bEssentialQuestGiver=true;
   Warden->bUsePersonalityRoutines=false;
   Warden->bAllowLocalScoutGuidance=false;
   Warden->ResidentId=FName(*FString::Printf(TEXT("DragonWarden_%d"),S.Id));
   Warden->DisplayName=FText::FromString(FString::Printf(TEXT("%s Hunt Warden"),UTF8_TO_TCHAR(P->Name)));
   Warden->Greeting=FText::FromString(UTF8_TO_TCHAR(P->Quest));
   Warden->Tags.AddUnique(FName(TEXT("MoonfallDragonQuestPreview")));
   Warden->FinishSpawning(WardenTransform);
   if(IsValid(Warden)){PreviewDragonWardens.Add(Warden);Preview->RegisterDragonObjective(S.Id,0,Warden);}
  }
  // Lore remains inspectable after a dragon is slain; never gate the fight on it.
  const auto* Design=MoonfallDragonLairs::Design(S.Id);
  if(Design) {
   const FVector CluePosition=GetActorTransform().TransformPosition(SitePosition(S)-SiteDirection(S)*1450.f+FVector(-SiteDirection(S).Y,SiteDirection(S).X,0)*240.f+FVector(0,0,80.f));
   const FTransform ClueTransform(FRotator::ZeroRotator,CluePosition);
   auto* Clue=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(AMoonfallWorldNPC::StaticClass(),ClueTransform,this,nullptr,
      ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
   if(IsValid(Clue)) {
    Clue->DragonContractId=S.Id;
    Clue->bEssentialQuestGiver=true;
    Clue->bUsePersonalityRoutines=false;
    Clue->bAllowLocalScoutGuidance=false;
    Clue->ResidentId=FName(*FString::Printf(TEXT("DragonClue_%d"),S.Id));
    Clue->DisplayName=FText::FromString(UTF8_TO_TCHAR(Design->Clue));
    Clue->Greeting=FText::FromString(UTF8_TO_TCHAR(Design->Lore));
    Clue->Tags.AddUnique(FName(TEXT("MoonfallDragonCluePreview")));
    Clue->FinishSpawning(ClueTransform);
    if(IsValid(Clue)){PreviewDragonWardens.Add(Clue);Preview->RegisterDragonObjective(S.Id,1,Clue);}
   }
  }
  if(Preview->HasDragonDefeat(S.Id))continue;
  const FVector Center=GetActorTransform().TransformPosition(SitePosition(S));
  FHitResult Ground;
  if(Center.ContainsNaN()||!GetWorld()->LineTraceSingleByChannel(Ground,Center+FVector(0,0,300),Center-FVector(0,0,100),ECC_Visibility,Params)
    ||(Ground.GetComponent()!=DragonLairFloors.Get()&&Ground.GetComponent()!=ProvinceRoads.Get())||Ground.ImpactNormal.Z<.7f) continue;
  const FVector Landing=Ground.ImpactPoint+FVector(0,0,100);
  if(GetWorld()->OverlapBlockingTestByChannel(Landing,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(75.f),Params))continue;
  const FTransform Spawn(FRotator::ZeroRotator,Landing);
  auto* Enemy=GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(AMoonfallEnemy::StaticClass(),Spawn,this,nullptr,
    ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
  if(!IsValid(Enemy))continue;
  Enemy->DragonProfileId=S.Id;
  Enemy->Tags.AddUnique(FName(TEXT("MoonfallDragonLairPreview")));
  Enemy->FinishSpawning(Spawn);
  if(IsValid(Enemy)){PreviewDragons.Add(Enemy);Preview->RegisterDragonObjective(S.Id,2,Enemy);}
 }
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared)return;
 Shared->Load(GetWorld());
 if(!Shared->bBlocked){PopulationDragons.SetNum(10);GetWorldTimerManager().SetTimer(PopulationTimer,this,&AMoonfallNorthContinentActor::UpdatePopulationDragons,1.f,true);}
}
void AMoonfallNorthContinentActor::EndPlay(const EEndPlayReason::Type Reason) {
 if(GetWorld())GetWorldTimerManager().ClearTimer(PopulationTimer);
 if(auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld()))Shared->Flush();
 for(const auto& Enemy:PopulationDragons)if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())Enemy->Destroy();
 PopulationDragons.Reset();
 for(const auto& Enemy:PreviewDragons) if(IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed())Enemy->Destroy();
 PreviewDragons.Reset();
 for(const auto& Warden:PreviewDragonWardens)if(IsValid(Warden)&&!Warden->IsActorBeingDestroyed())Warden->Destroy();
 PreviewDragonWardens.Reset();
 Super::EndPlay(Reason);
}

void AMoonfallNorthContinentActor::RecordPopulationDragonDefeat(AMoonfallEnemy* Enemy) {
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared||!Shared->bLoaded)return;
 if(!HasAuthority()||!IsValid(Enemy)||Enemy->GetOwner()!=this||Enemy->Health>0.f)return;
 const auto D=MoonfallDragonPopulation::Get(Enemy->DragonPopulationId);
 const int32 Index=D.Region-6;
 if(!PopulationDragons.IsValidIndex(Index)||PopulationDragons[Index].Get()!=Enemy||D.Species!=Enemy->DragonProfileId)return;
 if(Shared->Record(D.Id))bPopulationWaitForDeparture[Index]=true;
}
void AMoonfallNorthContinentActor::UpdatePopulationDragons() {
 auto* Shared=UMoonfallDragonPopulationSubsystem::GetState(GetWorld());
 if(!Shared||!Shared->bLoaded)return;
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!Shared->Flush()||PopulationDragons.Num()!=10)return;
 auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
 auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!IsValid(Preview)||Preview->IsDragonSaveBlocked()||!IsValid(Hero)||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f||
    Hero->bInventoryOpen||Hero->bOptionsOpen||Hero->bAtlasOpen||Hero->bResidentContextOpen||
    Hero->bTalentWebOpen||Hero->bCharacterStatsOpen||Hero->bSpellBookOpen||Hero->bQuestLogOpen||
    Hero->bCharacterRacePageOpen||Hero->bCharacterRepPageOpen||Hero->bCharacterProfessionsPageOpen||Hero->FocusedResident.IsValid()||
    Hero->IsRecentlyInCombatForAmbientAI())return;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallPopulationDragonGround),false);
 Query.AddIgnoredActor(Hero);
 // Reuse cleared lairs without replacing or duplicating their original hunt boss.
 for(int32 Index=bHellforgePreview?9:0;Index<(bHellforgePreview?10:9);++Index) {
  const int32 Region=Index+6;
  const auto D=MoonfallDragonPopulation::Get(Shared->Defeats.Next(Region));
  if(D.Id<0)continue;
  const FDragonSite* Site=nullptr;
  const FDragonSite* First=nullptr;
  for(const auto& Candidate:ActiveDragonSites(bHellforgePreview)){
   if(!bHellforgePreview&&Candidate.Province!=Index)continue;
   if(!First)First=&Candidate;
   if(Preview->HasDragonDefeat(Candidate.Id)){Site=&Candidate;break;}
  }
  if(!Site&&First)UMoonfallDragonPopulationSubsystem::RegisterRoost(this,Region,GetActorTransform().TransformPosition(SitePosition(*First)),true);
  if(!Site)continue;
  UMoonfallDragonPopulationSubsystem::RegisterRoost(this,Region,GetActorTransform().TransformPosition(SitePosition(*Site)),false);
  const FVector Center=GetActorTransform().TransformPosition(SitePosition(*Site));
  const float Distance=FVector::Dist2D(Center,Hero->GetActorLocation());
  if(!FMath::IsFinite(Distance))continue;
  if(bPopulationWaitForDeparture[Index]){if(Distance>2800.f)bPopulationWaitForDeparture[Index]=false;continue;}
  if(IsValid(PopulationDragons[Index])&&MoonfallDragonPopulation::CanRetire(Distance,PopulationDragons[Index]->Health,PopulationDragons[Index]->GetMaxHealthAtSpawn())){
   PopulationDragons[Index]->Destroy();PopulationDragons[Index]=nullptr;
  }
  if(IsValid(PopulationDragons[Index])||Distance<1500.f||Distance>2400.f)continue;
  FHitResult Ground;
  if(!GetWorld()->LineTraceSingleByChannel(Ground,Center+FVector(0,0,300),Center-FVector(0,0,100),ECC_Visibility,Query)||
     (Ground.GetComponent()!=DragonLairFloors.Get()&&Ground.GetComponent()!=ProvinceRoads.Get())||Ground.ImpactNormal.Z<.7f)continue;
  const FVector Landing=Ground.ImpactPoint+FVector(0,0,100);
  if(GetWorld()->OverlapBlockingTestByChannel(Landing,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(75.f),Query))continue;
  const FTransform Spawn(FRotator::ZeroRotator,Landing);
  auto* Enemy=GetWorld()->SpawnActorDeferred<AMoonfallEnemy>(AMoonfallEnemy::StaticClass(),Spawn,this,nullptr,ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
  if(!IsValid(Enemy))continue;
  Enemy->DragonProfileId=D.Species;
  Enemy->DragonPopulationId=D.Id;
  Enemy->EncounterLevelOverride=D.Level;
  Enemy->Tags.AddUnique(FName(TEXT("MoonfallPopulationDragon")));
  Enemy->FinishSpawning(Spawn);
  if(IsValid(Enemy))PopulationDragons[Index]=Enemy;
  break;
 }
}
