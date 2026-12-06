#include "Sound/SoundBase.h"
#include "MoonfallSfxSubsystem.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallInnPolicy.h"
#include "Misc/GuardValue.h"
#include "MoonfallAIWaterSource.h"
#include "MoonfallAIFoodSource.h"
#include "MoonfallDragonLairDesign.h"
#include "MoonfallActorRigComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "MoonfallRaceCatalog.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallNpcDecisionPolicy.h"
#include "MoonfallLivingWorldSubsystem.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallQuestJournal.h"
#include "MoonfallChronicle.h"
#include "MoonfallInnkeeperPolicy.h"
#include "MoonfallResidentDialogue.h"
#include "MoonfallInnPersonalDialogue.h"

AMoonfallWorldNPC::AMoonfallWorldNPC() {
 PrimaryActorTick.bCanEverTick = false;
 Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
 SetRootComponent(Body);
 CharacterRig = CreateDefaultSubobject<UMoonfallActorRigComponent>(TEXT("CharacterPresentationRig"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 if (Mesh.Succeeded()){Body->SetStaticMesh(Mesh.Object);KitchenCylinderMesh=Mesh.Object;}
 static ConstructorHelpers::FObjectFinder<UStaticMesh> KitchenSphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 if(KitchenSphere.Succeeded())KitchenSphereMesh=KitchenSphere.Object;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> ForgeCube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(ForgeCube.Succeeded())ForgeCubeMesh=ForgeCube.Object;
 Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Body->SetCollisionResponseToAllChannels(ECR_Ignore);
 Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
 DisplayName = FText::FromString(TEXT("Wayfarer"));
 Greeting = FText::FromString(TEXT("The road stretches on. Need directions?"));
}
namespace {
 FString InnActivity(float Now,bool bDanger,bool bStorm,int32 RegionalDanger) {
  using namespace MoonfallInnkeeper;
  const auto Duty=ResolveDuty(FMath::Fmod(FMath::Max(Now,0.f)/30.f+6.f,24.f),bDanger,bStorm,RegionalDanger);
  switch(Duty){
   case DutyState::Emergency:return TEXT("Sheltering Guests");
   case DutyState::Storm:return TEXT("Checking Doors");
   case DutyState::Caution:return TEXT("Watching the Common Room");
   case DutyState::Breakfast:return TEXT("Preparing Breakfast");
   case DutyState::Cleaning:return TEXT("Cleaning Rooms");
   case DutyState::Supplies:return TEXT("Checking Supplies");
   case DutyState::Supper:return TEXT("Serving Supper");
   case DutyState::Evening:return TEXT("Welcoming Travelers");
   default:return TEXT("Resting at the Inn");
  }
 }
 FString CookActivity(float Now,bool bDanger,bool bStorm,int32 RegionalDanger) {
  using namespace MoonfallInnkeeper;
  const auto Duty=ResolveDuty(FMath::Fmod(FMath::Max(Now,0.f)/30.f+6.f,24.f),bDanger,bStorm,RegionalDanger);
  switch(Duty){
   case DutyState::Emergency:return TEXT("Securing the Kitchen");
   case DutyState::Storm:return TEXT("Tending the Hearth");
   case DutyState::Caution:return TEXT("Preparing Emergency Meals");
   case DutyState::Breakfast:return TEXT("Cooking Breakfast");
   case DutyState::Cleaning:return TEXT("Cleaning Kitchen and Preparing Lunch");
   case DutyState::Supplies:return TEXT("Preparing Ingredients and Stock");
   case DutyState::Supper:return TEXT("Cooking Supper");
   case DutyState::Evening:return TEXT("Preparing Late Meals");
   default:return TEXT("Resting after Kitchen Shift");
  }
 }
 FString MaidActivity(float Now,unsigned Seed,bool bDanger,bool bStorm,int32 RegionalDanger) {
  using namespace MoonfallInnkeeper;
  const auto Duty=ResolveDuty(FMath::Fmod(FMath::Max(Now,0.f)/30.f+6.f,24.f),bDanger,bStorm,RegionalDanger);
  switch(Duty){
   case DutyState::Emergency:return TEXT("Helping Guests Find Shelter");
   case DutyState::Storm:return TEXT("Drying Floors and Linens");
   case DutyState::Caution:return TEXT("Preparing Safe Guest Rooms");
   case DutyState::Breakfast:return Seed%2u?TEXT("Serving Breakfast"):TEXT("Making Beds");
   case DutyState::Cleaning:return Seed%2u?TEXT("Cleaning Guest Rooms"):TEXT("Washing Linens");
   case DutyState::Supplies:return Seed%2u?TEXT("Restocking Guest Supplies"):TEXT("Setting Tables");
   case DutyState::Supper:return Seed%2u?TEXT("Serving Supper"):TEXT("Clearing Tables");
   case DutyState::Evening:return Seed%2u?TEXT("Preparing Guest Rooms"):TEXT("Serving Drinks");
   default:return TEXT("Resting after Housekeeping Shift");
  }
 }
 // Explicit allowlist mirrors existing AI intents; no invented activities.
 FName ResidentRoutineCue(FName Role,const FString& Intent,bool bAtHome){
  if(Intent==TEXT("Investigating Crime"))return FName(TEXT("Guard.Inspect"));
  if(Intent==TEXT("Reviewing Reports"))return FName(TEXT("Guard.ReadReport"));
  if(Intent==TEXT("Regional Watch")||Intent==TEXT("Overseer Watch")||Intent==TEXT("On Duty"))
   return FName(TEXT("Guard.Watch"));
  if(Intent==TEXT("Meal Break"))return bAtHome?FName(TEXT("Resident.Eat")):NAME_None;
  if(Intent==TEXT("Resting")||Intent==TEXT("Taking a Quiet Break"))
   return bAtHome?FName(TEXT("Resident.Rest")):NAME_None;
  if(Intent==TEXT("Working")||Intent==TEXT("Cautious Work")){
   if(Role==FName(TEXT("Blacksmith")))return NAME_None; // Existing forge owns this.
   if(Role==FName(TEXT("Merchant")))return FName(TEXT("Resident.Trade"));
   if(Role==FName(TEXT("Scout")))return FName(TEXT("Resident.Survey"));
   if(Role==FName(TEXT("Scholar")))return FName(TEXT("Resident.Read"));
   if(Role==FName(TEXT("Tinker")))return FName(TEXT("Resident.Handcraft"));
   if(Role==FName(TEXT("Innkeeper"))||Role==FName(TEXT("Cook"))||Role==FName(TEXT("Maid")))return NAME_None;
   return FName(TEXT("Resident.Work"));
  }
  if(Intent==TEXT("Reading for Pleasure"))return FName(TEXT("Resident.Read"));
  if(Intent==TEXT("Practicing Music"))return FName(TEXT("Resident.Music"));
  if(Intent==TEXT("Tending Plants"))return FName(TEXT("Resident.Garden"));
  if(Intent==TEXT("Practicing Handcraft"))return FName(TEXT("Resident.Handcraft"));
  if(Intent==TEXT("Sharing Stories"))return FName(TEXT("Resident.Story"));
  if(Intent==TEXT("Watching the Sky"))return FName(TEXT("Resident.Stargaze"));
  if(Intent==TEXT("Sketching"))return FName(TEXT("Resident.Sketch"));
  return NAME_None;
 }
 bool IsMerchantServiceRole(FName Role) {
  return Role==FName(TEXT("Merchant"))||Role==FName(TEXT("Blacksmith"))
      ||Role==FName(TEXT("Innkeeper"));
 }
}
bool AMoonfallWorldNPC::IsProtectedResident() const {
 bool bQuestContract=false;
 if(!ResidentId.IsNone()){
  for(const auto& Entry:MoonfallQuestJournal::Residents){
   if(ResidentId==FName(UTF8_TO_TCHAR(Entry.Id))){bQuestContract=true;break;}
  }
 }
 if(SocialRole==FName(TEXT("Cook")))return true; // Keep essential food service staffed.
 if(SocialRole==FName(TEXT("Maid")))return true; // Preserve inn housekeeping services.
 return MoonfallWorldPolicy::ProtectedResident(SocialRole==FName(TEXT("Merchant")),
     bQuestContract,bEssentialQuestGiver||SocialRole==FName(TEXT("QuestGiver")),
     SocialRole==FName(TEXT("Blacksmith")),SocialRole==FName(TEXT("Innkeeper")));
}
float AMoonfallWorldNPC::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
                                  AController* EventInstigator, AActor* DamageCauser) {
 // Check the current role before dispatching engine damage events.
 // This also covers runtime role changes and point/radial damage through AActor.
 if(IsProtectedResident())return 0.f;
 if(bResidentDefeated)return 0.f;
 return Super::TakeDamage(DamageAmount,DamageEvent,EventInstigator,DamageCauser);
}
void AMoonfallWorldNPC::RestoreRecordedResidentDeath(const AMoonfallHeroPawn* Hero) {
 if(!HasAuthority()||IsActorBeingDestroyed()||bResidentDefeated
    ||!IsValid(Hero)||!Hero->IsResidentDeathRecorded(this))return;
 bResidentDefeated=true;
 ResidentCombatHealth=0.f;
 SetActorEnableCollision(false);
 SetActorHiddenInGame(true);
 Destroy();
}
void AMoonfallWorldNPC::BeginPlay() {
 Super::BeginPlay();
 AuthoredHomeLocation = GetActorLocation();
 if (!bAmbientVisitor) {
  if (UWorld* World=GetWorld())
   if (AMoonfallUnrealGameMode* Mode=World->GetAuthGameMode<AMoonfallUnrealGameMode>())
    Mode->RegisterLivingResident(this);
 }
}
void AMoonfallWorldNPC::EndPlay(const EEndPlayReason::Type EndPlayReason) {
 if(HasAuthority()&&EndPlayReason==EEndPlayReason::Destroyed)MoonfallAIFoodSource::Release(this,FoodPortion,bFoodGenerated);
 ClearKitchenFamiliar();
 ClearForgeVisual();
 if (UWorld* World=GetWorld())
  if (AMoonfallUnrealGameMode* Mode=World->GetAuthGameMode<AMoonfallUnrealGameMode>())
   Mode->UnregisterLivingResident(this);
 Super::EndPlay(EndPlayReason);
}
namespace {
constexpr int32 ForgePartCount=7;
constexpr double ForgeRangeSquared=900.0*900.0;
constexpr float ForgeAnimationInterval=1.f/24.f;
}
void AMoonfallWorldNPC::ClearForgeVisual(){
 if(GetWorld())GetWorld()->GetTimerManager().ClearTimer(ForgeAnimationTimer);
 for(auto& Part:ForgeVisualParts)if(IsValid(Part.Get()))Part->DestroyComponent();
 ForgeVisualParts.Reset();
}
void AMoonfallWorldNPC::RefreshForgeVisual(bool bWorking,const FVector& Observer){
 const auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!GetWorld()||IsActorBeingDestroyed()||bResidentDefeated||bAmbientVisitor||!bWorking
    ||GetNetMode()==NM_DedicatedServer||!IsValid(Hero)||Hero->bReduceMotion
    ||Observer.ContainsNaN()||GetActorLocation().ContainsNaN()
    ||FVector::DistSquared(Observer,GetActorLocation())>ForgeRangeSquared){
  if(!ForgeVisualParts.IsEmpty())ClearForgeVisual();return;
 }
 for(const auto& Part:ForgeVisualParts)if(!IsValid(Part.Get())){ClearForgeVisual();break;}
 if(ForgeVisualParts.Num()!=ForgePartCount){
  ClearForgeVisual();
  if(!IsValid(ForgeCubeMesh.Get())||!IsValid(KitchenSphereMesh.Get())||!GetRootComponent())return;
  const auto Add=[this](UStaticMesh* Mesh,const FVector& Scale,const FLinearColor& Tint){
   if(ForgeVisualParts.Num()>=ForgePartCount)return;
   auto* Part=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
   if(!IsValid(Part))return;
   Part->SetupAttachment(GetRootComponent());
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetAbsolute(false,false,true);
   Part->SetStaticMesh(Mesh);Part->SetWorldScale3D(Scale);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetGenerateOverlapEvents(false);
   Part->SetCanEverAffectNavigation(false);
   Part->SetCastShadow(false);Part->SetCullDistance(1000.f);
   if(auto* Mat=Part->CreateDynamicMaterialInstance(0))Mat->SetVectorParameterValue(TEXT("Color"),Tint);
   Part->RegisterComponent();ForgeVisualParts.Add(Part);
  };
  const FLinearColor Iron(.15,.17,.20),Stone(.25,.22,.19),Hot(1,.30,.04),Wood(.32,.15,.07);
  Add(ForgeCubeMesh.Get(),FVector(.42,.32,.15),Stone); // pedestal
  Add(ForgeCubeMesh.Get(),FVector(.56,.27,.12),Iron); // anvil
  Add(ForgeCubeMesh.Get(),FVector(.32,.07,.045),Hot); // heated workpiece
  Add(ForgeCubeMesh.Get(),FVector(.045,.045,.28),Wood); // hammer handle
  Add(ForgeCubeMesh.Get(),FVector(.19,.12,.10),Iron); // hammer head
  Add(KitchenSphereMesh.Get(),FVector(.055),Hot); // two small sparks
  Add(KitchenSphereMesh.Get(),FVector(.04),Hot);
  if(ForgeVisualParts.Num()!=ForgePartCount){ClearForgeVisual();return;}
 }
 if(!GetWorldTimerManager().IsTimerActive(ForgeAnimationTimer))
  GetWorldTimerManager().SetTimer(ForgeAnimationTimer,this,&AMoonfallWorldNPC::AnimateForgeVisual,ForgeAnimationInterval,true);
 AnimateForgeVisual();
}
void AMoonfallWorldNPC::AnimateForgeVisual(){
 const auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!GetWorld()||IsActorBeingDestroyed()||bResidentDefeated||bAmbientVisitor
    ||SocialRole!=FName(TEXT("Blacksmith"))||!IsValid(Hero)||Hero->bReduceMotion
    ||Hero->GetActorLocation().ContainsNaN()||GetActorLocation().ContainsNaN()
    ||FVector::DistSquared(Hero->GetActorLocation(),GetActorLocation())>ForgeRangeSquared
    ||ForgeVisualParts.Num()!=ForgePartCount){ClearForgeVisual();return;}
 for(const auto& Part:ForgeVisualParts)if(!IsValid(Part.Get())){ClearForgeVisual();return;}
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)){ClearForgeVisual();return;}
 const double Phase=FMath::Fmod(FMath::Max(Now,0.0),1.6)/1.6;
 // Slow lift and quick strike; sparks disperse briefly after contact.
 const double Lift=Phase<.7?FMath::Sin(PI*.5*Phase/.7):FMath::Max(0.0,1.0-(Phase-.7)/.15);
 const double Spark=FMath::Clamp((Phase-.85)/.15,0.0,1.0);
 const FRotator Facing(0,GetActorRotation().Yaw,0);
 const auto Pose=[this,&Facing](int32 I,const FVector& Offset,const FRotator& Rotation=FRotator::ZeroRotator){
  ForgeVisualParts[I]->SetWorldLocationAndRotation(GetActorLocation()+Facing.RotateVector(Offset),Facing.Quaternion()*Rotation.Quaternion());
 };
 Pose(0,FVector(85,0,-35));Pose(1,FVector(85,0,-22));Pose(2,FVector(85,0,-13));
 Pose(3,FVector(85-9*Lift,0,4+28*Lift),FRotator(-35*Lift,0,0));
 Pose(4,FVector(85,0,-4+42*Lift),FRotator(-35*Lift,0,0));
 const bool bSpark=Phase>=.85;
 for(int32 I=5;I<7;++I){
  ForgeVisualParts[I]->SetVisibility(bSpark);
  const double Side=I==5?-1.0:1.0;
  Pose(I,FVector(85+12*Spark,Side*(5+24*Spark),-8+20*Spark));
 }
}
void AMoonfallWorldNPC::ClearKitchenFamiliar(){
 if(GetWorld())GetWorld()->GetTimerManager().ClearTimer(KitchenAnimationTimer);
 for(auto& Part:KitchenFamiliarParts)if(IsValid(Part.Get()))Part->DestroyComponent();
 KitchenFamiliarParts.Reset();
}
void AMoonfallWorldNPC::RefreshKitchenFamiliar(bool bCooking,const FVector& Observer,float Now){
 using namespace MoonfallInnkeeper;
 const bool bShow=GetWorld()&&!IsActorBeingDestroyed()&&!Observer.ContainsNaN()&&!GetActorLocation().ContainsNaN()
     &&FMath::IsFinite(Now)&&ShowKitchenFamiliar(bCooking,GetNetMode()!=NM_DedicatedServer,FVector::DistSquared(Observer,GetActorLocation()));
 if(!bShow){if(KitchenFamiliarParts.Num())ClearKitchenFamiliar();return;}
 // Recover safely if an externally removed visual component leaves a partial team.
 for(const auto& Part:KitchenFamiliarParts)if(!IsValid(Part.Get())){ClearKitchenFamiliar();break;}
 const int32 DesiredChefs=KitchenChefCount(bCooking,true,FVector::DistSquared(Observer,GetActorLocation()),KitchenFamiliarParts.Num()/KitchenFamiliarPartsPerChef);
 const int32 DesiredParts=DesiredChefs*KitchenFamiliarPartsPerChef;
 // Remove only the distant-tier second familiar; keep the first intact.
 while(KitchenFamiliarParts.Num()>DesiredParts){if(IsValid(KitchenFamiliarParts.Last().Get()))KitchenFamiliarParts.Last()->DestroyComponent();KitchenFamiliarParts.Pop();}
 // Twenty non-colliding pieces per articulated chef and its cooking station.
 // Use cooked engine primitives; no synchronous asset load, spawned NPC or Tick.
 if(KitchenFamiliarParts.Num()<DesiredParts){
  if(!IsValid(KitchenSphereMesh.Get())||!IsValid(KitchenCylinderMesh.Get())||!GetRootComponent())return;
  const FLinearColor Wool(.85f,.91f,1.f),Face(.23f,.20f,.32f),Gold(.92f,.63f,.22f),Magic(.35f,.78f,1.f);
  const FLinearColor Iron(.16f,.19f,.23f),Wood(.38f,.20f,.10f),Herb(.30f,.73f,.32f);
  const auto Add=[this](UStaticMesh* Mesh,const FVector& Position,const FVector& Scale,const FLinearColor& Tint,const FRotator& Rotation=FRotator::ZeroRotator){
   if(KitchenFamiliarParts.Num()>=MoonfallInnkeeper::KitchenFamiliarPartCap)return;
   auto* Part=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
   if(!IsValid(Part))return;
   Part->SetupAttachment(GetRootComponent());
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetStaticMesh(Mesh);
   Part->SetRelativeTransform(FTransform(Rotation,Position,Scale));
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetGenerateOverlapEvents(false);
   Part->SetCanEverAffectNavigation(false);
   Part->SetCastShadow(false);
   Part->SetCullDistance(1200.f);
   if(auto* Material=Part->CreateDynamicMaterialInstance(0))Material->SetVectorParameterValue(TEXT("Color"),Tint);
   Part->RegisterComponent();
   KitchenFamiliarParts.Add(Part);
  };
  UStaticMesh* Sphere=KitchenSphereMesh.Get();
  UStaticMesh* Cylinder=KitchenCylinderMesh.Get();
  for(int32 Chef=KitchenFamiliarParts.Num()/KitchenFamiliarPartsPerChef;Chef<DesiredChefs;++Chef){
   const FVector Offset(0,Chef==0?-40.f:40.f,0);
   const FLinearColor Hat=Chef==0?Wool:Magic;
   // Upright woolly chef: torso, head, ears, feet, arms and hat.
   Add(Sphere,Offset+FVector(68,0,0),FVector(.30,.29,.38),Wool);
   Add(Sphere,Offset+FVector(72,0,29),FVector(.23,.22,.23),Face);
   Add(Sphere,Offset+FVector(72,-15,33),FVector(.10,.13,.07),Face);
   Add(Sphere,Offset+FVector(72,15,33),FVector(.10,.13,.07),Face);
   Add(Cylinder,Offset+FVector(66,-9,-24),FVector(.075,.075,.12),Face);
   Add(Cylinder,Offset+FVector(66,9,-24),FVector(.075,.075,.12),Face);
   Add(Sphere,Offset+FVector(76,-17,9),FVector(.085,.085,.19),Wool,FRotator(35,0,0));
   Add(Sphere,Offset+FVector(76,17,9),FVector(.085,.085,.19),Wool,FRotator(35,0,0));
   Add(Cylinder,Offset+FVector(72,0,43),FVector(.22,.22,.045),Hat);
   Add(Cylinder,Offset+FVector(100,0,18),FVector(.025,.025,.25),Gold,FRotator(45,0,0));
   Add(Sphere,Offset+FVector(108,0,12),Chef==0?FVector(.09,.07,.04):FVector(.14,.025,.05),Magic);
   // A broth pot or chopping board and two magical ingredients.
   Add(Cylinder,Offset+FVector(108,0,-4),Chef==0?FVector(.24,.24,.16):FVector(.27,.18,.035),Chef==0?Iron:Wood);
   Add(Cylinder,Offset+FVector(108,0,4),Chef==0?FVector(.21,.21,.025):FVector(.18,.12,.02),Chef==0?Gold:Herb);
   Add(Sphere,Offset+FVector(104,-5,8),FVector(.055,.055,.055),Herb);
   Add(Sphere,Offset+FVector(113,5,8),FVector(.05,.05,.05),Magic);
   // Face and chef clothing are separate articulated pieces.
   Add(Sphere,Offset+FVector(89,-7,33),FVector(.04,.04,.045),Gold);
   Add(Sphere,Offset+FVector(89,7,33),FVector(.04,.04,.045),Gold);
   Add(Sphere,Offset+FVector(80,0,-2),FVector(.075,.21,.25),Hat);
   Add(Sphere,Offset+FVector(72,0,52),FVector(.21,.21,.15),Hat);
   Add(Sphere,Offset+FVector(91,0,24),FVector(.06,.09,.05),Face);
  }
  if(KitchenFamiliarParts.Num()!=DesiredParts){ClearKitchenFamiliar();return;}
 }
 // Start one local cosmetic timer only while this cook has visible helpers.
 if(!GetWorld()->GetTimerManager().IsTimerActive(KitchenAnimationTimer))
  GetWorld()->GetTimerManager().SetTimer(KitchenAnimationTimer,this,&AMoonfallWorldNPC::AnimateKitchenFamiliar,KitchenAnimationInterval,true);
 AnimateKitchenFamiliar();
}
void AMoonfallWorldNPC::AnimateKitchenFamiliar(){
 using namespace MoonfallInnkeeper;
 if(!GetWorld()||IsActorBeingDestroyed()||bResidentDefeated||bAmbientVisitor||GetNetMode()==NM_DedicatedServer||KitchenFamiliarParts.IsEmpty()
    ||KitchenFamiliarParts.Num()>KitchenFamiliarPartCap||KitchenFamiliarParts.Num()%KitchenFamiliarPartsPerChef!=0){
  ClearKitchenFamiliar();return;
 }
 // The world pulse can stop visiting distant cooks. Independently stop
 // their cosmetic timers if the local player has left the presentation radius.
 const auto* Observer=UGameplayStatics::GetPlayerPawn(this,0);
 if(!IsValid(Observer)||!ShowKitchenFamiliar(true,true,FVector::DistSquared(Observer->GetActorLocation(),GetActorLocation()))){
  ClearKitchenFamiliar();return;
 }
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)){ClearKitchenFamiliar();return;}
 const int32 DesiredChefs=KitchenFamiliarParts.Num()/KitchenFamiliarPartsPerChef;
 // Shared recipe stages are cosmetic; pose sampling is independent of AI.
 const float Cycle=FMath::Fmod(FMath::Max(Now,0.f),18.f);
 const auto Stage=KitchenStageAt(FMath::FloorToInt(Cycle));
 const float StageTime=FMath::Fmod(Cycle,6.f);
 for(int32 Chef=0;Chef<DesiredChefs;++Chef){
  const int32 Base=Chef*KitchenFamiliarPartsPerChef;
  const float Y=Chef==0?-40.f:40.f;
  const float Phase=StageTime*(Chef==0?3.f:5.f);
  const float Blend=FMath::Sin(PI*StageTime/6.f);
  const float Wave=FMath::Sin(Phase)*Blend;
  const float Breath=.7f*FMath::Sin(Now*2.f+Chef);
  const float Bow=Stage==KitchenStage::Serve?8.f*Blend:0.f;
  const float Nod=Stage==KitchenStage::Prepare?4.f*Wave:Stage==KitchenStage::Infuse?3.f*Blend:Bow;
  const float Reach=Stage==KitchenStage::Prepare?6.f*Wave:Stage==KitchenStage::Infuse?9.f*Blend:4.f*Blend;
  const float Raise=Stage==KitchenStage::Infuse?12.f*Blend:Stage==KitchenStage::Serve?7.f*Blend:3.f*Wave;
  const auto Pose=[this,Base,Y](int32 Index,const FVector& Position,const FRotator& Rotation=FRotator::ZeroRotator){
   if(auto* Part=KitchenFamiliarParts[Base+Index].Get();IsValid(Part))Part->SetRelativeLocationAndRotation(Position+FVector(0,Y,0),Rotation);
  };
  Pose(0,FVector(68+Bow*.25f,0,Breath),FRotator(Nod*.4f,0,0));
  Pose(1,FVector(72+Bow*.5f,0,29+Breath-Nod*.3f),FRotator(Nod,0,0));
  Pose(2,FVector(72+Bow*.5f,-15,33+Breath-Nod*.3f),FRotator(Nod,0,-8.f*Wave));
  Pose(3,FVector(72+Bow*.5f,15,33+Breath-Nod*.3f),FRotator(Nod,0,8.f*Wave));
  Pose(4,FVector(66,-9,-24+FMath::Max(0.f,Wave)),FRotator(0,0,0));
  Pose(5,FVector(66,9,-24+FMath::Max(0.f,-Wave)),FRotator(0,0,0));
  Pose(6,FVector(76+Reach,-17,9+Raise),FRotator(35+Raise*2.f,0,-Reach));
  Pose(7,FVector(76+Reach,17,9+Raise*.65f),FRotator(35+Raise,0,Reach));
  Pose(8,FVector(72+Bow*.5f,0,43+Breath-Nod*.3f),FRotator(Nod,0,0));
  Pose(9,FVector(100+Reach,0,18+Raise),FRotator(45+Wave*12.f,0,0));
  Pose(10,FVector(108+Reach,0,12+Raise),FRotator(Wave*12.f,0,0));
  Pose(15,FVector(89+Bow*.5f,-7,33+Breath-Nod*.3f));
  Pose(16,FVector(89+Bow*.5f,7,33+Breath-Nod*.3f));
  Pose(17,FVector(80+Bow*.25f,0,-2+Breath),FRotator(Nod*.4f,0,0));
  Pose(18,FVector(72+Bow*.5f,0,52+Breath-Nod*.3f),FRotator(Nod,0,0));
  Pose(19,FVector(91+Bow*.5f,0,24+Breath-Nod*.3f));
  const float Blink=FMath::Fmod(Now+Chef*.7f,4.f)<.13f?.12f:1.f;
  for(int32 Eye=15;Eye<=16;++Eye)if(auto* Part=KitchenFamiliarParts[Base+Eye].Get();IsValid(Part))Part->SetRelativeScale3D(FVector(.04,.04,.045*Blink));
  // During infusion the ingredients float above their pot/board, then
  // settle together on the serving surface. No spawning each stage.
  const float Lift=Stage==KitchenStage::Infuse?(10.f+4.f*FMath::Sin(Phase))*Blend:Stage==KitchenStage::Serve?3.f*Blend:0.f;
  const float Orbit=Stage==KitchenStage::Infuse?5.f*FMath::Cos(Phase)*Blend:0.f;
  if(IsValid(KitchenFamiliarParts[Base+13].Get()))KitchenFamiliarParts[Base+13]->SetRelativeLocation(FVector(104+Orbit,Y-5,8+Lift));
  if(IsValid(KitchenFamiliarParts[Base+14].Get()))KitchenFamiliarParts[Base+14]->SetRelativeLocation(FVector(113-Orbit,Y+5,8+Lift));
 }
}
bool AMoonfallWorldNPC::AdvanceFollowerToward(const FVector& Goal,float Now,float StopDistance,float MaxStep){
 if(!HasAuthority()||!GetWorld()||Goal.ContainsNaN()||GetActorLocation().ContainsNaN()
     ||!FMath::IsFinite(Now)||Now<0.f||!FMath::IsFinite(StopDistance)||StopDistance<0.f
     ||!FMath::IsFinite(MaxStep)||MaxStep<=0.f||MaxStep>100.f)return false;
 const FVector Start=GetActorLocation();
 const double Distance=FVector::Dist2D(Start,Goal);
 const bool bSameFloor=FMath::Abs(Start.Z-Goal.Z)<=150.0;
 if(!FMath::IsFinite(Distance))return false;
 if(Distance<=StopDistance&&bSameFloor){bFollowerWaypointValid=false;FollowerBlockedSteps=0;FollowerLastStep=0.0;return true;}
 // A moving goal can invalidate a cached waypoint without bypassing the query cooldown.
 if(bFollowerWaypointValid&&(FollowerPathGoal.ContainsNaN()||
     FVector::DistSquared(Goal,FollowerPathGoal)>FMath::Square(120.0))){bFollowerWaypointValid=false;FollowerBlockedSteps=0;}
 // At most one synchronous nav query per second for the active follower.
 if(Now>=NextFollowerPathAt){
  NextFollowerPathAt=Now+1.f;bFollowerWaypointValid=false;
  if(auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld())){
   FNavLocation Projected;
   if(Nav->ProjectPointToNavigation(Goal,Projected)){
    auto* Path=Nav->FindPathToLocationSynchronously(GetWorld(),Start,Projected.Location,this);
    if(IsValid(Path)&&Path->IsValid()&&Path->PathPoints.Num()>1&&!Path->PathPoints[1].ContainsNaN()){
     FollowerWaypoint=Path->PathPoints[1];FollowerPathGoal=Goal;bFollowerWaypointValid=true;
    }
   }
  }
 }
 const FVector Target=bFollowerWaypointValid?FollowerWaypoint:Goal;
 FVector Step=Target-Start;Step.Z=0;
 if(Step.SizeSquared2D()<25.0){bFollowerWaypointValid=false;FollowerLastStep=0.0;return false;}
 // Try one bounded diagonal detour on a later pulse, never an extra trace
 // batch. Alternate sides after repeated obstructions; authored nav wins.
 const bool bDetour=!bFollowerWaypointValid&&bSameFloor&&FollowerBlockedSteps>=2;
 if(bDetour){
  const FVector Forward=Step.GetSafeNormal2D();
  const FVector Side(-Forward.Y,Forward.X,0);
  const double Sign=((FollowerBlockedSteps/2+static_cast<int32>(GetTypeHash(ResidentId)%2u))%2)?1.0:-1.0;
  Step=(Forward*0.5+Side*Sign).GetSafeNormal2D()*Step.Size2D();
 }
 const auto MarkBlocked=[&](){
  bFollowerWaypointValid=false;
  FollowerBlockedSteps=FollowerBlockedSteps>=7?2:FollowerBlockedSteps+1;
  FollowerLastStep=0.0;
 };
 const double Remaining=bSameFloor?FMath::Max(0.0,Distance-StopDistance):120.0;
 const double StepLimit=MoonfallWorldPolicy::FollowerStepBudget(Remaining,FollowerLastStep,Now-FollowerLastMoveAt,MaxStep);
 const FVector End=Start+Step.GetClampedToMaxSize2D(StepLimit);
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallFollowerMove),false,this);
 FHitResult Obstacle;
 if(GetWorld()->LineTraceSingleByChannel(Obstacle,Start+FVector(0,0,55),End+FVector(0,0,55),ECC_Visibility,Params)){
  MarkBlocked();return false;
 }
 FHitResult Ground,OldGround;
 if(!GetWorld()->LineTraceSingleByChannel(Ground,End+FVector(0,0,150),End-FVector(0,0,150),ECC_Visibility,Params)
     ||!GetWorld()->LineTraceSingleByChannel(OldGround,Start+FVector(0,0,150),Start-FVector(0,0,150),ECC_Visibility,Params)
     ||Ground.ImpactNormal.Z<0.65||FMath::Abs(Ground.ImpactPoint.Z-OldGround.ImpactPoint.Z)>35.0){
  MarkBlocked();return false;
 }
 FVector Move=End-Start;Move.Z=Ground.ImpactPoint.Z-OldGround.ImpactPoint.Z;
 const FVector AnimationBefore=GetActorLocation();
 AddActorWorldOffset(Move,true);
 if(IsValid(CharacterRig)&&CharacterRig->bRigAvailable){CharacterRig->RecordAnimationStep(AnimationBefore,Now,.4);CharacterRig->SetAnimationState(CharacterRig->GetRigMotionSample().bMoving?EMoonfallAnimationState::Walk:EMoonfallAnimationState::Idle,Now);}
 const FVector ActualMove=GetActorLocation()-Start;
 if(!ActualMove.ContainsNaN()&&ActualMove.SizeSquared2D()>1.0){
  FollowerBlockedSteps=0;
  FollowerLastStep=FMath::Min(static_cast<double>(MaxStep),ActualMove.Size2D());FollowerLastMoveAt=Now;
  // Bound visible turns per existing 0.2-second follower pulse, including
  // wraparound at +/-180 degrees. No animation tick or asset dependency.
  const float CurrentYaw=static_cast<float>(GetActorRotation().Yaw);
  const float DesiredYaw=static_cast<float>(ActualMove.Rotation().Yaw);
  if(FMath::IsFinite(CurrentYaw)&&FMath::IsFinite(DesiredYaw))
   SetActorRotation(FRotator(0.f,FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f),0.f));
 }else MarkBlocked();
 return FVector::Dist2D(GetActorLocation(),Goal)<=StopDistance&&FMath::Abs(GetActorLocation().Z-Goal.Z)<=150.0;
}
bool AMoonfallWorldNPC::TrySafeFollowerCatchup(const AMoonfallHeroPawn* Hero){
 if(!HasAuthority()||!IsValid(Hero)||Hero->GetWorld()!=GetWorld()||!GetWorld()||bCompanionDowned
    ||!Hero->GetCharacterMovement()||!Hero->GetCharacterMovement()->IsMovingOnGround()
    ||Hero->IsRecentlyInCombatForAmbientAI())return false;
 const FVector Player=Hero->GetActorLocation();
 const FVector Forward=Hero->GetActorForwardVector().GetSafeNormal2D();
 if(Player.ContainsNaN()||Forward.ContainsNaN()||Forward.IsNearlyZero())return false;
 auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
 if(!Nav)return false;
 FVector Origin,Extent;GetActorBounds(true,Origin,Extent);
 if(Origin.ContainsNaN()||Extent.ContainsNaN()||Extent.X<=0||Extent.Y<=0||Extent.Z<=0||Extent.GetMax()>200)return false;
 const FVector Offset=Origin-GetActorLocation();
 const FVector Side(-Forward.Y,Forward.X,0);
 const FVector Candidates[]={Player-Forward*260.0,Player-Forward*220.0+Side*150.0,Player-Forward*220.0-Side*150.0};
 FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(MoonfallFollowerCatchup),false,this);
 GroundParams.AddIgnoredActor(Hero);
 FCollisionQueryParams OccupancyParams(SCENE_QUERY_STAT(MoonfallFollowerOccupancy),false,this);
 FCollisionObjectQueryParams Objects;
 Objects.AddObjectTypesToQuery(ECC_WorldStatic);Objects.AddObjectTypesToQuery(ECC_WorldDynamic);Objects.AddObjectTypesToQuery(ECC_Pawn);
 for(const FVector& Candidate:Candidates){
  FNavLocation Projected;
  if(!Nav->ProjectPointToNavigation(Candidate,Projected,FVector(100,100,150))||Projected.Location.ContainsNaN()
     ||FVector::DistSquared2D(Projected.Location,Player)>FMath::Square(400.0)
     ||FVector::DistSquared2D(Projected.Location,Player)<FMath::Square(150.0))continue;
  FHitResult Ground;
  if(!GetWorld()->LineTraceSingleByChannel(Ground,Projected.Location+FVector(0,0,100),
     Projected.Location-FVector(0,0,100),ECC_Visibility,GroundParams)||Ground.ImpactNormal.Z<0.7
     ||FMath::Abs(Ground.ImpactPoint.Z-Player.Z)>180.0)continue;
  const FVector Center=Ground.ImpactPoint+FVector(0,0,Extent.Z+8.0);
  const FVector Destination=Center-Offset;
  if(GetWorld()->OverlapAnyTestByObjectType(Center,FQuat::Identity,Objects,
       FCollisionShape::MakeBox(Extent+FVector(5,5,2)),OccupancyParams))continue;
  FHitResult Sight;
  if(GetWorld()->LineTraceSingleByChannel(Sight,Center,Player,ECC_Visibility,GroundParams))continue;
  if(!TeleportTo(Destination,GetActorRotation(),false,false))continue;
  bFollowerWaypointValid=false;bFollowerTravelFormation=false;FollowerBlockedSteps=0;FollowerLastStep=0.0;FollowerLastMoveAt=-1.f;NextFollowerPathAt=-1.f;LivingIntent=TEXT("Rejoining");
  return true;
 }
 return false;
}
int32 AMoonfallWorldNPC::GetLocalRegionalDanger() const
{
 if(bAmbientVisitor||!bUsePersonalityRoutines||!GetWorld()||IsActorBeingDestroyed()
    ||AuthoredHomeLocation.ContainsNaN()||AuthoredHomeLocation.Y>-1800.f
    ||SettlementId==FName(TEXT("Firstlight")))return -1;
 const auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>();
 const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X);
 const int32 Regional=IsValid(Mode)?Mode->GetRegionalDanger(Region):-1;
 if(Regional<0)return Regional;
 const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>();
 if(!Society)return Regional;
 return FMath::Max(FMath::Max(Regional,Society->GetRememberedDanger(ResidentId,Region)),
     Society->GetSharedDanger(ResidentId,AuthoredHomeLocation,Region));
}
void AMoonfallWorldNPC::WitnessNearbyDanger(float Now) {
 if (FMath::IsFinite(Now) && Now >= 0.f){
  LastDangerAt=Now;
  if(!bAmbientVisitor&&bUsePersonalityRoutines&&GetWorld()&&!ResidentId.IsNone()
      &&!AuthoredHomeLocation.ContainsNaN()&&AuthoredHomeLocation.Y<=-1800.f
      &&SettlementId!=FName(TEXT("Firstlight")))
   if(auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>())
    Society->RememberResidentDanger(ResidentId,MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X));
 }
}
void AMoonfallWorldNPC::RefreshLocalWelfare(const AMoonfallHeroPawn* Hero,float Now){
 if(bAmbientVisitor||bResidentDefeated||!bUsePersonalityRoutines||!IsValid(Hero)
    ||Hero->GetWorld()!=GetWorld()||!FMath::IsFinite(Now))return;
 CachedChronicleRegime=0;
 if(!SettlementId.IsNone()&&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
    &&MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask)))
  CachedChronicleRegime=Hero->RecordedChronicleEnding;
 if(Now<NextLocalWelfareRefreshAt)return;
 NextLocalWelfareRefreshAt=Now+5.f;
 LocalWelfareScore=Hero->GetSettlementWelfareScore(ResidentId);
 if(CachedChronicleRegime!=0&&!AuthoredHomeLocation.ContainsNaN())
  LocalWelfareScore+=Hero->GetRegionalPoliticalWelfare(MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X));
 if(GetNetMode()!=NM_DedicatedServer&&IsValid(CharacterRig)&&CharacterRig->bRigAvailable
    &&CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal){
  static const FName WelfareControl(TEXT("Environment.SettlementWelfare"));
  if(CharacterRig->MaterialScalars.Contains(WelfareControl))
   CharacterRig->SetRigMaterialScalar(WelfareControl,FMath::Clamp((LocalWelfareScore+5.f)/10.f,0.f,1.f));
 }
}
USoundBase* AMoonfallWorldNPC::FindDialogueRecording(const FString& SpokenText) const{
 if(SpokenText.IsEmpty()||SpokenText.Len()>4096)return nullptr;
 const auto* Entry=DialogueRecordings.Find(SpokenText);
 return Entry?Entry->Get():nullptr;
}
void AMoonfallWorldNPC::RefreshActivityPresentation(FName DesiredCue,double Now){
 if(GetNetMode()==NM_DedicatedServer||IsActorBeingDestroyed()||!FMath::IsFinite(Now))return;
 if(DesiredCue!=DesiredActivityPresentationCue){
  const FName Previous=ActiveActivityPresentationCue;
  DesiredActivityPresentationCue=DesiredCue;
  // Activity sound does not depend on an assigned animation montage or reduced motion.
  const FName WorkSound=DesiredCue==FName(TEXT("Inn.Cook"))?FName(TEXT("KitchenWork")):
   DesiredCue==FName(TEXT("Inn.Serve"))?FName(TEXT("TavernServe")):
   DesiredCue==FName(TEXT("Inn.Eat"))?FName(TEXT("TavernEat")):
   DesiredCue==FName(TEXT("Inn.Drink"))?FName(TEXT("TavernDrink")):
   DesiredCue==FName(TEXT("Inn.Prep"))||DesiredCue==FName(TEXT("Inn.SetTables"))?FName(TEXT("NpcPrepare")):
   DesiredCue==FName(TEXT("Inn.Linen"))?FName(TEXT("NpcLinen")):
   DesiredCue==FName(TEXT("Inn.Welcome"))?FName(TEXT("NpcWelcome")):
   DesiredCue==FName(TEXT("Resident.Read"))||DesiredCue==FName(TEXT("Guard.ReadReport"))?FName(TEXT("NpcRead")):
   DesiredCue==FName(TEXT("Resident.Handcraft"))?FName(TEXT("NpcHandcraft")):
   DesiredCue==FName(TEXT("Resident.Garden"))?FName(TEXT("NpcGarden")):
   DesiredCue==FName(TEXT("Resident.Music"))?FName(TEXT("NpcMusic")):
   DesiredCue==FName(TEXT("Resident.Trade"))?FName(TEXT("NpcTrade")):
   DesiredCue==FName(TEXT("Inn.Clean"))||DesiredCue==FName(TEXT("Inn.CleanSpill"))?FName(TEXT("InnClean")):
   DesiredCue==FName(TEXT("Inn.Socialize"))||DesiredCue==FName(TEXT("Resident.Story"))?FName(TEXT("NpcSocial")):
   DesiredCue==FName(TEXT("Resident.Eat"))?FName(TEXT("TavernEat")):
   DesiredCue==FName(TEXT("Resident.Work"))?FName(TEXT("NpcHandcraft")):
   DesiredCue==FName(TEXT("Resident.Sketch"))?FName(TEXT("NpcRead")):NAME_None;
  if(!WorkSound.IsNone())UMoonfallSfxSubsystem::Emit(this,WorkSound,GetActorLocation());
  ActiveActivityPresentationCue=NAME_None;
  bActivityCueCompleted=false;
  ActivityCueRetryUntil=-1.0;
  NextActivityCueAttempt=-1.0;
  if(!Previous.IsNone()&&IsValid(CharacterRig))CharacterRig->StopPresentationCue(Previous);
  if(IsActorBeingDestroyed())return;
 }
 if(DesiredCue.IsNone()||!IsValid(CharacterRig)
    ||!CharacterRig->bRigAvailable||CharacterRig->VisualTier==EMoonfallRigVisualTier::Minimal)return;
 const FTCHARToUTF8 BaseCue(*DesiredCue.ToString());
 const bool bRepeat=MoonfallNpcPolicy::RepeatAmbientActivity(BaseCue.Get(),LivingIntent==TEXT("On Duty"));
 if(bActivityCueCompleted){
  if(!bRepeat||!MoonfallNpcPolicy::AmbientRepeatReady(Now,NextActivityCueAttempt))return;
  // Never interrupt an active gesture even when the repeat interval expires.
  if(!ActiveActivityPresentationCue.IsNone()&&CharacterRig->IsPresentationCuePlaying(ActiveActivityPresentationCue))return;
  ActiveActivityPresentationCue=NAME_None;
  bActivityCueCompleted=false;
  ActivityCueRetryUntil=-1.0;
  NextActivityCueAttempt=-1.0;
 }
 // Existing retry window starts only for visible rigs; repeatable gestures
 // reopen it after cooldown without emitting the base activity sound again.
 if(ActivityCueRetryUntil<0.0){
  ActivityCueRetryUntil=Now+3.0;
  NextActivityCueAttempt=Now;
 }
 if(Now>ActivityCueRetryUntil){bActivityCueCompleted=true;NextActivityCueAttempt=Now+12.0;return;}
 if(Now<NextActivityCueAttempt)return;
 NextActivityCueAttempt=Now+0.5;
 // Select an optional authored montage only at the existing activity attempt.
 // Keep the original desired cue for sound, transition and retry bookkeeping.
 FName PlaybackCue=DesiredCue;
 const FTCHARToUTF8 StableId(*ResidentId.ToString());
 const char* Variant=MoonfallNpcPolicy::ActivityVariant(BaseCue.Get(),
     static_cast<unsigned>(MoonfallLivingSimulation::Phase(Now,60.f)),
     MoonfallWorldPolicy::ResidentPersonalitySeed(StableId.Get()),LivingIntent==TEXT("On Duty"));
 if(*Variant){
  const FName Candidate(UTF8_TO_TCHAR(Variant));
  if(CharacterRig->HasPresentationCue(Candidate))PlaybackCue=Candidate;
 }
 if(!CharacterRig->HasPresentationCue(PlaybackCue)){bActivityCueCompleted=true;NextActivityCueAttempt=Now+12.0;return;}
 // PlayPresentationCue refuses to interrupt any existing montage.
 if(CharacterRig->PlayPresentationCue(PlaybackCue)&&!IsActorBeingDestroyed()){
  ActiveActivityPresentationCue=PlaybackCue;
  bActivityCueCompleted=true;
  NextActivityCueAttempt=Now+12.0;
 }
}
int32 AMoonfallWorldNPC::GetInnPortions(float Now) const {
 return !IsActorBeingDestroyed()&&!bResidentDefeated&&IsInnkeeper()&&FMath::IsFinite(Now)?MoonfallInn::Stock(InnStockCycle,InnPortionsRemaining,MoonfallInn::Cycle(Now)):0;
}
bool AMoonfallWorldNPC::RecordInnService(int32 Service,float Now,bool bNotify){
 if(bInnStockTransactionInProgress||!HasAuthority()||IsActorBeingDestroyed()||bResidentDefeated||!IsInnkeeper()||!FMath::IsFinite(Now)||MoonfallInn::Service(Service).Price<=0)return false;
 const int32 Cycle=MoonfallInn::Cycle(Now);
 if(Cycle<0)return false;
 const int32 Stock=GetInnPortions(Now);
 if(Stock<MoonfallInn::Service(Service).Portions)return false;
 InnStockCycle=Cycle;InnPortionsRemaining=Stock-MoonfallInn::Service(Service).Portions;
 InnGuestsServed=FMath::Min(InnGuestsServed+1,1000000);
 if(bNotify)OnInnServiceCompleted(Service);
 return true;
}
bool AMoonfallWorldNPC::CommitInnService(int32 Service,float Now,TFunctionRef<bool()> CommitPayment){
 if(bInnStockTransactionInProgress)return false;
 const int32 PreviousCycle=InnStockCycle,PreviousPortions=InnPortionsRemaining,PreviousGuests=InnGuestsServed;
 if(!RecordInnService(Service,Now,false))return false;
 TGuardValue<bool> StockGuard(bInnStockTransactionInProgress,true);
 // The synchronous payment operation emits no presentation callbacks.
 // Restore the exact original state, including a pending restock, on failure.
 if(!CommitPayment()){
  InnStockCycle=PreviousCycle;InnPortionsRemaining=PreviousPortions;InnGuestsServed=PreviousGuests;
  return false;
 }
 return true;
}
bool AMoonfallWorldNPC::CanPrepareInnBatch(float Now) const{
 return HasAuthority()&&!IsActorBeingDestroyed()&&!bResidentDefeated&&IsInnkeeper()
    &&!bInnStockTransactionInProgress&&MoonfallInn::Supplement(GetInnPortions(Now),MoonfallInn::Cycle(Now),LastInnCookBatchCycle)>0;
}
float AMoonfallWorldNPC::GetInnCookPrepRemaining(float Now) const{
 const auto* Cook=PantryActiveCook.Get();
 if(!CanPrepareInnBatch(Now)||!IsValid(Cook)||Cook->IsActorBeingDestroyed()||Cook->bResidentDefeated
    ||Cook->GetWorld()!=GetWorld()||Cook->SettlementId!=SettlementId||Cook->bAmbientVisitor
    ||Cook->SocialRole!=FName(TEXT("Cook"))||Cook->ResidentId!=FName(*(ResidentId.ToString()+TEXT("_cook")))
    ||Cook->PantryPrepOwner.Get()!=this||Cook->PantryPrepCycle!=MoonfallInn::Cycle(Now)
    ||!MoonfallInn::PrepContinuous(Now,Cook->PantryPrepStart,Cook->PantryPrepLast)
    ||Cook->LastDangerAt>=Cook->PantryPrepStart||Cook->bEatingMeal||Cook->bDrinking||Cook->bCompanionDowned
    ||Cook->AuthoredHomeLocation.ContainsNaN()||Cook->GetActorLocation().ContainsNaN()
    ||FVector::DistSquared2D(Cook->GetActorLocation(),Cook->AuthoredHomeLocation)>FMath::Square(65.0)
    ||FMath::Abs(Cook->GetActorLocation().Z-Cook->AuthoredHomeLocation.Z)>50.0
    ||Cook->LivingIntent!=TEXT("Preparing Pantry Supplies"))return -1.f;
 // A completed time estimate does not guarantee a serving until the next pulse.
 return MoonfallInn::PrepRemaining(Now,Cook->PantryPrepStart,Cook->PantryPrepLast);
}
bool AMoonfallWorldNPC::ReplenishInnFromCook(const AMoonfallWorldNPC* Cook,float Now){
 if(!CanPrepareInnBatch(Now)||!IsValid(Cook)||Cook->IsActorBeingDestroyed()||Cook->bResidentDefeated
    ||Cook->GetWorld()!=GetWorld()||Cook->SettlementId!=SettlementId||Cook->bAmbientVisitor
    ||Cook->SocialRole!=FName(TEXT("Cook"))||Cook->ResidentId!=FName(*(ResidentId.ToString()+TEXT("_cook"))))return false;
 // A caller cannot bypass preparation merely by passing a valid cook actor.
 if(PantryActiveCook.Get()!=Cook||GetInnCookPrepRemaining(Now)!=0.f)return false;
 const int32 Cycle=MoonfallInn::Cycle(Now),Stock=GetInnPortions(Now);
 const int32 Batch=MoonfallInn::Supplement(Stock,Cycle,LastInnCookBatchCycle);
 if(Batch<=0)return false;
 InnStockCycle=Cycle;InnPortionsRemaining=FMath::Min(MoonfallInn::Capacity,Stock+Batch);
 LastInnCookBatchCycle=Cycle;PantryActiveCook.Reset();
 return true;
}
float AMoonfallWorldNPC::GetInnOrderWait(float Now,int32 Portions) const{
 const int32 Cycle=MoonfallInn::Cycle(Now);
 if(Cycle<0||Portions<0||Portions>MoonfallInn::Capacity||!HasAuthority()||IsActorBeingDestroyed()||bResidentDefeated||!IsInnkeeper())return -1.f;
 const int32 Stock=GetInnPortions(Now);
 if(Stock>=Portions)return 0.f;
 const float Restock=FMath::Clamp(float((Cycle+1)*180.0-Now),0.f,180.f);
 const float CookRemaining=GetInnCookPrepRemaining(Now);
 if(CookRemaining>=0.f&&MoonfallInn::BatchCanSupply(Stock,Portions,Cycle,LastInnCookBatchCycle))
  return FMath::Min(Restock,CookRemaining);
 return Restock;
}
bool AMoonfallWorldNPC::HasDeferredInnVisit(float Now,bool bDrink) const{
 if(!FMath::IsFinite(Now)||Now<0.f||Now>=100000000.f||LastDeferredInnVisit<0)return false;
 const float Hour=FMath::Fmod(FMath::Fmod(Now,720.f)/30.f+6.f,24.f);
 const int64 Day=FMath::FloorToInt64(Now/720.f);
 const int32 Slot=bDrink?3:Hour<9.f?0:Hour<14.f?1:2;
 return LastDeferredInnVisit==Day*4+Slot;
}
void AMoonfallWorldNPC::AdvanceNutrition(float Now,bool bOccupied,bool bPreferInnMeal,bool bPreferInnDrink){
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||bResidentDefeated||!FMath::IsFinite(Now)||Now<0.f){MoonfallAINutrition::Interrupt(Nutrition);MoonfallAINutrition::Interrupt(Hydration);bEatingMeal=false;bDrinking=false;bUsingWaterSource=false;NearbyDrinkVolume.Reset();bUsingFoodSource=false;if(HasAuthority())MoonfallAIFoodSource::Release(this,FoodPortion,bFoodGenerated);return;}
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X);
 const auto Weather=MoonfallLivingSimulation::WeatherFor(Region,MoonfallLivingSimulation::Phase(Now,360.f));
 const auto MealPlan=MoonfallAINutrition::Plan(RaceId,ResidentId.IsNone()?GetUniqueID():GetTypeHash(ResidentId),false,
  ActorHasTag(FName(TEXT("MoonfallUndead")))||ActorHasTag(FName(TEXT("MoonfallConstruct"))),false,true);
 FoodDiet=static_cast<int32>(MealPlan.Diet);
 const bool bSafe=!bOccupied&&!bCompanionDowned&&Now-LastDangerAt>=20.f&&!MoonfallLivingSimulation::Severe(Weather)&&GetLocalRegionalDanger()<65;
 const bool bOrdinaryDiet=MealPlan.Diet!=MoonfallAINutrition::EDiet::Essence;
 const bool bDeferMeal=MoonfallAINutrition::DeferPersonalServing(Nutrition,Now,bOrdinaryDiet&&bPreferInnMeal);
 const bool bMealAllowed=MoonfallAIFoodSource::Prepare(this,Nutrition,MealPlan,Now,bSafe&&!bDeferMeal,true,FoodPortion,bFoodGenerated);
 const bool bFinished=MoonfallAINutrition::Advance(Nutrition,MealPlan,Now,bMealAllowed)&&MoonfallAIFoodSource::Finish(this,Nutrition,Now,FoodPortion,bFoodGenerated);
 bEatingMeal=Nutrition.Eating;bUsingFoodSource=bEatingMeal&&FoodPortion.IsValid();MealsEaten=static_cast<int32>(Nutrition.Meals);
 const bool bEssence=MealPlan.Diet==MoonfallAINutrition::EDiet::Essence;
 const auto DrinkPlan=MoonfallAINutrition::Hydration(ResidentId.IsNone()?GetUniqueID():GetTypeHash(ResidentId),false,bEssence,true,false);
 DrinkKind=static_cast<int32>(MoonfallAINutrition::DrinkKind(false,bEssence));
 const bool bDeferDrink=MoonfallAINutrition::DeferPersonalServing(Hydration,Now,bOrdinaryDiet&&bPreferInnDrink);
 const bool bCanDrink=bSafe&&!bEatingMeal&&!bFinished&&!bDeferDrink;
 bUsingWaterSource=false;
 if(bCanDrink&&!bEssence&&Hydration.Due>=0.f&&Now>=Hydration.Due){
  if(Now>=NextDrinkSourceScanAt&&!Hydration.Eating){
   NextDrinkSourceScanAt=Now+20.f;
   APhysicsVolume* Volume=nullptr;
   if(MoonfallAIWaterSource::FindBank(this,GetActorLocation(),120.f,70.f,NearbyDrinkBank,Volume))NearbyDrinkVolume=Volume;
   else NearbyDrinkVolume.Reset();
  }
  const FVector Offset=NearbyDrinkBank-GetActorLocation();
  bUsingWaterSource=MoonfallAIWaterSource::BankStillValid(NearbyDrinkVolume.Get(),NearbyDrinkBank)&&
    MoonfallAINutrition::DrinkReach(float(Offset.Size2D()),float(Offset.Z),110.f)&&MoonfallAIWaterSource::Visible(this,NearbyDrinkBank);
 }
 const bool bDrank=MoonfallAINutrition::Advance(Hydration,DrinkPlan,Now,bCanDrink);
 bDrinking=Hydration.Eating;DrinksTaken=static_cast<int32>(Hydration.Meals);
 if(bFinished)OnMealFinished();
 else if(bDrank)OnDrinkFinished();
}

void AMoonfallWorldNPC::SetLodgingNightwear(bool bNightwear){
 if(bWearingLodgingNightwear==bNightwear)return;
 bWearingLodgingNightwear=bNightwear;
 if(GetNetMode()!=NM_DedicatedServer)OnLodgingNightwearChanged(bNightwear);
}

void AMoonfallWorldNPC::AdvanceLivingRoutine(float Now, const FVector& HeroLocation,
                                               bool bInConversation, int32 HeroBond, bool bAllowLocalGuide, bool bHoldCompanion, const FVector* InnGatheringPoint, bool bInnEventLead, AMoonfallWorldNPC* InnPantry) {
 if (bResidentDefeated || bAmbientVisitor || !GetWorld() || !FMath::IsFinite(Now) || Now<0.f
     || AuthoredHomeLocation.ContainsNaN() || HeroLocation.ContainsNaN()
     || GetActorLocation().ContainsNaN()){
  PantryPrepOwner.Reset();PantryPrepCycle=-1;PantryPrepStart=PantryPrepLast=-1.f;
  LastInnServingAt=-1.f;LastPatronPresentationCue=NAME_None;
  LastInnRoutineAt=-1.f;
  LodgingChangeStartedAt=-1.f;
  GuestCheckInStartedAt=-1.f;
  bGuestReachedEntrance=false;
  SetLodgingNightwear(false);
  if(IsActorBeingDestroyed())return;
  if(KitchenFamiliarParts.Num())ClearKitchenFamiliar();
  if(ForgeVisualParts.Num())ClearForgeVisual();
  RefreshActivityPresentation(NAME_None,FMath::IsFinite(Now)?Now:0.0);
  return;
 }
 LastInnRoutineAt=Now;
 // Reuse the existing world pulse for authored rig budgets. Static-mesh
 // placeholder residents have no rig and require no presentation work.
 if (IsValid(CharacterRig) && CharacterRig->bRigAvailable){
  CharacterRig->UpdateVisualTierFromObserver(HeroLocation, bInConversation || bHoldCompanion);
  CharacterRig->SampleAnimationMotion(Now);
 }
 // Compact authored-home offsets: no teleport, path solve or NPC Tick.
 const int Shift=(MoonfallLivingSimulation::Phase(Now,180.f)
     + static_cast<int>(GetTypeHash(ResidentId)%4u))%4;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X);
 const auto Weather=MoonfallLivingSimulation::WeatherFor(Region,
      MoonfallLivingSimulation::Phase(Now,360.f));
 // Existing regional weather is a cosmetic input, not proof of outdoor
 // exposure. An authored material may combine it with shelter state.
 if (GetNetMode()!=NM_DedicatedServer && IsValid(CharacterRig) && CharacterRig->bRigAvailable
     && CharacterRig->VisualTier != EMoonfallRigVisualTier::Minimal)
 {
  static const FName WeatherControl(TEXT("WeatherWetness"));
  if (CharacterRig->MaterialScalars.Contains(WeatherControl))
  {
   using WeatherType = MoonfallLivingSimulation::EWeather;
   const float Wetness = Weather == WeatherType::Storm ? 1.f : (Weather == WeatherType::Rain ? 0.6f : 0.f);
   CharacterRig->SetRigMaterialScalar(WeatherControl, Wetness);
  }
 }
 const bool bGuard=SocialRole==FName(TEXT("Guard"));
 const auto Alert=MoonfallLivingSimulation::ReactionFor(
      bGuard?MoonfallLivingSimulation::ERole::Guard
            :MoonfallLivingSimulation::ERole::Citizen,Now-LastDangerAt);
 // Guards hold their assigned watch points during danger. Residents
 // seek their authored shelter/home rather than wandering into combat.
 const bool bSheltering=(MoonfallLivingSimulation::Severe(Weather) && !bGuard)
      || Alert==MoonfallLivingSimulation::EAlertReaction::SeekShelter;
 const bool bHoldPost=Alert==MoonfallLivingSimulation::EAlertReaction::HoldPost;
 using RegionRoutine=MoonfallLivingSimulation::ERegionalRoutine;
 using RegionRole=MoonfallLivingSimulation::ERole;
 const RegionRole Role=bGuard?RegionRole::Guard:IsMerchantServiceRole(SocialRole)?RegionRole::Merchant:
     SocialRole==FName(TEXT("Scout"))?RegionRole::Scout:RegionRole::Citizen;
 const auto Regional=MoonfallLivingSimulation::RegionalRoutine(Role,GetLocalRegionalDanger(),
     !bInConversation&&!bHoldCompanion&&!bSheltering&&!bHoldPost&&!MoonfallLivingSimulation::Severe(Weather));
 const bool bRegionalHome=Regional==RegionRoutine::ReturnHome;
 const bool bRegionalWatch=Regional==RegionRoutine::GuardWatch;
 const bool bRegimeWatch=bGuard&&bUsePersonalityRoutines
    &&MoonfallLivingSimulation::RegimeGuardWatch(CachedChronicleRegime,GetLocalRegionalDanger(),
       !bInConversation&&!bHoldCompanion&&!bSheltering&&!bHoldPost&&!MoonfallLivingSimulation::Severe(Weather));
 // Material state follows the existing routine; this is not a new AI decision.
 if (GetNetMode()!=NM_DedicatedServer && IsValid(CharacterRig) && CharacterRig->bRigAvailable
     && CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal)
 {
  static const FName AlertControl(TEXT("Environment.Alert"));
  static const FName ShelterControl(TEXT("Environment.SeekingShelter"));
  if (CharacterRig->MaterialScalars.Contains(AlertControl))
   CharacterRig->SetRigMaterialScalar(AlertControl,Alert==MoonfallLivingSimulation::EAlertReaction::Normal?0.f:1.f);
  if (CharacterRig->MaterialScalars.Contains(ShelterControl))
   CharacterRig->SetRigMaterialScalar(ShelterControl,bSheltering?1.f:0.f);
 }
 // Optional one-shot reactions on changes in danger or regional storm state.
 // Do not repeat a montage every world pulse or interrupt dialogue/companions.
 if (!bInConversation && !bCompanionDowned && !bHoldCompanion
     && GetNetMode()!=NM_DedicatedServer && IsValid(CharacterRig)
     && CharacterRig->bRigAvailable && CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal)
 {
  static const FName AlarmCue(TEXT("Environment.Alarmed"));
  static const FName GuardCue(TEXT("Environment.Vigilant"));
  static const FName StormCue(TEXT("Environment.Storm"));
  const FName Cue=Alert==MoonfallLivingSimulation::EAlertReaction::SeekShelter ? AlarmCue
      : bHoldPost ? GuardCue : MoonfallLivingSimulation::Severe(Weather) ? StormCue : NAME_None;
  if (Cue!=LastEnvironmentPresentationCue)
  {
   LastEnvironmentPresentationCue=Cue;
   if (!Cue.IsNone() && CharacterRig->PresentationCues.Contains(Cue))
    CharacterRig->PlayPresentationCue(Cue);
  }
 }
 else
 {
  LastEnvironmentPresentationCue=NAME_None;
 }
 const bool bSameFloorAsHero=FMath::Abs(HeroLocation.Z-GetActorLocation().Z)<=120.0;
 const bool bNearHero=bSameFloorAsHero&&FVector::DistSquared2D(HeroLocation,GetActorLocation())
     < FMath::Square(420.f);
 bool bRoutineHome=false;
 LivingIntent.Reset();
 bReviewingCombatReport=false;
 FMoonfallWorldRumor CrimeEvidence;
 bool bInvestigatingCrime=false;
 if(bGuard&&bUsePersonalityRoutines&&!bInConversation&&!bHoldCompanion){
  if(const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>())
   bInvestigatingCrime=Society->GetGuardCrimeEvidence(ResidentId,AuthoredHomeLocation,CrimeEvidence);
 }
 FMoonfallWorldRumor GuardReport;
 if (bUsePersonalityRoutines && bGuard && !bInConversation && !bHoldCompanion && Alert==MoonfallLivingSimulation::EAlertReaction::Normal) {
  if (const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>()) {
   bReviewingCombatReport=Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),GuardReport);
  }
 }
 if (bUsePersonalityRoutines) {
  using namespace MoonfallNpcPolicy;
  Input Context;
  // Four existing 180-second shifts form one simulated day. Start at dawn.
  Context.hour=FMath::Fmod(FMath::Fmod(FMath::Max(Now,0.f),720.f)/30.f+6.f,24.f);
  const bool bMerchant=IsMerchantServiceRole(SocialRole);
  const bool bScout=SocialRole==FName(TEXT("Scout"));
  // Independent personality traits derived from stable authored identity.
  const FTCHARToUTF8 StableId(*ResidentId.ToString());
  const auto Profile=MoonfallWorldPolicy::PersonalityFor(MoonfallWorldPolicy::ResidentPersonalitySeed(StableId.Get()));
  Context.prioritizeHomeRoutine=SocialRole==FName(TEXT("Citizen"))&&!ResidentId.IsNone();
  Context.hour=ResidentHour(Context.hour,MoonfallWorldPolicy::ResidentPersonalitySeed(StableId.Get()),Context.prioritizeHomeRoutine);
  Context.courage=bGuard?.95f:(bScout?.7f:Profile.Courage);
  Context.aggression=bGuard?.7f:.1f;
  Context.sociability=bMerchant?.8f:Profile.Sociability;
  Context.diligence=bMerchant?.9f:Profile.Diligence;
  Context.canDefend=bGuard;
  Context.danger=Alert==MoonfallLivingSimulation::EAlertReaction::Normal?0.f:.7f;
  Context.storm=MoonfallLivingSimulation::Severe(Weather)&&!bGuard;
  Context.sheltered=false;
  Context.playerNearby=bNearHero;
  Context.trust=FMath::Clamp(HeroBond/100.f,-1.f,1.f);
  const Action Intent=Decide(Context);
  // Keep the existing quest roles and guard shift rotation intact. Intent
  // names report decisions, not unimplemented activities or combat.
  if (bInConversation) LivingIntent=TEXT("Conversing");
  else if (bInvestigatingCrime) LivingIntent=TEXT("Investigating Crime");
  else if (bHoldPost) LivingIntent=TEXT("On Alert");
  else if (bSheltering) LivingIntent=TEXT("Seeking Shelter");
  else if (bEatingMeal&&!bRegionalWatch&&!bRegimeWatch&&!bReviewingCombatReport) { LivingIntent=TEXT("Meal Break"); bRoutineHome=true; }
  else if (bDrinking&&!bRegionalWatch&&!bRegimeWatch&&!bReviewingCombatReport) { LivingIntent=TEXT("Drink Break"); bRoutineHome=true; }
  else if (bGuard) LivingIntent=bRegionalWatch?TEXT("Regional Watch"):bReviewingCombatReport?TEXT("Reviewing Reports"):bRegimeWatch?TEXT("Overseer Watch"):TEXT("On Duty");
  else if (bRegionalHome) { LivingIntent=TEXT("Staying Near Home"); bRoutineHome=true; }
  else if (Regional==RegionRoutine::CautiousWork) LivingIntent=TEXT("Cautious Work");
  else if (!bMerchant&&!bScout&&SocialRole==FName(TEXT("Citizen"))
       &&!bHoldCompanion&&MoonfallWorldPolicy::WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Distressed
       &&(Intent==Action::Socialize||Intent==Action::Idle)){
   LivingIntent=TEXT("Staying Near Home");bRoutineHome=true;
  }
  else if (!bMerchant&&!bScout&&SocialRole==FName(TEXT("Citizen"))
       &&!bHoldCompanion&&MoonfallWorldPolicy::WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Thriving
       &&Intent==Action::Idle) LivingIntent=TEXT("Socializing");
  else switch(Intent) {
   case Action::Sleep: LivingIntent=TEXT("Resting"); bRoutineHome=true; break;
   case Action::Eat: LivingIntent=TEXT("Meal Break"); bRoutineHome=true; break;
   case Action::Talk: LivingIntent=TEXT("Ready to Talk"); break;
   case Action::Socialize: LivingIntent=TEXT("Socializing"); break;
   case Action::Work: LivingIntent=IsInnkeeper()?TEXT("Preparing meals"):TEXT("Working"); break;
   default: LivingIntent=TEXT("Idle"); break;
  }
  // Leisure is subordinate to shelter, welfare, work, inn schedules and dialogue.
  const auto InterestSeed=MoonfallWorldPolicy::ResidentPersonalitySeed(StableId.Get());
  if(MoonfallWorldPolicy::LeisureWindow(Context.hour,InterestSeed,
       !bInConversation&&!bHoldCompanion&&!bSheltering&&!bHoldPost&&!bAmbientVisitor
       &&Regional==RegionRoutine::Normal&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal
       &&!MoonfallLivingSimulation::Severe(Weather),
       SocialRole==FName(TEXT("Citizen"))&&!ResidentId.IsNone(),
       LivingIntent==TEXT("Idle")||LivingIntent==TEXT("Socializing"))){
   const unsigned Day=static_cast<unsigned>(FMath::FloorToInt64(FMath::Max(Now,0.f)/720.f));
   const auto Choice=MoonfallWorldPolicy::AmbitionLeisure(InterestSeed,Day);
   if(Choice==MoonfallWorldPolicy::LeisureChoice::Quiet){
    LivingIntent=TEXT("Taking a Quiet Break");bRoutineHome=true;
   }else LivingIntent=UTF8_TO_TCHAR(MoonfallWorldPolicy::AmbitionDailyInterest(InterestSeed,Day).Activity);
  }
  // Merchants/scouts retain their authored shifts so quest greetings do not
  // change. Ordinary residents return home when resting or on a meal break.
  if (bMerchant || bScout || bGuard || bInConversation) bRoutineHome=false;
 }
 const bool bNutritionBreak=(bEatingMeal||bDrinking)&&!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal&&!bRegionalWatch&&!bRegimeWatch&&!bReviewingCombatReport;
 const bool bInnkeeper=bUsePersonalityRoutines&&SocialRole==FName(TEXT("Innkeeper"));
 if(bInnkeeper&&!bNutritionBreak&&!bInConversation&&!bHoldCompanion){
  LivingIntent=InnActivity(Now,Alert!=MoonfallLivingSimulation::EAlertReaction::Normal,
      MoonfallLivingSimulation::Severe(Weather),GetLocalRegionalDanger());
  if(LivingIntent==TEXT("Welcoming Guests")&&GetInnPortions(Now)<=0)LivingIntent=TEXT("Restocking Pantry");
  // Keep the innkeeper at the authored service location: no invented room waypoints.
  bRoutineHome=true;
 }
 const bool bCook=bUsePersonalityRoutines&&SocialRole==FName(TEXT("Cook"));
 if(bCook&&!bNutritionBreak&&!bInConversation&&!bHoldCompanion){
  LivingIntent=CookActivity(Now,Alert!=MoonfallLivingSimulation::EAlertReaction::Normal,
      MoonfallLivingSimulation::Severe(Weather),GetLocalRegionalDanger());
  bRoutineHome=true;
 }
 const bool bMaid=bUsePersonalityRoutines&&SocialRole==FName(TEXT("Maid"));
 if(bMaid&&!bNutritionBreak&&!bInConversation&&!bHoldCompanion){
  LivingIntent=MaidActivity(Now,GetTypeHash(ResidentId),Alert!=MoonfallLivingSimulation::EAlertReaction::Normal,
      MoonfallLivingSimulation::Severe(Weather),GetLocalRegionalDanger());
  bRoutineHome=true;
 }
 // Staff work uses existing cosmetic cue slots and only fires on transitions.
 using namespace MoonfallInnkeeper;
 FName StaffCue=NAME_None;
 bool bPreparingBatch=false;
 if((bInnkeeper||bCook||bMaid)&&!bNutritionBreak&&!bInConversation&&!bHoldCompanion&&!bCompanionDowned
      &&!bSheltering&&!bHoldPost&&Regional==RegionRoutine::Normal
      &&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)<=FMath::Square(65.0)){
  const auto Duty=ResolveDuty(FMath::Fmod(FMath::Fmod(FMath::Max(Now,0.f),720.f)/30.f+6.f,24.f),
      Alert!=MoonfallLivingSimulation::EAlertReaction::Normal,MoonfallLivingSimulation::Severe(Weather),GetLocalRegionalDanger());
  const auto Staff=bCook?StaffRole::Cook:bMaid?StaffRole::Maid:StaffRole::Keeper;
  int32 PantryStock=bInnkeeper?GetInnPortions(Now):-1;
  if(!bInnkeeper&&IsValid(InnPantry)&&!InnPantry->IsActorBeingDestroyed()&&!InnPantry->bResidentDefeated
     &&InnPantry->IsInnkeeper()&&InnPantry->SettlementId==SettlementId&&InnPantry->GetWorld()==GetWorld()){
   const FString Parent=InnPantry->ResidentId.ToString();
   if(ResidentId.ToString().StartsWith(Parent+(bCook?TEXT("_cook"):TEXT("_maid")),ESearchCase::IgnoreCase))
    PantryStock=InnPantry->GetInnPortions(Now);
  }
  auto Work=StockAwareWork(Staff,StaffWork(Staff,Duty,GetTypeHash(ResidentId),true),PantryStock);
  if(bInnkeeper&&PantryStock==0&&Work==StaffAction::Inspect){
   LivingIntent=GetInnCookPrepRemaining(Now)>=0.f?TEXT("Coordinating Kitchen Restock"):TEXT("Restocking Pantry");
  }
  if(bCook&&PantryStock>=0&&PantryStock<=2&&Work==StaffAction::Cook){
   bPreparingBatch=IsValid(InnPantry)&&InnPantry->CanPrepareInnBatch(Now)
      &&LastDangerAt<Now&&!bEatingMeal&&!bDrinking
      &&FMath::Abs(GetActorLocation().Z-AuthoredHomeLocation.Z)<=50.0
      &&ResidentId==FName(*(InnPantry->ResidentId.ToString()+TEXT("_cook")));
   if(bPreparingBatch){
    LivingIntent=TEXT("Preparing Pantry Supplies");
    const int32 Cycle=MoonfallInn::Cycle(Now);
    if(PantryPrepOwner.Get()!=InnPantry||PantryPrepCycle!=Cycle
       ||LastDangerAt>=PantryPrepStart
       ||!MoonfallInn::PrepContinuous(Now,PantryPrepStart,PantryPrepLast)){
     PantryPrepOwner=InnPantry;PantryPrepCycle=Cycle;PantryPrepStart=Now;
    }
    PantryPrepLast=Now;
    InnPantry->PantryActiveCook=this;
    if(MoonfallInn::BatchReady(Now,PantryPrepStart,PantryPrepLast)&&InnPantry->ReplenishInnFromCook(this,Now)){
     bPreparingBatch=false;LivingIntent=TEXT("Pantry Batch Ready");
    }
   }else{
    // Return to the authored shift when no emergency batch can be made.
    Work=StaffWork(Staff,Duty,GetTypeHash(ResidentId),true);
   }
  }
  if(bMaid&&PantryStock==0&&Work==StaffAction::SetTables){
   LivingIntent=IsValid(InnPantry)&&InnPantry->GetInnCookPrepRemaining(Now)>=0.f?TEXT("Setting Tables for Incoming Batch"):TEXT("Preparing Tables for Restock");
  }
  switch(Work){
   case StaffAction::Welcome:StaffCue=FName(TEXT("Inn.Welcome"));break;
   case StaffAction::Serve:StaffCue=FName(TEXT("Inn.Serve"));break;
   case StaffAction::Inspect:StaffCue=FName(TEXT("Inn.Inspect"));break;
   case StaffAction::Cook:StaffCue=FName(TEXT("Inn.Cook"));break;
   case StaffAction::Prep:StaffCue=FName(TEXT("Inn.Prep"));break;
   case StaffAction::Clean:StaffCue=FName(TEXT("Inn.Clean"));break;
   case StaffAction::Linen:StaffCue=FName(TEXT("Inn.Linen"));break;
   case StaffAction::SetTables:StaffCue=FName(TEXT("Inn.SetTables"));break;
   default:break;
  }
  // Logical work is independent of optional rig assets.
 }
 if(!bPreparingBatch){PantryPrepOwner.Reset();PantryPrepCycle=-1;PantryPrepStart=PantryPrepLast=-1.f;}
 // Keep an active cleaning montage during the normal staff-duty evaluation.
 // Cleanup is revalidated below, and the cue is released if the task ends.
 if(bMaid&&LastStaffPresentationCue==FName(TEXT("Inn.CleanSpill"))
    &&!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost
    &&Alert==MoonfallLivingSimulation::EAlertReaction::Normal&&Regional==RegionRoutine::Normal){
  if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>()){
   FVector SpillPosition;bool bDrinkSpill=false;
   if(Mode->HasInnSpillClaim(SettlementId,this)&&Mode->GetInnSpill(SettlementId,SpillPosition,bDrinkSpill)
      &&FVector::DistSquared2D(GetActorLocation(),SpillPosition)<=FMath::Square(150.0)
      &&FMath::Abs(GetActorLocation().Z-SpillPosition.Z)<=100.0)
    StaffCue=LastStaffPresentationCue;
  }
 }
 if(bCook||KitchenFamiliarParts.Num())RefreshKitchenFamiliar(bCook&&StaffCue==FName(TEXT("Inn.Cook")),HeroLocation,Now);
 const bool bForgeWork=bUsePersonalityRoutines&&SocialRole==FName(TEXT("Blacksmith"))&&LivingIntent==TEXT("Working")
      &&!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost
      &&Regional==RegionRoutine::Normal&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal
      &&!MoonfallLivingSimulation::Severe(Weather)&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)<=FMath::Square(65.0);
 // Reuse the routine pulse for audible forge work even with reduced motion.
 if(bForgeWork)UMoonfallSfxSubsystem::Emit(this,FName(TEXT("ForgeWork")),GetActorLocation());
 if(bForgeWork||ForgeVisualParts.Num())RefreshForgeVisual(bForgeWork,HeroLocation);
 if(StaffCue!=LastStaffPresentationCue){
  const FName Previous=LastStaffPresentationCue;
  LastStaffPresentationCue=StaffCue;
  const bool bWasArcane=ArcaneKitchenWork(bCook,Previous==FName(TEXT("Inn.Cook"))?StaffAction::Cook:StaffAction::None);
  const bool bIsArcane=ArcaneKitchenWork(bCook,StaffCue==FName(TEXT("Inn.Cook"))?StaffAction::Cook:StaffAction::None);
  if(bWasArcane!=bIsArcane&&GetNetMode()!=NM_DedicatedServer){OnArcaneKitchenChanged(bIsArcane);if(IsActorBeingDestroyed())return;}
  // A transition is a single opportunity; never roll on an unchanged cue.
  const auto CarryingStaff=[](FName Cue){
   return Cue==FName(TEXT("Inn.Serve"))||Cue==FName(TEXT("Inn.Cook"))||Cue==FName(TEXT("Inn.Prep"));
  };
  const bool bInterrupted=Alert!=MoonfallLivingSimulation::EAlertReaction::Normal;
  const bool bSpill=CanSpill(CarryingStaff(StaffCue)|| (bInterrupted&&CarryingStaff(Previous)),
     CarryingStaff(StaffCue),bInterrupted&&CarryingStaff(Previous),GetTypeHash(ResidentId)^GetTypeHash(Now));
  if(bSpill){
   const bool bDrinkSpill=!bCook&&(bMaid||bInnkeeper)&&FMath::Fmod(FMath::Max(Now,0.f)/30.f+6.f,24.f)>=20.f;
   if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())Mode->RecordInnSpill(SettlementId,GetActorLocation(),bDrinkSpill);
   UMoonfallSfxSubsystem::Emit(this,bDrinkSpill?FName(TEXT("InnDrinkSpill")):FName(TEXT("InnFoodSpill")),GetActorLocation());
   if(GetNetMode()!=NM_DedicatedServer)OnInnSpill(bDrinkSpill);
   if(IsActorBeingDestroyed())return;
  }
 }
 using MoonfallInnkeeper::PatronActivity;
 const bool bGuest=SocialRole==FName(TEXT("Guest"));
 const bool bPatronRole=bGuest||SocialRole==FName(TEXT("Citizen"))||SocialRole==FName(TEXT("Scholar"))
    ||SocialRole==FName(TEXT("Tinker"))||SocialRole==FName(TEXT("Elder"));
 const bool bSafePatron=!bNutritionBreak&&!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost
    &&Alert==MoonfallLivingSimulation::EAlertReaction::Normal&&Regional==RegionRoutine::Normal
    &&!MoonfallLivingSimulation::Severe(Weather);
 // A lodging guest checks in at the assigned inn before using its services.
 bool bGuestCheckingIn=false,bAtGuestReception=false;
 FVector GuestArrivalTarget=AuthoredHomeLocation;
 if(bGuest&&!bGuestRoomAssigned){
  const bool bValidReception=IsValid(InnPantry)&&!InnPantry->IsActorBeingDestroyed()
      &&!InnPantry->bResidentDefeated&&InnPantry->IsInnkeeper()
      &&InnPantry->SettlementId==SettlementId&&InnPantry->GetWorld()==GetWorld()
      &&!GuestEntranceOffset.ContainsNaN()&&!GuestReceptionOffset.ContainsNaN()
      &&GuestEntranceOffset.SizeSquared()<=FMath::Square(400.0)
      &&GuestReceptionOffset.SizeSquared()<=FMath::Square(400.0);
  if(bSafePatron&&bUsePersonalityRoutines&&bValidReception){
   const FVector Reception=InnPantry->AuthoredHomeLocation+InnPantry->GetActorRotation().RotateVector(GuestReceptionOffset);
   const FVector Entrance=InnPantry->AuthoredHomeLocation+InnPantry->GetActorRotation().RotateVector(GuestEntranceOffset);
   const auto AtPoint=[&](const FVector& Point){
    return !Point.ContainsNaN()&&FVector::DistSquared2D(GetActorLocation(),Point)<=FMath::Square(38.0)
        &&FMath::Abs(GetActorLocation().Z-Point.Z)<=50.0;
   };
   if(AtPoint(Entrance))bGuestReachedEntrance=true;
   if(!Entrance.ContainsNaN()&&!Reception.ContainsNaN()
       &&FVector::DistSquared2D(Entrance,AuthoredHomeLocation)<=FMath::Square(1400.0)
       &&FVector::DistSquared2D(Reception,AuthoredHomeLocation)<=FMath::Square(1400.0)
       &&FMath::Abs(Entrance.Z-AuthoredHomeLocation.Z)<=50.0
       &&FMath::Abs(Reception.Z-AuthoredHomeLocation.Z)<=50.0){
    bGuestCheckingIn=true;
    GuestArrivalTarget=bGuestReachedEntrance?Reception:Entrance;
    bAtGuestReception=bGuestReachedEntrance&&AtPoint(Reception);
    if(!bAtGuestReception)GuestCheckInStartedAt=-1.f;
    else if(!(GuestCheckInStartedAt>=0.f&&GuestCheckInStartedAt<=Now))GuestCheckInStartedAt=Now;
    if(MoonfallInnkeeper::GuestArrival(false,bAtGuestReception,Now,GuestCheckInStartedAt)==MoonfallInnkeeper::GuestArrivalStage::Assigned){
     bGuestRoomAssigned=true;bGuestCheckingIn=false;bAtGuestReception=false;
     GuestCheckInStartedAt=-1.f;
     if(GetNetMode()!=NM_DedicatedServer)OnGuestRoomAssigned();
     if(IsActorBeingDestroyed())return;
    }
   }
  }else GuestCheckInStartedAt=-1.f;
 }
 const float PatronHour=FMath::Fmod(FMath::Fmod(FMath::Max(Now,0.f),720.f)/30.f+6.f,24.f);
 // Named lodging guests use the same budgeted visit and return behavior.
 // Sequential guest IDs distribute the meal waves across the three slots.
 const unsigned PatronSeed=bGuest?static_cast<unsigned>(FMath::Max(0,FCString::Atoi(*ResidentId.ToString().Right(1))-1)):GetTypeHash(ResidentId);
 auto Patron=MoonfallInnkeeper::PatronFor(PatronHour,PatronSeed,
    bUsePersonalityRoutines&&bPatronRole&&(!bGuest||bGuestRoomAssigned)&&!ResidentId.IsNone()&&!SettlementId.IsNone(),
    bSafePatron&&InnGatheringPoint&&!InnGatheringPoint->ContainsNaN()
    &&FVector::DistSquared2D(*InnGatheringPoint,AuthoredHomeLocation)<=FMath::Square(900.0)
    &&FMath::Abs(InnGatheringPoint->Z-AuthoredHomeLocation.Z)<=50.0);
 // Only optional evening outings are discretionary. Meals and staff duties
 // retain their authored schedules; danger still cancels all visits.
 if(Patron==PatronActivity::Drink||Patron==PatronActivity::Socialize){
  const FTCHARToUTF8 StablePatron(*ResidentId.ToString());
  const auto ChoiceSeed=MoonfallWorldPolicy::ResidentPersonalitySeed(StablePatron.Get());
  const unsigned Day=static_cast<unsigned>(FMath::FloorToInt64(FMath::Max(Now,0.f)/720.f));
  const auto Choice=MoonfallWorldPolicy::DailyEveningChoice(ChoiceSeed,Day,Patron==PatronActivity::Drink);
  if(Choice==MoonfallWorldPolicy::EveningChoice::StayHome)Patron=PatronActivity::None;
  else if(Choice==MoonfallWorldPolicy::EveningChoice::Socialize)Patron=PatronActivity::Socialize;
 }
 const bool bOrderVisit=Patron==PatronActivity::Meal||Patron==PatronActivity::Drink;
 const int64 Day=FMath::FloorToInt64(FMath::Max(Now,0.f)/720.f);
 const int32 Slot=Patron==PatronActivity::Drink?3:PatronHour<9.f?0:PatronHour<14.f?1:2;
 const int64 Visit=Day*4+Slot;
 if(bOrderVisit&&HasDeferredInnVisit(Now,Patron==PatronActivity::Drink))Patron=PatronActivity::None;
 bool bVisiting=Patron!=PatronActivity::None;
 bool bAtInn=bVisiting&&FVector::DistSquared2D(GetActorLocation(),*InnGatheringPoint)<=FMath::Square(38.0)
    &&FMath::Abs(GetActorLocation().Z-InnGatheringPoint->Z)<=50.0;
 // Reserve exactly one portion per resident per scheduled meal/drink window.
 // Temporary interruptions and repeated simulation pulses do not consume again.
 bool bWaitingForPantry=false,bWaitingForService=false;
 bool bServingPresentation=false;
 auto PantryWait=MoonfallInn::EPatronWait::Unavailable;
 if(bAtInn&&(Patron==PatronActivity::Meal||Patron==PatronActivity::Drink)){
  if(LastServedInnVisit!=Visit){
   const bool bValidPantry=IsValid(InnPantry)&&!InnPantry->IsActorBeingDestroyed()&&!InnPantry->bResidentDefeated
      &&InnPantry->IsInnkeeper()&&InnPantry->SettlementId==SettlementId&&InnPantry->GetWorld()==GetWorld();
   // Empty shelves only need a read-only estimate, not another failed transaction.
   const bool bStockReady=bValidPantry&&InnPantry->GetInnPortions(Now)>=1;
   // Preflight a private nutrition snapshot before consuming shared supplies.
   // Ordinary inn food does not satisfy supernatural essence requirements.
   const unsigned Seed=GetTypeHash(ResidentId);
   const bool bEssence=ActorHasTag(FName(TEXT("MoonfallUndead")))||ActorHasTag(FName(TEXT("MoonfallConstruct")));
   const bool bDrinkOrder=Patron==PatronActivity::Drink;
   auto& Need=bDrinkOrder?Hydration:Nutrition;
   auto CandidateNeed=Need;
   const bool bNeedReady=bEssence||(bStockReady&&MoonfallAINutrition::RecordExternalServing(CandidateNeed,
      bDrinkOrder?MoonfallAINutrition::Hydration(Seed,false,false,true,false):
      MoonfallAINutrition::Plan(RaceId,Seed,false,false,false,true),Now));
   if(bStockReady&&bNeedReady&&InnPantry->RecordInnService(Patron==PatronActivity::Drink?1:0,Now,false)){
    LastServedInnVisit=Visit;
    LastInnServingAt=Now;
    // No callbacks occur between the stock debit and nutrition publication.
    if(!bEssence){
     Need=CandidateNeed;
     if(bDrinkOrder)DrinksTaken=static_cast<int32>(Hydration.Meals);
     else MealsEaten=static_cast<int32>(Nutrition.Meals);
    }
   }else bWaitingForPantry=true;
   bWaitingForService=bWaitingForPantry&&bStockReady;
   if(bWaitingForPantry&&bValidPantry&&!bWaitingForService){
    const float WindowEnd=Slot==0?9.f:Slot==1?14.f:Slot==2?20.f:22.f;
    const float VisitRemaining=FMath::Clamp((WindowEnd-PatronHour)*30.f,0.f,60.f);
    PantryWait=MoonfallInn::PatronWait(InnPantry->GetInnOrderWait(Now,1),VisitRemaining);
   }
  }
  bServingPresentation=LastServedInnVisit==Visit&&!bWaitingForPantry
      &&LastDangerAt<LastInnServingAt
      &&MoonfallInnkeeper::ServingPresentationActive(Patron,Now,LastInnServingAt);
 }
 // Do not occupy a gathering station when the next supply cannot arrive
 // within this visit. The deferred ledger is separate from completed meals.
 if(bWaitingForPantry&&PantryWait==MoonfallInn::EPatronWait::AfterVisit){
  LastDeferredInnVisit=Visit;
  bReturningFromInn=true;
  bVisiting=false;bAtInn=false;
  Patron=PatronActivity::None;
 }
 // Event attendance is derived only from an actually reached gathering station.
 const FName PreviousEvent=CurrentInnCommunityEvent;
 const FName PreviousEntertainment=CurrentInnEntertainmentRole;
 CurrentInnCommunityEvent=NAME_None;
 CurrentInnEntertainmentRole=NAME_None;
 if(bAtInn&&!bAmbientVisitor&&!bWaitingForPantry){
  const FTCHARToUTF8 StableSettlement(*SettlementId.ToString());
  const auto Event=MoonfallInnkeeper::EventFor(PatronHour,
      MoonfallWorldPolicy::ResidentPersonalitySeed(StableSettlement.Get()),
      static_cast<unsigned>(FMath::FloorToInt64(FMath::Max(Now,0.f)/720.f)),bSafePatron);
  if(MoonfallInnkeeper::EventAttendance(Event,Patron,bAtInn)){
   CurrentInnCommunityEvent=FName(UTF8_TO_TCHAR(MoonfallInnkeeper::EventName(Event)));
   const auto Entertainment=MoonfallInnkeeper::EntertainmentFor(Event,Patron,bAtInn,bInnEventLead,PatronSeed);
   if(const char* Name=MoonfallInnkeeper::EntertainmentName(Entertainment))
    CurrentInnEntertainmentRole=FName(UTF8_TO_TCHAR(Name));
  }
 }
 if(bVisiting){
  bReturningFromInn=true;
  LivingIntent=!bAtInn?TEXT("Visiting Inn"):bWaitingForPantry?TEXT("Waiting for Inn Supplies"):Patron==PatronActivity::Meal?TEXT("Eating at Inn"):
      Patron==PatronActivity::Drink?TEXT("Drinking at Inn"):TEXT("Socializing at Inn");
  if(bAtInn&&!bWaitingForPantry&&!bServingPresentation&&Patron==PatronActivity::Meal)LivingIntent=TEXT("Relaxing after Inn Meal");
  if(bAtInn&&!bWaitingForPantry&&!bServingPresentation&&Patron==PatronActivity::Drink)LivingIntent=TEXT("Socializing after Inn Drink");
  if(bWaitingForService)LivingIntent=TEXT("Waiting for Inn Service");
  else if(bWaitingForPantry){
   switch(PantryWait){
    case MoonfallInn::EPatronWait::Finishing:LivingIntent=TEXT("Waiting for Batch to Finish");break;
    case MoonfallInn::EPatronWait::WithinVisit:LivingIntent=TEXT("Waiting for Inn Restock");break;
    case MoonfallInn::EPatronWait::AfterVisit:LivingIntent=TEXT("Inn Service Delayed");break;
    default:break;
   }
  }
 }else if(bReturningFromInn&&!bInConversation&&!bHoldCompanion){
  if(FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)<=FMath::Square(38.0))bReturningFromInn=false;
  else if(bSafePatron)LivingIntent=TEXT("Returning from Inn");
 }
 if(bGuest&&bGuestRoomAssigned&&!bVisiting&&!bReturningFromInn&&bSafePatron){
  LivingIntent=PatronHour<6.f||PatronHour>=22.f?TEXT("Resting in Lodging"):TEXT("Relaxing near the Inn");
  bRoutineHome=true;
 }
 if(bGuestCheckingIn){
  LivingIntent=bAtGuestReception?TEXT("Checking In at Inn"):bGuestReachedEntrance?TEXT("Walking to Inn Reception"):TEXT("Approaching Inn Entrance");
 }
 // Play optional one-shot authored presentation only on arrival/activity change.
 // No montage is created by the policy, and missing rigs remain functional.
 const bool bAtGuestLodging=bGuest&&bGuestRoomAssigned&&!bVisiting&&!bReturningFromInn&&bSafePatron
    &&LivingIntent==TEXT("Resting in Lodging")
    &&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)<=FMath::Square(38.0)
    &&FMath::Abs(GetActorLocation().Z-AuthoredHomeLocation.Z)<=50.0;
 // Change clothing only after a safe arrival at the assigned lodging.
 const auto LodgingStage=MoonfallInnkeeper::LodgingAt(bAtGuestLodging,Now,LodgingChangeStartedAt);
 if(!bAtGuestLodging)LodgingChangeStartedAt=-1.f;
 else if(!(LodgingChangeStartedAt>=0.f&&LodgingChangeStartedAt<=Now))LodgingChangeStartedAt=Now;
 SetLodgingNightwear(LodgingStage==MoonfallInnkeeper::LodgingStage::Resting||LodgingStage==MoonfallInnkeeper::LodgingStage::Relaxing);
 if(IsActorBeingDestroyed())return;
 const bool bChangingForBed=LodgingStage==MoonfallInnkeeper::LodgingStage::Changing;
 const bool bRelaxingBeforeBed=LodgingStage==MoonfallInnkeeper::LodgingStage::Relaxing;
 if(bChangingForBed)LivingIntent=TEXT("Changing for Bed");
 else if(bRelaxingBeforeBed)LivingIntent=TEXT("Relaxing before Sleep");
 // A lost station or interrupted serving ends the presentation, not its stock ledger.
 // Only a still-live previous serving can create a startled spill.
 const auto PreviousServing=LastPatronPresentationCue==FName(TEXT("Inn.Eat"))?PatronActivity::Meal:
    LastPatronPresentationCue==FName(TEXT("Inn.Drink"))?PatronActivity::Drink:PatronActivity::None;
 const bool bServingWasLive=MoonfallInnkeeper::ServingPresentationActive(PreviousServing,Now,LastInnServingAt);
 if(!bServingPresentation)LastInnServingAt=-1.f;
 const FName PatronCue=bAtGuestReception?FName(TEXT("Inn.CheckIn")):bChangingForBed?FName(TEXT("Inn.ChangeForBed")):bRelaxingBeforeBed?FName(TEXT("Inn.Relax")):bAtGuestLodging?FName(TEXT("Inn.Rest")):(!bAtInn||bWaitingForPantry)?NAME_None:
    bServingPresentation&&Patron==PatronActivity::Meal?FName(TEXT("Inn.Eat")):
    bServingPresentation&&Patron==PatronActivity::Drink?FName(TEXT("Inn.Drink")):FName(TEXT("Inn.Socialize"));
 if(PatronCue!=LastPatronPresentationCue){
  const FName Previous=LastPatronPresentationCue;LastPatronPresentationCue=PatronCue;
  const auto CarryingPatron=[](FName Cue){
   return Cue==FName(TEXT("Inn.Eat"))||Cue==FName(TEXT("Inn.Drink"));
  };
  const bool bInterrupted=bServingWasLive&&!bServingPresentation&&Alert!=MoonfallLivingSimulation::EAlertReaction::Normal;
  if(CanSpill(CarryingPatron(PatronCue)||(bInterrupted&&CarryingPatron(Previous)),
       CarryingPatron(PatronCue),bInterrupted&&CarryingPatron(Previous),GetTypeHash(ResidentId)^GetTypeHash(Now))){
   const bool bDrinkSpill=(bInterrupted?Previous:PatronCue)==FName(TEXT("Inn.Drink"));
   if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())Mode->RecordInnSpill(SettlementId,GetActorLocation(),bDrinkSpill);
   UMoonfallSfxSubsystem::Emit(this,bDrinkSpill?FName(TEXT("InnDrinkSpill")):FName(TEXT("InnFoodSpill")),GetActorLocation());
   if(GetNetMode()!=NM_DedicatedServer)OnInnSpill(bDrinkSpill);
   if(IsActorBeingDestroyed())return;
  }
 }
 if(IsActorBeingDestroyed())return;
 if(GetNetMode()!=NM_DedicatedServer&&(PreviousEvent!=CurrentInnCommunityEvent||PreviousEntertainment!=CurrentInnEntertainmentRole)){
  OnInnEntertainmentChanged(CurrentInnCommunityEvent,CurrentInnEntertainmentRole);
  if(IsActorBeingDestroyed())return;
 }
 // A nearby spill may prompt a brief reaction without interrupting movement,
 // transactions or combat. Reuse the resident pulse; no new actor scan.
 if((bPatronRole||bInnkeeper||bCook||bMaid)&&bUsePersonalityRoutines){
  bool bNearbySpill=false,bDrinkSpill=false;
  if(bSafePatron&&GetNetMode()!=NM_DedicatedServer){
   if(const auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>()){
    FVector SpillPosition;
    bNearbySpill=Mode->GetInnSpill(SettlementId,SpillPosition,bDrinkSpill)
       &&FVector::DistSquared2D(GetActorLocation(),SpillPosition)<=FMath::Square(250.0)
       &&FMath::Abs(GetActorLocation().Z-SpillPosition.Z)<=100.0;
   }
  }
  const bool bNewReaction=bNearbySpill&&!bNoticedNearbyInnSpill;
  bNoticedNearbyInnSpill=bNearbySpill;
  if(bNewReaction){
   OnNearbyInnSpill(bDrinkSpill);
   if(IsActorBeingDestroyed())return;
  }
 }
 // Update authored graph state even on stationary activity paths that return
 // before movement. Staff and patron montages retain ownership of their cues.
 const auto UpdateActivityPose=[&](bool bStationary,bool bTaskWork,bool bTravelPending=false){
  const bool bAlert=bSheltering||bHoldPost||Alert!=MoonfallLivingSimulation::EAlertReaction::Normal;
  const bool bHasRig=IsValid(CharacterRig)&&CharacterRig->bRigAvailable;
  const bool bMoving=bHasRig&&CharacterRig->GetRigMotionSample().bMoving&&!bStationary;
  const bool bAtHome=FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)<=FMath::Square(38.0)
      &&FMath::Abs(GetActorLocation().Z-AuthoredHomeLocation.Z)<=50.0;
  FName DesiredCue=!LastStaffPresentationCue.IsNone()?LastStaffPresentationCue:LastPatronPresentationCue;
  if(bAlert||bCompanionDowned||bInConversation||bHoldCompanion||bMoving||bTravelPending)DesiredCue=NAME_None;
  else if(DesiredCue.IsNone()&&!bMoving&&bUsePersonalityRoutines){
   DesiredCue=ResidentRoutineCue(SocialRole,LivingIntent,bAtHome);
   // Optional calm gestures must not displace staff, patron or emotional poses.
   if(DesiredCue.IsNone()&&bHasRig&&GetNetMode()!=NM_DedicatedServer
      &&CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal&&GetAmbientSocialReaction().IsNone()
      &&SocialRole==FName(TEXT("Citizen"))){
    const FName CalmCue=LivingIntent==TEXT("Idle")?FName(TEXT("Resident.Idle")):
        LivingIntent==TEXT("Ready to Talk")?FName(TEXT("Resident.Attentive")):
        LivingIntent==TEXT("Socializing")?FName(TEXT("Resident.Socialize")):NAME_None;
    if(!CalmCue.IsNone()&&CharacterRig->HasPresentationCue(CalmCue))DesiredCue=CalmCue;
    // A greeting never implies a romance or modifies the existing bond.
    // Prefer an authored personal greeting only when the player is nearby.
    if(bNearHero&&LivingIntent==TEXT("Ready to Talk")&&HeroBond>=25){
     const FTCHARToUTF8 StableId(*ResidentId.ToString());
     const char* Greeting=MoonfallNpcPolicy::BondGreeting(HeroBond,
         static_cast<unsigned>(MoonfallLivingSimulation::Phase(Now,60.f)),
         MoonfallWorldPolicy::ResidentPersonalitySeed(StableId.Get()));
     if(*Greeting){
      const FName Candidate(UTF8_TO_TCHAR(Greeting));
      if(CharacterRig->HasPresentationCue(Candidate))DesiredCue=Candidate;
     }
    }
   }
  }
  RefreshActivityPresentation(DesiredCue,Now);
  if(IsActorBeingDestroyed())return;
  if(!IsValid(CharacterRig)||!CharacterRig->bRigAvailable||GetNetMode()==NM_DedicatedServer)return;
  using State=EMoonfallAnimationState;
  const auto Motion=CharacterRig->GetRigMotionSample();
  const bool bWorking=bTaskWork||!LastStaffPresentationCue.IsNone()||LivingIntent==TEXT("Working")||LivingIntent==TEXT("Studying")||LivingIntent==TEXT("Trading")
      ||LivingIntent==TEXT("Cautious Work")||LivingIntent==TEXT("Reviewing Reports")||LivingIntent==TEXT("Investigating Crime")
      ||LivingIntent==TEXT("Tending Plants")||LivingIntent==TEXT("Practicing Handcraft")||LivingIntent==TEXT("Sketching");
  const bool bSocialIntent=LivingIntent==TEXT("Socializing")||LivingIntent==TEXT("Ready to Talk")||LivingIntent==TEXT("Sharing Stories")||LivingIntent==TEXT("Practicing Music");
  const FName Reaction=GetAmbientSocialReaction();
  const State Pose=bCompanionDowned?State::Defeated:bAlert?State::Alert:bInConversation?State::Social:
      !bStationary&&Motion.bMoving?State::Walk:bTravelPending?State::Idle:bWorking?State::Work:bAtInn?State::Social:
      bAtGuestLodging?State::Idle:bSocialIntent||!Reaction.IsNone()?State::Social:State::Idle;
  CharacterRig->SetAnimationState(Pose,Now);
  if(IsActorBeingDestroyed()||!IsValid(CharacterRig))return;
  const bool bOwnActivityCue=!DesiredCue.IsNone();
  const FName Cue=bForgeWork&&Pose==State::Work?FName(TEXT("Forge.Hammer")):
      !bOwnActivityCue&&Pose==State::Social&&!bInConversation&&!Reaction.IsNone()
      ?FName(*FString::Printf(TEXT("Animation.Social.%s"),*Reaction.ToString())):NAME_None;
  CharacterRig->UpdateAmbientAnimationCue(Cue);
 };
 if(IsActorBeingDestroyed())return;
 if(bAtInn){UpdateActivityPose(true,false);return;}
 if(bGuestCheckingIn&&bAtGuestReception){UpdateActivityPose(true,false);return;}
 if(bHoldCompanion&&!bInConversation&&!bSheltering&&!bHoldPost
     &&Alert==MoonfallLivingSimulation::EAlertReaction::Normal){
  LivingIntent=TEXT("Holding Position");UpdateActivityPose(true,false);return;
 }
 const bool bGuide=MoonfallWorldPolicy::CanLocalGuide(HeroBond,0,
     FVector::DistSquared(HeroLocation,AuthoredHomeLocation),
     FVector::DistSquared(HeroLocation,GetActorLocation()),
     !bInConversation&&!bSheltering&&!bHoldPost&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal,
     bAllowLocalGuide&&Regional==RegionRoutine::Normal&&bUsePersonalityRoutines&&bAllowLocalScoutGuidance&&SocialRole==FName(TEXT("Scout")));
 // Housekeeping responds to actual incidents using the same safe movement
 // envelope. No additional actor tick or navigation task is introduced.
 FVector CleanupTarget=FVector::ZeroVector;
 bool bCleanup=false;
 if(bMaid&&(!bSafePatron||!bUsePersonalityRoutines)){
  if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())Mode->ReleaseInnSpill(SettlementId,this);
 }
 if(bMaid&&bSafePatron&&bUsePersonalityRoutines){
  if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>()){
   bool bDrinkSpill=false;
   if(Mode->GetInnSpill(SettlementId,CleanupTarget,bDrinkSpill)
      &&FVector::DistSquared2D(CleanupTarget,AuthoredHomeLocation)<=FMath::Square(900.0)
      &&FMath::Abs(CleanupTarget.Z-AuthoredHomeLocation.Z)<=100.0
      &&Mode->ClaimInnSpill(SettlementId,this)){
    if(Mode->BeginInnSpillCleanup(SettlementId,this)){
     LivingIntent=TEXT("Cleaning a Spill");
     const FName CleaningCue(TEXT("Inn.CleanSpill"));
     // Only switch presentation once on arrival; optional authored montage.
     if(LastStaffPresentationCue!=CleaningCue)LastStaffPresentationCue=CleaningCue;
     UpdateActivityPose(true,true);
     if(IsActorBeingDestroyed())return;
     if(Mode->CleanInnSpill(SettlementId,this)){
      UMoonfallSfxSubsystem::Emit(this,FName(TEXT("InnClean")),GetActorLocation());
      if(GetNetMode()!=NM_DedicatedServer)OnInnSpillCleaned(bDrinkSpill);
     }
     return;
    }
    bCleanup=true;
    LivingIntent=TEXT("Approaching a Spill");
   }
  }
 }
 if(IsActorBeingDestroyed())return;
 const bool bPauseNearHero=bGuestCheckingIn?false:(bVisiting||bReturningFromInn||bCleanup)?
    (bSameFloorAsHero&&FVector::DistSquared2D(HeroLocation,GetActorLocation())<FMath::Square(180.0)):bNearHero;
 if (MoonfallLivingSimulation::PauseResidentMotion(
      bInConversation,bPauseNearHero,bSheltering||bRegionalHome,bHoldPost||bRegionalWatch) && !bGuide){UpdateActivityPose(true,false);return;}
 float Side=(bSheltering || bHoldPost || bRoutineHome)?0.f:(Shift==0?-65.f:(Shift==1?65.f:0.f));
 float Front=(bSheltering || bHoldPost || bRoutineHome)?0.f:(Shift==2?45.f:(Shift==3?-45.f:0.f));
 if(bRegionalHome||bRegionalWatch){Side=0.f;Front=0.f;}
 // Regional watch distributes defenders around authored homes. Reports may
 // redirect a sector, but never send a guard to the incident itself.
 if (bGuard && bUsePersonalityRoutines && (bReviewingCombatReport||bRegionalWatch||bRegimeWatch) && !bHoldPost
     && !bSheltering && !bInConversation && !bHoldCompanion && !bNearHero && !MoonfallLivingSimulation::Severe(Weather)) {
  const FVector Direction=GuardReport.Location-AuthoredHomeLocation;
  using MoonfallWorldPolicy::WatchPoint;
  auto Watch=MoonfallWorldPolicy::GuardWatchPoint(Direction.X,Direction.Y,GuardReport.Confidence,bReviewingCombatReport);
  if((bRegionalWatch||bRegimeWatch)&&Watch==WatchPoint::Unchanged)
   Watch=MoonfallWorldPolicy::RegionalWatchSector(GetTypeHash(ResidentId));
  switch (Watch) {
   case WatchPoint::West: Side=-65.f; Front=0.f; break;
   case WatchPoint::East: Side=65.f; Front=0.f; break;
   case WatchPoint::North: Side=0.f; Front=45.f; break;
   case WatchPoint::South: Side=0.f; Front=-45.f; break;
   default: break;
  }
 }
 FVector Target=AuthoredHomeLocation+FVector(Side,Front,0.f);
 if(bVisiting)Target=*InnGatheringPoint;
 else if(bReturningFromInn||bGuest)Target=AuthoredHomeLocation;
 if(bGuestCheckingIn)Target=GuestArrivalTarget;
 if(bCleanup)Target=CleanupTarget;
 // A verified incident can redirect a guard within the established home
 // patrol envelope, never toward the player's live position.
 if(bInvestigatingCrime&&!bHoldPost&&!bSheltering&&!bNearHero
     &&!MoonfallLivingSimulation::Severe(Weather)){
  FVector Direction=CrimeEvidence.Location-AuthoredHomeLocation;Direction.Z=0.f;
  Target=AuthoredHomeLocation+Direction.GetClampedToMaxSize2D(65.f);
 }
 if(bGuide){
  FVector Direction=HeroLocation-AuthoredHomeLocation;Direction.Z=0.f;
  const double Distance=Direction.Size2D();
  Target=AuthoredHomeLocation+Direction.GetSafeNormal2D()*FMath::Clamp(Distance-240.0,0.0,180.0);
  LivingIntent=TEXT("Guiding Nearby");
 }
 FVector Step=Target-GetActorLocation();
 Step.Z=0.f;
 if (Step.SizeSquared2D() > FMath::Square(1.f)){
  const float RoutineStep=MoonfallLivingSimulation::RegionalRoutineStepLimit(Regional);
  const FVector SafeStep=Step.GetClampedToMaxSize2D(RoutineStep);
  const FVector AnimationBefore=GetActorLocation();
  FVector Move=SafeStep;
  if(bUsePersonalityRoutines||bSheltering||bHoldPost||bRoutineHome||bMaid||bCook||bInnkeeper||bVisiting||bReturningFromInn||bGuest||bGuide||bRegionalHome||bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork||bReviewingCombatReport||bInvestigatingCrime||(bGuard&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)>FMath::Square(65.0))){
   // Validate the exact movement step for all regional responses and guidance.
   const FVector Start=GetActorLocation();
   const FVector End=Start+SafeStep;
   FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallLocalGuide),false,this);
   FHitResult Hit;
   if(GetWorld()->LineTraceSingleByChannel(Hit,Start+FVector(0,0,55),End+FVector(0,0,55),ECC_Visibility,Params)){UpdateActivityPose(true,false,true);return;}
   if(!GetWorld()->LineTraceSingleByChannel(Hit,End+FVector(0,0,120),End-FVector(0,0,120),ECC_Visibility,Params)
       ||Hit.ImpactPoint.ContainsNaN()||Hit.ImpactNormal.ContainsNaN()||Hit.ImpactNormal.Z<0.7){UpdateActivityPose(true,false,true);return;}
   FHitResult ExistingGround;
   if(!GetWorld()->LineTraceSingleByChannel(ExistingGround,Start+FVector(0,0,120),Start-FVector(0,0,120),ECC_Visibility,Params)
       ||ExistingGround.ImpactPoint.ContainsNaN()||ExistingGround.ImpactNormal.ContainsNaN()
       ||ExistingGround.ImpactNormal.Z<0.7
       ||FMath::Abs(Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z)>10.0){UpdateActivityPose(true,false,true);return;}
   // Maintain authored ground clearance instead of sliding horizontally through slopes.
   Move.Z=Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z;
  }
  // Release only the activity-owned montage before a validated travel step.
  RefreshActivityPresentation(NAME_None,Now);
  if(!IsValid(this)||IsActorBeingDestroyed())return;
  AddActorWorldOffset(Move,true);
  if(!IsValid(this)||IsActorBeingDestroyed())return;
  const FVector ActualMove=GetActorLocation()-AnimationBefore;
  // Turn only after real displacement, preserving stationary staff poses.
  if(bUsePersonalityRoutines&&!ActualMove.ContainsNaN()&&ActualMove.SizeSquared2D()>1.0){
   FRotator Facing=GetActorRotation();
   const float CurrentYaw=static_cast<float>(Facing.Yaw),DesiredYaw=static_cast<float>(ActualMove.Rotation().Yaw);
   if(!Facing.ContainsNaN()&&FMath::IsFinite(CurrentYaw)&&FMath::IsFinite(DesiredYaw)){
    Facing.Yaw=FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f);
    SetActorRotation(Facing);
   }
  }
  if(!IsValid(this)||IsActorBeingDestroyed())return;
  if(IsValid(CharacterRig)&&CharacterRig->bRigAvailable){
   CharacterRig->RecordAnimationStep(AnimationBefore,Now,.4);
  }
  // Resolve the pose from actual swept movement; alert and dialogue still win.
  const bool bMoved=!ActualMove.ContainsNaN()&&ActualMove.SizeSquared2D()>1.0;
  UpdateActivityPose(!bMoved,false,true);
 }else{
  // Arrived: only now start stationary work, rest or social presentation.
  UpdateActivityPose(true,false);
 }
}
int32 AMoonfallWorldNPC::GetBondWithHero(const AMoonfallHeroPawn* Hero) const {
 return IsValid(Hero) ? Hero->GetResidentBond(ResidentId) : 0;
}
bool AMoonfallWorldNPC::RewardResidentTrust(AMoonfallHeroPawn* Hero, int32 Points) {
 if (!IsValid(Hero) || ResidentId.IsNone() || Points <= 0 || Points > 10
     || !CanHeroInteract(Hero)) return false;
 // One introductory favor per resident; further bond progression belongs
 // to verified quest milestones, not an endlessly reusable conversation key.
 if (Hero->GetResidentBond(ResidentId) != 0) return false;
 return Hero->ChangeResidentBond(ResidentId, Points);
}
int32 AMoonfallWorldNPC::GetContractSalvageCost() const {
 if (bAmbientVisitor) return 0;
 return ResidentId == FName(TEXT("CrossroadsGuide")) ? 10
   : 10 + (MoonfallRaces::Validated(RaceId) % 4) * 5;
}
bool AMoonfallWorldNPC::CanHeroInteract(const AMoonfallHeroPawn* Hero) const {
 // Match the HUD and dialogue Tick: invalid range/health must not open a
 // hidden conversation, and only actors in the same live world may interact.
 if (bResidentDefeated || !IsValid(Hero) || !GetWorld() || Hero->GetWorld()!=GetWorld()
     || IsActorBeingDestroyed() || Hero->IsActorBeingDestroyed()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->bInventoryOpen || Hero->bOptionsOpen || Hero->bAtlasOpen
     || Hero->bTalentWebOpen || !FMath::IsFinite(InteractRange)) return false;
 if(Hero->IsResidentDeathRecorded(this))return false;
 const FVector From = Hero->GetActorLocation();
 const FVector To = GetActorLocation();
 const float Range = FMath::Clamp(InteractRange, 50.f, 400.f);
 if (From.ContainsNaN() || To.ContainsNaN()
     || FVector::DistSquared(From, To) > FMath::Square(Range)) return false;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallNPCTalk), false);
 Params.AddIgnoredActor(Hero);
 FHitResult Hit;
 const bool bHit = GetWorld()->LineTraceSingleByChannel(
     Hit, From + FVector(0,0,55), To + FVector(0,0,55), ECC_Visibility, Params);
 return !bHit || Hit.GetActor() == this;
}
FString AMoonfallWorldNPC::GetRaceName() const { return FString(MoonfallRaces::Name(RaceId)); }
void AMoonfallWorldNPC::RecordAmbientSocialReaction(FName Reaction,double DurationSeconds){
 if(!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(DurationSeconds))return;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now))return;
 // Ordinary greetings should not erase a stronger, still-active reaction.
 if(Now<AmbientSocialReactionUntil){
  const FTCHARToUTF8 Previous(*AmbientSocialReaction.ToString()),Incoming(*Reaction.ToString());
  if(MoonfallWorldPolicy::AmbientReactionPriority(Incoming.Get())<MoonfallWorldPolicy::AmbientReactionPriority(Previous.Get()))return;
 }
 AmbientSocialReaction=Reaction;
 AmbientSocialReactionUntil=Now+FMath::Clamp(DurationSeconds,0.0,30.0);
}
FName AMoonfallWorldNPC::GetAmbientSocialReaction() const {
 if(!GetWorld()||IsActorBeingDestroyed())return NAME_None;
 const double Now=GetWorld()->GetTimeSeconds();
 return FMath::IsFinite(Now)&&Now<AmbientSocialReactionUntil?AmbientSocialReaction:NAME_None;
}
FMoonfallResidentExpressionSample AMoonfallWorldNPC::GetResidentExpressionSample(const AMoonfallHeroPawn* Hero) const {
 FMoonfallResidentExpressionSample Sample;
 if(!IsInGameThread()||!GetWorld()||IsActorBeingDestroyed()||bResidentDefeated||bCompanionDowned
    ||GetNetMode()==NM_DedicatedServer||!IsValid(CharacterRig)||!CharacterRig->bRigAvailable
    ||CharacterRig->VisualTier==EMoonfallRigVisualTier::Minimal)return Sample;
 using State=EMoonfallAnimationState;
 const State Pose=CharacterRig->AnimationState;
 if(Pose!=State::Idle&&Pose!=State::Social&&Pose!=State::Work&&Pose!=State::Alert)return Sample;
 if(Pose!=State::Alert&&CharacterRig->GetRigMotionSample().bMoving)return Sample;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.0)return Sample;
 const bool bFocused=IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->GetWorld()==GetWorld()
     &&Hero->bResidentContextOpen&&Hero->FocusedResident.Get()==this&&Pose==State::Social;
 const char* Mood="Calm";
 if(bFocused)switch(LastConversationMood){
  case EMoonfallNpcMood::Uneasy:Mood="Uneasy";break;
  case EMoonfallNpcMood::Afraid:Mood="Afraid";break;
  case EMoonfallNpcMood::Vigilant:Mood="Vigilant";break;
  case EMoonfallNpcMood::Wary:Mood="Wary";break;
  case EMoonfallNpcMood::Resentful:Mood="Resentful";break;
  case EMoonfallNpcMood::Warm:Mood="Warm";break;
  case EMoonfallNpcMood::Loyal:Mood="Loyal";break;
  case EMoonfallNpcMood::Hateful:Mood="Hateful";break;
  default:break;
 }
 const FName Reaction=GetAmbientSocialReaction();
 const FTCHARToUTF8 ReactionText(*Reaction.ToString());
 const bool bAlert=Pose==State::Alert;
 const auto Signal=MoonfallWorldPolicy::ResidentExpression(ReactionText.Get(),Mood,bAlert);
 // Transient reactions decay during the last two seconds; explicit focused
 // dialogue and emergency poses keep their existing mood until they end.
 const float Fade=bAlert||bFocused?1.f:MoonfallWorldPolicy::ExpressionFade(AmbientSocialReactionUntil-Now);
 Sample.Weight=Signal.Weight*Fade;
 if(Sample.Weight>0.f){
  Sample.Face=FName(UTF8_TO_TCHAR(Signal.Face));
  Sample.Body=FName(UTF8_TO_TCHAR(Signal.Body));
 }
 return Sample;
}
bool AMoonfallWorldNPC::IsAffectionReady() const {
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||bResidentDefeated||bAmbientVisitor||ResidentId.IsNone())return false;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.0)return false;
 const auto Weather=MoonfallLivingSimulation::WeatherFor(MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X),
      MoonfallLivingSimulation::Phase(Now,360.f));
 return Now-LastAffectionAt>=12.0&&!MoonfallLivingSimulation::Severe(Weather)
     &&GetLocalRegionalDanger()<65
     &&MoonfallLivingSimulation::ReactionFor(MoonfallLivingSimulation::ERole::Citizen,Now-LastDangerAt)==MoonfallLivingSimulation::EAlertReaction::Normal;
}
void AMoonfallWorldNPC::RecordAffectionCooldown(){
 if(GetWorld())LastAffectionAt=GetWorld()->GetTimeSeconds();
}
FString AMoonfallWorldNPC::RequestHeroAffection(AMoonfallHeroPawn* Hero,int32 Choice){
 if(!IsAffectionReady()||!CanHeroInteract(Hero)||Hero->IsRecentlyInCombatForAmbientAI()
     ||FVector::DistSquared(Hero->GetActorLocation(),GetActorLocation())>FMath::Square(160.0))
  return TEXT("Not right now. Give me a little space.");
 using namespace MoonfallWorldPolicy;
 const auto Gesture=AffectionForChoice(Choice);
 if(Gesture==AffectionGesture::None)return FString();
 const auto Mood=GetEmotionalState(Hero);
 const bool bComfortable=Mood==EMoonfallNpcMood::Calm||Mood==EMoonfallNpcMood::Warm||Mood==EMoonfallNpcMood::Loyal;
 const int32 Stage=Hero->GetCourtshipStage(ResidentId);
 const bool bRomantic=bAdultRomanticCharacter&&bOpenToHeroRomance&&RomanticPartnerId.IsNone()&&Stage>=2;
 if(!CanAcceptAffection(Gesture,EffectiveAffectionTrust(CourtshipTrust(Stage,GetBondWithHero(Hero)),Hero->GetResidentGrievance(ResidentId)),bAcceptFriendlyAffection,bRomantic,
      bComfortable&&Hero->GetFactionReputation(FactionId)>=0))
  return TEXT("I would rather not right now.");
 RecordAffectionCooldown();
 PresentAffection(Hero,FName(UTF8_TO_TCHAR(AffectionName(Gesture))));
 switch(Gesture){
 case AffectionGesture::Hug:return TEXT("They accept your hug.");
 case AffectionGesture::Kiss:return TEXT("They accept your kiss.");
 case AffectionGesture::HoldHands:return TEXT("They agree to hold your hand.");
 case AffectionGesture::CheekKiss:return TEXT("They accept a kiss on the cheek.");
 case AffectionGesture::HighFive:return TEXT("They return your high five.");
 case AffectionGesture::Handclasp:return TEXT("They clasp your hand.");
 case AffectionGesture::Wave:return TEXT("They wave back.");
 case AffectionGesture::Cuddle:return TEXT("They agree to cuddle with you.");
 default:return FString();
 }
}
void AMoonfallWorldNPC::PresentAffection(AActor* Other,FName Gesture){
 if(!IsValid(Other)||Other==this||Other->GetWorld()!=GetWorld()||Gesture.IsNone()||IsActorBeingDestroyed()||GetNetMode()==NM_DedicatedServer)return;
 const FName Cue(*FString::Printf(TEXT("Social.%s"),*Gesture.ToString()));
 // Only authored, compatible cosmetic montages; never interrupt combat or use root motion.
 auto* OtherRig=Other->FindComponentByClass<UMoonfallActorRigComponent>();
 if(IsValid(CharacterRig)&&CharacterRig->HasPresentationCue(Cue)
     &&IsValid(OtherRig)&&OtherRig->HasPresentationCue(Cue)){
  if(CharacterRig->PlayPresentationCue(Cue)){
   if(!IsValid(Other)||Other->IsActorBeingDestroyed()||!IsValid(OtherRig)||!OtherRig->PlayPresentationCue(Cue)){
    if(IsValid(CharacterRig))CharacterRig->StopPresentationCue(Cue);
   }
  }
 }
 if(!IsActorBeingDestroyed()&&IsValid(Other)&&!Other->IsActorBeingDestroyed()){
  UMoonfallSfxSubsystem::Emit(this,FName(TEXT("NpcSocial")),GetActorLocation());
  OnAffectionGesture(Other,Gesture);
 }
}
FString AMoonfallWorldNPC::GetSocialTemperament() const {
 if(ResidentId.IsNone())return TEXT("Balanced");
 const FTCHARToUTF8 StableId(*ResidentId.ToString());
 const auto Profile=MoonfallWorldPolicy::PersonalityFor(MoonfallWorldPolicy::ResidentPersonalitySeed(StableId.Get()));
 return UTF8_TO_TCHAR(MoonfallWorldPolicy::TemperamentName(Profile.Kind));
}
FName AMoonfallWorldNPC::GetInnCommunityEvent() const {
 if(!GetWorld()||IsActorBeingDestroyed()||bAmbientVisitor||CurrentInnCommunityEvent.IsNone()
     ||(LivingIntent!=TEXT("Drinking at Inn")&&LivingIntent!=TEXT("Socializing at Inn"))
     ||GetLocalRegionalDanger()>=65)return NAME_None;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0)return NAME_None;
 const float Hour=FMath::Fmod(FMath::Fmod(Now,720.f)/30.f+6.f,24.f);
 const auto Weather=MoonfallLivingSimulation::WeatherFor(MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X),
     MoonfallLivingSimulation::Phase(Now,360.f));
 if(MoonfallLivingSimulation::Severe(Weather)||
    MoonfallLivingSimulation::ReactionFor(MoonfallLivingSimulation::ERole::Citizen,Now-LastDangerAt)!=MoonfallLivingSimulation::EAlertReaction::Normal)return NAME_None;
 const FTCHARToUTF8 StableSettlement(*SettlementId.ToString());
 const auto Event=MoonfallInnkeeper::EventFor(Hour,MoonfallWorldPolicy::ResidentPersonalitySeed(StableSettlement.Get()),
     static_cast<unsigned>(FMath::FloorToInt64(Now/720.f)),true);
 const char* Name=MoonfallInnkeeper::EventName(Event);
 return Name&&CurrentInnCommunityEvent==FName(UTF8_TO_TCHAR(Name))?CurrentInnCommunityEvent:NAME_None;
}
FName AMoonfallWorldNPC::GetInnkeeperScheduledEvent() const {
 if(!GetWorld()||IsActorBeingDestroyed()||bAmbientVisitor||!bUsePersonalityRoutines
     ||SettlementId.IsNone()||SocialRole!=FName(TEXT("Innkeeper")))return NAME_None;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0)return NAME_None;
 const float Hour=FMath::Fmod(FMath::Fmod(Now,720.f)/30.f+6.f,24.f);
 const auto Weather=MoonfallLivingSimulation::WeatherFor(MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X),
      MoonfallLivingSimulation::Phase(Now,360.f));
 const bool bSafe=!MoonfallLivingSimulation::Severe(Weather)&&GetLocalRegionalDanger()<65
      &&MoonfallLivingSimulation::ReactionFor(MoonfallLivingSimulation::ERole::Citizen,Now-LastDangerAt)==MoonfallLivingSimulation::EAlertReaction::Normal;
 const FTCHARToUTF8 StableSettlement(*SettlementId.ToString());
 const auto Event=MoonfallInnkeeper::EventFor(Hour,MoonfallWorldPolicy::ResidentPersonalitySeed(StableSettlement.Get()),
      static_cast<unsigned>(FMath::FloorToInt64(Now/720.f)),bSafe);
 if(const char* Name=MoonfallInnkeeper::EventName(Event))return FName(UTF8_TO_TCHAR(Name));
 return NAME_None;
}
FString AMoonfallWorldNPC::GetInnRegionalTradition() const {
 FName Name=GetInnCommunityEvent();
 if(Name.IsNone())Name=GetInnkeeperScheduledEvent();
 if(Name.IsNone()||AuthoredHomeLocation.ContainsNaN()||SettlementId==FName(TEXT("Firstlight")))return FString();
 const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X);
 using namespace MoonfallInnkeeper;
 for(int32 Index=1;Index<=4;++Index){
  const auto Event=static_cast<CommunityEvent>(Index);
  if(Name==FName(UTF8_TO_TCHAR(EventName(Event)))){
   if(const char* Tradition=RegionalTradition(Region,Event))return UTF8_TO_TCHAR(Tradition);
   break;
  }
 }
 return FString();
}
FName AMoonfallWorldNPC::GetInnEntertainmentRole() const {
 return GetInnCommunityEvent().IsNone()?NAME_None:CurrentInnEntertainmentRole;
}
FString AMoonfallWorldNPC::GetPersonalInterest() const {
 if(ResidentId.IsNone()||bAmbientVisitor||!bUsePersonalityRoutines)return FString();
 const FTCHARToUTF8 Id(*ResidentId.ToString());
 return UTF8_TO_TCHAR(MoonfallWorldPolicy::InterestFor(MoonfallWorldPolicy::ResidentPersonalitySeed(Id.Get())).Name);
}
FString AMoonfallWorldNPC::GetPersonalAspiration() const {
 if(ResidentId.IsNone()||bAmbientVisitor||!bUsePersonalityRoutines)return FString();
 const FTCHARToUTF8 Id(*ResidentId.ToString());
 const auto Seed=MoonfallWorldPolicy::ResidentPersonalitySeed(Id.Get());
 return FString(UTF8_TO_TCHAR(MoonfallWorldPolicy::InterestFor(Seed).Aspiration))
     +TEXT(" ")+UTF8_TO_TCHAR(MoonfallWorldPolicy::AmbitionFor(Seed).Dialogue);
}
FString AMoonfallWorldNPC::GetCurrentActivity() const {
 if(bResidentDefeated)return TEXT("Defeated");
 if(bAmbientVisitor&&ActorHasTag(FName(TEXT("MoonfallTravelingBard")))&&!LivingIntent.IsEmpty())return LivingIntent;
 // Weather-aware daily shifts: queried on demand, never on an NPC Tick.
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():0.f;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X);
 const auto Weather=MoonfallLivingSimulation::WeatherFor(
     Region,MoonfallLivingSimulation::Phase(Now,360.f));
 using ERole=MoonfallLivingSimulation::ERole;
 ERole Role=ERole::Citizen;
 if (SocialRole==FName(TEXT("Guard"))) Role=ERole::Guard;
 else if (IsMerchantServiceRole(SocialRole)) Role=ERole::Merchant;
 else if (SocialRole==FName(TEXT("Scout"))) Role=ERole::Scout;
 else if (SocialRole==FName(TEXT("Scholar"))) Role=ERole::Scholar;
 else if (SocialRole==FName(TEXT("Tinker"))) Role=ERole::Tinker;
 else if (SocialRole==FName(TEXT("Elder"))) Role=ERole::Elder;
 const int Shift=MoonfallLivingSimulation::Phase(Now,180.f)
      + static_cast<int>(GetTypeHash(ResidentId)%4u);
 const auto Alert=MoonfallLivingSimulation::ReactionFor(Role,Now-LastDangerAt);
 if(bEatingMeal&&!bResidentDefeated&&Nutrition.Last>=0.f&&Now-Nutrition.Last<=15.f&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal&&!MoonfallLivingSimulation::Severe(Weather))return TEXT("Meal Break");
 if(bDrinking&&!bResidentDefeated&&Hydration.Last>=0.f&&Now-Hydration.Last<=15.f&&Alert==MoonfallLivingSimulation::EAlertReaction::Normal&&!MoonfallLivingSimulation::Severe(Weather))return TEXT("Drink Break");
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&SocialRole==FName(TEXT("Maid"))
    &&Alert==MoonfallLivingSimulation::EAlertReaction::Normal
    &&!MoonfallLivingSimulation::Severe(Weather)&&GetLocalRegionalDanger()<65
    &&(LivingIntent==TEXT("Cleaning a Spill")||LivingIntent==TEXT("Approaching a Spill"))){
  if(const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr){
   FVector SpillPosition;bool bDrinkSpill=false;
   if(Mode->HasInnSpillClaim(SettlementId,this)&&Mode->GetInnSpill(SettlementId,SpillPosition,bDrinkSpill))return LivingIntent;
  }
 }
 const bool bFreshInnRoutine=GetWorld()&&!bResidentDefeated&&!bAmbientVisitor&&bUsePersonalityRoutines
    &&LastInnRoutineAt>=0.f&&Now>=LastInnRoutineAt&&Now-LastInnRoutineAt<=MoonfallInn::MaxCookPulseGap
    &&Alert==MoonfallLivingSimulation::EAlertReaction::Normal&&!MoonfallLivingSimulation::Severe(Weather)
    &&GetLocalRegionalDanger()<65;
 if(bFreshInnRoutine){
  if(SocialRole==FName(TEXT("Cook"))){
   const auto* Pantry=PantryPrepOwner.Get();
   if(LivingIntent==TEXT("Preparing Pantry Supplies")&&IsValid(Pantry)&&Pantry->GetInnCookPrepRemaining(Now)>=0.f)return LivingIntent;
   if(LivingIntent==TEXT("Pantry Batch Ready"))return LivingIntent;
  }
  if(SocialRole==FName(TEXT("Maid"))&&(LivingIntent==TEXT("Preparing Tables for Restock")||LivingIntent==TEXT("Setting Tables for Incoming Batch")))return LivingIntent;
  if(IsInnkeeper()&&GetInnPortions(Now)==0){
   if(GetInnCookPrepRemaining(Now)>=0.f)return TEXT("Coordinating Kitchen Restock");
   if(LivingIntent==TEXT("Restocking Pantry")||LivingIntent==TEXT("Coordinating Kitchen Restock"))return TEXT("Restocking Pantry");
  }
 }
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&SocialRole==FName(TEXT("Maid")))
  return MaidActivity(Now,GetTypeHash(ResidentId),Alert!=MoonfallLivingSimulation::EAlertReaction::Normal,
      MoonfallLivingSimulation::Severe(Weather),GetLocalRegionalDanger());
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&SocialRole==FName(TEXT("Cook")))
  return CookActivity(Now,Alert!=MoonfallLivingSimulation::EAlertReaction::Normal,
      MoonfallLivingSimulation::Severe(Weather),GetLocalRegionalDanger());
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&SocialRole==FName(TEXT("Innkeeper")))
  {const FString Duty=InnActivity(Now,Alert!=MoonfallLivingSimulation::EAlertReaction::Normal,
      MoonfallLivingSimulation::Severe(Weather),GetLocalRegionalDanger());
   return Duty==TEXT("Welcoming Guests")&&GetInnPortions(Now)<=0?FString(TEXT("Restocking Pantry")):Duty;}
 if(Role==ERole::Scout&&(LivingIntent==TEXT("Following")||LivingIntent==TEXT("Holding Position")||LivingIntent==TEXT("Passive")||LivingIntent==TEXT("Returning Home")||LivingIntent==TEXT("Moving to order")||LivingIntent==TEXT("Intercepting")||LivingIntent==TEXT("Flanking")||LivingIntent==TEXT("Withdrawing")||LivingIntent==TEXT("Downed")))return LivingIntent;
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&Role==ERole::Guard){
  if(LivingIntent==TEXT("Pursuing Suspect")||LivingIntent==TEXT("Confronting Suspect")){
   const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
   if(Mode&&Mode->HasGuardPursuitEvidence(this))return LivingIntent;
  }
  if(const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr){
   FMoonfallWorldRumor Evidence;
   if(Society->GetGuardCrimeEvidence(ResidentId,AuthoredHomeLocation,Evidence))return TEXT("Investigating Crime");
  }
 }
 if(Alert==MoonfallLivingSimulation::EAlertReaction::HoldPost) return TEXT("On Alert");
 if(Alert==MoonfallLivingSimulation::EAlertReaction::SeekShelter) return TEXT("Seeking Shelter");
 const bool bRegionalIntent=LivingIntent==TEXT("Regional Watch")||
     LivingIntent==TEXT("Staying Near Home")||LivingIntent==TEXT("Cautious Work");
 const auto Regional=MoonfallLivingSimulation::RegionalRoutine(Role,GetLocalRegionalDanger(),
     !MoonfallLivingSimulation::Severe(Weather));
 if(bRegionalIntent&&Regional!=MoonfallLivingSimulation::ERegionalRoutine::Normal)return LivingIntent;
 // Only ordinary residents expose the new activity in the existing HUD.
 // Fresh danger/weather and authored specialist roles take precedence.
 if (!bAmbientVisitor && bUsePersonalityRoutines && Role==ERole::Guard && bReviewingCombatReport) {
  if (const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr) {
   FMoonfallWorldRumor Report;
   if (Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),Report)) return TEXT("Reviewing Reports");
  }
 }
 if (!bAmbientVisitor&&bUsePersonalityRoutines&&Role==ERole::Guard
     &&LivingIntent==TEXT("Overseer Watch")
     &&MoonfallLivingSimulation::RegimeGuardWatch(CachedChronicleRegime,GetLocalRegionalDanger(),
       !MoonfallLivingSimulation::Severe(Weather)))return LivingIntent;
 if (!bAmbientVisitor && bUsePersonalityRoutines && Role==ERole::Scout
     && !MoonfallLivingSimulation::Severe(Weather) && (LivingIntent==TEXT("Guiding Nearby")||LivingIntent==TEXT("Holding Position"))) return LivingIntent;
 const bool bInnVisitIntent=LivingIntent==TEXT("Visiting Inn")||LivingIntent==TEXT("Eating at Inn")||LivingIntent==TEXT("Drinking at Inn")
       ||LivingIntent==TEXT("Socializing at Inn")||LivingIntent==TEXT("Returning from Inn")
       ||LivingIntent==TEXT("Waiting for Inn Supplies")||LivingIntent==TEXT("Waiting for Inn Service")
       ||LivingIntent==TEXT("Waiting for Batch to Finish")||LivingIntent==TEXT("Waiting for Inn Restock")
       ||LivingIntent==TEXT("Inn Service Delayed")||LivingIntent==TEXT("Relaxing after Inn Meal")
       ||LivingIntent==TEXT("Socializing after Inn Drink")||LivingIntent==TEXT("Resting in Lodging")||LivingIntent==TEXT("Relaxing near the Inn")
       ||LivingIntent==TEXT("Changing for Bed")||LivingIntent==TEXT("Relaxing before Sleep")||LivingIntent==TEXT("Checking In at Inn")
       ||LivingIntent==TEXT("Walking to Inn Reception")||LivingIntent==TEXT("Approaching Inn Entrance");
 if(bInnVisitIntent&&bFreshInnRoutine&&MoonfallLivingSimulation::RegionalAllowsSocial(GetLocalRegionalDanger())){
  if(LivingIntent==TEXT("Eating at Inn")&&!MoonfallInnkeeper::ServingPresentationActive(MoonfallInnkeeper::PatronActivity::Meal,Now,LastInnServingAt))return TEXT("Relaxing after Inn Meal");
  if(LivingIntent==TEXT("Drinking at Inn")&&!MoonfallInnkeeper::ServingPresentationActive(MoonfallInnkeeper::PatronActivity::Drink,Now,LastInnServingAt))return TEXT("Socializing after Inn Drink");
  return LivingIntent;
 }
 if (!bAmbientVisitor && bUsePersonalityRoutines && Role==ERole::Citizen
     && !MoonfallLivingSimulation::Severe(Weather) && !LivingIntent.IsEmpty() && !bRegionalIntent && !bInnVisitIntent)
  return LivingIntent;
 switch(MoonfallLivingSimulation::ActivityFor(Role,Shift,Weather)) {
 case MoonfallLivingSimulation::EActivity::Patrol:return TEXT("Patrolling");
 case MoonfallLivingSimulation::EActivity::Travel:return TEXT("Traveling");
 case MoonfallLivingSimulation::EActivity::Rest:return TEXT("Resting");
 case MoonfallLivingSimulation::EActivity::Shelter:return TEXT("Sheltering");
 case MoonfallLivingSimulation::EActivity::Work:
  return Role==ERole::Merchant?TEXT("Trading"):
     (Role==ERole::Guard?TEXT("Watching"):
     (Role==ERole::Scout?TEXT("Reporting"):
     (Role==ERole::Scholar?TEXT("Studying"):TEXT("Working"))));
 }
 return TEXT("Working");
}
bool AMoonfallWorldNPC::SharesRaceWith(const AMoonfallHeroPawn* Hero) const {
 return IsValid(Hero) && Hero->bRaceChosen
    && Hero->RaceId == MoonfallRaces::Validated(RaceId);
}
FString AMoonfallWorldNPC::GetSocialDisposition(const AMoonfallHeroPawn* Hero) const {
 const int32 Reputation = IsValid(Hero) ? Hero->GetFactionReputation(FactionId) : 0;
 if (Reputation <= -50) return TEXT("Hostile");
 if (Reputation <= -15) return TEXT("Wary");
 if (Reputation >= 50) return TEXT("Trusted");
 if (Reputation >= 15) return TEXT("Friendly");
 return TEXT("Neutral");
}
EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(const AMoonfallHeroPawn* Hero) const {
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 const bool bDanger=FMath::IsFinite(Now)&&Now>=LastDangerAt&&Now-LastDangerAt<85.f;
 bool bReport=false;
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&GetWorld()){
  if(const auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>()){
   FMoonfallWorldRumor Report;
   bReport=Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),Report);
  }
 }
 const bool bGuard=SocialRole==FName(TEXT("Guard"));
 const auto SocialMood=MoonfallWorldPolicy::ResolveMood(GetBondWithHero(Hero),
     IsValid(Hero)?Hero->GetFactionReputation(FactionId):0,bDanger,bReport,bGuard);
 const auto Memory=IsValid(Hero)&&!bAmbientVisitor&&Hero->GetWorld()==GetWorld()
     ?MoonfallWorldPolicy::ResolveResidentMemory(Hero->GetResidentDialogueOutcome(ResidentId),Hero->HasResidentContractMemory(ResidentId))
     :MoonfallWorldPolicy::ResidentMemory::None;
 const auto BaseMood=MoonfallWorldPolicy::ApplyResidentMemoryMood(SocialMood,Memory);
 auto ResolvedMood=MoonfallWorldPolicy::ApplyMoralityMood(BaseMood,
     IsValid(Hero)?Hero->GetMoralityAlignment():0,bGuard);
 using MoonfallWorldPolicy::Mood;
 if(IsValid(Hero)&&!bAmbientVisitor&&Hero->GetWorld()==GetWorld()&&ResolvedMood!=Mood::Afraid&&ResolvedMood!=Mood::Vigilant){
  using namespace MoonfallWorldPolicy;
  const auto Feeling=FeelingFor(Hero->GetResidentGrievance(ResidentId),GetBondWithHero(Hero),Hero->GetFactionReputation(FactionId));
  if(Feeling==PersonalFeeling::Hateful)return EMoonfallNpcMood::Hateful;
  if(Feeling==PersonalFeeling::Resentful)ResolvedMood=Mood::Resentful;
  else if(Hero->GetResidentGrievance(ResidentId)>0&&ResolvedMood!=Mood::Resentful)ResolvedMood=Mood::Wary;
 }
 // The historical regime colors only otherwise calm reactions. Current
 // danger, reputation, memory, trust and alignment retain precedence.
 if(ResolvedMood==Mood::Calm&&IsValid(Hero)&&Hero->GetWorld()==GetWorld()
    &&!bAmbientVisitor&&bUsePersonalityRoutines&&!SettlementId.IsNone()
    &&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
    &&MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))){
  if(Hero->RecordedChronicleEnding==static_cast<int32>(MoonfallChronicle::Ending::Dawn))
   ResolvedMood=Mood::Warm;
  else if(Hero->RecordedChronicleEnding==static_cast<int32>(MoonfallChronicle::Ending::Dominion))
   ResolvedMood=bGuard?Mood::Vigilant:Mood::Wary;
 }
 switch(ResolvedMood){
  case Mood::Uneasy:return EMoonfallNpcMood::Uneasy;
  case Mood::Afraid:return EMoonfallNpcMood::Afraid;
  case Mood::Vigilant:return EMoonfallNpcMood::Vigilant;
  case Mood::Wary:return EMoonfallNpcMood::Wary;
  case Mood::Resentful:return EMoonfallNpcMood::Resentful;
  case Mood::Warm:return EMoonfallNpcMood::Warm;
  case Mood::Loyal:return EMoonfallNpcMood::Loyal;
  default:return EMoonfallNpcMood::Calm;
 }
}
bool AMoonfallWorldNPC::TryTalk(AMoonfallHeroPawn* Hero) {
 if (!CanHeroInteract(Hero)) return false;
 // Reuse the existing accessible Talk interaction for a stationary lore marker.
 if(ActorHasTag(FName(TEXT("MoonfallDragonCluePreview")))) {
  auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  const auto* D=MoonfallDragonLairs::Design(DragonContractId);
  if(!IsValid(Preview)||!D||!HasAuthority()||Hero->bWaterSwimming)return false;
  const bool bNew=Preview->InvestigateDragon(DragonContractId);
  LastSpokenLine=FText::FromString(FString::Printf(TEXT("%s: %s%s"),UTF8_TO_TCHAR(D->Clue),UTF8_TO_TCHAR(D->Lore),
   bNew?TEXT(" [Lore recorded]"):Preview->HasDragonClue(DragonContractId)?TEXT(" [Already recorded]"):TEXT(" [Record unavailable]")));
  if(auto* Audio=GetWorld()->GetSubsystem<UMoonfallSfxSubsystem>())Audio->PlayDialogue(Hero,this,FindDialogueRecording(LastSpokenLine.ToString()));
  OnDialogueStarted(Hero,LastSpokenLine);
  return true;
 }
 if(ActorHasTag(FName(TEXT("MoonfallDragonQuestPreview")))) {
  auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  const auto* P=MoonfallDragons::Profile(DragonContractId);
  if(!IsValid(Preview)||!P||!HasAuthority()||Hero->bWaterSwimming)return false;
  const int32 State=Preview->TalkDragonQuest(DragonContractId);
  LastSpokenLine=FText::FromString(State<0?FString(TEXT("The hunt record is unavailable.")):
   State==3?FString::Printf(TEXT("%s: complete. Your trophy, %s, is recorded."),UTF8_TO_TCHAR(P->Quest),UTF8_TO_TCHAR(P->Relic)):
   State==2?FString(TEXT("You have slain the dragon. Speak to me again to report your victory.")):
   Preview->HasDragonSighting(DragonContractId)?FString::Printf(TEXT("%s: defeat %s and return."),UTF8_TO_TCHAR(P->Quest),UTF8_TO_TCHAR(P->Name)):
   FString::Printf(TEXT("%s: seek %s at %s. %s"),UTF8_TO_TCHAR(P->Quest),UTF8_TO_TCHAR(P->Name),UTF8_TO_TCHAR(P->Lair),UTF8_TO_TCHAR(MoonfallDragonLairs::Design(DragonContractId)->Lore)));
  InteractionCount=FMath::Min(InteractionCount+1,1000000);
  if(auto* Audio=GetWorld()->GetSubsystem<UMoonfallSfxSubsystem>())Audio->PlayDialogue(Hero,this,FindDialogueRecording(LastSpokenLine.ToString()));
  OnDialogueStarted(Hero,LastSpokenLine);
  return true;
 }
 if (ActorHasTag(FName(TEXT("MoonfallIslandPreview")))) {
  auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  if (!IsValid(Preview) || Hero->bWaterSwimming) return false;
  if (ResidentId==FName(TEXT("MoonwatchTrader"))) {
   LastSpokenLine=FText::FromString(FString::Printf(TEXT("Breath tonic: %d credits. Carry up to three."),Preview->GetIslandTonicPrice()));
   if(auto* Audio=GetWorld()->GetSubsystem<UMoonfallSfxSubsystem>())Audio->PlayDialogue(Hero,this,FindDialogueRecording(LastSpokenLine.ToString()));
  OnDialogueStarted(Hero,LastSpokenLine);
   return true;
  }
  const int32 Id=ResidentId==FName(TEXT("MoonwatchWarden"))?0:
      ResidentId==FName(TEXT("MoonwatchCartographer"))?1:
      ResidentId==FName(TEXT("MoonwatchKeeper"))?2:-1;
  if (Id<0) return false;
  const int32 Result=Preview->TalkIslandQuest(Id);
  const TCHAR* Objective=Id==0?TEXT("Discover both shipwrecks"):
      Id==1?TEXT("Explore both caverns"):TEXT("Recover all six grotto treasures");
  LastSpokenLine=FText::FromString(Result==2?FString(TEXT("Contract complete. Moonwatch honors your discovery.")):
      Result==3?FString(TEXT("Your discovery is recorded. Thank you.")):
      FString::Printf(TEXT("%s (%d/%d), then return and speak to me."),Objective,
       Preview->GetIslandQuestProgress(Id),MoonfallIslandQuest::Required(Id)));
  InteractionCount=FMath::Min(InteractionCount+1,1000000);
  if(auto* Audio=GetWorld()->GetSubsystem<UMoonfallSfxSubsystem>())Audio->PlayDialogue(Hero,this,FindDialogueRecording(LastSpokenLine.ToString()));
  OnDialogueStarted(Hero,LastSpokenLine);
  return true;
 }
 InteractionCount = FMath::Min(InteractionCount + 1, 1000000);
 LastConversationMood=GetEmotionalState(Hero);
 // The existing custom greeting wins; default dialogue reflects ancestry.
 const FText Spoken = Greeting.EqualTo(FText::FromString(TEXT("The road stretches on. Need directions?")))
    ? FText::FromString(MoonfallRaces::Greeting(RaceId)) : Greeting;
 // Social reaction uses a stable disposition. Negative reputation changes
 // dialogue but does not magically turn a civilian into a hostile actor.
 FText Reaction = Spoken;
 const FString Disposition = GetSocialDisposition(Hero);
 // Shared ancestry earns recognition, not free reputation or blocked quests.
 if (Disposition == TEXT("Neutral") && SharesRaceWith(Hero))
  Reaction = FText::FromString(FString::Printf(
     TEXT("A fellow %s! %s"), MoonfallRaces::Name(RaceId), *Spoken.ToString()));
 if (Disposition == TEXT("Hostile")) Reaction = FText::FromString(TEXT("You are not welcome here."));
 else if (Disposition == TEXT("Wary")) Reaction = FText::FromString(TEXT("Speak carefully, stranger."));
 else if (Disposition == TEXT("Trusted")) Reaction = FText::FromString(TEXT("Welcome back, friend of our people."));
 // Citizens provide contextual opening lines without spawning dialogue actors.
 if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && IsMerchantServiceRole(SocialRole))
  Reaction = SocialRole==FName(TEXT("Innkeeper")) && !Greeting.IsEmpty() && !Greeting.EqualTo(FText::FromString(TEXT("The road stretches on. Need directions?")))
      ? Greeting : FText::FromString(SocialRole==FName(TEXT("Innkeeper"))?TEXT("Come in, traveler. A warm meal, a drink and a place to rest await."):TEXT("Browse my wares when the market opens."));
 else if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && SocialRole == FName(TEXT("Guard")))
  Reaction = FText::FromString(TEXT("Keep the peace inside our walls."));
 // Activity is determined only when interacted with; inhabitants never spam
 // navigation or world perception. Trust/hostility overrides daily routine.
 if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && IsMerchantServiceRole(SocialRole)
     && (GetCurrentActivity() == TEXT("Resting")
         || GetCurrentActivity() == TEXT("Sheltering")))
  Reaction = FText::FromString(SocialRole==FName(TEXT("Innkeeper"))?TEXT("I am resting between shifts, but travelers are welcome."):TEXT("The stall is closed while I restock."));
 else if (!bAmbientVisitor && Disposition == TEXT("Neutral") && !SharesRaceWith(Hero) && SocialRole == FName(TEXT("Scout"))
     && (GetCurrentActivity() == TEXT("Reporting")
         || GetCurrentActivity() == TEXT("Sheltering")))
  Reaction = FText::FromString(TEXT("The roads have changed. I am reporting what I saw."));
 // Individual trust changes the greeting without changing faction rank.
 // Negative bonds can come from quest consequences, not conversation farming.
 const int32 Bond = GetBondWithHero(Hero);
 if (Disposition != TEXT("Hostile") && Bond >= 60)
  Reaction = FText::FromString(FString::Printf(
    TEXT("My trusted companion, %s stands with you."), *DisplayName.ToString()));
 else if (Disposition != TEXT("Trusted") && Bond <= -60)
  Reaction = FText::FromString(TEXT("I remember what you did. Keep your distance."));
 // Modest social warmth or personal caution changes otherwise neutral
 // greetings, but never overrides authored contracts, explicit hostility,
 // ancestry recognition or strong bond dialogue.
 if(!bAmbientVisitor && bUsePersonalityRoutines && Disposition==TEXT("Neutral")
     && !SharesRaceWith(Hero) && Bond>-60 && Bond<60 && SocialRole==FName(TEXT("Citizen"))
     && Greeting.EqualTo(FText::FromString(TEXT("The road stretches on. Need directions?")))){
  if(LastConversationMood==EMoonfallNpcMood::Warm)
   Reaction=FText::FromString(TEXT("Good to see you again. How fares the road?"));
  else if(LastConversationMood==EMoonfallNpcMood::Wary)
   Reaction=FText::FromString(TEXT("I would rather keep our distance for now."));
 }
 // Friendly faction standing is meaningful even before the trusted tier.
 // Preserve authored greetings, ancestry, strong bonds and contract priority.
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Friendly")
     &&Bond>-60&&Bond<60){
  const TCHAR* Welcome=IsMerchantServiceRole(SocialRole)?TEXT(" Your good name is known among our traders."):
      SocialRole==FName(TEXT("Guard"))?TEXT(" You have earned the goodwill of our watch."):
      SocialRole==FName(TEXT("Scout"))?TEXT(" Our scouts speak well of you."):
      TEXT(" You are welcome among our people.");
  Reaction=FText::FromString(Reaction.ToString()+Welcome);
 }
 // Accepted one-time contracts have useful, contextual status.
 if (!bAmbientVisitor && Disposition != TEXT("Hostile")
     && Hero->SupportsResidentContract(ResidentId)
     && Hero->GetResidentQuestState(ResidentId) == 0) {
  // Firstlight residents can tell their authored story on first meeting
  // while retaining the existing one-time salvage contract acceptance.
  // All Crossroads and other NPC dialogue remains unchanged.
  const FString Offer = TEXT("I have a task for you. Select Accept in our conversation.");
  Reaction = SettlementId == FName(TEXT("Firstlight"))
    ? FText::FromString(Spoken.ToString() + TEXT(" ") + Offer)
    : FText::FromString(Offer);
 }
 else if (!bAmbientVisitor && Disposition != TEXT("Hostile") && Hero->GetResidentQuestState(ResidentId) == 1)
  Reaction = FText::FromString(FString::Printf(
    TEXT("Bring me %d salvage. Select Turn In when ready."), GetContractSalvageCost()));
 else if (!bAmbientVisitor && Disposition != TEXT("Hostile") && Hero->GetResidentQuestState(ResidentId) == 2)
  Reaction = FText::FromString(TEXT("Our people remember your help. Thank you."));
 // New hospitality contracts retain the actual salvage mechanic while telling
 // the player why the supplies matter. Existing authored dialogue is untouched.
 if(!bAmbientVisitor&&Disposition!=TEXT("Hostile")&&Hero->SupportsResidentContract(ResidentId)){
  using namespace MoonfallQuestJournal;
  for(int32 I=OriginalResidentCount;I<ResidentCount;++I){
   const auto& Entry=Residents[I];
   if(ResidentId!=FName(UTF8_TO_TCHAR(Entry.Id)))continue;
   const int32 State=Hero->GetResidentQuestState(ResidentId);
   const TCHAR* Purpose=SocialRole==FName(TEXT("Cook"))?TEXT("repair our kitchen equipment"):
      SocialRole==FName(TEXT("Maid"))?TEXT("repair and furnish the guest rooms"):TEXT("keep this inn open for travelers");
   if(State==0)
    Reaction=FText::FromString(FString::Printf(TEXT("%s: I need %d salvage to %s. Select Accept."),
       UTF8_TO_TCHAR(Entry.QuestTitle),Cost(I),Purpose));
   else if(State==1)
    Reaction=FText::FromString(FString::Printf(TEXT("%s: %d/%d salvage. Return it here when ready."),
       UTF8_TO_TCHAR(Entry.QuestTitle),FMath::Clamp(Hero->Salvage,0,Cost(I)),Cost(I)));
   else if(State==2)
    Reaction=FText::FromString(FString::Printf(TEXT("Thank you for helping with %s."),UTF8_TO_TCHAR(Entry.QuestTitle)));
   break;
  }
 }
 // Short-lived witness memory never changes quests or faction reputation.
 bool bWarningSpoken=false;
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 if (FMath::IsFinite(Now) && Now>=LastDangerAt && Now-LastDangerAt<85.f
     && Disposition!=TEXT("Hostile")){
  bWarningSpoken=true;
  Reaction=FText::FromString(Reaction.ToString()
      + TEXT(" I heard fighting nearby. Stay alert."));
 }
 else if (!bAmbientVisitor && Disposition!=TEXT("Hostile") && bUsePersonalityRoutines) {
  if (const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr) {
   FMoonfallWorldRumor Report;
   if (Society->GetNearbyCombatReport(ResidentId,GetActorLocation(),Report)) {
    bWarningSpoken=true;
    const TCHAR* Warning=SocialRole==FName(TEXT("Guard"))
        ? TEXT(" We have reports of fighting nearby. Nothing is confirmed yet.")
        : TEXT(" Someone mentioned fighting nearby. I cannot say for certain.");
    Reaction=FText::FromString(Reaction.ToString()+Warning);
   }
  }
 }
 // Personal history survives changing alignment and respawning. Actual
 // warnings and hostile dialogue retain precedence; no reputation is awarded.
 bool bMemorySpoken=false;
 if(!bWarningSpoken&&!bAmbientVisitor&&Disposition!=TEXT("Hostile")){
  using MoonfallWorldPolicy::ResidentMemory;
  const auto Memory=MoonfallWorldPolicy::ResolveResidentMemory(Hero->GetResidentDialogueOutcome(ResidentId),Hero->HasResidentContractMemory(ResidentId));
  const TCHAR* MemoryLine=nullptr;
  switch(Memory){
   case ResidentMemory::Supplies:MemoryLine=TEXT(" I remember the supplies you shared.");break;
   case ResidentMemory::EmergencyAid:MemoryLine=TEXT(" Your aid came when I needed it most.");break;
   case ResidentMemory::CommunityRelief:MemoryLine=TEXT(" Our community remembers your relief efforts.");break;
   case ResidentMemory::Threatened:MemoryLine=TEXT(" I have not forgotten your threat.");break;
   case ResidentMemory::ThreatenedButHelped:MemoryLine=TEXT(" You helped me, but I still remember your threat.");break;
   case ResidentMemory::Declined:MemoryLine=TEXT(" I remember that you chose not to intervene.");break;
   case ResidentMemory::ContractHelp:
    if(Hero->GetResidentQuestState(ResidentId)!=2)MemoryLine=TEXT(" I remember your help.");
    break;
   default:break;
  }
  if(MemoryLine){Reaction=FText::FromString(Reaction.ToString()+MemoryLine);bMemorySpoken=true;}
 }
 // Shared moral news is hearsay, not personal memory or criminal evidence.
 // Validate the origin's saved decision before acknowledging the report.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Neutral")){
  if(const auto* Society=GetWorld()?GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>():nullptr){
   FMoonfallWorldRumor News;
   if(Society->GetRelayedMoralNews(ResidentId,News)){
    const int32 Outcome=Hero->GetResidentDialogueOutcome(News.Origin);
    if(Outcome>=0&&Outcome<=9){
     const int Weight=MoonfallWorldPolicy::ChoiceAlignmentWeight(static_cast<MoonfallWorldPolicy::MoralityChoice>(Outcome));
     const FString Id=News.RumorId.ToString();
     const bool bAid=Weight>0&&Id==FString(TEXT("MoralAid_"))+News.Origin.ToString();
     const bool bThreat=Weight<0&&Id==FString(TEXT("MoralThreat_"))+News.Origin.ToString();
     if(bAid||bThreat){
      bMemorySpoken=true;
      Reaction=FText::FromString(Reaction.ToString()+(bAid
       ?TEXT(" I heard you helped someone. Word travels.")
       :TEXT(" I heard someone was threatened. I hope the story is wrong.")));
     }
    }
   }
  }
 }
 // Local welfare is independent of the player's current moral appearance.
 // Reports and personal history remain the higher-priority conversation.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition!=TEXT("Hostile")){
  using MoonfallWorldPolicy::SettlementWelfare;
  const auto Welfare=MoonfallWorldPolicy::WelfareForDeeds(Hero->GetSettlementWelfareScore(ResidentId));
  const TCHAR* WelfareLine=nullptr;
  switch(Welfare){
   case SettlementWelfare::Distressed:WelfareLine=TEXT(" Our community is struggling after recent threats.");break;
   case SettlementWelfare::Strained:WelfareLine=TEXT(" People here are uneasy about what has happened.");break;
   case SettlementWelfare::Recovering:WelfareLine=TEXT(" Things are looking brighter for our community.");break;
   case SettlementWelfare::Thriving:WelfareLine=TEXT(" Our community has reason to celebrate the support it has received.");break;
   default:break;
  }
  if(WelfareLine){Reaction=FText::FromString(Reaction.ToString()+WelfareLine);bMemorySpoken=true;}
 }
 // Existing delegates retain their native roles and protected contracts.
 // The office address is an optional addition to the ordinary conversation.
 if(!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines
    &&Disposition!=TEXT("Hostile")&&!SettlementId.IsNone()
    &&!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))){
  for(int32 Zone=0;Zone<MoonfallChronicle::ActCount;++Zone){
   if(ResidentId!=FName(UTF8_TO_TCHAR(MoonfallChronicle::RegionalDelegates[Zone].Id)))continue;
   if(const auto* Government=MoonfallChronicle::RegionalGovernment(Zone,Hero->RecordedChronicleEnding,
       static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))){
    Reaction=FText::FromString(Reaction.ToString()+TEXT(" ")+UTF8_TO_TCHAR(Government->Address));
    bMemorySpoken=true;
   }
   break;
  }
 }
 // Public aftermath is subordinate to immediate warnings and personal
 // history, and never replaces the existing quest instructions.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines
    &&Disposition!=TEXT("Hostile")&&!SettlementId.IsNone()){
  using MoonfallChronicle::ResidentAftermathRole;
  const auto Role=SocialRole==FName(TEXT("Guard"))?ResidentAftermathRole::Guard:
   IsMerchantServiceRole(SocialRole)?ResidentAftermathRole::Service:
   SocialRole==FName(TEXT("Scout"))?ResidentAftermathRole::Scout:ResidentAftermathRole::Citizen;
  if(const char* Line=MoonfallChronicle::ResidentAftermathLine(Hero->RecordedChronicleEnding,Role,
      static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))){
   Reaction=FText::FromString(Reaction.ToString()+TEXT(" ")+UTF8_TO_TCHAR(Line));
   bMemorySpoken=true;
  }
 }
 // Alignment acknowledgement supplements quest instructions; it never changes
 // their availability, witness records or the resident's actual allegiance.
 if(!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Neutral")
    &&Bond>-15&&Bond<15){
  using MoonfallWorldPolicy::AlignmentTier;
  const auto Tier=MoonfallWorldPolicy::MoralityTier(Hero->GetMoralityAlignment());
  const TCHAR* AlignmentLine=nullptr;
  if(Tier==AlignmentTier::Demonic&&LastConversationMood==EMoonfallNpcMood::Afraid)
   AlignmentLine=TEXT(" Please, I want no trouble with you.");
  else if(Tier==AlignmentTier::Demonic&&LastConversationMood==EMoonfallNpcMood::Vigilant)
   AlignmentLine=TEXT(" I will be watching you.");
  else if(Tier==AlignmentTier::Corrupted&&LastConversationMood==EMoonfallNpcMood::Wary)
   AlignmentLine=TEXT(" Your presence makes me uneasy.");
  else if(Tier==AlignmentTier::Divine&&LastConversationMood==EMoonfallNpcMood::Warm)
   AlignmentLine=TEXT(" Your presence gives me hope.");
  else if(Tier==AlignmentTier::Virtuous&&LastConversationMood==EMoonfallNpcMood::Warm)
   AlignmentLine=TEXT(" It is good to see a kind face.");
  if(AlignmentLine)Reaction=FText::FromString(Reaction.ToString()+AlignmentLine);
 }
 // Only the actual recruited companion may speak about active party orders.
 // This is read-only dialogue: it cannot change stance, bond or health.
 const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
 const bool bActiveCompanion=!bAmbientVisitor&&IsValid(Mode)&&Mode->GetLocalCompanionForHero(Hero)==this;
 if(bActiveCompanion&&Disposition!=TEXT("Hostile")&&Bond>=60){
  const TCHAR* PartyLine=nullptr;
  if(bCompanionDowned)PartyLine=TEXT(" I need help before I can travel again.");
  else if(Mode->LocalCompanionStance==EMoonfallCompanionStance::Hold)PartyLine=TEXT(" I will hold this position until you give another order.");
  else if(Mode->LocalCompanionStance==EMoonfallCompanionStance::Passive)PartyLine=TEXT(" I will stay out of the fighting unless you change my orders.");
  else if(Mode->LocalCompanionStance==EMoonfallCompanionStance::Follow){
   PartyLine=Mode->LocalCompanionRole==EMoonfallCompanionRole::Protector?TEXT(" I will watch your flank as we travel."):
       Mode->LocalCompanionRole==EMoonfallCompanionRole::Striker?TEXT(" I am ready to support your next fight."):
       TEXT(" I am ready to travel with you.");
  }
  if(PartyLine)Reaction=FText::FromString(Reaction.ToString()+PartyLine);
  // A calm, following companion can comment on existing campaign progress.
  // These records describe the hero's achievements, not shared eyewitness memory.
  if(!bCompanionDowned&&Mode->LocalCompanionStance==EMoonfallCompanionStance::Follow
      &&!Hero->IsRecentlyInCombatForAmbientAI()){
   const int32 Victories=Hero->GetTotalDefeatedDungeonBosses();
   const int32 Discovered=Hero->GetTotalDiscoveredDungeons();
   const TCHAR* ProgressLine=nullptr;
   if(Victories==30)ProgressLine=TEXT(" You have defeated every mainland dungeon boss.");
   else if(Victories>=5&&Victories<30)ProgressLine=TEXT(" Your victories are making a difference across the mainland.");
   else if(Victories>0&&Victories<5)ProgressLine=TEXT(" You have already faced a dungeon boss and prevailed.");
   else if(Victories==0&&Discovered>=5&&Discovered<=30)ProgressLine=TEXT(" You have found several dungeon entrances. There is much left to explore.");
   if(ProgressLine)Reaction=FText::FromString(Reaction.ToString()+ProgressLine);
  }
 }
 const int32 RegionalDanger=GetLocalRegionalDanger();
 if(!bWarningSpoken&&!bMemorySpoken&&!bAmbientVisitor&&!bActiveCompanion&&Disposition!=TEXT("Hostile")&&RegionalDanger>=65&&RegionalDanger<=100){
  const TCHAR* RegionalWarning=SocialRole==FName(TEXT("Guard"))?TEXT(" The province is on alert. We are keeping close to our posts."):
      IsMerchantServiceRole(SocialRole)?TEXT(" Trade continues, but I am staying close to my stall."):
      SocialRole==FName(TEXT("Scout"))?TEXT(" The roads are dangerous. I am staying near the settlement."):
      TEXT(" The province is on alert. I am staying close to home.");
  Reaction=FText::FromString(Reaction.ToString()+RegionalWarning);
 }
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&SocialRole==FName(TEXT("Innkeeper"))
     &&Disposition!=TEXT("Hostile")&&!bWarningSpoken){
  const FString Duty=GetCurrentActivity();
  if(Duty==TEXT("Checking Doors")||Duty==TEXT("Sheltering Guests"))
   Reaction=FText::FromString(Reaction.ToString()+TEXT(" The hearth is open, but keep away from the roads."));
  else if(Duty==TEXT("Serving Supper")||Duty==TEXT("Preparing Breakfast"))
   Reaction=FText::FromString(Reaction.ToString()+TEXT(" There is food on the fire."));
  else if(Duty==TEXT("Checking Supplies"))
   Reaction=FText::FromString(Reaction.ToString()+TEXT(" I am counting what remains in the pantry."));
 }
 // Optional small talk on repeat visits, subordinate to urgent news,
 // quest instructions, political aftermath and personal history.
 if(!bAmbientVisitor&&bUsePersonalityRoutines&&!bActiveCompanion&&!bWarningSpoken&&!bMemorySpoken
    &&(Disposition==TEXT("Neutral")||Disposition==TEXT("Friendly")||Disposition==TEXT("Trusted"))
    &&Bond>-60&&RegionalDanger<65&&!Hero->IsRecentlyInCombatForAmbientAI()
    &&(!Hero->SupportsResidentContract(ResidentId)||Hero->GetResidentQuestState(ResidentId)==2)){
  using RoleType=MoonfallResidentDialogue::Role;
  RoleType Role=RoleType::Citizen;
   if(SocialRole==FName(TEXT("Innkeeper")))Role=RoleType::Innkeeper;
   else if(SocialRole==FName(TEXT("Cook")))Role=RoleType::Cook;
   else if(SocialRole==FName(TEXT("Maid")))Role=RoleType::Maid;
   else if(SocialRole==FName(TEXT("Guest")))Role=RoleType::Guest;
   else if(SocialRole==FName(TEXT("Guard")))Role=RoleType::Guard;
   else if(SocialRole==FName(TEXT("Scout")))Role=RoleType::Scout;
   else if(SocialRole==FName(TEXT("Merchant")))Role=RoleType::Merchant;
   else if(SocialRole==FName(TEXT("Blacksmith")))Role=RoleType::Blacksmith;
   else if(SocialRole==FName(TEXT("Scholar")))Role=RoleType::Scholar;
   else if(SocialRole==FName(TEXT("Tinker")))Role=RoleType::Tinker;
   else if(SocialRole==FName(TEXT("Elder")))Role=RoleType::Elder;
   else if(SocialRole==FName(TEXT("Citizen")))Role=RoleType::Citizen;
  // Use the authored home region, not a transient walking position.
  // The northern preview uses its own geography and never inherits mainland lore.
  const bool bMainland=IsValid(Mode)&&!AuthoredHomeLocation.ContainsNaN()
      &&SettlementId!=FName(TEXT("Firstlight"))&&!SettlementId.IsNone();
  const int32 HomeRegion=bMainland?MoonfallLivingSimulation::RegionFromWorldX(AuthoredHomeLocation.X):-1;
  // Named resident stories are keyed by stable identity rather than appearance.
  struct FPersonalInnDialogue { const TCHAR* Id; const char* First; const char* Second; };
  static const FPersonalInnDialogue Personal[]={
   {TEXT("PipHearthfoot"),"I learned the value of a warm meal on a long journey.","I want this inn to feel like home, even to someone passing through."},
   {TEXT("inn_ashen_ember"),"I prefer tending a hearth to wandering through the ash.","My favorite sound is a traveler laughing after a difficult journey."},
   {TEXT("inn_ashen_cinder"),"I have a soft spot for people who arrive covered in road dust.","A little spice and a good story can rescue a miserable evening."},
   {TEXT("inn_moonveil_leaf"),"I enjoy hearing the rain fall through the leaves outside.","I would rather keep a quiet inn than preside over a crowded palace."},
   {TEXT("inn_moonveil_stag"),"I enjoy a tale from the road, especially one with a funny ending.","There is always room at my table for a weary traveler."},
   {TEXT("inn_hollows_stone"),"I have grown fond of the sight of a lantern in the darkness.","The Deep Lantern is my little corner of the world."},
   {TEXT("inn_foundry_anvil"),"I like sturdy furniture and honest people.","I have a great respect for anyone who works with their hands."},
   {TEXT("inn_foundry_spark"),"I enjoy the banter of smiths after a long shift.","I would rather have a lively evening than an immaculate empty room."},
   {TEXT("inn_frost_glass"),"Nothing pleases me more than seeing a cold traveler warm up.","I have always found winter evenings rather beautiful."},
   {TEXT("inn_frost_wolf"),"I admire people who keep their word, whatever the weather.","I prefer a hearty supper and good company to fancy luxuries."},
   {TEXT("inn_eclipse_moon"),"I find the night sky a good companion when the inn is quiet.","Some travelers have questions even the oldest stories cannot answer."},
   {TEXT("inn_eclipse_raven"),"I like listening to a mystery without trying to solve it.","People often mistake a quiet innkeeper for an unfriendly one."},
   {TEXT("PipHearthfoot_guest_1"),"I have never been very good at staying in one place.","One day I might settle down, but the road keeps calling."},
   {TEXT("PipHearthfoot_guest_2"),"I like collecting little stories from people I meet.","I would trade a fine jewel for a truly unforgettable tale."},
   {TEXT("PipHearthfoot_guest_3"),"I enjoy exploring ruins, though I dislike the dust.","I keep wondering what ordinary lives were like in those old places."}
  };
  const char* PersonalLine=nullptr;
  if(InteractionCount>=2&&InteractionCount%3==0){
   for(const auto& Entry:Personal){
    if(ResidentId==FName(Entry.Id)){
     PersonalLine=(InteractionCount/3)%2?Entry.First:Entry.Second;
     break;
    }
   }
  }
  if(!PersonalLine&&InteractionCount>=2&&InteractionCount%3==0){
   const FTCHARToUTF8 Id(*ResidentId.ToString());
   PersonalLine=MoonfallInnPersonalDialogue::Find(Id.Get());
  }
  // One contextual line instead of stacking several long paragraphs.
  const TCHAR* ActivityLine=nullptr;
  if(InteractionCount>=2&&InteractionCount%4==0&&!PersonalLine){
   const FString Activity=GetCurrentActivity();
   struct FActivityLine { const TCHAR* Activity; const TCHAR* Line; };
   static const FActivityLine ActivityLines[]={
    {TEXT("Eating at Inn"),TEXT("A quiet meal is a welcome change from the road.")},
    {TEXT("Drinking at Inn"),TEXT("I am taking my time with this drink.")},
    {TEXT("Socializing at Inn"),TEXT("It is nice to sit and talk for a while.")},
    {TEXT("Visiting Inn"),TEXT("I am looking forward to a little rest.")},
    {TEXT("Returning from Inn"),TEXT("I ought to be getting back now.")},
    {TEXT("Resting in Lodging"),TEXT("I needed a quiet place to recover from the journey.")},
    {TEXT("Cooking Breakfast"),TEXT("The kitchen is busy this morning.")},
    {TEXT("Cooking Supper"),TEXT("I am getting the evening meal ready.")},
    {TEXT("Preparing Ingredients and Stock"),TEXT("I am checking ingredients for the next meal.")},
    {TEXT("Cleaning a Spill"),TEXT("Someone has made a mess. I will have it cleaned up shortly.")},
    {TEXT("Approaching a Spill"),TEXT("Excuse me, I need to take care of a spill.")},
    {TEXT("Making Beds"),TEXT("I am making sure the beds are ready.")},
    {TEXT("Washing Linens"),TEXT("I still have some washing to finish.")},
    {TEXT("Serving Drinks"),TEXT("I am helping with the evening drinks.")},
    {TEXT("Clearing Tables"),TEXT("I am clearing the tables for the next guests.")},
    {TEXT("Studying"),TEXT("I have been puzzling over something I read.")},
    {TEXT("Patrolling"),TEXT("I am keeping an eye on the settlement.")},
    {TEXT("Reporting"),TEXT("I am taking stock of what I have seen.")},
    {TEXT("Trading"),TEXT("I am looking after the goods for now.")},
    {TEXT("Working"),TEXT("There is plenty to keep me occupied today.")}
   };
   for(const auto& Entry:ActivityLines)if(Activity==Entry.Activity){ActivityLine=Entry.Line;break;}
  }
  if(ActivityLine)Reaction=FText::FromString(Reaction.ToString()+TEXT(" ")+ActivityLine);
  else if(const char* Line=PersonalLine?PersonalLine:MoonfallResidentDialogue::Conversation(Role,HomeRegion,GetTypeHash(ResidentId),static_cast<unsigned>(InteractionCount)))
   Reaction=FText::FromString(Reaction.ToString()+TEXT(" ")+UTF8_TO_TCHAR(Line));
 }
 LastSpokenLine = Reaction;
 // The established dialogue callback stays authoritative. Optional mood
 // montages are attempted only afterward, if the NPC and rig still exist.
 const TWeakObjectPtr<AMoonfallWorldNPC> Self(this);
 if(auto* Audio=GetWorld()->GetSubsystem<UMoonfallSfxSubsystem>())Audio->PlayDialogue(Hero,this,FindDialogueRecording(Reaction.ToString()));
 OnDialogueStarted(Hero, Reaction);
 if (Self.IsValid() && !Self->IsActorBeingDestroyed() && IsValid(Self->CharacterRig))
 {
  const auto* MoodEnum = StaticEnum<EMoonfallNpcMood>();
  const FName MoodCue(*FString::Printf(TEXT("Dialogue.%s"), *MoodEnum->GetNameStringByValue(static_cast<int64>(Self->LastConversationMood))));
  if (Self->CharacterRig->PresentationCues.Contains(MoodCue))
  {
   Self->CharacterRig->SetRigVisualTier(EMoonfallRigVisualTier::Full);
   Self->CharacterRig->PlayPresentationCue(MoodCue);
  }
 }
 return true;
}

bool AMoonfallWorldNPC::OfferResidentQuest(AMoonfallHeroPawn* Hero) {
 if (bAmbientVisitor || ResidentId.IsNone() || !CanHeroInteract(Hero)
     || Hero->GetFactionReputation(FactionId) <= -50) return false;
 return Hero->AcceptResidentQuest(ResidentId);
}
bool AMoonfallWorldNPC::TurnInResidentQuest(AMoonfallHeroPawn* Hero) {
 if (bAmbientVisitor || ResidentId.IsNone() || !CanHeroInteract(Hero)
     || Hero->GetFactionReputation(FactionId) <= -50) return false;
 return Hero->CompleteResidentQuest(this);
}
