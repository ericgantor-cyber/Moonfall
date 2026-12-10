#include "MoonfallEnemy.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallAttackOutcome.h"
#include "MoonfallArena.h"
#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"
#include "MoonfallBossPhasePolicy.h"
#include "MoonfallDivineAbilities.h"
#include "MoonfallCouncilPolicy.h"
#include "MoonfallEnemyProjectile.h"
#include "MoonfallActorRigComponent.h"
#include "MoonfallAttributes.h"
#include "MoonfallQuestXP.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "MoonfallAquaticProfiles.h"
#include "MoonfallAquaticTactics.h"
#include "MoonfallAquaticArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallAttackTellVisual.h"
#include "MoonfallDivineTransitionVisual.h"
#include "MoonfallDivineCombatVisual.h"
#include "MoonfallEliteTactics.h"
#include "MoonfallPackTactics.h"
#include "MoonfallOmniattack.h"
#include "MoonfallPracticeAI.h"
#include "MoonfallGuardianFootprint.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "MoonfallHeroPawn.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MoonfallDungeonLayout.h"
#include "MoonfallRaceCatalog.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "DrawDebugHelpers.h"
#include "CollisionQueryParams.h"
#include "EngineUtils.h"
#include "Misc/GuardValue.h"
#include "HAL/PlatformTime.h"
AMoonfallEnemy::AMoonfallEnemy() {
  Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
  SetRootComponent(Body);
  CharacterRig = CreateDefaultSubobject<UMoonfallActorRigComponent>(TEXT("CharacterPresentationRig"));
  static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  if (Sphere.Succeeded()) Body->SetStaticMesh(Sphere.Object);
  Body->SetCollisionProfileName(TEXT("BlockAll"));
  Body->SetRelativeScale3D(FVector(0.85f,0.85f,1.4f));
  // One non-colliding, render-only attack cue per enemy; preserve the collision root.
  AttackTellMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AttackTellMarker"));
  AttackTellMarker->SetupAttachment(Body);
  static ConstructorHelpers::FObjectFinder<UStaticMesh> TellCube(TEXT("/Engine/BasicShapes/Cube.Cube"));
  if (TellCube.Succeeded()) AttackTellMarker->SetStaticMesh(TellCube.Object);
  // Explicitly select a tintable engine material for the independent cue mesh.
  // Keep the mesh default as a fallback when this asset is unavailable.
  static ConstructorHelpers::FObjectFinder<UMaterialInterface> TellMaterial(
      TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  if (TellMaterial.Succeeded()) AttackTellMarker->SetMaterial(0,TellMaterial.Object);
  AttackTellMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  AttackTellMarker->SetCollisionResponseToAllChannels(ECR_Ignore);
  AttackTellMarker->SetGenerateOverlapEvents(false);
  AttackTellMarker->SetCastShadow(false);
  AttackTellMarker->SetCanEverAffectNavigation(false);
  // Allocate a separate cue material lazily, only when this enemy needs it.
  AttackTellMarker->SetVisibility(false);
  PrimaryActorTick.bCanEverTick = true;
  PrimaryActorTick.TickInterval = 0.1f;
}
int32 AMoonfallEnemy::GetDirectionalWindup(float Now, const FVector& HeroPosition) const {
 if (GetActiveDefenseCue(Now)!=static_cast<int32>(MoonfallAttackTellVisual::EDefenseCue::Blue)
     || !bElite || bBoss || bCompanionAttackCommitted || IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f
     || !FMath::IsFinite(Now) || !FMath::IsFinite(WindupEndsAt) || WindupEndsAt <= Now
     || !FMath::IsFinite(AttackRange) || AttackRange <= 0.f
     || !FMath::IsFinite(CurrentAttackRangeMultiplier) || CurrentAttackRangeMultiplier <= 0.f
     || LockedAttackDirection.ContainsNaN() || HeroPosition.ContainsNaN() || !MoonfallOmniattack::ValidAngle(CommittedSwordAngle)) return -1;
 const FVector Delta = HeroPosition - GetActorLocation();
 const float Range = FMath::Clamp(AttackRange * CurrentAttackRangeMultiplier + 60.f, 0.f, 650.f);
 if (Delta.ContainsNaN() || Delta.SizeSquared() > FMath::Square(Range)) return -1;
 if (!Delta.IsNearlyZero() && FVector::DotProduct(LockedAttackDirection, Delta.GetSafeNormal2D())
      < (CurrentAttackRangeMultiplier > 1.2f ? -0.35f : 0.f)) return -1;
 return CommittedSwordAngle;
}
MoonfallSpellBook::FStatusSnapshot AMoonfallEnemy::GetElementalStatus(float Now) const {
 const bool Eligible=FMath::IsFinite(Health)&&Health>0.f&&!IsActorBeingDestroyed()
  &&!bBoss&&!bElite&&!ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
  &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
 return MoonfallSpellBook::StatusSnapshot(ElementDebuffs,ElementPeriodic,Now,Eligible,
    MoonfallPackTactics::WardActive(Now,SupportWardUntil),SupportWardUntil);
}

bool AMoonfallEnemy::HasCurrentCombatTarget() const
{
 const AMoonfallHeroPawn* Hero=CachedHero.Get();
 return IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->IsPlayerControlled()
     &&GetWorld()&&Hero->GetWorld()==GetWorld()&&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f
     &&Hero->IsCombatLifecycleCurrent(CachedHeroCombatEpoch);
}

int32 AMoonfallEnemy::GetActiveDefenseCue(float Now) const {
 if(!HasCurrentCombatTarget())return 0;
 if(IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
     ||!FMath::IsFinite(Now)||!FMath::IsFinite(WindupEndsAt)||WindupEndsAt<=Now
     ||!FMath::IsFinite(CurrentWindup)||CurrentWindup<=0.f
     ||!FMath::IsFinite(CurrentAttackMultiplier)||CurrentAttackMultiplier<=0.f
     ||!FMath::IsFinite(CurrentAttackRangeMultiplier)||CurrentAttackRangeMultiplier<=0.f)
  return 0;
 const bool bRegionalCue=bBoss&&Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))
     && !bDivineSignatureActive && ActiveGuardianFootprint<0;
 // Classify only actual committed damage rules, not heavy-attack animation size.
 const bool bAquatic=ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
 const bool bPractice=ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
 const bool bRanged=!bBoss&&!bPractice
     &&(ActorHasTag(FName(TEXT("MoonfallEnemyRole_Ranged")))
         ||ActorHasTag(FName(TEXT("MoonfallEnemyRole_Caster"))));
 const auto Defense=MoonfallAttackTellVisual::DefenseCue(
     (bAquatic&&MoonfallAquatic::Move(AquaticProfileId,AquaticCommittedMove).bUnblockable)
         ||(bRegionalCue&&bDungeonBossAttackDodgeOnly),
     bAquatic||(!bBoss&&!bPractice&&!bRanged&&bElite
         &&MoonfallOmniattack::ValidAngle(CommittedSwordAngle))
         ||(bRegionalCue&&!bComboSecondHitActive&&(BossSpecialMove==1||BossSpecialMove==4)),
     bSupportCastCommitted||bCompanionAttackCommitted);
 return static_cast<int32>(Defense);
}

bool AMoonfallEnemy::HasNamedLunarIdentity() const
{
 return !bBoss&&!bElite&&!LunarHorrorTitle.IsEmpty()
     &&LunarHorrorRegion>=0&&LunarHorrorRegion<6
     &&ActorHasTag(FName(TEXT("MoonfallAmbientEncounter")))
     &&MoonfallPackTactics::ValidCommittedLunarStage(MoonfallPackTactics::LunarStageFromTags(
       ActorHasTag(FName(TEXT("MoonfallLunarTouchedRoadMonster"))),
       ActorHasTag(FName(TEXT("MoonfallLunarClaimed"))),
       ActorHasTag(FName(TEXT("MoonfallLunarBroken")))))
     &&!ActorHasTag(FName(TEXT("MoonfallRegionalConflict")))
     &&!ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
     &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
     &&!ActorHasTag(FName(TEXT("MoonfallEnemyRole_Ranged")))
     &&!ActorHasTag(FName(TEXT("MoonfallEnemyRole_Caster")))
     &&!ActorHasTag(FName(TEXT("MoonfallEnemyRole_Support")));
}
int32 AMoonfallEnemy::GetActiveLunarSignature(float Now) const
{
 if(!MoonfallPackTactics::LunarSignatureMatchesRegion(CommittedLunarSignature,LunarHorrorRegion)||!HasNamedLunarIdentity()
     ||!MoonfallPackTactics::ValidCommittedLunarStage(CommittedLunarStage)
     ||bSupportCastCommitted||bCompanionAttackCommitted||IsActorBeingDestroyed()
     ||!FMath::IsFinite(Health)||Health<=0.f||!FMath::IsFinite(Now)
     ||!FMath::IsFinite(WindupEndsAt)||WindupEndsAt<=Now
     ||!FMath::IsFinite(CurrentWindup)||CurrentWindup<=0.f
     ||!HasCurrentCombatTarget())return 0;
 return CommittedLunarSignature;
}
void AMoonfallEnemy::RefreshLunarHorrorPose(float Now,bool bReduceMotion)
{
 auto* Crest=LunarHorrorCrest.Get();
 if(!IsValid(Crest)||GetNetMode()==NM_DedicatedServer)return;
 FRotator Pose=FRotator::ZeroRotator;
 if(!bReduceMotion&&FMath::IsFinite(Now)&&FMath::IsFinite(Health)&&Health>0.f
    &&FMath::IsFinite(CurrentWindup)&&CurrentWindup>0.f
    &&FMath::IsFinite(WindupEndsAt)&&WindupEndsAt>Now&&HasCurrentCombatTarget()){
  const float T=FMath::Clamp(1.f-(WindupEndsAt-Now)/CurrentWindup,0.f,1.f);
  const int Kind=GetActiveLunarSignature(Now);
  const int Stage=Kind>0?CommittedLunarStage:MoonfallPackTactics::LunarStageFromTags(
    ActorHasTag(FName(TEXT("MoonfallLunarTouchedRoadMonster"))),
    ActorHasTag(FName(TEXT("MoonfallLunarClaimed"))),
    ActorHasTag(FName(TEXT("MoonfallLunarBroken"))));
  const float Weight=Stage==3?1.f:Stage==2?.65f:Stage==1?.35f:0.f;
  // Smooth asymmetric tension in the crystal batch, not the enemy root.
  const float Arc=4.f*T*(1.f-T);
  const bool bNight=ActorHasTag(FName(TEXT("MoonfallNocturnalRoadHunter")));
  Pose=FRotator((bNight?-8.f:6.f)*Arc*Weight,4.f*T*Weight,-7.f*Arc*Weight);
  if(Kind>0){
   const auto Accent=MoonfallPackTactics::LunarSignaturePose(Kind,T,Weight,false);
   Pose=FRotator(Accent.Pitch,Accent.Yaw,Accent.Roll);
  }
 }
 if(!Crest->GetRelativeRotation().Equals(Pose,.1f))Crest->SetRelativeRotation(Pose);
}
void AMoonfallEnemy::RefreshAttackTellMarker(float Now, bool bReduceMotion) {
 RefreshLunarHorrorPose(Now,bReduceMotion);
 if (!IsValid(AttackTellMarker)) return;
 // Regional melee bosses share the visual cue; divine and guardian
 // footprint attacks retain their dedicated geometry presentation.
 const bool bRegionalCue=bBoss&&Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))
     && !bDivineSignatureActive && ActiveGuardianFootprint<0;
 const bool bAquaticCue=ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
 const bool bWindup = (!bBoss||bRegionalCue||bAquaticCue) && !IsActorBeingDestroyed()
  && FMath::IsFinite(Now) && FMath::IsFinite(Health) && Health > 0.f
  && FMath::IsFinite(WindupEndsAt) && WindupEndsAt > Now
  && FMath::IsFinite(CurrentWindup) && CurrentWindup > 0.f
  && FMath::IsFinite(CurrentAttackMultiplier) && CurrentAttackMultiplier>0.f
  && FMath::IsFinite(CurrentAttackRangeMultiplier) && CurrentAttackRangeMultiplier>0.f;
 if (!bWindup || !HasCurrentCombatTarget()) {
  if (AttackTellMarker->IsVisible()) AttackTellMarker->SetVisibility(false);
  return;
 }
 const auto Type = MoonfallAttackTellVisual::Select(
  false, CurrentAttackMultiplier, CurrentAttackRangeMultiplier);
 const auto Profile = MoonfallAttackTellVisual::Profile(Type);
 const float Progress = MoonfallAttackTellVisual::Progress(
  WindupEndsAt - Now, CurrentWindup, bReduceMotion);
 const float Growth = MoonfallAttackTellVisual::Growth(Progress);
 const auto Defense=static_cast<MoonfallAttackTellVisual::EDefenseCue>(GetActiveDefenseCue(Now));
 const bool bRedDodge=Defense==MoonfallAttackTellVisual::EDefenseCue::Red;
 const bool bBlueParry=Defense==MoonfallAttackTellVisual::EDefenseCue::Blue;
 // Special defense cues are core combat feedback, independent of the
 // legacy procedural tell preference. Neutral attacks keep that preference.
 if(!bRedDodge&&!bBlueParry&&!bEnableProceduralAttackTell){
  if(AttackTellMarker->IsVisible()) AttackTellMarker->SetVisibility(false);
  return;
 }
 // Follow the committed move silhouette for either defense color; HUD bar count remains redundant feedback.
 const auto CueProfile=MoonfallAttackTellVisual::DefenseProfile(Profile,Defense);
 const FVector Scale(CueProfile.Width*Growth,CueProfile.Depth*Growth,CueProfile.Height*Growth);
 // Allocate only on warning startup, never on the class default object.
 // Reuse this component-local material on subsequent attacks.
 UMaterialInstanceDynamic* CueMaterial=Cast<UMaterialInstanceDynamic>(AttackTellMarker->GetMaterial(0));
 if(!IsValid(CueMaterial)&&!AttackTellMarker->IsVisible())
  CueMaterial=AttackTellMarker->CreateDynamicMaterialInstance(0);
 if (IsValid(CueMaterial)) {
  const FName ColorParameter(TEXT("Color"));
  FLinearColor ExistingColor;
  const FLinearColor Cue=bRedDodge?FLinearColor(1.f,0.35f,0.30f)
      :bBlueParry?FLinearColor(0.35f,0.75f,1.f):FLinearColor::White;
  if(CueMaterial->GetVectorParameterValue(FMaterialParameterInfo(ColorParameter),ExistingColor)
      && !ExistingColor.Equals(Cue)) CueMaterial->SetVectorParameterValue(ColorParameter,Cue);
 }
 const FVector Location(0.f, 0.f, 107.f + (bReduceMotion ? 0.f : 14.f * Progress));
 const FRotator Rotation(0.f, bReduceMotion ? 0.f : CueProfile.YawDegrees * Progress, 0.f);
 if (!AttackTellMarker->GetRelativeScale3D().Equals(Scale, KINDA_SMALL_NUMBER))
  AttackTellMarker->SetRelativeScale3D(Scale);
 if (!AttackTellMarker->GetRelativeLocation().Equals(Location, KINDA_SMALL_NUMBER))
  AttackTellMarker->SetRelativeLocation(Location);
 if (!AttackTellMarker->GetRelativeRotation().Equals(Rotation, KINDA_SMALL_NUMBER))
  AttackTellMarker->SetRelativeRotation(Rotation);
 if (!AttackTellMarker->IsVisible()) AttackTellMarker->SetVisibility(true);
}
FString AMoonfallEnemy::GetRaceName() const { return FString(MoonfallRaces::Name(RaceId)); }
float AMoonfallEnemy::GetAquaticWarningRemaining(float Now) const {
 if(!HasCurrentCombatTarget())return 0.f;
 if (IsActorBeingDestroyed() || !ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))) || Health <= 0.f
     || !FMath::IsFinite(Health) || !FMath::IsFinite(Now) || !FMath::IsFinite(WindupEndsAt)) return 0.f;
 return FMath::Max(0.f, WindupEndsAt - Now);
}
bool AMoonfallEnemy::IsWithinAquaticWarningEnvelope(float Now,const FVector& Target) const {
 if(GetAquaticWarningRemaining(Now)<=0.f||Target.ContainsNaN()||GetActorLocation().ContainsNaN())return false;
 return MoonfallAquatic::Hits(MoonfallAquatic::Move(AquaticProfileId,AquaticCommittedMove),
     Target-GetActorLocation(),LockedAttackDirection);
}
void AMoonfallEnemy::ApplyAquaticFrost(float Now) {
 if(!HasAuthority()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
     ||!FMath::IsFinite(Now)||Now<0.f||!ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))))return;
 const float Duration=MoonfallAquatic::FrostDuration(AquaticProfileId);
 if(Duration>0.f&&FMath::IsFinite(Now+Duration))AquaticFrostUntil=Now+Duration;
}
void AMoonfallEnemy::ApplyAquaticStorm(float Now){
 if(!HasAuthority()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||!FMath::IsFinite(Now)||Now<0.f
    ||!ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))))return;
 if(!MoonfallAquatic::CanExtendStormRecovery(AquaticProfileId,Now,NextAttackAt,
     AquaticResolvedRecoveryUntil,AquaticStormReadyAt,WindupEndsAt))return;
 NextAttackAt+=MoonfallAquatic::StormRecoveryBonus(AquaticProfileId);
 AquaticResolvedRecoveryUntil=NextAttackAt;
 AquaticStormReadyAt=Now+MoonfallAquatic::StormCooldown;
}
int32 AMoonfallEnemy::GetAquaticPhase() const {
 return MoonfallAquatic::Phase(AquaticProfileId, MaxHealthAtSpawn > 0.f ? Health / MaxHealthAtSpawn : 1.f);
}
void AMoonfallEnemy::NotifyRangedProjectileCountered(bool bPerfectDodge)
{
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f)return;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now))return;
 const float Recovery=bPerfectDodge
   ?(FMath::IsFinite(PerfectDodgeRecoverySeconds)?FMath::Clamp(PerfectDodgeRecoverySeconds,0.f,2.f):0.5f)
   :0.75f;
 HitReactionEndsAt=FMath::Max(FMath::IsFinite(HitReactionEndsAt)?HitReactionEndsAt:Now,Now+Recovery);
 NextAttackAt=FMath::Max(FMath::IsFinite(NextAttackAt)?NextAttackAt:Now,HitReactionEndsAt+0.35f);
 WindupEndsAt=-1.f;
 BossWarningEndTime=-1.f;
 bComboSecondHitPending=false;
 bComboSecondHitActive=false;
 const float Pressure=bPerfectDodge
   ?(FMath::IsFinite(PerfectDodgePostureDamage)?FMath::Clamp(PerfectDodgePostureDamage,0.f,100.f):0.f)
   :(FMath::IsFinite(ParryPostureDamage)?FMath::Clamp(ParryPostureDamage,0.f,100.f):0.f);
 if(Pressure>0.f)ApplyPostureDamage(Pressure);
 if(!IsValid(this)||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f)return;
 if(bPerfectDodge)OnPerfectDodged(Pressure);
 else OnPerfectParried(Recovery);
}

void AMoonfallEnemy::BeginPlay() {
 Super::BeginPlay();
 DungeonHomePosition = GetActorLocation();
 if (ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))) {
  // Fail closed if a preview actor is accidentally placed in the campaign.
  if (!GetWorld() || !GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()) {
   Destroy();
   return;
  }
  AquaticAuthoredSlot=AquaticProfileId>=0&&AquaticProfileId<6?AquaticProfileId:-1;
  AquaticProfileId = MoonfallAquatic::SelectEncounter(AquaticProfileId, FMath::RandRange(0,99));
  const auto P = MoonfallAquatic::Profile(AquaticProfileId);
  Health = P.Health;
  AttackDamage = P.Damage;
  bBoss = false; // Aquatic phases use the isolated profile, not the land boss pipeline.
  bElite = false;
  // One instanced detail batch per creature, using the existing cue mesh.
  // Only preview actors receive this art. No additional collision or ticking.
  if (IsValid(Body) && IsValid(AttackTellMarker) && AttackTellMarker->GetStaticMesh()) {
   auto* Fins = NewObject<UInstancedStaticMeshComponent>(this,TEXT("AquaticFinArt"));
   if (IsValid(Fins)) {
    Fins->SetupAttachment(Body);
    Fins->SetStaticMesh(AttackTellMarker->GetStaticMesh());
    Fins->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fins->SetCollisionResponseToAllChannels(ECR_Ignore);
    Fins->SetGenerateOverlapEvents(false);
    Fins->SetCanEverAffectNavigation(false);
    Fins->SetCastShadow(false);
    Fins->SetCullDistances(3000,4500);
    AddInstanceComponent(Fins);
    Fins->RegisterComponent();
    for (const FTransform& Part : MoonfallAquaticArt::Fins(AquaticProfileId))
     Fins->AddInstance(Part);
   }
   // Use only a material parameter supported by the current body material.
   // Missing parameters fall back to the original mesh material.
   if (auto* Material = Body->CreateDynamicMaterialInstance(0)) {
    const FName ColorParameter(TEXT("Color"));
    FLinearColor ExistingColor;
    if (Material->GetVectorParameterValue(FMaterialParameterInfo(ColorParameter),ExistingColor)) {
     Material->SetVectorParameterValue(ColorParameter,MoonfallAquaticArt::Tint(AquaticProfileId));
     if (IsValid(Fins)) Fins->SetMaterial(0,Material);
    }
   }
  }
 }
 // Native regional bosses and elites receive one static engraved armor batch.
 // Ordinary native enemies receive two race ornaments in the same batch.
 // Never overlay authored Blueprint meshes, divine bosses, or practice sentries.
 const bool bRegionalArt = bBoss && DungeonBossRank>=1 && DungeonBossRank<=5
     && !DungeonBossFamily.IsNone() && ActorHasTag(FName(TEXT("MoonfallDungeonBoss")));
 const bool bEliteArt = bElite && !bBoss && !ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
 const bool bRaceArt = !bBoss && !bElite && !ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
     && RaceId>=0 && RaceId<MoonfallRaces::Count;
 // A persistent, non-flashing corruption silhouette and surface tint make
 // strengthened ambient enemies readable without borrowing defense colors.
 const bool bLunarArt = !bBoss && !bElite
     && ActorHasTag(FName(TEXT("MoonfallAmbientEncounter")))
     && ActorHasTag(FName(TEXT("MoonfallLunarTouchedRoadMonster")));
 if (GetClass()==AMoonfallEnemy::StaticClass() && DivineBossId.IsNone()
     && !ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
     && !ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
     && (bRegionalArt || bEliteArt || bRaceArt || bLunarArt)
     && IsValid(Body) && Body->GetStaticMesh()
     && Body->GetStaticMesh()->GetPathName()==TEXT("/Engine/BasicShapes/Sphere.Sphere")
     && IsValid(AttackTellMarker) && AttackTellMarker->GetStaticMesh()) {
  UInstancedStaticMeshComponent* Crest=NewObject<UInstancedStaticMeshComponent>(this,TEXT("EnemyHeraldryArt"));
  if (IsValid(Crest)) {
   Crest->SetupAttachment(Body);
   Crest->SetStaticMesh(AttackTellMarker->GetStaticMesh());
   Crest->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Crest->SetCollisionResponseToAllChannels(ECR_Ignore);
   Crest->SetGenerateOverlapEvents(false);
   Crest->SetCastShadow(false);
   Crest->SetCanEverAffectNavigation(false);
   Crest->SetCullDistances(4500,6500);
   // Race-specific masks / pauldrons for primitive native enemies only.
   // Two small pieces per ordinary enemy, using stable existing race IDs.
   if (bRaceArt) {
    struct FRaceOrnament { float Width,Height,Roll; };
    static constexpr FRaceOrnament RaceOrnaments[MoonfallRaces::Count]={
     {.15f,.10f,0.f},   // Human: squared brow
     {.10f,.19f,28.f},  // High Elf: long tapered brow
     {.10f,.14f,48.f},  // Wood Elf: swept leaf shape
     {.21f,.09f,0.f},   // Dwarf: heavy metal plate
     {.12f,.08f,12.f},  // Halfling: rounded profile
     {.20f,.17f,35.f},  // Orc: angled tusk-like armor
     {.09f,.15f,55.f},  // Goblin: narrow angular profile
     {.13f,.22f,20.f},  // Troll: tall cheek guards
     {.17f,.21f,40.f},  // Entkin: bark-like ridges
     {.11f,.16f,60.f},  // Shadowborn: swept mask
     {.16f,.12f,30.f},  // Moonborn: lunar crest
     {.19f,.20f,45.f}   // Draconid: scaled brow
    };
    const auto& Shape=RaceOrnaments[RaceId];
    for (const float Side : {-1.f,1.f}) {
     Crest->AddInstance(FTransform(FRotator(0,0,Side*Shape.Roll),
       FVector(23.f,Side*25.f,30.f),FVector(.10f,Shape.Width,Shape.Height)));
    }
   } else if(bRegionalArt || bEliteArt) {
   // Armor follows the scaled body without changing the collision root.
   for (const float Side : {-1.f,1.f}) {
    Crest->AddInstance(FTransform(FRotator(0,0,Side*24.f),
      FVector(0,Side*39.f,16.f),FVector(.34f,.23f,.14f)));
    Crest->AddInstance(FTransform(FRotator(0,0,Side*18.f),
      FVector(-9.f,Side*27.f,30.f),FVector(.23f,.12f,.24f)));
   }
   if (bRegionalArt) {
    // Rank-dependent crown silhouette, never a new attack tell or hitbox.
    const int32 Rank=FMath::Clamp(DungeonBossRank,1,5);
    for (int32 I=0;I<Rank;++I) {
     const float Y=(float(I)-float(Rank-1)*.5f)*10.f;
     Crest->AddInstance(FTransform(FRotator(0,45,0),
       FVector(-4.f,Y,45.f),FVector(.09f,.09f,.17f)));
    }
   }
   }
   if(bLunarArt) {
    // Three regional horror silhouettes using the existing mesh batch.
    // No flashing, added collision, animation tick or defense cue changes.
    const int Region=LunarHorrorRegion>=0&&LunarHorrorRegion<6?LunarHorrorRegion:
        MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X);
    const int Variant=Region>=0?Region%3:0;
    const bool bNightHunter=ActorHasTag(FName(TEXT("MoonfallNocturnalRoadHunter")));
    const int Stage=ActorHasTag(FName(TEXT("MoonfallLunarBroken")))?3:
      ActorHasTag(FName(TEXT("MoonfallLunarClaimed")))?2:1;
    if(Variant==0){
     // Splintered spine, with an off-center tallest growth.
     for(int32 I=0;I<(Stage==1?3:5);++I){
      const float Side=float(I-2);
      Crest->AddInstance(FTransform(FRotator(12.f+I*7.f,35.f,Side*18.f),
       FVector(-22.f,Side*13.f,40.f+I*2.f),FVector(.09f,.09f,I==3?.34f:.19f)));
     }
    }else if(Variant==1){
     // Crooked rib-like growths crawling around the upper torso.
     for(int32 I=0;I<(Stage==1?1:3);++I){
      const float Height=12.f+I*13.f;
      Crest->AddInstance(FTransform(FRotator(0.f,18.f+I*12.f,-32.f),
       FVector(-11.f,-34.f,Height),FVector(.19f,.08f,.09f)));
      Crest->AddInstance(FTransform(FRotator(0.f,-22.f-I*12.f,47.f),
       FVector(-6.f,34.f,Height+5.f),FVector(.25f,.07f,.08f)));
     }
    }else{
     // Fractured crown, deliberately uneven rather than regal.
     for(int32 I=0;I<(Stage==1?3:5);++I){
      const float Side=float(I-2);
      Crest->AddInstance(FTransform(FRotator(-18.f+I*10.f,45.f,Side*23.f),
       FVector(3.f,Side*13.f,47.f),FVector(.08f,.08f,I==1?.38f:.23f)));
     }
    }
    if(Stage==3){
     // Moon-broken growths crowd the jaw and upper back.
     Crest->AddInstance(FTransform(FRotator(35.f,20.f,45.f),
       FVector(34.f,19.f,18.f),FVector(.09f,.08f,.28f)));
     Crest->AddInstance(FTransform(FRotator(-25.f,-20.f,-35.f),
       FVector(30.f,-19.f,23.f),FVector(.08f,.10f,.21f)));
     Crest->AddInstance(FTransform(FRotator(50.f,35.f,18.f),
       FVector(-40.f,8.f,33.f),FVector(.10f,.09f,.36f)));
    }
    if(bNightHunter){
     // A pair of hooked shoulder splinters marks nocturnal variants.
     Crest->AddInstance(FTransform(FRotator(30.f,35.f,-42.f),
       FVector(-14.f,-38.f,27.f),FVector(.08f,.09f,.33f)));
     Crest->AddInstance(FTransform(FRotator(18.f,-35.f,53.f),
       FVector(-20.f,38.f,32.f),FVector(.09f,.08f,.26f)));
    }
    // Named horrors carry region-specific silhouettes, not extra HUD labels.
    // Limit each to four extra instances in the existing non-colliding batch.
    if(HasNamedLunarIdentity()){
     const float Weight=Stage==1?.65f:Stage==2?.85f:1.f;
     const auto Growth=[&](const FRotator& R,const FVector& P,const FVector& S){
      Crest->AddInstance(FTransform(R,P,S*Weight));
     };
     switch(LunarHorrorRegion){
      case 0: // Ash-Veil Devourer: split jaw and heavy dorsal shard.
       Growth(FRotator(40,15,20),FVector(39,19,4),FVector(.10f,.09f,.32f));
       Growth(FRotator(-35,-10,-30),FVector(39,-19,4),FVector(.10f,.09f,.26f));
       Growth(FRotator(15,40,10),FVector(-35,0,42),FVector(.13f,.13f,.42f));
       break;
      case 1: // Hushed One: narrow, irregular throat cage.
       for(int32 I=0;I<4;++I)
        Growth(FRotator(12.f*I,20.f,22.f*(I-2)),FVector(40.f,7.f*(I-2),14.f+8.f*I),FVector(.07f,.07f,.20f));
       break;
      case 2: // Rib-Saint: broad, crooked rib hooks.
       for(float Side:{-1.f,1.f}){
        Growth(FRotator(10,Side*35,Side*55),FVector(5,Side*43,12),FVector(.30f,.08f,.08f));
        Growth(FRotator(-20,Side*25,Side*35),FVector(-8,Side*39,29),FVector(.24f,.08f,.08f));
       }
       break;
      case 3: // Moonsplit Howler: fractured shoulder columns.
       Growth(FRotator(20,30,-40),FVector(-8,-42,35),FVector(.13f,.09f,.40f));
       Growth(FRotator(-15,-25,30),FVector(-12,38,31),FVector(.10f,.13f,.33f));
       Growth(FRotator(15,20,25),FVector(30,0,40),FVector(.08f,.10f,.27f));
       break;
      case 4: // Pale Stalker: swept-back narrow spurs.
       for(float Side:{-1.f,1.f}){
        Growth(FRotator(-35,Side*25,Side*15),FVector(-30,Side*28,38),FVector(.07f,.07f,.38f));
        Growth(FRotator(-50,Side*15,Side*30),FVector(-36,Side*30,12),FVector(.08f,.08f,.29f));
       }
       break;
      case 5: // Crown of Teeth: uneven forward-facing crown fangs.
       for(int32 I=0;I<4;++I)
        Growth(FRotator(35.f-12.f*I,25.f,18.f*(I-2)),FVector(22.f,13.f*(I-2),53.f),FVector(.10f,.08f,I==1?.42f:.28f));
       break;
      default:break;
     }
    }
    // Keep all material changes local to this creature and its ornaments.
    // Optional authored vein/emission channels are never assumed to exist.
    const auto SurfaceProfile=MoonfallLivingSimulation::LunarSurface(Stage);
    const FName ColorParameter(TEXT("Color"));
    const FName VeinParameter(TEXT("LunarVeinStrength"));
    const FName EmissionParameter(TEXT("LunarEmission"));
    if(GetNetMode()!=NM_DedicatedServer){
     if(auto* Source=Body->GetMaterial(0);IsValid(Source)){
      FLinearColor ExistingColor;
      float ExistingVeins=0.f,ExistingEmission=0.f;
      const bool bTint=Source->GetVectorParameterValue(FMaterialParameterInfo(ColorParameter),ExistingColor);
      const bool bVeins=Source->GetScalarParameterValue(FMaterialParameterInfo(VeinParameter),ExistingVeins);
      const bool bEmission=Source->GetScalarParameterValue(FMaterialParameterInfo(EmissionParameter),ExistingEmission);
      if(bTint||bVeins||bEmission){
       if(auto* Surface=Body->CreateDynamicMaterialInstance(0)){
        if(bTint)Surface->SetVectorParameterValue(ColorParameter,
          FLinearColor::LerpUsingHSV(ExistingColor,bNightHunter?FLinearColor(.16f,.065f,.25f,ExistingColor.A):FLinearColor(.31f,.16f,.44f,ExistingColor.A),SurfaceProfile.Tint));
        if(bVeins)Surface->SetScalarParameterValue(VeinParameter,SurfaceProfile.Veins);
        if(bEmission)Surface->SetScalarParameterValue(EmissionParameter,SurfaceProfile.Emission);
       }
      }
     }
     // Reuse the known tintable basic-shape parent, never the mutable
     // attack marker instance. A separate material keeps defense colors intact.
     if(auto* Source=AttackTellMarker->GetMaterial(0);IsValid(Source)&&!Cast<UMaterialInstanceDynamic>(Source)){
      FLinearColor ExistingColor;
      if(Source->GetVectorParameterValue(FMaterialParameterInfo(ColorParameter),ExistingColor)){
       if(auto* Crystal=UMaterialInstanceDynamic::Create(Source,Crest)){
        Crystal->SetVectorParameterValue(ColorParameter,FLinearColor::LerpUsingHSV(
          FLinearColor(.23f,.14f,.32f,1.f),FLinearColor(.58f,.39f,.76f,1.f),SurfaceProfile.Tint));
        Crest->SetMaterial(0,Crystal);
       }
      }
     }
    }
   }
   AddInstanceComponent(Crest);
   Crest->RegisterComponent();
   if(bLunarArt)LunarHorrorCrest=Crest;
  }
 }
 // Scale only at spawn to avoid mid-fight HP spikes as the player levels.
 AMoonfallHeroPawn* Player = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
 CachedHero = Player;
 CachedHeroCombatEpoch=IsValid(Player)?Player->GetCombatLifecycleEpoch():0;
 // Spread one-second possession refreshes across a crowd instead of making
 // every freshly spawned enemy query the player controller on the same frame.
 NextHeroCacheRefreshAt = GetWorld()->GetTimeSeconds() + 1.f
   + 0.05f * static_cast<float>(GetUniqueID() % 7u);
 // Practice sentries stay predictable for every character level, while
 // other enemies use the bounded encounter curve.
 const bool bSanctuaryPracticeAtSpawn = ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
 // Resolve native auto personalities once, after deferred spawn tags are set.
 // Authored Blueprint enemies retain neutral defaults unless explicitly tuned.
 const bool bPersonalityEligible=!bBoss&&!bElite&&!bSanctuaryPracticeAtSpawn
   &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
   &&!ActorHasTag(FName(TEXT("MoonfallEnemyRole_Ranged")))
   &&!ActorHasTag(FName(TEXT("MoonfallEnemyRole_Caster")));
 const int32 RequestedPersonality=TacticalPersonality==-1&&GetClass()!=AMoonfallEnemy::StaticClass()
   ?0:TacticalPersonality;
 // Lunar corruption changes the existing stalking rhythm, not the
 // committed warning clock. Respect explicitly authored personalities.
 int32 SpawnPersonalityRequest=RequestedPersonality;
 if(GetClass()==AMoonfallEnemy::StaticClass()
    &&ActorHasTag(FName(TEXT("MoonfallAmbientEncounter")))
    &&ActorHasTag(FName(TEXT("MoonfallLunarTouchedRoadMonster")))){
  const int Stage=MoonfallPackTactics::LunarStageFromTags(
    ActorHasTag(FName(TEXT("MoonfallLunarTouchedRoadMonster"))),
    ActorHasTag(FName(TEXT("MoonfallLunarClaimed"))),
    ActorHasTag(FName(TEXT("MoonfallLunarBroken"))));
  const bool bNight=ActorHasTag(FName(TEXT("MoonfallNocturnalRoadHunter")));
  SpawnPersonalityRequest=HasNamedLunarIdentity()
    ?MoonfallPackTactics::NamedLunarPersonality(RequestedPersonality,bPersonalityEligible,LunarHorrorRegion,Stage,bNight)
    :MoonfallPackTactics::LunarPersonality(RequestedPersonality,bPersonalityEligible,
      MoonfallLivingSimulation::RegionFromWorldX(GetActorLocation().X),Stage,bNight);
 }
 TacticalPersonality=MoonfallPackTactics::SpawnPersonality(SpawnPersonalityRequest,
   bPersonalityEligible,ActorHasTag(FName(TEXT("DungeonScout"))),GetUniqueID());
 SpawnBalanceLevel = bSanctuaryPracticeAtSpawn ? 1
   : (EncounterLevelOverride > 0 ? FMath::Clamp(EncounterLevelOverride, 1, 100)
   : (IsValid(Player) ? FMath::Clamp(Player->Level, 1, 100) : 1));
 const float HPScale = MoonfallAttributes::EnemyHealthScaleBps(SpawnBalanceLevel,bElite||bBoss)*0.0001f;
 const float DamageScale = MoonfallAttributes::EnemyDamageScaleBps(SpawnBalanceLevel)*0.0001f;
 // Blueprint tuning must not overflow enemy vitality or damage at spawn.
 const float BaseHealth = FMath::IsFinite(Health) && Health > 0.f ? Health : 1.f;
 const float BaseDamage = FMath::IsFinite(AttackDamage) && AttackDamage > 0.f ? AttackDamage : 1.f;
 // Apply modest race identity to ordinary and elite foes only.
 // Preserve unique Z/Nyra and other authored boss tuning exactly.
 const float RaceHealth = (bBoss || bSanctuaryPracticeAtSpawn) ? 1.f : MoonfallRaces::HealthScale(RaceId);
 const float RaceDamage = (bBoss || bSanctuaryPracticeAtSpawn) ? 1.f : MoonfallRaces::DamageScale(RaceId);
 Health = FMath::Clamp(BaseHealth, 1.f, 100000.f) * HPScale * RaceHealth;
 AttackDamage = FMath::Clamp(BaseDamage, 1.f, 10000.f) * DamageScale * RaceDamage;
 MaxHealthAtSpawn = FMath::Max(1.f, Health);
 BossMaxHealth = bBoss ? MaxHealthAtSpawn : 0.f;
 // Bosses and elites require sustained pressure rather than a fixed three-parry break.
 const float PostureMultiplier = bBoss ? 1.8f : (bElite ? 1.25f : 1.f);
 MaxPosture = FMath::IsFinite(MaxPosture) && MaxPosture > 0.f
   ? FMath::Clamp(MaxPosture * PostureMultiplier, 1.f, 10000.f) : 100.f * PostureMultiplier;
 Posture = 0.f;
 BasePostureAtSpawn = MaxPosture;
 InitializeDivineOrnament();
 InitializeDivineWings();
 RefreshMorvellaBodyStyle();
}

FText AMoonfallEnemy::GetDivineRelicName() const
{
 const auto God=bBoss?MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString())):MoonfallDivineAbilities::God::None;
 return FText::FromString(UTF8_TO_TCHAR(MoonfallDivineAbilities::RelicName(God)));
}
FText AMoonfallEnemy::GetDivineRelicStage() const
{
 const auto God=bBoss?MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString())):MoonfallDivineAbilities::God::None;
 return FText::FromString(UTF8_TO_TCHAR(MoonfallDivineAbilities::RelicStage(God,BossPhase)));
}
float AMoonfallEnemy::GetDivineRelicEnergy() const
{
 const auto God=bBoss?MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString())):MoonfallDivineAbilities::God::None;
 return FMath::IsFinite(Health)&&Health>0.f&&!IsActorBeingDestroyed()?MoonfallDivineAbilities::RelicEnergy(God,BossPhase):0.f;
}
bool AMoonfallEnemy::RefreshMorvellaBodyStyle()
{
 if(!IsInGameThread()||!bBoss||IsActorBeingDestroyed()||!GetWorld()||GetNetMode()==NM_DedicatedServer
     ||!IsValid(CharacterRig)||!FMath::IsFinite(Health)||Health<=0.f)return false;
 const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 if(!MoonfallDivineAbilities::ValidBustWeight(God,MorvellaFullerBustWeight))return false;
 const FName Alias(TEXT("Body.FullerBust"));
 // The mesh and fitted costume must provide the approved morph. No mesh
 // substitution, bone scaling, physics, or collision modifications.
 return CharacterRig->ExpressionMorphs.Contains(Alias)&&CharacterRig->SetRigExpression(Alias,MorvellaFullerBustWeight);
}

void AMoonfallEnemy::InitializeDivineOrnament()
{
 if(!bBoss||!IsValid(Body)||IsValid(DivineOrnament)||GetNetMode()==NM_DedicatedServer)return;
 // Authored Blueprints keep control over their own crown and animation assets.
 if(GetClass()!=AMoonfallEnemy::StaticClass())return;
 const TCHAR* Name=nullptr;
 if(DivineBossId==FName(TEXT("z_void_reaper")))Name=TEXT("SM_MF_Z_VoidDiadem");
 else if(DivineBossId==FName(TEXT("nyra_eclipse_queen")))Name=TEXT("SM_MF_Nyra_EclipseHalo");
 else if(DivineBossId==FName(TEXT("death_goddess_crimson_reaper")))Name=TEXT("SM_MF_Morvella_GraveCrown");
 // Dom uses only his own approved crown, once supplied; no borrowed mesh.
 else if(DivineBossId==FName(TEXT("heaven_hell_ascendant")) &&
         ActorHasTag(FName(TEXT("MoonfallDivineAuraPreview"))))Name=TEXT("SM_MF_Dom_HellCrown");
 if(!Name)return;
 const FString Package=FString(TEXT("/Game/MoonfallProduction/DivineBosses/Ornaments/"))+Name;
 if(!FPackageName::DoesPackageExist(Package))return;
 UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+Name));
 if(!IsValid(Mesh))return;
 DivineOrnament=NewObject<UStaticMeshComponent>(this,TEXT("DivinePhaseOrnament"));
 if(!IsValid(DivineOrnament))return;
 DivineOrnament->SetupAttachment(Body);
 DivineOrnament->SetAbsolute(false,false,true);
 DivineOrnament->SetRelativeLocation(FVector(0.f,0.f,110.f));
 DivineOrnament->SetStaticMesh(Mesh);
 DivineOrnament->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 DivineOrnament->SetCollisionResponseToAllChannels(ECR_Ignore);
 DivineOrnament->SetGenerateOverlapEvents(false);
 DivineOrnament->SetCanEverAffectNavigation(false);
 DivineOrnament->SetCastShadow(false);
 AddInstanceComponent(DivineOrnament);
 DivineOrnament->RegisterComponent();
 if(!DivineOrnament->IsRegistered()){
  DivineOrnament->DestroyComponent();DivineOrnament=nullptr;return;
 }
 RefreshDivineOrnament();
}

void AMoonfallEnemy::InitializeDivineWings()
{
 if(!bBoss||!IsValid(Body)||IsValid(DivineWings)||GetNetMode()==NM_DedicatedServer||
    GetClass()!=AMoonfallEnemy::StaticClass()||
    !ActorHasTag(FName(TEXT("MoonfallDivineWingPreview"))))return;
 const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 static const TCHAR* const Names[]={TEXT("SM_MF_Z_Wings"),TEXT("SM_MF_Nyra_Wings"),
  TEXT("SM_MF_Morvella_Wings"),TEXT("SM_MF_Dom_Wings")};
 const int32 Index=static_cast<int32>(God)-1;
 if(Index<0||Index>=4)return;
 const FString Name=Names[Index];
 const auto LoadWing=[](const FString& AssetName)->UStaticMesh*
 {
  const FString Package=FString(TEXT("/Game/MoonfallProduction/DivineBosses/Ornaments/"))+AssetName;
  return FPackageName::DoesPackageExist(Package)
   ?LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+AssetName)):nullptr;
 };
 const auto Attach=[this](UStaticMesh* Mesh,FName ComponentName)->UStaticMeshComponent*
 {
  if(!IsValid(Mesh))return nullptr;
  UStaticMeshComponent* Wing=NewObject<UStaticMeshComponent>(this,ComponentName);
  if(!IsValid(Wing))return nullptr;
  Wing->SetupAttachment(Body);
  Wing->SetAbsolute(false,false,true);
  Wing->SetRelativeLocation(FVector(-35.f,0.f,55.f));
  Wing->SetStaticMesh(Mesh);
  Wing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Wing->SetCollisionResponseToAllChannels(ECR_Ignore);
  Wing->SetGenerateOverlapEvents(false);
  Wing->SetCanEverAffectNavigation(false);
  Wing->SetCastShadow(false);
  Wing->SetVisibility(false);
  AddInstanceComponent(Wing);
  Wing->RegisterComponent();
  if(!Wing->IsRegistered()){Wing->DestroyComponent();return nullptr;}
  return Wing;
 };
 UStaticMesh* Left=LoadWing(Name+TEXT("_L"));
 UStaticMesh* Right=LoadWing(Name+TEXT("_R"));
 if(IsValid(Left)&&IsValid(Right))
 {
  DivineWings=Attach(Left,TEXT("DivineWingLeft"));
  DivineRightWing=Attach(Right,TEXT("DivineWingRight"));
  if(IsValid(DivineWings)&&IsValid(DivineRightWing)){
   // Capture our exact original assets before any optional feather work.
   DivineFullWingL=Left;DivineFullWingR=Right;
   return;
  }
  if(IsValid(DivineWings))DivineWings->DestroyComponent();
  if(IsValid(DivineRightWing))DivineRightWing->DestroyComponent();
  DivineWings=nullptr;DivineRightWing=nullptr;
 }
 DivineWings=Attach(LoadWing(Name),TEXT("DivineWingPreview"));
}

void AMoonfallEnemy::RefreshDivineFeathers(bool bActive,bool bReduceMotion,float DeltaSeconds)
{
 const bool bShow=bActive&&IsValid(DivineWings)&&IsValid(DivineRightWing)&&
    DivineWings->IsRegistered()&&DivineRightWing->IsRegistered()&&
    DivineWings->IsVisible()&&DivineRightWing->IsVisible()&&
    ActorHasTag(FName(TEXT("MoonfallDivineFeatherPreview")));
 const auto RestoreFullWings=[this]()
 {
  if(IsValid(DivineFeatherL))DivineFeatherL->SetVisibility(false);
  if(IsValid(DivineFeatherR))DivineFeatherR->SetVisibility(false);
  if(IsValid(DivineWings)&&IsValid(DivineFullWingL)&&DivineWings->GetStaticMesh()==DivineCoreWingL.Get())
   DivineWings->SetStaticMesh(DivineFullWingL.Get());
  if(IsValid(DivineRightWing)&&IsValid(DivineFullWingR)&&DivineRightWing->GetStaticMesh()==DivineCoreWingR.Get())
   DivineRightWing->SetStaticMesh(DivineFullWingR.Get());
 };
 if(!bShow)
 {
  RestoreFullWings();
  if(IsValid(DivineFeatherL))DivineFeatherL->SetVisibility(false);
  if(IsValid(DivineFeatherR))DivineFeatherR->SetVisibility(false);
  DivineFeatherAngle=0.f;DivineFeatherVelocity=0.f;
  return;
 }
 if(!IsValid(DivineFeatherL)||!IsValid(DivineFeatherR))
 {
  RestoreFullWings();
  if(bDivineFeatherLoadAttempted)return;
  bDivineFeatherLoadAttempted=true;
  const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
  static const TCHAR* const Names[]={TEXT("SM_MF_Z_Wings"),TEXT("SM_MF_Nyra_Wings"),
   TEXT("SM_MF_Morvella_Wings"),TEXT("SM_MF_Dom_Wings")};
  const int32 Index=static_cast<int32>(God)-1;
  if(Index<0||Index>=4)return;
  UStaticMesh* Meshes[2]={nullptr,nullptr};
  UStaticMesh* Cores[2]={nullptr,nullptr};
  UStaticMesh* Full[2]={DivineFullWingL.Get(),DivineFullWingR.Get()};
  if(!IsValid(Full[0])||!IsValid(Full[1])||
     DivineWings->GetStaticMesh()!=Full[0]||DivineRightWing->GetStaticMesh()!=Full[1])return;
  for(int32 Side=0;Side<2;++Side)
  {
   const FString Name=FString(Names[Index])+(Side==0?TEXT("_FeatherL"):TEXT("_FeatherR"));
   const FString Package=FString(TEXT("/Game/MoonfallProduction/DivineBosses/Ornaments/"))+Name;
   if(!FPackageName::DoesPackageExist(Package))return;
   Meshes[Side]=LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+Name));
   const FString CoreName=FString(Names[Index])+(Side==0?TEXT("_CoreL"):TEXT("_CoreR"));
   const FString CorePackage=FString(TEXT("/Game/MoonfallProduction/DivineBosses/Ornaments/"))+CoreName;
   if(!FPackageName::DoesPackageExist(CorePackage))return;
   Cores[Side]=LoadObject<UStaticMesh>(nullptr,*(CorePackage+TEXT(".")+CoreName));
   if(!IsValid(Meshes[Side])||!IsValid(Cores[Side]))return;
   if(Meshes[Side]->GetStaticMaterials().Num()!=1||Cores[Side]->GetStaticMaterials().Num()!=1||Full[Side]->GetStaticMaterials().Num()!=1)return;
  }
  for(int32 Side=0;Side<2;++Side)
  {
   UStaticMeshComponent* Feather=NewObject<UStaticMeshComponent>(this,Side==0?FName(TEXT("DivineFeatherLeft")):FName(TEXT("DivineFeatherRight")));
   if(!IsValid(Feather))break;
   Feather->SetupAttachment(Side==0?DivineWings.Get():DivineRightWing.Get());
   Feather->SetRelativeLocation(FVector(0.f,Side==0?-8.f:8.f,28.f));
   Feather->SetStaticMesh(Meshes[Side]);
   Feather->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Feather->SetGenerateOverlapEvents(false);
   Feather->SetCanEverAffectNavigation(false);
   Feather->SetCastShadow(false);
   Feather->SetVisibility(false);
   AddInstanceComponent(Feather);
   Feather->RegisterComponent();
   if(!Feather->IsRegistered()){Feather->DestroyComponent();break;}
   if(Side==0)DivineFeatherL=Feather;else DivineFeatherR=Feather;
  }
  if(!IsValid(DivineFeatherL)||!IsValid(DivineFeatherR))
  {
   if(IsValid(DivineFeatherL))DivineFeatherL->DestroyComponent();
   if(IsValid(DivineFeatherR))DivineFeatherR->DestroyComponent();
   DivineFeatherL=nullptr;DivineFeatherR=nullptr;return;
  }
  DivineCoreWingL=Cores[0];DivineCoreWingR=Cores[1];
 }
 // Never replace an externally changed wing mesh with our preview core.
 if((DivineWings->GetStaticMesh()!=DivineFullWingL.Get()&&DivineWings->GetStaticMesh()!=DivineCoreWingL.Get())||
    (DivineRightWing->GetStaticMesh()!=DivineFullWingR.Get()&&DivineRightWing->GetStaticMesh()!=DivineCoreWingR.Get()))
 {RestoreFullWings();return;}
 if(!IsValid(DivineCoreWingL)||!IsValid(DivineCoreWingR)||
    !DivineFeatherL->IsRegistered()||!DivineFeatherR->IsRegistered()||
    !IsValid(DivineFeatherL->GetStaticMesh())||!IsValid(DivineFeatherR->GetStaticMesh()))
 {RestoreFullWings();return;}
 // Both cores and both feathers must be ready before replacing either full wing.
 if(DivineWings->GetStaticMesh()!=DivineCoreWingL.Get())DivineWings->SetStaticMesh(DivineCoreWingL.Get());
 if(DivineRightWing->GetStaticMesh()!=DivineCoreWingR.Get())DivineRightWing->SetStaticMesh(DivineCoreWingR.Get());
 if(DivineWings->GetStaticMesh()!=DivineCoreWingL.Get()||DivineRightWing->GetStaticMesh()!=DivineCoreWingR.Get())
 {RestoreFullWings();return;}
 const FVector Velocity=GetVelocity();
 const FVector LocalVelocity=Velocity.ContainsNaN()?FVector::ZeroVector:GetActorQuat().UnrotateVector(Velocity);
 const float Target=bReduceMotion||LocalVelocity.ContainsNaN()?0.f:
   FMath::Clamp(float(LocalVelocity.X)/60.f,-10.f,10.f);
 // Fixed small substeps keep this cosmetic damped spring stable at low FPS.
 float Remaining=FMath::IsFinite(DeltaSeconds)?FMath::Clamp(DeltaSeconds,0.f,0.1f):0.f;
 if(bReduceMotion||!FMath::IsFinite(DivineFeatherAngle)||!FMath::IsFinite(DivineFeatherVelocity))
 {DivineFeatherAngle=0.f;DivineFeatherVelocity=0.f;Remaining=0.f;}
 for(int32 I=0;I<6&&Remaining>0.f;++I)
 {
  const float Dt=FMath::Min(Remaining,1.f/60.f);
  DivineFeatherVelocity=FMath::Clamp(DivineFeatherVelocity+(100.f*(Target-DivineFeatherAngle)-16.f*DivineFeatherVelocity)*Dt,-90.f,90.f);
  DivineFeatherAngle=FMath::Clamp(DivineFeatherAngle+DivineFeatherVelocity*Dt,-12.f,12.f);
  Remaining-=Dt;
 }
 for(int32 Side=0;Side<2;++Side)
 {
  UStaticMeshComponent* Feather=Side==0?DivineFeatherL.Get():DivineFeatherR.Get();
  Feather->SetRelativeRotation(FRotator(0.f,0.f,(Side==0?-1.f:1.f)*DivineFeatherAngle));
  if(Feather->GetNumMaterials()==1)
  {
   UMaterialInterface* DesiredMaterial=IsValid(DivineWingGlow)?DivineWingGlow.Get():
      IsValid(Feather->GetStaticMesh())?Feather->GetStaticMesh()->GetMaterial(0):nullptr;
   if(Feather->GetMaterial(0)!=DesiredMaterial)Feather->SetMaterial(0,DesiredMaterial);
  }
  // The core omits this vane, so keep it visible at rest and in reduced motion.
  Feather->SetVisibility(true);
 }
}

void AMoonfallEnemy::RefreshDivineWings(bool bEncounterActive,float DeltaSeconds,bool bReduceMotion,const FMoonfallDivinePoseSnapshot* RenderSnapshot)
{
 // A split pair is atomic: never display half a pair if registration is lost.
 if(!IsValid(DivineWings)||!DivineWings->IsRegistered()||
    (DivineRightWing!=nullptr&&(!IsValid(DivineRightWing)||!DivineRightWing->IsRegistered())))
 {
  if(IsValid(DivineWings))DivineWings->SetVisibility(false);
  DisplayedDivineWingPhase=0;
  if(IsValid(DivineRightWing))DivineRightWing->SetVisibility(false);
  RefreshDivineFeathers(false,true,0.f);
  return;
 }
 const bool bVisible=bEncounterActive&&bBoss&&FMath::IsFinite(Health)&&Health>0.f&&
    !IsActorBeingDestroyed()&&ActorHasTag(FName(TEXT("MoonfallDivineWingPreview")));
 if(DivineWings->IsVisible()!=bVisible)DivineWings->SetVisibility(bVisible);
 if(IsValid(DivineRightWing)&&DivineRightWing->IsVisible()!=bVisible)DivineRightWing->SetVisibility(bVisible);
 if(!bVisible){
  DisplayedDivineWingPhase=0;
  if(IsValid(DivineWingGlow)){
   DivineWingGlow->SetScalarParameterValue(FName(TEXT("SignatureActive")),0.f);
   DivineWingGlow->SetScalarParameterValue(FName(TEXT("TransitionActive")),0.f);
  }
  RefreshDivineFeathers(false,true,0.f);return;
 }
 const int32 Phase=FMath::Clamp(BossPhase,1,4);
 const float Size=1.f+0.12f*float(Phase-1);
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 const bool bValidClock=FMath::IsFinite(Now)&&Now>=0.f;
 const bool bTransition=bValidClock&&IsDivinePhaseTransition(Now);
 const bool bCast=bValidClock&&!bTransition&&bDivineSignatureActive&&
    FMath::IsFinite(WindupEndsAt)&&WindupEndsAt>Now;
 // Bilateral static mesh: a span compression preview, not articulated
 // bones or physical feather movement. Never modify the root or hitbox.
 const auto TransitionGod=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 const auto Choreography=MoonfallDivineTransitionVisual::Sample(static_cast<int>(TransitionGod),
    bTransition?BossPhaseMessageUntil-Now:0.f,MoonfallBossPhase::TransitionSeconds,bReduceMotion);
 // Existing wing preview remains compatible; the combat pose opt-in adds
 // committed-move choreography without introducing any skeletal dependency.
 const bool bCombatChoreography=ActorHasTag(FName(TEXT("MoonfallDivineCombatPosePreview")));
 const auto CombatSnapshot=bCombatChoreography&&!bTransition&&!bReduceMotion&&RenderSnapshot
    ?*RenderSnapshot:FMoonfallDivinePoseSnapshot{};
 const auto& A=CombatSnapshot.Combat;
 const auto& R=CombatSnapshot.Recovery;
 const auto CombatWings=MoonfallDivineCombatVisual::SampleWings(TransitionGod,
    {A.Charge,A.Brace,A.Reach,A.Sweep,A.Lift},{R.Release,R.Settle,R.Recoil},bReduceMotion);
 const bool bRecovering=CombatSnapshot.Stage==EMoonfallDivinePoseStage::Recovery;
 const float Span=bTransition?Choreography.Span:
    bCombatChoreography?CombatWings.Span:(!bReduceMotion&&bCast?1.08f:1.f);
 const bool bArticulated=IsValid(DivineRightWing);
 // Separate preview instances only; never mutate an authored shared material.
 if(ActorHasTag(FName(TEXT("MoonfallDivineWingGlowPreview"))))
 {
  if(DivineWingGlowPhase!=Phase)
  {
   // Do not carry a previous form's material into a missing preview asset.
   if(IsValid(DivineWingGlow))
   {
    if(DivineWings->GetMaterial(0)==DivineWingGlow.Get())DivineWings->SetMaterial(0,nullptr);
    if(bArticulated&&DivineRightWing->GetMaterial(0)==DivineWingGlow.Get())DivineRightWing->SetMaterial(0,nullptr);
   }
   DivineWingGlow=nullptr;
   const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
   static const TCHAR* const Profiles[][4]={
    {TEXT("ZVoid"),TEXT("ZAstral"),TEXT("ZSovereign"),TEXT("ZEternal")},
    {TEXT("NyraLunar"),TEXT("NyraAscendant"),TEXT("NyraEclipse"),TEXT("NyraEternal")},
    {TEXT("MorvellaCrimson"),TEXT("MorvellaSoul"),TEXT("MorvellaAscendant"),TEXT("MorvellaFinal")},
    {TEXT("DomHeaven"),TEXT("DomInfernal"),TEXT("DomAbyss"),TEXT("DomHellvoid")}
   };
   const int32 Index=static_cast<int32>(God)-1;
   if(Index>=0&&Index<4&&DivineWings->GetNumMaterials()==1&&
       (!bArticulated||DivineRightWing->GetNumMaterials()==1))
   {
    const FString Name=FString(TEXT("M_MF_AuraPreview_"))+Profiles[Index][Phase-1];
    const FString Package=FString(TEXT("/Game/MoonfallProduction/DivineBosses/AuraPreview/"))+Name;
    if(FPackageName::DoesPackageExist(Package))
    {
     if(UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,*(Package+TEXT(".")+Name)))
     {
      if(UMaterialInstanceDynamic* Glow=UMaterialInstanceDynamic::Create(Material,DivineWings))
      {
       DivineWingGlow=Glow;
       DivineWings->SetMaterial(0,Glow);
       if(bArticulated)DivineRightWing->SetMaterial(0,Glow);
      }
     }
    }
   }
   DivineWingGlowPhase=Phase;
  }
  if(IsValid(DivineWingGlow))
  {
   const float Strength=MoonfallDivineAbilities::RelicGlow(0.15f+0.12f*float(Phase-1),
       IsDivineRelicSurgeActive(Now),.28f);
   DivineWingGlow->SetScalarParameterValue(FName(TEXT("AuraStrength")),Strength);
   DivineWingGlow->SetScalarParameterValue(FName(TEXT("SignatureActive")),
      bCombatChoreography?CombatWings.Energy:(!bReduceMotion&&bCast?1.f:0.f));
   DivineWingGlow->SetScalarParameterValue(FName(TEXT("TransitionActive")),Choreography.Energy);
  }
 }
 else
 {
  // Removing the opt-in tag restores the mesh's own material.
  if(IsValid(DivineWingGlow))
  {
   if(DivineWings->GetMaterial(0)==DivineWingGlow.Get())DivineWings->SetMaterial(0,nullptr);
   if(bArticulated&&DivineRightWing->GetMaterial(0)==DivineWingGlow.Get())DivineRightWing->SetMaterial(0,nullptr);
  }
  DivineWingGlow=nullptr;
  DivineWingGlowPhase=0;
 }

 const FVector Target(Size,Size*(bArticulated&&!bCombatChoreography?1.f:Span),Size);
 const float Step=FMath::IsFinite(DeltaSeconds)?FMath::Clamp(DeltaSeconds,0.f,0.1f):0.f;
 const FVector Current=DivineWings->GetRelativeScale3D();
 const FVector Desired=(bReduceMotion||DisplayedDivineWingPhase==0||Current.ContainsNaN())
    ?Target:FMath::VInterpTo(Current,Target,Step,5.f);
 if(!Current.Equals(Desired,0.001f))DivineWings->SetRelativeScale3D(Desired);
 if(bArticulated)
 {
  const float Fold=bTransition?Choreography.Fold:
     bCombatChoreography?CombatWings.Fold:(!bReduceMotion&&bCast?-12.f:0.f);
  // Bounded cosmetic secondary motion; no physics bodies, additional tick
  // or changes to collision. Sample velocity in the actor's local frame.
  const FVector Velocity=GetVelocity();
  const FVector Local=Velocity.ContainsNaN()?FVector::ZeroVector:
     GetActorQuat().UnrotateVector(Velocity);
  const bool bMotion=!bReduceMotion&&bValidClock&&!bTransition&&!bCast&&!bRecovering;
  const float Travel=bMotion&&!Local.ContainsNaN()
    ?FMath::Clamp(float(Local.X)/600.f,-1.f,1.f):0.f;
  const float SideTravel=bMotion&&!Local.ContainsNaN()
    ?FMath::Clamp(float(Local.Y)/600.f,-1.f,1.f):0.f;
  const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
  static constexpr float Amplitudes[]={2.5f,3.5f,1.8f,4.f};
  const int32 Index=static_cast<int32>(God)-1;
  const float Amplitude=Index>=0&&Index<4?Amplitudes[Index]:0.f;
  // Slow movement with per-actor phase offset; wrap time to avoid loss of precision.
  const float Wave=bMotion?FMath::Sin(FMath::Fmod(Now,20.f)*PI*0.6f+
    float(GetUniqueID()%16u)*0.392699f)*Amplitude:0.f;
  for(int32 Side=0;Side<2;++Side)
  {
   UStaticMeshComponent* Wing=Side==0?DivineWings.Get():DivineRightWing.Get();
   const float Sign=Side==0?-1.f:1.f;
   const FRotator Goal(Travel*4.f,Sign*Fold+SideTravel*5.f,
      Sign*(Wave+Travel*3.f));
   const FRotator Rotation=Wing->GetRelativeRotation();
   const bool bSnap=bReduceMotion||DisplayedDivineWingPhase==0||Rotation.ContainsNaN();
   const FRotator Next=bSnap?Goal:FMath::RInterpTo(Rotation,Goal,Step,5.f);
   if(!Rotation.Equals(Next,0.01f))Wing->SetRelativeRotation(Next);
   if(Side==1)
   {
    const FVector Old=Wing->GetRelativeScale3D();
    const FVector New=(bSnap||Old.ContainsNaN())?Target:FMath::VInterpTo(Old,Target,Step,5.f);
    if(!Old.Equals(New,0.001f))Wing->SetRelativeScale3D(New);
   }
  }
 }
 DisplayedDivineWingPhase=Phase;
 RefreshDivineFeathers(true,bReduceMotion,Step);
}

void AMoonfallEnemy::RefreshDivineTrails(bool bActive,bool bReduceMotion,const MoonfallDivineCombatVisual::ParticlePose* Choreography)
{
 const auto Motion=Choreography?*Choreography:MoonfallDivineCombatVisual::ParticlePose{};
 const bool bShow=bActive&&!bReduceMotion&&bBoss&&IsValid(DivineWings)&&
    DivineWings->IsRegistered()&&DivineWings->IsVisible()&&IsValid(DivineOrnament)&&
    DivineOrnament->IsRegistered()&&DivineOrnament->IsVisible()&&FMath::IsFinite(Health)&&Health>0.f&&!IsActorBeingDestroyed()&&
    GetNetMode()!=NM_DedicatedServer&&
    ActorHasTag(FName(TEXT("MoonfallDivineTrailPreview")));
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 if(!bShow||bDivineTrailsCreationFailed||!FMath::IsFinite(Now)||Now<0.f)
 {
  if(IsValid(DivineTrails))DivineTrails->SetVisibility(false);
  return;
 }
 UMaterialInterface* Material=DivineOrnament->GetMaterial(0);
 if(!IsValid(Material))
 {
  if(IsValid(DivineTrails))DivineTrails->SetVisibility(false);
  return;
 }
 if(!IsValid(DivineTrails))
 {
  if(bDivineTrailsCreationFailed)return;
  if(!IsValid(AttackTellMarker)||!IsValid(AttackTellMarker->GetStaticMesh()))return;
  DivineTrails=NewObject<UInstancedStaticMeshComponent>(this,TEXT("DivineWingEnergy"));
  if(!IsValid(DivineTrails)){bDivineTrailsCreationFailed=true;return;}
  DivineTrails->SetupAttachment(Body);
  DivineTrails->SetAbsolute(true,true,true);
  DivineTrails->SetStaticMesh(AttackTellMarker->GetStaticMesh());
  DivineTrails->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  DivineTrails->SetCollisionResponseToAllChannels(ECR_Ignore);
  DivineTrails->SetGenerateOverlapEvents(false);
  DivineTrails->SetCanEverAffectNavigation(false);
  DivineTrails->SetCastShadow(false);
  DivineTrails->SetVisibility(false);
  AddInstanceComponent(DivineTrails);
  DivineTrails->RegisterComponent();
  if(!DivineTrails->IsRegistered()){
   bDivineTrailsCreationFailed=true;
   DivineTrails->DestroyComponent();DivineTrails=nullptr;return;
  }
 }
 if(!DivineTrails->IsRegistered()){DivineTrails->SetVisibility(false);return;}
 if(DivineTrails->GetMaterial(0)!=Material)DivineTrails->SetMaterial(0,Material);
 const int32 Phase=FMath::Clamp(BossPhase,1,4);
 const int32 PerSide=Phase+2;
 const int32 Count=2*PerSide;
 // Approximate the wing silhouette in local space; never infer a hitbox.
 const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 static constexpr float Spans[]={190.f,175.f,165.f,220.f};
 const int32 Index=static_cast<int32>(God)-1;
 if(Index<0||Index>=4){DivineTrails->SetVisibility(false);return;}
 if(DivineTrails->GetInstanceCount()!=Count)
 {
  DivineTrails->SetVisibility(false);
  DivineTrails->ClearInstances();
  for(int32 I=0;I<Count;++I)DivineTrails->AddInstance(FTransform::Identity);
  if(DivineTrails->GetInstanceCount()!=Count){
   DivineTrails->ClearInstances();bDivineTrailsCreationFailed=true;return;
  }
 }
 const float Clock=FMath::Fmod(Now,20.f);
 for(int32 I=0;I<Count;++I)
 {
  const bool bRight=I>=PerSide;
  const float Sign=bRight?1.f:-1.f;
  const float Progress=FMath::Fmod(Clock*0.4f+float(I%PerSide)/float(PerSide),1.f);
  const UStaticMeshComponent* Wing=bRight&&IsValid(DivineRightWing)?DivineRightWing.Get():DivineWings.Get();
  const FTransform& WingTransform=Wing->GetComponentTransform();
  if(WingTransform.ContainsNaN()){DivineTrails->SetVisibility(false);return;}
  const FVector Position=WingTransform.TransformPosition(FVector(-30.f-40.f*Progress,
    Sign*Spans[Index]*(0.35f+0.55f*Progress)*Motion.TrailLength,35.f+25.f*Progress));
  if(Position.ContainsNaN()){DivineTrails->SetVisibility(false);return;}
  const float Size=0.035f*(1.f-0.65f*Progress)*Motion.TrailSize;
  const FTransform Pose(WingTransform.GetRotation(),Position,FVector(Size*3.f,Size,Size));
  if(!DivineTrails->UpdateInstanceTransform(I,Pose,true,I==Count-1,true))
  {DivineTrails->SetVisibility(false);return;}
 }
 DivineTrails->SetVisibility(true);
}

void AMoonfallEnemy::RefreshDivineEmbers(bool bActive,bool bReduceMotion,const MoonfallDivineCombatVisual::ParticlePose* Choreography)
{
 const auto Motion=Choreography?*Choreography:MoonfallDivineCombatVisual::ParticlePose{};
 const bool bShow=bActive&&!bReduceMotion&&bBoss&&IsValid(DivineOrnament)&&
    DivineOrnament->IsRegistered()&&DivineOrnament->IsVisible()&&FMath::IsFinite(Health)&&Health>0.f&&
    !IsActorBeingDestroyed()&&GetNetMode()!=NM_DedicatedServer&&
    ActorHasTag(FName(TEXT("MoonfallDivineEmberPreview")));
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 if(!bShow||bDivineEmbersCreationFailed||!FMath::IsFinite(Now)||Now<0.f)
 {
  if(IsValid(DivineEmbers))DivineEmbers->SetVisibility(false);
  return;
 }
 UMaterialInterface* Material=DivineOrnament->GetMaterial(0);
 if(!IsValid(Material))
 {
  if(IsValid(DivineEmbers))DivineEmbers->SetVisibility(false);
  return;
 }
 if(!IsValid(DivineEmbers))
 {
  if(bDivineEmbersCreationFailed)return;
  if(!IsValid(AttackTellMarker)||!IsValid(AttackTellMarker->GetStaticMesh()))return;
  DivineEmbers=NewObject<UInstancedStaticMeshComponent>(this,TEXT("DivineCrownEmbers"));
  if(!IsValid(DivineEmbers)){bDivineEmbersCreationFailed=true;return;}
  DivineEmbers->SetupAttachment(DivineOrnament);
  DivineEmbers->SetStaticMesh(AttackTellMarker->GetStaticMesh());
  DivineEmbers->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  DivineEmbers->SetCollisionResponseToAllChannels(ECR_Ignore);
  DivineEmbers->SetGenerateOverlapEvents(false);
  DivineEmbers->SetCanEverAffectNavigation(false);
  DivineEmbers->SetCastShadow(false);
  DivineEmbers->SetMaterial(0,Material);
  DivineEmbers->SetVisibility(false);
  AddInstanceComponent(DivineEmbers);
  DivineEmbers->RegisterComponent();
  if(!DivineEmbers->IsRegistered()){
   bDivineEmbersCreationFailed=true;
   DivineEmbers->DestroyComponent();DivineEmbers=nullptr;return;
  }
 }
 if(!DivineEmbers->IsRegistered()){DivineEmbers->SetVisibility(false);return;}
 if(DivineEmbers->GetMaterial(0)!=Material)DivineEmbers->SetMaterial(0,Material);
 const int32 Phase=FMath::Clamp(BossPhase,1,4);
 const int32 Count=4+2*Phase;
 if(DivineEmbers->GetInstanceCount()!=Count)
 {
  DivineEmbers->SetVisibility(false);
  DivineEmbers->ClearInstances();
  for(int32 I=0;I<Count;++I)DivineEmbers->AddInstance(FTransform::Identity);
  if(DivineEmbers->GetInstanceCount()!=Count){
   DivineEmbers->ClearInstances();bDivineEmbersCreationFailed=true;return;
  }
 }
 const float Clock=FMath::Fmod(Now,120.f);
 for(int32 I=0;I<Count;++I)
 {
  const float Angle=2.f*PI*float(I)/float(Count)+Clock*(18.f*PI/120.f);
  const float Rise=FMath::Fmod(Clock*0.5f+float(I)/float(Count),1.f);
  const float Radius=(28.f+8.f*Rise)*Motion.EmberRadius;
  const FVector Position(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,10.f+Rise*45.f*Motion.EmberRise);
  const float Size=(0.025f+0.015f*(1.f-Rise))*Motion.EmberSize;
  const FTransform Pose(FRotator(0.f,Angle*180.f/PI,0.f),Position,FVector(Size,Size,Size*2.f));
  if(!DivineEmbers->UpdateInstanceTransform(I,Pose,false,I==Count-1,true))
  {DivineEmbers->SetVisibility(false);return;}
 }
 DivineEmbers->SetVisibility(true);
}

void AMoonfallEnemy::RefreshDivineOrnament(const FMoonfallDivinePoseSnapshot* RenderSnapshot)
{
 if(!IsValid(DivineOrnament)||!DivineOrnament->IsRegistered())return;
 const bool bVisible=bBoss&&FMath::IsFinite(Health)&&Health>0.f&&!IsActorBeingDestroyed();
 if(DivineOrnament->IsVisible()!=bVisible)DivineOrnament->SetVisibility(bVisible);
 if(!bVisible){
  if(IsValid(DivineCrownGlow)&&DivineOrnament->GetMaterial(0)==DivineCrownGlow.Get())
   for(const FName Control:{FName(TEXT("SignatureActive")),FName(TEXT("TransitionActive")),FName(TEXT("FlameMotion"))})
    DivineCrownGlow->SetScalarParameterValue(Control,0.f);
  return;
 }
 const bool bAuraEnabled=ActorHasTag(FName(TEXT("MoonfallDivineAuraPreview")));
 const bool bFlameEnabled=bAuraEnabled&&ActorHasTag(FName(TEXT("MoonfallDivineFlamePreview")));
 if(!bAuraEnabled&&IsValid(DivineCrownGlow))
 {
  if(DivineOrnament->GetMaterial(0)==DivineCrownGlow.Get())DivineOrnament->SetMaterial(0,nullptr);
  DivineCrownGlow=nullptr;
 }

 // Refresh only the installed private preview material; never authored shared assets.
 const float PoseNow=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
 const bool bClock=FMath::IsFinite(PoseNow)&&PoseNow>=0.f;
 const AMoonfallHeroPawn* PoseViewer=CachedHero.Get();
 const bool bStaticPose=!RenderSnapshot||!bClock||!IsValid(PoseViewer)||!PoseViewer->IsPlayerControlled()||
    PoseViewer->IsActorBeingDestroyed()||PoseViewer->bReduceMotion||
    !FMath::IsFinite(PoseViewer->Health)||PoseViewer->Health<=0.f;
 const bool bTransition=bClock&&IsDivinePhaseTransition(PoseNow);
 const bool bCast=!bStaticPose&&!bTransition&&bDivineSignatureActive&&
    FMath::IsFinite(WindupEndsAt)&&WindupEndsAt>PoseNow;
 const auto PoseGod=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 const auto CrownPose=MoonfallDivineTransitionVisual::Sample(static_cast<int>(PoseGod),
    bTransition?BossPhaseMessageUntil-PoseNow:0.f,MoonfallBossPhase::TransitionSeconds,bStaticPose);
 const bool bCombatChoreography=bAuraEnabled&&ActorHasTag(FName(TEXT("MoonfallDivineCombatPosePreview")));
 const auto Snapshot=bCombatChoreography&&!bTransition&&!bStaticPose&&RenderSnapshot?*RenderSnapshot:FMoonfallDivinePoseSnapshot{};
 const auto& A=Snapshot.Combat;
 const auto& R=Snapshot.Recovery;
 const auto CombatCrown=MoonfallDivineCombatVisual::SampleCrown(PoseGod,
    {A.Charge,A.Brace,A.Reach,A.Sweep,A.Lift},{R.Release,R.Settle,R.Recoil},bStaticPose);
 const float Scale=bTransition?CrownPose.CrownScale:CombatCrown.Scale;
 const float Signature=bCombatChoreography?CombatCrown.Energy:(bCast?1.f:0.f);
 const float FlameMotion=bFlameEnabled&&!bStaticPose?1.f:0.f;
 const auto ApplyCrownSignals=[&](UMaterialInstanceDynamic* Aura){
  const float BaseStrength=.25f+.15f*float(FMath::Clamp(BossPhase,1,4)-1);
  Aura->SetScalarParameterValue(FName(TEXT("AuraStrength")),
      MoonfallDivineAbilities::RelicGlow(BaseStrength,RenderSnapshot&&IsDivineRelicSurgeActive(PoseNow),.25f));
  Aura->SetScalarParameterValue(FName(TEXT("TransitionActive")),CrownPose.Energy);
  Aura->SetScalarParameterValue(FName(TEXT("SignatureActive")),Signature);
  Aura->SetScalarParameterValue(FName(TEXT("FlameMotion")),FlameMotion);
 };
 if(bAuraEnabled)
 {
  const FVector CrownScale((1.f+0.15f*float(FMath::Clamp(BossPhase,1,4)-1))*Scale);
  if(!DivineOrnament->GetRelativeScale3D().Equals(CrownScale,0.001f))DivineOrnament->SetRelativeScale3D(CrownScale);
  if(IsValid(DivineCrownGlow)&&DivineOrnament->GetNumMaterials()==1&&
     DivineOrnament->GetMaterial(0)==DivineCrownGlow.Get())ApplyCrownSignals(DivineCrownGlow.Get());
 }
 if(DisplayedDivineOrnamentPhase==BossPhase&&bLastCrownAuraEnabled==bAuraEnabled&&bLastCrownFlameEnabled==bFlameEnabled)return;
 if(IsValid(DivineCrownGlow))
 {
  if(DivineOrnament->GetMaterial(0)==DivineCrownGlow.Get())DivineOrnament->SetMaterial(0,nullptr);
  DivineCrownGlow=nullptr;
 }
 bLastCrownAuraEnabled=bAuraEnabled;bLastCrownFlameEnabled=bFlameEnabled;
 // Discrete, non-flashing phase silhouette. Only the ornament scales.
 const int32 Phase=FMath::Clamp(BossPhase,1,4);
 DivineOrnament->SetRelativeScale3D(FVector((1.f+0.15f*float(Phase-1))*(bAuraEnabled?Scale:1.f)));
 // Only the native, separately generated ornament is eligible. Never
 // replace a body material or a Blueprint-owned ornament. Preview assets
 // are opt-in via a tag; missing materials retain the authored finish.
 if(ActorHasTag(FName(TEXT("MoonfallDivineAuraPreview"))) &&
    DivineOrnament->GetNumMaterials()==1)
 {
  const TCHAR* Profile=nullptr;
  static const TCHAR* const Profiles[][4]={
   {TEXT("ZVoid"),TEXT("ZAstral"),TEXT("ZSovereign"),TEXT("ZEternal")},
   {TEXT("NyraLunar"),TEXT("NyraAscendant"),TEXT("NyraEclipse"),TEXT("NyraEternal")},
   {TEXT("MorvellaCrimson"),TEXT("MorvellaSoul"),TEXT("MorvellaAscendant"),TEXT("MorvellaFinal")},
   {TEXT("DomHeaven"),TEXT("DomInfernal"),TEXT("DomAbyss"),TEXT("DomHellvoid")}
  };
  const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
  const int32 Index=static_cast<int32>(God)-1;
  if(Index>=0&&Index<UE_ARRAY_COUNT(Profiles))Profile=Profiles[Index][Phase-1];
  if(Profile)
  {
   const FString Directory=TEXT("/Game/MoonfallProduction/DivineBosses/AuraPreview/");
   FString Name=FString(TEXT("M_MF_AuraPreview_"))+Profile;
   if(ActorHasTag(FName(TEXT("MoonfallDivineFlamePreview"))))
   {
    const FString FlameName=FString(TEXT("M_MF_FlamePreview_"))+Profile;
    if(FPackageName::DoesPackageExist(Directory+FlameName))Name=FlameName;
   }
   const FString Package=Directory+Name;
   if(FPackageName::DoesPackageExist(Package))
   {
    if(UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,*(Package+TEXT(".")+Name)))
    {
     if(UMaterialInstanceDynamic* Aura=UMaterialInstanceDynamic::Create(Material,DivineOrnament))
     {
      Aura->SetScalarParameterValue(FName(TEXT("AuraStrength")),0.25f+0.15f*float(Phase-1));
      ApplyCrownSignals(Aura);
      DivineCrownGlow=Aura;
      DivineOrnament->SetMaterial(0,Aura);
     }
    }
   }
  }
 }
 DisplayedDivineOrnamentPhase=BossPhase;
}

void AMoonfallEnemy::ClearDivineFootprint()
{
 if(IsValid(DivineFootprintMesh)&&DivineFootprintMesh->IsVisible()){
  DivineFootprintMesh->SetVisibility(false);
  DivineFootprintMesh->ClearInstances();
 }
}
void AMoonfallEnemy::ShowDivineFootprint()
{
 ClearDivineFootprint();
 if(!bDivineSignatureActive||GetNetMode()==NM_DedicatedServer
    ||!IsValid(Body)||!IsValid(AttackTellMarker)||!AttackTellMarker->GetStaticMesh()
    ||DivineSignatureCenter.ContainsNaN()||DivineSignatureForward.ContainsNaN()
    ||!FMath::IsFinite(DivineSignatureRadius)||!FMath::IsFinite(DivineSignatureInnerRadius))return;
 if(!IsValid(DivineFootprintMesh)){
  DivineFootprintMesh=NewObject<UInstancedStaticMeshComponent>(this,TEXT("DivineHazardOutline"));
  if(!IsValid(DivineFootprintMesh))return;
  DivineFootprintMesh->SetupAttachment(Body);
  DivineFootprintMesh->SetAbsolute(true,true,true);
  DivineFootprintMesh->SetStaticMesh(AttackTellMarker->GetStaticMesh());
  DivineFootprintMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  DivineFootprintMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
  DivineFootprintMesh->SetGenerateOverlapEvents(false);
  DivineFootprintMesh->SetCanEverAffectNavigation(false);
  DivineFootprintMesh->SetCastShadow(false);
  DivineFootprintMesh->SetVisibility(false);
  AddInstanceComponent(DivineFootprintMesh);
  DivineFootprintMesh->RegisterComponent();
  DivineFootprintMesh->SetWorldTransform(FTransform::Identity);
 }
 const FVector Center=DivineSignatureCenter-FVector(0,0,55);
 const FVector Side(-DivineSignatureForward.Y,DivineSignatureForward.X,0);
 const auto Segment=[this](const FVector& A,const FVector& B){
  const FVector D=B-A;
  const double Length=D.Size();
  if(!FMath::IsFinite(Length)||Length<=0.1)return;
  DivineFootprintMesh->AddInstance(FTransform(D.Rotation(),(A+B)*0.5,
    FVector(Length/100.0,0.065,0.045)),true);
 };
 const auto Circle=[&](const FVector& C,double Radius,int Count){
  if(Radius<=0||Count<3)return;
  for(int I=0;I<Count;++I){
   const double A=2.0*PI*I/Count,B=2.0*PI*(I+1)/Count;
   Segment(C+FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,0),
           C+FVector(FMath::Cos(B)*Radius,FMath::Sin(B)*Radius,0));
  }
 };
 if(DivineSignatureShape==MoonfallDivineAbilities::Shape::Radial){
  Circle(Center,DivineSignatureRadius,48);
  Circle(Center,DivineSignatureInnerRadius,32);
 }else{
  const auto Discs=MoonfallDivineAbilities::Circles(DivineSignatureShape,DivineSignatureRadius,DivineSignatureInnerRadius);
  for(int I=0;I<Discs.Count;++I){
   const auto& D=Discs.Discs[I];
   Circle(Center+DivineSignatureForward*D.X+Side*D.Y,D.Radius,32);
  }
  const auto Rects=MoonfallDivineAbilities::Rectangles(DivineSignatureShape,DivineSignatureRadius,DivineSignatureInnerRadius);
  for(int I=0;I<Rects.Count;++I){
   const auto& R=Rects.Boxes[I];
   const FVector C=Center+DivineSignatureForward*R.X+Side*R.Y;
   const FVector U=DivineSignatureForward*R.HalfX,V=Side*R.HalfY;
   const FVector P[]={C-U-V,C+U-V,C+U+V,C-U+V};
   for(int J=0;J<4;++J)Segment(P[J],P[(J+1)%4]);
  }
 }
 DivineFootprintMesh->SetVisibility(DivineFootprintMesh->GetInstanceCount()>0);
}

void AMoonfallEnemy::ClearDivineRecoveryPose()
{
 LastDivineVisualMove=NAME_None;
 LastDivineVisualOutcome=EMoonfallDivineVisualOutcome::None;
 LastDivineVisualAt=-1.f;
 bLastDivineVisualRelicSurge=false;
}

void AMoonfallEnemy::RecordDivineRecoveryPose(FName Move, EMoonfallDivineVisualOutcome Outcome, bool bRelicSurge)
{
 ClearDivineRecoveryPose();
 if(Move.IsNone()||!GetWorld()||GetNetMode()==NM_DedicatedServer||
    !FMath::IsFinite(Health)||Health<=0.f||IsActorBeingDestroyed()||
    !ActorHasTag(FName(TEXT("MoonfallDivineCombatPosePreview"))))return;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.f||IsDivinePhaseTransition(Now))return;
 LastDivineVisualMove=Move;
 LastDivineVisualOutcome=Outcome;
 LastDivineVisualAt=Now;
 bLastDivineVisualRelicSurge=bRelicSurge;
}

void AMoonfallEnemy::ClearCommittedSupportAction() {
 bSupportCastCommitted=false;
 bSupportWardCommitted=false;
 LockedSupportTarget.Reset();
}

void AMoonfallEnemy::CancelDivineSignature() {
 ClearCommittedSupportAction();
 ClearDivineFootprint();
 if (!bDivineSignatureActive) return;
 // Blueprint events are synchronous and may inspect this actor. Publish
 // inactive state first, then notify exactly once with the captured move.
 const FName InterruptedMove = ActiveDivineMoveId;
 const bool bInterruptedRelic=bCommittedRelicSurge;
 bCommittedRelicSurge=false;
 bDivineSignatureActive = false;
 CommittedDivineIndex=-1;
 ActiveDivineMoveId = NAME_None;
 RecordDivineRecoveryPose(InterruptedMove,EMoonfallDivineVisualOutcome::Interrupted,bInterruptedRelic);
 OnDivineAttackInterrupted(InterruptedMove);
}

void AMoonfallEnemy::ApplyPostureDamage(float Amount) {
 if (bResolvingPosture || !FMath::IsFinite(Health) || IsActorBeingDestroyed()) return;
 TGuardValue<bool> PostureGuard(bResolvingPosture, true);
 if (Health <= 0.f || !GetWorld() || !FMath::IsFinite(Amount) || Amount <= 0.f
     || !FMath::IsFinite(MaxPosture) || MaxPosture <= 0.f) return;
 const float Now = GetWorld()->GetTimeSeconds();
 // Reject invalid posture timers rather than accidentally breaking a boss for free.
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(PostureBrokenUntil)
     || !FMath::IsFinite(NextPostureBreakAllowedAt)) return;
 if (Now < PostureBrokenUntil || Now < NextPostureBreakAllowedAt) return;
 if (!FMath::IsFinite(Posture)) Posture = 0.f;
 Posture = FMath::Clamp(Posture + Amount, 0.f, MaxPosture);
 PostureRecoveryStartsAt = Now + (FMath::IsFinite(PosturePressureRecoveryDelaySeconds)
   ? FMath::Clamp(PosturePressureRecoveryDelaySeconds, 0.f, 5.f) : 3.f);
 OnPostureChanged(Posture, MaxPosture);
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if (!FMath::IsFinite(Posture) || !FMath::IsFinite(MaxPosture) || MaxPosture <= 0.f) return;
 if (Posture < MaxPosture) return;
 // Break interrupts current attacks and exposes the enemy for a finite window.
 Posture = 0.f;
 const float VulnerabilitySeconds = bBoss ? 1.5f : (bElite ? 2.f : 2.5f);
 PostureBrokenUntil = Now + VulnerabilitySeconds;
 // Broken stance cannot retain a directional guard across recovery.
 SwordGuardAngle = -1;
 SwordGuardUntil = -1.f;
 CancelDivineSignature();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 bPostureFinisherAvailable = true;
 PostureBreakCount = FMath::Min(PostureBreakCount + 1, 100000);
 if (bBoss && FMath::IsFinite(BasePostureAtSpawn) && BasePostureAtSpawn > 0.f) {
  const float Growth = FMath::IsFinite(BossPostureGrowthPerBreak)
    ? FMath::Clamp(BossPostureGrowthPerBreak, 0.f, 0.5f) : 0.f;
  const float Cap = FMath::IsFinite(BossPostureGrowthCap)
    ? FMath::Clamp(BossPostureGrowthCap, 1.f, 3.f) : 1.f;
  MaxPosture = FMath::Min(10000.f, BasePostureAtSpawn
    * FMath::Min(Cap, 1.f + Growth * FMath::Min(PostureBreakCount, 100)));
 }
 // Bosses cannot be immediately chained into another posture break after recovery.
 if (bBoss && FMath::IsFinite(BossPostureBreakRecoverySeconds))
  NextPostureBreakAllowedAt = PostureBrokenUntil
    + FMath::Clamp(BossPostureBreakRecoverySeconds, 0.f, 6.f);
 if (!FMath::IsFinite(HitReactionEndsAt)) HitReactionEndsAt = Now;
 if (!FMath::IsFinite(NextAttackAt)) NextAttackAt = Now;
 HitReactionEndsAt = FMath::Max(HitReactionEndsAt, PostureBrokenUntil);
 bCompanionAttackCommitted = false;
 LockedCompanionTarget.Reset();
 CommittedSwordAngle = -1;
 LockedAttackDirection = FVector::ZeroVector;
 WindupEndsAt = -1.f;
 BossWarningEndTime = -1.f;
 // A posture break cancels the warning instantly, without waiting for Tick.
 if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
  AttackTellMarker->SetVisibility(false);
 bComboSecondHitPending = false;
 bComboSecondHitActive = false;
 NextAttackAt = FMath::Max(NextAttackAt, PostureBrokenUntil + 0.35f);
 bHasCachedNavigationWaypoint = false;
 CachedWaypoint = FVector::ZeroVector;
 OnPostureChanged(Posture, MaxPosture);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 OnPostureBroken(VulnerabilitySeconds);
}

void AMoonfallEnemy::RegisterComboMilestone(int32 Stage) {
 if (Stage != 4 && Stage != 8 && Stage != 12) return;
 if (!GetWorld() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(PostureBrokenUntil)) return;
 // Ordinary enemies flinch briefly. Bosses keep their existing attack
 // and posture-break rules instead of being repeatedly stun-locked.
 if (!bBoss && Now >= PostureBrokenUntil) {
  // Higher chain milestones are more readable, but never prolong an
  // ordinary hit reaction past a quarter-second from the current hit.
  const float FlinchSeconds = Stage == 12 ? 0.24f : (Stage == 8 ? 0.18f : 0.12f);
  const float PreviousReactionEnd = FMath::IsFinite(HitReactionEndsAt) ? HitReactionEndsAt : Now;
  HitReactionEndsAt = FMath::Max(PreviousReactionEnd, Now + FlinchSeconds);
 }
 OnComboMilestone(Stage);
}

void AMoonfallEnemy::RememberCompanionAttacker(AMoonfallWorldNPC* Scout,float Now){
 if(!HasAuthority()||!IsValid(Scout)||Scout->GetWorld()!=GetWorld()||bBoss||bElite||Health<=0.f
    ||ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))||!FMath::IsFinite(Now))return;
 RecentCompanionAttacker=Scout;RecentCompanionAttackerAt=Now;
}
bool AMoonfallEnemy::HasRecentCompanionAggression(const AMoonfallWorldNPC* Scout,float Now) const{
 return IsValid(Scout)&&RecentCompanionAttacker.Get()==Scout&&FMath::IsFinite(Now)
    &&Now>=RecentCompanionAttackerAt&&Now-RecentCompanionAttackerAt<=8.f;
}
bool AMoonfallEnemy::TryCompanionSupportStrike(float Amount){
 // The shared TakeSpellDamage path owns the guard. Acquiring it here
 // would suppress the companion's own legitimate melee damage.
 if (bResolvingDamage) return false;
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||bBoss||bElite
     ||!FMath::IsFinite(Amount)||Amount<=0.f||Amount>10.f
     ||!FMath::IsFinite(Health)||Health<=Amount||bPostureFinisherAvailable)return false;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(PostureBrokenUntil)||Now<PostureBrokenUntil)return false;
 const float Before=Health;
 TakeMeleeDamage(Amount);
 return Health<Before;
}
void AMoonfallEnemy::NotifySwordHitReaction(int32 Angle,float AppliedDamage,bool bSecondary,bool bFinisher,bool bReduceMotion) {
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!MoonfallOmniattack::ValidAngle(Angle)
     ||!FMath::IsFinite(AppliedDamage)||AppliedDamage<=0.f||!FMath::IsFinite(Health)||Health<=0.f)return;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now))return;
 if(FMath::IsFinite(NextSwordReactionAt)&&Now<NextSwordReactionAt)return;
 // Throttle directional reactions separately from ordinary hit feedback.
 NextSwordReactionAt=Now+0.55f;
 if(!bBoss&&!bElite&&FMath::IsFinite(PostureBrokenUntil)&&Now>=PostureBrokenUntil){
  const float Duration=MoonfallOmniattack::ReactionDuration(Angle,bSecondary,bFinisher);
  HitReactionEndsAt=FMath::Max(FMath::IsFinite(HitReactionEndsAt)?HitReactionEndsAt:Now,Now+Duration);
 }
 if(bReduceMotion||GetNetMode()==NM_DedicatedServer)return;
 // Boss/elite animations and posture-break montages remain authoritative.
 if(!bBoss&&!bElite&&Now>=PostureBrokenUntil&&IsValid(CharacterRig)){
  const FName Cue(UTF8_TO_TCHAR(MoonfallOmniattack::ReactionCue(Angle)));
  if(CharacterRig->HasPresentationCue(Cue))CharacterRig->PlayPresentationCue(Cue);
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 OnDirectionalSwordReaction(Angle,AppliedDamage,bSecondary,bFinisher);
}

void AMoonfallEnemy::PublishEnemyContact(FName Outcome,FName AttackKind,float ActualDamage,FVector ImpactPoint,bool bRelicContact,int32 RelicProfile,FName GuardFeedback)
{
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||GetWorld()->IsPaused()
     ||GetNetMode()==NM_DedicatedServer||ImpactPoint.ContainsNaN()||!HasLiveEncounterParent()
     ||!FMath::IsFinite(Health)||Health<=0.f)return;
 UWorld* const FeedbackWorld=GetWorld();
 const TWeakObjectPtr<AMoonfallHeroPawn> Viewer=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 const uint32 ContactEpoch=Viewer.IsValid()?Viewer->GetCombatLifecycleEpoch():0;
 OnEnemyContactResolved(Outcome,AttackKind,ActualDamage,ImpactPoint);
 if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=FeedbackWorld||!HasLiveEncounterParent()
     ||!FMath::IsFinite(Health)||Health<=0.f||!Viewer.IsValid()
     ||UGameplayStatics::GetPlayerPawn(this,0)!=Viewer.Get()||!Viewer->IsCombatLifecycleCurrent(ContactEpoch))return;
 Viewer->TryPlayEnemyContactFeedback(Outcome,ImpactPoint,bRelicContact,RelicProfile,GuardFeedback);
}

void AMoonfallEnemy::TakeMeleeDamage(float Amount) {
 // Keep a single authoritative damage/defeat path while UE5 melee gains its
 // own hit detection, stamina cost and directional animation hook.
 TakeSpellDamage(Amount);
}

void AMoonfallEnemy::TakeArcaneDispelDamage(float Amount) {
 if(bResolvingDamage)return;
 TGuardValue<bool> DispelGuard(bArcaneDispelHit,true);
 TakeSpellDamage(Amount);
}

void AMoonfallEnemy::TakeSpellDamage(float Amount) {
  if (bResolvingDamage) return;
  TGuardValue<bool> DamageGuard(bResolvingDamage, true);
  // Ignore invalid/no-op hits so they cannot trigger phase changes, feedback, or loot.
  if (!FMath::IsFinite(Amount) || Amount <= 0.f || Health <= 0.f) return;
  if (!FMath::IsFinite(Health) || !GetWorld() || IsActorBeingDestroyed()) return;
  if (!FMath::IsFinite(GetWorld()->GetTimeSeconds())) return;
  if (!FMath::IsFinite(MaxHealthAtSpawn)) MaxHealthAtSpawn = FMath::Max(1.f, Health);
  if (MaxHealthAtSpawn <= 0.f) MaxHealthAtSpawn = FMath::Max(1.f, Health);
  if (bBoss) BossMaxHealth = MaxHealthAtSpawn;
  if (Health <= 0.f) return;
  // Elites briefly brace against repeated hits, but the first strike retains
  // full impact and every hit still interrupts their attack windup.
  const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
  const bool bPostureExposed = !bPeriodicDamageHit && Now < PostureBrokenUntil;
  const float ExposureMultiplier = FMath::IsFinite(BrokenPostureDamageMultiplier)
    ? FMath::Clamp(BrokenPostureDamageMultiplier, 1.f, 3.f) : 1.f;
  const bool bShatterFinisher = bPostureExposed && bPostureFinisherAvailable;
  const float FinisherMultiplier = bShatterFinisher && FMath::IsFinite(PostureFinisherDamageMultiplier)
    ? FMath::Clamp(PostureFinisherDamageMultiplier, 1.f, 4.f) : 1.f;
  // A earned shatter finisher bypasses elite repeat-hit bracing, but normal
  // spells still respect it. Avoids undercutting the one-shot payoff.
  const float BracedDamage = bElite && Now < HitReactionEndsAt && !bShatterFinisher
    ? Amount * 0.75f : Amount;
  const float EffectiveDamage = BracedDamage
    * (bShatterFinisher ? FinisherMultiplier : (bPostureExposed ? ExposureMultiplier : 1.f));
  // Extreme finite Blueprint values can overflow once affixes and shatter multiply.
  // Do not consume the once-only shatter opening for invalid damage.
  if (!FMath::IsFinite(EffectiveDamage) || EffectiveDamage <= 0.f) return;
  const float HealthBeforeHit = Health;
  const bool bDispelWard=!bPeriodicDamageHit&&bArcaneDispelHit&&MoonfallPackTactics::CanDispelWard(2,Now,SupportWardUntil,!bBoss&&!bElite);
  const float WardAdjustedDamage=MoonfallPackTactics::WardDamage(EffectiveDamage,Now,SupportWardUntil,
      !bPeriodicDamageHit&&!bBoss&&!bElite&&!bPostureExposed&&!bDispelWard);
  Health = FMath::Max(0.0f, Health - FMath::Max(0.0f, WardAdjustedDamage));
  // Consume only on an actual health-changing hit; posture breaks bypass the ward.
  if(Health<HealthBeforeHit&&(bDispelWard||WardAdjustedDamage<EffectiveDamage))SupportWardUntil=-1.f;
  const float ActualDamage = HealthBeforeHit - Health;
  // Sub-precision hits must not consume a finisher or trigger hit reactions.
  if (ActualDamage <= 0.f) return;
  if (bShatterFinisher) bPostureFinisherAvailable = false;
  if (!bPeriodicDamageHit) {
  // A struck ordinary enemy investigates its attacker briefly. This does not
  // reveal the hero forever or share omniscient positions with other enemies.
  if (!bBoss && ActualDamage > 0.f && GetWorld()) {
   const AMoonfallHeroPawn* Attacker = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
   if (IsValid(Attacker) && Attacker->Health > 0.f
       && !Attacker->GetActorLocation().ContainsNaN()
       && FVector::DistSquared2D(GetActorLocation(), Attacker->GetActorLocation()) < FMath::Square(1800.f)) {
    LastSawHeroAt = Now;
    LastKnownHeroPosition = Attacker->GetActorLocation();
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
    NextPathRefreshAt = 0.f;
    // A distant mob may be ticking only once a second. A nearby hit should
    // wake its AI for responsive combat without an extra pathfinding scan.
    if (PrimaryActorTick.TickInterval > 0.1f)
     SetActorTickInterval(0.1f);
   }
  }
  // Wounded elites get a brief breathing-space maneuver, not an escape loop.
  // Bosses, dead enemies and enemies with broken posture never enter retreat.
  if (bElite && !bBoss && ActualDamage > 0.f && Health > 0.f
      && MaxHealthAtSpawn > 0.f && Health / MaxHealthAtSpawn <= 0.3f
      && FMath::IsFinite(Now) && Now >= NextTacticalRetreatAt
      && Now >= PostureBrokenUntil) {
   TacticalRetreatUntil = Now + 2.f;
   TacticalReengageUntil = TacticalRetreatUntil + 1.5f;
   NextTacticalRetreatAt = Now + 8.f;
   bRetreatFlankLeft = !bRetreatFlankLeft;
   NextAttackAt = FMath::Max(NextAttackAt, TacticalRetreatUntil + 0.25f);
   ClearCommittedSupportAction();
   bCompanionAttackCommitted=false;
   LockedCompanionTarget.Reset();
   CommittedSwordAngle=-1;
   LockedAttackDirection=FVector::ZeroVector;
   BossWarningEndTime=-1.f;
   WindupEndsAt = -1.f;
   // Wounded elite retreats cancel the pending warning immediately.
   if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
    AttackTellMarker->SetVisibility(false);
   bComboSecondHitPending = false;
   bComboSecondHitActive = false;
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
  }
  if (bShatterFinisher && ActualDamage > 0.f)
    OnShatterFinisher(ActualDamage);
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
  // Offensive pressure builds posture, but an already broken enemy cannot
  // immediately be rebroken by damage dealt during its vulnerability window.
  if (ActualDamage > 0.f && Health > 0.f && FMath::IsFinite(SpellPostureScale)
      && SpellPostureScale > 0.f && !bPostureExposed)
    ApplyPostureDamage(ActualDamage * FMath::Clamp(SpellPostureScale, 0.f, 2.f));
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
  if (bBoss && Health > 0.f) {
   const auto TransformationGod=MoonfallDivineAbilities::EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),ActorHasTag(FName(TEXT("MoonfallDomEncounter"))));
   const int32 NewPhase = TransformationGod!=MoonfallDivineAbilities::God::None
     ? MoonfallDivineAbilities::ResolveForm(BossPhase,Health,MaxHealthAtSpawn)
     : MoonfallBossPhase::Resolve(BossPhase,Health,MaxHealthAtSpawn);
   if (NewPhase > BossPhase) {
    BossPhase = NewPhase;
    WindupEndsAt = -1.f;
    BossWarningEndTime = -1.f;
    bCompanionAttackCommitted=false;
    LockedCompanionTarget.Reset();
    LockedAttackDirection=FVector::ZeroVector;
    CommittedSwordAngle=-1;
    bComboSecondHitPending=false;
    bComboSecondHitActive=false;
    if(IsValid(AttackTellMarker)&&AttackTellMarker->IsVisible())AttackTellMarker->SetVisibility(false);
    // Publish the cancelled attack and recovery before any Blueprint event.
    NextAttackAt = MoonfallBossPhase::RecoveryDeadline(Now,NextAttackAt,PostureBrokenUntil);
    ClearDivineRecoveryPose();
    BossPhaseMessageUntil = Now + MoonfallBossPhase::TransitionSeconds;
    CancelDivineSignature();
    if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
    // A divine boss opens each escalated phase with its own signature
    // after the existing 1.5-second breathing window. The scheduler
    // tests the pre-increment attack sequence when deciding ranged casts.
    // Generic bosses keep their normal fresh-cycle opening.
    const bool bDivinePhase = MoonfallDivineAbilities::EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),ActorHasTag(FName(TEXT("MoonfallDomEncounter")))) != MoonfallDivineAbilities::God::None;
    const int32 NewDivineInterval = MoonfallBossPhase::SignatureInterval(BossPhase);
    AttackSequence = bDivinePhase ? NewDivineInterval - 1 : 0;
    BossSpecialMove = 0;
    bDivineSignatureActive = false;
    DivineSignatureInnerRadius = 0.f;
    DivineSignatureCastCount = 0;
    bCommittedRelicSurge=false;
    bComboSecondHitPending = false;
    bComboSecondHitActive = false;
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
    OnBossPhaseChanged(BossPhase);
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
    if (bDivinePhase && Health>0.f) OnDivinePhaseEntered(DivineBossId, BossPhase, MoonfallBossPhase::TransitionSeconds);
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
    if(Health>0.f) RefreshMorvellaBodyStyle();
    if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
   }
  }
  }
  if (!bPeriodicDamageHit) OnHitFeedback(ActualDamage, Health);
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)) return;
  // Hit feedback is now tracked by the HUD rather than persistent debug strings.
  LastHitAmount = ActualDamage;
  bLastHitWasShatter = bShatterFinisher && ActualDamage > 0.f;
  LastHitTime = GetWorld() ? GetWorld()->GetTimeSeconds() : -10.f;
  if (ActualDamage > 0.f && FMath::IsFinite(ActualDamage) && GetWorld()) {
   FRecentDamageHit& Entry = DamageHistory[NextDamageHistorySlot];
   Entry.Amount = ActualDamage;
   Entry.Time = LastHitTime;
   Entry.bShatter = bLastHitWasShatter;
   Entry.bKillingBlow = Health <= 0.f;
   NextDamageHistorySlot = (NextDamageHistorySlot + 1) % DamageHistorySize;
  }
  if (!bPeriodicDamageHit) {
  // Bosses absorb ordinary hits without repeated attack interruptions; phase changes still recover safely.
  // Normal enemies retain brief hit reactions to reward offensive pressure.
  if (!bBoss) HitReactionEndsAt = FMath::Max(HitReactionEndsAt, LastHitTime + 0.22f);
  // Immediate ordinary-enemy flinch: cancel live windups before the next
  // throttled AI tick. Bosses retain their normal phase/posture safeguards.
  if (!bBoss && ActualDamage > 0.f && Health > 0.f
      && FMath::IsFinite(Now) && WindupEndsAt > Now) {
   ClearCommittedSupportAction();
   bCompanionAttackCommitted=false;
   LockedCompanionTarget.Reset();
   CommittedSwordAngle=-1;
   WindupEndsAt = -1.f;
   BossWarningEndTime = -1.f;
   bComboSecondHitPending = false;
   bComboSecondHitActive = false;
   CommittedLunarSignature=0;
   CommittedLunarStage=0;
   RefreshLunarHorrorPose(Now,true);
   LockedAttackDirection = FVector::ZeroVector;
   NextAttackAt = FMath::Max(
       FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
   if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
    AttackTellMarker->SetVisibility(false);
  }
  }
  if (Health <= 0.0f) {
   CommittedLunarSignature=0;
   CommittedLunarStage=0;
   RefreshLunarHorrorPose(0.f,true);
   // Record the actual resolved defeat before optional presentation callbacks.
   if(IsConfirmedDivineDefeat()){
    if(auto* Arena=Cast<AMoonfallArena>(GetOwner());IsValid(Arena)&&!Arena->IsActorBeingDestroyed())
     Arena->NotifyDomDefeated(this);
    if(auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));IsValid(Hero))
     Hero->RecordDivineDefeat(this);
   }
   RefreshDivineWings(false);
   RefreshDivineEmbers(false,true);
   RefreshDivineTrails(false,true);
   if(IsValid(DivineOrnament))DivineOrnament->SetVisibility(false);
   // Clear optional divine effects before death callbacks and animation.
   if (bBoss && GetNetMode()!=NM_DedicatedServer && IsValid(CharacterRig) &&
       MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()))!=MoonfallDivineAbilities::God::None)
   {
    for (const FName Control : {FName(TEXT("Divine.AuraStrength")),
         FName(TEXT("Divine.SignatureActive")), FName(TEXT("Divine.TransitionActive")),
       FName(TEXT("Divine.WingEnergy")), FName(TEXT("Divine.CrownEnergy"))})
     if (CharacterRig->MaterialScalars.Contains(Control))
      CharacterRig->SetRigMaterialScalar(Control,0.f);
   }
   ElementPeriodic={};
   ElementPeriodicSource.Reset();
   // Defeat cancels pending divine warnings before notifying VFX and death
   // animations. Never leave a danger marker active on a defeated god.
   CancelDivineSignature();
   WindupEndsAt = -1.f;
   BossWarningEndTime = -1.f;
   bComboSecondHitPending = false;
   bComboSecondHitActive = false;
   // Tick is disabled for queued corpses: hide the canceled warning NOW.
   if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
    AttackTellMarker->SetVisibility(false);
   // Disable combat immediately but retain the mesh for real native defeat
   // choreography. Tick handles only death visuals after Health reaches zero.
   SetActorEnableCollision(false);
   // Wait for the hero's actual animation slot before playing the death
   // reaction; weak queue refs and a finite lifespan prevent stranded corpses.
   DefeatAnimationStartedAt = -100.f;
   DefeatAnimationOrigin = GetActorLocation();
   bDefeatAnimationShatter = bLastHitWasShatter;
   DefeatAnimationStyle = 1;
   // Queued corpses have no animation to update yet. A zero-interval tick
   // would otherwise run every frame for up to 9.5 seconds per corpse.
   // Lifespan timers and finisher callbacks work without actor Tick.
   SetActorTickEnabled(false);
   // Set the fallback BEFORE registering: an immediately played finisher
   // shortens it to 1.25 seconds and must not be overridden afterward.
   SetLifeSpan(9.5f);
   // This is the actual killing blow, not room entry or a corpse expiration.
   // Only enemies tagged by our own dungeon layout may affect its boss ledger.
   if (bBoss && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))) {
    if (AMoonfallHeroPawn* LivingHero = Cast<AMoonfallHeroPawn>(
        UGameplayStatics::GetPlayerPawn(this, 0))) {
     LivingHero->MarkDungeonBossDefeated(this);
    }
   }
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
   OnEnemyDefeated(bLastHitWasShatter);
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
    // No campaign rewards or finisher movement from preview creatures.
    if (ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))) {
     if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();IsValid(Mode)&&!Mode->IsActorBeingDestroyed())
      Mode->RecordGrottoGuardian(AquaticAuthoredSlot,AquaticProfileId);
     SetLifeSpan(1.25f);
     return;
    }
   if (AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0))) {
    if (!IsValid(Hero) || Hero->IsActorBeingDestroyed()) { BeginFinisherDefeat(1); return; }
    UWorld* const RewardWorld=GetWorld();
    const uint32 RewardEpoch=Hero->GetCombatLifecycleEpoch();
    const auto CanRewardHero=[&](){
     return IsValid(this)&&!IsActorBeingDestroyed()&&RewardWorld&&GetWorld()==RewardWorld
       &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->GetWorld()==RewardWorld
       &&Hero->IsPlayerControlled()&&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f
       &&UGameplayStatics::GetPlayerPawn(this,0)==Hero&&Hero->IsCombatLifecycleCurrent(RewardEpoch);
    };
    if(!CanRewardHero()){BeginFinisherDefeat(1);return;}
    DefeatAnimationStyle = FMath::Max(1, Hero->RegisterFinisherKill(bLastHitWasShatter, bBoss, GetActorLocation(), this));
    if(!CanRewardHero()){if(IsValid(this)&&!IsActorBeingDestroyed())BeginFinisherDefeat(1);return;}
    const bool bSanctuaryPracticeReward = ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")));
    if (bSanctuaryPracticeReward) {
     // Practice grants a small one-time-kill reward per actor, not a full
     // regular-monster equipment drop on every level reload.
     Hero->AwardExperience(5);
    } else {
     const bool bNamedLunarReward=HasNamedLunarIdentity();
     Hero->AwardExperience(MoonfallQuestXP::LunarEnemyReward(SpawnBalanceLevel,bElite,bBoss,bNamedLunarReward));
     if(!CanRewardHero()){if(IsValid(this)&&!IsActorBeingDestroyed())BeginFinisherDefeat(1);return;}
     Hero->AwardEnemyCoins(SpawnBalanceLevel,bElite,bBoss);
     // Coin awards can notify Blueprint/UI listeners synchronously.
     if(!CanRewardHero()){if(IsValid(this)&&!IsActorBeingDestroyed())BeginFinisherDefeat(1);return;}
     Hero->SpawnGroundEquipmentDrop(bElite, bBoss, GetActorLocation());
    }
   } else BeginFinisherDefeat(1);
   // Visible until the queued finisher plays or the finite fallback expires.
  }
}

bool AMoonfallEnemy::TryClaimFinisherReward()
{
 // Only the authoritative defeat transaction can award one finisher per enemy.
 if(bFinisherRewardClaimed||!bResolvingDamage||!HasAuthority()||IsActorBeingDestroyed()
     ||!GetWorld()||!FMath::IsFinite(Health)||Health>0.f)return false;
 bFinisherRewardClaimed=true;
 return true;
}

void AMoonfallEnemy::SetFinisherDefeatWeapon(int32 WeaponStyle)
{
 if(DefeatAnimationStartedAt>=0.f||!FMath::IsFinite(Health)||Health>0.f)return;
 DefeatExecutionWeapon=WeaponStyle>=0&&WeaponStyle<MoonfallOmniattack::WeaponStyleCount?WeaponStyle:INDEX_NONE;
}

void AMoonfallEnemy::BeginFinisherDefeat(int32 Style)
{
 if (Health > 0.f || !GetWorld() || DefeatAnimationStartedAt >= 0.f) return;
 if(!FMath::IsFinite(Health)||IsActorBeingDestroyed()||GetActorLocation().ContainsNaN())return;
 DefeatAnimationStyle = FMath::Clamp(Style, 1, 5);
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now)) return;
 DefeatAnimationOrigin = GetActorLocation();
 DefeatAnimationStartedAt = Now;
 DefeatReleaseAt=-1.f;
 if(IsValid(Body)){
  DefeatBodyRotation=Body->GetRelativeRotation();
  DefeatBodyLocation=Body->GetRelativeLocation();
 }
 const auto* Viewer=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(GetNetMode()==NM_DedicatedServer||!IsValid(Body)||(IsValid(Viewer)&&Viewer->bReduceMotion)){
  SetLifeSpan(1.25f);
  return;
 }
 // Only active defeat choreography needs every-frame mesh updates.
 SetActorTickInterval(0.f);
 SetActorTickEnabled(true);
 // Keep the defeated actor only as long as its choreography needs.
 SetLifeSpan(1.25f);
}

void AMoonfallEnemy::ReleaseFinisherDefeat()
{
 // A cancelled hero animation must not leave its victim waiting for a strike
 // that will never play. Blend from the displayed pose, not from frame zero.
 if(!GetWorld()||IsActorBeingDestroyed()||!IsValid(Body)||!IsActorTickEnabled()
     ||!FMath::IsFinite(Health)||Health>0.f||DefeatAnimationStartedAt<0.f||DefeatReleaseAt>=0.f)return;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<DefeatAnimationStartedAt||Now-DefeatAnimationStartedAt>=0.95f)return;
 const FRotator Rotation=Body->GetRelativeRotation();
 const FVector Location=Body->GetRelativeLocation();
 if(Rotation.ContainsNaN()||Location.ContainsNaN())return;
 DefeatReleaseRotation=Rotation;
 DefeatReleaseLocation=Location;
 DefeatReleaseAt=Now;
}

void AMoonfallEnemy::TickDefeatAnimation(float DeltaSeconds)
{
 if (!IsValid(Body) || !GetWorld() || !FMath::IsFinite(DefeatAnimationStartedAt)
     || DefeatAnimationStartedAt < 0.f) return;
 const float WorldTime = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(WorldTime)) return;
 const float Age = WorldTime - DefeatAnimationStartedAt;
 if (!FMath::IsFinite(Age)) return;
 const auto* Viewer=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(IsValid(Viewer)&&Viewer->bReduceMotion){
  Body->SetRelativeRotation(DefeatBodyRotation);
  if(!IsValid(this)||IsActorBeingDestroyed()||!IsValid(Body))return;
  Body->SetRelativeLocation(DefeatBodyLocation);
  if(IsValid(this)&&!IsActorBeingDestroyed())SetActorTickEnabled(false);
  return;
 }
 const auto Motion=MoonfallOmniattack::ExecutionMotion(DefeatAnimationStyle,DefeatExecutionWeapon,bBoss,false);
 const float Impact=MoonfallOmniattack::ExecutionImpactSeconds(DefeatAnimationStyle,DefeatExecutionWeapon,bBoss);
 const float Flinch=MoonfallOmniattack::ExecutionContact(Age,Impact,0.14f);
 const float Ease=MoonfallOmniattack::ExecutionCollapse(Age,Impact,0.95f);
 const auto Style=MoonfallOmniattack::ExecutionVictimStyle(DefeatAnimationStyle);
 // Keep authored body scale and actor/loot position unchanged.
 const float Weight=bBoss?0.45f:(bElite?0.75f:1.f);
 const float Recoil=Motion.Recoil*Flinch*Weight;
 const float Fall=Motion.Fall*Ease*Style.Pitch*Weight;
 FRotator Pose=DefeatBodyRotation+FRotator(-Recoil-Fall,Style.Yaw*Ease*Weight,Style.Roll*Ease*Weight);
 FVector Offset(-8.f*Flinch*Weight,Style.Side*(Flinch+Ease)*Weight,-Style.Drop*Ease*Weight);
 bool bSettled=Age>=0.95f;
 if(DefeatReleaseAt>=0.f){
  const float ReleaseAge=WorldTime-DefeatReleaseAt;
  const float Blend=MoonfallOmniattack::ExecutionCollapse(ReleaseAge,0.f,0.22f);
  const FRotator Final=DefeatBodyRotation+FRotator(-Motion.Fall*Style.Pitch*Weight,Style.Yaw*Weight,Style.Roll*Weight);
  const FVector FinalOffset(0.f,Style.Side*Weight,-Style.Drop*Weight);
  Pose=FQuat::Slerp(DefeatReleaseRotation.Quaternion(),Final.Quaternion(),Blend).Rotator();
  Offset=FMath::Lerp(DefeatReleaseLocation-DefeatBodyLocation,FinalOffset,Blend);
  bSettled=ReleaseAge>=0.22f;
 }
 if(Pose.ContainsNaN()||Offset.ContainsNaN()||DefeatBodyLocation.ContainsNaN()
     ||(DefeatBodyLocation+Offset).ContainsNaN()||!IsValid(Body))return;
 Body->SetRelativeRotation(Pose);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!IsValid(Body))return;
 Body->SetRelativeLocation(DefeatBodyLocation+Offset);
 if(IsValid(this)&&!IsActorBeingDestroyed()&&bSettled)SetActorTickEnabled(false);
 // Actor is removed by the 1.25-second lifespan, with collisions already off.
}

bool AMoonfallEnemy::HasLiveEncounterParent() const {
 if(!ActorHasTag(FName(TEXT("MoonfallBossMinion"))))return true;
 const AMoonfallEnemy* Parent=EncounterBoss.Get();
 return !bBoss&&IsValid(Parent)&&!Parent->IsActorBeingDestroyed()&&Parent->bBoss
     &&Parent->GetWorld()==GetWorld()&&IsValid(GetOwner())&&Parent->GetOwner()==GetOwner()
     &&DungeonChamberIndex>=0&&Parent->DungeonChamberIndex==DungeonChamberIndex
     &&FMath::IsFinite(Parent->Health)&&Parent->Health>0.f;
}
void AMoonfallEnemy::Tick(float DeltaSeconds) {
 Super::Tick(DeltaSeconds);
 if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()) return;
 // The existing rig adapter suppresses unchanged values. Clear stale
 // presentation before any early exit that skips the normal visual pass.
 const auto ClearDivinePresentation = [this]()
 {
  RefreshLunarHorrorPose(0.f,true);
  ClearDivineRecoveryPose();
  RefreshDivineOrnament(); // Null snapshot forces static presentation.
  RefreshDivineWings(false);
  RefreshDivineEmbers(false,true);
  RefreshDivineTrails(false,true);
  if(IsValid(DivineCrownGlow))
  {
   for(const FName Control:{FName(TEXT("SignatureActive")),FName(TEXT("TransitionActive")),FName(TEXT("FlameMotion"))})
    DivineCrownGlow->SetScalarParameterValue(Control,0.f);
  }
  if (!bBoss || GetNetMode()==NM_DedicatedServer || !IsValid(CharacterRig) ||
      MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()))==MoonfallDivineAbilities::God::None) return;
  for (const FName Control : {FName(TEXT("Divine.AuraStrength")),
       FName(TEXT("Divine.SignatureActive")), FName(TEXT("Divine.TransitionActive")),
       FName(TEXT("Divine.WingEnergy")), FName(TEXT("Divine.CrownEnergy"))})
   if (CharacterRig->MaterialScalars.Contains(Control))
    CharacterRig->SetRigMaterialScalar(Control,0.f);
 };
 if(!bDivineSignatureActive||!FMath::IsFinite(Health)||Health<=0.f)ClearDivineFootprint();
 if(HasAuthority()&&!HasLiveEncounterParent()){Destroy();return;}
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed()) {
  if (!IsActorBeingDestroyed()) ClearDivinePresentation();
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible()) AttackTellMarker->SetVisibility(false);
  return;
 }
 if (Health <= 0.f) {
  ClearDivinePresentation();
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  TickDefeatAnimation(DeltaSeconds);
  return;
 }
 const float Now = GetWorld()->GetTimeSeconds();
 // Finite, capped simulation time prevents a hung frame from teleporting enemies.
 if (!FMath::IsFinite(Now)) { ClearDivinePresentation(); return; }
 const float SafeAIDelta = FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.1f) : 0.f;
 // The hostile world stays live while any player menu is open: talents,
 // inventory, spellbook, atlas, options and NPC dialogue are NOT safe zones.
 // Only a missing, unpossessed or defeated hero cancels pending enemy attacks.
 // The hit HUD warns during menus, and lethal damage closes the talent web.
 AMoonfallHeroPawn* Hero = CachedHero.Get();
 const TWeakObjectPtr<AMoonfallHeroPawn> PreviousHero = CachedHero;
 // An unpossessed old pawn may remain valid after respawn or hero switching.
 // Never allow it to receive another cached-target attack.
 if (!IsValid(Hero) || !Hero->IsPlayerControlled() || Hero->IsActorBeingDestroyed() || Hero->GetWorld()!=GetWorld()) {
  // Reacquire immediately when the previous hero is destroyed or unpossessed.
  Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
  CachedHero = Hero;
  NextHeroCacheRefreshAt = Now + 1.f
    + 0.05f * static_cast<float>(GetUniqueID() % 7u);
 } else if (!FMath::IsFinite(NextHeroCacheRefreshAt) || Now >= NextHeroCacheRefreshAt) {
  // The previous pawn may still exist after possession changes. Refresh at
  // most once per second instead of targeting a stale but valid hero forever.
  Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
  CachedHero = Hero;
  NextHeroCacheRefreshAt = Now + 1.f
    + 0.05f * static_cast<float>(GetUniqueID() % 7u);
 }
 const uint32 TargetCombatEpoch=IsValid(Hero)?Hero->GetCombatLifecycleEpoch():0;
 const bool bTargetChanged = PreviousHero.Get() != Hero || PreviousHero.IsStale()
     ||CachedHeroCombatEpoch!=TargetCombatEpoch;
 CachedHeroCombatEpoch=TargetCombatEpoch;
 if (!IsValid(Hero) || !Hero->IsPlayerControlled()
     || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f
     || Hero->IsActorBeingDestroyed() || bTargetChanged || Hero->GetWorld()!=GetWorld()
     || !Hero->IsCombatLifecycleCurrent(TargetCombatEpoch)
     || Hero->GetActorLocation().ContainsNaN() || GetActorLocation().ContainsNaN()) {
  ClearDivinePresentation();
  ElementPeriodic={};
  ElementPeriodicSource.Reset();
  LearnedDefense = {};
  AdaptiveSweepReadyUntil = -1.f;
  NextAdaptiveSweepAllowedAt = 0.f;
  // Clear the committed attack clock before notifying authored interruption callbacks.
  WindupEndsAt=-1.f;
  BossWarningEndTime=-1.f;
  CancelDivineSignature();
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  // Target loss/switch must not replay the previous target's interruption.
  ClearDivineRecoveryPose();
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  WindupEndsAt = -1.f;
  bCompanionAttackCommitted=false;LockedCompanionTarget.Reset();
  LockedRangedAimPoint=FVector::ZeroVector;
  ActiveGuardianFootprint=-1;
  AquaticResolvedRecoveryUntil=-1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  LockedAttackDirection = FVector::ZeroVector;
  CommittedSwordAngle = -1;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
  return;
 }
 // Capture once after target validation; all ornament effects use the same pose.
 FMoonfallDivinePoseSnapshot RenderSnapshot;
 if(bBoss&&!Hero->bReduceMotion&&ActorHasTag(FName(TEXT("MoonfallDivineCombatPosePreview"))))
  RenderSnapshot=GetDivinePoseSnapshot(false);
 RefreshDivineOrnament(&RenderSnapshot);
 RefreshDivineWings(true,SafeAIDelta,Hero->bReduceMotion,&RenderSnapshot);
 MoonfallDivineCombatVisual::ParticlePose ParticleMotion;
 if(bBoss&&!Hero->bReduceMotion&&ActorHasTag(FName(TEXT("MoonfallDivineCombatPosePreview")))&&
    (ActorHasTag(FName(TEXT("MoonfallDivineTrailPreview")))||ActorHasTag(FName(TEXT("MoonfallDivineEmberPreview")))))
 {
  const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
  const bool bTransition=IsDivinePhaseTransition(Now);
  const auto Snapshot=bTransition?FMoonfallDivinePoseSnapshot{}:RenderSnapshot;
  const auto& A=Snapshot.Combat;
  const auto& R=Snapshot.Recovery;
  const float Energy=bTransition?MoonfallDivineTransitionVisual::Sample(static_cast<int>(God),
     BossPhaseMessageUntil-Now,MoonfallBossPhase::TransitionSeconds,false).Energy:0.f;
  ParticleMotion=MoonfallDivineCombatVisual::SampleParticles(God,
     {A.Charge,A.Brace,A.Reach,A.Sweep,A.Lift},{R.Release,R.Settle,R.Recoil},Energy,false);
  ParticleMotion=MoonfallDivineCombatVisual::AccentRelicParticles(God,ParticleMotion,A.Charge,
      !bTransition&&IsDivineRelicSurgeActive(Now),false);
 }
 RefreshDivineEmbers(true,Hero->bReduceMotion,&ParticleMotion);
 RefreshDivineTrails(true,Hero->bReduceMotion,&ParticleMotion);
 // Periodic effects may kill through the shared defeat pipeline, but do
 // not stagger, consume wards or build posture and on-hit resources.
 if(HasAuthority()&&(ElementPeriodic.Burn.Remaining>0||ElementPeriodic.Poison.Remaining>0||ElementPeriodic.Frost.Remaining>0)){
  if(bBoss||bElite||ElementPeriodicSource.Get()!=Hero
      ||ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
      ||ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))){
   ElementPeriodic={};
   ElementPeriodicSource.Reset();
  }else if(!bResolvingDamage){
   const float Burn=MoonfallSpellBook::ConsumePeriodic(ElementPeriodic.Burn,Now);
   const float Poison=MoonfallSpellBook::ConsumePeriodic(ElementPeriodic.Poison,Now);
   const float Frost=MoonfallSpellBook::ConsumePeriodic(ElementPeriodic.Frost,Now);
   const float Chip=MoonfallSpellBook::PeriodicDamage(Health,Burn+Poison+Frost);
   if(ElementPeriodic.Burn.Remaining==0&&ElementPeriodic.Poison.Remaining==0&&ElementPeriodic.Frost.Remaining==0)
    ElementPeriodicSource.Reset();
   if(Chip>0.f){
    const int VictorySchool=MoonfallSpellBook::PeriodicVictorySchool(Burn,Frost,Poison);
    TGuardValue<bool> PeriodicGuard(bPeriodicDamageHit,true);
    TGuardValue<int32> PeriodicSchoolGuard(PeriodicExecutionSchool,VictorySchool);
    TakeSpellDamage(Chip);
    if(IsValid(this)&&FMath::IsFinite(Health)&&Health<=0.f&&VictorySchool>=0
        &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed())
     Hero->AwardElementVictory(VictorySchool,MoonfallSkillMastery::Challenge::Standard);
    // Defeat or synchronous presentation callbacks may destroy either actor.
    // Never resume movement or attack scheduling after a lethal tick.
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f
        ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
   }
  }
 }
 // Repair invalid recovery clocks before any land or aquatic attack scheduling.
 if (!FMath::IsFinite(NextAttackAt)) NextAttackAt = Now + 0.35f;
 // Reuse the existing AI update and cached player. Cosmetic tiers do
 // not change attack tells, collision, gameplay timing or boss fidelity.
 if (IsValid(CharacterRig) && CharacterRig->bRigAvailable)
 {
  const bool bPriority = bBoss || !DivineBossId.IsNone() || WindupEndsAt > Now;
  const auto PreviousVisualTier=CharacterRig->VisualTier;
  CharacterRig->UpdateVisualTierFromObserver(Hero->GetActorLocation(), bPriority);
  // Stagger continuous material reads; keep boss phase and break signals immediate.
  const bool bVisualEligible=GetNetMode()!=NM_DedicatedServer &&
      CharacterRig->VisualTier!=EMoonfallRigVisualTier::Minimal && !CharacterRig->MaterialScalars.IsEmpty();
  const double VisualNow=bVisualEligible?FPlatformTime::Seconds():0.0;
  const bool bRefreshResources=bVisualEligible && FMath::IsFinite(VisualNow) &&
      (!FMath::IsFinite(NextResourceVisualRefreshAt) || VisualNow>=NextResourceVisualRefreshAt || PreviousVisualTier!=CharacterRig->VisualTier);
  if (bRefreshResources) NextResourceVisualRefreshAt=VisualNow+0.25;
  // Optional authored boss material communicates the current phase without
  // playing a montage, changing attack timing, or replacing any base art.
  // Retry after rig swaps; the adapter suppresses unchanged scalar writes.
  const auto VisualGod=bBoss&&bVisualEligible&&!DivineBossId.IsNone()
      ?MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()))
      :MoonfallDivineAbilities::God::None;
  const int32 VisualPhaseCount=MoonfallDivineAbilities::FormCount(VisualGod);
  if (bBoss && bVisualEligible && BossPhase>=1 && BossPhase<=VisualPhaseCount)
  {
   static const FName PhaseControl(TEXT("Combat.BossPhase"));
   if (CharacterRig->MaterialScalars.Contains(PhaseControl))
    CharacterRig->SetRigMaterialScalar(PhaseControl, float(BossPhase-1)/float(VisualPhaseCount-1));
  }
  // All catalog gods retain original meshes and materials. Catalog identity
  // is presentation-only: it never enables Dom's live combat scheduler.
  if (bBoss && bVisualEligible && FMath::IsFinite(Now) &&
      VisualGod!=MoonfallDivineAbilities::God::None)
  {
   static const FName AuraControl(TEXT("Divine.AuraStrength"));
   static const FName CastControl(TEXT("Divine.SignatureActive"));
   static const FName FormControl(TEXT("Divine.TransitionActive"));
   const bool bLiving=FMath::IsFinite(Health)&&Health>0.f&&!IsActorBeingDestroyed();
   const float PhaseWeight=VisualPhaseCount>1
     ?float(FMath::Clamp(BossPhase,1,VisualPhaseCount)-1)/float(VisualPhaseCount-1):0.f;
   const bool bTransition=bLiving&&IsDivinePhaseTransition(Now);
   const bool bCast=bLiving&&!bTransition&&bDivineSignatureActive&&
      FMath::IsFinite(WindupEndsAt)&&WindupEndsAt>Now;
   // Reduced motion suppresses transient aura emphasis, never attack tells.
   const bool bSurge=bCast&&IsDivineRelicSurgeActive(Now);
   const float Aura=bLiving?MoonfallDivineAbilities::RelicGlow(
      FMath::Clamp(0.25f+0.45f*PhaseWeight+
      ((!Hero->bReduceMotion&&(bCast||bTransition))?0.15f:0.f),0.f,0.85f),bSurge,.20f):0.f;
   if(CharacterRig->MaterialScalars.Contains(AuraControl))
    CharacterRig->SetRigMaterialScalar(AuraControl,Aura);
   if(CharacterRig->MaterialScalars.Contains(CastControl))
    CharacterRig->SetRigMaterialScalar(CastControl,bCast?1.f:0.f);
   if(CharacterRig->MaterialScalars.Contains(FormControl))
    CharacterRig->SetRigMaterialScalar(FormControl,bTransition?1.f:0.f);
   // Optional authored wing/crown material slots only; no mesh creation
   // or replacement. Each form has a steady, bounded energy level.
   static const FName WingControl(TEXT("Divine.WingEnergy"));
   static const FName CrownControl(TEXT("Divine.CrownEnergy"));
   static constexpr float WingLevels[][4]={
    {0.15f,0.35f,0.65f,0.90f},
    {0.25f,0.50f,0.70f,0.95f},
    {0.10f,0.30f,0.60f,0.85f},
    {0.55f,0.65f,0.75f,1.00f}
   };
   const int32 GodIndex=static_cast<int32>(VisualGod)-1;
   const int32 FormIndex=FMath::Clamp(BossPhase,1,4)-1;
   const float Wings=bLiving&&GodIndex>=0&&GodIndex<4?
      MoonfallDivineAbilities::RelicGlow(WingLevels[GodIndex][FormIndex],bSurge,.20f):0.f;
   const float Crown=bLiving?MoonfallDivineAbilities::RelicGlow(
      FMath::Clamp(0.35f+0.45f*PhaseWeight,0.f,1.f),bSurge,.20f):0.f;
   if(CharacterRig->MaterialScalars.Contains(WingControl))
    CharacterRig->SetRigMaterialScalar(WingControl,Wings);
   if(CharacterRig->MaterialScalars.Contains(CrownControl))
    CharacterRig->SetRigMaterialScalar(CrownControl,Crown);
  }
  // Authored wear/damage appearance is independent of boss phase and combat.
  // Quantize to ten steps to avoid tiny changes from frequent health updates.
  if (bRefreshResources)
  {
   static const FName WearControl(TEXT("Combat.DamageWear"));
   float Wear=0.f;
   if (CharacterRig->MaterialScalars.Contains(WearControl) &&
       UMoonfallActorRigComponent::TryQuantizeResourceVisual(Health,MaxHealthAtSpawn,true,Wear))
    CharacterRig->SetRigMaterialScalar(WearControl, Wear);
  }
  // Optional defensive-state material controls: read existing values only.
  if (bVisualEligible)
  {
   static const FName PostureControl(TEXT("Combat.PosturePressure"));
   static const FName BrokenControl(TEXT("Combat.PostureBroken"));
   float Pressure=0.f;
   if (bRefreshResources && CharacterRig->MaterialScalars.Contains(PostureControl) &&
       UMoonfallActorRigComponent::TryQuantizeResourceVisual(Posture,MaxPosture,false,Pressure))
    CharacterRig->SetRigMaterialScalar(PostureControl,Pressure);
   if (CharacterRig->MaterialScalars.Contains(BrokenControl) && FMath::IsFinite(PostureBrokenUntil))
    CharacterRig->SetRigMaterialScalar(BrokenControl,Now<PostureBrokenUntil?1.f:0.f);
  }
 }
 // A corrupt nonfinite windup must never trap an enemy in a permanent tell.
 // Cancel the full chain without dealing damage, then apply a brief recovery.
 if (!FMath::IsFinite(WindupEndsAt)) {
  CancelDivineSignature();
  bCompanionAttackCommitted = false;
  LockedCompanionTarget.Reset();
  CommittedSwordAngle = -1;
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  LockedAttackDirection = FVector::ZeroVector;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
 }
 // Visual-only cue: existing 0.1s AI tick, no new path query or damage.
 RefreshAttackTellMarker(Now, Hero->bReduceMotion);
 // A shatter follow-up expires with its break window. Never carry it into
 // another posture cycle or let an expired flag affect later spells.
 if (bPostureFinisherAvailable && Now >= PostureBrokenUntil)
  bPostureFinisherAvailable = false;
 if (Now >= PostureBrokenUntil && FMath::IsFinite(Posture) && Posture > 0.f
     && FMath::IsFinite(PostureRecoveryStartsAt) && Now >= PostureRecoveryStartsAt
     && FMath::IsFinite(MaxPosture) && MaxPosture > 0.f
     && FMath::IsFinite(PostureRecoveryPerSecond) && PostureRecoveryPerSecond > 0.f) {
  const float PreviousPosture = Posture;
  Posture = FMath::Clamp(Posture - FMath::Clamp(PostureRecoveryPerSecond, 0.f, 100.f)
      * (FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.4f) : 0.f), 0.f, MaxPosture);
  if (Posture != PreviousPosture) OnPostureChanged(Posture, MaxPosture);
  if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
  if (!IsValid(Hero) || !Hero->IsPlayerControlled() || !FMath::IsFinite(Hero->Health) || Hero->Health <= 0.f) return;
 }
 const bool Staggered = Now < HitReactionEndsAt;
 if (bBoss && Now < BossPhaseMessageUntil) {
  DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 230.f),
    BossPhase == 4 ? TEXT("BOSS PHASE 4") : BossPhase == 3 ? TEXT("BOSS PHASE 3") : TEXT("BOSS PHASE 2"),
    nullptr, FColor::Purple, 0.12f, false);
 }
 if (IsValid(Body)) {
  const float Windup = WindupEndsAt > Now ? FMath::Clamp((WindupEndsAt - Now) / FMath::Max(0.1f, CurrentWindup), 0.f, 1.f) : 0.f;
  const bool bBossTelegraph = bBoss && WindupEndsAt > Now;
  const float Anticipation = bBossTelegraph ? (1.f - Windup) : 0.f;
  const float Recovery = bBoss && WindupEndsAt < 0.f && NextAttackAt > Now
    ? FMath::Clamp((NextAttackAt - Now) / FMath::Max(0.2f, AttackCooldown + 0.8f), 0.f, 1.f) : 0.f;
  const float Scale = Staggered ? 0.92f : 1.f + (Windup > 0.f ? (1.f - Windup) * 0.18f : 0.f);
  const float Squash = bBossTelegraph ? 1.f - 0.12f * Anticipation : 1.f - 0.09f * Recovery;
  const FVector DesiredScale = ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
    ? MoonfallAquatic::Profile(AquaticProfileId).Scale
    : FVector(0.85f * Scale / FMath::Max(0.75f,Squash),
        0.85f * Scale / FMath::Max(0.75f,Squash), 1.4f * Squash / Scale);
  // In large worlds, idle enemies otherwise send the same mesh transform
  // every AI tick. Preserve all attack tells and hit reactions.
  if (!Body->GetRelativeScale3D().Equals(DesiredScale, KINDA_SMALL_NUMBER))
   Body->SetRelativeScale3D(DesiredScale);
 }
 if (bBoss && Now < BossPhaseMessageUntil) {
  AquaticResolvedRecoveryUntil=-1.f;
  // A readable phase-change recovery: no movement or attacks during the transition.
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  return;
 }
 if (Staggered) {
  // An ordinary flinch suspends movement, but must not discard a longer
  // resolved aquatic recovery (including a confirmed storm extension).
  if(!MoonfallAquaticTactics::PreserveRecoveryDuringFlinch(
      Now,NextAttackAt,AquaticResolvedRecoveryUntil,Now+0.35f,Now<PostureBrokenUntil))
   AquaticResolvedRecoveryUntil=-1.f;
  // A successful hit interrupts an enemy's windup, rewarding reactive combat.
  bCompanionAttackCommitted=false;LockedCompanionTarget.Reset();
  CancelDivineSignature();
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  NextAttackAt = FMath::Max(NextAttackAt, Now + 0.35f);
  return;
 }
 // Isolated aquatic encounters use bounded 3D sweeps instead of land navigation.
  if (ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))) {
   const auto Profile = MoonfallAquatic::Profile(AquaticProfileId);
   const int32 AquaticPhase = GetAquaticPhase();
   const auto Tactics=MoonfallAquaticTactics::Behavior(AquaticProfileId);
   const FVector Position = GetActorLocation();
   const FVector Target = Hero->GetActorLocation();
   auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
   const int32 OceanActivity=IsValid(Preview)?Preview->GetOceanActivity():0;
   const double SelfHomeSq=FVector::DistSquared(Position,DungeonHomePosition);
   const double TargetHomeSq=FVector::DistSquared(Target,DungeonHomePosition);
   const auto* HeroMovement=Hero->GetCharacterMovement();
   const bool bNativeSwim=IsValid(HeroMovement)&&HeroMovement->IsSwimming();
   const bool bValid = IsValid(Preview) && !Preview->IsActorBeingDestroyed()
       && !Position.ContainsNaN() && !Target.ContainsNaN() && !DungeonHomePosition.ContainsNaN()
       && FMath::IsFinite(SelfHomeSq) && FMath::IsFinite(TargetHomeSq);
   const double SelfDepthOffset=Position.Z-DungeonHomePosition.Z;
   const bool bEngaged = bValid && MoonfallAquaticTactics::WithinHome(SelfHomeSq,SelfDepthOffset,10.0)
       && MoonfallAquaticTactics::CanEngage(
       bNativeSwim,Hero->bWaterSwimming,Hero->bInsideAirPocket,TargetHomeSq,
       MoonfallOceanEvents::AwarenessRadius(OceanActivity,AquaticProfileId),SelfHomeSq);
   FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallAquaticSight), false);
   Params.AddIgnoredActor(this);
   Params.AddIgnoredActor(Hero);
   FHitResult Sight;
   const double DistanceSq = FVector::DistSquared(Position, Target);
   const bool bClear = bEngaged && FMath::IsFinite(DistanceSq) && !GetWorld()->LineTraceSingleByChannel(
       Sight, Position, Target, ECC_Visibility, Params);
   // Remember only genuinely visible positions; never track through a wall.
   if(bClear){
    AquaticLastSeenPosition=Target;
    AquaticLastSeenAt=Now;
   }else if(!bEngaged){
    AquaticLastSeenAt=-1.f;
   }
   // Sightings require genuine proximity and clear visibility, not a spawn roll.
   if (bClear && DistanceSq<=FMath::Square(420.f) && !Preview->HasAquaticSighting(AquaticProfileId))
    Preview->DiscoverAquaticCreature(AquaticProfileId);
   if (!FMath::IsFinite(NextAttackAt)) NextAttackAt=Now+0.35f;
   const int32 NextMoveId=MoonfallAquatic::SelectMove(AquaticProfileId,AquaticPhase,AquaticAttackSequence);
   const auto NextMove=MoonfallAquatic::Move(AquaticProfileId,NextMoveId);
   if (!bClear) {
    WindupEndsAt = -1.f;
    LockedAttackDirection=FVector::ZeroVector;
    RefreshAttackTellMarker(Now, Hero->bReduceMotion);
    // Losing sight cannot erase a genuine recovery or fabricate a new one.
    if(!MoonfallAquaticTactics::ResolvedRecovery(Now,NextAttackAt,AquaticResolvedRecoveryUntil)){
     AquaticResolvedRecoveryUntil=-1.f;
     NextAttackAt = FMath::Max(NextAttackAt, Now + 0.35f);
    }
   } else if (WindupEndsAt >= 0.f) {
    if (Now >= WindupEndsAt) {
     if(!IsValid(Hero)||!Hero->IsCombatLifecycleCurrent(TargetCombatEpoch))return;
     WindupEndsAt = -1.f;
     const auto Move = MoonfallAquatic::Move(AquaticProfileId, AquaticCommittedMove);
     const bool bHitEnvelope=MoonfallAquatic::Hits(Move, Target-Position, LockedAttackDirection);
     NextAttackAt = Now + MoonfallAquaticTactics::AttackRecovery(Profile.Recovery,
         MoonfallAquatic::RecoveryScale(AquaticPhase),AquaticCommittedMove!=0,Move.bRadial,bHitEnvelope);
     AquaticResolvedRecoveryUntil=NextAttackAt;
     AquaticAttackSequence=MoonfallAquaticTactics::AfterResolvedAttack(AquaticAttackSequence);
     RefreshAttackTellMarker(Now, Hero->bReduceMotion);
     UWorld* const ContactWorld=GetWorld();
     const uint32 ContactEpoch=TargetCombatEpoch;
     const auto CanPublishAquaticContact=[&](){
       return IsValid(this)&&!IsActorBeingDestroyed()&&ContactWorld&&GetWorld()==ContactWorld
           &&!ContactWorld->IsPaused()&&FMath::IsFinite(Health)&&Health>0.f&&HasLiveEncounterParent()
           &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->GetWorld()==ContactWorld
           &&Hero->IsPlayerControlled()&&CachedHero.Get()==Hero&&Hero->IsCombatLifecycleCurrent(ContactEpoch)
           &&UGameplayStatics::GetPlayerPawn(this,0)==Hero&&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f;
     };
     if(!CanPublishAquaticContact())return;
     if (bHitEnvelope) {
      float ActualDamage=0.f;
      FName GuardFeedback=NAME_None;
      const bool bParried = Move.bUnblockable
       ? Hero->ApplyMoonfallDodgeOnlyDamageFromMeasured(Move.Damage, Position, ActualDamage)
       : Hero->ApplyMoonfallDamageFromMeasured(Move.Damage, Position, ActualDamage,false,0,&GuardFeedback);
      ActualDamage=MoonfallAttackOutcome::FiniteHealthLoss(ActualDamage);
      const auto Outcome=MoonfallAttackOutcome::Classify(true,bParried,false,ActualDamage);
      if(!CanPublishAquaticContact())return;
      if (bParried) ApplyPostureDamage(ParryPostureDamage);
      else if(MoonfallAttackOutcome::MayPlayHitSound(Outcome))OnEnemyAttack();
      if(CanPublishAquaticContact()&&GetNetMode()!=NM_DedicatedServer&&!Target.ContainsNaN())
       PublishEnemyContact(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::PresentationName(Outcome))),
           FName(TEXT("Aquatic")),Outcome==MoonfallAttackOutcome::EResult::Hit?ActualDamage:0.f,Target,false,0,GuardFeedback);
     } else if(CanPublishAquaticContact()&&GetNetMode()!=NM_DedicatedServer&&!Position.ContainsNaN()) {
      // Only a resolved out-of-envelope move is a miss. Losing sight
      // earlier cancels the windup and does not publish an impact.
      PublishEnemyContact(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::PresentationName(
          MoonfallAttackOutcome::UnreachedOutcome(false,false)))),FName(TEXT("Aquatic")),0.f,Position);
     }
     return;
    }
    return;
   } else if (MoonfallAquaticTactics::MayCommitAttack(DistanceSq,NextMove.Reach,Now,NextAttackAt)) {
    AquaticResolvedRecoveryUntil=-1.f;
    AquaticCommittedMove = NextMoveId;
    const auto Move = MoonfallAquatic::Move(AquaticProfileId, AquaticCommittedMove);
    LockedAttackDirection = (Target-Position).GetSafeNormal();
    if (!LockedAttackDirection.GetSafeNormal2D().IsNearlyZero())
     SetActorRotation(FRotator(0.f,LockedAttackDirection.Rotation().Yaw,0.f));
    CurrentWindup = Move.Windup;
    WindupEndsAt = Now + CurrentWindup;
    CurrentAttackMultiplier = Move.bUnblockable ? 1.5f : 1.f;
    CurrentAttackRangeMultiplier = Move.Reach / Profile.Reach;
    RefreshAttackTellMarker(Now, Hero->bReduceMotion);
    return;
   }
   RefreshAttackTellMarker(Now, Hero->bReduceMotion);
   if (!bValid) return;
   FVector Destination = bClear ? Target : DungeonHomePosition;
   float SpeedScale=1.f;
   const bool bRecovering=MoonfallAquaticTactics::ResolvedRecovery(Now,NextAttackAt,AquaticResolvedRecoveryUntil);
   if(!bRecovering)AquaticResolvedRecoveryUntil=-1.f;
   const bool bReposition=MoonfallAquaticTactics::MayReposition(bClear,bRecovering,false);
   const bool bPatrol=MoonfallAquaticTactics::MayPatrol(bNativeSwim&&Hero->bWaterSwimming,
       Hero->bInsideAirPocket,bEngaged,float(FMath::Sqrt(TargetHomeSq)))
       && MoonfallAquaticTactics::WithinHome(SelfHomeSq,SelfDepthOffset);
   if(!bRecovering&&MoonfallAquaticTactics::MayInvestigate(bEngaged,bClear,Now,AquaticLastSeenAt)
      &&!AquaticLastSeenPosition.ContainsNaN()){
    Destination=AquaticLastSeenPosition;
    SpeedScale=0.70f;
   }else if (bPatrol) {
    const double Angle=MoonfallAquaticTactics::PatrolAngle(Now,Tactics.PatrolRate,GetUniqueID(),AquaticProfileId);
    const float Radius=Tactics.PatrolRadius*MoonfallOceanEvents::PatrolScale(OceanActivity,AquaticProfileId);
    Destination+=FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,
        FMath::Sin(Angle*2.0)*MoonfallAquaticTactics::PatrolHeight(AquaticProfileId));
    SpeedScale=0.35f;
   } else if (bReposition) {
    FVector Away=(Position-Target).GetSafeNormal2D();
    // Directly above/below a swimmer still has a predictable lateral escape.
    if (Away.IsNearlyZero()) Away=-GetActorForwardVector().GetSafeNormal2D();
    if (Away.IsNearlyZero()) Away=FVector::ForwardVector;
    const FVector Side(-Away.Y,Away.X,0.f);
    const float Direction=float(MoonfallAquaticTactics::RecoveryDirection(AquaticAttackSequence));
    Destination=Target+Away*MoonfallAquaticTactics::RecoverySpacing(NextMove.Reach,Tactics.RecoveryDistance)
        +Side*(Direction*Tactics.StrafeDistance);
    Destination.Z=DungeonHomePosition.Z+Direction*MoonfallAquaticTactics::RecoveryHeight(AquaticProfileId);
    SpeedScale=Tactics.RecoverySpeedScale;
   }
   Destination = DungeonHomePosition + (Destination-DungeonHomePosition).GetClampedToMaxSize(MoonfallAquaticTactics::HomeRadius);
   Destination.Z = FMath::Clamp(Destination.Z, DungeonHomePosition.Z-MoonfallAquaticTactics::HomeHalfDepth,
       DungeonHomePosition.Z+MoonfallAquaticTactics::HomeHalfDepth);
   if (!bClear || bReposition || DistanceSq > FMath::Square(MoonfallAquaticTactics::ApproachDistance(NextMove.Reach))) {
    const float FrostScale=Now<AquaticFrostUntil?MoonfallAquatic::FrostSwimScale(AquaticProfileId):1.f;
    const FVector Step = (Destination-Position).GetClampedToMaxSize(Profile.Speed*SafeAIDelta*SpeedScale*FrostScale);
    if (!Step.IsNearlyZero()) {
     // Pure vertical motion preserves the last horizontal facing.
     if(!Step.GetSafeNormal2D().IsNearlyZero())
      SetActorRotation(FRotator(0.f, Step.Rotation().Yaw, 0.f));
     FHitResult MoveHit;
     AddActorWorldOffset(Step, true, &MoveHit);
     if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
     const FVector Current=GetActorLocation();
     const double SlideBudget=MoonfallAquaticTactics::MeasuredSlideBudget(
         Step.Size(),MoveHit.Time,FVector::Dist(Position,Current),MoveHit.bBlockingHit,MoveHit.bStartPenetrating);
     if(SlideBudget>0.0&&!Current.ContainsNaN()&&!MoveHit.Normal.ContainsNaN()
        &&!MoveHit.Normal.IsNearlyZero()){
      const FVector Normal=MoveHit.Normal.GetSafeNormal();
      const FVector Tangent=FVector::VectorPlaneProject(Step*(1.0-MoveHit.Time),Normal)
          .GetClampedToMaxSize(SlideBudget);
      const FVector Candidate=Current+Tangent;
      const double CandidateHomeSq=FVector::DistSquared(Candidate,DungeonHomePosition);
      // Outside the authored envelope only permit a strictly inward
      // correction; never increase an existing depth or radius violation.
      if(!Tangent.IsNearlyZero()&&!Candidate.ContainsNaN()
         &&MoonfallAquaticTactics::MaySlideWithinHome(
             FVector::DistSquared(Current,DungeonHomePosition),Current.Z-DungeonHomePosition.Z,
             CandidateHomeSq,Candidate.Z-DungeonHomePosition.Z)
         &&FVector::DistSquared(Candidate,Destination)<FVector::DistSquared(Current,Destination)){
       FHitResult SlideHit;
       AddActorWorldOffset(Tangent,true,&SlideHit);
      }
     }
    }
   }
   return;
  }
  // Reject invalid actor transforms before targeting, pathfinding or attack hit checks.
 const FVector HeroPosition = Hero->GetActorLocation();
 const FVector EnemyPosition = GetActorLocation();
 if (HeroPosition.ContainsNaN() || EnemyPosition.ContainsNaN()) return;
 FVector Difference = HeroPosition - EnemyPosition;
 Difference.Z = 0.f;
 const float Distance = Difference.Size();
 if (!FMath::IsFinite(Distance)) return;
 // Sanctuary practice sentries never pursue players through the safe village.
 // Only deliberate close-range approaches activate their forgiving attacks.
 static const FName PracticeSimulationTag(TEXT("MoonfallSanctuaryPractice"));
 static const FName RangedRoleTag(TEXT("MoonfallEnemyRole_Ranged"));
 static const FName CasterRoleTag(TEXT("MoonfallEnemyRole_Caster"));
 const bool bSanctuaryPractice = ActorHasTag(PracticeSimulationTag);
 const bool bCasterCombatRole = !bBoss && !bSanctuaryPractice && ActorHasTag(CasterRoleTag);
 const bool bRangedCombatRole = !bBoss && !bSanctuaryPractice && (ActorHasTag(RangedRoleTag)||bCasterCombatRole);
 const auto Personality=MoonfallPackTactics::Personality(TacticalPersonality,
     !bBoss&&!bElite&&!bRangedCombatRole&&!bSanctuaryPractice);
 const bool bDebuffEligible=!bBoss&&!bElite&&!bSanctuaryPractice
    &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
 const float Chill=MoonfallSpellBook::ChillScale(ElementDebuffs,Now,bDebuffEligible);
 // Frost immobilizes eligible enemies and cancels committed attacks.
 // Periodic damage and common upkeep have already run above this gate.
 const bool bBloodBound=MoonfallSpellBook::BloodBound(ElementDebuffs,Now,
     bDebuffEligible&&MoonfallSpellBook::BloodBendingRace(RaceId));
 if(MoonfallSpellBook::Frozen(ElementDebuffs,Now,bDebuffEligible)||bBloodBound){
  WindupEndsAt=-1.f;
  BossWarningEndTime=-1.f;
  bComboSecondHitPending=false;
  bComboSecondHitActive=false;
  bCompanionAttackCommitted=false;
  LockedCompanionTarget.Reset();
  bSupportCastCommitted=false;
  bSupportWardCommitted=false;
  LockedSupportTarget.Reset();
  CommittedSwordAngle=-1;
  LockedAttackDirection=FVector::ZeroVector;
  NextAttackAt=FMath::Max(FMath::IsFinite(NextAttackAt)?NextAttackAt:Now,
      (bBloodBound?ElementDebuffs.BloodBindUntil:ElementDebuffs.FreezeUntil)+0.25f);
  RefreshLunarHorrorPose(Now,true);
  if(IsValid(AttackTellMarker)&&AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  return;
 }
 const auto RangedSpacing=MoonfallPackTactics::RangedSpacing(bCasterCombatRole);
 const float EffectiveAttackRange = bRangedCombatRole
   ? RangedSpacing.Attack : AttackRange;
 const int32 RangedPositionMode = bRangedCombatRole
   ? MoonfallPackTactics::RangedRepositionMode(Distance,bCasterCombatRole) : 0;
 if (bSanctuaryPractice && Distance > 450.f) {
  // A trainee may freely retreat: no lingering aim, tells or instant strike.
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  LockedAttackDirection = FVector::ZeroVector;
  bCanSeeHero = false;
  LastSawHeroAt = -100.f;
  InvestigationEndsAt = -1.f;
  SearchTravelEndsAt = -1.f;
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  NextAttackAt = FMath::Max(
      FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now,
      Now + MoonfallPracticeAI::ReapproachDelay);
  if (!FMath::IsNearlyEqual(PrimaryActorTick.TickInterval, MoonfallPracticeAI::IdleTickSeconds))
   SetActorTickInterval(MoonfallPracticeAI::IdleTickSeconds);
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  return;
 }
 // Far-away enemies use a slower think rate. Return to responsive combat
 // polling when the hero approaches, without per-frame work on idle mobs.
 const bool bInCombatArea = Distance < 2200.f;
 const bool bDashing = bBoss && BossSpecialMove == 3 && WindupEndsAt > Now
   && WindupEndsAt - Now <= 0.25f;
 // Dawnwalker/Assassin's Creed/Skyrim-style simulation LOD: retain authored enemies,
 // but wake nearby combat immediately and check distant dungeon mobs less often.
 // No enemy is removed, respawned, or granted free attacks by this optimization.
 // Bosses and elite encounters keep their existing responsiveness.
 static const FName DungeonSimulationTag(TEXT("MoonfallDungeonEncounter"));
 const bool bDungeonSimulationMember = ActorHasTag(DungeonSimulationTag);
 const bool bDistantDungeonMob = !bBoss && !bElite && !bInCombatArea
   && bDungeonSimulationMember;
 const float DesiredTickInterval = bDashing ? 0.03f
   : (bInCombatArea ? 0.1f
      : (bDistantDungeonMob ? (Distance >= 10000.f ? 2.0f : 1.0f) : 0.4f));
 if (!FMath::IsNearlyEqual(PrimaryActorTick.TickInterval, DesiredTickInterval)) {
  SetActorTickInterval(DesiredTickInterval);
 }
 // Returning guards retain their world presence instead of disappearing.
 // Use swept, bounded movement and no extra perception traces or path queries.
 // The longer out-of-combat tick interval must not slow return travel to a crawl.
 const auto ReturnToDungeonPost = [&]() {
  if (bBoss || bElite
      || !bDungeonSimulationMember
      || DungeonHomePosition.ContainsNaN()) return;
  FVector ToHome = DungeonHomePosition - GetActorLocation();
  ToHome.Z = 0.f;
  // Most distant guards are already at their post. Skip square roots there.
  const double HomeDistanceSq = ToHome.SizeSquared();
  if (!FMath::IsFinite(HomeDistanceSq) || HomeDistanceSq <= FMath::Square(85.0)) return;
  const float HomeDistance = static_cast<float>(FMath::Sqrt(HomeDistanceSq));
  if (!FMath::IsFinite(HomeDistance) || HomeDistance <= 85.f) return;
  const float SafeReturnSpeed = FMath::Clamp(
    FMath::IsFinite(ChaseSpeed) ? ChaseSpeed : 0.f, 0.f, 2000.f);
  const float ReturnDelta = FMath::IsFinite(DeltaSeconds)
    ? FMath::Clamp(DeltaSeconds, 0.f, 2.f) : 0.f;
  const float Step = FMath::Min(HomeDistance,
    SafeReturnSpeed * 0.6f * ReturnDelta);
  if (Step > 0.f) {
   const FVector ReturnDirection = ToHome.GetSafeNormal();
   FHitResult ReturnHit;
   AddActorWorldOffset(ReturnDirection * Step, true, &ReturnHit);
   // Try one swept sidestep when a doorframe blocks the direct journey home.
   // Throttle attempts across AI ticks; never teleport through world geometry.
   if (ReturnHit.bBlockingHit && Now >= NextObstacleSidestepAt) {
    NextObstacleSidestepAt = Now + 0.6f;
    // Slide along the actual obstacle surface first. Perpendicular-only
    // avoidance can keep pushing guards into angled dungeon doorframes.
    FVector Side = FVector::VectorPlaneProject(ReturnDirection, ReturnHit.Normal);
    Side.Z = 0.f;
    if (!Side.Normalize()) {
     Side = FVector(-ReturnDirection.Y, ReturnDirection.X, 0.f);
     const float Sign = (ObstacleSidestepCount % 2 == 0) ? 1.f : -1.f;
     Side *= Sign;
    }
    ++ObstacleSidestepCount;
    // A single 0.1-second AI step is too short to clear many doorframes.
    // Reserve a modest swept clearance step at most once per 0.6 seconds.
    const float SidestepDistance = FMath::Min(80.f,
      FMath::Max(Step, SafeReturnSpeed * 0.6f * 0.35f));
    FHitResult SidestepHit;
    AddActorWorldOffset(Side * SidestepDistance, true, &SidestepHit);
   }
  }
 };
 if (!bInCombatArea) {
  // Drop stale aggro once out of range; otherwise guards can stay stranded.
  if (!bBoss && (Now - LastSawHeroAt > 4.f)) {
   LastSawHeroAt = -100.f;
   InvestigationEndsAt = -1.f;
   SearchTravelEndsAt = -1.f;
   bCanSeeHero = false;
   ReturnToDungeonPost();
  }
  // Clear the entire attack commitment before sleeping the distant AI.
  // Only an interrupted attack needs recovery; idle enemies remain ready.
  if (WindupEndsAt > 0.f || bComboSecondHitPending || bComboSecondHitActive)
   NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, Now + 0.35f);
  CancelDivineSignature();
  bCompanionAttackCommitted = false;
  LockedCompanionTarget.Reset();
  CommittedSwordAngle = -1;
  LockedAttackDirection = FVector::ZeroVector;
  WindupEndsAt = -1.f;
  if (IsValid(AttackTellMarker) && AttackTellMarker->IsVisible())
   AttackTellMarker->SetVisibility(false);
  bComboSecondHitPending = false;
  bComboSecondHitActive = false;
  BossWarningEndTime = -1.f;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  return;
 }
 // Complete the full two-second elite retreat even after moving outside
 // melee range. Otherwise the pursuit branch would cancel it early.
 if (bElite && !bBoss && Now < TacticalRetreatUntil
     && Now >= HitReactionEndsAt && Now >= PostureBrokenUntil) {
  if (Distance > 1.f) {
   const FVector RetreatDirection = -Difference.GetSafeNormal2D();
   const float RetreatStep = 200.f * SafeAIDelta;
   FHitResult RetreatHit;
   AddActorWorldOffset(RetreatDirection * RetreatStep, true, &RetreatHit);
  }
  return;
 }
 if (WindupEndsAt > 0.f && Now >= WindupEndsAt) {
  if(!IsValid(Hero)||!Hero->IsCombatLifecycleCurrent(TargetCombatEpoch))return;
  const int32 ResolvedOpenerPhase = BossPhase;
  UWorld* const ResolvedAttackWorld=GetWorld();
  const uint32 ResolvedCombatEpoch=TargetCombatEpoch;
  const auto CanContinueResolvedAttack=[&](){
   return IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld()==ResolvedAttackWorld
       &&ResolvedAttackWorld&&!ResolvedAttackWorld->IsPaused()&&HasLiveEncounterParent()
       &&FMath::IsFinite(Health)&&Health>0.f&&BossPhase==ResolvedOpenerPhase
       &&FMath::IsFinite(WindupEndsAt)&&WindupEndsAt<0.f
       &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->IsPlayerControlled()
       &&Hero->GetWorld()==ResolvedAttackWorld&&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f
       &&CachedHero.Get()==Hero&&UGameplayStatics::GetPlayerPawn(this,0)==Hero
       &&Hero->IsCombatLifecycleCurrent(ResolvedCombatEpoch)
       &&!Hero->GetActorLocation().ContainsNaN()&&!GetActorLocation().ContainsNaN();
  };
  // Capture only the real resolving melee commitment, before clearing clocks.
  const int32 ResolvedLunarSignature=(HasNamedLunarIdentity()&&!bSupportCastCommitted
      &&!bCompanionAttackCommitted&&!bRangedCombatRole&&!bSanctuaryPractice
      &&MoonfallPackTactics::LunarSignatureMatchesRegion(CommittedLunarSignature,LunarHorrorRegion))?CommittedLunarSignature:0;
  const int ResolvedLunarStage=ResolvedLunarSignature>0?CommittedLunarStage:0;
  CommittedLunarSignature=0;
  CommittedLunarStage=0;
  const int32 ResolvedSwordAngle = CommittedSwordAngle;
  CommittedSwordAngle = -1;
  WindupEndsAt = -1.f;
  BossWarningEndTime = -1.f;
  // Clear the presentation before damage, projectile or support callbacks.
  RefreshAttackTellMarker(Now, Hero->bReduceMotion);
  if(!CanContinueResolvedAttack())return;
  // Heavy elite crushes demand recovery, leaving a counterattack window.
  // Preserve longer stagger recovery and cap invalid cooldown tuning.
  const float RecoveryCooldown = FMath::IsFinite(AttackCooldown) ? FMath::Clamp(AttackCooldown, 0.65f, 10.f) : 1.f;
  const float RoleRecovery = bRangedCombatRole && !bSupportCastCommitted && !bCompanionAttackCommitted && !bBoss && !bElite
    ? MoonfallPackTactics::RangedRecovery(RecoveryCooldown,bCasterCombatRole) : RecoveryCooldown;
  const bool bDomRecovery=bBoss&&DivineBossId==FName(TEXT("heaven_hell_ascendant"))
      &&ActorHasTag(FName(TEXT("MoonfallDomEncounter")))&&!bSanctuaryPractice;
  const float FormRecovery=bDomRecovery
      ?MoonfallDivineAbilities::DomRecovery(BossPhase,RoleRecovery,bDivineSignatureActive):RoleRecovery;
  const int32 RegionalRecoveryMove=bBoss&&!DungeonBossFamily.IsNone()
      &&Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))&&DivineBossId.IsNone()
      &&!bDomRecovery&&!bSanctuaryPractice&&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
      &&!bDivineSignatureActive&&!bComboSecondHitActive&&!bRangedCombatRole
      &&ActiveGuardianFootprint<0 ? BossSpecialMove : 0;
  const float AttackRecoveryAt = Now + FormRecovery
      + MoonfallBossPhase::RecoveryExtension(CurrentAttackMultiplier,bElite||bBoss,RegionalRecoveryMove)
      + MoonfallPackTactics::StagedLunarRecovery(ResolvedLunarSignature,ResolvedLunarStage);
  NextAttackAt = FMath::Max(FMath::IsFinite(NextAttackAt) ? NextAttackAt : Now, AttackRecoveryAt);
  // Resolve the committed support action instead of firing a projectile.
  if(bSupportCastCommitted){
   bSupportCastCommitted=false;
   const bool bWasWard=bSupportWardCommitted;
   bSupportWardCommitted=false;
   auto* Target=LockedSupportTarget.Get();
   LockedSupportTarget.Reset();
   NextAttackAt=FMath::Max(NextAttackAt,Now+MoonfallPackTactics::SupportRecovery);
   float Restored=0.f;
   bool bWardApplied=false;
   if(HasAuthority()&&HasLiveEncounterParent()&&IsValid(Target)&&Target!=this
       &&!Target->IsActorBeingDestroyed()&&Target->GetWorld()==GetWorld()&&Target->HasLiveEncounterParent()
       &&!Target->bBoss&&!Target->bElite
       &&!Target->ActorHasTag(FName(TEXT("MoonfallEnemyRole_Support")))
       &&!Target->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
       &&!Target->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
       &&IsValid(GetOwner())&&Target->GetOwner()==GetOwner()
       &&DungeonChamberIndex>=0&&Target->DungeonChamberIndex==DungeonChamberIndex
       &&Target->ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")))
       &&EncounterBoss.Get()==Target->EncounterBoss.Get()){
    const FVector From=GetActorLocation(),To=Target->GetActorLocation();
    if(!From.ContainsNaN()&&!To.ContainsNaN()&&FVector::DistSquared2D(From,To)<FMath::Square(550.f)
        &&FMath::Abs(From.Z-To.Z)<=100.f){
     FCollisionQueryParams Sight(SCENE_QUERY_STAT(MoonfallSupportResolve),false,this);
     FHitResult Block;
     if(!GetWorld()->LineTraceSingleByChannel(Block,From,To,ECC_Visibility,Sight)||Block.GetActor()==Target){
      if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
      if(IsValid(Target)&&!Target->IsActorBeingDestroyed()&&Target->GetWorld()==GetWorld()
          &&HasLiveEncounterParent()&&Target->HasLiveEncounterParent()
          &&IsValid(GetOwner())&&Target->GetOwner()==GetOwner()
          &&DungeonChamberIndex>=0&&Target->DungeonChamberIndex==DungeonChamberIndex
          &&EncounterBoss.Get()==Target->EncounterBoss.Get()){
      if(bWasWard){
       if(MoonfallPackTactics::CanSupportWard(Target->Health,Target->MaxHealthAtSpawn,
           Target->SupportWardsReceived,Now,Target->PostureBrokenUntil)){
        Target->SupportWardUntil=Now+MoonfallPackTactics::WardDuration;
        ++Target->SupportWardsReceived;
        bWardApplied=true;
       }
      }else{
      const float Heal=MoonfallPackTactics::SupportHeal(Target->Health,Target->MaxHealthAtSpawn,Target->SupportHealsReceived);
      if(Heal>0.f){
       const float Before=Target->Health;
       Target->Health=FMath::Min(Target->MaxHealthAtSpawn,Before+Heal);
       Restored=Target->Health-Before;
       if(Restored>0.f)++Target->SupportHealsReceived;
      }
      }
      }
     }
    }
   }
   if(bWasWard)OnSupportWardResolved(bWardApplied);
   else OnSupportHealResolved(Restored);
   return;
  }
  // A committed companion strike either hits that follower or misses.
  // Never redirect it to the hero if the follower moves, is dismissed or falls.
  if(bCompanionAttackCommitted){
   bCompanionAttackCommitted=false;
   auto* Target=LockedCompanionTarget.Get();LockedCompanionTarget.Reset();
   if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
    Mode->ResolveCompanionCounterAttack(Hero,this,Target,LockedAttackDirection,
         AttackDamage*FMath::Min(2.3f,CurrentAttackMultiplier),AttackRange*CurrentAttackRangeMultiplier);
   bComboSecondHitPending=false;bComboSecondHitActive=false;
   return;
  }
  if(bRangedCombatRole){
   AMoonfallEnemyProjectile* SpawnedProjectile=nullptr;
   FVector ProjectileMuzzle=FVector::ZeroVector;
   const FVector CommittedAim=LockedRangedAimPoint;
   const bool bCommittedCaster=bCasterCombatRole;
   const TWeakObjectPtr<UWorld> LaunchWorld=GetWorld();
   const auto CanFinishLaunch=[this,&LaunchWorld,Hero](){
    return IsValid(this)&&!IsActorBeingDestroyed()&&LaunchWorld.IsValid()&&GetWorld()==LaunchWorld.Get()
        &&FMath::IsFinite(Health)&&Health>0.f&&HasLiveEncounterParent()
        &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->GetWorld()==LaunchWorld.Get()
        &&Hero->IsPlayerControlled()&&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f;
   };
   // The bolt travels from a real muzzle point to the position locked when
   // the tell began. A later dodge can leave the projectile behind.
   if(HasAuthority()&&CanFinishLaunch()&&bCanSeeHero&&!CommittedAim.ContainsNaN()){
    ProjectileMuzzle=GetActorLocation()+GetActorForwardVector()*90.f+FVector(0.f,0.f,65.f);
    const FVector Direction=(CommittedAim-ProjectileMuzzle).GetSafeNormal();
    const float DamageScale=MoonfallPackTactics::RangedProjectileDamageScale(bCommittedCaster);
    const float ProjectileDamage=AttackDamage*FMath::Clamp(CurrentAttackMultiplier,0.1f,2.3f)*DamageScale;
    if(!ProjectileMuzzle.ContainsNaN()&&!Direction.ContainsNaN()&&!Direction.IsNearlyZero()
       &&FMath::IsFinite(ProjectileDamage)&&ProjectileDamage>0.f){
     const FTransform ProjectileTransform(Direction.Rotation(),ProjectileMuzzle);
     SpawnedProjectile=GetWorld()->SpawnActorDeferred<AMoonfallEnemyProjectile>(
       AMoonfallEnemyProjectile::StaticClass(),ProjectileTransform,this,nullptr,
       ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
     if(IsValid(SpawnedProjectile)&&!SpawnedProjectile->IsActorBeingDestroyed()){
      if(CanFinishLaunch()){
       SpawnedProjectile->Initialize(this,Hero,ProjectileDamage,Direction,
         MoonfallPackTactics::RangedProjectileSpeed(bCommittedCaster),bCommittedCaster);
       if(IsValid(SpawnedProjectile)&&!SpawnedProjectile->IsActorBeingDestroyed()){
        if(CanFinishLaunch())
         SpawnedProjectile->FinishSpawning(ProjectileTransform);
        else SpawnedProjectile->Destroy();
       }
      }else SpawnedProjectile->Destroy();
     }
     if(!IsValid(SpawnedProjectile)||SpawnedProjectile->IsActorBeingDestroyed()) SpawnedProjectile=nullptr;
    }
   }
   // FinishSpawning can synchronously invoke Blueprint and overlap callbacks.
   // Never mutate a defeated or destroyed shooter after that boundary.
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||
      !FMath::IsFinite(Health)||Health<=0.f||!HasLiveEncounterParent())return;
   bComboSecondHitPending=false;
   bComboSecondHitActive=false;
   if(IsValid(SpawnedProjectile)&&!SpawnedProjectile->IsActorBeingDestroyed())
    OnRangedProjectileFired(ProjectileMuzzle,CommittedAim,bCommittedCaster);
   return;
  }
  if (bBoss) DrawDebugSphere(GetWorld(), GetActorLocation(), AttackRange * CurrentAttackRangeMultiplier, 16, BossPhase >= 3 ? FColor::Magenta : FColor::Orange, false, 0.18f, 0, 2.f);
  // Dash displacement is handled gradually during its final windup.
  // Attack still resolves after the warning against the hero's live position.
  // Attack resolves against the hero's CURRENT position, so dodging works.
  // Commit attack direction when windup starts, rather than tracking the player
  // through a full turn. Wide sweeps cover a larger arc; spins remain 360 degrees.
  const FVector ImpactDirection = Difference.GetSafeNormal2D();
  const float FacingDot = FVector::DotProduct(LockedAttackDirection, ImpactDirection);
  const bool bSpinningSweep = bBoss && BossSpecialMove == 4;
  const float MinFacingDot = (BossSpecialMove == 1 || CurrentAttackRangeMultiplier > 1.2f)
    ? -0.35f : 0.f;
  const bool bWithinAttackArc = bDivineSignatureActive || bSpinningSweep || LockedAttackDirection.IsNearlyZero()
    || Difference.IsNearlyZero() || FacingDot >= MinFacingDot;
  // Z strikes the locked mark; Nyra pulses around her position at cast start.
  // Both signatures are avoidable by leaving the marked area before impact.
  const FVector DivineDelta=HeroPosition-DivineSignatureCenter;
  const FVector DivineSide(-DivineSignatureForward.Y,DivineSignatureForward.X,0);
  const bool bWithinDivineMarker = bDivineSignatureActive
    && MoonfallDivineAbilities::HitLocal(DivineSignatureShape,
       FVector::DotProduct(DivineDelta,DivineSignatureForward),
       FVector::DotProduct(DivineDelta,DivineSide),
       DivineSignatureRadius,DivineSignatureInnerRadius);
  const bool bWithinGuardianFootprint = ActiveGuardianFootprint >= 0 &&
    MoonfallGuardianFootprint::Hit(
      static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint),
      GuardianOrigin.X, GuardianOrigin.Y, GuardianTarget.X, GuardianTarget.Y,
      LockedAttackDirection.X, LockedAttackDirection.Y,
      HeroPosition.X, HeroPosition.Y, AttackRange * CurrentAttackRangeMultiplier);
  // Preserve the existing directional melee contract for untagged enemies.
  const bool bOrdinaryDirectionalMelee =
    bWithinAttackArc && Distance <= AttackRange * CurrentAttackRangeMultiplier;
  const bool bWithinBasicAttack = !bDivineSignatureActive &&
    (ActiveGuardianFootprint >= 0 ? bWithinGuardianFootprint : bOrdinaryDirectionalMelee);
  const bool bRelicContact=bDivineSignatureActive&&bCommittedRelicSurge;
  const int32 RelicProfile=bRelicContact?static_cast<int32>(MoonfallDivineAbilities::EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),ActorHasTag(FName(TEXT("MoonfallDomEncounter"))))):0;
  // Resolution event is emitted once for either hit or miss, before reset.
  if (bDivineSignatureActive) {
   const FName ResolvedMove = ActiveDivineMoveId;
   const FVector ResolvedCenter = DivineSignatureCenter;
   // A cast counts once at resolution, even when it misses. Staggers,
   // posture breaks, phase transitions and deaths do not consume an
   // alternate phase-three pattern before the cast actually resolves.
   MoonfallDivineAbilities::CommitForGod(MoonfallDivineAbilities::EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),ActorHasTag(FName(TEXT("MoonfallDomEncounter")))),DivineRotation,BossPhase,CommittedDivineIndex);
   CommittedDivineIndex=-1;
   DivineSignatureCastCount = FMath::Min(DivineSignatureCastCount + 1, 100000);
   const bool bResolvedRelic=bCommittedRelicSurge;
   bCommittedRelicSurge=false;
   bDivineSignatureActive = false;
   ActiveDivineMoveId = NAME_None;
   ClearDivineFootprint();
   RecordDivineRecoveryPose(ResolvedMove,bWithinDivineMarker?EMoonfallDivineVisualOutcome::ResolvedInside:EMoonfallDivineVisualOutcome::ResolvedOutside,bResolvedRelic);
   OnDivineAttackResolved(ResolvedMove, ResolvedCenter, bWithinDivineMarker);
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f
      ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
  }
  if(!CanContinueResolvedAttack())return;
  if (bWithinDivineMarker || bWithinBasicAttack) {
   // Do not damage the hero through solid arena walls or cover.
   FCollisionQueryParams SightParams(SCENE_QUERY_STAT(MoonfallMeleeSight), false);
   SightParams.AddIgnoredActor(this);
   FHitResult SightHit;
   const bool bBlocked = GetWorld()->LineTraceSingleByChannel(
       SightHit, GetActorLocation(), Hero->GetActorLocation(), ECC_Visibility, SightParams)
       && SightHit.GetActor() != Hero;
   if (!bBlocked) {
    // Damage must be finite and positive before dodge or parry callbacks fire.
    const float IncomingAttackDamage = AttackDamage * FMath::Min(2.3f, CurrentAttackMultiplier);
    if (!FMath::IsFinite(IncomingAttackDamage) || IncomingAttackDamage <= 0.f) return;
    // Practice uses the same damage/parry pipeline, but stops at one HP.
    const float EffectiveAttackDamage = bSanctuaryPractice
      ? MoonfallPracticeAI::NonLethalDamage(IncomingAttackDamage, Hero->Health)
      : IncomingAttackDamage;
    if (!FMath::IsFinite(EffectiveAttackDamage) || EffectiveAttackDamage <= 0.f) return;
    // One actual timed dodge rewards the hero and pressures only the
    // attacking enemy. Repeated overlapping hits cannot farm posture.
    const bool bPerfectDodge = Hero->TryRewardPerfectDodge();
    if(!CanContinueResolvedAttack())return;
    if (bPerfectDodge) {
     Hero->RegisterDodgeExecutionOpening(this);
     if(!CanContinueResolvedAttack())return;
     const float DodgePressure = FMath::IsFinite(PerfectDodgePostureDamage)
       ? FMath::Clamp(PerfectDodgePostureDamage, 0.f, 100.f) : 0.f;
     if (DodgePressure > 0.f) ApplyPostureDamage(DodgePressure);
     if(!CanContinueResolvedAttack())return;
     // Evading a committed strike interrupts the attacker's combo, creating
     // a real opening without adding more immunity to the hero.
     const float RecoverySeconds = FMath::IsFinite(PerfectDodgeRecoverySeconds)
       ? FMath::Clamp(PerfectDodgeRecoverySeconds, 0.f, 2.f) : 0.f;
     HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + RecoverySeconds);
     NextAttackAt = FMath::Max(NextAttackAt, HitReactionEndsAt + 0.35f);
     bComboSecondHitPending = false;
     bComboSecondHitActive = false;
     BossWarningEndTime = -1.f;
     bHasCachedNavigationWaypoint = false;
     CachedWaypoint = FVector::ZeroVector;
     OnPerfectDodged(DodgePressure);
     if(!CanContinueResolvedAttack())return;
    }
    const bool bDodgeOnlyStrike = bBoss
      && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))
      && bDungeonBossAttackDodgeOnly;
    float ActualDamage=0.f;
    FName GuardFeedback=NAME_None;
    const bool bParried = bDodgeOnlyStrike
      ? Hero->ApplyMoonfallDodgeOnlyDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ActualDamage)
      : (bElite && !bBoss && !bSanctuaryPractice && MoonfallOmniattack::ValidAngle(ResolvedSwordAngle)
          ? Hero->ApplyDirectionalSwordDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ResolvedSwordAngle, ActualDamage,&GuardFeedback)
          : Hero->ApplyMoonfallDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ActualDamage,bRelicContact,RelicProfile,&GuardFeedback));
    if(!CanContinueResolvedAttack())return;
    ActualDamage=MoonfallAttackOutcome::FiniteHealthLoss(ActualDamage);
    const auto Outcome=MoonfallAttackOutcome::Classify(true,bParried,bPerfectDodge,ActualDamage);
    if (!bSanctuaryPractice && (bElite || bBoss) && Health>0.f
        && (bPerfectDodge || bParried))
     LearnedDefense.Observe(bParried?1:2,Now);
    if (bParried) {
     // A successful parry ends this attack chain and opens counterplay.
     // Bosses recover sooner than ordinary enemies but cannot hit instantly.
     const float ParryStaggerSeconds = bBoss ? 0.45f : 0.75f;
     HitReactionEndsAt = FMath::Max(HitReactionEndsAt, Now + ParryStaggerSeconds);
     ApplyPostureDamage(FMath::Max(0.f, ParryPostureDamage));
     if(!CanContinueResolvedAttack())return;
     OnPerfectParried(ParryStaggerSeconds);
     if(!CanContinueResolvedAttack())return;
     // A parried non-boss elite can schedule one ordinary sweep, not a bonus hit.
     // The four-second memory and five-second re-arm cooldown bound the response.
     if (MoonfallEliteTactics::CanArm(bElite, bBoss, bSanctuaryPractice,
           Health > 0.f, Now < PostureBrokenUntil,
           Now >= NextAdaptiveSweepAllowedAt)) {
      AdaptiveSweepReadyUntil = Now + MoonfallEliteTactics::ParryMemorySeconds;
      NextAdaptiveSweepAllowedAt =
        Now + MoonfallEliteTactics::ParryResponseCooldownSeconds;
     }
     // Temporary visualization for editor/development builds until a Blueprint
     // implementation provides the finished impact animation and VFX.
#if ENABLE_DRAW_DEBUG
     DrawDebugSphere(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 75.f),
       bBoss ? 125.f : 95.f, 16, FColor::Cyan, false, 0.3f, 0, 3.f);
#endif
     NextAttackAt = FMath::Max(NextAttackAt, HitReactionEndsAt + 0.35f);
     bComboSecondHitPending = false;
     bComboSecondHitActive = false;
     BossWarningEndTime = -1.f;
     bHasCachedNavigationWaypoint = false;
     CachedWaypoint = FVector::ZeroVector;
    } else if (MoonfallAttackOutcome::MayPlayHitSound(Outcome)) {
     OnEnemyAttack();
     if(!CanContinueResolvedAttack())return;
    }
    if(GetNetMode()!=NM_DedicatedServer&&!HeroPosition.ContainsNaN()){
     PublishEnemyContact(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::PresentationName(Outcome))),
         FName(TEXT("Melee")),Outcome==MoonfallAttackOutcome::EResult::Hit?ActualDamage:0.f,HeroPosition,bRelicContact,RelicProfile,GuardFeedback);
     if(!CanContinueResolvedAttack())return;
    }
   } else if(CanContinueResolvedAttack()&&GetNetMode()!=NM_DedicatedServer&&!SightHit.ImpactPoint.ContainsNaN()) {
    PublishEnemyContact(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::PresentationName(
        MoonfallAttackOutcome::UnreachedOutcome(true,true)))),FName(TEXT("Melee")),0.f,SightHit.ImpactPoint);
    if(!CanContinueResolvedAttack())return;
   }
  } else if(CanContinueResolvedAttack()&&GetNetMode()!=NM_DedicatedServer) {
   // Miss feedback belongs at the attacker, never at a distant target.
   const FVector MissOrigin=GetActorLocation();
   if(!MissOrigin.ContainsNaN()){
    PublishEnemyContact(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::PresentationName(
        MoonfallAttackOutcome::UnreachedOutcome(false,false)))),FName(TEXT("Melee")),0.f,MissOrigin);
    if(!CanContinueResolvedAttack())return;
   }
  }
  // Synchronous damage/presentation callbacks can replace the player,
  // change boss phase, break posture, or invalidate the encounter.
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()
      ||!FMath::IsFinite(Health)||Health<=0.f||!HasLiveEncounterParent())return;
  if (bComboSecondHitPending) {
   if(!bBoss||!IsValid(Hero)||Hero->IsActorBeingDestroyed()
       ||Hero->GetWorld()!=GetWorld()||!Hero->IsPlayerControlled()
       ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero||CachedHero.Get()!=Hero
       ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f||GetWorld()->IsPaused()
       ||!Hero->IsCombatLifecycleCurrent(TargetCombatEpoch)
       ||!MoonfallBossPhase::CanContinueCombo(ResolvedOpenerPhase,BossPhase,Now,
          HitReactionEndsAt,PostureBrokenUntil,WindupEndsAt,BossPhaseMessageUntil)){
    bComboSecondHitPending = false;
    bComboSecondHitActive = false;
    return;
   }
   // The follow-up has its own tell and can be dodged or interrupted.
   const FVector FollowUpDifference = Hero->GetActorLocation() - GetActorLocation();
   if (FollowUpDifference.ContainsNaN()) {
    bComboSecondHitPending = false;
    bComboSecondHitActive = false;
    return;
   }
   bComboSecondHitPending = false;
   bComboSecondHitActive = true;
   CurrentWindup = BossPhase >= 3 ? 0.5f : 0.7f;
   CurrentAttackMultiplier = 0.9f;
   CurrentAttackRangeMultiplier = 1.15f;
   LockedAttackDirection = FollowUpDifference.GetSafeNormal2D();
   WindupEndsAt = Now + CurrentWindup;
   BossWarningEndTime = WindupEndsAt;
   if (bBoss && !DungeonBossFamily.IsNone()
       && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")))) {
    DungeonBossAttackLabel = FText::FromString(TEXT("COMBO FOLLOW-UP"));
    DungeonBossAttackWarningDuration = FMath::Clamp(CurrentWindup, 0.1f, 5.f);
    bDungeonBossAttackDodgeOnly = false;
   }
   RefreshAttackTellMarker(Now, Hero->bReduceMotion);
  } else {
   bComboSecondHitActive = false;
  }
  return;
 }
 // Keep the enemy committed to a telegraphed strike until it resolves. A player
 // stepping outside the basic range should not silently cancel a wider sweep.
 if (WindupEndsAt > 0.f) {
  if (bBoss && BossSpecialMove == 3 && WindupEndsAt - Now <= 0.25f) {
   // Sweep a bounded step each AI tick. Stop short of the hero, and stop at walls.
   const FVector DashVector = (Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
   const float Remaining = FMath::Max(0.f, Distance - 85.f);
   const float Step = FMath::Min(FMath::Min(960.f * SafeAIDelta, Remaining), 240.f);
   if (Step > 0.f) {
    FHitResult DashHit;
    AddActorWorldOffset(DashVector * Step, true, &DashHit);
   }
  }
  // Debug geometry reuses the existing AI tick. No extra actors or tick loops.
  const AMoonfallHeroPawn* Viewer = bBoss ? Hero : nullptr;
  const float WarningScale = IsValid(Viewer) ? Viewer->BossWarningScale : 1.f;
  // Debug geometry must not advertise a different defense from the live cue.
  // Damage intensity is not a dodge-only rule.
  const auto DebugDefense=static_cast<MoonfallAttackTellVisual::EDefenseCue>(GetActiveDefenseCue(Now));
  const FColor TellColor=DebugDefense==MoonfallAttackTellVisual::EDefenseCue::Red
      ?FColor(255,89,77):DebugDefense==MoonfallAttackTellVisual::EDefenseCue::Blue
      ?FColor(89,191,255):FColor::White;
  if (ActiveGuardianFootprint >= 0) {
   const auto Shape = static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint);
   const float Reach = AttackRange * CurrentAttackRangeMultiplier;
   const FVector Origin = GuardianOrigin - FVector(0.f,0.f,55.f);
   const FVector Target = GuardianTarget - FVector(0.f,0.f,55.f);
   // Elemental identity stays in the attack name and footprint shape;
   // neutral guardian geometry must not imply a special defense rule.
   const FColor ShapeColor = FColor::White;
   auto Circle = [&](const FVector& Center,float Radius) {
    DrawDebugCircle(GetWorld(), Center, Radius, 32, ShapeColor, false, 0.12f, 0, 3.f,
      FVector(1.f,0.f,0.f), FVector(0.f,1.f,0.f), false);
   };
   if (Shape == MoonfallGuardianFootprint::Shape::MoonboundRing) {
    Circle(Origin, Reach); Circle(Origin, Reach * 0.34f);
   } else if (Shape == MoonfallGuardianFootprint::Shape::VenomPool) {
    Circle(Target, Reach * 0.46f);
   } else if (Shape == MoonfallGuardianFootprint::Shape::EmberCharge) {
    const FVector Dir = LockedAttackDirection.GetSafeNormal2D();
    const FVector Side(-Dir.Y,Dir.X,0.f);
    const FVector End = Origin + Dir * (Reach*1.25f);
    DrawDebugLine(GetWorld(), Origin + Side*Reach*0.22f, End + Side*Reach*0.22f, ShapeColor, false, 0.12f, 0, 3.f);
    DrawDebugLine(GetWorld(), Origin - Side*Reach*0.22f, End - Side*Reach*0.22f, ShapeColor, false, 0.12f, 0, 3.f);
   } else if (Shape == MoonfallGuardianFootprint::Shape::EclipseCross) {
    DrawDebugLine(GetWorld(), Target + FVector(Reach,0,0), Target - FVector(Reach,0,0), ShapeColor, false, 0.12f, 0, 5.f);
    DrawDebugLine(GetWorld(), Target + FVector(0,Reach,0), Target - FVector(0,Reach,0), ShapeColor, false, 0.12f, 0, 5.f);
   }
   DrawDebugString(GetWorld(), GetActorLocation()+FVector(0.f,0.f,160.f),
      UTF8_TO_TCHAR(MoonfallGuardianFootprint::Name(Shape)), nullptr, FColor::White, 0.12f, false);
   return;
  }
  DrawDebugSphere(GetWorld(), GetActorLocation(), EffectiveAttackRange * CurrentAttackRangeMultiplier,
    bBoss ? 24 : 16, TellColor, false, 0.12f, 0, bBoss ? 1.f + WarningScale : 1.f);
  if(bRangedCombatRole&&!LockedRangedAimPoint.ContainsNaN()){
   const FVector Muzzle=GetActorLocation()+GetActorForwardVector()*90.f+FVector(0.f,0.f,65.f);
   // Projectile geometry is neutral unless its damage rule declares a defense cue.
   const FColor RangedColor=FColor::White;
   DrawDebugLine(GetWorld(),Muzzle,LockedRangedAimPoint,RangedColor,false,0.12f,0,3.f);
   DrawDebugSphere(GetWorld(),LockedRangedAimPoint,bCasterCombatRole?24.f:15.f,12,
     RangedColor,false,0.12f,0,2.f);
   DrawDebugString(GetWorld(),GetActorLocation()+FVector(0.f,0.f,190.f),
     bCasterCombatRole?TEXT("ARCANE BOLT"):TEXT("PROJECTILE"),nullptr,RangedColor,0.12f,false);
  }
  // Horizontal radius marker on the ground helps distinguish the dodge zone.
  if (bBoss) DrawDebugCircle(GetWorld(), GetActorLocation() - FVector(0.f,0.f,55.f),
    AttackRange * CurrentAttackRangeMultiplier, 24, TellColor, false, 0.12f, 0, 3.f * WarningScale,
    FVector(1.f,0.f,0.f), FVector(0.f,1.f,0.f), false);
  if (bDivineSignatureActive) {
   // Divine footprint geometry describes space, not a dodge-only rule.
   const FColor DivineColor=FColor::White;
   const FVector Marker=DivineSignatureCenter-FVector(0.f,0.f,55.f);
   if(DivineSignatureShape==MoonfallDivineAbilities::Shape::Radial){
    DrawDebugCircle(GetWorld(),Marker,DivineSignatureRadius,48,DivineColor,
      false,0.12f,0,3.f*WarningScale,FVector(1.f,0.f,0.f),FVector(0.f,1.f,0.f),false);
    if(DivineSignatureInnerRadius>0.f)
     DrawDebugCircle(GetWorld(),Marker,DivineSignatureInnerRadius,32,FColor::White,
       false,0.12f,0,3.f*WarningScale,FVector(1.f,0.f,0.f),FVector(0.f,1.f,0.f),false);
   }else{
    const FVector Side(-DivineSignatureForward.Y,DivineSignatureForward.X,0);
    const auto C=MoonfallDivineAbilities::Circles(DivineSignatureShape,DivineSignatureRadius,DivineSignatureInnerRadius);
    for(int I=0;I<C.Count;++I){
     const auto& D=C.Discs[I];
     DrawDebugCircle(GetWorld(),Marker+DivineSignatureForward*D.X+Side*D.Y,D.Radius,32,DivineColor,
       false,0.12f,0,3.f*WarningScale,FVector(1.f,0.f,0.f),FVector(0.f,1.f,0.f),false);
    }
    const auto F=MoonfallDivineAbilities::Rectangles(DivineSignatureShape,DivineSignatureRadius,DivineSignatureInnerRadius);
    for(int I=0;I<F.Count;++I){
     const auto& B=F.Boxes[I];
     const FVector C=Marker+DivineSignatureForward*B.X+Side*B.Y;
     const FVector U=DivineSignatureForward*B.HalfX,V=Side*B.HalfY;
     const FVector P[]={C-U-V,C+U-V,C+U+V,C-U+V};
     for(int J=0;J<4;++J)DrawDebugLine(GetWorld(),P[J],P[(J+1)%4],DivineColor,false,0.12f,0,3.f*WarningScale);
    }
   }
   const char* Label=MoonfallDivineAbilities::Label(TCHAR_TO_UTF8(*ActiveDivineMoveId.ToString()));
   if(Label)DrawDebugString(GetWorld(),DivineSignatureCenter+FVector(0.f,0.f,120.f),
      UTF8_TO_TCHAR(Label),
      nullptr,FColor::White,0.12f,false);
  }
  DrawDebugString(GetWorld(), GetActorLocation() + FVector(0.f,0.f,160.f), BossSpecialMove == 5 ? TEXT("SKYFALL SLAM") : (BossSpecialMove == 4 ? TEXT("SPINNING SWEEP") : (BossSpecialMove == 3 ? TEXT("DASH STRIKE") : (bComboSecondHitActive ? TEXT("COMBO FOLLOW-UP") : (BossSpecialMove == 2 ? TEXT("ECLIPSE SLAM") : (BossSpecialMove == 1 ? TEXT("MOON CLEAVE") : (CurrentAttackMultiplier > 2.f ? (bBoss ? TEXT("BOSS CRUSH") : TEXT("ELITE CRUSH")) : (CurrentAttackMultiplier > 1.5f ? TEXT("HEAVY") : (CurrentAttackRangeMultiplier > 1.f ? TEXT("SWEEP") : TEXT("STRIKE"))))))))), nullptr, TellColor, 0.12f, false);
  return;
 }
 // Ordinary enemies investigate a recently seen hero rather than tracking
 // the player through solid walls. Boss encounters retain full arena awareness.
 // Keep close-range awareness responsive, while reducing costly
 // visibility traces from distant ordinary enemies in crowded encounters.
 // Elites and dungeon scouts retain their existing faster perception rate.
 if (!bBoss && Now >= NextSightCheckAt) {
  const bool bWasVisible = bCanSeeHero;
  const bool bFastPerception = bElite ||
    (ActorHasTag(FName(TEXT("DungeonScout")))
     && ActorHasTag(FName(TEXT("MoonfallDungeonEncounter"))));
  const float SightInterval = !bFastPerception && Distance > 1200.f ? 0.7f : 0.45f;
  NextSightCheckAt = Now + SightInterval
    + 0.05f * static_cast<float>(GetUniqueID() % 3u);
  FCollisionQueryParams PerceptionParams(SCENE_QUERY_STAT(MoonfallEnemyPerception), false);
  PerceptionParams.AddIgnoredActor(this);
  FHitResult PerceptionHit;
  // Trace between upper-body points rather than floor-level actor origins.
  // This prevents small steps and raised dungeon floors from falsely
  // hiding a visible hero without adding another perception trace.
  const FVector EnemySightPoint = EnemyPosition + FVector(0.f, 0.f, 60.f);
  const FVector HeroSightPoint = HeroPosition + FVector(0.f, 0.f, 60.f);
  const bool bSightBlocked = GetWorld()->LineTraceSingleByChannel(
    PerceptionHit, EnemySightPoint, HeroSightPoint, ECC_Visibility, PerceptionParams)
    && PerceptionHit.GetActor() != Hero;
  bCanSeeHero = !bSightBlocked;
  // The old waypoint may lead toward the hero's now-hidden live position.
  // Invalidate it once when visibility changes, not on every sight tick.
  if (bCanSeeHero != bWasVisible) {
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
   NextPathRefreshAt = 0.f;
   // Give lost-target searches enough travel time to reach the last sighting.
   if (bWasVisible && !bCanSeeHero) {
    const bool bScout = ActorHasTag(FName(TEXT("DungeonScout")))
      && ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")));
    SearchTravelEndsAt = Now + (bScout ? 11.f : 8.f);
   }
  }
  if (bCanSeeHero) {
   LastSawHeroAt = Now;
   LastKnownHeroPosition = HeroPosition;
   InvestigationEndsAt = -1.f;
   SearchTravelEndsAt = -1.f;
  }
 }
 // Scouts remember only the last visible position, never the hero behind walls.
 // Their extra search window adds no additional line traces or path requests.
 const bool bDungeonScout = ActorHasTag(FName(TEXT("DungeonScout")))
   && ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")));
 const float LastSeenGrace = bDungeonScout ? 4.f : 2.5f;
 const bool bHasRecentSight = bBoss || (FMath::IsFinite(LastSawHeroAt)
   && Now - LastSawHeroAt <= LastSeenGrace)
   || (!bCanSeeHero && SearchTravelEndsAt > Now)
   || (!bCanSeeHero && InvestigationEndsAt > Now);
 if (!bHasRecentSight) {
  SearchTravelEndsAt = -1.f;
  InvestigationEndsAt = -1.f;
  bHasCachedNavigationWaypoint = false;
  CachedWaypoint = FVector::ZeroVector;
  NextPathRefreshAt = 0.f;
  ReturnToDungeonPost();
  return;
 }
 // Investigate at the last seen position, then disengage and return.
 // No extra sight traces or path requests during the investigation.
 if (!bBoss && !bCanSeeHero
     && FVector::DistSquared2D(EnemyPosition, LastKnownHeroPosition) <= FMath::Square(85.f)) {
  if (InvestigationEndsAt < 0.f) {
   SearchTravelEndsAt = -1.f;
   InvestigationEndsAt = Now + (bDungeonScout ? 2.f : 1.2f);
  }
  if (Now >= InvestigationEndsAt) {
   InvestigationEndsAt = -1.f;
   SearchTravelEndsAt = -1.f;
   LastSawHeroAt = -100.f;
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
   NextPathRefreshAt = 0.f;
   ReturnToDungeonPost();
  }
  return;
 }
 // Each divine phase compresses the signature cycle without shortening
 // its existing readable warning. Phase 1: fourth attack, phase 2: third,
 // phase 3: every second attack. Shared by range eligibility and selection.
 const int32 DivineSignatureInterval = MoonfallBossPhase::SignatureInterval(BossPhase);
 // Divine bosses can begin their distinct marked-area signature from a
 // measured spell range. Only the next scheduled signature is eligible:
 // normal blows, other bosses, elites and ordinary mobs remain melee-only.
 // This checks existing state without adding extra AI ticks or nav queries.
 const auto DivineGod=bBoss&&!DivineBossId.IsNone()?MoonfallDivineAbilities::EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),ActorHasTag(FName(TEXT("MoonfallDomEncounter")))):MoonfallDivineAbilities::God::None;
 const bool bDivineSignatureDue = bBoss
   && DivineGod!=MoonfallDivineAbilities::God::None
   && AttackSequence % DivineSignatureInterval == DivineSignatureInterval - 1;
 const int32 PlannedDivineIndex=bDivineSignatureDue
   ?MoonfallDivineAbilities::PlanForGod(DivineGod,DivineRotation,BossPhase,GetUniqueID(),DivineSignatureCastCount):-1;
 const auto PlannedDivineMove=MoonfallDivineAbilities::Select(DivineGod,BossPhase,PlannedDivineIndex);
 const bool bDivineRangedCastCandidate = bDivineSignatureDue
   && WindupEndsAt < 0.f && Now >= NextAttackAt
   && Distance > AttackRange && Distance <= 750.f
   && Distance<=MoonfallDivineAbilities::CastRange(PlannedDivineMove);
 // Ranged spells need a clear sightline when the warning begins. Evaluate
 // only ready signatures and cache a result for half a second to avoid
 // extra line traces on every think tick around solid world geometry.
 if (bDivineRangedCastCandidate && Now >= NextDivineCastSightAt) {
  NextDivineCastSightAt = Now + 0.5f;
  FCollisionQueryParams DivineSightParams(SCENE_QUERY_STAT(MoonfallDivineCastSight), false);
  DivineSightParams.AddIgnoredActor(this);
  FHitResult DivineSightHit;
  bDivineCastLineClear = !GetWorld()->LineTraceSingleByChannel(
    DivineSightHit, EnemyPosition, HeroPosition, ECC_Visibility, DivineSightParams)
    || DivineSightHit.GetActor() == Hero;
 }
 const bool bDivineRangedCastReady = bDivineRangedCastCandidate && bDivineCastLineClear;
 const bool bRangedNeedsReposition = bRangedCombatRole && bCanSeeHero
   && RangedPositionMode != 0;
 if ((Distance > EffectiveAttackRange || (!bBoss && !bCanSeeHero) || bRangedNeedsReposition)
     && Distance < 2200.f && !bDivineRangedCastReady) {
  FHitResult Hit;
  FVector Target = (!bBoss && !bCanSeeHero) ? LastKnownHeroPosition : Hero->GetActorLocation();
  // Give different ordinary enemies stable approach lanes instead of all
  // pursuing the same point. Eight fixed approach lanes avoid per-tick random
  // jitter, extra neighbor searches, and new navigation queries.
  if (bRangedNeedsReposition) {
   // Archers and casters hold separate firing lanes and side offsets.
   // Both retain the same cached NavMesh route and swept movement.
   FVector TowardHero=Difference.GetSafeNormal2D();
   // Coincident horizontal positions still need a deterministic retreat lane.
   if(TowardHero.ContainsNaN() || TowardHero.IsNearlyZero()){
    TowardHero=GetActorForwardVector().GetSafeNormal2D();
    if(TowardHero.ContainsNaN() || TowardHero.IsNearlyZero())
     TowardHero=FVector::ForwardVector;
   }
   const FVector Side(-TowardHero.Y,TowardHero.X,0.f);
   Target=HeroPosition-TowardHero*RangedSpacing.Preferred
     +Side*MoonfallPackTactics::ApproachLaneSign(GetUniqueID())*RangedSpacing.SideOffset;
  } else if ((bBoss || bCanSeeHero) && Distance > EffectiveAttackRange * 2.f && Distance < 900.f) {
   const FVector Side(-Difference.Y, Difference.X, 0.f);
   float FlankSign = 1.f;
   float FlankDistance = 0.f;
   if (bBoss) {
    // Preserve phase-one direct pursuit and existing phase-two side swaps.
    if (BossPhase >= 2) {
     FlankSign = AttackSequence % 2 == 0 ? -1.f : 1.f;
     FlankDistance = 175.f;
    }
   } else if (bElite) {
    // Switch flank side after a low-health withdrawal.
    FlankSign = bRetreatFlankLeft ? -1.f : 1.f;
    FlankDistance = 125.f;
   } else if (bDungeonScout) {
    // Visible-target-only scout flank. Keep cached path budget and collision
    // sweeping identical to other enemies; never flank an unseen hero.
    FlankSign = GetUniqueID() % 2u == 0u ? -1.f : 1.f;
    FlankDistance = 185.f;
   } else {
    // Deterministic actor-local lanes: left/right, near/wide. Collision
    // sweeps still protect against walls and occupied corridors.
    const uint32 LaneActorId = GetUniqueID();
    FlankSign = MoonfallPackTactics::ApproachLaneSign(LaneActorId);
    FlankDistance = MoonfallPackTactics::ApproachLaneDistance(LaneActorId);
   }
   Target += Side.GetSafeNormal() * FMath::Min(220.f,FlankDistance*Personality.Flank) * FlankSign;
  }
  // Solve paths only when the cache expires. Use the live hero position when
  // navigation is unavailable, and never chase an uninitialized waypoint.
  if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld())) {
   if (!FMath::IsFinite(NextPathRefreshAt) || Now >= NextPathRefreshAt) {
    // Spread pack path queries predictably without reducing close combat
    // responsiveness. Ordinary distant pursuers refresh less frequently;
    // bosses and elites keep their existing half-second navigation budget.
    const float PathRefreshBase = (!bBoss && !bElite && Distance > 1100.f) ? 0.85f : 0.5f;
    NextPathRefreshAt = Now + PathRefreshBase
      + 0.05f * static_cast<float>(GetUniqueID() % 5u);
    FNavLocation Point;
    // Never submit corrupt targets or projected goals to Unreal's path solver.
    // Short-circuit invalid vectors without adding any navigation queries.
    if (!Target.ContainsNaN()
        && Nav->ProjectPointToNavigation(Target, Point)
        && !Point.Location.ContainsNaN()) {
     UNavigationPath* Path = Nav->FindPathToLocationSynchronously(GetWorld(), GetActorLocation(), Point.Location, this);
     // Both complete and partial paths may yield a reachable first corner.
     // If a route has no usable segment, do not move directly through walls.
     // Retry only at the existing cached navigation cadence.
     // Reject corrupt path corners before storing or steering toward them.
     // FVector::ContainsNaN also detects infinite components.
     // A live UObject can still contain an invalid navigation path.
     // Valid partial paths remain usable; only invalid routes fail closed.
     const bool bHasPathSegment = IsValid(Path) && Path->IsValid()
       && Path->PathPoints.Num() > 1;
     const FVector FirstCorner = bHasPathSegment
       ? Path->PathPoints[1] : FVector::ZeroVector;
     bNavigationRouteUnavailable = !bHasPathSegment || FirstCorner.ContainsNaN();
     bHasCachedNavigationWaypoint = !bNavigationRouteUnavailable;
     CachedWaypoint = bHasCachedNavigationWaypoint ? FirstCorner : FVector::ZeroVector;
     if (bHasCachedNavigationWaypoint) {
      // Tight doorways can produce several near-identical starting corners.
      // Skip up to eight already-reached corners from this single cached path,
      // rather than re-solving the same route every AI tick.
      // Use full 3D distance so stacked floors do not look reached.
      const int32 MaxCornersToCheck = FMath::Min(Path->PathPoints.Num(), 9);
      for (int32 CornerIndex = 2; CornerIndex < MaxCornersToCheck
           && FVector::DistSquared(GetActorLocation(), CachedWaypoint) < FMath::Square(65.f);
           ++CornerIndex) {
       const FVector NextCorner = Path->PathPoints[CornerIndex];
       if (NextCorner.ContainsNaN()) {
        // Fail closed if a later corner is corrupt, including infinities.
        bNavigationRouteUnavailable = true;
        bHasCachedNavigationWaypoint = false;
        CachedWaypoint = FVector::ZeroVector;
        break;
       }
       CachedWaypoint = NextCorner;
      }
     }
    } else {
     // The target cannot be projected onto the current navigation mesh.
     bNavigationRouteUnavailable = true;
     bHasCachedNavigationWaypoint = false;
     CachedWaypoint = FVector::ZeroVector;
    }
   }
   if (CachedWaypoint.ContainsNaN()) {
    // A corrupted cached corner must not become a direct wall chase or
    // trigger a synchronous path solve on every subsequent AI tick.
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
    bNavigationRouteUnavailable = true;
    if (!FMath::IsFinite(NextPathRefreshAt) || NextPathRefreshAt <= Now)
     NextPathRefreshAt = Now + 0.25f;
   }
   if (bHasCachedNavigationWaypoint) {
    // A valid waypoint at world origin must remain navigable.
    // Steering remains in the horizontal plane below, but waypoint arrival
    // must include height so an upper-floor corner is never mistaken for
    // a reached lower-floor corner.
    const FVector ToWaypoint = CachedWaypoint - GetActorLocation();
    // Keep following the reachable corner even on the tick that requests
    // a refresh. Falling back to the distant goal here sends partial-path
    // pursuers straight into walls before the next NavMesh result arrives.
    Target = CachedWaypoint;
    if (ToWaypoint.SizeSquared() < FMath::Square(65.f)) {
     // A partial path can end at this corner with no reachable next point.
     // Do not solve the same path every AI tick while standing here: schedule
     // one prompt retry, but never postpone an already-earlier refresh.
     // This bounds repeated synchronous solves in large enemy crowds.
     if (!FMath::IsFinite(NextPathRefreshAt)
         || NextPathRefreshAt > Now + 0.25f)
      NextPathRefreshAt = Now + 0.25f;
    }
   }
  } else {
   // Preserve direct chase without NavSystem, and discard the old NavMesh
   // cache so its first restored tick requests a fresh path.
   bNavigationRouteUnavailable = false;
   bHasCachedNavigationWaypoint = false;
   CachedWaypoint = FVector::ZeroVector;
   NextPathRefreshAt = 0.f;
  }
  // A failed NavMesh solve must not turn into repeated wall collision sweeps.
  // The next regular cached refresh can recover when the mesh/goal changes.
  if (bNavigationRouteUnavailable) return;
  FVector Direction = Target - GetActorLocation();
  Direction.Z = 0.f;
  if (Direction.ContainsNaN()) return;
  // A brief re-entry chase bonus rewards the two-second withdrawal
  // without increasing damage, attack frequency, or extra navigation queries.
  const bool bTacticalReengage = bElite && !bBoss
    && Now >= TacticalRetreatUntil && Now < TacticalReengageUntil;
  const float SafeChaseSpeed = FMath::Clamp(FMath::IsFinite(ChaseSpeed) ? ChaseSpeed : 0.f, 0.f, 2000.f);
  const float ChaseMultiplier = (bTacticalReengage ? 1.2f : 1.f) * (bCanSeeHero?Personality.Chase:1.f);
  // Never walk past a nearby cached corner in one AI tick. Overshooting
  // short segments makes doorway pursuers jitter between two waypoints.
  // Keep the existing capped movement speed and single swept move.
  const float ChaseStep = FMath::Min(Direction.Size(),
    FMath::Min(2400.f,SafeChaseSpeed * ChaseMultiplier) * SafeAIDelta * Chill);
  // A stationary enemy at a cached corner needs no collision sweep.
  // Keep its existing path refresh deadline and let the next tick retry.
  if (!FMath::IsFinite(ChaseStep) || ChaseStep <= 0.f) return;
  const FVector ChaseDirection = Direction.GetSafeNormal();
  if (ChaseDirection.ContainsNaN() || ChaseDirection.IsZero()) return;
  AddActorWorldOffset(ChaseDirection * ChaseStep, true, &Hit);
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f
      ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()
      ||!Hero->IsPlayerControlled()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
  // Track whether this tick's optional swept escape made it past the wall.
  // A successful escape can keep its cached NavMesh route until the next
  // normal refresh instead of forcing a new synchronous solve.
  bool bSidestepClearedObstacle = false;
  // Collision can trap packs at tight doorways. First try one short
  // sideways swept step, alternating sides on successive collisions.
  // Rate-limit attempts so wall contact never triggers an extra movement
  // sweep or synchronous path query every AI tick.
  if(!FMath::IsFinite(NextObstacleSidestepAt))NextObstacleSidestepAt=Now;
  if (Hit.bBlockingHit && Now >= NextObstacleSidestepAt
      && SafeAIDelta > 0.f && !Direction.IsNearlyZero()) {
   NextObstacleSidestepAt = Now + 0.6f;
   // Slide along the obstacle face, rather than making tiny perpendicular
   // nudges that can repeatedly fail at angled doorways.
   FVector Side = FVector::VectorPlaneProject(Direction.GetSafeNormal2D(), Hit.Normal);
   Side.Z = 0.f;
   if (!Side.Normalize()) {
    Side = FVector(-Direction.Y, Direction.X, 0.f).GetSafeNormal();
    const float SideSign = ((GetUniqueID() + static_cast<uint32>(ObstacleSidestepCount)) % 2u == 0u) ? -1.f : 1.f;
    Side *= SideSign;
   }
   ++ObstacleSidestepCount;
   // A second blocked slide means the surface route failed. Try its
   // opposite direction on the next cooldown, not on this AI tick.
   if (bReverseCombatWallSlide) Side *= -1.f;
   const float EscapeDistance = FMath::Min(80.f,
     FMath::Max(SafeChaseSpeed * SafeAIDelta, SafeChaseSpeed * 0.2f));
   const FVector EscapeStart = GetActorLocation();
   FHitResult EscapeHit;
   if(Side.ContainsNaN()||Side.IsNearlyZero()||!FMath::IsFinite(EscapeDistance)||EscapeDistance<=0.f)return;
   AddActorWorldOffset(Side * EscapeDistance, true, &EscapeHit);
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f
       ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()
       ||!Hero->IsPlayerControlled()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
   // A non-blocking sweep is not proof that the actor moved. If world
   // movement was suppressed, keep the cached route eligible for recovery.
   // Ignore sub-centimeter displacement that cannot clear a doorway.
   const bool bEscapeMadeProgress = FVector::DistSquared2D(EscapeStart, GetActorLocation())
     > FMath::Square(1.f);
   bSidestepClearedObstacle = !EscapeHit.bBlockingHit && bEscapeMadeProgress;
   // A failed or motionless escape reverses on the next cooldown.
   bReverseCombatWallSlide = bSidestepClearedObstacle ? false : !bReverseCombatWallSlide;
  } else if (!Hit.bBlockingHit) {
   bReverseCombatWallSlide = false;
  }
  // A blocked movement only invalidates the route when the swept escape
  // did not clear the obstacle. Keep the original 0.5-second cooldown even
  // after a successful slide so dense packs do not spam synchronous solves.
  if(!FMath::IsFinite(NextBlockedRepathAt))NextBlockedRepathAt=Now;
  if (Hit.bBlockingHit && Now >= NextBlockedRepathAt) {
   NextBlockedRepathAt = Now + 0.5f;
   if (!bSidestepClearedObstacle) {
    NextPathRefreshAt = 0.f;
    bHasCachedNavigationWaypoint = false;
    CachedWaypoint = FVector::ZeroVector;
   }
  }
 } else if (Distance <= EffectiveAttackRange || bDivineRangedCastReady) {
  // Elites and advanced bosses reposition between strikes, not during
  // locked attack windups or posture breaks. A small sideways sweep keeps
  // combat mobile while preserving walls, hit arcs and dodge windows.
  if (!bDivineRangedCastReady
      && (bRangedCombatRole || bElite || (bBoss && BossPhase >= 2 ) || (bCanSeeHero && Personality.Strafe>1.f))
      && WindupEndsAt < 0.f && Now < NextAttackAt
      && Now >= HitReactionEndsAt && Now >= PostureBrokenUntil
      && (bRangedCombatRole || Distance > AttackRange * 0.45f) && Distance > 1.f) {
   const FVector StrafeSide(-Difference.Y, Difference.X, 0.f);
   const bool bOrdinaryRanged=bRangedCombatRole&&!bBoss&&!bElite&&!bSanctuaryPractice
       &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
   const float StrafeSign = bOrdinaryRanged
       ? MoonfallPackTactics::RangedStrafeSign(GetUniqueID(),AttackSequence)
       : ((AttackSequence % 2 == 0) ? -1.f : 1.f);
   // Bonus-pack leaders can pressure a flank faster without changing
   // boss movement, ordinary elites, attack timing, or the sweep collision.
   const bool bDungeonPackLeader = bElite
     && ActorHasTag(FName(TEXT("MoonfallDungeonBonus")))
     && ActorHasTag(FName(TEXT("DungeonPackLeader")));
   const float StrafeSpeed = bOrdinaryRanged
       ? MoonfallPackTactics::RangedStrafeSpeed(bCasterCombatRole,Distance)
       : (bRangedCombatRole ? 45.f : (bBoss ? 95.f : (bDungeonPackLeader ? 100.f : 70.f)));
   const FVector StrafeStep = StrafeSide.GetSafeNormal() * StrafeSign
     * StrafeSpeed * Personality.Strafe * SafeAIDelta * Chill;
   if (!bSanctuaryPractice && !StrafeStep.IsNearlyZero()) {
    FHitResult StrafeHit;
    if(StrafeStep.ContainsNaN())return;
    AddActorWorldOffset(StrafeStep, true, &StrafeHit);
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f
        ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()
        ||!Hero->IsPlayerControlled()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
   }
  }
  if ((bBoss || bCanSeeHero) && WindupEndsAt < 0.f && Now >= NextAttackAt) {
   // Small-pack coordination: yield to existing nearby committed attack tells.
   // Scan only at attack decisions, not on every AI tick;
   // cap work even in massive continuously explored regions.
   static const FName DungeonEncounterTag(TEXT("MoonfallDungeonEncounter"));
   static const FName SupportRoleTag(TEXT("MoonfallEnemyRole_Support"));
   static const FName AquaticRoleTag(TEXT("MoonfallAquaticPreview"));
   const bool bDungeonRole = ActorHasTag(DungeonEncounterTag);
   bSupportCastCommitted=false;
   bSupportWardCommitted=false;
   LockedSupportTarget.Reset();
   AMoonfallEnemy* SupportCandidate=nullptr;
   MoonfallPackTactics::FSupportPriority HealPriority{};
   AMoonfallEnemy* WardCandidate=nullptr;
   MoonfallPackTactics::FSupportPriority WardPriority{};
   const bool bSupportReady=HasAuthority()&&bDungeonRole&&!bBoss&&!bElite
      &&bCasterCombatRole&&SupportAttemptsUsed>=0&&SupportAttemptsUsed<MoonfallPackTactics::SupportAttempts
      &&ActorHasTag(SupportRoleTag);
   if (!bBoss && !bSanctuaryPractice && (!bElite || bDungeonRole)) {
    const AMoonfallEnemy* Parent=EncounterBoss.Get();
    const bool bParentWinding=IsValid(Parent)&&HasLiveEncounterParent()&&FMath::IsFinite(Parent->WindupEndsAt)&&Parent->WindupEndsAt>Now;
    int32 NearbyWindingAllies = 0;
    float RemainingWarning=bParentWinding?Parent->WindupEndsAt-Now:0.f;
    int32 ScannedActors = 0;
    int32 ConsideredAllies = 0;
    const FVector PackOrigin = GetActorLocation();
    if(PackOrigin.ContainsNaN())return;
    // Cap the iterator itself, not only eligible allies. Large worlds can
    // contain many bosses, defeated actors, and inactive enemies.
    for (TActorIterator<AMoonfallEnemy> It(GetWorld());
         It && ScannedActors < 64 && ConsideredAllies < 32; ++It) {
     ++ScannedActors;
     AMoonfallEnemy* Other = *It;
     // Ignore teardown and invalid-health actors before consuming the limited
     // candidate budget or delaying another enemy's attack.
     if (!IsValid(Other) || Other == this || Other->IsActorBeingDestroyed()
         || Other->GetWorld()!=GetWorld()
         || !FMath::IsFinite(Other->Health) || Other->Health <= 0.f
         || !Other->HasLiveEncounterParent()
         || Other->bBoss || (Other->bElite && !bDungeonRole)
         || Other->ActorHasTag(PracticeSimulationTag)) continue;
     // A dungeon mob only coordinates with enemies from its own dungeon.
     // Never let an adjacent room/dungeon or open-world actor consume a slot.
     const auto* OtherParent=Other->EncounterBoss.Get();
     if(!MoonfallPackTactics::SameParentGroup(IsValid(Parent),IsValid(OtherParent),Parent==OtherParent))continue;
     const bool bDungeonMember = bDungeonRole;
     const bool bOtherDungeonMember = Other->ActorHasTag(DungeonEncounterTag);
     if (bDungeonMember || bOtherDungeonMember) {
      if (!bDungeonMember || !bOtherDungeonMember
          || !IsValid(GetOwner()) || Other->GetOwner() != GetOwner()
          || DungeonChamberIndex < 0 || Other->DungeonChamberIndex != DungeonChamberIndex) continue;
     }
     // Distant allies must not exhaust our small decision-time candidate
     // budget before nearby windups can be considered. Reject corrupt
     // positions too, while preserving the outer 64-actor scan limit.
     const FVector AllyPosition=Other->GetActorLocation();
     const double AllyDistanceSquared=FVector::DistSquared2D(AllyPosition,PackOrigin);
     if (!FMath::IsFinite(AllyDistanceSquared)
         || AllyDistanceSquared >= FMath::Square(550.0)
         || AllyPosition.ContainsNaN()
         || FMath::Abs(AllyPosition.Z-PackOrigin.Z)>100.0) continue;
     ++ConsideredAllies;
     const bool bSupportEligible=bSupportReady&&!Other->bElite
       &&!Other->ActorHasTag(SupportRoleTag)&&!Other->ActorHasTag(AquaticRoleTag);
     if(bSupportEligible){
      const bool bHeal=MoonfallPackTactics::SupportHeal(Other->Health,Other->MaxHealthAtSpawn,Other->SupportHealsReceived)>0.f;
      const bool bWard=MoonfallPackTactics::CanSupportWard(Other->Health,Other->MaxHealthAtSpawn,
          Other->SupportWardsReceived,Now,Other->PostureBrokenUntil);
      if(bHeal||bWard){
       const MoonfallPackTactics::FSupportPriority Priority{Other->Health/Other->MaxHealthAtSpawn,
           AllyDistanceSquared,Other->GetUniqueID(),true};
       const bool bBetterHeal=bHeal&&MoonfallPackTactics::BetterSupport(Priority,HealPriority);
       const bool bBetterWard=bWard&&MoonfallPackTactics::BetterSupport(Priority,WardPriority);
       // Trace only candidates that can improve the current reachable choice.
       // The existing 32-ally budget bounds additional visibility queries.
       if(bBetterHeal||bBetterWard){
        FCollisionQueryParams TriageSight(SCENE_QUERY_STAT(MoonfallSupportTriage),false,this);
        FHitResult TriageBlock;
        if(!GetWorld()->LineTraceSingleByChannel(TriageBlock,PackOrigin,AllyPosition,ECC_Visibility,TriageSight)
           ||TriageBlock.GetActor()==Other){
         if(bBetterHeal){HealPriority=Priority;SupportCandidate=Other;}
         if(bBetterWard){WardPriority=Priority;WardCandidate=Other;}
        }
       }
      }
     }
     // A corrupt infinite windup must not reserve an attack slot forever.
     // Failed/NaN timers also cannot represent a real active warning.
     if (FMath::IsFinite(Other->WindupEndsAt) && Other->WindupEndsAt > Now) {
      RemainingWarning=FMath::Max(RemainingWarning,Other->WindupEndsAt-Now);
      if (++NearbyWindingAllies >= 2) break;
     }
    }
    if (bParentWinding || MoonfallPackTactics::ShouldYieldAttackSlot(NearbyWindingAllies)) {
     const bool bLeader=bElite&&bDungeonRole&&ActorHasTag(FName(TEXT("MoonfallDungeonBonus")))
       &&ActorHasTag(FName(TEXT("DungeonPackLeader")));
     const float SlotDelay=MoonfallPackTactics::CoordinatedRetry(
       MoonfallPackTactics::AttackSlotDelay(FMath::Max(NearbyWindingAllies,bParentWinding?1:0),GetUniqueID()),
       RemainingWarning,bLeader);
     NextAttackAt = Now + SlotDelay;
     const float YieldStep=MoonfallPackTactics::FormationYieldStep(Distance,AttackRange,SafeAIDelta,
       !bElite&&!bRangedCombatRole&&bCanSeeHero&&Now>=HitReactionEndsAt&&Now>=PostureBrokenUntil,
       TacticalPersonality);
     if(YieldStep>0.f){
      const FVector Side(-Difference.Y,Difference.X,0.f);
      const FVector Offset=Side.GetSafeNormal2D()*MoonfallPackTactics::ApproachLaneSign(GetUniqueID())*YieldStep;
      if(!Offset.ContainsNaN()&&!Offset.IsNearlyZero()){
       FHitResult YieldHit;
       AddActorWorldOffset(Offset,true,&YieldHit);
      }
     }
     return;
    }
   }
   // Prefer healing critical allies; fall back to one ward if the heal
   // candidate becomes invalid or obstructed. At most two commit traces.
   if(bSupportReady)for(int32 Choice=0;Choice<2;++Choice){
    const bool bChooseWard=Choice==1;
    AMoonfallEnemy* Candidate=bChooseWard?WardCandidate:SupportCandidate;
    const auto CanSupportCandidate=[&](){
     return IsValid(Candidate)&&Candidate!=this&&!Candidate->IsActorBeingDestroyed()
         &&Candidate->GetWorld()==GetWorld()&&Candidate->HasLiveEncounterParent()
         &&!Candidate->bBoss&&!Candidate->bElite&&!Candidate->ActorHasTag(SupportRoleTag)
         &&!Candidate->ActorHasTag(AquaticRoleTag)&&!Candidate->ActorHasTag(PracticeSimulationTag)
         &&IsValid(GetOwner())&&Candidate->GetOwner()==GetOwner()
         &&DungeonChamberIndex>=0&&Candidate->DungeonChamberIndex==DungeonChamberIndex
         &&Candidate->ActorHasTag(DungeonEncounterTag)&&EncounterBoss.Get()==Candidate->EncounterBoss.Get()
         &&(bChooseWard?MoonfallPackTactics::CanSupportWard(Candidate->Health,Candidate->MaxHealthAtSpawn,
                  Candidate->SupportWardsReceived,Now,Candidate->PostureBrokenUntil):
            MoonfallPackTactics::SupportHeal(Candidate->Health,Candidate->MaxHealthAtSpawn,Candidate->SupportHealsReceived)>0.f);
    };
    if(!CanSupportCandidate())continue;
    const FVector Aim=Candidate->GetActorLocation(),CastOrigin=GetActorLocation();
    if(Aim.ContainsNaN()||CastOrigin.ContainsNaN()
        ||FVector::DistSquared2D(CastOrigin,Aim)>=FMath::Square(550.0)
        ||FMath::Abs(CastOrigin.Z-Aim.Z)>100.0)continue;
    FCollisionQueryParams SupportSight(SCENE_QUERY_STAT(MoonfallSupportSight),false,this);
    FHitResult SupportBlock;
    if(!GetWorld()->LineTraceSingleByChannel(SupportBlock,CastOrigin,Aim,ECC_Visibility,SupportSight)
        ||SupportBlock.GetActor()==Candidate){
     if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f
         ||!HasLiveEncounterParent()||GetWorld()->IsPaused())return;
     if(!CanSupportCandidate()||SupportAttemptsUsed<0||SupportAttemptsUsed>=MoonfallPackTactics::SupportAttempts)continue;
     if(Candidate->GetActorLocation()!=Aim||GetActorLocation()!=CastOrigin)continue;
     CommittedLunarSignature=0;
     CommittedLunarStage=0;
     LockedSupportTarget=Candidate;
     bSupportCastCommitted=true;
     ++SupportAttemptsUsed; // interruptions spend an attempt, preventing retry loops.
     bSupportWardCommitted=bChooseWard;
     CurrentWindup=bChooseWard?MoonfallPackTactics::WardWindup:MoonfallPackTactics::SupportWindup;
     CurrentAttackMultiplier=1.f;
     CurrentAttackRangeMultiplier=1.f;
     bComboSecondHitPending=false;
     bComboSecondHitActive=false;
     bCompanionAttackCommitted=false;
     LockedCompanionTarget.Reset();
     CommittedSwordAngle=-1;
     WindupEndsAt=Now+CurrentWindup;
     if(bChooseWard)OnSupportWardTelegraphed(Aim,CurrentWindup);
     else OnSupportHealTelegraphed(Aim,CurrentWindup);
     return;
    }
   }
   // Alternate quick strikes, heavy attacks and wider sweeps with distinct warnings.
   // An elite cannot chain another attack during its recovery window.
   // Phase-two bosses unlock a fourth, highly telegraphed crush.
   const int32 PatternCount = (bElite || (bBoss && BossPhase >= 2)) ? 4 : 3;
   int32 Pattern = AttackSequence++ % PatternCount;
   // Consume a valid counter opportunity in the normal attack slot.
   // Existing guardian/dungeon boss patterns remain unchanged.
   const bool bEliteAdaptiveSweep = bElite && !bBoss &&
     FMath::IsFinite(AdaptiveSweepReadyUntil) && AdaptiveSweepReadyUntil > Now;
   AdaptiveSweepReadyUntil = -1.f;
   Pattern = MoonfallEliteTactics::SelectPattern(
     Pattern, bElite, bBoss, bEliteAdaptiveSweep);
   // Training sentries alternate strike/sweep; normal foes and gods don't.
   if (bSanctuaryPractice)
    Pattern = MoonfallPracticeAI::PatternFor(AttackSequence);
   unsigned BossChoices=0;
   bool bBossLearnedPattern=false;
   if (bBoss) {
    BossChoices=MoonfallBossPhase::BasicChoices(BossBasicBag,PatternCount,LastBossAttackPattern);
    Pattern=MoonfallBossPhase::ChooseBasic(BossChoices,static_cast<unsigned>(FMath::RandRange(0,11)));
   }
   // Bias only a future ordinary pattern; never change an in-flight tell.
   // Preserve boss anti-repeat and the existing elite parry response.
   if (!bSanctuaryPractice && (bElite || bBoss) && !bEliteAdaptiveSweep
       && !bCompanionAttackCommitted && LearnedDefense.Ready(Now)) {
    const int32 Preferred=LearnedDefense.Kind==1?2:1;
    if (!bBoss || (Preferred!=LastBossAttackPattern && (BossChoices&(1u<<Preferred)))) {
     Pattern=Preferred;
     if(bBoss)bBossLearnedPattern=true;
     else LearnedDefense.Consume(Now);
    }
   }
   BossSpecialMove = bBoss && BossPhase >= 2 && AttackSequence % 5 == 0 ? (BossPhase >= 3 ? 2 : 1) : 0;
   if (bBoss && BossPhase >= 2 && AttackSequence % 7 == 0) BossSpecialMove = 3;
   if (bBoss && BossPhase >= 3 && AttackSequence % 9 == 0) BossSpecialMove = 4;
   if (bBoss && BossPhase >= 3 && AttackSequence % 11 == 0) BossSpecialMove = 5;
   // Region-specific priorities reuse the five existing dodgeable special
   // moves. Avoid changing native gods or adding extra per-frame AI work.
   const bool bRegionalBoss = bBoss && !DungeonBossFamily.IsNone()
     && Tags.Contains(FName(TEXT("MoonfallDungeonBoss")));
   if (bRegionalBoss && BossPhase >= 2
       && AttackSequence % (BossPhase >= 3 ? 3 : 4) == 0) {
    if (DungeonBossFamily == FName(TEXT("Ashen"))
        || DungeonBossFamily == FName(TEXT("Foundry"))) BossSpecialMove = 2;
    else if (DungeonBossFamily == FName(TEXT("Verdant"))) BossSpecialMove = 4;
    else if (DungeonBossFamily == FName(TEXT("Glacial"))) BossSpecialMove = 5;
    else if (DungeonBossFamily == FName(TEXT("Storm"))) BossSpecialMove = 3;
    else if (DungeonBossFamily == FName(TEXT("Eclipse"))) BossSpecialMove = 1;
   }
   const bool bRegionalSpecialPolicy=bRegionalBoss&&DivineBossId.IsNone()
       &&DivineGod==MoonfallDivineAbilities::God::None&&!bSanctuaryPractice
       &&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
   if(bRegionalSpecialPolicy)
    BossSpecialMove=MoonfallBossPhase::RegionalSpecial(BossSpecialMove,LastRegionalBossSpecial,BossPhase);
   // Later-phase bosses alternate fast opener and a readable delayed follow-up.
   const bool bComboFollowUp = bBoss && BossPhase >= 2 && Pattern == 1;
   CurrentWindup = Pattern == 0 ? 0.38f : (Pattern == 1 ? 0.85f : (Pattern == 2 ? 0.65f : 1.05f));
   CurrentAttackMultiplier = Pattern == 1 ? 1.8f : (Pattern == 2 ? 0.75f : (Pattern == 3 ? 2.25f : 1.f));
   CurrentAttackRangeMultiplier = Pattern == 2 ? 1.25f : (Pattern == 3 ? 1.4f : 1.f);
   if (bEliteAdaptiveSweep)
    CurrentWindup = FMath::Max(CurrentWindup, MoonfallEliteTactics::CounterSweepWindup);
   if (bBoss && BossPhase >= 2) {
    // Phase three alternates swift strikes with pronounced heavy tells.
    if (BossPhase >= 3 && Pattern == 0) CurrentWindup *= 0.8f;
    else CurrentWindup *= 0.95f;
    CurrentAttackMultiplier *= BossPhase >= 3 ? 1.2f : 1.1f;
   }
   if (BossSpecialMove == 1) {
    // Moon cleave: a broad deliberate sweeping strike.
    CurrentWindup = 1.15f;
    CurrentAttackMultiplier = 1.35f;
    CurrentAttackRangeMultiplier = 1.65f;
   } else if (BossSpecialMove == 2) {
    // Eclipse slam: a slower high-impact strike with pronounced recovery.
    CurrentWindup = 1.4f;
    CurrentAttackMultiplier = 2.5f;
    CurrentAttackRangeMultiplier = 1.3f;
   }
   if (BossSpecialMove == 3) { // Fast dash strike: narrower and readable.
    CurrentWindup = 0.85f; CurrentAttackMultiplier = 1.2f; CurrentAttackRangeMultiplier = 1.45f;
   } else if (BossSpecialMove == 4) { // Spinning sweep.
    CurrentWindup = 1.1f; CurrentAttackMultiplier = 1.0f; CurrentAttackRangeMultiplier = 1.8f;
   } else if (BossSpecialMove == 5) { // Aerial-style slam, grounded hit resolution.
    CurrentWindup = 1.5f; CurrentAttackMultiplier = 2.2f; CurrentAttackRangeMultiplier = 1.35f;
   }
   // Each phase uses its shared, progressively tighter divine attack cycle.
   // No new actors, timers, animation allocations or pathfinding queries.
   ClearDivineRecoveryPose();
   bDivineSignatureActive = false;
   bCommittedRelicSurge=false;
   DivineSignatureInnerRadius = 0.f;
   if(bBoss&&DivineGod!=MoonfallDivineAbilities::God::None&&AttackSequence%DivineSignatureInterval==0){
    const auto Move=PlannedDivineMove;
    if(Move.Id){
     bDivineSignatureActive=true;
     CommittedDivineIndex=PlannedDivineIndex;
     BossSpecialMove=0;
     DivineSignatureCenter=Move.CasterCentered?GetActorLocation():HeroPosition;
     DivineSignatureRadius=Move.Outer;
     DivineSignatureInnerRadius=Move.Inner;
     DivineSignatureShape=Move.Geometry;
     DivineSignatureForward=(HeroPosition-GetActorLocation()).GetSafeNormal2D();
     if(DivineSignatureForward.IsNearlyZero())DivineSignatureForward=FVector::ForwardVector;
     const auto Surge=MoonfallDivineAbilities::RelicSurge(DivineGod,BossPhase,DivineSignatureCastCount,Move.Damage,Move.Windup);
     bCommittedRelicSurge=Surge.Active&&!bSanctuaryPractice;
     CurrentWindup=bCommittedRelicSurge?Surge.Warning:Move.Windup;
     CurrentAttackMultiplier=bCommittedRelicSurge?Surge.Damage:Move.Damage;
     CurrentAttackRangeMultiplier=1.f;
     bComboSecondHitPending=false;
     ActiveDivineMoveId=FName(UTF8_TO_TCHAR(Move.Id));
    }
   }
   if (!bDivineSignatureActive && bComboFollowUp && BossSpecialMove == 0) {
    CurrentWindup += 0.25f;
    bComboSecondHitPending = true;
   }
   LockedAttackDirection = Difference.GetSafeNormal2D();
   // Opt-in authored guardian tags. Divine Z/Nyra signatures are never replaced.
   ActiveGuardianFootprint = -1;
   if (bBoss && !bDivineSignatureActive && DivineBossId.IsNone()) {
    static const FName TraitTags[4] = {
     FName(TEXT("MoonfallGuardianMoonbound")), FName(TEXT("MoonfallGuardianEmber")),
     FName(TEXT("MoonfallGuardianVenom")), FName(TEXT("MoonfallGuardianEclipse"))
    };
    for (int32 Trait = 0; Trait < 4; ++Trait) {
     if (ActorHasTag(TraitTags[Trait])) { ActiveGuardianFootprint = Trait; break; }
    }
   }
   if (ActiveGuardianFootprint >= 0) {
    GuardianOrigin = GetActorLocation();
    GuardianTarget = HeroPosition;
    CurrentWindup = FMath::Max(CurrentWindup, 1.35f);
    CurrentAttackMultiplier = FMath::Min(CurrentAttackMultiplier, 1.6f);
    CurrentAttackRangeMultiplier = FMath::Max(CurrentAttackRangeMultiplier, 2.0f);
    bComboSecondHitPending = false;
    BossSpecialMove = 0;
   }
   if (bRangedCombatRole) {
    // Physical arrows and arcane bolts have distinct, readable windups.
    CurrentWindup=FMath::Max(CurrentWindup,
      MoonfallPackTactics::RangedProjectileWindup(bCasterCombatRole));
    CurrentAttackMultiplier=FMath::Min(CurrentAttackMultiplier,bCasterCombatRole?1.f:1.1f);
    CurrentAttackRangeMultiplier=1.f;
    bComboSecondHitPending=false;
    BossSpecialMove=0;
   }
   // Ordinary enemies use distinct role-specific readable strike cadences.
   // Preserve elite, boss and authored practice/aquatic attack schedules.
   const auto Special=MoonfallPackTactics::SpecializedStrike(TacticalPersonality,AttackSequence,
       !bBoss&&!bElite&&!bSanctuaryPractice&&!ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))),
       bRangedCombatRole,bCasterCombatRole);
   if(Special.Kind>0){
    CurrentWindup=FMath::Max(CurrentWindup,Special.Windup);
    CurrentAttackMultiplier=Special.Damage;
    CurrentAttackRangeMultiplier=Special.Range;
   }
   // Named lunar signatures replace a normal strike, including any ordinary
   // personality special on that sequence. They use the same hit resolution.
   const int LunarStage=MoonfallPackTactics::LunarStageFromTags(
       ActorHasTag(FName(TEXT("MoonfallLunarTouchedRoadMonster"))),
       ActorHasTag(FName(TEXT("MoonfallLunarClaimed"))),
       ActorHasTag(FName(TEXT("MoonfallLunarBroken"))));
   const auto LunarSignature=MoonfallPackTactics::StagedLunarSignature(
      LunarHorrorRegion,AttackSequence,
      HasNamedLunarIdentity()&&!bSanctuaryPractice&&!bRangedCombatRole,LunarStage);
   CommittedLunarSignature=0;
   CommittedLunarStage=0;
   if (bSanctuaryPractice) {
    // Allow new players to read and react to the existing visual tell.
    CurrentWindup = MoonfallPracticeAI::ReadableWindup(CurrentWindup, AttackSequence);
    CurrentAttackMultiplier = FMath::Min(CurrentAttackMultiplier, 1.f);
    CurrentAttackRangeMultiplier = FMath::Min(CurrentAttackRangeMultiplier, 1.f);
   }
   bCompanionAttackCommitted=false;LockedCompanionTarget.Reset();
   if(!bBoss&&!bElite&&!bSanctuaryPractice&&!bRangedCombatRole){
    if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>()){
     if(auto* Target=Mode->SelectCompanionCounterTarget(Hero,this,Now,AttackRange*CurrentAttackRangeMultiplier)){
      LockedCompanionTarget=Target;bCompanionAttackCommitted=true;
      LockedAttackDirection=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
      SetActorRotation(FRotator(0.f,LockedAttackDirection.Rotation().Yaw,0.f));
      bComboSecondHitPending=false;
     }
    }
   }
   // Companion counter-target selection uses the ordinary strike range.
   // Only a player-facing commitment receives the signature's damage and
   // warning, so companion attacks cannot silently inherit signature stats.
   if(!bCompanionAttackCommitted&&LunarSignature.Kind>0){
    CommittedLunarSignature=LunarSignature.Kind;
    CommittedLunarStage=LunarStage;
    CurrentWindup=FMath::Max(CurrentWindup,LunarSignature.Windup);
    CurrentAttackMultiplier=LunarSignature.Damage;
    CurrentAttackRangeMultiplier=LunarSignature.Range;
    bComboSecondHitPending=false;
   }
   // Only the actual basic attack consumes its bag entry or learned response.
   // Authored specials, divine signatures and ranged/guardian overrides do not.
   if(bBoss&&!bDivineSignatureActive&&BossSpecialMove==0&&ActiveGuardianFootprint<0
       &&!bRangedCombatRole&&!bSanctuaryPractice){
    MoonfallBossPhase::CommitBasic(BossBasicBag,Pattern);
    LastBossAttackPattern=Pattern;
    if(bBossLearnedPattern)LearnedDefense.Consume(Now);
   }
   // Dom's basic melee gets progressively stronger, but its minimum
   // warning grows too. Keep all twelve authored signatures unchanged.
   if(DivineGod==MoonfallDivineAbilities::God::Dom&&!bDivineSignatureActive
       &&!bRangedCombatRole&&!bSanctuaryPractice&&!bCompanionAttackCommitted){
    CurrentWindup=MoonfallDivineAbilities::DomMeleeWarning(BossPhase,CurrentWindup);
    CurrentAttackMultiplier=MoonfallDivineAbilities::DomMeleeDamage(BossPhase,CurrentAttackMultiplier);
   }
   // Only a committed regional special spends the rotation memory.
   if(bRegionalSpecialPolicy&&!bDivineSignatureActive&&ActiveGuardianFootprint<0
       &&!bRangedCombatRole&&BossSpecialMove>=1&&BossSpecialMove<=5)
    LastRegionalBossSpecial=BossSpecialMove;
   // Snapshot weakness at commitment; do not change a published attack tell.
   CurrentAttackMultiplier*=MoonfallSpellBook::WeakenScale(ElementDebuffs,Now,bDebuffEligible);
   CommittedSwordAngle = bElite && !bBoss && !bSanctuaryPractice && !bCompanionAttackCommitted
     ? MoonfallOmniattack::EnemyAngle(Pattern) : -1;
   WindupEndsAt = Now + CurrentWindup;
   if(bRangedCombatRole){
    LockedRangedAimPoint=HeroPosition+FVector(0.f,0.f,55.f);
    if(!LockedRangedAimPoint.ContainsNaN()){
     OnRangedAttackTelegraphed(LockedRangedAimPoint,CurrentWindup,bCasterCombatRole);
     if(!IsValid(this)||IsActorBeingDestroyed())return;
    }
   } else LockedRangedAimPoint=FVector::ZeroVector;
   // A real visible attack commitment is a defensive assist opportunity,
   // even before the player lands their first strike. Practice foes excluded.
   if(!bBoss&&!bElite&&!bSanctuaryPractice&&bCanSeeHero&&!bCompanionAttackCommitted)
    if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
     Mode->ReportCompanionThreat(Hero,this,Now);
   if (bBoss) BossWarningEndTime = WindupEndsAt;
   if (bRegionalBoss) {
    // Stable readable move labels published only at warning startup.
    const TCHAR* AttackLabel = BossSpecialMove == 1 ? TEXT("MOON CLEAVE")
      : BossSpecialMove == 2 ? TEXT("HEAVY SLAM")
      : BossSpecialMove == 3 ? TEXT("DASH STRIKE")
      : BossSpecialMove == 4 ? TEXT("SPINNING SWEEP")
      : BossSpecialMove == 5 ? TEXT("SKYFALL SLAM")
      : Pattern == 0 ? TEXT("QUICK STRIKE")
      : Pattern == 1 ? TEXT("POWER STRIKE")
      : Pattern == 2 ? TEXT("WIDE SWEEP")
      : TEXT("CRUSH ATTACK");
    DungeonBossAttackLabel = FText::FromString(AttackLabel);
    if (ActiveGuardianFootprint >= 0) {
     DungeonBossAttackLabel = FText::FromString(UTF8_TO_TCHAR(
       MoonfallGuardianFootprint::Name(
        static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint))));
    }
    DungeonBossAttackWarningDuration = FMath::Clamp(CurrentWindup, 0.1f, 5.f);
    // Red is dodge-only. Blue sweeps are parryable; ordinary strikes
    // preserve the existing neutral guard and parry mechanics.
    bDungeonBossAttackDodgeOnly = BossSpecialMove == 2
      || BossSpecialMove == 3 || BossSpecialMove == 5;
   }
   // Publish the visual cue on the commitment tick, after defense flags
   // are initialized and before any Blueprint callback can interrupt it.
   RefreshAttackTellMarker(Now, Hero->bReduceMotion);
   // Optional horror voice on real melee commitment; never drives the clock.
   if(!bBoss&&!bElite&&!bRangedCombatRole&&!bSanctuaryPractice
       &&!bCompanionAttackCommitted&&bCanSeeHero
       &&ActorHasTag(FName(TEXT("MoonfallLunarTouchedRoadMonster")))){
    UWorld* const AudioWorld=GetWorld();
    if(!IsValid(Hero)||!HasCurrentCombatTarget())return;
    Hero->TryPlayLunarWindupAudio(this);
    if(!IsValid(this)||IsActorBeingDestroyed()||!IsValid(Hero)
        ||GetWorld()!=AudioWorld||Hero->GetWorld()!=AudioWorld
        ||!HasCurrentCombatTarget()||!FMath::IsFinite(Health)||Health<=0.f
        ||!FMath::IsFinite(WindupEndsAt)||WindupEndsAt<=Now)return;
   }
   if (ActiveGuardianFootprint >= 0) {
    OnDungeonBossAttackTelegraphed(FName(TEXT("Guardian")),
      FName(UTF8_TO_TCHAR(MoonfallGuardianFootprint::Name(
        static_cast<MoonfallGuardianFootprint::Shape>(ActiveGuardianFootprint)))), CurrentWindup);
   }
   // Blueprint hooks run synchronously. Publish a fully initialized warning
   // clock before notifying the animation / accessible combat indicator.
   if (bDivineSignatureActive) {
    OnDivineAttackTelegraphed(ActiveDivineMoveId, DivineSignatureCenter, DivineSignatureRadius, CurrentWindup);
    if(IsValid(this)&&!IsActorBeingDestroyed()&&bDivineSignatureActive&&FMath::IsFinite(Health)&&Health>0.f)ShowDivineFootprint();
   } else if (bRegionalBoss && BossSpecialMove >= 1 && BossSpecialMove <= 5) {
    const FName SpecialId = BossSpecialMove == 1 ? FName(TEXT("MoonCleave"))
      : BossSpecialMove == 2 ? FName(TEXT("EclipseSlam"))
      : BossSpecialMove == 3 ? FName(TEXT("DashStrike"))
      : BossSpecialMove == 4 ? FName(TEXT("SpinningSweep"))
      : FName(TEXT("SkyfallSlam"));
    OnDungeonBossAttackTelegraphed(DungeonBossFamily, SpecialId, CurrentWindup);
   }
  }
 }
}

bool AMoonfallEnemy::IsConfirmedDivineDefeat() const
{
 if(!bBoss||!bResolvingDamage||!HasAuthority()||IsActorBeingDestroyed()||!GetWorld()
    ||!FMath::IsFinite(Health)||Health!=0.f
    ||ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))
    ||ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice"))))return false;
 return MoonfallDivineAbilities::EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),
    ActorHasTag(FName(TEXT("MoonfallDomEncounter"))))!=MoonfallDivineAbilities::God::None;
}
FText AMoonfallEnemy::GetDivinePhaseLoreForHero(const AMoonfallHeroPawn* Hero) const
{
 if(!bBoss||!GetWorld()||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f||!Hero->IsPlayerControlled()
    ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero
    ||!FMath::IsFinite(Health)||Health<=0.f||IsActorBeingDestroyed())return FText::GetEmpty();
 using namespace MoonfallDivineAbilities;
 const auto Speaker=EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),
    ActorHasTag(FName(TEXT("MoonfallDomEncounter"))));
 const int History=Hero->GetDivineDefeatHistory();
 const auto Other=RecalledGod(Speaker,BossPhase);
 const char* Fallback=PhaseLore(Speaker,BossPhase,History);
 // Preview, invalid or not-yet-restored campaigns retain ordinary phase lore.
 if(!Hero->IsCompanionPartyRestoreReady()||GetNetMode()!=NM_Standalone
    ||GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()
    ||ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))||ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
    ||!KnowsGod(Speaker,Other)||!ValidDefeatHistory(History))
  return FText::FromString(UTF8_TO_TCHAR(Fallback));
 const int PairId=MoonfallCouncil::PairIndex(Speaker,Other);
 if(PairId<0)return FText::FromString(UTF8_TO_TCHAR(Fallback));
 const int Record=Hero->GetDivineFamilyRecord(PairId);
 const int Memory=Hero->GetDivineFamilyMemory(PairId);
 if(!MoonfallCouncil::ValidFamilyRecord(Record)||!MoonfallCouncil::ValidFamilyMemory(Memory))
  return FText::FromString(UTF8_TO_TCHAR(Fallback));
 const auto Tone=MoonfallCouncil::CombatTone(Speaker,Other,History,MoonfallCouncil::UnpackFamily(Record),MoonfallCouncil::UnpackMemory(Memory));
 const char* Line=MoonfallCouncil::CombatFamilyLine(Speaker,Tone);
 // Defeat and neutral recognition keep their existing fully named lines.
 if(!Line[0])return FText::FromString(UTF8_TO_TCHAR(Fallback));
 return FText::FromString(FString::Printf(TEXT("Of %s: %s"),UTF8_TO_TCHAR(MoonfallCouncil::Name(Other)),UTF8_TO_TCHAR(Line)));
}
bool AMoonfallEnemy::KnowsDivineGod(FName OtherGodId) const
{
 if(!bBoss)return false;
 using namespace MoonfallDivineAbilities;
 return KnowsGod(CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString())),
    CatalogIdentity(TCHAR_TO_UTF8(*OtherGodId.ToString())));
}
FText AMoonfallEnemy::GetDivineRecognitionLine(FName OtherGodId) const
{
 if(!bBoss)return FText::GetEmpty();
 using namespace MoonfallDivineAbilities;
 return FText::FromString(UTF8_TO_TCHAR(RecognitionLine(
    CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString())),
    CatalogIdentity(TCHAR_TO_UTF8(*OtherGodId.ToString())))));
}
FText AMoonfallEnemy::GetDivinePhaseRecognitionLine() const
{
 if(!bBoss)return FText::GetEmpty();
 using namespace MoonfallDivineAbilities;
 const auto Speaker=EncounterIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()),
    ActorHasTag(FName(TEXT("MoonfallDomEncounter"))));
 return FText::FromString(UTF8_TO_TCHAR(RecognitionLine(Speaker,RecalledGod(Speaker,BossPhase))));
}
TSoftObjectPtr<UTexture2D> AMoonfallEnemy::GetDivinePortrait() const
{
 if (!bBoss) return {};
 if (DivineBossId == FName(TEXT("z_void_reaper")))
  return TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/MoonfallProduction/DivineBosses/T_MF_Z_Original.T_MF_Z_Original")));
 if (DivineBossId == FName(TEXT("nyra_eclipse_queen")))
  return TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/MoonfallProduction/DivineBosses/T_MF_Nyra_Original.T_MF_Nyra_Original")));
 // Morvella's approved source image is not yet verified. Never substitute another god.
 return {};
}

FName AMoonfallEnemy::GetActiveDivineMove(float Now) const
{
 if(!HasCurrentCombatTarget())return NAME_None;
 if(!bBoss||!bDivineSignatureActive||!FMath::IsFinite(Health)||Health<=0.f
    ||!FMath::IsFinite(Now)||!FMath::IsFinite(WindupEndsAt)||WindupEndsAt<=Now
    ||IsActorBeingDestroyed())return NAME_None;
 return ActiveDivineMoveId;
}

bool AMoonfallEnemy::IsDivineRelicSurgeActive(float Now) const
{
 return bCommittedRelicSurge&&!GetActiveDivineMove(Now).IsNone();
}

FMoonfallDivineBodyPose AMoonfallEnemy::GetDivineBodyPose(bool bReduceMotion) const
{
 FMoonfallDivineBodyPose Result;
 if(!IsInGameThread())return Result;
 const UWorld* World=GetWorld();
 if(!World||GetNetMode()==NM_DedicatedServer||bReduceMotion||IsActorBeingDestroyed()||
    !ActorHasTag(FName(TEXT("MoonfallDivineBodyPosePreview"))))return Result;
 const float Now=World->GetTimeSeconds();
 if(!IsDivinePhaseTransition(Now))return Result;
 const AMoonfallHeroPawn* Viewer=CachedHero.Get();
 if(!IsValid(Viewer)||!Viewer->IsPlayerControlled()||Viewer->IsActorBeingDestroyed()||
    Viewer->bReduceMotion||!FMath::IsFinite(Viewer->Health)||Viewer->Health<=0.f)return Result;
 const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 const auto Pose=MoonfallDivineTransitionVisual::SampleBody(static_cast<int>(God),
   BossPhaseMessageUntil-Now,MoonfallBossPhase::TransitionSeconds,false);
 Result.Brace=Pose.Brace;
 Result.Lift=Pose.Lift;
 Result.Reach=Pose.Reach;
 Result.HeadTilt=Pose.HeadTilt;
 return Result;
}

FMoonfallDivineCombatPose AMoonfallEnemy::GetDivineCombatPose(bool bReduceMotion) const
{
 FMoonfallDivineCombatPose Result;
 if(!IsInGameThread())return Result;
 const UWorld* World=GetWorld();
 if(!World||GetNetMode()==NM_DedicatedServer||bReduceMotion||
    !ActorHasTag(FName(TEXT("MoonfallDivineCombatPosePreview"))))return Result;
 const float Now=World->GetTimeSeconds();
 if(IsDivinePhaseTransition(Now))return Result;
 const FName MoveId=GetActiveDivineMove(Now);
 if(MoveId.IsNone()||!FMath::IsFinite(CurrentWindup)||CurrentWindup<=0.f)return Result;
 const AMoonfallHeroPawn* Viewer=CachedHero.Get();
 if(!IsValid(Viewer)||!Viewer->IsPlayerControlled()||Viewer->IsActorBeingDestroyed()||
    Viewer->bReduceMotion||!FMath::IsFinite(Viewer->Health)||Viewer->Health<=0.f)return Result;
 const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 const auto Move=MoonfallDivineAbilities::Find(TCHAR_TO_UTF8(*MoveId.ToString()));
 if(!Move.Id||Move.Geometry!=DivineSignatureShape||!MoonfallDivineCombatVisual::OwnedMove(God,Move)||
    WindupEndsAt-Now>CurrentWindup)return Result;
 const auto Pose=MoonfallDivineCombatVisual::AccentRelicPose(God,
     MoonfallDivineCombatVisual::Sample(God,Move,WindupEndsAt-Now,CurrentWindup,false),
     IsDivineRelicSurgeActive(Now),false);
 Result.MoveId=MoveId;
 Result.Charge=Pose.Charge;
 Result.Brace=Pose.Brace;
 Result.Reach=Pose.Reach;
 Result.Sweep=Pose.Sweep;
 Result.Lift=Pose.Lift;
 return Result;
}

FMoonfallDivineRecoveryPose AMoonfallEnemy::GetDivineRecoveryPose(bool bReduceMotion) const
{
 FMoonfallDivineRecoveryPose Result;
 if(!IsInGameThread()||!HasCurrentCombatTarget())return Result;
 const UWorld* World=GetWorld();
 if(!World||!bBoss||GetNetMode()==NM_DedicatedServer||bReduceMotion||
    !FMath::IsFinite(Health)||Health<=0.f||IsActorBeingDestroyed()||
    LastDivineVisualMove.IsNone()||!FMath::IsFinite(LastDivineVisualAt)||LastDivineVisualAt<0.f||
    !ActorHasTag(FName(TEXT("MoonfallDivineCombatPosePreview"))))return Result;
 const float Now=World->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||IsDivinePhaseTransition(Now)||bDivineSignatureActive||
    !FMath::IsFinite(WindupEndsAt)||WindupEndsAt>Now)return Result;
 const AMoonfallHeroPawn* Viewer=CachedHero.Get();
 if(!IsValid(Viewer)||!Viewer->IsPlayerControlled()||Viewer->IsActorBeingDestroyed()||
    Viewer->bReduceMotion||!FMath::IsFinite(Viewer->Health)||Viewer->Health<=0.f)return Result;
 using O=MoonfallDivineCombatVisual::Outcome;
 O Outcome=O::None;
 switch(LastDivineVisualOutcome){
  case EMoonfallDivineVisualOutcome::ResolvedInside: Outcome=O::ResolvedInside;break;
  case EMoonfallDivineVisualOutcome::ResolvedOutside: Outcome=O::ResolvedOutside;break;
  case EMoonfallDivineVisualOutcome::Interrupted: Outcome=O::Interrupted;break;
  default:return Result;
 }
 const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 const auto Move=MoonfallDivineAbilities::Find(TCHAR_TO_UTF8(*LastDivineVisualMove.ToString()));
 const auto Pose=MoonfallDivineCombatVisual::AccentRelicRecovery(God,
    MoonfallDivineCombatVisual::SampleRecovery(God,Move,Outcome,Now-LastDivineVisualAt,false),
    bLastDivineVisualRelicSurge,false);
 if(Pose.Release<=0.f&&Pose.Settle<=0.f&&Pose.Recoil<=0.f)return Result;
 Result.MoveId=LastDivineVisualMove;
 Result.Outcome=LastDivineVisualOutcome;
 Result.Release=Pose.Release;Result.Settle=Pose.Settle;Result.Recoil=Pose.Recoil;
 return Result;
}

FMoonfallDivinePoseSnapshot AMoonfallEnemy::GetDivinePoseSnapshot(bool bReduceMotion) const
{
 FMoonfallDivinePoseSnapshot Result;
 if(!IsInGameThread()||!HasCurrentCombatTarget())return Result;
 const UWorld* World=GetWorld();
 if(!World||!bBoss||bReduceMotion||GetNetMode()==NM_DedicatedServer||
    IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f)return Result;
 const AMoonfallHeroPawn* Viewer=CachedHero.Get();
 if(!IsValid(Viewer)||!Viewer->IsPlayerControlled()||Viewer->IsActorBeingDestroyed()||
    Viewer->bReduceMotion||!FMath::IsFinite(Viewer->Health)||Viewer->Health<=0.f)return Result;
 const float Now=World->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.f)return Result;
 const auto God=MoonfallDivineAbilities::CatalogIdentity(TCHAR_TO_UTF8(*DivineBossId.ToString()));
 if(God==MoonfallDivineAbilities::God::None)return Result;
 // Never fall through to a lower-priority layer during a transformation,
 // including when its optional preview tag is absent.
 if(IsDivinePhaseTransition(Now)){
  if(ActorHasTag(FName(TEXT("MoonfallDivineBodyPosePreview")))&&
     BossPhaseMessageUntil-Now<=MoonfallBossPhase::TransitionSeconds){
   Result.Stage=EMoonfallDivinePoseStage::Transformation;
   Result.Body=GetDivineBodyPose(false);
  }
  return Result;
 }
 Result.Combat=GetDivineCombatPose(false);
 if(!Result.Combat.MoveId.IsNone()){
  Result.Stage=EMoonfallDivinePoseStage::Anticipation;
  return Result;
 }
 Result.Recovery=GetDivineRecoveryPose(false);
 if(!Result.Recovery.MoveId.IsNone())Result.Stage=EMoonfallDivinePoseStage::Recovery;
 return Result;
}

bool AMoonfallEnemy::IsDivinePhaseTransition(float Now) const
{
 return bBoss&&!DivineBossId.IsNone()&&BossPhase>1&&FMath::IsFinite(Health)&&Health>0.f
    &&FMath::IsFinite(Now)&&FMath::IsFinite(BossPhaseMessageUntil)
    &&BossPhaseMessageUntil>Now&&!IsActorBeingDestroyed();
}
