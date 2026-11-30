// Native opt-in asset test; never creates or overwrites asset packages.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallCustomPlayerPawn.h"
#include "MoonfallUnrealGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerStart.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace1D.h"
#include "ReferenceSkeleton.h"
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomPlayerImportedAssetTest,
 "Moonfall.Character.CustomPlayerImportedAsset",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FMoonfallCustomPlayerImportedAssetTest::RunTest(const FString& Parameters)
{
 // Source-only/native gameplay suites may run before the optional art import.
 // The dedicated native asset runner supplies this flag and fails closed.
 if(!FParse::Param(FCommandLine::Get(),TEXT("MoonfallRequireCustomPlayerAsset"))){
  AddInfo(TEXT("Custom player asset test not requested; no import evidence produced."));
  return true;
 }
 USkeletalMesh* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/SK_MF_CustomPlayerPhysiquePilot.SK_MF_CustomPlayerPhysiquePilot"));
 if(!TestNotNull(TEXT("Imported custom player skeletal mesh"),Mesh))return false;
 if(!TestNotNull(TEXT("Imported custom player skeleton"),Mesh->GetSkeleton()))return false;
 // Exercise the same preflight used by live assignment without changing a pawn or save.
 using Hero=AMoonfallHeroPawn;
 TestTrue(TEXT("Empty unanimated body accepts reviewed pilot"),Hero::IsCompatibleCustomPlayerPhysiqueBody(nullptr,Mesh,false));
 TestFalse(TEXT("Empty animated body rejects automatic assignment"),Hero::IsCompatibleCustomPlayerPhysiqueBody(nullptr,Mesh,true));
 TestTrue(TEXT("Existing same-rig body accepts reviewed pilot"),Hero::IsCompatibleCustomPlayerPhysiqueBody(Mesh,Mesh,true));
 TestFalse(TEXT("Missing candidate rejected"),Hero::IsCompatibleCustomPlayerPhysiqueBody(Mesh,nullptr,false));
 USkeletalMesh* Unrigged=NewObject<USkeletalMesh>(GetTransientPackage());
 if(!TestNotNull(TEXT("Transient unrigged test mesh"),Unrigged))return false;
 TestFalse(TEXT("Unrigged candidate rejected"),Hero::IsCompatibleCustomPlayerPhysiqueBody(nullptr,Unrigged,false));
 TestFalse(TEXT("Existing incompatible rig preserved"),Hero::IsCompatibleCustomPlayerPhysiqueBody(Unrigged,Mesh,true));
 const FReferenceSkeleton& Ref=Mesh->GetRefSkeleton();
 const TCHAR* Bones[]={TEXT("root"),TEXT("pelvis"),TEXT("spine"),TEXT("chest"),TEXT("neck"),
  TEXT("head"),TEXT("upper_arm_l"),TEXT("forearm_l"),TEXT("hand_l"),
  TEXT("upper_arm_r"),TEXT("forearm_r"),TEXT("hand_r"),TEXT("thigh_l"),
  TEXT("calf_l"),TEXT("foot_l"),TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r")};
 bool bOK=!HasAnyErrors();
 for(const TCHAR* Bone:Bones)
  bOK=TestTrue(FString::Printf(TEXT("Preserved bone: %s"),Bone),Ref.FindBoneIndex(FName(Bone))!=INDEX_NONE)&&bOK;
 const FName Names[]={FName(TEXT("MF_PlayerUpperBody")),FName(TEXT("MF_PlayerCore")),
  FName(TEXT("MF_PlayerLegs")),FName(TEXT("MF_PlayerConditioning"))};
 for(FName Name:Names){
  const UMorphTarget* Morph=Mesh->FindMorphTarget(Name);
  if(!TestNotNull(FString::Printf(TEXT("Imported morph: %s"),*Name.ToString()),Morph)){bOK=false;continue;}
  const auto& Models=Morph->GetMorphLODModels();
  if(!TestTrue(TEXT("Morph has LOD0 vertices"),Models.Num()>0&&Models[0].Vertices.Num()>0)){bOK=false;continue;}
  bool bFinite=true,bNonzero=false;
  for(const FMorphTargetDelta& Delta:Models[0].Vertices){
   const float Length=Delta.PositionDelta.Size();
   bFinite=bFinite&&FMath::IsFinite(Length);
   bNonzero=bNonzero||(FMath::IsFinite(Length)&&Length>KINDA_SMALL_NUMBER);
  }
  bOK=TestTrue(FString::Printf(TEXT("Finite nonzero position deformation: %s"),*Name.ToString()),bFinite&&bNonzero)&&bOK;
 }
 if(!bOK)return false;
 // Transient unregistered component: no live pawn, content writes or render claim.
 USkeletalMeshComponent* Body=NewObject<USkeletalMeshComponent>(GetTransientPackage());
 if(!TestNotNull(TEXT("Transient skeletal test component"),Body))return false;
 Body->SetSkeletalMesh(Mesh,true);
 const float Weights[]={0.15f,0.40f,0.65f,0.90f};
 for(int32 I=0;I<UE_ARRAY_COUNT(Names);++I)Body->SetMorphTarget(Names[I],Weights[I]);
 for(int32 I=0;I<UE_ARRAY_COUNT(Names);++I)
  bOK=TestTrue(FString::Printf(TEXT("Independent component weight: %s"),*Names[I].ToString()),
   FMath::IsNearlyEqual(Body->GetMorphTarget(Names[I]),Weights[I]))&&bOK;
 Body->ClearMorphTargets();
 for(FName Name:Names)
  bOK=TestTrue(TEXT("Morph clears independently of asset"),FMath::IsNearlyZero(Body->GetMorphTarget(Name)))&&bOK;
 Body->SetSkeletalMesh(nullptr,true);
 if(bOK)AddInfo(TEXT("MOONFALL_CUSTOM_PLAYER_IMPORTED_ASSET_VERIFIED"));
 return bOK;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomPlayerImportedLocomotionTest,
 "Moonfall.Character.CustomPlayerImportedLocomotion",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FMoonfallCustomPlayerImportedLocomotionTest::RunTest(const FString& Parameters)
{
 if(!FParse::Param(FCommandLine::Get(),TEXT("MoonfallRequireCustomPlayerLocomotion"))){
  AddInfo(TEXT("Optional locomotion asset gate not requested."));
  return true;
 }
 USkeletalMesh* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/SK_MF_CustomPlayerPhysiquePilot.SK_MF_CustomPlayerPhysiquePilot"));
 if(!TestNotNull(TEXT("Pilot body"),Mesh)||!TestNotNull(TEXT("Pilot skeleton"),Mesh->GetSkeleton()))return false;
 const TCHAR* Labels[]={TEXT("Idle"),TEXT("Walk"),TEXT("Run"),TEXT("Fall"),TEXT("Swim")};
 const float Durations[]={2.f,1.f,0.75f,1.f,1.25f};
 UAnimSequence* Sequences[UE_ARRAY_COUNT(Labels)]={};
 bool bOK=true;
 for(int32 I=0;I<UE_ARRAY_COUNT(Labels);++I){
  const FString Name=FString::Printf(TEXT("AN_MF_CustomPlayer_%s"),Labels[I]);
  const FString Path=FString::Printf(TEXT("/Game/MoonfallProduction/CustomPlayerPilot/Locomotion/%s.%s"),*Name,*Name);
  Sequences[I]=LoadObject<UAnimSequence>(nullptr,*Path);
  if(!TestNotNull(Name,Sequences[I])){bOK=false;continue;}
  bOK=TestTrue(Name+TEXT(" skeleton"),Sequences[I]->GetSkeleton()==Mesh->GetSkeleton())&&bOK;
  const float Length=Sequences[I]->GetPlayLength();
  bOK=TestTrue(Name+TEXT(" duration"),FMath::IsFinite(Length)&&FMath::Abs(Length-Durations[I])<=1.f/24.f)&&bOK;
 }
 if(!bOK)return false;
 UBlendSpace1D* Blend=LoadObject<UBlendSpace1D>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/Locomotion/BS_MF_CustomPlayer_Ground.BS_MF_CustomPlayer_Ground"));
 if(!TestNotNull(TEXT("Pilot ground BlendSpace"),Blend))return false;
 bOK=TestTrue(TEXT("BlendSpace skeleton"),Blend->GetSkeleton()==Mesh->GetSkeleton())&&bOK;
 const auto& Axis=Blend->GetBlendParameter(0);
 bOK=TestTrue(TEXT("Blend axis spans zero to two"),Axis.Min==0.f&&Axis.Max==2.f)&&bOK;
 const auto& Samples=Blend->GetBlendSamples();
 bOK=TestEqual(TEXT("Three ground samples"),Samples.Num(),3)&&bOK;
 for(int32 I=0;I<3;++I){
  int32 Matches=0;
  for(const auto& Sample:Samples)
   if(Sample.Animation==Sequences[I]&&Sample.SampleValue.Equals(FVector(I,0,0),KINDA_SMALL_NUMBER))++Matches;
  bOK=TestEqual(FString::Printf(TEXT("Exact sample: %s"),Labels[I]),Matches,1)&&bOK;
 }
 if(!bOK)return false;
 // Verify actual runtime weights, not merely the existence of samples.
 // Traverse in both directions with a warm triangulation cache, and compare
 // against an independent cold lookup. Map weights by animation, not sample order.
 for(int32 Direction=0;Direction<2;++Direction){
  int32 WarmIndex=INDEX_NONE;
  for(int32 Step=0;Step<=40;++Step){
   const float Input=(Direction==0?Step:40-Step)/20.f;
   const float Expected[]={FMath::Max(0.f,1.f-Input),
     1.f-FMath::Abs(Input-1.f),FMath::Max(0.f,Input-1.f)};
   for(int32 Pass=0;Pass<2;++Pass){
    TArray<FBlendSampleData> Weighted;
    int32 ColdIndex=INDEX_NONE;
    int32& CachedIndex=Pass==0?WarmIndex:ColdIndex;
    const bool bFound=Blend->GetSamplesFromBlendInput(FVector(Input,0,0),Weighted,CachedIndex,true);
    bool bWeightsOK=bFound&&!Weighted.IsEmpty();
    float Actual[3]={};
    bool Seen[3]={};
    for(const FBlendSampleData& Sample:Weighted){
     if(!Samples.IsValidIndex(Sample.SampleDataIndex)||!FMath::IsFinite(Sample.TotalWeight)
         ||Sample.TotalWeight<0.f||Sample.TotalWeight>1.001f){bWeightsOK=false;continue;}
     int32 Match=INDEX_NONE;
     for(int32 K=0;K<3;++K)
      if(Samples[Sample.SampleDataIndex].Animation==Sequences[K]){Match=K;break;}
     if(Match==INDEX_NONE||Seen[Match]){bWeightsOK=false;continue;}
     Seen[Match]=true;
     Actual[Match]=Sample.TotalWeight;
    }
    for(int32 K=0;K<3;++K)
     bWeightsOK=FMath::IsNearlyEqual(Actual[K],Expected[K],0.005f)&&bWeightsOK;
    bWeightsOK=FMath::IsNearlyEqual(Actual[0]+Actual[1]+Actual[2],1.f,0.005f)&&bWeightsOK;
    bOK=TestTrue(FString::Printf(TEXT("Runtime blend weights at %.2f direction %d cache %d"),Input,Direction,Pass),
      bWeightsOK)&&bOK;
   }
  }
 }
 if(bOK&&!HasAnyErrors())AddInfo(TEXT("MOONFALL_CUSTOM_PLAYER_IMPORTED_LOCOMOTION_VERIFIED"));
 return bOK&&!HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCustomPlayerPilotConfigurationTest,
 "Moonfall.Character.CustomPlayerPilotConfiguration",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FMoonfallCustomPlayerPilotConfigurationTest::RunTest(const FString& Parameters)
{
 if(!FParse::Param(FCommandLine::Get(),TEXT("MoonfallRequireCustomPlayerPilot")))return true;
 UClass* PawnClass=LoadClass<AMoonfallCustomPlayerPawn>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/BP_MF_CustomPlayerPilot.BP_MF_CustomPlayerPilot_C"));
 UClass* ModeClass=LoadClass<AMoonfallUnrealGameMode>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/BP_MF_CustomPlayerPilotMode.BP_MF_CustomPlayerPilotMode_C"));
 if(!TestNotNull(TEXT("Saved pilot pawn class"),PawnClass)
     ||!TestNotNull(TEXT("Saved pilot GameMode class"),ModeClass))return false;
 const auto* Pawn=Cast<AMoonfallCustomPlayerPawn>(PawnClass->GetDefaultObject());
 const auto* Mode=Cast<AMoonfallUnrealGameMode>(ModeClass->GetDefaultObject());
 if(!TestNotNull(TEXT("Pilot pawn defaults"),Pawn)||!TestNotNull(TEXT("Pilot mode defaults"),Mode))return false;
 USkeletalMesh* Body=LoadObject<USkeletalMesh>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/SK_MF_CustomPlayerPhysiquePilot.SK_MF_CustomPlayerPhysiquePilot"));
 UBlendSpace1D* Ground=LoadObject<UBlendSpace1D>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/Locomotion/BS_MF_CustomPlayer_Ground.BS_MF_CustomPlayer_Ground"));
 UAnimSequence* Fall=LoadObject<UAnimSequence>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/Locomotion/AN_MF_CustomPlayer_Fall.AN_MF_CustomPlayer_Fall"));
 UAnimSequence* Swim=LoadObject<UAnimSequence>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/Locomotion/AN_MF_CustomPlayer_Swim.AN_MF_CustomPlayer_Swim"));
 if(!TestNotNull(TEXT("Saved body"),Body)||!TestNotNull(TEXT("Saved ground"),Ground)
     ||!TestNotNull(TEXT("Saved fall"),Fall)||!TestNotNull(TEXT("Saved swim"),Swim))return false;
 bool bOK=true;
 bOK=TestTrue(TEXT("Exact configured pilot assets"),Pawn->ConfiguredCustomBody.Get()==Body
   &&Pawn->ConfiguredPilotGroundBlendSpace.Get()==Ground&&Pawn->ConfiguredPilotFall.Get()==Fall
   &&Pawn->ConfiguredPilotSwim.Get()==Swim)&&bOK;
 bOK=TestTrue(TEXT("Explicit startup enabled"),Pawn->bAutoStartPilotLocomotion)&&bOK;
 bOK=TestTrue(TEXT("Explicit pilot visual alignment enabled"),Pawn->bAlignPilotBodyToCapsule)&&bOK;
 bOK=TestTrue(TEXT("Pilot world saves isolated"),Pawn->UsesCustomPlayerSaveSlot()&&Pawn->UsesCustomPlayerPilotSaveSlot()
   &&(Pawn->MoonfallWorldSlot()==TEXT("MoonfallCustomPlayerPilotWorldV1")
      ||Pawn->MoonfallWorldSlot()==TEXT("MoonfallCustomPlayerPilotMasteryPreviewWorldV1")))&&bOK;
 bOK=TestTrue(TEXT("Mode selects exact pilot pawn"),Mode->DefaultPawnClass.Get()==PawnClass)&&bOK;
 bOK=TestTrue(TEXT("Heavy world systems disabled"),!Mode->bSpawnLegacyArena
   &&!Mode->bGenerateDungeonWorld&&!Mode->bEnableLivingWorldPulse)&&bOK;
 const auto* Stock=GetDefault<AMoonfallUnrealGameMode>();
 bOK=TestTrue(TEXT("Campaign default remains stock"),Stock->DefaultPawnClass.Get()==AMoonfallHeroPawn::StaticClass())&&bOK;
 const auto* Mesh=Pawn->GetMesh();
 bOK=TestTrue(TEXT("Pilot does not override an authored body or graph"),IsValid(Mesh)
   &&(!Mesh->GetSkeletalMeshAsset()||Mesh->GetSkeletalMeshAsset()==Body)
   &&!Mesh->GetAnimClass()&&!Mesh->GetAnimInstance())&&bOK;
 // Load the saved map as an asset only: do not start PIE, spawn pawns or write saves.
 UWorld* PilotWorld=LoadObject<UWorld>(nullptr,TEXT(
  "/Game/MoonfallProduction/CustomPlayerPilot/L_MF_CustomPlayerPilot.L_MF_CustomPlayerPilot"));
 if(!TestNotNull(TEXT("Saved pilot test map"),PilotWorld)
     ||!TestNotNull(TEXT("Pilot persistent level"),PilotWorld->PersistentLevel))return false;
 const AWorldSettings* Settings=PilotWorld->GetWorldSettings();
 bOK=TestTrue(TEXT("Map-local mode is the exact pilot mode"),IsValid(Settings)
   &&Settings->DefaultGameMode.Get()==ModeClass)&&bOK;
 int32 Starts=0,SafeFloors=0;
 for(const AActor* Actor:PilotWorld->PersistentLevel->Actors){
  if(!IsValid(Actor))continue;
  if(const APlayerStart* Start=Cast<APlayerStart>(Actor)){
   ++Starts;
   const FVector P=Start->GetActorLocation();
   bOK=TestTrue(TEXT("Pilot PlayerStart above the test floor"),
    !P.ContainsNaN()&&FMath::Abs(P.X+2500.0)<1.0&&FMath::Abs(P.Y)<1.0&&FMath::Abs(P.Z-120.0)<1.0)&&bOK;
  }
  if(const AStaticMeshActor* Block=Cast<AStaticMeshActor>(Actor)){
   const auto* Component=Block->GetStaticMeshComponent();
   const FVector P=Block->GetActorLocation(),S=Block->GetActorScale3D();
   if(IsValid(Component)&&IsValid(Component->GetStaticMesh())
       &&Component->GetStaticMesh()->GetPathName()==TEXT("/Engine/BasicShapes/Cube.Cube")
       &&P.Equals(FVector(0,0,-25),1.0)&&S.Equals(FVector(80,40,0.5),0.01)
       &&Block->GetActorRotation().Equals(FRotator::ZeroRotator,0.01)
       &&Block->GetActorEnableCollision()
       &&Component->GetCollisionProfileName()==FName(TEXT("BlockAll"))
       &&Component->IsQueryCollisionEnabled()
       &&Component->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block)++SafeFloors;
  }
  bOK=TestFalse(TEXT("No preplaced hero in pilot level"),Actor->IsA(AMoonfallHeroPawn::StaticClass()))&&bOK;
 }
 bOK=TestEqual(TEXT("Exactly one pilot PlayerStart"),Starts,1)&&bOK;
 bOK=TestEqual(TEXT("Exactly one expected collision floor"),SafeFloors,1)&&bOK;
 if(bOK&&!HasAnyErrors())AddInfo(TEXT("MOONFALL_CUSTOM_PLAYER_PILOT_CONFIGURATION_VERIFIED"));
 return bOK&&!HasAnyErrors();
}
#endif
