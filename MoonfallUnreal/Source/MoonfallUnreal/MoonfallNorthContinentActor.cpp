#include "MoonfallNorthContinentActor.h"
#include "MoonfallNorthContinentLayout.h"
#include "MoonfallNorthLandmarks.h"
#include "MoonfallNorthClimate.h"
#include "MoonfallNorthBiomeTones.h"
#include "MoonfallNorthScenicLayout.h"
#include "MoonfallNorthScenicRelief.h"
#include "MoonfallNorthTerrainPolicy.h"
#include "MoonfallNorthReferenceCorridor.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

AMoonfallNorthContinentActor::AMoonfallNorthContinentActor() {
 PrimaryActorTick.bCanEverTick=false;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("NorthernContinentRoot")));
 ReferenceTerrain=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ReferenceTerrain"));
 ReferenceTerrain->SetupAttachment(GetRootComponent());
 ReferenceTerrain->SetCollisionProfileName(TEXT("BlockAll"));
 ReferenceTerrain->SetGenerateOverlapEvents(false);
 ReferenceTerrain->bUseComplexAsSimpleCollision=true;
 ProvincePads=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ProvincePads"));
 ProvincePads->SetupAttachment(GetRootComponent());
 ProvinceRoads=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ProvinceRoads"));
 ProvinceRoads->SetupAttachment(GetRootComponent());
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
 CoastalRockPreview=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("CoastalRockPreview"));
 AutumnTreePreview=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("AutumnTreePreview"));
 AutumnCanopyPreview=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("AutumnCanopyPreview"));
 CoastalScrubPreview=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("CoastalScrubPreview"));
 CoastalReliefPreview=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("CoastalReliefPreview"));
 WoodlandReliefPreview=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WoodlandReliefPreview"));
 for(auto* Group:{CoastalRockPreview.Get(),AutumnTreePreview.Get(),AutumnCanopyPreview.Get(),CoastalScrubPreview.Get(),CoastalReliefPreview.Get(),WoodlandReliefPreview.Get()}){
  Group->SetupAttachment(GetRootComponent());
  Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Group->SetGenerateOverlapEvents(false);
  Group->SetCanEverAffectNavigation(false);
 }
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 if(Sphere.Succeeded()){
  AutumnCanopyPreview->SetStaticMesh(Sphere.Object);
  CoastalScrubPreview->SetStaticMesh(Sphere.Object);
  CoastalReliefPreview->SetStaticMesh(Sphere.Object);
  WoodlandReliefPreview->SetStaticMesh(Sphere.Object);
 }
 if (Cube.Succeeded()) {
  ProvincePads->SetStaticMesh(Cube.Object);
  CoastalRockPreview->SetStaticMesh(Cube.Object);
  AutumnTreePreview->SetStaticMesh(Cube.Object);
  ProvinceRoads->SetStaticMesh(Cube.Object);
  ProvinceLandmarks->SetStaticMesh(Cube.Object);
  for(UInstancedStaticMeshComponent* Overlay : BiomeSurfaceOverlays)
   if(IsValid(Overlay)) Overlay->SetStaticMesh(Cube.Object);
 }
 for(int Zone=2;Zone<MoonfallNorth::ZoneCount;++Zone){
  auto* Group=CreateDefaultSubobject<UInstancedStaticMeshComponent>(
   FName(*FString::Printf(TEXT("RegionalScenery_%d"),Zone)));
  Group->SetupAttachment(GetRootComponent());
  Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Group->SetGenerateOverlapEvents(false);
  Group->SetCanEverAffectNavigation(false);
  const bool Rounded=MoonfallNorth::RegionalScenicProfiles[Zone-2].bRounded;
  if(Rounded&&Sphere.Succeeded())Group->SetStaticMesh(Sphere.Object);
  else if(Cube.Succeeded())Group->SetStaticMesh(Cube.Object);
  RegionalSceneryPreview.Add(Group);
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
 if(IsValid(ReferenceTerrain))ReferenceTerrain->ClearAllMeshSections();
 ProvincePads->ClearInstances();
 if(IsValid(CoastalRockPreview))CoastalRockPreview->ClearInstances();
 if(IsValid(AutumnTreePreview))AutumnTreePreview->ClearInstances();
 if(IsValid(AutumnCanopyPreview))AutumnCanopyPreview->ClearInstances();
 if(IsValid(CoastalScrubPreview))CoastalScrubPreview->ClearInstances();
 if(IsValid(CoastalReliefPreview))CoastalReliefPreview->ClearInstances();
 if(IsValid(WoodlandReliefPreview))WoodlandReliefPreview->ClearInstances();
 for(UInstancedStaticMeshComponent* Group:RegionalSceneryPreview)if(IsValid(Group))Group->ClearInstances();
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
 const bool bAllTerrain=bEnableReferenceTerrain&&bExpandReferenceTerrain&&bEnableAllProvinceTerrain&&IsValid(ReferenceTerrain);
 const int TerrainZoneCount=bAllTerrain?MoonfallNorth::ZoneCount:2;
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
   if(bEnableBiomeSurfacePreview && Overlay->GetStaticMesh() && !(bEnableReferenceTerrain&&IsValid(ReferenceTerrain)&&Zone<TerrainZoneCount)) {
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
 // Continuous heightfields sit just above the original collision pads.
 // The road and central clearing height remains constant.
 if(bEnableReferenceTerrain&&IsValid(ReferenceTerrain)){
  constexpr int N=MoonfallNorth::TerrainSide;
  const int Step=bExpandReferenceTerrain?MoonfallNorth::ExpandedTerrainStep:MoonfallNorth::TerrainStep;
  const int Extent=MoonfallNorth::ReferenceExtent(bExpandReferenceTerrain);
  for(int Zone=0;Zone<TerrainZoneCount;++Zone){
   TArray<FVector> Vertices,Normals;
   TArray<FVector2D> UV;
   TArray<int32> Indices;
   TArray<FColor> Colors;
   TArray<FProcMeshTangent> Tangents;
   Vertices.Reserve(N*N);Normals.Reserve(N*N);UV.Reserve(N*N);
   Indices.Reserve((N-1)*(N-1)*6);
   const auto C=MoonfallNorth::ContinentCenters[Zone];
   for(int J=0;J<N;++J)for(int I=0;I<N;++I){
    const int X=I*Step-Extent,Y=J*Step-Extent;
    const int H=MoonfallNorth::TerrainHeight(Zone,X,Y,bExpandReferenceTerrain);
    const double DX=MoonfallNorth::TerrainHeight(Zone,X+Step,Y,bExpandReferenceTerrain)-MoonfallNorth::TerrainHeight(Zone,X-Step,Y,bExpandReferenceTerrain);
    const double DY=MoonfallNorth::TerrainHeight(Zone,X,Y+Step,bExpandReferenceTerrain)-MoonfallNorth::TerrainHeight(Zone,X,Y-Step,bExpandReferenceTerrain);
    Vertices.Add(FVector(C.Xcm+X,C.Ycm+Y,H+4));
    Normals.Add(FVector(-DX,-DY,2*Step).GetSafeNormal());
    UV.Add(FVector2D(I/float(N-1),J/float(N-1)));
    if(I+1<N&&J+1<N){
     const int A=J*N+I;
     Indices.Append({A,A+N,A+1,A+1,A+N,A+N+1});
    }
   }
   ReferenceTerrain->CreateMeshSection(Zone,Vertices,Indices,Normals,UV,Colors,Tangents,true);
  }
  if(bExpandReferenceTerrain){
   constexpr int Rows=MoonfallNorth::CorridorSegments,Cols=MoonfallNorth::CorridorColumns;
   int Section=TerrainZoneCount;
   for(int From=0;From<TerrainZoneCount;++From)for(int To=From+1;To<TerrainZoneCount;++To){
   if(!MoonfallNorth::Linked(From,To))continue;
   const auto A=MoonfallNorth::ContinentCenters[From],B=MoonfallNorth::ContinentCenters[To];
   const FVector Start(A.Xcm,A.Ycm,0),End(B.Xcm,B.Ycm,0);
   const FVector Along=(End-Start).GetSafeNormal(),Across(-Along.Y,Along.X,0);
   TArray<FVector> V,Normals;
   TArray<FVector2D> UV;
   TArray<int32> I;
   TArray<FColor> Colors;
   TArray<FProcMeshTangent> Tangents;
   for(int R=0;R<=Rows;++R)for(int C=0;C<Cols;++C){
    const double U=double(C)/(Cols-1);
    const double Side=(U*2-1)*MoonfallNorth::CorridorHalfWidth(R);
    const FVector P=FMath::Lerp(Start,End,MoonfallNorth::CorridorT(R,From,To))+Across*Side;
    V.Add(P+FVector(0,0,2+MoonfallNorth::CorridorHeight(R,C)));
    UV.Add(FVector2D(U,double(R)/Rows));
    Normals.Add(FVector::UpVector);
    if(R<Rows&&C<Cols-1){
     const int K=R*Cols+C;
     I.Append({K,K+1,K+Cols,K+1,K+Cols+1,K+Cols});
    }
   }
   ReferenceTerrain->CreateMeshSection(Section++,V,I,Normals,UV,Colors,Tangents,true);
   }
  }
 }
 // Optional bounded reference silhouettes; no collision or actor ticks.
 if(bEnableReferenceScenery){
  const bool bDense=bEnableReferenceTerrain&&bExpandReferenceTerrain&&IsValid(ReferenceTerrain);
  for(int Zone=0;Zone<2;++Zone){
   auto* Group=Zone==0?CoastalRockPreview.Get():AutumnTreePreview.Get();
   if(!IsValid(Group)||!Group->GetStaticMesh())continue;
   const auto& Center=MoonfallNorth::ContinentCenters[Zone];
   for(int I=0;I<MoonfallNorth::ReferenceScenicCount(bDense);++I){
    const auto P=MoonfallNorth::ScenicAt(Zone,I,bDense);
    Group->AddInstance(FTransform(FRotator(0.f,static_cast<float>(I*47%360),0.f),
      FVector(Center.Xcm+P.X,Center.Ycm+P.Y,P.Height*.5f+(bEnableReferenceTerrain&&IsValid(ReferenceTerrain)?MoonfallNorth::TerrainMeshHeight(Zone,P.X,P.Y,bExpandReferenceTerrain)+4:0)),
      FVector(P.Radius*.70f/50.f,P.Radius*.70f/50.f,P.Height/100.f)));
    auto* Detail=Zone==1?AutumnCanopyPreview.Get():CoastalScrubPreview.Get();
    if(!IsValid(Detail)||!Detail->GetStaticMesh())continue;
    // Keep the entire layered preview inside the original reserved radius.
    const int Layers=Zone==1?3:2;
    for(int Layer=0;Layer<Layers;++Layer){
     const float Width=P.Radius*(Zone==1?(0.98f-Layer*.16f):.48f);
     const float Offset=Zone==1?0.f:(Layer==0?-P.Radius*.42f:P.Radius*.42f);
     const float Z=Zone==1?P.Height*(.72f+Layer*.17f):P.Height*.32f;
     Detail->AddInstance(FTransform(FRotator::ZeroRotator,
      FVector(Center.Xcm+P.X+Offset,Center.Ycm+P.Y,Z+(bEnableReferenceTerrain&&IsValid(ReferenceTerrain)?MoonfallNorth::TerrainMeshHeight(Zone,P.X,P.Y,bExpandReferenceTerrain)+4:0)),
      FVector(Width/50.f,Width/50.f,Zone==1?1.9f:.65f)));
    }
   }
  }
 }
 if(bEnableReferenceScenery&&bAllTerrain){
  for(int Zone=2;Zone<MoonfallNorth::ZoneCount;++Zone){
   if(!RegionalSceneryPreview.IsValidIndex(Zone-2))continue;
   auto* Group=RegionalSceneryPreview[Zone-2].Get();
   if(!IsValid(Group)||!Group->GetStaticMesh())continue;
   const auto C=MoonfallNorth::ContinentCenters[Zone];
   for(int I=0;I<MoonfallNorth::RegionalScenicCount;++I){
    const auto P=MoonfallNorth::RegionalScenicAt(Zone,I);
    const double H=MoonfallNorth::TerrainMeshHeight(Zone,P.X,P.Y,true)+4;
    Group->AddInstance(FTransform(FRotator(0.f,float((I*47+Zone*29)%360),0.f),
      FVector(C.Xcm+P.X,C.Ycm+P.Y,H+P.Height*.5f),
      FVector(P.Radius*.70f/50.f,P.Radius*.70f/50.f,P.Height/100.f)));
   }
  }
 }
 if(bEnableReferenceRelief){
  for(const auto& R:MoonfallNorth::ScenicRelief){
   // Do not place noncolliding relief on the enlarged walkable ground.
   if(bEnableReferenceTerrain&&bExpandReferenceTerrain&&IsValid(ReferenceTerrain)&&
      FMath::Abs(R.X)<MoonfallNorth::ExpandedTerrainExtent+R.HalfX&&
      FMath::Abs(R.Y)<MoonfallNorth::ExpandedTerrainExtent+R.HalfY)continue;
   auto* Group=R.Zone==0?CoastalReliefPreview.Get():WoodlandReliefPreview.Get();
   if(!IsValid(Group)||!Group->GetStaticMesh())continue;
   const auto& Center=MoonfallNorth::ContinentCenters[R.Zone];
   Group->AddInstance(FTransform(FRotator::ZeroRotator,
    FVector(Center.Xcm+R.X,Center.Ycm+R.Y,R.CenterZ),
    FVector(R.HalfX/50.f,R.HalfY/50.f,R.HalfZ/50.f)));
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
