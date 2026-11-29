// Native opt-in asset test; never creates or overwrites asset packages.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "MoonfallHeroPawn.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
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
#endif
