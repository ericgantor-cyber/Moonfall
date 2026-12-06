#include "MoonfallUnrealGameMode.h"
#include "Misc/DateTime.h"
#include "HAL/PlatformTime.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallArena.h"
#include "MoonfallDungeonLayout.h"
#include "MoonfallDungeonStartupPolicy.h"
#include "MoonfallCombatHUD.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallActorRigComponent.h"
#include "MoonfallEnemy.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallLivingWorldSubsystem.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallInnkeeperPolicy.h"
#include "MoonfallChronicle.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace {
 // Keep guard hostility out of modal UI without changing the wanted ledger.
 bool IsGuardCombatSuspended(const AMoonfallHeroPawn* Hero){
  if(!IsValid(Hero)||!Hero->GetWorld()||Hero->GetWorld()->IsPaused())return true;
  return Hero->bInventoryOpen||Hero->bOptionsOpen||Hero->bAtlasOpen
      ||Hero->bCharacterStatsOpen||Hero->bSpellBookOpen||Hero->bResidentContextOpen
      ||Hero->bTalentWebOpen||Hero->bCharacterRacePageOpen||Hero->bCharacterRepPageOpen
      ||Hero->bCharacterProfessionsPageOpen||Hero->bQuestLogOpen;
 }
 // Optional, in-place authored montages. Missing or incompatible cues never
 // change the authoritative warning/strike outcome.
 void PlayGuardCombatPresentation(AMoonfallWorldNPC* Guard,FName Cue){
  if(!IsValid(Guard)||Guard->IsActorBeingDestroyed()
     ||Guard->GetNetMode()==NM_DedicatedServer||Guard->GetResidentCombatHealth()<=0.f
     ||!IsValid(Guard->CharacterRig)||!Guard->CharacterRig->bRigAvailable
     ||Guard->CharacterRig->VisualTier==EMoonfallRigVisualTier::Minimal)return;
  if(Guard->CharacterRig->PresentationCues.Contains(Cue))
   Guard->CharacterRig->PlayPresentationCue(Cue);
 }
}

AMoonfallUnrealGameMode::AMoonfallUnrealGameMode()
{
 DefaultPawnClass = AMoonfallHeroPawn::StaticClass();
 HUDClass = AMoonfallCombatHUD::StaticClass();
 static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> SpillMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 InnSpillVisualMesh=SpillMesh.Get();
}

bool AMoonfallUnrealGameMode::GetDungeonEntranceTransform(
 int32 ZoneIndex, int32 DungeonIndex, FTransform& OutTransform) const
{
 if (ZoneIndex < 0 || ZoneIndex >= DungeonZoneCount
     || DungeonIndex < 0 || DungeonIndex >= DungeonsPerZone) return false;
 const int32 Slot = ZoneIndex * DungeonsPerZone + DungeonIndex;
 // Thirty parallel lanes grouped into 6 contiguous regions of 5 dungeons.
 // Each 900-unit-wide layout has a 450-unit gap to its neighbors. Every
 // entrance connects to the same Y=-2500 public road, never a loading screen.
 const float X = (static_cast<float>(Slot) - 14.5f) * DungeonLaneSpacing;
 OutTransform = FTransform(FRotator(0.f, -90.f, 0.f),
   FVector(X, -3100.f, 0.f));
 return true;
}

bool AMoonfallUnrealGameMode::CanOfferSupplyEscort(const AMoonfallWorldNPC* Trader) const {
 return IsValid(Trader)&&Trader->bAmbientVisitor&&ActiveAmbientEncounter.Get()==Trader
   &&ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount&&GetWorld()
   &&GetWorld()->GetTimeSeconds()+20.f<ActiveAmbientExpiresAt&&!SupplyEscortOwner.IsValid()
   &&!Trader->GetActorLocation().ContainsNaN()
   &&FVector::Dist2D(Trader->GetActorLocation(),ActiveSupplyDestination)>220.f;
}
bool AMoonfallUnrealGameMode::IsSupplyEscortActive(const AMoonfallWorldNPC* Trader) const {
 return IsValid(Trader)&&ActiveAmbientEncounter.Get()==Trader&&ActiveSupplyRegion!=INDEX_NONE&&SupplyEscortOwner.IsValid()
   &&GetWorld()&&GetWorld()->GetTimeSeconds()<ActiveAmbientExpiresAt;
}
bool AMoonfallUnrealGameMode::AcceptSupplyEscort(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Trader){
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!IsValid(Hero)||Hero->GetWorld()!=GetWorld()
    ||Hero!=UGameplayStatics::GetPlayerPawn(this,0)||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||Hero->IsRecentlyInCombatForAmbientAI()||!CanOfferSupplyEscort(Trader)||!Trader->CanHeroInteract(Hero)
    ||!Hero->IsCompanionPartyRestoreReady())return false;
 SupplyEscortOwner=Hero;SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;
 SupplyEscortLastNearbyAt=GetWorld()->GetTimeSeconds();
 return true;
}
FString AMoonfallUnrealGameMode::GetNearbyAmbientEventHint(
 const FVector& HeroLocation) const {
 const AActor* Active = ActiveAmbientEncounter.Get();
 if (!IsValid(Active) || Active->IsActorBeingDestroyed()
     || HeroLocation.ContainsNaN() || Active->GetActorLocation().ContainsNaN()
     || FVector::DistSquared2D(HeroLocation,Active->GetActorLocation())
         > FMath::Square(1250.f)) return FString();
 if (const AMoonfallWorldNPC* Visitor = Cast<AMoonfallWorldNPC>(Active)) {
  if (!Visitor->bAmbientVisitor) return FString();
  if(Visitor->ActorHasTag(FName(TEXT("MoonfallTravelingBard"))))
   return TEXT("TRAVELING BARD | APPROACH TO TALK");
  if(ActiveSupplyRegion!=INDEX_NONE){
   const int32 Progress=ActiveSupplyInitialDistance>0.f?FMath::Clamp(FMath::RoundToInt(100.0*(1.0-FVector::Dist2D(Active->GetActorLocation(),ActiveSupplyDestination)/ActiveSupplyInitialDistance)),0,99):0;
   return SupplyEscortOwner.IsValid()?FString::Printf(TEXT("SUPPLY ESCORT %d%% | STAY NEAR"),Progress)
      :FString::Printf(TEXT("SUPPLY DELIVERY %d%% | APPROACH TO TALK"),Progress);
  }
  return FString::Printf(TEXT("ROAD EVENT: %s | APPROACH TO TALK"),
      *Visitor->DisplayName.ToString());
 }
 if (Active->ActorHasTag(FName(TEXT("MoonfallRegionalConflict"))))
  return TEXT("REGIONAL CONFLICT | HOSTILE ROAD ENCOUNTER");
 if (Active->ActorHasTag(FName(TEXT("MoonfallAmbientEncounter"))))
  return TEXT("ROAD EVENT: HOSTILE CREATURE | DODGE OR LEAVE");
 return FString();
}

AMoonfallWorldNPC* AMoonfallUnrealGameMode::FindInnPantry(FName ResidentId,FName SettlementId) const {
 if(ResidentId.IsNone())return nullptr;
 AMoonfallWorldNPC* Found=nullptr;
 for(const auto& Ref:LivingResidents){
  auto* Inn=Ref.Get();
  if(!IsValid(Inn)||Inn->IsActorBeingDestroyed()||Inn->bResidentDefeated||!Inn->IsInnkeeper()
     ||Inn->GetWorld()!=GetWorld()||Inn->ResidentId!=ResidentId||Inn->SettlementId!=SettlementId)continue;
  if(Found)return nullptr; // Ambiguous identity must not charge the wrong inn.
  Found=Inn;
 }
 return Found;
}
void AMoonfallUnrealGameMode::RegisterLivingResident(AMoonfallWorldNPC* Resident) {
 if (!IsValid(Resident) || Resident->IsActorBeingDestroyed()
     || Resident->bAmbientVisitor) return;
 // Clean invalid references before checking the bounded cache budget.
 LivingResidents.RemoveAll([](const TWeakObjectPtr<AMoonfallWorldNPC>& Ref) {
  return !Ref.IsValid() || Ref->IsActorBeingDestroyed();
 });
 if (LivingResidents.ContainsByPredicate(
       [Resident](const TWeakObjectPtr<AMoonfallWorldNPC>& Ref) {
        return Ref.Get()==Resident;
       })) return;
 if (LivingResidents.Num() >= MoonfallLivingSimulation::ResidentRegistryBudget) return;
 LivingResidents.Add(Resident);
}

AMoonfallWorldNPC* AMoonfallUnrealGameMode::GetLocalCompanion() const { return LocalCompanion.Get(); }
const AMoonfallWorldNPC* AMoonfallUnrealGameMode::GetLocalCompanionForHero(const AMoonfallHeroPawn* Hero) const {
 // A matching resident ID alone is not ownership during pawn replacement.
 if(!IsLocalCompanionOwner(Hero)||Hero->Health<=0.f||!Hero->IsCompanionPartyRestoreReady())return nullptr;
 const auto* Scout=LocalCompanion.Get();
 return IsValid(Scout)&&!Scout->IsActorBeingDestroyed()&&Scout->GetWorld()==GetWorld()
     &&Scout->ResidentId==Hero->GetCompanionParty().ResidentId?Scout:nullptr;
}

bool AMoonfallUnrealGameMode::IsLocalCompanionOwner(const AMoonfallHeroPawn* Hero) const {
 return HasAuthority()&&IsValid(Hero)&&Hero==CompanionOwner.Get()&&Hero->GetWorld()==GetWorld()
     &&!Hero->IsActorBeingDestroyed()&&FMath::IsFinite(Hero->Health)&&Hero->IsPlayerControlled();
}
bool AMoonfallUnrealGameMode::RecruitLocalCompanion(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Resident){
 // Moonfall is a solo adventure; residents remain ordinary NPCs.
 return false;
}
void AMoonfallUnrealGameMode::AttachCompanionParty(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Resident,int32 Stance,float Health){
 // No follower attachment in solo gameplay.
}
void AMoonfallUnrealGameMode::TryRestoreCompanionParty(AMoonfallHeroPawn* Hero){
 // Old saves remain readable, but never restore a follower.
 if(HasAuthority()&&IsValid(Hero)&&Hero->IsPlayerControlled()&&Hero->IsCompanionPartyRestoreReady()&&!Hero->GetCompanionParty().ResidentId.IsNone()){
  FMoonfallCompanionPartyRecord Empty;
  Hero->CommitCompanionParty(Empty);
 }
}
void AMoonfallUnrealGameMode::SyncCompanionVitals(AMoonfallHeroPawn* Hero){
 if(IsLocalCompanionOwner(Hero)&&LocalCompanion.IsValid()
    &&!LocalCompanion->IsActorBeingDestroyed()&&LocalCompanion->GetWorld()==GetWorld()
    &&FMath::IsFinite(LocalCompanion->CompanionHealth)
    &&LocalCompanion->CompanionHealth>=0.f&&LocalCompanion->CompanionHealth<=100.f)
  Hero->UpdateCompanionVitals(LocalCompanion->ResidentId,LocalCompanion->CompanionHealth,CompanionAbilityReadyUtc);
}
float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(AMoonfallHeroPawn* Hero,float Damage,const FVector& Source){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||!GetWorld()
     ||LocalCompanionStance!=EMoonfallCompanionStance::Follow
     ||Hero->bInventoryOpen||Hero->bOptionsOpen||Hero->bAtlasOpen||Hero->bTalentWebOpen
     ||Hero->bCharacterStatsOpen||Hero->bSpellBookOpen||Hero->bResidentContextOpen||Source.ContainsNaN())return 0.f;
 auto* Scout=LocalCompanion.Get();
 if(Scout->IsActorBeingDestroyed()||Scout->GetWorld()!=GetWorld()
     ||!FMath::IsFinite(Scout->CompanionHealth)||Scout->CompanionHealth<=0.f||Scout->CompanionHealth>100.f
     ||!FMath::IsFinite(Damage)||Damage<=0.f||Hero->Health<=0.f
     ||!Scout->bUsePersonalityRoutines||!Scout->bAllowLocalScoutGuidance
     ||Scout->bCompanionDowned||Scout->SocialRole!=FName(TEXT("Scout"))||Scout->GetBondWithHero(Hero)<60
     ||Hero->GetFactionReputation(Scout->FactionId)<0)return 0.f;
 const FVector HeroLocation=Hero->GetActorLocation(),ScoutLocation=Scout->GetActorLocation();
 if(HeroLocation.ContainsNaN()||ScoutLocation.ContainsNaN()||Scout->AuthoredHomeLocation.ContainsNaN()
     ||FVector::DistSquared(HeroLocation,ScoutLocation)>FMath::Square(500.0))return 0.f;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.f||Now<LastCompanionCoverAt)return 0.f;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(ScoutLocation.X);
 if(MoonfallLivingSimulation::Severe(MoonfallLivingSimulation::WeatherFor(Region,
       MoonfallLivingSimulation::Phase(Now,360.f))))return 0.f;
 const float Cover=MoonfallWorldPolicy::CompanionCover(Damage,Now-LastCompanionCoverAt,
     FVector::DistSquared(HeroLocation,ScoutLocation),true,
     MoonfallWorldPolicy::CompanionRank(Scout->GetBondWithHero(Hero)),static_cast<int>(LocalCompanionRole),LocalCompanionTraining);
 if(Cover<=0.f)return 0.f;
 // The scout must be between the hero and the reported attack direction.
 const FVector ToSource=(Source-HeroLocation).GetSafeNormal2D();
 const FVector ToScout=(ScoutLocation-HeroLocation).GetSafeNormal2D();
 if(ToSource.IsNearlyZero()||ToScout.IsNearlyZero()||FVector::DotProduct(ToSource,ToScout)<0.5)return 0.f;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallCompanionCover),false);
 Params.AddIgnoredActor(Hero);Params.AddIgnoredActor(Scout);
 FHitResult Hit;
 if(GetWorld()->LineTraceSingleByChannel(Hit,ScoutLocation+FVector(0,0,55),
      HeroLocation+FVector(0,0,55),ECC_Visibility,Params))return 0.f;
 LastCompanionCoverAt=Now;
 const float ArmorScale=1.f-FMath::Min(0.25f,Hero->GetCompanionGearTier(Scout->ResidentId,1)*0.01f);
 const float BraceScale=Scout->GetBondWithHero(Hero)>=80&&LocalCompanionRole==EMoonfallCompanionRole::Protector
    &&CompanionAbilityRole==LocalCompanionRole&&Now<CompanionAbilityEndsAt?0.5f:1.f;
 Scout->CompanionHealth=FMath::Max(0.f,Scout->CompanionHealth-Cover*ArmorScale*BraceScale);
 SyncCompanionVitals(Hero);
 if(Scout->CompanionHealth<=0.f){Scout->bCompanionDowned=true;CompanionAbilityEndsAt=-1000.f;Scout->OnCompanionDowned();}
 return Cover;
}
bool AMoonfallUnrealGameMode::CanReceiveCompanionAttack(const AMoonfallHeroPawn* Hero,const AMoonfallWorldNPC* Scout) const{
 return IsLocalCompanionOwner(Hero)&&IsValid(Scout)&&LocalCompanion.Get()==Scout
    &&Scout->GetWorld()==GetWorld()&&!Scout->IsActorBeingDestroyed()&&!Scout->bCompanionDowned
    &&FMath::IsFinite(Scout->CompanionHealth)&&Scout->CompanionHealth>0.f
    &&Hero->Health>0.f&&LocalCompanionStance==EMoonfallCompanionStance::Follow
    &&Scout->GetBondWithHero(Hero)>=60&&Hero->GetFactionReputation(Scout->FactionId)>=0;
 // Incoming attacks stay live during menus; outgoing player commands retain their locks.
}
AMoonfallWorldNPC* AMoonfallUnrealGameMode::SelectCompanionCounterTarget(AMoonfallHeroPawn* Hero,AMoonfallEnemy* Enemy,float Now,float Range) const{
 auto* Scout=LocalCompanion.Get();
 if(!CanReceiveCompanionAttack(Hero,Scout)||!IsValid(Enemy)||Enemy->GetWorld()!=GetWorld()
     ||Enemy->bBoss||Enemy->bElite||!Enemy->HasRecentCompanionAggression(Scout,Now))return nullptr;
 const FVector From=Enemy->GetActorLocation(),To=Scout->GetActorLocation(),Player=Hero->GetActorLocation();
 if(From.ContainsNaN()||To.ContainsNaN()||Player.ContainsNaN()||FMath::Abs(From.Z-To.Z)>100.0
    ||!MoonfallWorldPolicy::CanCompanionCounter(FVector::DistSquared2D(From,To),Range,FVector::DistSquared(From,Player),true))return nullptr;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallCounterTarget),false,Enemy);
 FHitResult Hit;
 if(GetWorld()->LineTraceSingleByChannel(Hit,From+FVector(0,0,55),To+FVector(0,0,55),ECC_Visibility,Params)
     &&Hit.GetActor()!=Scout)return nullptr;
 return Scout;
}
void AMoonfallUnrealGameMode::ResolveCompanionCounterAttack(AMoonfallHeroPawn* Hero,AMoonfallEnemy* Enemy,
    AMoonfallWorldNPC* Target,const FVector& Direction,float Damage,float Range){
 if(!HasAuthority()||!GetWorld()||!CanReceiveCompanionAttack(Hero,Target)||
    !FMath::IsFinite(Hero->Health)||!IsValid(Enemy)||Enemy->GetWorld()!=GetWorld()
    ||Enemy->IsActorBeingDestroyed()||!Enemy->HasLiveEncounterParent()
    ||Enemy->bBoss||Enemy->bElite||!FMath::IsFinite(Enemy->Health)||Enemy->Health<=0.f
    ||Direction.ContainsNaN()||Direction.IsNearlyZero())return;
 const FVector From=Enemy->GetActorLocation(),To=Target->GetActorLocation(),Player=Hero->GetActorLocation();
 if(From.ContainsNaN()||To.ContainsNaN()||Player.ContainsNaN()||FMath::Abs(From.Z-To.Z)>100.0
    ||!MoonfallWorldPolicy::CanCompanionCounter(FVector::DistSquared2D(From,To),Range,FVector::DistSquared(From,Player),true)
    ||FVector::DotProduct(Direction,(To-From).GetSafeNormal2D())<0.25)return;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallCounterImpact),false,Enemy);
 FHitResult Hit;
 if(GetWorld()->LineTraceSingleByChannel(Hit,From+FVector(0,0,55),To+FVector(0,0,55),ECC_Visibility,Params)
     &&Hit.GetActor()!=Target)return;
 const float Now=GetWorld()->GetTimeSeconds();
 const bool bBraced=Target->GetBondWithHero(Hero)>=80&&CompanionAbilityRole==EMoonfallCompanionRole::Protector
    &&LocalCompanionRole==CompanionAbilityRole&&Now<CompanionAbilityEndsAt;
 const float Actual=MoonfallWorldPolicy::FollowerIncomingDamage(Damage,Hero->GetCompanionGearTier(Target->ResidentId,1),bBraced);
 if(Actual<=0.f)return;
 Target->CompanionHealth=FMath::Max(0.f,Target->CompanionHealth-Actual);
 SyncCompanionVitals(Hero);
 if(Target->CompanionHealth<=0.f){Target->bCompanionDowned=true;CompanionAbilityEndsAt=-1000.f;Target->OnCompanionDowned();}
}
float AMoonfallUnrealGameMode::GetCompanionAbilityRemaining() const{
 return GetWorld()?FMath::Max(0.f,CompanionAbilityReadyAt-GetWorld()->GetTimeSeconds()):0.f;
}
bool AMoonfallUnrealGameMode::ActivateLocalCompanionAbility(AMoonfallHeroPawn* Hero){
 auto* Scout=LocalCompanion.Get();
 if(!IsLocalCompanionOwner(Hero)||!IsValid(Scout)||Scout->bCompanionDowned||!GetWorld()
    ||Scout->IsActorBeingDestroyed()||Scout->GetWorld()!=GetWorld()
    ||!FMath::IsFinite(Scout->CompanionHealth)||Scout->CompanionHealth<=0.f||Scout->CompanionHealth>100.f
    ||Hero->Health<=0.f||!Scout->CanHeroInteract(Hero)||Hero->GetFactionReputation(Scout->FactionId)<0
    ||LocalCompanionStance!=EMoonfallCompanionStance::Follow)return false;
 const int Rank=MoonfallWorldPolicy::CompanionRank(Scout->GetBondWithHero(Hero));
 const int Role=static_cast<int>(LocalCompanionRole);
 const float Now=GetWorld()->GetTimeSeconds();
 if(!MoonfallWorldPolicy::CanActivateCompanionAbility(Rank,Role,Scout->CompanionHealth,Now,CompanionAbilityReadyAt,true))return false;
 const float Cooldown=static_cast<float>(MoonfallWorldPolicy::CompanionAbilityCooldown(Hero->GetCompanionGearTier(Scout->ResidentId,2)));
 auto Next=Hero->GetCompanionParty();
 if(Next.ResidentId.IsNone()||Next.ResidentId!=Scout->ResidentId)return false;
 Next.AbilityReadyUtc=FDateTime::UtcNow().ToUnixTimestamp()+FMath::CeilToInt64(Cooldown);
 if(Role==0)Next.Health=FMath::Min(100.f,Scout->CompanionHealth+25.f);
 if(!Hero->CommitCompanionParty(Next))return false;
 CompanionAbilityReadyUtc=Next.AbilityReadyUtc;
 CompanionAbilityReadyAt=Now+Cooldown;
 CompanionAbilityRole=LocalCompanionRole;
 if(Role==0){Scout->CompanionHealth=FMath::Min(100.f,Scout->CompanionHealth+25.f);CompanionAbilityEndsAt=-1000.f;}
 else CompanionAbilityEndsAt=Now+(Role==1?6.f:8.f);
 return true;
}
void AMoonfallUnrealGameMode::ReportCompanionThreat(AMoonfallHeroPawn* Hero,AMoonfallEnemy* Enemy,float Now){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||!IsValid(Enemy)
    ||!GetWorld()||LocalCompanion->IsActorBeingDestroyed()||LocalCompanion->GetWorld()!=GetWorld()
    ||!FMath::IsFinite(LocalCompanion->CompanionHealth)||LocalCompanion->CompanionHealth<=0.f||LocalCompanion->CompanionHealth>100.f
    ||Enemy->GetWorld()!=GetWorld()||Enemy->IsActorBeingDestroyed()||!Enemy->HasLiveEncounterParent()
    ||Enemy->bBoss||Enemy->bElite||!FMath::IsFinite(Enemy->Health)||Enemy->Health<=0.f
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||LocalCompanionStance!=EMoonfallCompanionStance::Follow||LocalCompanion->bCompanionDowned)return;
 const FVector HeroLocation=Hero->GetActorLocation(),Target=Enemy->GetActorLocation(),Scout=LocalCompanion->GetActorLocation();
 if(HeroLocation.ContainsNaN()||Target.ContainsNaN()||Scout.ContainsNaN())return;
 if(!MoonfallWorldPolicy::CanReportCompanionThreat(Now,FVector::DistSquared(HeroLocation,Target),
      FVector::DistSquared(Scout,HeroLocation)))return;
 MoonfallWorldPolicy::CompanionThreatMemory Memory{CompanionLearnedThreatAt,CompanionLearnedThreatCount};
 Memory.Observe(Now);
 CompanionLearnedThreatAt=Memory.LastAt;CompanionLearnedThreatCount=Memory.Count;
 auto* Existing=CompanionThreat.Get();
 if(IsValid(Existing)&&Existing!=Enemy&&!Existing->IsActorBeingDestroyed()
     &&Existing->GetWorld()==GetWorld()&&Existing->HasLiveEncounterParent()&&!Existing->bBoss&&!Existing->bElite
     &&!Existing->GetActorLocation().ContainsNaN()&&Now>=CompanionThreatAt&&Now-CompanionThreatAt<=2.f
     &&MoonfallWorldPolicy::FreshCompanionThreat(Now,CompanionThreatAt,Existing->Health,
         FVector::DistSquared(Existing->GetActorLocation(),HeroLocation))
     &&FVector::DistSquared(Existing->GetActorLocation(),HeroLocation)<FVector::DistSquared(Target,HeroLocation))return;
 CompanionThreat=Enemy;CompanionThreatAt=Now;
}
void AMoonfallUnrealGameMode::TryLocalCompanionStrike(AMoonfallHeroPawn* Hero,float Now){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||!GetWorld()
     ||LocalCompanionStance!=EMoonfallCompanionStance::Follow||Hero->Health<=0.f
     ||Hero->bInventoryOpen||Hero->bOptionsOpen||Hero->bAtlasOpen||Hero->bTalentWebOpen
     ||Hero->bCharacterStatsOpen||Hero->bSpellBookOpen||Hero->bResidentContextOpen)return;
 auto* Scout=LocalCompanion.Get();
 if(Scout->IsActorBeingDestroyed()||Scout->GetWorld()!=GetWorld()
     ||!FMath::IsFinite(Scout->CompanionHealth)||Scout->CompanionHealth<=0.f||Scout->CompanionHealth>100.f
     ||!Scout->bUsePersonalityRoutines||!Scout->bAllowLocalScoutGuidance
     ||Scout->bCompanionDowned||Scout->SocialRole!=FName(TEXT("Scout"))||Scout->GetBondWithHero(Hero)<60
     ||Hero->GetFactionReputation(Scout->FactionId)<0)return;
 const int Rank=MoonfallWorldPolicy::CompanionRank(Scout->GetBondWithHero(Hero));
 const int Role=static_cast<int>(LocalCompanionRole);
 const float StrikeDamage=FMath::Min(10.f,MoonfallWorldPolicy::CompanionStrikeDamage(Rank,Role)+Hero->GetCompanionGearTier(Scout->ResidentId,0)*0.08f);
 const bool bPrecisionBurst=Rank>=2&&LocalCompanionRole==EMoonfallCompanionRole::Striker
     &&CompanionAbilityRole==LocalCompanionRole&&Now<CompanionAbilityEndsAt;
 const float ExtraPosture=(bPrecisionBurst?8.f:0.f)+MoonfallWorldPolicy::CompanionExtraPosture(Rank,Role)+
     MoonfallWorldPolicy::ActiveCompanionTraining(LocalCompanionTraining,Rank,Role,7);
 const FVector HeroLocation=Hero->GetActorLocation(),ScoutLocation=Scout->GetActorLocation();
 if(!FMath::IsFinite(Now)||Now<0.f||!MoonfallWorldPolicy::CanCompanionSupportOffensively(Scout->CompanionHealth)
     ||!FMath::IsFinite(Hero->Health)||HeroLocation.ContainsNaN()||ScoutLocation.ContainsNaN()||Scout->AuthoredHomeLocation.ContainsNaN()
     ||FVector::DistSquared(HeroLocation,ScoutLocation)>FMath::Square(500.0))return;
 // At most two cheap candidate checks, then one line-of-sight trace.
 const auto CanAssist=[&](const AMoonfallEnemy* Enemy,float Age){
  if(!IsValid(Enemy)||Enemy->IsActorBeingDestroyed()||Enemy->GetWorld()!=GetWorld()
      ||!Enemy->HasLiveEncounterParent()||Enemy->bBoss||Enemy->bElite||!FMath::IsFinite(Enemy->Health)||Enemy->Health<=StrikeDamage
      ||Enemy->bPostureFinisherAvailable||Now<Enemy->PostureBrokenUntil)return false;
  const FVector Target=Enemy->GetActorLocation();
  return !Target.ContainsNaN()&&MoonfallWorldPolicy::CanCompanionStrike(Age,Now-LastCompanionStrikeAt,
      FVector::DistSquared(ScoutLocation,Target),FVector::DistSquared(HeroLocation,Target),true,
      Rank,Role,LocalCompanionTraining);
 };
 float Age=-1.f;
 auto* Enemy=Hero->GetRecentCompanionAssistTarget(Age);
 // A balanced/protector companion can learn to prioritize recent pressure.
 // Strikers retain player-target priority. Both candidates obey the same limits.
 const MoonfallWorldPolicy::CompanionThreatMemory Memory{CompanionLearnedThreatAt,CompanionLearnedThreatCount};
 auto* LearnedThreat=CompanionThreat.Get();
 const float ThreatAge=Now-CompanionThreatAt;
 const bool bPreferDefense=Memory.PreferDefense(Now,Role)&&FMath::IsFinite(ThreatAge)
     &&ThreatAge>=0.f&&ThreatAge<=2.f&&CanAssist(LearnedThreat,ThreatAge);
 if(bPreferDefense){Enemy=LearnedThreat;Age=ThreatAge;}
 else if(!CanAssist(Enemy,Age)){
  Enemy=CompanionThreat.Get();Age=Now-CompanionThreatAt;
  if(!FMath::IsFinite(Age)||Age<0.f||Age>2.f||!CanAssist(Enemy,Age))return;
 }
 const FVector Target=Enemy->GetActorLocation();
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(ScoutLocation.X);
 if(MoonfallLivingSimulation::Severe(MoonfallLivingSimulation::WeatherFor(Region,
       MoonfallLivingSimulation::Phase(Now,360.f))))return;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallCompanionStrike),false);
 Params.AddIgnoredActor(Scout);Params.AddIgnoredActor(Hero);
 FHitResult Hit;
 if(GetWorld()->LineTraceSingleByChannel(Hit,ScoutLocation+FVector(0,0,55),
      Target+FVector(0,0,55),ECC_Visibility,Params)&&Hit.GetActor()!=Enemy)return;
 // Commit cooldown before damage callbacks to prevent reentrant support.
 LastCompanionStrikeAt=Now;
 if(!Enemy->TryCompanionSupportStrike(StrikeDamage))return;
 // Damage and posture events may synchronously dismiss or replace followers.
 const auto IsCurrentScout=[&](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld()&&IsLocalCompanionOwner(Hero)
      &&Hero->Health>0.f&&IsValid(Scout)&&LocalCompanion.Get()==Scout
      &&!Scout->IsActorBeingDestroyed()&&Scout->GetWorld()==GetWorld()&&!Scout->bCompanionDowned
      &&FMath::IsFinite(Scout->CompanionHealth)&&Scout->CompanionHealth>0.f&&Scout->CompanionHealth<=100.f;
 };
 if(!IsCurrentScout())return;
 if(bPrecisionBurst&&CompanionAbilityRole==LocalCompanionRole&&LocalCompanionRole==EMoonfallCompanionRole::Striker)
  CompanionAbilityEndsAt=-1000.f;
 const auto IsLiveTarget=[&](){
  return IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed()&&Enemy->GetWorld()==GetWorld()
      &&Enemy->HasLiveEncounterParent()&&FMath::IsFinite(Enemy->Health)&&Enemy->Health>0.f;
 };
 if(IsLiveTarget())Enemy->RememberCompanionAttacker(Scout,Now);
 // Precision only adds pressure on a surviving ordinary target that is
 // not already exposed. The enemy owns posture limits and break resolution.
 if(ExtraPosture>0.f&&IsLiveTarget()&&!Enemy->bBoss&&!Enemy->bElite
     &&!Enemy->bPostureFinisherAvailable&&FMath::IsFinite(Enemy->PostureBrokenUntil)&&Now>=Enemy->PostureBrokenUntil)
  Enemy->ApplyPostureDamage(ExtraPosture);
 if(IsCurrentScout())Scout->OnCompanionSupportStrike();
}
bool AMoonfallUnrealGameMode::SetLocalCompanionStance(AMoonfallHeroPawn* Hero,EMoonfallCompanionStance Stance){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||Hero->Health<=0.f)return false;
 if(!GetWorld()||LocalCompanion->IsActorBeingDestroyed()||LocalCompanion->GetWorld()!=GetWorld())return false;
 switch(Stance){
 case EMoonfallCompanionStance::Follow:case EMoonfallCompanionStance::Hold:case EMoonfallCompanionStance::Passive:
  {
   auto Next=Hero->GetCompanionParty();
   if(Next.ResidentId.IsNone()||Next.ResidentId!=LocalCompanion->ResidentId)return false;
   Next.Stance=static_cast<int32>(Stance);
   if(!Hero->CommitCompanionParty(Next))return false;
  }
  LocalCompanionStance=Stance;bFollowerMoveOrdered=false;FollowerSeparatedAt=-1.f;
  CompanionLearnedThreatAt=-1.0;CompanionLearnedThreatCount=0;
  LocalCompanion->bFollowerWaypointValid=false;LocalCompanion->NextFollowerPathAt=-1.f;return true;
 default:return false;
 }
}
bool AMoonfallUnrealGameMode::SetLocalCompanionRole(AMoonfallHeroPawn* Hero,EMoonfallCompanionRole Role){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||Hero->Health<=0.f
     ||Hero->IsRecentlyInCombatForAmbientAI()||!LocalCompanion->CanHeroInteract(Hero))return false;
 const int Rank=MoonfallWorldPolicy::CompanionRank(LocalCompanion->GetBondWithHero(Hero));
 if(Hero->GetFactionReputation(LocalCompanion->FactionId)<0||Rank<1)return false;
 switch(Role){
 case EMoonfallCompanionRole::Balanced:break;
 case EMoonfallCompanionRole::Protector:case EMoonfallCompanionRole::Striker:if(Rank<2)return false;break;
 default:return false;
 }
 if(!Hero->CommitCompanionProfile(LocalCompanion->ResidentId,
      MoonfallWorldPolicy::PackCompanionProfile(LocalCompanionTraining,static_cast<int>(Role))))return false;
 if(LocalCompanionRole!=Role){CompanionAbilityEndsAt=-1000.f;CompanionLearnedThreatAt=-1.0;CompanionLearnedThreatCount=0;}
 LocalCompanionRole=Role;return true;
}
bool AMoonfallUnrealGameMode::TrainLocalCompanionTalent(AMoonfallHeroPawn* Hero,int32 Node){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||Hero->Health<=0.f
    ||Hero->IsRecentlyInCombatForAmbientAI()||!LocalCompanion->CanHeroInteract(Hero)
    ||Hero->GetFactionReputation(LocalCompanion->FactionId)<0)return false;
 const int Rank=MoonfallWorldPolicy::CompanionRank(LocalCompanion->GetBondWithHero(Hero));
 const uint32 Next=MoonfallWorldPolicy::TrainCompanion(LocalCompanionTraining,Rank,static_cast<int>(LocalCompanionRole),Node);
 if(Next==LocalCompanionTraining)return false;
 if(!Hero->CommitCompanionProfile(LocalCompanion->ResidentId,
      MoonfallWorldPolicy::PackCompanionProfile(Next,static_cast<int>(LocalCompanionRole))))return false;
 LocalCompanionTraining=Next;return true;
}
bool AMoonfallUnrealGameMode::ResetLocalCompanionTalents(AMoonfallHeroPawn* Hero){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||Hero->Health<=0.f
    ||Hero->IsRecentlyInCombatForAmbientAI()||!LocalCompanion->CanHeroInteract(Hero))return false;
 if(!Hero->CommitCompanionProfile(LocalCompanion->ResidentId,
      MoonfallWorldPolicy::PackCompanionProfile(0,static_cast<int>(LocalCompanionRole))))return false;
 LocalCompanionTraining=0;return true;
}
bool AMoonfallUnrealGameMode::OrderCompanionMove(AMoonfallHeroPawn* Hero,FVector Destination){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||LocalCompanion->bCompanionDowned
    ||Hero->Health<=0.f||Destination.ContainsNaN()||Hero->GetActorLocation().ContainsNaN()
    ||FVector::DistSquared(Destination,Hero->GetActorLocation())>FMath::Square(1000.0))return false;
 if(!GetWorld()||LocalCompanion->IsActorBeingDestroyed()||LocalCompanion->GetWorld()!=GetWorld()
    ||!FMath::IsFinite(LocalCompanion->CompanionHealth)||LocalCompanion->CompanionHealth<=0.f||LocalCompanion->CompanionHealth>100.f)return false;
 auto Next=Hero->GetCompanionParty();
 if(Next.ResidentId.IsNone()||Next.ResidentId!=LocalCompanion->ResidentId)return false;
 Next.Stance=static_cast<int32>(EMoonfallCompanionStance::Hold);
 if(!Hero->CommitCompanionParty(Next))return false;
 OrderedFollowerDestination=Destination;bFollowerMoveOrdered=true;
 LocalCompanion->bFollowerWaypointValid=false;LocalCompanion->NextFollowerPathAt=-1.f;
 LocalCompanionStance=EMoonfallCompanionStance::Hold;return true;
}
bool AMoonfallUnrealGameMode::ReviveLocalCompanion(AMoonfallHeroPawn* Hero){
 if(!IsLocalCompanionOwner(Hero)||!GetWorld()||Hero->Health<=0.f||!LocalCompanion.IsValid()
     ||!LocalCompanion->bCompanionDowned||LocalCompanion->IsActorBeingDestroyed()
     ||LocalCompanion->GetWorld()!=GetWorld()||!FMath::IsFinite(LocalCompanion->CompanionHealth)
     ||LocalCompanion->CompanionHealth!=0.f
     ||Hero->IsRecentlyInCombatForAmbientAI()||!LocalCompanion->CanHeroInteract(Hero))return false;
 auto* Scout=LocalCompanion.Get();
 auto Next=Hero->GetCompanionParty();
 if(Next.ResidentId.IsNone()||Next.ResidentId!=Scout->ResidentId)return false;
 Next.Health=50.f;
 if(!Hero->CommitCompanionParty(Next))return false;
 Scout->CompanionHealth=50.f;Scout->bCompanionDowned=false;Scout->OnCompanionRecovered();return true;
}
void AMoonfallUnrealGameMode::PulseFollower(){
 if(!HasAuthority()||!GetWorld())return;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now))return;
 if(auto* Returning=ReturningCompanion.Get()){
  Returning->LivingIntent=TEXT("Returning Home");
  if(Returning->AdvanceFollowerToward(Returning->AuthoredHomeLocation,Now,40.f)){
   Returning->LivingIntent.Reset();ReturningCompanion.Reset();
  }
 }
 auto* Scout=LocalCompanion.Get();auto* Hero=CompanionOwner.Get();
 if(!IsValid(Scout)||!IsValid(Hero)){
  if(!ReturningCompanion.IsValid())GetWorldTimerManager().ClearTimer(FollowerPulseTimer);
  return;
 }
 if(Scout->IsActorBeingDestroyed()||Scout->GetWorld()!=GetWorld()){FollowerSeparatedAt=-1.f;return;}
 if(!IsLocalCompanionOwner(Hero)||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f||Hero->bInventoryOpen||Hero->bOptionsOpen
    ||Hero->bAtlasOpen||Hero->bTalentWebOpen||Hero->bCharacterStatsOpen||Hero->bSpellBookOpen
    ||Hero->bResidentContextOpen){FollowerSeparatedAt=-1.f;return;}
 if(Scout->bCompanionDowned){FollowerSeparatedAt=-1.f;Scout->LivingIntent=TEXT("Downed");return;}
 if(Scout->GetBondWithHero(Hero)<60||Hero->GetFactionReputation(Scout->FactionId)<0){FollowerSeparatedAt=-1.f;return;}
 // Revalidate the single recorded threat before recovery or tactical movement.
 const auto IsFreshThreat=[&](const AMoonfallEnemy* Threat){
  if(!IsValid(Threat)||Threat->IsActorBeingDestroyed()||Threat->GetWorld()!=GetWorld()
      ||!Threat->HasLiveEncounterParent()||Threat->bBoss||Threat->bElite)return false;
  const FVector Player=Hero->GetActorLocation(),Target=Threat->GetActorLocation();
  return !Player.ContainsNaN()&&!Target.ContainsNaN()&&
      MoonfallWorldPolicy::FreshCompanionThreat(Now,CompanionThreatAt,Threat->Health,FVector::DistSquared(Player,Target));
 };
 const bool bFreshThreat=IsFreshThreat(CompanionThreat.Get());
 if(!bFreshThreat){CompanionThreat.Reset();CompanionThreatAt=-1000.f;}
 // Invalid runtime vitals must never be normalized into a saved defeat.
 if(!FMath::IsFinite(Scout->CompanionHealth)||Scout->CompanionHealth<0.f||Scout->CompanionHealth>100.f){
  FollowerSeparatedAt=-1.f;return;
 }
 if(Scout->CompanionHealth==0.f){
  Scout->bCompanionDowned=true;FollowerSeparatedAt=-1.f;SyncCompanionVitals(Hero);return;
 }
 if(!bFreshThreat&&!Hero->IsRecentlyInCombatForAmbientAI())Scout->CompanionHealth=FMath::Min(100.f,Scout->CompanionHealth+0.8f);
 SyncCompanionVitals(Hero);
 const double Separation=FVector::DistSquared(Hero->GetActorLocation(),Scout->GetActorLocation());
 const bool bRecoverySafe=LocalCompanionStance==EMoonfallCompanionStance::Follow&&!bFollowerMoveOrdered
     &&!bFreshThreat&&!Hero->IsRecentlyInCombatForAmbientAI()&&FMath::IsFinite(Separation)&&Separation>=FMath::Square(1800.0);
 if(!bRecoverySafe)FollowerSeparatedAt=-1.f;
 else {
  if(FollowerSeparatedAt<0.f||Now<FollowerSeparatedAt)FollowerSeparatedAt=Now;
  if(Now>=NextFollowerCatchupAt&&MoonfallWorldPolicy::CanRecoverFollower(Separation,Now-FollowerSeparatedAt,true)){
   NextFollowerCatchupAt=Now+5.f;
   if(Scout->TrySafeFollowerCatchup(Hero)){FollowerSeparatedAt=-1.f;return;}
  }
 }
 if(LocalCompanionStance==EMoonfallCompanionStance::Follow&&bFreshThreat)TryLocalCompanionStrike(Hero,Now);
 if(!IsValid(Scout)||Scout->IsActorBeingDestroyed()||Scout->bCompanionDowned||LocalCompanion.Get()!=Scout||!IsLocalCompanionOwner(Hero))return;
 const FString PreviousIntent=Scout->LivingIntent;
 const auto ResetFollowerMomentum=[&](){
  Scout->bFollowerWaypointValid=false;Scout->bFollowerTravelFormation=false;Scout->FollowerLastStep=0.0;Scout->FollowerLastMoveAt=-1.f;
 };
 if(bFollowerMoveOrdered){
  Scout->LivingIntent=TEXT("Moving to order");
  if(PreviousIntent!=Scout->LivingIntent)ResetFollowerMomentum();
  if(Scout->AdvanceFollowerToward(OrderedFollowerDestination,Now,45.f))bFollowerMoveOrdered=false;
 }else if(LocalCompanionStance==EMoonfallCompanionStance::Follow){
  const FVector Player=Hero->GetActorLocation();
  const auto* Threat=CompanionThreat.Get();
  const bool bThreat=IsFreshThreat(Threat)&&!Player.ContainsNaN()
      &&FMath::Abs(Player.Z-Threat->GetActorLocation().Z)<=100.0
      &&!(Threat->GetActorLocation()-Player).GetSafeNormal2D().IsNearlyZero();
  const auto Tactic=MoonfallWorldPolicy::SelectCompanionTactic(Scout->CompanionHealth,
      MoonfallWorldPolicy::CompanionRank(Scout->GetBondWithHero(Hero)),static_cast<int>(LocalCompanionRole),bThreat);
  using MoonfallWorldPolicy::CompanionTactic;
  if(Tactic==CompanionTactic::Follow){
   Scout->LivingIntent=TEXT("Following");
   if(PreviousIntent!=Scout->LivingIntent)ResetFollowerMomentum();
   // Trail a moving hero instead of cutting directly across their travel lane.
   // Idle heroes retain the original follow radius and do not force repositioning.
   const FVector Velocity=Hero->GetVelocity();
   const bool bTraveling=!Player.ContainsNaN()&&!Velocity.ContainsNaN()
       &&MoonfallWorldPolicy::CompanionTravelFormation(Velocity.SizeSquared2D(),Velocity.Z,
           Scout->bFollowerTravelFormation,bFreshThreat||Hero->IsRecentlyInCombatForAmbientAI());
   if(bTraveling!=Scout->bFollowerTravelFormation){
    Scout->bFollowerWaypointValid=false;
    Scout->bFollowerTravelFormation=bTraveling;
   }
   if(bTraveling){
    const FVector Forward=Velocity.GetSafeNormal2D();
    const FVector Side(-Forward.Y,Forward.X,0);
    const double Sign=(GetTypeHash(Scout->ResidentId)%2u)?1.0:-1.0;
    const double HeroSpeed=Velocity.Size2D();
    const float AdaptiveMaxStep=MoonfallWorldPolicy::CompanionTravelStepCap(HeroSpeed,Separation);
    Scout->AdvanceFollowerToward(Player-Forward*200.0+Side*90.0*Sign,Now,85.f,AdaptiveMaxStep);
   }else Scout->AdvanceFollowerToward(Hero->GetActorLocation(),Now,180.f);
  }else{
   const FVector Toward=(Threat->GetActorLocation()-Player).GetSafeNormal2D();
   const FVector Side(-Toward.Y,Toward.X,0);
   const double Sign=(GetTypeHash(Scout->ResidentId)%2u)?1.0:-1.0;
   FVector Goal=Player;
   if(Tactic==CompanionTactic::Intercept){Goal+=Toward*100.0;Scout->LivingIntent=TEXT("Intercepting");}
   else if(Tactic==CompanionTactic::Flank){Goal+=Toward*100.0+Side*160.0*Sign;Scout->LivingIntent=TEXT("Flanking");}
   else {Goal-=Toward*250.0;Scout->LivingIntent=TEXT("Withdrawing");}
   if(PreviousIntent!=Scout->LivingIntent)ResetFollowerMomentum();
   Scout->AdvanceFollowerToward(Goal,Now,45.f);
  }
 }else {
  Scout->LivingIntent=LocalCompanionStance==EMoonfallCompanionStance::Hold?TEXT("Holding Position"):TEXT("Passive");
  if(PreviousIntent!=Scout->LivingIntent)ResetFollowerMomentum();
 }
}
bool AMoonfallUnrealGameMode::DismissLocalCompanion(AMoonfallHeroPawn* Hero){
 if(!IsLocalCompanionOwner(Hero)||!LocalCompanion.IsValid()||LocalCompanion->bCompanionDowned)return false;
 if(ReturningCompanion.IsValid()&&ReturningCompanion.Get()!=LocalCompanion.Get())return false;
 FMoonfallCompanionPartyRecord Next;Next.AbilityReadyUtc=CompanionAbilityReadyUtc;
 if(!Hero->CommitCompanionParty(Next))return false;
 ReturningCompanion=LocalCompanion;bFollowerMoveOrdered=false;CompanionThreat.Reset();CompanionThreatAt=-1000.f;CompanionAbilityEndsAt=-1000.f;
 ReturningCompanion->bFollowerWaypointValid=false;ReturningCompanion->NextFollowerPathAt=-1.f;
 LocalCompanion.Reset();CompanionOwner.Reset();LocalCompanionStance=EMoonfallCompanionStance::Passive;LocalCompanionRole=EMoonfallCompanionRole::Balanced;LocalCompanionTraining=0;return true;
}
int32 AMoonfallUnrealGameMode::GetWantedSeconds(const AMoonfallHeroPawn* Hero) const {
 if(!GetWorld()||!IsValid(Hero)||WantedSuspect.Get()!=Hero
    ||Hero->GetWorld()!=GetWorld()||Hero->IsActorBeingDestroyed())return 0;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(WantedUntil)||WantedUntil<=Now)return 0;
 return FMath::CeilToInt(FMath::Clamp(WantedUntil-Now,0.0,300.0));
}
void AMoonfallUnrealGameMode::RecordWantedEvidence(const AMoonfallHeroPawn* Hero,double ExpiresAt) {
 if(!HasAuthority()||!GetWorld()||!IsValid(Hero)||Hero->GetWorld()!=GetWorld()
    ||!Hero->IsPlayerControlled()||UGameplayStatics::GetPlayerPawn(this,0)!=Hero)return;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(ExpiresAt)||ExpiresAt<=Now)return;
 if(WantedSuspect.Get()!=Hero){
  WantedSuspect=Hero;WantedUntil=0.0;GuardPursuitExpiry.Reset();
  WarnedGuard.Reset();GuardWarningAt=-1.0;LastGuardStrikeAt=-1000.0;
 }
 WantedUntil=FMath::Max(WantedUntil,FMath::Min(ExpiresAt,Now+300.0));
}
void AMoonfallUnrealGameMode::RecordGuardPursuitEvidence(const AMoonfallHeroPawn* Hero,const AMoonfallWorldNPC* Guard,double ExpiresAt) {
 if(!HasAuthority()||!GetWorld()||GetWantedSeconds(Hero)<=0||!IsValid(Guard)
    ||Guard->GetWorld()!=GetWorld()||Guard->ResidentId.IsNone()
    ||Guard->SocialRole!=FName(TEXT("Guard"))||!FMath::IsFinite(ExpiresAt))return;
 const double Now=GetWorld()->GetTimeSeconds();
 if(ExpiresAt<=Now)return;
 for(auto It=GuardPursuitExpiry.CreateIterator();It;++It)
  if(It.Value()<=Now)It.RemoveCurrent();
 if(!GuardPursuitExpiry.Contains(Guard->ResidentId)
    &&GuardPursuitExpiry.Num()>=MoonfallLivingSimulation::ResidentRegistryBudget)return;
 double& Until=GuardPursuitExpiry.FindOrAdd(Guard->ResidentId);
 Until=FMath::Max(Until,FMath::Min(ExpiresAt,WantedUntil));
}
bool AMoonfallUnrealGameMode::HasGuardPursuitEvidence(const AMoonfallWorldNPC* Guard) const {
 if(!GetWorld()||!IsValid(Guard)||Guard->GetWorld()!=GetWorld()
    ||Guard->IsActorBeingDestroyed()||Guard->SocialRole!=FName(TEXT("Guard"))
    ||GetWantedSeconds(WantedSuspect.Get())<=0)return false;
 const double* Until=GuardPursuitExpiry.Find(Guard->ResidentId);
 return Until&&FMath::IsFinite(*Until)&&*Until>GetWorld()->GetTimeSeconds();
}
bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(AMoonfallWorldNPC* Guard,const AMoonfallHeroPawn* Hero,bool& bPursuitBudgetUsed) {
 UWorld* World=GetWorld();
 if(bPursuitBudgetUsed||!HasAuthority()||!World||!IsValid(Hero)||IsGuardCombatSuspended(Hero)||GetWantedSeconds(Hero)<=0
    ||!HasGuardPursuitEvidence(Guard)||Guard->bAmbientVisitor||!Guard->bUsePersonalityRoutines
    ||Guard->GetResidentCombatHealth()<=0.f||Hero->IsResidentDeathRecorded(Guard)
    ||Hero->FocusedResident.Get()==Guard||Hero->Health<=0.f)return false;
 const FVector Start=Guard->GetActorLocation(),Home=Guard->AuthoredHomeLocation,Target=Hero->GetActorLocation();
 if(Start.ContainsNaN()||Home.ContainsNaN()||Target.ContainsNaN()
    ||FVector::DistSquared2D(Start,Home)>FMath::Square(500.0)
    ||FVector::DistSquared2D(Target,Home)>FMath::Square(500.0)
    ||FVector::DistSquared2D(Start,Target)>FMath::Square(700.0)
    ||FMath::Abs(Start.Z-Target.Z)>75.0)return false;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(Start.X);
 if(MoonfallLivingSimulation::Severe(MoonfallLivingSimulation::WeatherFor(Region,
     MoonfallLivingSimulation::Phase(World->GetTimeSeconds(),360.f))))return false;
 // Cheap eligibility failures must not consume the single traced attempt.
 bPursuitBudgetUsed=true;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallGuardPursuit),false);
 Params.AddIgnoredActor(Guard);Params.AddIgnoredActor(Hero);
 FHitResult Hit;
 const FVector Eye(0,0,55);
 if(World->LineTraceSingleByChannel(Hit,Start+Eye,Target+Eye,ECC_Visibility,Params))return false;
 const double Distance=FVector::Dist2D(Start,Target);
 if(Distance<=160.0){
  const FVector ToSuspect=Target-Start;
  if(ToSuspect.SizeSquared2D()<=1.0)return false;
  const float FacingYaw=static_cast<float>(Guard->GetActorRotation().Yaw);
  const float SuspectYaw=static_cast<float>(ToSuspect.Rotation().Yaw);
  if(!FMath::IsFinite(FacingYaw)||!FMath::IsFinite(SuspectYaw))return false;
  Guard->SetActorRotation(FRotator(0.f,FMath::FixedTurn(FacingYaw,SuspectYaw,45.f),0.f));
  if(!IsValid(Guard)||Guard->IsActorBeingDestroyed())return false;
  Guard->LivingIntent=TEXT("Confronting Suspect");
  return true;
 }
 FVector Direction=Target-Start;Direction.Z=0.0;
 const FVector End=Start+Direction.GetClampedToMaxSize2D(FMath::Min(100.0,Distance-160.0));
 FHitResult Ground,OldGround;
 if(!World->LineTraceSingleByChannel(Ground,End+FVector(0,0,120),End-FVector(0,0,120),ECC_Visibility,Params)
    ||!World->LineTraceSingleByChannel(OldGround,Start+FVector(0,0,120),Start-FVector(0,0,120),ECC_Visibility,Params)
    ||Ground.ImpactPoint.ContainsNaN()||OldGround.ImpactPoint.ContainsNaN()
    ||Ground.ImpactNormal.ContainsNaN()||Ground.ImpactNormal.Z<0.7
    ||FMath::Abs(Ground.ImpactPoint.Z-OldGround.ImpactPoint.Z)>10.0)return false;
 FVector Move=End-Start;Move.Z=Ground.ImpactPoint.Z-OldGround.ImpactPoint.Z;
 Guard->AddActorWorldOffset(Move,true);
 if(!IsValid(Guard)||Guard->IsActorBeingDestroyed())return false;
 // A swept move may be stopped even when the centerline was clear.
 // Report zero progress as a failed pursuit so the existing cursor can rotate.
 const FVector ActualMove=Guard->GetActorLocation()-Start;
 if(ActualMove.ContainsNaN()||ActualMove.SizeSquared2D()<=1.0)return false;
 Guard->LivingIntent=TEXT("Pursuing Suspect");
 const float CurrentYaw=static_cast<float>(Guard->GetActorRotation().Yaw);
 const float DesiredYaw=static_cast<float>(ActualMove.Rotation().Yaw);
 if(FMath::IsFinite(CurrentYaw)&&FMath::IsFinite(DesiredYaw))
  Guard->SetActorRotation(FRotator(0.f,FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f),0.f));
 return true;
}
void AMoonfallUnrealGameMode::CancelGuardWarningForModalEntry(const AMoonfallHeroPawn* Hero) {
 // Only the current wanted suspect can invalidate their own warning.
 if(!HasAuthority()||!IsValid(Hero)||Hero->GetWorld()!=GetWorld()
    ||WantedSuspect.Get()!=Hero||!IsGuardCombatSuspended(Hero))return;
 WarnedGuard.Reset();GuardWarningAt=-1.0;
}
int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(const AMoonfallHeroPawn* Hero) const {
 const AMoonfallWorldNPC* Guard=WarnedGuard.Get();
 if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||Hero->bResidentContextOpen||IsGuardCombatSuspended(Hero)||GetWantedSeconds(Hero)<=0||!IsValid(Guard)||!HasGuardPursuitEvidence(Guard)
    ||Guard->GetResidentCombatHealth()<=0.f||Hero->IsResidentDeathRecorded(Guard)
    ||Hero->FocusedResident.Get()==Guard||!FMath::IsFinite(GuardWarningAt)||GuardWarningAt<0.0)return 0;
 // This HUD accessor can run every frame: do not trace or mutate gameplay state.
 const FVector From=Guard->GetActorLocation(),To=Hero->GetActorLocation();
 if(From.ContainsNaN()||To.ContainsNaN()||FVector::DistSquared2D(From,To)>FMath::Square(160.0)
    ||FMath::Abs(From.Z-To.Z)>75.0)return 0;
 const FVector ToSuspect=To-From;
 const float FacingYaw=static_cast<float>(Guard->GetActorRotation().Yaw);
 const float SuspectYaw=static_cast<float>(ToSuspect.Rotation().Yaw);
 if(ToSuspect.SizeSquared2D()<=1.0||!FMath::IsFinite(FacingYaw)||!FMath::IsFinite(SuspectYaw)
    ||FMath::Abs(FMath::FindDeltaAngleDegrees(FacingYaw,SuspectYaw))>60.f)return 0;
 const double Now=GetWorld()->GetTimeSeconds();
 const double Age=Now-GuardWarningAt;
 if(!FMath::IsFinite(Age)||Age<0.0||Age>8.0)return 0;
 return FMath::Max(1,FMath::CeilToInt(FMath::Max(GuardWarningAt+4.0,LastGuardStrikeAt+8.0)-Now));
}
bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Guard) {
 UWorld* World=GetWorld();
 const auto ResetWarning=[this](){WarnedGuard.Reset();GuardWarningAt=-1.0;};
 if(!HasAuthority()||!World||!IsValid(Hero)||!IsValid(Guard)
    ||GetWantedSeconds(Hero)<=0||!HasGuardPursuitEvidence(Guard)
    ||Guard->GetResidentCombatHealth()<=0.f||Hero->IsResidentDeathRecorded(Guard)
    ||Hero->IsActorBeingDestroyed()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||Hero->bResidentContextOpen||IsGuardCombatSuspended(Hero)||Hero->FocusedResident.Get()==Guard){
  ResetWarning();return false;
 }
 const FVector From=Guard->GetActorLocation(),To=Hero->GetActorLocation();
 if(From.ContainsNaN()||To.ContainsNaN()||FVector::DistSquared2D(From,To)>FMath::Square(160.0)
    ||FMath::Abs(From.Z-To.Z)>75.0){ResetWarning();return false;}
 const double Now=World->GetTimeSeconds();
 if(!FMath::IsFinite(Now)){ResetWarning();return false;}
 // Recheck contact after the resident loop before warning or striking.
 // One additional visibility trace at most per confrontation pulse.
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallGuardRetaliation),false);
 Params.AddIgnoredActor(Guard);Params.AddIgnoredActor(Hero);
 FHitResult Hit;
 const FVector Eye(0,0,55);
 if(World->LineTraceSingleByChannel(Hit,From+Eye,To+Eye,ECC_Visibility,Params)){
  ResetWarning();return false;
 }
 // Do not warn or hit sideways/backwards. A turning guard must first
 // establish a new frontal warning; no extra traces or timers.
 const FVector ToSuspect=To-From;
 const float FacingYaw=static_cast<float>(Guard->GetActorRotation().Yaw);
 const float SuspectYaw=static_cast<float>(ToSuspect.Rotation().Yaw);
 if(ToSuspect.SizeSquared2D()<=1.0||!FMath::IsFinite(FacingYaw)||!FMath::IsFinite(SuspectYaw)
    ||FMath::Abs(FMath::FindDeltaAngleDegrees(FacingYaw,SuspectYaw))>60.f){
  ResetWarning();return false;
 }
 // Never strike on the first confrontation or after interrupted contact.
 if(WarnedGuard.Get()!=Guard||GuardWarningAt<0.0||Now<GuardWarningAt||Now-GuardWarningAt>8.0){
  WarnedGuard=Guard;GuardWarningAt=Now;
  // Warning state is committed before optional montage callbacks.
  if(!Hero->bReduceMotion)PlayGuardCombatPresentation(Guard,FName(TEXT("Guard.WarnHalt")));
  return true;
 }
 if(Now-GuardWarningAt<4.0||Now-LastGuardStrikeAt<8.0)return false;
 // Consume the strike before damage callbacks. Native armor, defense and
 // damage immunity still apply; no direct HP mutation or execution.
 LastGuardStrikeAt=Now;ResetWarning();
 const bool bPlayStrike=!Hero->bReduceMotion;
 const TWeakObjectPtr<AMoonfallWorldNPC> StrikeGuard(Guard);
 Hero->ApplyMoonfallDamageFrom(8.f,From);
 // Damage callbacks can destroy the guard or replace the player.
 // Reacquire only the weak guard reference; never touch the hero again.
 if(bPlayStrike)PlayGuardCombatPresentation(StrikeGuard.Get(),FName(TEXT("Guard.Strike")));
 return true;
}
void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(const AMoonfallHeroPawn* Hero) {
 UWorld* World=GetWorld();
 if(!HasAuthority()||!World||!IsValid(Hero)||Hero->GetWorld()!=World||PendingCrimeReports.IsEmpty())return;
 auto* Society=World->GetSubsystem<UMoonfallLivingWorldSubsystem>();
 if(!Society)return;
 // One pending eyewitness per existing four-second pulse. Rotate failed
 // contacts rather than blocking other witnesses behind the first entry.
 FPendingCrimeReport Pending=PendingCrimeReports[0];
 PendingCrimeReports.RemoveAt(0);
 if(Pending.Suspect.Get()!=Hero)return;
 AMoonfallWorldNPC* Witness=Pending.Witness.Get();
 if(!IsValid(Witness)||Witness->IsActorBeingDestroyed()||Witness->bAmbientVisitor
    ||Witness->GetResidentCombatHealth()<=0.f||Hero->IsResidentDeathRecorded(Witness)
    ||Witness->ResidentId.IsNone()||Witness->SettlementId.IsNone())return;
 FMoonfallWorldRumor Evidence;
 if(!Society->GetRumor(Witness->ResidentId,Pending.RumorId,Evidence)
    ||!Evidence.bCrime||!Evidence.bDirectWitness||Evidence.bWitnessReport
    ||Evidence.Confidence!=100||Evidence.Location.ContainsNaN())return;
 const FVector From=Witness->GetActorLocation();
 if(From.ContainsNaN())return;
 AMoonfallWorldNPC* Guard=nullptr;
 AMoonfallWorldNPC* RetryGuard=nullptr;
 AMoonfallWorldNPC* AfterBlocked=nullptr;
 AMoonfallWorldNPC* FirstEligible=nullptr;
 bool bPassedBlocked=false;
 double Nearest=FMath::Square(300.0);
 for(const auto& Ref:LivingResidents){
  auto* Candidate=Ref.Get();
  if(!IsValid(Candidate)||Candidate==Witness||Candidate->IsActorBeingDestroyed()
     ||Candidate->bAmbientVisitor||Candidate->ResidentId.IsNone()
     ||Candidate->ResidentId==Witness->ResidentId||Candidate->SettlementId!=Witness->SettlementId
     ||Candidate->SocialRole!=FName(TEXT("Guard"))||Candidate->GetResidentCombatHealth()<=0.f
     ||Hero->IsResidentDeathRecorded(Candidate))continue;
  const FVector Position=Candidate->GetActorLocation();
  if(Position.ContainsNaN())continue;
  const double Distance=FVector::DistSquared(From,Position);
  if(!FMath::IsFinite(Distance)||Distance>=FMath::Square(300.0))continue;
  FMoonfallWorldRumor Known;
  if(Society->GetRumor(Candidate->ResidentId,Pending.RumorId,Known)
     &&(Known.bDirectWitness||Known.bWitnessReport))continue;
  if(Pending.LastBlockedGuard.Get()==Candidate){RetryGuard=Candidate;bPassedBlocked=true;continue;}
  if(!FirstEligible)FirstEligible=Candidate;
  if(bPassedBlocked&&!AfterBlocked)AfterBlocked=Candidate;
  if(Distance>=Nearest)continue;
  Guard=Candidate;Nearest=Distance;
 }
 if(AfterBlocked)Guard=AfterBlocked;
 else if(bPassedBlocked)Guard=FirstEligible?FirstEligible:RetryGuard;
 if(Guard){
  FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallCrimeReportLOS),false);
  Params.AddIgnoredActor(Witness);Params.AddIgnoredActor(Guard);
  FHitResult Hit;
  const FVector Eye(0,0,55);
  if(!World->LineTraceSingleByChannel(Hit,From+Eye,Guard->GetActorLocation()+Eye,ECC_Visibility,Params)
     &&Society->ReportWitnessToGuard(Witness->ResidentId,Guard->ResidentId,Pending.RumorId)){
   RecordWantedEvidence(Hero,Evidence.ExpiresAt);
   RecordGuardPursuitEvidence(Hero,Guard,Evidence.ExpiresAt);
   Guard->WitnessNearbyDanger(World->GetTimeSeconds());
   return;
  }
  Pending.LastBlockedGuard=Guard;
 }
 // No guard in contact yet. The original evidence expiry bounds retries.
 PendingCrimeReports.Add(Pending);
}

void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(
 const AMoonfallHeroPawn* Hero,const AMoonfallWorldNPC* Victim) {
 UWorld* World=GetWorld();
 if(!HasAuthority()||!World||!IsValid(Hero)||!IsValid(Victim)
    ||Hero->GetWorld()!=World||Victim->GetWorld()!=World||Victim->IsProtectedResident()
    ||Victim->GetResidentCombatHealth()!=0.f)return;
 const float Now=World->GetTimeSeconds();
 const FVector Crime=Victim->GetActorLocation(),Player=Hero->GetActorLocation();
 if(!FMath::IsFinite(Now)||Now<0.f||Crime.ContainsNaN()||Player.ContainsNaN())return;
 auto* Society=World->GetSubsystem<UMoonfallLivingWorldSubsystem>();
 if(!Society)return;
 // At most four nearby candidates and eight LOS traces per committed death.
 // Nearby hearsay is not direct evidence; both victim and player must be visible.
 struct FCandidate { TWeakObjectPtr<AMoonfallWorldNPC> NPC; double Distance; };
 TArray<FCandidate,TInlineAllocator<4>> Candidates;
 for(const auto& Ref:LivingResidents){
  AMoonfallWorldNPC* NPC=Ref.Get();
  if(!IsValid(NPC)||NPC==Victim||NPC->IsActorBeingDestroyed()
     ||NPC->bAmbientVisitor||NPC->ResidentId.IsNone()
     ||NPC->ResidentId==Victim->ResidentId||NPC->GetResidentCombatHealth()<=0.f
     ||Hero->IsResidentDeathRecorded(NPC))continue;
  const FVector Position=NPC->GetActorLocation();
  if(Position.ContainsNaN())continue;
  const double Distance=FVector::DistSquared(Position,Crime);
  if(!FMath::IsFinite(Distance)||Distance>FMath::Square(700.0)
     ||FVector::DistSquared(Position,Player)>FMath::Square(700.0))continue;
  int32 Insert=0;
  while(Insert<Candidates.Num()&&Candidates[Insert].Distance<=Distance)++Insert;
  if(Insert>=4)continue;
  if(Candidates.Num()==4)Candidates.RemoveAt(3);
  Candidates.Insert(FCandidate{NPC,Distance},Insert);
 }
 if(Candidates.IsEmpty())return;
 NextResidentCrimeSerial=(NextResidentCrimeSerial%1024)+1;
 const FName RumorId(TEXT("ResidentCrime"),NextResidentCrimeSerial);
 const FVector EyeOffset(0,0,55);
 for(const auto& Candidate:Candidates){
  AMoonfallWorldNPC* NPC=Candidate.NPC.Get();
  if(!IsValid(NPC))continue;
  FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallResidentCrime),false);
  Params.AddIgnoredActor(NPC);
  Params.AddIgnoredActor(Victim);
  Params.AddIgnoredActor(Hero);
  FHitResult Hit;
  const FVector From=NPC->GetActorLocation()+EyeOffset;
  if(World->LineTraceSingleByChannel(Hit,From,Crime+EyeOffset,ECC_Visibility,Params)
     ||World->LineTraceSingleByChannel(Hit,From,Player+EyeOffset,ECC_Visibility,Params))continue;
  if(Society->PublishObservation(NPC->ResidentId,RumorId,Crime,true,300.f)){
   NPC->WitnessNearbyDanger(Now);
   // A guard who directly witnessed the crime already has stronger evidence.
   if(NPC->SocialRole==FName(TEXT("Guard"))){
    FMoonfallWorldRumor Evidence;
    if(Society->GetRumor(NPC->ResidentId,RumorId,Evidence)){
     RecordWantedEvidence(Hero,Evidence.ExpiresAt);
     RecordGuardPursuitEvidence(Hero,NPC,Evidence.ExpiresAt);
    }
   }else if(PendingCrimeReports.Num()<32)
    PendingCrimeReports.Add(FPendingCrimeReport{NPC,RumorId,Hero});
  }
 }
}

void AMoonfallUnrealGameMode::UnregisterLivingResident(AMoonfallWorldNPC* Resident) {
 if(LocalCompanion.Get()==Resident){LocalCompanion.Reset();CompanionOwner.Reset();LocalCompanionStance=EMoonfallCompanionStance::Passive;LocalCompanionRole=EMoonfallCompanionRole::Balanced;LocalCompanionTraining=0;}
 LivingResidents.RemoveAll([Resident](const TWeakObjectPtr<AMoonfallWorldNPC>& Ref) {
  return !Ref.IsValid() || Ref.Get()==Resident;
 });
}

void AMoonfallUnrealGameMode::BeginPlay()
{
 Super::BeginPlay();
 if (!GetWorld()) return;

 // Preserve authored arenas, and never inject legacy content into a map
 // whose GameMode explicitly opts out of legacy startup.
 if (bSpawnLegacyArena) {
  bool bHasArena = false;
  for (TActorIterator<AMoonfallArena> It(GetWorld()); It; ++It)
   if (IsValid(*It) && !It->IsActorBeingDestroyed()) { bHasArena = true; break; }
  if (!bHasArena)
   GetWorld()->SpawnActor<AMoonfallArena>(FVector::ZeroVector, FRotator::ZeroRotator);
 }
 // Arena construction may synchronously tear down the world.
 if (bDungeonStartupStopped || !GetWorld() || IsActorBeingDestroyed()) return;
 // A single low-frequency pulse powers nearby resident routines, regional
 // atmosphere and bounded, optional roadside encounters.
 if (bEnableLivingWorldPulse)
  GetWorldTimerManager().SetTimer(LivingWorldPulseTimer, this,
      &AMoonfallUnrealGameMode::PulseLivingWorld, 4.f, true, 4.f);
 if (!bGenerateDungeonWorld) return;
 ReadyDungeonCount = 0;
 ReadyDungeonSlots.SetNumZeroed(TotalDungeons);
 // Seed the readiness ledger from authored layouts before spawning.
 // Later slot checks and audits reconcile changes during startup.
 for (TActorIterator<AMoonfallDungeonLayout> It(GetWorld()); It; ++It) {
  // Destroying layouts must not reserve a permanent dungeon slot.
  if (!IsValid(*It) || It->IsActorBeingDestroyed()) continue;
  const int32 Zone = It->ZoneIndex;
  const int32 Dungeon = It->DungeonIndex;
  if (Zone >= 0 && Zone < DungeonZoneCount
      && Dungeon >= 0 && Dungeon < DungeonsPerZone)
   {
    const int32 Slot = Zone * DungeonsPerZone + Dungeon;
    if (!ReadyDungeonSlots[Slot]) {
     ReadyDungeonSlots[Slot] = 1;
     ++ReadyDungeonCount;
    }
   }
 }
 NextDungeonSlot = 0;
 NextFailedDungeonRetry = 0;
 FailedDungeonSlots.Reset();
 bDungeonStartupAuditComplete = false;
 bDungeonRecoveryAuditComplete = false;
 bDungeonStartupNotified = false;
 bDungeonStartupStopped = false;
 // Each batch schedules its own one-shot successor, rather than a looping
 // timer that can run several catch-up batches in a single long frame.
 SpawnDungeonBatch();
}

void AMoonfallUnrealGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
 bDungeonStartupStopped = true;
 for(auto& Entry:InnSpills)if(auto* Visual=Entry.Value.Visual.Get())Visual->DestroyComponent();
 InnSpills.Empty();
 if (GetWorld()) {
  GetWorldTimerManager().ClearTimer(DungeonSpawnTimer);
  GetWorldTimerManager().ClearTimer(LivingWorldPulseTimer);
  GetWorldTimerManager().ClearTimer(FollowerPulseTimer);
 }
 Super::EndPlay(EndPlayReason);
}

void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(
 TArrayView<const TWeakObjectPtr<AMoonfallWorldNPC>> Candidates) {
 UWorld* World=GetWorld();
 if (!World || Candidates.Num()<2) return;
 auto* Society=World->GetSubsystem<UMoonfallLivingWorldSubsystem>();
 if (!Society) return;
 // One speaker and primary LOS trace per four-second pulse; rare jealousy may add two witness traces.
 const int32 SpeakerIndex=SocialSpeakerCursor%Candidates.Num();
 const bool bPriorityTurn=SocialSpeakerCursor%4==0;
 SocialSpeakerCursor=(SocialSpeakerCursor+1)%MoonfallLivingSimulation::ResidentRegistryBudget;
 AMoonfallWorldNPC* Speaker=Candidates[SpeakerIndex].Get();
 // Reserve three of four pulses for ordinary rotation. On a priority
 // pulse inspect at most four residents, not every possible speaker pair.
 if(bPriorityTurn){
  for(int32 Offset=0;Offset<FMath::Min(4,Candidates.Num());++Offset){
   auto* Candidate=Candidates[(SpeakerIndex+Offset)%Candidates.Num()].Get();
   if(!IsValid(Candidate)||Candidate->IsActorBeingDestroyed()||Candidate->SettlementId.IsNone()
       ||Candidate->GetActorLocation().ContainsNaN())continue;
   if(Society->HasPriorityWarning(Candidate->ResidentId)){Speaker=Candidate;break;}
  }
 }
 if (!IsValid(Speaker) || Speaker->IsActorBeingDestroyed() || Speaker->SettlementId.IsNone()) return;
 const FVector SpeakerLocation=Speaker->GetActorLocation();
 if (SpeakerLocation.ContainsNaN()) return;
 AMoonfallWorldNPC* Listener=nullptr;
 double BestDistance=FMath::Square(300.0);
 int32 BestTier=-2;
 int32 SelectedNewsPriority=0;
 bool bSelectedNews=false,bSelectedRival=false;
 FName SelectedContext=NAME_None;
 const auto IsDining=[](const FString& Intent){
  return Intent==TEXT("Eating at Inn")||Intent==TEXT("Drinking at Inn");
 };
 const auto IsGathering=[&](const FString& Intent){
  return IsDining(Intent)||Intent==TEXT("Socializing at Inn")||Intent==TEXT("Relaxing near the Inn");
 };
 const auto IsWorking=[](const FString& Intent){
  return Intent==TEXT("Working")||Intent==TEXT("Trading")||Intent==TEXT("Preparing Breakfast")
      ||Intent==TEXT("Cooking Breakfast")||Intent==TEXT("Cooking Supper")||Intent==TEXT("Serving Supper")
      ||Intent==TEXT("Serving Breakfast")||Intent==TEXT("Serving Drinks")||Intent==TEXT("Setting Tables")
      ||Intent==TEXT("Clearing Tables")||Intent==TEXT("Preparing Ingredients and Stock")
      ||Intent==TEXT("Cleaning Kitchen and Preparing Lunch")||Intent==TEXT("Cleaning Guest Rooms");
 };
 const FString SpeakerIntent=Speaker->LivingIntent;
 const FName SpeakerEvent=Speaker->GetInnCommunityEvent();
 const FTCHARToUTF8 StableSpeaker(*Speaker->ResidentId.ToString());
 const auto SpeakerSeed=MoonfallWorldPolicy::ResidentPersonalitySeed(StableSpeaker.Get());
 const auto SpeakerProfile=MoonfallWorldPolicy::PersonalityFor(SpeakerSeed);
 const uint32 ChoiceWindow=GetTypeHash(FMath::FloorToInt64(World->GetTimeSeconds()/60.0));
 for (int32 I=0; I<Candidates.Num(); ++I) {
  auto* Other=Candidates[I].Get();
  if (!IsValid(Other) || Other->IsActorBeingDestroyed() || Other==Speaker
      || Other->ResidentId==Speaker->ResidentId || Other->SettlementId.IsNone()) continue;
  const bool bSameSettlement=Other->SettlementId==Speaker->SettlementId;
  const bool bSameFaction=!Speaker->FactionId.IsNone()&&Other->FactionId==Speaker->FactionId;
  if(!bSameSettlement&&!bSameFaction)continue;
  double Distance=FVector::DistSquared(SpeakerLocation,Other->GetActorLocation());
  if (!FMath::IsFinite(Distance) || Distance>=FMath::Square(300.0)) continue;
  // Reject hostile listeners before nearest-neighbor selection. Otherwise
  // the same hostile neighbor can permanently block all friendly exchanges.
  int32 Attitude=0;
  Society->GetNpcRelationship(Speaker->ResidentId,Other->ResidentId,Attitude);
  int32 ListenerAttitude=0;
  Society->GetNpcRelationship(Other->ResidentId,Speaker->ResidentId,ListenerAttitude);
  if(MoonfallWorldPolicy::IsRivalPair(Attitude,ListenerAttitude)){
   // Hostile peers never relay news or earn casual trust. A rare nonverbal
   // reaction can occupy an otherwise unused pulse, below every other tier.
   const bool bSafe=!Speaker->bAmbientVisitor&&!Other->bAmbientVisitor
      &&!IsDining(SpeakerIntent)&&!IsDining(Other->LivingIntent)
      &&!IsWorking(SpeakerIntent)&&!IsWorking(Other->LivingIntent);
   if(BestTier<0&&Distance<BestDistance
      &&MoonfallWorldPolicy::CanShowRivalry(bSameSettlement,bSafe,Distance<=FMath::Square(160.0),Attitude,ListenerAttitude)
      &&Society->CanShowRivalEncounter(Speaker->ResidentId,Other->ResidentId)){
    BestTier=-1;BestDistance=Distance;Listener=Other;bSelectedRival=true;bSelectedNews=false;SelectedContext=NAME_None;
   }
   continue;
  }
  if(!MoonfallWorldPolicy::CanExchangeSettlementNews(bSameSettlement,bSameFaction,Attitude,ListenerAttitude))continue;
  int32 Priority=0;
  const FString& ListenerIntent=Other->LivingIntent;
  const bool bDining=IsDining(SpeakerIntent)||IsDining(ListenerIntent);
  // Meals defer ordinary gossip, never credible danger warnings.
  const bool bUsefulNews=!Society->FindUsefulRumor(Speaker->ResidentId,Other->ResidentId,&Priority).IsNone();
  const bool bNews=bUsefulNews&&(!bDining||Priority>100);
  FName Context=NAME_None;
  if(bSameSettlement&&IsGathering(SpeakerIntent)&&IsGathering(ListenerIntent))
   Context=SpeakerIntent==TEXT("Eating at Inn")&&ListenerIntent==TEXT("Eating at Inn")
       ?FName(TEXT("SharedMeal")):FName(TEXT("InnGathering"));
  else if(bSameSettlement&&IsWorking(SpeakerIntent)&&IsWorking(ListenerIntent)
       &&FVector::DistSquared(Speaker->AuthoredHomeLocation,Other->AuthoredHomeLocation)<=FMath::Square(300.0))
   Context=FName(TEXT("Workplace"));
  // A shared social hobby can strengthen bonds, but solitary pastimes
  // do not falsely count as group activities.
  if(Context.IsNone()&&bSameSettlement&&SpeakerIntent==ListenerIntent
      &&(SpeakerIntent==TEXT("Practicing Music")||SpeakerIntent==TEXT("Sharing Stories")))
   Context=FName(TEXT("SharedInterest"));
  if(bSameSettlement&&!SpeakerEvent.IsNone()&&SpeakerEvent==Other->GetInnCommunityEvent())
   Context=FName(TEXT("CommunityGathering"));
  if(bDining&&!bNews&&Context.IsNone())continue;
  if(!bNews&&(!bSameSettlement||Speaker->bAmbientVisitor||Other->bAmbientVisitor
      ||!Society->CanShareCasualConversation(Speaker->ResidentId,Other->ResidentId)))continue;
  // Both residents may independently decline ordinary contact; credible
  // warnings and existing news delivery bypass these preferences.
  if(!bNews){
   const FTCHARToUTF8 StableOther(*Other->ResidentId.ToString());
   const auto OtherSeed=MoonfallWorldPolicy::ResidentPersonalitySeed(StableOther.Get());
   const auto OtherProfile=MoonfallWorldPolicy::PersonalityFor(OtherSeed);
   const bool bShared=!Context.IsNone();
   const unsigned SpeakerChoice=HashCombine(HashCombine(SpeakerSeed,OtherSeed),ChoiceWindow);
   const unsigned OtherChoice=HashCombine(HashCombine(OtherSeed,SpeakerSeed),ChoiceWindow);
   if(!MoonfallWorldPolicy::ChoosesSocialContact(SpeakerProfile,Attitude,bShared,SpeakerChoice)
      ||!MoonfallWorldPolicy::ChoosesSocialContact(OtherProfile,ListenerAttitude,bShared,OtherChoice))continue;
  }
  // News always outranks shared activities, which outrank incidental talk.
  const int32 Tier=bNews?2+MoonfallWorldPolicy::WarningRecipientTier(Priority,Other->SocialRole==FName(TEXT("Guard"))):Context.IsNone()?0:1;
  // Only casual choices receive preference weighting; real distance was
  // already checked above and news retains its original nearest-peer order.
  if(!bNews)Distance*=MoonfallWorldPolicy::SocialPartnerWeight(FMath::Min(Attitude,ListenerAttitude),SpeakerProfile.Kind);
  if(Tier<BestTier||(Tier==BestTier&&Distance>=BestDistance))continue;
  BestTier=Tier;
  BestDistance=Distance;
  Listener=Other;
  bSelectedNews=bNews;bSelectedRival=false;
  SelectedNewsPriority=bNews?Priority:0;
  SelectedContext=Context;
 }
 if (!Listener) return;
 const auto SetPeerLine=[&](FName Tone,FName Context){
  const FTCHARToUTF8 ToneText(*Tone.ToString()),ContextText(*Context.ToString());
  const unsigned LineVariant=SpeakerSeed+ChoiceWindow;
  Speaker->LastPeerDialogueLine=FText::FromString(UTF8_TO_TCHAR(MoonfallWorldPolicy::PeerDialogueLine(
      ToneText.Get(),ContextText.Get(),LineVariant)));
  const auto Reply=MoonfallWorldPolicy::PeerConversationReply(ToneText.Get(),ContextText.Get(),LineVariant);
  Speaker->LastPeerReplyLine=*Reply.Listener?FText::FromString(UTF8_TO_TCHAR(Reply.Listener)):FText::GetEmpty();
  Speaker->LastPeerClosingLine=*Reply.Closing?FText::FromString(UTF8_TO_TCHAR(Reply.Closing)):FText::GetEmpty();
  // This lambda is invoked only after an existing verified social exchange.
  // Avoidance is not a mutual conversation; do not acquire a look target.
  if(Context!=FName(TEXT("Avoidance"))&&IsValid(Speaker)&&!Speaker->IsActorBeingDestroyed()
     &&IsValid(Listener)&&!Listener->IsActorBeingDestroyed()){
   if(IsValid(Speaker->CharacterRig))Speaker->CharacterRig->SetSocialAttention(Listener,3.0);
   if(IsValid(Listener->CharacterRig))Listener->CharacterRig->SetSocialAttention(Speaker,3.0);
  }
 };
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallResidentSocialLOS),false);
 Params.AddIgnoredActor(Speaker);
 Params.AddIgnoredActor(Listener);
 FHitResult Hit;
 const FVector EyeOffset(0,0,55);
 if (World->LineTraceSingleByChannel(Hit,SpeakerLocation+EyeOffset,
      Listener->GetActorLocation()+EyeOffset,ECC_Visibility,Params)) return;
 if(bSelectedRival){
  const FTCHARToUTF8 RivalId(*Listener->ResidentId.ToString());
  const auto RivalSeed=MoonfallWorldPolicy::ResidentPersonalitySeed(RivalId.Get());
  const unsigned TruceRoll=HashCombine(HashCombine(FMath::Min(SpeakerSeed,RivalSeed),FMath::Max(SpeakerSeed,RivalSeed)),ChoiceWindow);
  if(Society->TryResidentTruce(Speaker->ResidentId,Listener->ResidentId,TruceRoll)){
   Speaker->RecordAmbientSocialReaction(FName(TEXT("Reassured")),12.0);
   Listener->RecordAmbientSocialReaction(FName(TEXT("Reassured")),12.0);
   SetPeerLine(FName(TEXT("Reserved")),FName(TEXT("Truce")));
   Speaker->OnAmbientConversation(Listener->ResidentId,Listener->DisplayName,FName(TEXT("Reserved")),FName(TEXT("Truce")));
   return;
  }
  if(!Society->RecordRivalEncounter(Speaker->ResidentId,Listener->ResidentId))return;
  int32 A=0,B=0;Society->GetNpcRelationship(Speaker->ResidentId,Listener->ResidentId,A);
  Society->GetNpcRelationship(Listener->ResidentId,Speaker->ResidentId,B);
  const FName Tone(UTF8_TO_TCHAR(MoonfallWorldPolicy::RivalryTone(A,B)));
  using namespace MoonfallWorldPolicy;
  const auto RivalProfile=PersonalityFor(RivalSeed);
  const auto SpeakerReaction=RivalEncounterReaction(A,B);
  const auto ListenerReaction=RivalEncounterReaction(B,A);
  Speaker->RecordAmbientSocialReaction(FName(UTF8_TO_TCHAR(SocialReactionName(SpeakerReaction))),SocialReactionDuration(SpeakerReaction,SpeakerProfile.Kind));
  Listener->RecordAmbientSocialReaction(FName(UTF8_TO_TCHAR(SocialReactionName(ListenerReaction))),SocialReactionDuration(ListenerReaction,RivalProfile.Kind));
  SetPeerLine(Tone,FName(TEXT("Avoidance")));
  Speaker->OnAmbientConversation(Listener->ResidentId,Listener->DisplayName,Tone,FName(TEXT("Avoidance")));
  return;
 }
 if(!bSelectedNews){
  // Vary the deterministic roll by in-world minute so a fixed speaker
  // rotation cannot trap a pair in repeated disagreement/reconciliation.
  const FTCHARToUTF8 StableListener(*Listener->ResidentId.ToString());
  const auto ListenerSeed=MoonfallWorldPolicy::ResidentPersonalitySeed(StableListener.Get());
  const unsigned Roll=HashCombine(HashCombine(SpeakerSeed,ListenerSeed),
      GetTypeHash(FMath::FloorToInt64(World->GetTimeSeconds()/60.0)));
  FName Outcome=NAME_None,PreviousSharedContext=NAME_None;
  int32 PreviousSharedCount=0,PreviousSharedMask=0;
  if(!Society->ShareCasualConversation(Speaker->ResidentId,Listener->ResidentId,!SelectedContext.IsNone(),
       SelectedContext==FName(TEXT("Workplace")),Roll,&Outcome,SelectedContext,&PreviousSharedContext,&PreviousSharedCount,&PreviousSharedMask))return;
  int32 Attitude=0,Reverse=0;
  Society->GetNpcRelationship(Speaker->ResidentId,Listener->ResidentId,Attitude);
  Society->GetNpcRelationship(Listener->ResidentId,Speaker->ResidentId,Reverse);
  const int32 Mutual=FMath::Min(Attitude,Reverse);
  const FName Tone=MoonfallWorldPolicy::LoyalPair(Attitude,Reverse)?FName(TEXT("LoyalFriend")):Mutual>=60?FName(TEXT("Friend")):Mutual>=15?FName(TEXT("Familiar")):
      Mutual<0?FName(TEXT("Reserved")):FName(TEXT("Polite"));
  using namespace MoonfallWorldPolicy;
  const auto SocialResult=Outcome==FName(TEXT("FriendlyConflict"))?SocialOutcome::FriendlyConflict:
      Outcome==FName(TEXT("Disappointment"))?SocialOutcome::Disappointment:
      Outcome==FName(TEXT("Solidarity"))?SocialOutcome::Solidarity:
      Outcome==FName(TEXT("Rivalry"))?SocialOutcome::Rivalry:
      Outcome==FName(TEXT("Disagreement"))?SocialOutcome::Disagreement:
      Outcome==FName(TEXT("Reconciliation"))?SocialOutcome::Reconciliation:SocialOutcome::Ordinary;
  // A willing close friend can offer reassurance during an ordinary safe
  // leisure exchange. The existing conversation cooldown already applies.
  const FName PreviousListener=Listener->GetAmbientSocialReaction(),PreviousSpeaker=Speaker->GetAmbientSocialReaction();
  const FTCHARToUTF8 ListenerFeeling(*PreviousListener.ToString()),SpeakerFeeling(*PreviousSpeaker.ToString());
  const bool bSupportLeisure=SelectedContext==FName(TEXT("InnGathering"))||SelectedContext==FName(TEXT("CommunityGathering"))
       ||SelectedContext==FName(TEXT("SharedInterest"))||SelectedContext.IsNone();
  if(Outcome.IsNone()&&OffersFriendlySupport(Mutual,bSupportLeisure&&!IsWorking(SpeakerIntent)&&!IsWorking(Listener->LivingIntent)
      &&!IsDining(SpeakerIntent)&&!IsDining(Listener->LivingIntent),
      Speaker->IsAffectionReady()&&Listener->IsAffectionReady(),ListenerFeeling.Get(),SpeakerFeeling.Get(),SpeakerProfile,Roll)){
   Listener->RecordAmbientSocialReaction(FName(TEXT("Reassured")),12.0);
   SetPeerLine(Tone,FName(TEXT("FriendlySupport")));
   Speaker->OnAmbientConversation(Listener->ResidentId,Listener->DisplayName,Tone,FName(TEXT("FriendlySupport")));
   return;
  }
  const auto Reaction=ResolveSocialReaction(Mutual,SocialResult);
  const auto ListenerProfile=PersonalityFor(ListenerSeed);
  // Record both before any Blueprint callback, which may destroy actors.
  const FName ReactionName(UTF8_TO_TCHAR(SocialReactionName(Reaction)));
  Listener->RecordAmbientSocialReaction(ReactionName,SocialReactionDuration(Reaction,ListenerProfile.Kind));
  const auto SpeakerReaction=SpeakerSocialReaction(Mutual,SocialResult);
  Speaker->RecordAmbientSocialReaction(FName(UTF8_TO_TCHAR(SocialReactionName(SpeakerReaction))),SocialReactionDuration(SpeakerReaction,SpeakerProfile.Kind));
  // Occasionally a nearby friend may feel left out after actually seeing
  // a friendly exchange. Bound the observer search and both witness visibility tests.
  // No relationship penalty, forced interaction or new gameplay target.
  TWeakObjectPtr<AMoonfallWorldNPC> GroupListener;
  const bool bJealousyWindow=Outcome.IsNone()&&Mutual>=15&&Roll%8u==2u;
  const bool bEmpathyWindow=SocialResult==SocialOutcome::Disagreement||SocialResult==SocialOutcome::FriendlyConflict
      ||SocialResult==SocialOutcome::Rivalry||SocialResult==SocialOutcome::Reconciliation;
  const bool bPublicGroup=Outcome.IsNone()&&!bJealousyWindow&&!bEmpathyWindow&&Roll%4u==0u
      &&(SelectedContext==FName(TEXT("CommunityGathering"))||SelectedContext==FName(TEXT("InnGathering"))
         ||SelectedContext==FName(TEXT("SharedInterest")))
      &&!IsDining(SpeakerIntent)&&!IsDining(Listener->LivingIntent)
      &&!IsWorking(SpeakerIntent)&&!IsWorking(Listener->LivingIntent);
  if((bJealousyWindow||bEmpathyWindow||bPublicGroup)&&Speaker->IsAffectionReady()&&Listener->IsAffectionReady()){
   for(int32 Offset=0;Offset<FMath::Min(8,Candidates.Num());++Offset){
    auto* Observer=Candidates[(SpeakerIndex+Offset)%Candidates.Num()].Get();
    if(!IsValid(Observer)||Observer==Speaker||Observer==Listener||Observer->IsActorBeingDestroyed()
        ||Observer->ResidentId==Speaker->ResidentId||Observer->ResidentId==Listener->ResidentId
        ||Observer->SettlementId!=Speaker->SettlementId||!Observer->IsAffectionReady()
        ||!Observer->GetAmbientSocialReaction().IsNone()||IsWorking(Observer->LivingIntent)
        ||IsDining(Observer->LivingIntent)||Observer->LivingIntent==TEXT("Conversing"))continue;
    const FVector ObserverLocation=Observer->GetActorLocation();
    if(ObserverLocation.ContainsNaN()||FVector::DistSquared(ObserverLocation,SpeakerLocation)>FMath::Square(220.0)
        ||FVector::DistSquared(ObserverLocation,Listener->GetActorLocation())>FMath::Square(220.0))continue;
    int32 Attachment=0,ReverseAttachment=0,OtherTrust=0,ReverseOtherTrust=0;
    Society->GetNpcRelationship(Observer->ResidentId,Speaker->ResidentId,Attachment);
    Society->GetNpcRelationship(Speaker->ResidentId,Observer->ResidentId,ReverseAttachment);
    Society->GetNpcRelationship(Observer->ResidentId,Listener->ResidentId,OtherTrust);
    Society->GetNpcRelationship(Listener->ResidentId,Observer->ResidentId,ReverseOtherTrust);
    const FTCHARToUTF8 ObserverId(*Observer->ResidentId.ToString());
    const auto ObserverSeed=ResidentPersonalitySeed(ObserverId.Get());
    const auto ObserverProfile=PersonalityFor(ObserverSeed);
    const unsigned WitnessRoll=HashCombine(ObserverSeed,Roll);
    const bool bJealous=bJealousyWindow&&MayFeelEitherSocialJealousy(Attachment,ReverseAttachment,OtherTrust,ReverseOtherTrust,Mutual,ObserverProfile,WitnessRoll);
    const auto Empathy=bEmpathyWindow?ResolveWitnessEmpathy(SocialResult,Attachment,ReverseAttachment,OtherTrust,ReverseOtherTrust,ObserverProfile,WitnessRoll):WitnessEmpathy::None;
    const bool bGroup=MayJoinPublicConversation(bPublicGroup,Outcome.IsNone(),
        !Observer->bAmbientVisitor,Attachment,ReverseAttachment,OtherTrust,ReverseOtherTrust,ObserverProfile,WitnessRoll)
        &&ChoosesSocialContact(SpeakerProfile,ReverseAttachment,true,HashCombine(SpeakerSeed,WitnessRoll))
        &&ChoosesSocialContact(ListenerProfile,ReverseOtherTrust,true,HashCombine(ListenerSeed,WitnessRoll));
    if(!bJealous&&Empathy==WitnessEmpathy::None&&!bGroup)continue;
    const FName WitnessReaction=bGroup?NAME_None:bJealous?FName(TEXT("Jealous")):FName(UTF8_TO_TCHAR(WitnessEmpathyName(Empathy)));
    FCollisionQueryParams WitnessParams(SCENE_QUERY_STAT(MoonfallSocialWitnessLOS),false);
    WitnessParams.AddIgnoredActor(Observer);WitnessParams.AddIgnoredActor(Speaker);WitnessParams.AddIgnoredActor(Listener);
    if(!World->LineTraceTestByChannel(ObserverLocation+EyeOffset,SpeakerLocation+EyeOffset,ECC_Visibility,WitnessParams)
        &&!World->LineTraceTestByChannel(ObserverLocation+EyeOffset,Listener->GetActorLocation()+EyeOffset,ECC_Visibility,WitnessParams)){
     if(bGroup)GroupListener=Observer;
     else Observer->RecordAmbientSocialReaction(WitnessReaction,ObserverProfile.Kind==Temperament::Proud?20.0:12.0);
    }
    break;
   }
  }
  // Existing LOS and social cooldown already passed. Touch requires
  // close range, mutual willingness and no work, drink or meal activity.
  const bool bLeisure=SelectedContext==FName(TEXT("InnGathering"))||SelectedContext==FName(TEXT("CommunityGathering"))
      ||SelectedContext==FName(TEXT("SharedInterest"))||SelectedContext.IsNone();
  const bool bHandsFree=Speaker->LivingIntent!=TEXT("Drinking at Inn")&&Listener->LivingIntent!=TEXT("Drinking at Inn")
      &&Speaker->LivingIntent!=TEXT("Eating at Inn")&&Listener->LivingIntent!=TEXT("Eating at Inn");
  const bool bRomantic=Speaker->bAdultRomanticCharacter&&Listener->bAdultRomanticCharacter
      &&Speaker->RomanticPartnerId==Listener->ResidentId&&Listener->RomanticPartnerId==Speaker->ResidentId;
  const bool bSafeGesture=Outcome.IsNone()&&bLeisure&&bHandsFree&&Speaker->IsAffectionReady()&&Listener->IsAffectionReady()
      &&FVector::DistSquared(SpeakerLocation,Listener->GetActorLocation())<=FMath::Square(160.0);
  const int32 TouchTrust=AffectionTrust(Mutual,bRomantic);
  const bool bMutualTouch=bSafeGesture
      &&ChoosesAffection(SpeakerProfile,TouchTrust,bRomantic,PersonalChoiceRoll(SpeakerSeed,ChoiceWindow,11u))
      &&ChoosesAffection(ListenerProfile,TouchTrust,bRomantic,PersonalChoiceRoll(ListenerSeed,ChoiceWindow,11u));
  // Established partners can exchange romantic words as well as gestures.
  const bool bMutualWords=bRomantic&&bSafeGesture
      &&ChoosesRomanticConversation(SpeakerProfile,TouchTrust,3,PersonalChoiceRoll(SpeakerSeed,ChoiceWindow,17u))
      &&ChoosesRomanticConversation(ListenerProfile,TouchTrust,3,PersonalChoiceRoll(ListenerSeed,ChoiceWindow,17u));
  const auto Words=PartnerWords(bRomantic,Mutual,
      bSafeGesture&&!IsWorking(SpeakerIntent)&&!IsWorking(Listener->LivingIntent)
      &&!IsDining(SpeakerIntent)&&!IsDining(Listener->LivingIntent),bMutualWords,Roll);
  if(Words!=RomanticExchange::None){
   const FName Cue=Words==RomanticExchange::Love?FName(TEXT("Love")):FName(TEXT("Flirt"));
   Speaker->RecordAffectionCooldown();Listener->RecordAffectionCooldown();
   Speaker->PresentAffection(Listener,Cue);
   if(IsValid(Speaker)&&!Speaker->IsActorBeingDestroyed()&&IsValid(Listener)&&!Listener->IsActorBeingDestroyed()){
    // The existing mutually willing partner exchange determines eligibility.
    // Keep the authored Love/Flirt montage and event contract unchanged.
    const FName HistoryContext=Words==RomanticExchange::Love
        ?FName(UTF8_TO_TCHAR(PartnerHistoryContext(bRomantic,Mutual,true,PreviousSharedCount,PreviousSharedMask))):Cue;
    SetPeerLine(FName(TEXT("Romantic")),Cue);
    if(HistoryContext!=Cue){
     const FTCHARToUTF8 ContextText(*HistoryContext.ToString());
     Speaker->LastPeerDialogueLine=FText::FromString(UTF8_TO_TCHAR(PeerDialogueLine("Romantic",ContextText.Get(),SpeakerSeed+ChoiceWindow)));
    }
    Speaker->OnAmbientConversation(Listener->ResidentId,Listener->DisplayName,FName(TEXT("Romantic")),Cue);
   }
   return;
  }
  const auto Gesture=AmbientAffection(TouchTrust,Speaker->bAcceptFriendlyAffection&&Listener->bAcceptFriendlyAffection,bRomantic,bMutualTouch,Roll);
  if(const char* GestureName=AffectionName(Gesture)){
   Speaker->RecordAffectionCooldown();Listener->RecordAffectionCooldown();
   Speaker->PresentAffection(Listener,FName(UTF8_TO_TCHAR(GestureName)));
   return;
  }
  FName SpeechContext=!Outcome.IsNone()?Outcome:SelectedContext.IsNone()?FName(TEXT("SmallTalk")):SelectedContext;
  const FTCHARToUTF8 PreviousContextText(*PreviousSharedContext.ToString());
  const char* Recalled=RecallSharedContext(PreviousContextText.Get(),Mutual,Outcome.IsNone(),SelectedContext.IsNone(),Roll);
  if(*Recalled)SpeechContext=FName(UTF8_TO_TCHAR(Recalled));
  const char* History=RecallSharedHistory(PreviousSharedCount,PreviousSharedMask,Mutual,Outcome.IsNone(),SelectedContext.IsNone(),Roll);
  if(*History)SpeechContext=FName(UTF8_TO_TCHAR(History));
  SetPeerLine(Tone,SpeechContext);
  // Only the ordinary public-speech path can publish a third participant.
  // Defer the optional callback until after the original speaker event.
  const TWeakObjectPtr<AMoonfallWorldNPC> SafeSpeaker(Speaker),SafeListener(Listener);
  Speaker->OnAmbientConversation(Listener->ResidentId,Listener->DisplayName,Tone,SpeechContext);
  auto* Observer=GroupListener.Get();
  if(IsValid(Observer)&&!Observer->IsActorBeingDestroyed()&&SafeSpeaker.IsValid()&&SafeListener.IsValid()
     &&!SafeSpeaker->IsActorBeingDestroyed()&&!SafeListener->IsActorBeingDestroyed()
     &&Observer->IsAffectionReady()&&SafeSpeaker->IsAffectionReady()&&SafeListener->IsAffectionReady()
     &&Observer->SettlementId==SafeSpeaker->SettlementId&&Observer->SettlementId==SafeListener->SettlementId
     &&FVector::DistSquared(Observer->GetActorLocation(),SafeSpeaker->GetActorLocation())<=FMath::Square(220.0)
     &&FVector::DistSquared(Observer->GetActorLocation(),SafeListener->GetActorLocation())<=FMath::Square(220.0)){
   const FTCHARToUTF8 ContextText(*SpeechContext.ToString());
   Observer->LastPeerDialogueLine=FText::FromString(UTF8_TO_TCHAR(GroupListenerLine(ContextText.Get(),Roll)));
   Observer->LastPeerReplyLine=FText::GetEmpty();Observer->LastPeerClosingLine=FText::GetEmpty();
   Observer->RecordAmbientSocialReaction(FName(TEXT("Comfortable")),8.0);
   if(IsValid(Observer->CharacterRig))Observer->CharacterRig->SetSocialAttention(SafeSpeaker.Get(),3.0);
   Observer->OnAmbientGroupListener(SafeSpeaker->ResidentId,SafeListener->ResidentId,SpeechContext);
  }
  return;
 }
 if (!Society->ShareUsefulRumor(Speaker->ResidentId,Listener->ResidentId)) return;
 // A dedicated ambient event never opens player dialogue, overwrites a
 // quest greeting or changes player reputation. Audio/animation can bind
 // to this event later; only one event is emitted after a real transfer.
 if(!IsValid(Speaker)||Speaker->IsActorBeingDestroyed()||!IsValid(Listener)||Listener->IsActorBeingDestroyed())return;
 int32 NewsTrust=0,NewsReverse=0;
 Society->GetNpcRelationship(Speaker->ResidentId,Listener->ResidentId,NewsTrust);
 Society->GetNpcRelationship(Listener->ResidentId,Speaker->ResidentId,NewsReverse);
 const int32 NewsMutual=FMath::Min(NewsTrust,NewsReverse);
 const FName NewsTone=NewsMutual>=60?FName(TEXT("Friend")):NewsMutual<0?FName(TEXT("Reserved")):FName(TEXT("Polite"));
 SetPeerLine(NewsTone,SelectedNewsPriority>=156?FName(TEXT("Warning")):FName(TEXT("News")));
 Speaker->OnAmbientNewsShared(Listener->ResidentId,Listener->DisplayName);
}

int32 AMoonfallUnrealGameMode::GetRegionalDanger(int32 Region) const
{
 static_assert(DungeonZoneCount==MoonfallLivingSimulation::RegionCount,"Region count mismatch");
 if(!bEnableLivingWorldPulse||!bEnableReactiveRegionalDanger||!bRegionalDangerReady||
    Region<0||Region>=DungeonZoneCount)return -1;
 return MoonfallLivingSimulation::RegionalDanger(RegionalPressure[Region],RegionalBossVictories[Region]);
}

UStaticMeshComponent* AMoonfallUnrealGameMode::CreateInnSpillVisual(const FVector& Position,bool bDrink){
 auto* World=GetWorld();
 auto* Arena=LivingArena.Get();
 if(!World||GetNetMode()==NM_DedicatedServer||!IsValid(Arena)||Arena->IsActorBeingDestroyed()
    ||!Arena->GetRootComponent()||!IsValid(InnSpillVisualMesh)||Position.ContainsNaN())return nullptr;
 // Project onto a real flat surface rather than leaving puddles floating
 // at capsule height. Ignore residents and the player during this trace.
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallInnSpill),false);
 if(auto* Hero=UGameplayStatics::GetPlayerPawn(this,0))Params.AddIgnoredActor(Hero);
 for(const auto& Ref:LivingResidents)if(Ref.IsValid())Params.AddIgnoredActor(Ref.Get());
 FHitResult Ground;
 if(!World->LineTraceSingleByChannel(Ground,Position+FVector(0,0,30),Position-FVector(0,0,150),ECC_Visibility,Params)
    ||Ground.ImpactPoint.ContainsNaN()||Ground.ImpactNormal.Z<.95)return nullptr;
 auto* Visual=NewObject<UStaticMeshComponent>(Arena,NAME_None,RF_Transient);
 if(!IsValid(Visual))return nullptr;
 Visual->SetupAttachment(Arena->GetRootComponent());
 Visual->SetMobility(EComponentMobility::Movable);
 Visual->SetStaticMesh(InnSpillVisualMesh);
 Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Visual->SetGenerateOverlapEvents(false);
 Visual->SetCanEverAffectNavigation(false);
 Visual->SetCastShadow(false);
 Visual->SetCullDistance(2400.f);
 Visual->SetWorldTransform(FTransform(FRotator::ZeroRotator,Ground.ImpactPoint+FVector(0,0,1.2),
      bDrink?FVector(.58,.36,.018):FVector(.34,.27,.032)));
 if(auto* Material=Visual->CreateDynamicMaterialInstance(0)){
  Material->SetVectorParameterValue(TEXT("Color"),bDrink?FLinearColor(.30f,.09f,.018f):FLinearColor(.19f,.10f,.045f));
 }
 Visual->RegisterComponent();
 return Visual;
}
void AMoonfallUnrealGameMode::PruneInnSpills(double Now){
 for(auto It=InnSpills.CreateIterator();It;++It){
  if(It.Value().ExpiresAt>Now)continue;
  if(auto* Visual=It.Value().Visual.Get())Visual->DestroyComponent();
  It.RemoveCurrent();
 }
}

void AMoonfallUnrealGameMode::RecordInnSpill(FName Settlement,const FVector& Position,bool bDrink){
 if(!HasAuthority()||!GetWorld()||Settlement.IsNone()||Position.ContainsNaN())return;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.0)return;
 // Require a registered, nearby inn in the same settlement.
 bool bNearInn=false;
 for(const auto& Ref:LivingResidents){
  const auto* NPC=Ref.Get();
  if(IsValid(NPC)&&!NPC->IsActorBeingDestroyed()&&NPC->SettlementId==Settlement
     &&NPC->SocialRole==FName(TEXT("Innkeeper"))&&!NPC->bAmbientVisitor
     &&FVector::DistSquared2D(NPC->AuthoredHomeLocation,Position)<=FMath::Square(900.0)
     &&FMath::Abs(NPC->AuthoredHomeLocation.Z-Position.Z)<=100.0){bNearInn=true;break;}
 }
 if(!bNearInn)return;
 PruneInnSpills(Now);
 // Keep the original incident until it is cleaned or expires.
 if(InnSpills.Contains(Settlement)||InnSpills.Num()>=24)return;
 FInnSpillIncident Incident;
 Incident.Position=Position;Incident.ExpiresAt=Now+120.0;Incident.bDrink=bDrink;
 Incident.Visual=CreateInnSpillVisual(Position,bDrink);
 InnSpills.Add(Settlement,Incident);
}
bool AMoonfallUnrealGameMode::GetInnSpill(FName Settlement,FVector& Position,bool& bDrink) const{
 if(!GetWorld())return false;
 const auto* Incident=InnSpills.Find(Settlement);
 if(!Incident||Incident->ExpiresAt<=GetWorld()->GetTimeSeconds())return false;
 Position=Incident->Position;bDrink=Incident->bDrink;return true;
}
bool AMoonfallUnrealGameMode::ClaimInnSpill(FName Settlement,AMoonfallWorldNPC* Maid){
 if(!HasAuthority()||!GetWorld()||!IsValid(Maid)||Maid->IsActorBeingDestroyed()
    ||Maid->GetWorld()!=GetWorld()||Maid->SettlementId!=Settlement
    ||Maid->SocialRole!=FName(TEXT("Maid"))||Maid->bAmbientVisitor||!Maid->bUsePersonalityRoutines)return false;
 auto* Incident=InnSpills.Find(Settlement);
 const double Now=GetWorld()->GetTimeSeconds();
 if(!Incident||!FMath::IsFinite(Now)||Incident->ExpiresAt<=Now)return false;
 const double DistanceSq=FVector::DistSquared2D(Maid->GetActorLocation(),Incident->Position);
 if(!FMath::IsFinite(DistanceSq)||FVector::DistSquared2D(Maid->AuthoredHomeLocation,Incident->Position)>FMath::Square(900.0)
    ||FMath::Abs(Maid->AuthoredHomeLocation.Z-Incident->Position.Z)>100.0)return false;
 if(Incident->Cleaner.IsValid()&&Incident->ClaimUntil>Now){
  if(Incident->Cleaner.Get()!=Maid)return false;
  // Only progress renews the lease; a blocked worker cannot monopolize cleanup.
  if(DistanceSq+FMath::Square(20.0)<Incident->BestDistanceSq){
   Incident->BestDistanceSq=DistanceSq;Incident->ClaimUntil=Now+24.0;
  }
  return true;
 }
 // Give another maid a fair opportunity after an expired assignment.
 if(Incident->Cleaner.IsValid()){
  Incident->StalledCleaner=Incident->Cleaner;
  Incident->StalledUntil=Now+16.0;
  Incident->Cleaner.Reset();Incident->CleaningStartedAt=-1.0;
 }
 if(Incident->StalledCleaner.Get()==Maid&&Incident->StalledUntil>Now)return false;
 Incident->Cleaner=Maid;Incident->BestDistanceSq=DistanceSq;Incident->ClaimUntil=Now+24.0;
 Incident->CleaningStartedAt=-1.0;
 return true;
}
bool AMoonfallUnrealGameMode::HasInnSpillClaim(FName Settlement,const AMoonfallWorldNPC* Maid) const{
 if(!GetWorld()||!IsValid(Maid)||Maid->IsActorBeingDestroyed())return false;
 const auto* Incident=InnSpills.Find(Settlement);
 const double Now=GetWorld()->GetTimeSeconds();
 return Incident&&FMath::IsFinite(Now)&&Incident->ExpiresAt>Now
     &&Incident->Cleaner.Get()==Maid&&Incident->ClaimUntil>Now;
}
void AMoonfallUnrealGameMode::ReleaseInnSpill(FName Settlement,const AMoonfallWorldNPC* Maid){
 if(auto* Incident=InnSpills.Find(Settlement))
  if(Incident->Cleaner.Get()==Maid){Incident->Cleaner.Reset();Incident->ClaimUntil=0.0;Incident->CleaningStartedAt=-1.0;}
}
bool AMoonfallUnrealGameMode::BeginInnSpillCleanup(FName Settlement,const AMoonfallWorldNPC* Maid){
 if(!HasAuthority()||!GetWorld()||!IsValid(Maid)||Maid->IsActorBeingDestroyed()
    ||Maid->GetWorld()!=GetWorld()||Maid->SettlementId!=Settlement
    ||Maid->SocialRole!=FName(TEXT("Maid"))||Maid->bAmbientVisitor)return false;
 auto* Incident=InnSpills.Find(Settlement);
 const double Now=GetWorld()->GetTimeSeconds();
 if(!Incident||!FMath::IsFinite(Now)||Incident->ExpiresAt<=Now
    ||Incident->Cleaner.Get()!=Maid||Incident->ClaimUntil<=Now)return false;
 if(FVector::DistSquared2D(Maid->GetActorLocation(),Incident->Position)>FMath::Square(150.0)
    ||FMath::Abs(Maid->GetActorLocation().Z-Incident->Position.Z)>100.0){
  Incident->CleaningStartedAt=-1.0;return false;
 }
 if(Incident->CleaningStartedAt<0.0){
  Incident->CleaningStartedAt=Now;
  Incident->ClaimUntil=Now+24.0;
 }
 return true;
}
bool AMoonfallUnrealGameMode::CleanInnSpill(FName Settlement,const AMoonfallWorldNPC* Maid){
 if(!HasAuthority()||!IsValid(Maid)||Maid->IsActorBeingDestroyed()||Maid->GetWorld()!=GetWorld()
    ||Maid->SettlementId!=Settlement||Maid->SocialRole!=FName(TEXT("Maid"))||Maid->bAmbientVisitor)return false;
 const auto* Claim=InnSpills.Find(Settlement);
 if(!Claim||Claim->Cleaner.Get()!=Maid||Claim->ClaimUntil<=GetWorld()->GetTimeSeconds())return false;
 if(Claim->CleaningStartedAt<0.0||GetWorld()->GetTimeSeconds()-Claim->CleaningStartedAt<(Claim->bDrink?8.0:12.0))return false;
 FVector Position;bool bDrink=false;
 if(!GetInnSpill(Settlement,Position,bDrink)
    ||FVector::DistSquared2D(Maid->GetActorLocation(),Position)>FMath::Square(150.0)
    ||FMath::Abs(Maid->GetActorLocation().Z-Position.Z)>100.0)return false;
 if(auto* Incident=InnSpills.Find(Settlement))
  if(auto* Visual=Incident->Visual.Get())Visual->DestroyComponent();
 return InnSpills.Remove(Settlement)>0;
}

void AMoonfallUnrealGameMode::PulseLivingWorld() {
 UWorld* World=GetWorld();
 if (!World) return;
 const float Now=World->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || Now<0.f) return;
 PruneInnSpills(Now);
 if(auto* SocialMemory=World->GetSubsystem<UMoonfallLivingWorldSubsystem>())SocialMemory->FlushSocialMemory();
 if (!LivingArena.IsValid()) {
  for (TActorIterator<AMoonfallArena> It(World); It; ++It) {
   if (IsValid(*It) && !(*It)->IsActorBeingDestroyed()) {
    LivingArena=*It; break;
   }
  }
 }
 if (!bLivingResidentCacheInitialized) {
  // One small setup scan for the permanent Firstlight/Crossroads residents.
  bLivingResidentCacheInitialized=true;
  int32 Scanned=0;
  for (TActorIterator<AMoonfallWorldNPC> It(World);
       It && Scanned<MoonfallLivingSimulation::ResidentRegistryBudget; ++It,++Scanned) {
   if (IsValid(*It) && !(*It)->IsActorBeingDestroyed() && !(*It)->bAmbientVisitor)
    RegisterLivingResident(*It);
  }
 }
 AMoonfallHeroPawn* Hero=Cast<AMoonfallHeroPawn>(
     UGameplayStatics::GetPlayerPawn(this,0));
 if (LivingArena.IsValid()){
  const double CelestialNow=IsValid(Hero)?Hero->GetCelestialClockSeconds():Now;
  LivingArena->UpdateRegionWeather(Now,CelestialNow);
  LivingArena->UpdateCelestialGlobalLighting(CelestialNow);
 }
 // Even if the player dies, disconnects, or has no valid pawn this pulse,
 // the director must retire old actors. Otherwise one invalid hero could
 // permanently occupy the one-event slot after SetLifeSpan(0.f).
 const bool bHeroActive=IsValid(Hero) && Hero->IsPlayerControlled()
     && !Hero->IsActorBeingDestroyed() && FMath::IsFinite(Hero->Health) && Hero->Health>0.f;
 const FVector HeroLocation=bHeroActive ? Hero->GetActorLocation() : FVector::ZeroVector;
 const bool bHeroReady=bHeroActive && !HeroLocation.ContainsNaN();
 const bool bCombatNearby=bHeroReady && Hero->IsRecentlyInCombatForAmbientAI();
 // Six small ledgers on the existing world pulse; no actor scans or save fields.
 if(bEnableReactiveRegionalDanger){
  const bool bCampaignReady=bHeroReady&&Hero->IsCompanionPartyRestoreReady();
  const int32 LocalRegion=bCampaignReady&&HeroLocation.Y<=-1800.f&&!Hero->IsNearStartingSanctuary()
      ?MoonfallLivingSimulation::RegionFromWorldX(HeroLocation.X):-1;
  const int32 RecordedGovernment=bCampaignReady&&MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
     static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))
     ?Hero->RecordedChronicleEnding:0;
  for(int32 Z=0;Z<DungeonZoneCount;++Z){
   RegionalPressure[Z]=MoonfallLivingSimulation::StepRegionalPressure(RegionalPressure[Z],
       bCombatNearby&&LocalRegion==Z);
   if(RecordedGovernment!=0){
    const int32 Works=Hero->RegionalDevelopmentRanks.IsValidIndex(Z)?Hero->RegionalDevelopmentRanks[Z]:0;
    RegionalPressure[Z]=MoonfallLivingSimulation::TerritorialRecovery(RegionalPressure[Z],RecordedGovernment,Z,
       Hero->RegionalTreatyMask,MoonfallMoney::DevelopmentWelfare(Works,RecordedGovernment),Hero->RegionalEscortRewardMask,
       bCombatNearby&&LocalRegion==Z);
   }
   if(bCampaignReady){
    int32 Victories=0;
    for(int32 D=0;D<DungeonsPerZone;++D)if(Hero->HasDefeatedDungeonBoss(Z,D))++Victories;
    RegionalBossVictories[Z]=Victories;
    RegionalPressure[Z]=MoonfallLivingSimulation::VictoryRecovery(RegionalPressure[Z],Victories,bCombatNearby&&LocalRegion==Z);
   }
  }
  bRegionalDangerReady=bCampaignReady;
 }else bRegionalDangerReady=false;
 // Retire old ambient actors on the existing four-second pulse, not via
 // a fixed SetLifeSpan that could destroy a conversation or active fight.
 if (AActor* Active=ActiveAmbientEncounter.Get()) {
  if (!IsValid(Active) || Active->IsActorBeingDestroyed()) {
   ActiveAmbientEncounter.Reset();
   ActiveAmbientExpiresAt=-1.f;
   ActiveSupplyRegion=INDEX_NONE;
   SupplyEscortOwner.Reset();
  } else {
   // Conversations and active nearby battles hold their event open.
   // A missing/dead hero cannot hold an expired event indefinitely.
   const bool bTalkingToVisitor=bHeroReady && Hero->bResidentContextOpen
       && Hero->FocusedResident.Get()==Active;
   const bool bNearbyMonsterBattle=bCombatNearby
       && Active->ActorHasTag(FName(TEXT("MoonfallAmbientEncounter")))
       && !Active->GetActorLocation().ContainsNaN()
       && FVector::DistSquared2D(HeroLocation,Active->GetActorLocation())
           < FMath::Square(1200.f);
   if(SupplyEscortOwner.IsValid()){
    const bool bNear=bHeroReady&&SupplyEscortOwner.Get()==Hero&&!Active->GetActorLocation().ContainsNaN()
      &&FVector::DistSquared2D(HeroLocation,Active->GetActorLocation())<=FMath::Square(350.f);
    if(bNear)SupplyEscortLastNearbyAt=Now;
    else if(!bHeroReady||SupplyEscortOwner.Get()!=Hero||Now-SupplyEscortLastNearbyAt>=20.f){
     SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;
    }
   }
   if(ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount&&bHeroReady
      &&!ActiveSupplyDestination.ContainsNaN()&&Now<ActiveAmbientExpiresAt){
    if(auto* Trader=Cast<AMoonfallWorldNPC>(Active)){
     const auto Weather=MoonfallLivingSimulation::WeatherFor(ActiveSupplyRegion,MoonfallLivingSimulation::Phase(Now,360.f));
     if(Trader->bAmbientVisitor&&MoonfallLivingSimulation::CanAdvanceCaravan(Weather,
        GetRegionalDanger(ActiveSupplyRegion),bTalkingToVisitor,bCombatNearby)
        &&FVector::DistSquared2D(HeroLocation,Trader->GetActorLocation())<FMath::Square(1500.f)){
      Trader->LivingIntent=TEXT("Delivering supplies");
      const FVector BeforeMove=Trader->GetActorLocation();
      const bool bArrived=Trader->AdvanceFollowerToward(ActiveSupplyDestination,Now,40.f,75.f);
      if(SupplyEscortOwner.Get()==Hero&&FVector::DistSquared2D(BeforeMove,Trader->GetActorLocation())>1.f){
       ++SupplyEscortTotalSteps;
       if(FVector::DistSquared2D(HeroLocation,Trader->GetActorLocation())<=FMath::Square(350.f))++SupplyEscortNearbySteps;
      }
      if(bArrived){
       RegionalPressure[ActiveSupplyRegion]=MoonfallLivingSimulation::DeliveredSupplyPressure(RegionalPressure[ActiveSupplyRegion]);
       const int32 DeliveredRegion=ActiveSupplyRegion;
       ActiveSupplyRegion=INDEX_NONE;
       const bool bEscortComplete=SupplyEscortOwner.Get()==Hero
         &&MoonfallLivingSimulation::EscortArrivalEligible(SupplyEscortNearbySteps,SupplyEscortTotalSteps)
         &&FVector::DistSquared2D(HeroLocation,Trader->GetActorLocation())<=FMath::Square(350.f);
       SupplyEscortOwner.Reset();
       const bool bPaid=bEscortComplete&&Hero->AwardSupplyEscortCoins(DeliveredRegion);
       if(bEscortComplete)RegionalPressure[DeliveredRegion]=MoonfallLivingSimulation::DeliveredSupplyPressure(RegionalPressure[DeliveredRegion]);
       Trader->LivingIntent=TEXT("Delivery complete");
       Trader->Greeting=FText::FromString(bPaid?TEXT("Escort complete. Your first delivery reward is 5 silver.")
         :bEscortComplete?TEXT("Escort complete. Your help has eased regional pressure.")
         :TEXT("The supplies have arrived safely. The province can breathe a little easier."));
      }
     }
    }
   }
   // Independent cosmetic travel leg, never an escort or delivery reward.
   if(bHeroReady&&Now<ActiveAmbientExpiresAt&&Active->ActorHasTag(FName(TEXT("MoonfallBardTravel")))
      &&!ActiveBardDestination.ContainsNaN()&&!Active->GetActorLocation().ContainsNaN()
      &&FVector::DistSquared2D(HeroLocation,Active->GetActorLocation())<FMath::Square(1500.f)){
    if(auto* Bard=Cast<AMoonfallWorldNPC>(Active)){
     const int32 BardRegion=MoonfallLivingSimulation::RegionFromWorldX(ActiveBardDestination.X);
     if(Bard->bAmbientVisitor&&BardRegion>=0&&BardRegion<DungeonZoneCount
         &&MoonfallLivingSimulation::RegionFromWorldX(Bard->GetActorLocation().X)==BardRegion){
      const auto Weather=MoonfallLivingSimulation::WeatherFor(BardRegion,MoonfallLivingSimulation::Phase(Now,360.f));
      if(MoonfallLivingSimulation::CanAdvanceCaravan(Weather,GetRegionalDanger(BardRegion),bTalkingToVisitor,bCombatNearby)){
       Bard->LivingIntent=TEXT("Traveling the road");
       if(Bard->AdvanceFollowerToward(ActiveBardDestination,Now,40.f,65.f)){
        Bard->Tags.Remove(FName(TEXT("MoonfallBardTravel")));
        if(!ActiveBardInn.IsNone()){
         ActiveBardVisitUntil=FMath::Min(Now+16.f,ActiveAmbientExpiresAt);
         Bard->LivingIntent=TEXT("Visiting the inn");
         Bard->Greeting=FText::FromString(TEXT("I have reached the inn. A short rest and a few stories before the next road."));
        }else Bard->LivingIntent=TEXT("Resting on the road");
       }
      }else if(!bTalkingToVisitor)Bard->LivingIntent=TEXT("Waiting for safe passage");
     }
    }
   }
   // The same transient bard can visit an inn, then return to the road.
   if(bHeroReady&&Now<ActiveAmbientExpiresAt&&!ActiveBardInn.IsNone()&&ActiveBardVisitUntil>=0.f
       &&Active->ActorHasTag(FName(TEXT("MoonfallTravelingBard")))){
    if(auto* Bard=Cast<AMoonfallWorldNPC>(Active)){
     const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(Bard->GetActorLocation().X);
     if(Region>=0&&Region<DungeonZoneCount&&!bTalkingToVisitor){
      const auto Weather=MoonfallLivingSimulation::WeatherFor(Region,MoonfallLivingSimulation::Phase(Now,360.f));
      const bool bSafe=MoonfallLivingSimulation::CanAdvanceCaravan(Weather,GetRegionalDanger(Region),false,bCombatNearby);
      if(!bSafe)Bard->LivingIntent=TEXT("Waiting for safe passage");
      else if(Now>=ActiveBardVisitUntil){
       ActiveBardInn=NAME_None;ActiveBardVisitUntil=-1.f;
       ActiveBardDestination=ActiveBardDeparture;
       Bard->Tags.AddUnique(FName(TEXT("MoonfallBardTravel")));
       Bard->LivingIntent=TEXT("Returning to the road");
      }else{
       const float Hour=FMath::Fmod(FMath::Fmod(Now,720.f)/30.f+6.f,24.f);
       const FTCHARToUTF8 StableInn(*ActiveBardInn.ToString());
       const auto Event=MoonfallInnkeeper::EventFor(Hour,MoonfallWorldPolicy::ResidentPersonalitySeed(StableInn.Get()),
          static_cast<unsigned>(FMath::FloorToInt64(Now/720.f)),true);
       Bard->LivingIntent=Event==MoonfallInnkeeper::CommunityEvent::MusicNight?TEXT("Sharing songs at the inn"):
          Event==MoonfallInnkeeper::CommunityEvent::StoryCircle?TEXT("Sharing stories at the inn"):TEXT("Resting at the inn");
      }
     }
    }
   }
   if(auto* Visitor=Cast<AMoonfallWorldNPC>(Active)){
    Visitor->AdvanceNutrition(Now,bTalkingToVisitor||bCombatNearby||ActiveSupplyRegion>=0||Active->ActorHasTag(FName(TEXT("MoonfallBardTravel")))||!ActiveBardInn.IsNone());
    if(!IsValid(Active)||Active->IsActorBeingDestroyed())return;
   }
   if (MoonfallLivingSimulation::ShouldRetireAmbient(
           Now,ActiveAmbientExpiresAt,bTalkingToVisitor,bNearbyMonsterBattle)) {
    Active->Destroy();
    ActiveAmbientEncounter.Reset();
    ActiveAmbientExpiresAt=-1.f;
    ActiveSupplyRegion=INDEX_NONE;
   SupplyEscortOwner.Reset();
   }
  }
 } else {
  ActiveAmbientExpiresAt=-1.f;
  ActiveSupplyRegion=INDEX_NONE;
   SupplyEscortOwner.Reset();
 }
 if(!LocalCompanion.IsValid()||!CompanionOwner.IsValid()
     ||(bHeroReady&&CompanionOwner.Get()!=Hero)){
  LocalCompanion.Reset();CompanionOwner.Reset();LocalCompanionStance=EMoonfallCompanionStance::Passive;LocalCompanionRole=EMoonfallCompanionRole::Balanced;LocalCompanionTraining=0;
 }
 if (!bHeroReady) return;
 if(LivingArena.IsValid())LivingArena->UpdateWaystationWelfare(Hero);
 // Reconcile saved resident deaths before social/companion processing.
 // Snapshot matching weak refs: Destroy unregisters and mutates LivingResidents.
 if(Hero->IsCompanionPartyRestoreReady()){
  TArray<TWeakObjectPtr<AMoonfallWorldNPC>,TInlineAllocator<8>> Retired;
  for(const auto& Ref:LivingResidents){
   if(Ref.IsValid()&&Hero->IsResidentDeathRecorded(Ref.Get()))Retired.Add(Ref);
  }
  for(const auto& Ref:Retired){
   if(Ref.IsValid())Ref->RestoreRecordedResidentDeath(Hero);
  }
 }
 ProcessResidentCrimeReport(Hero);
 TryRestoreCompanionParty(Hero);
 // Scan a bounded registry of <=80 weak refs, but run the expensive
 // weather / movement / danger routines for no more than 20 NPCs.
 // With <=20 nearby, all respond on every pulse instead of waiting for
 // their distant settlement's registry slots. Larger local crowds rotate.
 auto* Society=World->GetSubsystem<UMoonfallLivingWorldSubsystem>();
 // The resident selector guarantees no more than ResidentBudget updates.
 TArray<TWeakObjectPtr<AMoonfallWorldNPC>, TInlineAllocator<MoonfallLivingSimulation::ResidentBudget>> SocialCandidates;
 const int32 CombatPhase=MoonfallLivingSimulation::Phase(Now,20.f);
 const bool bNewCombatObservation=bCombatNearby && CombatPhase!=LastSocialCombatPhase;
 // Nearby combat is a non-crime danger observation, not proof of a crime.
 const FName CombatRumorId=bNewCombatObservation
     ? FName(*FString::Printf(TEXT("NearbyCombat_%d"),CombatPhase%1024)) : NAME_None;
 bool bPublishedCombat=false;
 bool bGuideBudgetUsed=false;
 bool bPursuitBudgetUsed=false;
 // Build one bounded per-settlement inn index from the existing weak registry.
 // Only the first valid authored inn per settlement is used; no world actor scan.
 TMap<FName,FVector> InnHomes;
 TMap<FName,TWeakObjectPtr<AMoonfallWorldNPC>> InnPantries;
 for(const auto& Ref:LivingResidents){
  auto* Inn=Ref.Get();
  if(!IsValid(Inn)||Inn->IsActorBeingDestroyed()||Inn->bResidentDefeated||Inn->bAmbientVisitor||!Inn->bUsePersonalityRoutines
     ||Inn->SettlementId.IsNone()||Inn->ResidentId.IsNone()||Inn->SocialRole!=FName(TEXT("Innkeeper"))
     ||Inn->AuthoredHomeLocation.ContainsNaN()||InnHomes.Contains(Inn->SettlementId))continue;
  InnHomes.Add(Inn->SettlementId,Inn->AuthoredHomeLocation);
  InnPantries.Add(Inn->SettlementId,Inn);
 }
 // Allocate distinct gathering stations in stable registry order, not rotating
 // update order. Excess visitors remain at home rather than crowding a station.
 TMap<FName,uint8> InnOccupiedStations;
 TMap<const AMoonfallWorldNPC*,FVector> InnStations;
 TMap<const AMoonfallWorldNPC*,MoonfallInnkeeper::PatronActivity> InnPlannedOrders;
 // One lead nomination per settlement, chosen during the existing station
 // allocation, not by a separate actor scan or a new performer spawn.
 TMap<FName,const AMoonfallWorldNPC*> InnEventLeads;
 TMap<FName,unsigned> InnEventLeadRanks;
 if(!bCombatNearby&&!Hero->bResidentContextOpen){
  static const FVector Stations[]={
   FVector(-300,-100,0),FVector(-100,-100,0),FVector(100,-100,0),FVector(300,-100,0),
   FVector(-300,-320,0),FVector(-100,-320,0),FVector(100,-320,0),FVector(300,-320,0)
  };
  // Give resident lodging guests first choice of stations.
  for(int32 Pass=0;Pass<2;++Pass){
  for(const auto& Ref:LivingResidents){
   const auto* Guest=Ref.Get();
   if(!IsValid(Guest)||Guest->IsActorBeingDestroyed()||Guest->bResidentDefeated||Guest->bAmbientVisitor||!Guest->bUsePersonalityRoutines
      ||Guest->ResidentId.IsNone()||Guest->AuthoredHomeLocation.ContainsNaN())continue;
   const FName Role=Guest->SocialRole;
   if((Role==FName(TEXT("Guest")))!=(Pass==0))continue;
   if(Role==FName(TEXT("Guest"))&&!Guest->bGuestRoomAssigned)continue;
   if(Role!=FName(TEXT("Guest"))&&Role!=FName(TEXT("Citizen"))&&Role!=FName(TEXT("Scholar"))
      &&Role!=FName(TEXT("Tinker"))&&Role!=FName(TEXT("Elder")))continue;
   const FVector* Inn=InnHomes.Find(Guest->SettlementId);
   if(!Inn||FMath::Abs(Inn->Z-Guest->AuthoredHomeLocation.Z)>50.f)continue;
    const float EventHour=FMath::Fmod(FMath::Fmod(FMath::Max(Now,0.f),720.f)/30.f+6.f,24.f);
    const unsigned EventPatronSeed=Role==FName(TEXT("Guest"))?static_cast<unsigned>(FMath::Max(0,FCString::Atoi(*Guest->ResidentId.ToString().Right(1))-1)):GetTypeHash(Guest->ResidentId);
    const auto ScheduledPatron=MoonfallInnkeeper::PatronFor(EventHour,EventPatronSeed,true,true);
   // Only active visitors occupy seats; residents at home do not reserve them.
   if(ScheduledPatron==MoonfallInnkeeper::PatronActivity::None)continue;
   auto VisitActivity=ScheduledPatron;
   if(ScheduledPatron==MoonfallInnkeeper::PatronActivity::Drink||ScheduledPatron==MoonfallInnkeeper::PatronActivity::Socialize){
    const FTCHARToUTF8 StableVisitor(*Guest->ResidentId.ToString());
    const auto VisitorSeed=MoonfallWorldPolicy::ResidentPersonalitySeed(StableVisitor.Get());
    const unsigned VisitDay=static_cast<unsigned>(FMath::FloorToInt64(FMath::Max(Now,0.f)/720.f));
    const auto EveningChoice=MoonfallWorldPolicy::DailyEveningChoice(VisitorSeed,VisitDay,ScheduledPatron==MoonfallInnkeeper::PatronActivity::Drink);
    if(EveningChoice==MoonfallWorldPolicy::EveningChoice::StayHome)continue;
    if(EveningChoice==MoonfallWorldPolicy::EveningChoice::Socialize)VisitActivity=MoonfallInnkeeper::PatronActivity::Socialize;
   }
   // A deferred order cannot reserve a station or delay personal nourishment.
   if((VisitActivity==MoonfallInnkeeper::PatronActivity::Meal||VisitActivity==MoonfallInnkeeper::PatronActivity::Drink)
       &&Guest->HasDeferredInnVisit(Now,VisitActivity==MoonfallInnkeeper::PatronActivity::Drink))continue;
   uint8& Occupied=InnOccupiedStations.FindOrAdd(Guest->SettlementId);
   const uint32 Start=GetTypeHash(Guest->ResidentId)%UE_ARRAY_COUNT(Stations);
   for(uint32 Attempt=0;Attempt<UE_ARRAY_COUNT(Stations);++Attempt){
    const uint32 Slot=(Start+Attempt)%UE_ARRAY_COUNT(Stations);
    const uint8 Bit=static_cast<uint8>(1u<<Slot);
    if(Occupied&Bit)continue;
    const FVector Target=*Inn+Stations[Slot];
    if(FVector::DistSquared2D(Target,Guest->AuthoredHomeLocation)>FMath::Square(900.0))continue;
    Occupied|=Bit;
    InnStations.Add(Guest,Target);
    InnPlannedOrders.Add(Guest,VisitActivity);
    if(ScheduledPatron==MoonfallInnkeeper::PatronActivity::Socialize||ScheduledPatron==MoonfallInnkeeper::PatronActivity::Drink){
     const FTCHARToUTF8 StableSettlement(*Guest->SettlementId.ToString());
     const unsigned Day=static_cast<unsigned>(FMath::FloorToInt64(FMath::Max(Now,0.f)/720.f));
     const auto Event=MoonfallInnkeeper::EventFor(EventHour,MoonfallWorldPolicy::ResidentPersonalitySeed(StableSettlement.Get()),Day,true);
     if(Event!=MoonfallInnkeeper::CommunityEvent::None){
      const FTCHARToUTF8 StableResident(*Guest->ResidentId.ToString());
      const auto Seed=MoonfallWorldPolicy::ResidentPersonalitySeed(StableResident.Get());
      if(!MoonfallWorldPolicy::EveningPerformerEligible(Seed,Day,ScheduledPatron==MoonfallInnkeeper::PatronActivity::Drink))break;
      const auto Interest=MoonfallWorldPolicy::InterestFor(Seed).Kind;
      const bool bMatching=(Event==MoonfallInnkeeper::CommunityEvent::MusicNight&&Interest==MoonfallWorldPolicy::Interest::Music)
          ||(Event==MoonfallInnkeeper::CommunityEvent::StoryCircle&&Interest==MoonfallWorldPolicy::Interest::Storytelling);
      const unsigned Rank=MoonfallInnkeeper::PerformerRank(bMatching,Seed,Day);
      if(!InnEventLeads.Contains(Guest->SettlementId)||Rank>InnEventLeadRanks.FindRef(Guest->SettlementId)){
       InnEventLeads.Add(Guest->SettlementId,Guest);
       InnEventLeadRanks.Add(Guest->SettlementId,Rank);
      }
     }
    }
    break;
   }
  }
  }
 }
 const int32 ResidentCountAtStart=LivingResidents.Num();
 const int32 ResidentCursorAtStart=ResidentCountAtStart>0
     ? MoonfallLivingSimulation::ResidentWindowIndex(NextResidentPulseIndex,0,ResidentCountAtStart) : 0;
 int32 BlockedPursuitIndex=INDEX_NONE;
 TWeakObjectPtr<AMoonfallWorldNPC> ConfrontedGuard;
 const bool bGuideSafe=!bCombatNearby&&!Hero->bInventoryOpen&&!Hero->bOptionsOpen
     &&!Hero->bAtlasOpen&&!Hero->bCharacterStatsOpen&&!Hero->bSpellBookOpen
     &&!Hero->bResidentContextOpen&&!Hero->bTalentWebOpen
     &&!Hero->bCharacterRacePageOpen&&!Hero->bCharacterRepPageOpen
     &&!Hero->bCharacterProfessionsPageOpen&&!Hero->bQuestLogOpen;
 NextResidentPulseIndex=MoonfallLivingSimulation::ProcessNearbyResidents(
     NextResidentPulseIndex,LivingResidents.Num(),
     [&](int Index) {
      AMoonfallWorldNPC* NPC=LivingResidents[Index].Get();
      if (!IsValid(NPC) || NPC->IsActorBeingDestroyed()) return false;
      const float DistSq=FVector::DistSquared2D(HeroLocation,NPC->GetActorLocation());
      return FMath::IsFinite(DistSq) && DistSq<=FMath::Square(1600.f);
     },
     [&](int Index) {
      AMoonfallWorldNPC* NPC=LivingResidents[Index].Get();
      if (!IsValid(NPC) || NPC->IsActorBeingDestroyed()) return;
      const float DistSq=FVector::DistSquared2D(HeroLocation,NPC->GetActorLocation());
      if (bCombatNearby && DistSq<FMath::Square(700.f)) {
       NPC->WitnessNearbyDanger(Now);
       if (Society && bNewCombatObservation && !NPC->ResidentId.IsNone())
        bPublishedCombat=Society->PublishObservation(NPC->ResidentId,CombatRumorId,HeroLocation,false,180.f)
            || bPublishedCombat;
      }
      const bool bTalking=Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC;
      const bool bRecruited=LocalCompanion.Get()==NPC&&IsLocalCompanionOwner(Hero);
      const auto PlannedOrder=InnPlannedOrders.FindRef(NPC);
      const auto* OrderPantry=InnPantries.FindRef(NPC->SettlementId).Get();
      const bool bInnReady=InnStations.Contains(NPC)&&IsValid(OrderPantry)&&!OrderPantry->IsActorBeingDestroyed()
          &&!OrderPantry->bResidentDefeated&&OrderPantry->GetInnPortions(Now)>0;
      NPC->AdvanceNutrition(Now,bTalking||bCombatNearby||bRecruited||ReturningCompanion.Get()==NPC||HasGuardPursuitEvidence(NPC),
          bInnReady&&PlannedOrder==MoonfallInnkeeper::PatronActivity::Meal,
          bInnReady&&PlannedOrder==MoonfallInnkeeper::PatronActivity::Drink);
      if(!IsValid(NPC)||NPC->IsActorBeingDestroyed())return;
      if(bRecruited||ReturningCompanion.Get()==NPC)return;
      const int32 Bond=NPC->GetBondWithHero(Hero);
      if(!bPursuitBudgetUsed&&!bTalking&&HasGuardPursuitEvidence(NPC)){
       if(TryAdvanceWantedGuard(NPC,Hero,bPursuitBudgetUsed)){
        if(NPC->LivingIntent==TEXT("Confronting Suspect"))ConfrontedGuard=NPC;
        return;
       }
       if(bPursuitBudgetUsed)BlockedPursuitIndex=Index;
       if(!IsValid(NPC)||NPC->IsActorBeingDestroyed())return;
      }
      const bool bStanceAllowsGuide=!LocalCompanion.IsValid()
          ||(bRecruited&&LocalCompanionStance==EMoonfallCompanionStance::Follow);
      const bool bHold=bRecruited&&LocalCompanionStance==EMoonfallCompanionStance::Hold
          &&bGuideSafe&&Bond>=60&&Hero->GetFactionReputation(NPC->FactionId)>=0
          &&FVector::DistSquared(HeroLocation,NPC->AuthoredHomeLocation)<=FMath::Square(450.0);
      const bool bGuide=!bGuideBudgetUsed&&bStanceAllowsGuide&&NPC->bAllowLocalScoutGuidance&&NPC->bUsePersonalityRoutines
          &&MoonfallLivingSimulation::RegionalAllowsSocial(NPC->GetLocalRegionalDanger())
          &&NPC->SocialRole==FName(TEXT("Scout"))
          &&MoonfallWorldPolicy::CanLocalGuide(Bond,Hero->GetFactionReputation(NPC->FactionId),
             FVector::DistSquared(HeroLocation,NPC->AuthoredHomeLocation),
             FVector::DistSquared(HeroLocation,NPC->GetActorLocation()),bGuideSafe,true);
      if(bGuide)bGuideBudgetUsed=true;
      NPC->RefreshLocalWelfare(Hero,Now);
      FVector InnPoint=FVector::ZeroVector;
      const FVector* GatheringPoint=nullptr;
      if(!bCombatNearby&&!Hero->bResidentContextOpen){
       if(const FVector* Station=InnStations.Find(NPC)){
        InnPoint=*Station;
        GatheringPoint=&InnPoint;
       }
      }
      NPC->AdvanceLivingRoutine(Now,HeroLocation,
          Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC,
          Bond,bGuide,bHold,GatheringPoint,InnEventLeads.FindRef(NPC->SettlementId)==NPC,
          InnPantries.FindRef(NPC->SettlementId).Get());
      // Existing focused conversation selection, no new target search or LOS trace.
      if(IsValid(NPC)&&!NPC->IsActorBeingDestroyed()&&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()
         &&Hero->bResidentContextOpen&&Hero->FocusedResident.Get()==NPC&&!bCombatNearby
         &&IsValid(NPC->CharacterRig)&&NPC->CharacterRig->AnimationState==EMoonfallAnimationState::Social)
       NPC->CharacterRig->SetSocialAttention(Hero,5.0);
      if (!bCombatNearby && !Hero->bResidentContextOpen && !bTalking && NPC->bUsePersonalityRoutines && !NPC->ResidentId.IsNone()
          && !NPC->SettlementId.IsNone()
          && MoonfallLivingSimulation::ReactionFor(MoonfallLivingSimulation::ERole::Citizen,
               Now-NPC->LastDangerAt)==MoonfallLivingSimulation::EAlertReaction::Normal
          && NPC->LivingIntent!=TEXT("Seeking Shelter") && NPC->LivingIntent!=TEXT("Resting")
          && NPC->LivingIntent!=TEXT("Resting in Lodging")
          && NPC->LivingIntent!=TEXT("Changing for Bed")
          && NPC->LivingIntent!=TEXT("Relaxing before Sleep")
          && NPC->LivingIntent!=TEXT("Checking In at Inn")
          && NPC->LivingIntent!=TEXT("Walking to Inn Reception")
          && NPC->LivingIntent!=TEXT("Approaching Inn Entrance")
          && NPC->LivingIntent!=TEXT("Resting at the Inn") && NPC->LivingIntent!=TEXT("Resting after Kitchen Shift")
          && NPC->LivingIntent!=TEXT("Resting after Housekeeping Shift")
          && NPC->LivingIntent!=TEXT("Sheltering Guests") && NPC->LivingIntent!=TEXT("Securing the Kitchen")
          && NPC->LivingIntent!=TEXT("Helping Guests Find Shelter")
          && NPC->LivingIntent!=TEXT("Staying Near Home") && NPC->LivingIntent!=TEXT("Meal Break") && NPC->LivingIntent!=TEXT("Drink Break")
          // Diners can exchange local small talk and urgent danger warnings.
          && NPC->LivingIntent!=TEXT("Visiting Inn") && NPC->LivingIntent!=TEXT("Returning from Inn")
          && MoonfallLivingSimulation::RegionalAllowsSocial(NPC->GetLocalRegionalDanger()))
       SocialCandidates.Add(NPC);
     });
 // A full registry pass normally returns to its starting cursor. Rotate
 // past a failed traced pursuit in that case so it cannot monopolize the
 // next pulse. Preserve the selector's normal continuation in crowded areas.
 if(BlockedPursuitIndex!=INDEX_NONE&&ResidentCountAtStart>0
    &&LivingResidents.Num()==ResidentCountAtStart&&NextResidentPulseIndex==ResidentCursorAtStart)
  NextResidentPulseIndex=MoonfallLivingSimulation::ResidentWindowIndex(BlockedPursuitIndex,1,ResidentCountAtStart);
 // Resolve at most one warned attack after iteration: damage callbacks can
 // destroy actors or replace the player, so do not continue this pulse after a strike.
 if(ResolveGuardConfrontation(Hero,ConfrontedGuard.Get()))return;
 if (bCombatNearby) TryLocalCompanionStrike(Hero,Now);
 if (bPublishedCombat) LastSocialCombatPhase=CombatPhase;
 if (!bCombatNearby && !Hero->bResidentContextOpen) ShareNearbyResidentRumor(TArrayView<const TWeakObjectPtr<AMoonfallWorldNPC>>(SocialCandidates.GetData(),SocialCandidates.Num()));
 // Event cooldowns and region eligibility are deterministic. We spawn at
 // most one short-lived ambient actor, never inside the starting sanctuary.
 if (Now<NextAmbientEncounterAt) return;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(HeroLocation.X);
 const bool bSafeZone=Hero->IsNearStartingSanctuary() ||
     HeroLocation.Y > -1800.f;
 const bool bNearRoad=FMath::Abs(HeroLocation.Y+2500.f)<260.f;
 // New encounters wait until gameplay is active, including stats/Spell Book,
 // and never surprise the player while fighting an existing enemy.
 const bool bModal=Hero->bInventoryOpen || Hero->bOptionsOpen ||
     Hero->bAtlasOpen || Hero->bCharacterStatsOpen ||
     Hero->bSpellBookOpen || Hero->bResidentContextOpen || Hero->bTalentWebOpen ||
     Hero->bCharacterRacePageOpen || Hero->bCharacterRepPageOpen ||
     Hero->bCharacterProfessionsPageOpen || Hero->bQuestLogOpen ||
     Hero->FocusedResident.IsValid() || bCombatNearby;
 if (!MoonfallLivingSimulation::MayEncounter(Region,bSafeZone,bNearRoad,
     bModal,ActiveAmbientEncounter.IsValid())) return;
 const int Phase=MoonfallLivingSimulation::Phase(Now,150.f);
 if (Phase==LastAmbientEventPhase) return;
 // Sparse road event placement uses one ground ray only when committing an
 // encounter. No per-frame traces, NPC crowds or persistent world-save data.
 // Prefer the direction the hero is traveling on the east/west road.
 // At region edges, choose the opposite side without crossing regions or
 // paying for multiple ground traces. No per-player saved travel state.
 const float CandidateOffset=MoonfallLivingSimulation::RoadEncounterOffset(
     HeroLocation.X,Hero->GetVelocity().X);
 if (CandidateOffset==0.f) return;
 const FVector Candidate(HeroLocation.X+CandidateOffset,-2500.f,HeroLocation.Z+600.f);
 if (MoonfallLivingSimulation::RegionFromWorldX(Candidate.X)!=Region) return;
 FCollisionQueryParams FloorQuery(SCENE_QUERY_STAT(MoonfallAmbientRoadGround),false);
 FloorQuery.AddIgnoredActor(Hero);
 FHitResult Ground;
 if (!World->LineTraceSingleByChannel(Ground,Candidate,
       Candidate-FVector(0.f,0.f,1400.f),ECC_Visibility,FloorQuery)
     || !Ground.bBlockingHit || Ground.ImpactNormal.Z<0.7f
     || !LivingArena.IsValid() || !IsValid(LivingArena->DungeonRoad)
     || Ground.GetComponent()!=LivingArena->DungeonRoad) return;
 const FVector SpawnPosition=Ground.ImpactPoint+FVector(0.f,0.f,85.f);
 if (SpawnPosition.ContainsNaN()) return;
 const FTransform SpawnTransform(FRotator::ZeroRotator,SpawnPosition);
 const auto CurrentWeather=MoonfallLivingSimulation::WeatherFor(
     Region,MoonfallLivingSimulation::Phase(Now,360.f));
 const auto PlannedEvent=MoonfallLivingSimulation::EncounterForWeather(
     Region,Phase,CurrentWeather);
 const int32 Danger=GetRegionalDanger(Region);
 const auto ReactiveEvent=Danger>=0?MoonfallLivingSimulation::ReactiveEncounter(
     PlannedEvent,CurrentWeather,Danger,RegionalBossVictories[Region]):PlannedEvent;
 const int32 Regime=MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
    static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))
    ?Hero->RecordedChronicleEnding:0;
 const auto RegimeEvent=MoonfallLivingSimulation::RegimeEncounter(ReactiveEvent,CurrentWeather,Danger,Regime);
 const int32 Neighbor=MoonfallLivingSimulation::BorderNeighbor(Region,CandidateOffset);
 const auto BaseRelation=MoonfallLivingSimulation::BorderRelation(Region,Neighbor,Regime,Danger,
    Neighbor>=0?GetRegionalDanger(Neighbor):-1);
 const auto Relation=MoonfallLivingSimulation::TreatyRelation(BaseRelation,Hero->RegionalTreatyMask,FMath::Min(Region,Neighbor));
 const auto DiplomaticEvent=MoonfallLivingSimulation::DiplomaticEncounter(RegimeEvent,CurrentWeather,Danger,Relation);
 const bool bTradePact=Regime!=0&&MoonfallLivingSimulation::TreatyComplete(Hero->RegionalTreatyMask,FMath::Min(Region,Neighbor));
 const auto SupplyEvent=MoonfallLivingSimulation::SupplyEncounter(DiplomaticEvent,CurrentWeather,Danger,Relation,bTradePact);
 const int32 Development=Hero->RegionalDevelopmentRanks.IsValidIndex(Region)?Hero->RegionalDevelopmentRanks[Region]:0;
 const auto Security=MoonfallLivingSimulation::RegionalSecurity(Regime,Region,Danger,Hero->RegionalTreatyMask,
    MoonfallMoney::DevelopmentWelfare(Development,Regime),Hero->RegionalEscortRewardMask);
 const auto Event=MoonfallLivingSimulation::SecurityEncounter(SupplyEvent,CurrentWeather,Security,bTradePact,Phase,
    PlannedEvent==MoonfallLivingSimulation::EEvent::Dispute);
 const auto Territory=MoonfallLivingSimulation::TerritoryControl(Regime,Region,Security,Hero->RegionalTreatyMask,
    MoonfallMoney::DevelopmentWelfare(Development,Regime),Hero->RegionalEscortRewardMask);
 const bool bTravelingBard=MoonfallLivingSimulation::MayTravelingBard(PlannedEvent,Event,CurrentWeather,Danger,bTradePact,Region,Phase);
 AActor* Spawned=nullptr;
 if (Event==MoonfallLivingSimulation::EEvent::Monster) {
  // A single short-lived, ordinary enemy; no divine IDs or special loot.
  AMoonfallEnemy* Enemy=World->SpawnActorDeferred<AMoonfallEnemy>(
    AMoonfallEnemy::StaticClass(),SpawnTransform,this,nullptr,
    ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
  if (IsValid(Enemy)) {
   Enemy->bBoss=false;
   Enemy->bElite=false;
   Enemy->Health=35.f;
   Enemy->AttackDamage=4.f;
   Enemy->Tags.AddUnique(FName(TEXT("MoonfallAmbientEncounter")));
   if(SupplyEvent!=Event)Enemy->Tags.AddUnique(FName(TEXT("MoonfallRegionalConflict")));
   Enemy->FinishSpawning(SpawnTransform);
   if (IsValid(Enemy) && !Enemy->IsActorBeingDestroyed()) {
    if (FMath::IsFinite(Enemy->Health) && Enemy->Health>0.f) Spawned=Enemy;
    else Enemy->Destroy();
   }
  }
 } else {
  // Deferred spawn sets bAmbientVisitor before BeginPlay, so a temporary
  // traveler never registers as a permanent world resident.
  AMoonfallWorldNPC* Visitor=World->SpawnActorDeferred<AMoonfallWorldNPC>(
      AMoonfallWorldNPC::StaticClass(),SpawnTransform,this,nullptr,
      ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
  if (IsValid(Visitor)) {
   Visitor->bAmbientVisitor=true;
   Visitor->ResidentId=NAME_None;
   Visitor->SettlementId=FName(TEXT("Roadside"));
   Visitor->FactionId=FName(TEXT("Wanderers"));
   const int32 DialogueVariant=MoonfallLivingSimulation::EncounterDialogueVariant(Region,Phase);
   static const TCHAR* const MerchantGreetings[3]={
    TEXT("I bring supplies and stories from the next province."),
    TEXT("Every province has its own craft. I keep an ear out for what travelers need."),
    TEXT("A long road teaches patience. I prefer a quiet crossing to a hurried one.")};
   static const TCHAR* const PatrolGreetings[3]={
    TEXT("We patrol these roads. Keep an eye on the shadows."),
    TEXT("We keep watch between settlements so travelers know where to turn."),
    TEXT("The boundary stones are our landmarks. A clear road is a good day's work.")};
   static const TCHAR* const WayfarerGreetings[3]={
    TEXT("I lost my caravan near the old boundary stones."),
    TEXT("I took the wrong turning. These roads are harder to read than I expected."),
    TEXT("I stopped to get my bearings. The next settlement cannot be far.")};
   static const TCHAR* const DisputeGreetings[3]={
    TEXT("Two caravans claim this road. Who can settle it?"),
    TEXT("Some travelers think the old road belongs to them alone."),
    TEXT("Everyone wants the shortest crossing, but nobody wants to give way.")};
   switch (Event) {
    case MoonfallLivingSimulation::EEvent::Merchant:
     Visitor->DisplayName=FText::FromString(bTradePact&&Danger>=0&&Danger<35&&!MoonfallLivingSimulation::Severe(CurrentWeather)?TEXT("Treaty Caravan Trader"):TEXT("Roadside Trader"));
     Visitor->SocialRole=FName(TEXT("Merchant"));
     Visitor->Greeting=FText::FromString(MerchantGreetings[DialogueVariant]);
     break;
    case MoonfallLivingSimulation::EEvent::Patrol:
     Visitor->DisplayName=FText::FromString(Territory.Defense>=65?TEXT("Regional Defense Patrol"):TEXT("Passing Patrol"));
     Visitor->SocialRole=FName(TEXT("Guard"));
     Visitor->Greeting=FText::FromString(PatrolGreetings[DialogueVariant]);
     if(Territory.Influence>=0&&!MoonfallLivingSimulation::Severe(CurrentWeather)){
      const FString Report=Territory.Influence<25?TEXT(" The settlements are contested; we are securing the roads."):
         Territory.Influence<60?TEXT(" Local authority is fragile; we are maintaining order."):TEXT(" Local administration is established and our roads are under watch.");
      Visitor->Greeting=FText::FromString(Visitor->Greeting.ToString()+Report);
     }
     break;
    case MoonfallLivingSimulation::EEvent::Rescue:
     Visitor->DisplayName=FText::FromString(TEXT("Stranded Wayfarer"));
     Visitor->SocialRole=FName(TEXT("Scout"));
     Visitor->Greeting=FText::FromString(WayfarerGreetings[DialogueVariant]);
     break;
    case MoonfallLivingSimulation::EEvent::Dispute:
     Visitor->DisplayName=FText::FromString(TEXT("Disputing Traveler"));
     Visitor->SocialRole=FName(TEXT("Citizen"));
     Visitor->Greeting=FText::FromString(DisputeGreetings[DialogueVariant]);
     break;
    default:break;
   }
   if(bTravelingBard){
    Visitor->DisplayName=FText::FromString(TEXT("Traveling Bard"));
    Visitor->SocialRole=FName(TEXT("Bard"));
    Visitor->Tags.AddUnique(FName(TEXT("MoonfallTravelingBard")));
    Visitor->LivingIntent=TEXT("Traveling the road");
    const char* Tradition=MoonfallInnkeeper::RegionalTradition(Region,
        DialogueVariant==1?MoonfallInnkeeper::CommunityEvent::StoryCircle:MoonfallInnkeeper::CommunityEvent::MusicNight);
    FString Greeting=TEXT("I travel these roads gathering songs and stories for the inns.");
    if(Tradition)Greeting+=FString::Printf(TEXT(" Here, the locals know %s."),UTF8_TO_TCHAR(Tradition));
    Visitor->Greeting=FText::FromString(Greeting);
   }
   // Each of the six lands has a distinct local history. This is
   // conversation flavour, not a fabricated quest or reputation reward.
   static const TCHAR* const RegionRumors[6] = {
    TEXT("Ashen Wilds: red dust hides ruined watchfires."),
    TEXT("Moonveil Forest: old trees mark paths no map remembers."),
    TEXT("Hollow Depths: the earth echoes beneath abandoned roads."),
    TEXT("Iron Foundry: broken furnaces glow beyond the ridge."),
    TEXT("Frostbound Reach: ice seals the passes at dusk."),
    TEXT("Eclipse Wastes: even the moonlight seems to falter.")
   };
   if (Region>=0 && Region<6) {
    FString Story=Visitor->Greeting.ToString()+TEXT(" ")+RegionRumors[Region];
    if (MoonfallLivingSimulation::Severe(CurrentWeather))
     Story+=TEXT(" The weather has made travel dangerous.");
    if(Danger>=65&&Event==MoonfallLivingSimulation::EEvent::Patrol)
     Story+=TEXT(" Recent fighting has put this province on alert.");
    else if(Danger>=0&&Danger<35&&RegionalBossVictories[Region]==DungeonsPerZone)
     Story+=TEXT(" With the dungeon bosses defeated, the roads are quieter.");
    if(!MoonfallLivingSimulation::Severe(CurrentWeather)&&Danger>=0&&Danger<35){
     using EDiplomacy=MoonfallLivingSimulation::EDiplomacy;
     if(Relation==EDiplomacy::Allied)Story+=TEXT(" The neighboring council honors our road pact.");
     else if(Relation==EDiplomacy::Supervised)Story+=TEXT(" The overseers supervise agreements across this border.");
     else if(Relation==EDiplomacy::Independent)Story+=TEXT(" Each council keeps its own trade agreements.");
     else if(Relation==EDiplomacy::Strained)Story+=TEXT(" Negotiations with the neighboring province are strained.");
     else if(Relation==EDiplomacy::Rival)Story+=TEXT(" The neighboring province contests our road agreements.");
     else if(Relation==EDiplomacy::Accord)Story+=TEXT(" Both delegates signed an accord to ease tensions.");
     if(Event==MoonfallLivingSimulation::EEvent::Merchant&&bTradePact)
      Story+=TEXT(" The signed trade pact keeps supplies moving.");
    }
    Visitor->Greeting=FText::FromString(Story);
   }
   Visitor->FinishSpawning(SpawnTransform);
   if (IsValid(Visitor) && !Visitor->IsActorBeingDestroyed())
    Spawned=Visitor;
  }
 }
 if (!IsValid(Spawned)) return;
 if (Spawned->IsActorBeingDestroyed()) return;
 // The director owns this one event until its expiry. Waiting on a real
 // conversation or current monster battle never introduces a second event.
 Spawned->SetLifeSpan(0.f);
 ActiveAmbientEncounter=Spawned;
 ActiveSupplyRegion=INDEX_NONE;
 ActiveSupplyDestination=FVector::ZeroVector;
 ActiveSupplyInitialDistance=0.f;SupplyEscortLastNearbyAt=-1.f;
 ActiveBardDestination=FVector::ZeroVector;
 ActiveBardInn=NAME_None;ActiveBardDeparture=SpawnPosition;ActiveBardVisitUntil=-1.f;
 SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;
 if(bTravelingBard){
  const float DestinationX=MoonfallLivingSimulation::CaravanDestinationX(SpawnPosition.X,Region,CandidateOffset);
  // Choose a nearby inn apron from the already bounded settlement index.
  // Keep the target away from the keeper and the existing eight seats.
  double BestInnDistance=FMath::Square(800.0)+1.0;
  for(const auto& Inn:InnHomes){
   const FVector Target=Inn.Value+FVector(0,-200,0);
   const double Dist=FVector::DistSquared2D(SpawnPosition,Target);
   if(!Target.ContainsNaN()&&MoonfallInnkeeper::CanVisitInn(Dist,
       MoonfallLivingSimulation::RegionFromWorldX(Target.X)==Region,
       FMath::Abs(Target.Z-SpawnPosition.Z)<=50.0)
       &&(Dist<BestInnDistance||(Dist==BestInnDistance&&Inn.Key.LexicalLess(ActiveBardInn)))){
    BestInnDistance=Dist;ActiveBardDestination=Target;ActiveBardInn=Inn.Key;
   }
  }
  if(!ActiveBardInn.IsNone()){
   Spawned->Tags.AddUnique(FName(TEXT("MoonfallBardTravel")));
  }else if(FMath::Abs(DestinationX-SpawnPosition.X)>40.f){
   ActiveBardDestination=FVector(DestinationX,SpawnPosition.Y,SpawnPosition.Z);
   Spawned->Tags.AddUnique(FName(TEXT("MoonfallBardTravel")));
  }
 }
 if(Event==MoonfallLivingSimulation::EEvent::Merchant&&bTradePact&&
    MoonfallLivingSimulation::CanAdvanceCaravan(CurrentWeather,Danger,false,false)){
  const float DestinationX=MoonfallLivingSimulation::CaravanDestinationX(SpawnPosition.X,Region,CandidateOffset);
  if(FMath::Abs(DestinationX-SpawnPosition.X)>40.f){
   ActiveSupplyRegion=Region;
   ActiveSupplyDestination=FVector(DestinationX,SpawnPosition.Y,SpawnPosition.Z);
   ActiveSupplyInitialDistance=FMath::Abs(DestinationX-SpawnPosition.X);
  }
 }
 ActiveAmbientExpiresAt=Now+100.f;
 LastAmbientEventPhase=Phase;
 NextAmbientEncounterAt=Now+150.f;
}
void AMoonfallUnrealGameMode::SetDungeonSlotReady(int32 Slot, bool bReady)
{
 if (!ReadyDungeonSlots.IsValidIndex(Slot)) return;
 const bool bWasReady = ReadyDungeonSlots[Slot] != 0;
 if (bWasReady == bReady) return;
 ReadyDungeonSlots[Slot] = bReady ? 1 : 0;
 ReadyDungeonCount = MoonfallDungeonStartup::ReadyCount(ReadyDungeonCount, bWasReady, bReady);
}

void AMoonfallUnrealGameMode::AuditLiveDungeonSlots(bool bQueueMissing)
{
 if (!GetWorld()) return;
 TArray<uint8> LiveSlots;
 LiveSlots.SetNumZeroed(TotalDungeons);
 for (TActorIterator<AMoonfallDungeonLayout> It(GetWorld()); It; ++It) {
  if (!IsValid(*It) || It->IsActorBeingDestroyed()) continue;
  if (It->ZoneIndex < 0 || It->ZoneIndex >= DungeonZoneCount
      || It->DungeonIndex < 0 || It->DungeonIndex >= DungeonsPerZone) continue;
  LiveSlots[It->ZoneIndex * DungeonsPerZone + It->DungeonIndex] = 1;
 }
 ReadyDungeonSlots = MoveTemp(LiveSlots);
 ReadyDungeonCount = 0;
 for (int32 Slot = 0; Slot < TotalDungeons; ++Slot) {
  if (ReadyDungeonSlots[Slot]) ++ReadyDungeonCount;
  else if (bQueueMissing) FailedDungeonSlots.AddUnique(Slot);
 }
}

void AMoonfallUnrealGameMode::SpawnDungeonBatch()
{
 if (!GetWorld() || IsActorBeingDestroyed() || bDungeonStartupNotified || bDungeonStartupStopped) return;
 // Always allow one slot per pulse to guarantee progress on slower PCs.
 // This is a cooperative time budget, not a hard limit on one actor's cost.
 static_assert(TotalDungeons == MoonfallDungeonStartup::MaxSlots, "Startup policy slot count mismatch");
 constexpr int32 MaxLayoutsPerBatch = 8;
 static_assert(MaxLayoutsPerBatch == MoonfallDungeonStartup::MaxBatch, "Startup batch limit mismatch");
 const int32 BatchLimit = MoonfallDungeonStartup::ClampBatch(DungeonLayoutsPerBatch);
 const double BudgetMs = MoonfallDungeonStartup::ClampBudget(DungeonBatchBudgetMs);
 const double StartedAt = FPlatformTime::Seconds();
 int32 Processed = 0;
 // Retry each failed primary slot once, on a later timer pass.
 const bool bRetryPass = NextDungeonSlot >= TotalDungeons;
 while (!bDungeonStartupStopped && GetWorld() && Processed < BatchLimit &&
     (bRetryPass ? NextFailedDungeonRetry < FailedDungeonSlots.Num() : NextDungeonSlot < TotalDungeons)) {
  if (Processed > 0) {
   const double ElapsedMs = (FPlatformTime::Seconds() - StartedAt) * 1000.0;
   if (!MoonfallDungeonStartup::CanProcess(Processed, BatchLimit, ElapsedMs, BudgetMs)) break;
  }
  const int32 Slot = bRetryPass ? FailedDungeonSlots[NextFailedDungeonRetry++] : NextDungeonSlot++;
  if (Slot < 0 || Slot >= TotalDungeons) break;
  ++Processed;
  const int32 Zone = Slot / DungeonsPerZone;
  const int32 DungeonIndex = Slot % DungeonsPerZone;
  // A streamed/authored layout may arrive or vanish after the initial scan.
  // Recheck both primary and retry attempts before generating geometry.
  bool bExisting = false;
  for (TActorIterator<AMoonfallDungeonLayout> It(GetWorld()); It; ++It) {
   if (IsValid(*It) && !It->IsActorBeingDestroyed()
       && It->ZoneIndex == Zone && It->DungeonIndex == DungeonIndex) {
    bExisting = true;
    break;
   }
  }
  if (bExisting) {
   SetDungeonSlotReady(Slot, true);
   continue;
  }
  SetDungeonSlotReady(Slot, false);
  FTransform DungeonTransform;
  if (!GetDungeonEntranceTransform(Zone, DungeonIndex, DungeonTransform)
      || DungeonTransform.ContainsNaN()) {
   if (MoonfallDungeonStartup::CanQueueRetry(Slot, bRetryPass)) FailedDungeonSlots.AddUnique(Slot);
   continue;
  }
  AMoonfallDungeonLayout* Layout = GetWorld()->SpawnActorDeferred<AMoonfallDungeonLayout>(
    AMoonfallDungeonLayout::StaticClass(), DungeonTransform, nullptr, nullptr,
    ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
  if (!IsValid(Layout) || Layout->IsActorBeingDestroyed()) {
   if (MoonfallDungeonStartup::CanQueueRetry(Slot, bRetryPass)) FailedDungeonSlots.AddUnique(Slot);
   continue;
  }
  // Deferred creation may itself run callbacks before FinishSpawning.
  if (bDungeonStartupStopped || !GetWorld() || IsActorBeingDestroyed()) {
   if (IsValid(Layout) && !Layout->IsActorBeingDestroyed()) Layout->Destroy();
   return;
  }
  Layout->ZoneIndex = Zone;
  Layout->DungeonIndex = DungeonIndex;
  Layout->bRandomizeChambers = true;
  Layout->FinishSpawning(DungeonTransform);
  // Blueprint initialization can synchronously tear down this world.
  if (bDungeonStartupStopped || !GetWorld()) return;
  // Construction scripts can change the requested slot. Reject only our
  // newly generated actor, never an authored layout owned by the map.
  if (IsValid(Layout) && !Layout->IsActorBeingDestroyed()) {
   if (Layout->ZoneIndex == Zone && Layout->DungeonIndex == DungeonIndex) {
    SetDungeonSlotReady(Slot, true);
    continue;
   }
   Layout->Destroy();
   if (bDungeonStartupStopped || !GetWorld()) return;
  }
  if (MoonfallDungeonStartup::CanQueueRetry(Slot, bRetryPass)) FailedDungeonSlots.AddUnique(Slot);
 }
 if (bDungeonStartupStopped || !GetWorld()) return;
 // Reuse a fresh audit within this synchronous tail: no spawning or
 // external callback occurs between these completion checks.
 bool bAuditedThisBatch = false;
 if (NextDungeonSlot >= TotalDungeons && !bDungeonStartupAuditComplete) {
  bDungeonStartupAuditComplete = true;
  AuditLiveDungeonSlots(true);
  bAuditedThisBatch = true;
 }
 // If a previously successful slot disappears during retries, offer it the
 // same single recovery opportunity. AddUnique retains consumed slots, so
 // no slot can be attempted a third time and this audit runs at most once.
 if (NextDungeonSlot >= TotalDungeons && NextFailedDungeonRetry >= FailedDungeonSlots.Num()
     && !bDungeonRecoveryAuditComplete) {
  bDungeonRecoveryAuditComplete = true;
  if (!bAuditedThisBatch) {
   AuditLiveDungeonSlots(true);
   bAuditedThisBatch = true;
  }
 }
 if (NextDungeonSlot >= TotalDungeons && NextFailedDungeonRetry >= FailedDungeonSlots.Num()) {
  // Recount distinct live slots after the bounded retry phase. Do not
  // claim a destroyed or duplicate actor as a completed dungeon.
  if (!bAuditedThisBatch) AuditLiveDungeonSlots(false);
  bDungeonStartupNotified = true;
  GetWorldTimerManager().ClearTimer(DungeonSpawnTimer);
  if (ReadyDungeonCount != TotalDungeons)
   UE_LOG(LogTemp, Warning, TEXT("Moonfall dungeon world: only %d/%d layouts ready"),
     ReadyDungeonCount, TotalDungeons);
  OnDungeonWorldReady(ReadyDungeonCount);
  return;
 }
 // A one-shot timer is rearmed only after work finishes. A frame hitch
 // cannot replay multiple missed startup intervals in the same frame.
 if (!bDungeonStartupNotified && !bDungeonStartupStopped && GetWorld())
  GetWorldTimerManager().SetTimer(DungeonSpawnTimer, this,
    &AMoonfallUnrealGameMode::SpawnDungeonBatch, 0.1f, false);
}
