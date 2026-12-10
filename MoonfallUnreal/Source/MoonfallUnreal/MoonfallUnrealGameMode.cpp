#include "MoonfallUnrealGameMode.h"
#include "MoonfallResidentNames.h"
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
#include "MoonfallChampionLegacy.h"
#include "MoonfallSanctuarySeal.h"
#include "MoonfallRoadEncounterPolicy.h"
#include "MoonfallSupplyEscortPolicy.h"
#include "MoonfallLivingWorldSubsystem.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallSocialContactPolicy.h"
#include "MoonfallChronicle.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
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

void AMoonfallUnrealGameMode::NotifySupplyCaravanHit(const AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Trader){
 // Called only after a confirmed resident hit (and successful lethal save).
 if(!HasAuthority()||!GetWorld()||!IsValid(Hero)||!IsValid(Trader)
    ||Hero->GetWorld()!=GetWorld()||Trader->GetWorld()!=GetWorld()
    ||ActiveAmbientEncounter.Get()!=Trader||!Trader->bAmbientVisitor||!Trader->bSupplyCaravan
    ||Trader->bCaravanRaided)return;
 Trader->bCaravanRaided=true;
 if(ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount){
  RegionalPressure[ActiveSupplyRegion]=MoonfallLivingSimulation::ClampPressure(RegionalPressure[ActiveSupplyRegion]+4);
  RegionalTradeStrain[ActiveSupplyRegion]=MoonfallLivingSimulation::TradeStrainAfterRaid(RegionalTradeStrain[ActiveSupplyRegion]);
 }
 ActiveSupplyRegion=INDEX_NONE;bActiveSupplyRelief=false;ActiveSupplyDestination=FVector::ZeroVector;ActiveSupplyVerifiedPosition=FVector::ZeroVector;ActiveSupplyInitialDistance=0.f;ActiveSupplyStalls=0;
 SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;SupplyEscortLastNearbyAt=-1.f;
 Trader->LivingIntent=TEXT("Caravan attacked");
}
void AMoonfallUnrealGameMode::ResolveFailedSupplyRoute(){
 // The region is the pending-delivery token. Consume it first so an
 // expired or externally removed actor cannot charge the market twice.
 const int32 FailedRegion=ActiveSupplyRegion;
 const bool bRelief=bActiveSupplyRelief;
 ActiveSupplyRegion=INDEX_NONE;
 bActiveSupplyRelief=false;
 if(FailedRegion>=0&&FailedRegion<DungeonZoneCount)
  RegionalTradeStrain[FailedRegion]=MoonfallLivingSimulation::TradeStrainAfterFailure(RegionalTradeStrain[FailedRegion],bRelief);
 ActiveSupplyDestination=FVector::ZeroVector;ActiveSupplyVerifiedPosition=FVector::ZeroVector;ActiveSupplyInitialDistance=0.f;ActiveSupplyStalls=0;
 SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;SupplyEscortLastNearbyAt=-1.f;
}
bool AMoonfallUnrealGameMode::CanOfferSupplyEscort(const AMoonfallWorldNPC* Trader) const {
 return IsValid(Trader)&&!Trader->IsActorBeingDestroyed()&&Trader->bAmbientVisitor&&Trader->bSupplyCaravan&&!Trader->bCaravanRaided
   &&ActiveAmbientEncounter.Get()==Trader&&Trader->GetWorld()==GetWorld()
   &&ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount&&GetWorld()
   &&!SupplyEscortOwner.IsValid()&&!ActiveSupplyDestination.ContainsNaN()
   &&!Trader->GetActorLocation().ContainsNaN()&&!ActiveSupplyVerifiedPosition.ContainsNaN()
   &&MoonfallSupplyEscort::ContinuousPosition(FVector::DistSquared2D(Trader->GetActorLocation(),ActiveSupplyVerifiedPosition),
      Trader->GetActorLocation().Z-ActiveSupplyVerifiedPosition.Z)
   &&MoonfallSupplyEscort::FeasibleOffer(GetWorld()->GetTimeSeconds(),ActiveAmbientExpiresAt,
      FVector::Dist2D(Trader->GetActorLocation(),ActiveSupplyDestination));
}
bool AMoonfallUnrealGameMode::IsSupplyEscortActive(const AMoonfallWorldNPC* Trader) const {
 return IsValid(Trader)&&!Trader->IsActorBeingDestroyed()&&Trader->bSupplyCaravan&&!Trader->bCaravanRaided
   &&ActiveAmbientEncounter.Get()==Trader&&Trader->GetWorld()==GetWorld()
   &&ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount&&SupplyEscortOwner.IsValid()
   &&GetWorld()&&MoonfallSupplyEscort::Live(GetWorld()->GetTimeSeconds(),ActiveAmbientExpiresAt);
}
bool AMoonfallUnrealGameMode::AcceptSupplyEscort(AMoonfallHeroPawn* Hero,AMoonfallWorldNPC* Trader){
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!IsValid(Hero)||Hero->GetWorld()!=GetWorld()
    ||Hero!=UGameplayStatics::GetPlayerPawn(this,0)||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||Hero->IsRecentlyInCombatForAmbientAI()||!CanOfferSupplyEscort(Trader)||!Trader->CanHeroInteract(Hero)
    ||!Hero->IsCompanionPartyRestoreReady()
    ||!MoonfallSupplyEscort::Nearby(FVector::DistSquared2D(Hero->GetActorLocation(),Trader->GetActorLocation()),
       Hero->GetActorLocation().Z-Trader->GetActorLocation().Z))return false;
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
  if(Visitor->bSupplyCaravan&&Visitor->bCaravanRaided)return FString();
  const auto* World=GetWorld();
  const double Now=World?World->GetTimeSeconds():-1.0;
  if(ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount
     &&!ActiveSupplyDestination.ContainsNaN()&&MoonfallSupplyEscort::Live(Now,ActiveAmbientExpiresAt)){
   const int32 Progress=MoonfallSupplyEscort::Progress(ActiveSupplyInitialDistance,
      FVector::Dist2D(Active->GetActorLocation(),ActiveSupplyDestination));
   const auto Weather=MoonfallLivingSimulation::WeatherFor(ActiveSupplyRegion,MoonfallLivingSimulation::Phase(Now,360.f));
   const int Danger=GetRegionalDanger(ActiveSupplyRegion);
   const TCHAR* Hold=MoonfallLivingSimulation::Severe(Weather)?TEXT("WEATHER HOLD"):
      Danger<0?TEXT("ROUTE UNAVAILABLE"):Danger>=65?TEXT("DANGER HOLD"):
      Visitor->LivingIntent==TEXT("Sheltering from combat")?TEXT("COMBAT HOLD"):
      Visitor->LivingIntent==TEXT("Speaking with traveler")?TEXT("CONVERSATION HOLD"):
      Visitor->LivingIntent==TEXT("Road obstructed")?TEXT("ROAD OBSTRUCTED"):nullptr;
   const bool bRelief=Visitor->ActorHasTag(FName(TEXT("MoonfallReliefCaravan")));
   const TCHAR* EscortLabel=bRelief?TEXT("RELIEF ESCORT"):TEXT("SUPPLY ESCORT");
   const TCHAR* DeliveryLabel=bRelief?TEXT("RELIEF DELIVERY"):TEXT("SUPPLY DELIVERY");
   if(SupplyEscortOwner.IsValid()){
    const bool bNear=MoonfallSupplyEscort::Nearby(FVector::DistSquared2D(HeroLocation,Active->GetActorLocation()),
        HeroLocation.Z-Active->GetActorLocation().Z);
    if(!bNear)return FString::Printf(TEXT("%s %d%% | RETURN %ds"),EscortLabel,Progress,
        MoonfallSupplyEscort::ReturnSeconds(Now,SupplyEscortLastNearbyAt));
    return FString::Printf(TEXT("%s %d%% | %ds | %s"),EscortLabel,Progress,
        MoonfallSupplyEscort::DeliverySeconds(Now,ActiveAmbientExpiresAt),Hold?Hold:TEXT("STAY NEAR"));
   }
   return FString::Printf(TEXT("%s %d%% | %s"),DeliveryLabel,Progress,
       Hold?Hold:CanOfferSupplyEscort(Visitor)?TEXT("APPROACH TO TALK"):TEXT("IN TRANSIT"));
  }
  return FString::Printf(TEXT("ROAD EVENT: %s | APPROACH TO TALK"),
      *Visitor->DisplayName.ToString());
 }
 if (Active->ActorHasTag(FName(TEXT("MoonfallLunarChampion"))))
  return TEXT("ROAD EVENT: LUNAR CHAMPION | FIGHT OR LEAVE");
 if (Active->ActorHasTag(FName(TEXT("MoonfallLunarIncursion"))))
  return TEXT("LUNAR INCURSION | DEFEAT THE RIFT GUARDIAN");
 if (Active->ActorHasTag(FName(TEXT("MoonfallLunarCorrupted"))))
  return TEXT("ROAD EVENT: LUNAR HUNTER | DODGE OR LEAVE");
 if (Active->ActorHasTag(FName(TEXT("MoonfallRegionalConflict"))))
  return TEXT("REGIONAL CONFLICT | HOSTILE ROAD ENCOUNTER");
 if (Active->ActorHasTag(FName(TEXT("MoonfallNocturnalRoadHunter"))))
  return TEXT("ROAD EVENT: NIGHT HUNTER | DODGE OR LEAVE");
 if (Active->ActorHasTag(FName(TEXT("MoonfallAmbientEncounter"))))
  return TEXT("ROAD EVENT: HOSTILE CREATURE | DODGE OR LEAVE");
 return FString();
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
 if (!World || World->IsPaused() || Candidates.Num()<2) return;
 const double ContactNow=World->GetTimeSeconds();
 if(!FMath::IsFinite(ContactNow)||ContactNow<0.0)return;
 const auto Eligible=[World](const AMoonfallWorldNPC* Resident){
  return IsValid(Resident)&&!Resident->IsActorBeingDestroyed()&&Resident->GetWorld()==World&&!World->IsPaused()&&!Resident->bAmbientVisitor
      &&!Resident->bCompanionDowned&&Resident->bUsePersonalityRoutines
      &&FMath::IsFinite(Resident->GetResidentCombatHealth())&&Resident->GetResidentCombatHealth()>0.f
      &&Resident->AllowsAmbientRoutineContact()
      &&!Resident->ResidentId.IsNone()&&!Resident->SettlementId.IsNone();
 };
 auto* Society=World->GetSubsystem<UMoonfallLivingWorldSubsystem>();
 if (!Society) return;
 // At most one speaker and one line trace per four-second world pulse.
 const int32 SpeakerIndex=MoonfallSocialContact::SpeakerIndex(SocialSpeakerCursor,Candidates.Num());
 const bool bPriorityTurn=MoonfallSocialContact::PriorityPulse(SocialPulsePhase);
 SocialPulsePhase=MoonfallSocialContact::NextPulse(SocialPulsePhase);
 AMoonfallWorldNPC* Speaker=nullptr;
 // Reserve three of four pulses for ordinary rotation. On a priority
 // pulse inspect at most four residents, not every possible speaker pair.
 int32 BestWarningPriority=0;
 if(bPriorityTurn){
  for(int32 Offset=0;Offset<FMath::Min(4,Candidates.Num());++Offset){
   auto* Candidate=Candidates[(SpeakerIndex+Offset)%Candidates.Num()].Get();
   if(!Eligible(Candidate)||Candidate->GetActorLocation().ContainsNaN())continue;
   if(MoonfallSocialContact::DeferPriorityWarning(ContactNow,Candidate->LastUnroutableWarningAt))continue;
   int32 WarningPriority=0;
   if(Society->HasPriorityWarning(Candidate->ResidentId,&WarningPriority)
      &&WarningPriority>BestWarningPriority){
    Speaker=Candidate;BestWarningPriority=WarningPriority;
   }
  }
 }
 // When there is no urgent messenger, advance from the next ordinary
 // resident. Skip at most four unavailable speakers without extra traces.
 if(BestWarningPriority==0){
  SocialSpeakerCursor=MoonfallSocialContact::NextSpeaker(SpeakerIndex,Candidates.Num());
  for(int32 Offset=0;Offset<FMath::Min(4,Candidates.Num());++Offset){
   const int32 Index=(SpeakerIndex+Offset)%Candidates.Num();
   auto* Ordinary=Candidates[Index].Get();
   if(!Eligible(Ordinary)||Ordinary->GetActorLocation().ContainsNaN())continue;
   Speaker=Ordinary;
   SocialSpeakerCursor=MoonfallSocialContact::NextSpeaker(Index,Candidates.Num());
   break;
  }
 }
 if (!Eligible(Speaker)) return;
 const FVector SpeakerLocation=Speaker->GetActorLocation();
 if (SpeakerLocation.ContainsNaN()) return;
 AMoonfallWorldNPC* Listener=nullptr;
 double BestDistance=FMath::Square(300.0);
 int32 BestTier=-1;
 int32 BestPriority=0, BestSpeakerTrust=0, BestListenerTrust=0;
 const double SocialNow=World->GetTimeSeconds();
 const auto BanterElapsed=[&](const AMoonfallWorldNPC* Resident){
  return Resident->LastAmbientBanterAt<0.0?30.0:SocialNow-Resident->LastAmbientBanterAt;
 };
 for (int32 I=0; I<Candidates.Num(); ++I) {
  auto* Other=Candidates[I].Get();
  if (!Eligible(Other) || Other==Speaker || Other->ResidentId==Speaker->ResidentId) continue;
  const FVector OtherLocation=Other->GetActorLocation();
  if(OtherLocation.ContainsNaN())continue;
  bool bRecentlyBlocked=false;
  for(const auto& Entry:Speaker->ObstructedContacts){
   if(MoonfallSocialContact::BlockedRecently(Entry.Listener==Other->ResidentId,
      ContactNow,Entry.FailedAt,Entry.SpeakerPosition.Equals(SpeakerLocation,50.0),
      Entry.ListenerPosition.Equals(OtherLocation,50.0))){bRecentlyBlocked=true;break;}
  }
  if(bRecentlyBlocked)continue;
  const bool bSameSettlement=Other->SettlementId==Speaker->SettlementId;
  const bool bSameFaction=!Speaker->FactionId.IsNone()&&Other->FactionId==Speaker->FactionId;
  if(!bSameSettlement&&!bSameFaction)continue;
  const double Distance=FVector::DistSquared(SpeakerLocation,OtherLocation);
  if (!FMath::IsFinite(Distance) || Distance>=FMath::Square(300.0)) continue;
  // Reject hostile listeners before nearest-neighbor selection. Otherwise
  // the same hostile neighbor can permanently block all friendly exchanges.
  int32 Attitude=0;
  Society->GetNpcRelationship(Speaker->ResidentId,Other->ResidentId,Attitude);
  if (Attitude<=-20) continue;
  int32 ListenerAttitude=0;
  Society->GetNpcRelationship(Other->ResidentId,Speaker->ResidentId,ListenerAttitude);
  if(!MoonfallWorldPolicy::CanExchangeSettlementNews(bSameSettlement,bSameFaction,Attitude,ListenerAttitude))continue;
  int32 Priority=0;
  const bool bHasNews=!Society->FindUsefulRumor(Speaker->ResidentId,Other->ResidentId,&Priority).IsNone();
  if(!bHasNews&&((bPriorityTurn&&BestWarningPriority>100)||Speaker->LivingIntent==TEXT("Weather Patrol")
      ||Other->LivingIntent==TEXT("Weather Patrol")||Speaker->LivingIntent==TEXT("Investigating Crime")
      ||Other->LivingIntent==TEXT("Investigating Crime")||Speaker->LivingIntent==TEXT("Reviewing Reports")
      ||Other->LivingIntent==TEXT("Reviewing Reports")||Speaker->LivingIntent==TEXT("Regional Watch")
      ||Other->LivingIntent==TEXT("Regional Watch")||Speaker->LivingIntent==TEXT("Overseer Watch")
      ||Other->LivingIntent==TEXT("Overseer Watch")||!FMath::IsFinite(SocialNow)||SocialNow<0.0
      ||!MoonfallWorldPolicy::CanAmbientBanter(bSameSettlement,Attitude,ListenerAttitude,BanterElapsed(Speaker))
      ||BanterElapsed(Other)<30.0||!FMath::IsFinite(BanterElapsed(Other))))continue;
  const int32 Tier=bHasNews?1+MoonfallWorldPolicy::WarningRecipientTier(Priority,Other->SocialRole==FName(TEXT("Guard"))):0;
  // Guard warning tiers still take precedence. Within a tier, prefer
  // the more useful story before proximity; ordinary banter has priority zero.
  if(Tier<BestTier||(Tier==BestTier&&(Priority<BestPriority
      ||(Priority==BestPriority&&Distance>=BestDistance))))continue;
  BestTier=Tier;
  BestDistance=Distance;
  BestPriority=Priority;
  BestSpeakerTrust=Attitude;
  BestListenerTrust=ListenerAttitude;
  Listener=Other;
 }
 // A warning with no eligible new recipient should not monopolize the
 // next priority turn. Normal rotation can still share it immediately.
 if(BestWarningPriority>100&&BestPriority<=100)Speaker->LastUnroutableWarningAt=ContactNow;
 if (!Listener) return;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallResidentSocialLOS),false);
 Params.AddIgnoredActor(Speaker);
 Params.AddIgnoredActor(Listener);
 FHitResult Hit;
 const FVector EyeOffset(0,0,55);
 const FVector ListenerLocation=Listener->GetActorLocation();
 if (World->LineTraceSingleByChannel(Hit,SpeakerLocation+EyeOffset,
      ListenerLocation+EyeOffset,ECC_Visibility,Params)) {
  // A blocked nearest neighbor must not starve every other useful exchange.
  // Keep several blocked neighbors so alternating walls cannot monopolize
  // every pulse. Still perform only one visibility trace per pulse.
  if(Eligible(Speaker)&&Eligible(Listener)){
   constexpr int Slots=MoonfallSocialContact::ObstructionSlots;
   static_assert(UE_ARRAY_COUNT(Speaker->ObstructedContacts)==Slots,"Contact cache size");
   double Times[Slots]{};bool Same[Slots]{};
   for(int I=0;I<Slots;++I){
    Times[I]=Speaker->ObstructedContacts[I].FailedAt;
    Same[I]=Speaker->ObstructedContacts[I].Listener==Listener->ResidentId;
   }
   const int Slot=MoonfallSocialContact::ObstructionSlot(Times,Same,ContactNow);
   if(Slot>=0)Speaker->ObstructedContacts[Slot]={Listener->ResidentId,ContactNow,SpeakerLocation,ListenerLocation};
   if(BestWarningPriority>100)Speaker->LastUnroutableWarningAt=ContactNow;
  }
  return;
 }
 if(!Eligible(Speaker)||!Eligible(Listener))return;
 for(auto& Entry:Speaker->ObstructedContacts)if(Entry.Listener==Listener->ResidentId)Entry={};
 if(BestTier==0){
  if(!IsValid(Speaker)||Speaker->IsActorBeingDestroyed()||!IsValid(Listener)||Listener->IsActorBeingDestroyed())return;
  const auto Tone=MoonfallWorldPolicy::AmbientNewsTone(BestSpeakerTrust,BestListenerTrust,0);
  const unsigned Variant=static_cast<unsigned>(MoonfallLivingSimulation::Phase(SocialNow,30.f))%2u;
  Speaker->LastAmbientBanterAt=SocialNow;
  Listener->LastAmbientBanterAt=SocialNow;
  Speaker->LastAmbientBanterLine=FText::FromString(UTF8_TO_TCHAR(MoonfallWorldPolicy::AmbientBanterLine(Tone,Variant)));
  Speaker->OnAmbientBanter(Listener->ResidentId,Listener->DisplayName);
  return;
 }
 if (!Society->ShareUsefulRumor(Speaker->ResidentId,Listener->ResidentId)) {
  if(BestWarningPriority>100&&Eligible(Speaker))Speaker->LastUnroutableWarningAt=ContactNow;
  return;
 }
 if(BestPriority>100&&Eligible(Speaker))Speaker->LastUnroutableWarningAt=-1.0;
 // A dedicated ambient event never opens player dialogue, overwrites a
 // quest greeting or changes player reputation. Audio/animation can bind
 // to this event later; only one event is emitted after a real transfer.
 if(!IsValid(Speaker)||Speaker->IsActorBeingDestroyed()||!IsValid(Listener)||Listener->IsActorBeingDestroyed())return;
 const auto Tone=MoonfallWorldPolicy::AmbientNewsTone(BestSpeakerTrust,BestListenerTrust,BestPriority);
 const unsigned Variant=(GetTypeHash(Speaker->ResidentId)%2u+static_cast<unsigned>(SocialSpeakerCursor)%2u)%2u;
 Speaker->LastAmbientNewsLine=FText::FromString(UTF8_TO_TCHAR(MoonfallWorldPolicy::AmbientNewsLine(Tone,Variant)));
 Speaker->OnAmbientNewsShared(Listener->ResidentId,Listener->DisplayName);
}

void AMoonfallUnrealGameMode::ResolveLunarIncursion(const AMoonfallEnemy* Enemy){
 if(!HasAuthority()||!GetWorld()||!IsValid(Enemy)||Enemy->GetWorld()!=GetWorld()
    ||ActiveAmbientEncounter.Get()!=Enemy||!Enemy->IsConfirmedLunarIncursionDefeat())return;
 const int R=Enemy->LunarIncursionRegion;
 if(R<0||R>=DungeonZoneCount)return;
 // The tag is removed by the next destruction; an explicit once-only guard
 // makes repeated callbacks harmless even before the ambient slot retires.
 if(ResolvedLunarIncursion.Get()==Enemy)return;
 ResolvedLunarIncursion=const_cast<AMoonfallEnemy*>(Enemy);
 RegionalPressure[R]=MoonfallLivingSimulation::ClampPressure(RegionalPressure[R]-12);
}
int32 AMoonfallUnrealGameMode::GetRegionalDanger(int32 Region) const
{
 static_assert(DungeonZoneCount==MoonfallLivingSimulation::RegionCount,"Region count mismatch");
 if(!bEnableLivingWorldPulse||!bEnableReactiveRegionalDanger||!bRegionalDangerReady||
    Region<0||Region>=DungeonZoneCount)return -1;
 return MoonfallSanctuarySeal::ProtectedDanger(Region,RegionalPressure[Region],RegionalBossVictories[Region],RegionalLunarSeals,RegionalLunarPaid);
}

int32 AMoonfallUnrealGameMode::GetRegionalLunarCorruption(int32 Region) const {
 if(GetRegionalDanger(Region)<0)return -1;
 return MoonfallSanctuarySeal::ProtectedCorruption(Region,RegionalBossVictories[Region],RegionalLunarSeals,RegionalLunarPaid);
}

int32 AMoonfallUnrealGameMode::GetRegionalTradeStrain(int32 Region) const {
 return Region>=0&&Region<DungeonZoneCount&&GetRegionalDanger(Region)>=0
     ?RegionalTradeStrain[Region]:0;
}
int32 AMoonfallUnrealGameMode::GetRegionalCivicDevelopment(int32 Region) const {
 return bEnableLivingWorldPulse&&Region>=0&&Region<DungeonZoneCount?RegionalCivicDevelopment[Region]:-1;
}
int32 AMoonfallUnrealGameMode::GetRegionalCivicReserves(int32 Region) const {
 return bEnableLivingWorldPulse&&Region>=0&&Region<DungeonZoneCount?RegionalCivicReserves[Region]:-1;
}
int32 AMoonfallUnrealGameMode::GetRegionalCivicHouseholdCapacity(int32 Region) const {
 return MoonfallLivingSimulation::CivicHouseholdCapacity(MoonfallLivingSimulation::CivicGrowthTier(GetRegionalCivicDevelopment(Region)));
}
int32 AMoonfallUnrealGameMode::GetRegionalCivicHouseholds(int32 Region) const {
 return bEnableLivingWorldPulse&&Region>=0&&Region<DungeonZoneCount?RegionalCivicHouseholds[Region]:-1;
}
namespace {
 FString CivicSurname(const MoonfallLivingSimulation::FCivicFamilies& Families,int Id){
  const int Root=MoonfallLivingSimulation::CivicLineageRoot(Families,Id);
  return FString(UTF8_TO_TCHAR(MoonfallResidentNames::HousePrefix(Root)))+UTF8_TO_TCHAR(MoonfallResidentNames::HouseSuffix(Root));
 }
 FString CivicOffspringName(const MoonfallLivingSimulation::FCivicFamilies& Families,int Parent,int Slot){
  return FString(UTF8_TO_TCHAR(MoonfallResidentNames::ChildNameStart(Parent,Slot)))+
    UTF8_TO_TCHAR(MoonfallResidentNames::ChildNameEnd(Parent,Slot))+TEXT(" ")+CivicSurname(Families,Parent);
 }
}
TArray<FString> AMoonfallUnrealGameMode::GetRegionalFamilyNames(int32 Region) const {
 TArray<FString> Names;
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount)return Names;
 for(int32 Id=0;Id<MoonfallLivingSimulation::CivicFamilyLimit;++Id){
  if(CivicFamilies.Home[Id]==Region+1)
   Names.Add(CivicSurname(CivicFamilies,Id));
 }
 return Names;
}
TArray<FString> AMoonfallUnrealGameMode::GetRegionalCivicLineages(int32 Region) const {
 TArray<FString> Rows;
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount)return Rows;
 using namespace MoonfallLivingSimulation;
 for(int Id=0;Id<CivicFamilyLimit;++Id)if(CivicFamilies.Home[Id]==Region+1){
  const int Link=CivicFamilies.Lineage[Id],Parent=CivicParentHouse(Link),Slot=CivicParentSlot(Link);
  const FString Founder=Link?CivicOffspringName(CivicFamilies,Parent,Slot):FString(TEXT("FOUNDING HOUSE"));
  Rows.Add(FString::Printf(TEXT("%s | HOUSE %d | GENERATION %d | %s"),
    *CivicSurname(CivicFamilies,Id),Id+1,CivicGeneration(CivicFamilies,Id),*Founder));
 }
 return Rows;
}
int32 AMoonfallUnrealGameMode::GetRegionalCivicBusinesses(int32 Region) const {
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount)return 0;
 using namespace MoonfallLivingSimulation;
 int32 Count=0;
 for(int Id=0;Id<CivicFamilyLimit;++Id)
  if(CivicFamilies.Home[Id]==Region+1&&CivicFamilies.Property[Id]>=CivicBusinessThreshold)++Count;
 return Count;
}
int32 AMoonfallUnrealGameMode::GetCivicMarketLotKey(int32 Region,int32 Lot) const {
 using namespace MoonfallLivingSimulation;
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount||Lot<0||Lot>=CivicConstructionLots)return 0;
 const auto Plan=CivicMarketPlan(CivicFamilies,Region,CivicGrowthTier(GetRegionalCivicDevelopment(Region)));
 const int Id=Plan.Owner[Lot];
 return Id>=0?CivicMarketVisualKey(Id,CivicFamilies.Property[Id]):0;
}
bool AMoonfallUnrealGameMode::IsCivicMarketBroker(const AMoonfallWorldNPC* Resident,bool bRequireOpen) const {
 using namespace MoonfallLivingSimulation;
 if(!HasAuthority()||!IsValid(Resident)||Resident->GetWorld()!=GetWorld()
    ||Resident->IsActorBeingDestroyed()||Resident->bAmbientVisitor||Resident->bResidentDefeated
    ||Resident->AuthoredHomeLocation.ContainsNaN()||Resident->AuthoredHomeLocation.Y>-1800.f)return false;
 const FTCHARToUTF8 Id(*Resident->ResidentId.ToString());
 const int Region=CivicBrokerRegion(Id.Get());
 if(Region<0||RegionFromWorldX(Resident->AuthoredHomeLocation.X)!=Region)return false;
 const auto* Arena=Cast<AMoonfallArena>(Resident->GetOwner());
 if(!IsValid(Arena)||Arena->GetWorld()!=GetWorld()||!Arena->bEnableRegionalWaystations)return false;
 if(!bRequireOpen)return true;
 if(!bEnableLivingWorldPulse)return false;
 const int Tier=CivicGrowthTier(GetRegionalCivicDevelopment(Region));
 return CivicBrokerOpen(Region,Tier,CivicMarketPlan(CivicFamilies,Region,Tier).Owner[0]);
}
FString AMoonfallUnrealGameMode::GetCivicMarketLotLabel(int32 Region,int32 Lot) const {
 using namespace MoonfallLivingSimulation;
 const int Key=GetCivicMarketLotKey(Region,Lot),Id=CivicMarketVisualOwner(Key);
 if(Id<0)return FString();
 return FString::Printf(TEXT("%s | %s\n%s | TRADE VIA LOCAL BROKER"),*CivicSurname(CivicFamilies,Id),
    UTF8_TO_TCHAR(CivicBusinessName(CivicBusinessKind(Id))),CivicMarketVisualTier(Key)==2?TEXT("MASTER WORKSHOP"):TEXT("FAMILY BUSINESS"));
}
TArray<FString> AMoonfallUnrealGameMode::GetRegionalCivicLivelihoods(int32 Region) const {
 TArray<FString> Rows;
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount)return Rows;
 using namespace MoonfallLivingSimulation;
 for(int Id=0;Id<CivicFamilyLimit;++Id)if(CivicFamilies.Home[Id]==Region+1){
  const int Value=CivicFamilies.Property[Id];
  Rows.Add(FString::Printf(TEXT("%s | HOUSE %d | %s | PROPERTY %d/%d | %s"),
    *CivicSurname(CivicFamilies,Id),Id+1,UTF8_TO_TCHAR(CivicBusinessName(CivicBusinessKind(Id))),
    Value,CivicPropertyMax,Value>=CivicBusinessThreshold?TEXT("ESTABLISHED"):TEXT("DEVELOPING")));
 }
 return Rows;
}
int32 AMoonfallUnrealGameMode::GetRegionalCivicGeneration(int32 Region) const {
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount)return 0;
 using namespace MoonfallLivingSimulation;
 int32 Generation=0;
 for(int Id=0;Id<CivicFamilyLimit;++Id)
  if(CivicFamilies.Home[Id]==Region+1)Generation=FMath::Max(Generation,CivicGeneration(CivicFamilies,Id));
 return Generation;
}
int32 AMoonfallUnrealGameMode::GetRegionalCivicBabies(int32 Region) const {
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount)return 0;
 int32 Count=0;
 for(int32 Id=0;Id<MoonfallLivingSimulation::CivicFamilyLimit;++Id)
  if(CivicFamilies.Home[Id]==Region+1)
   for(int Age:CivicFamilies.Age[Id])if(Age>0&&Age<12)++Count;
 return Count;
}
TArray<FString> AMoonfallUnrealGameMode::GetRegionalCivicChildren(int32 Region) const {
 TArray<FString> Names;
 if(!bEnableLivingWorldPulse||Region<0||Region>=DungeonZoneCount)return Names;
 using namespace MoonfallLivingSimulation;
 for(int32 Id=0;Id<CivicFamilyLimit;++Id)if(CivicFamilies.Home[Id]==Region+1){
  for(int32 Slot=0;Slot<CivicChildSlots;++Slot){
   const int Age=CivicFamilies.Age[Id][Slot];if(Age<=0)continue;
   // Grown descendants already founding another household are listed there,
   // not counted twice in the local offspring roster.
   if(CivicDescendantHouse(CivicFamilies,Id,Slot)>=0)continue;
   Names.Add(FString::Printf(TEXT("%s | %s"),*CivicOffspringName(CivicFamilies,Id,Slot),UTF8_TO_TCHAR(CivicLifeStage(Age))));
  }
 }
 return Names;
}
bool AMoonfallUnrealGameMode::CaptureCivicGrowth(TArray<int32>& Records,TArray<int32>& FamilyHomes,TArray<int32>& Children,TArray<int32>& Lineages,TArray<int32>& Property) const {
 if(!HasAuthority())return false;
 MoonfallLivingSimulation::FCivicNetwork Network{};
 for(int32 Z=0;Z<DungeonZoneCount;++Z)Network.Regions[Z]={RegionalCivicDevelopment[Z],RegionalCivicReserves[Z],RegionalCivicHouseholds[Z]};
 if(!MoonfallLivingSimulation::ValidCivicFamilies(Network,CivicFamilies))return false;
 TArray<int32> Candidate;
 Candidate.Reserve(DungeonZoneCount);
 for(int32 Z=0;Z<DungeonZoneCount;++Z){
  const int32 Record=MoonfallLivingSimulation::PackCivicGrowthV2({RegionalCivicDevelopment[Z],RegionalCivicReserves[Z],RegionalCivicHouseholds[Z]});
  if(!MoonfallLivingSimulation::ValidCivicRecordVersion(Record,2))return false;
  Candidate.Add(Record);
 }
 Records=MoveTemp(Candidate);
 FamilyHomes.Reset(MoonfallLivingSimulation::CivicFamilyLimit);
 for(int Home:CivicFamilies.Home)FamilyHomes.Add(Home);
 Children.Reset(MoonfallLivingSimulation::CivicFamilyLimit);
 for(int32 Id=0;Id<MoonfallLivingSimulation::CivicFamilyLimit;++Id)Children.Add(MoonfallLivingSimulation::PackCivicChildren(CivicFamilies,Id));
 Lineages.Reset(MoonfallLivingSimulation::CivicFamilyLimit);
 for(int Link:CivicFamilies.Lineage)Lineages.Add(Link);
 Property.Reset(MoonfallLivingSimulation::CivicFamilyLimit);
 for(int Value:CivicFamilies.Property)Property.Add(Value);
 return true;
}
void AMoonfallUnrealGameMode::RestoreCivicGrowth(const TArray<int32>& Records,const TArray<int32>& FamilyHomes,const TArray<int32>& Children,const TArray<int32>& Lineages,const TArray<int32>& Property,int32 Version,int64 SavedUtc,int64 NowUtc){
 if(!HasAuthority()||bCivicGrowthInitialized||!GetWorld())return;
 if(Records.Num()!=DungeonZoneCount||!MoonfallLivingSimulation::ValidCivicUtc(SavedUtc))return;
 for(const int32 Record:Records)if(!MoonfallLivingSimulation::ValidCivicRecordVersion(Record,Version))return;
 MoonfallLivingSimulation::FCivicNetwork Network{};
 for(int32 Z=0;Z<DungeonZoneCount;++Z)Network.Regions[Z]=MoonfallLivingSimulation::UnpackCivicGrowthVersion(Records[Z],Version);
 auto Families=MoonfallLivingSimulation::SeedCivicFamilies(Network);
 if(Version>=3){
  if(FamilyHomes.Num()!=MoonfallLivingSimulation::CivicFamilyLimit)return;
  for(int32 Id=0;Id<FamilyHomes.Num();++Id)Families.Home[Id]=FamilyHomes[Id];
 }
 if(Version>=4){
  if(Children.Num()!=MoonfallLivingSimulation::CivicFamilyLimit)return;
  for(int32 Id=0;Id<Children.Num();++Id)if(!MoonfallLivingSimulation::RestoreCivicChildren(Families,Id,Children[Id]))return;
 }else if(!Children.IsEmpty())return;
 if(Version>=5){
  if(Lineages.Num()!=MoonfallLivingSimulation::CivicFamilyLimit)return;
  for(int Id=0;Id<Lineages.Num();++Id)Families.Lineage[Id]=Lineages[Id];
 }else if(!Lineages.IsEmpty())return;
 if(Version==6){
  if(Property.Num()!=MoonfallLivingSimulation::CivicFamilyLimit)return;
  for(int Id=0;Id<Property.Num();++Id)Families.Property[Id]=Property[Id];
 }else if(!Property.IsEmpty())return;
 if(!MoonfallLivingSimulation::ValidCivicFamilies(Network,Families))return;
 if(bEnableLivingWorldPulse)Network=MoonfallLivingSimulation::CatchUpCivicGrowthNetwork(Network,SavedUtc,NowUtc,&Families);
 CivicFamilies=Families;
 for(int32 Z=0;Z<DungeonZoneCount;++Z){
  const auto State=Network.Regions[Z];
  RegionalCivicDevelopment[Z]=State.Development;
  RegionalCivicReserves[Z]=State.Reserves;
  RegionalCivicHouseholds[Z]=State.Households;
 }
 LastCivicGrowthPhase=MoonfallLivingSimulation::Phase(GetWorld()->GetTimeSeconds(),MoonfallLivingSimulation::CivicGrowthPeriod);
 bCivicGrowthInitialized=true;
}
void AMoonfallUnrealGameMode::PulseLivingWorld() {
 UWorld* World=GetWorld();
 if (!World || World->IsPaused()) return;
 const float Now=World->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || Now<0.f) return;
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
 if(bHeroReady&&!bCombatNearby&&Hero->IsCompanionPartyRestoreReady()){
  // At most one lunar reward transaction per existing safe world pulse.
  if(!Hero->TryDeliverLunarChampionReward()&&!Hero->TryAttuneNearbyLunarSanctuary())
   Hero->TryRecordLunarDiscovery();
 }
 // Six small ledgers on the existing world pulse; no actor scans or save fields.
 if(bEnableReactiveRegionalDanger){
  const bool bCampaignReady=bHeroReady&&Hero->IsCompanionPartyRestoreReady();
  if(bCampaignReady){
   const int32 Seals=Hero->GetLunarSanctuarySealMask(),Paid=Hero->GetLunarChampionPaidMask();
   const bool bValid=MoonfallSanctuarySeal::Valid(Seals,Paid);
   RegionalLunarSeals=bValid?Seals:0;
   RegionalLunarPaid=bValid?Paid:0;
  }
  const int32 LocalRegion=bCampaignReady&&HeroLocation.Y<=-1800.f&&!Hero->IsNearStartingSanctuary()
      ?MoonfallLivingSimulation::RegionFromWorldX(HeroLocation.X):-1;
  const int32 RecordedGovernment=bCampaignReady&&MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
     static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))
     ?Hero->RecordedChronicleEnding:0;
  // Recover at most once per twenty-second phase, not on every world pulse.
  const int32 TradePhase=MoonfallLivingSimulation::Phase(Now,20.f);
  const bool bRecoverTrade=LastTradeRecoveryPhase>=0&&TradePhase>LastTradeRecoveryPhase;
  LastTradeRecoveryPhase=TradePhase;
  for(int32 Z=0;Z<DungeonZoneCount;++Z){
   // Use the restored profile's current victories before trade recovery.
   if(bCampaignReady){
    int32 Victories=0;
    for(int32 D=0;D<DungeonsPerZone;++D)if(Hero->HasDefeatedDungeonBoss(Z,D))++Victories;
    RegionalBossVictories[Z]=Victories;
   }
   if(bRecoverTrade){
    // Use the existing recovery pulse and the verified campaign's treaties.
    // No bonus during storms, local fighting or unsafe regional conditions.
    if(RecordedGovernment!=0){
     const int32 TradeDanger=MoonfallSanctuarySeal::ProtectedDanger(Z,RegionalPressure[Z],RegionalBossVictories[Z],RegionalLunarSeals,RegionalLunarPaid);
     const auto TradeWeather=MoonfallLivingSimulation::WeatherFor(Z,MoonfallLivingSimulation::Phase(Now,360.f));
     RegionalTradeStrain[Z]=MoonfallLivingSimulation::RecoverConnectedTradeStrain(
        RegionalTradeStrain[Z],RecordedGovernment,Z,Hero->RegionalTreatyMask,
        TradeDanger,TradeWeather,bCombatNearby&&LocalRegion==Z);
    }else RegionalTradeStrain[Z]=MoonfallLivingSimulation::RecoverTradeStrain(RegionalTradeStrain[Z]);
   }
   RegionalPressure[Z]=MoonfallLivingSimulation::StepRegionalPressure(RegionalPressure[Z],
       bCombatNearby&&LocalRegion==Z);
   if(RecordedGovernment!=0){
    const int32 Works=Hero->RegionalDevelopmentRanks.IsValidIndex(Z)?Hero->RegionalDevelopmentRanks[Z]:0;
    RegionalPressure[Z]=MoonfallLivingSimulation::TerritorialRecovery(RegionalPressure[Z],RecordedGovernment,Z,
       Hero->RegionalTreatyMask,MoonfallMoney::DevelopmentWelfare(Works,RecordedGovernment),Hero->RegionalEscortRewardMask,
       bCombatNearby&&LocalRegion==Z);
   }
   if(bCampaignReady){
    RegionalPressure[Z]=MoonfallSanctuarySeal::NetworkPressure(RegionalPressure[Z],Z,
       MoonfallLivingSimulation::Phase(Now,360.f),RegionalLunarSeals,
       RegionalLunarPaid,bCombatNearby&&LocalRegion==Z);
   }
  }
  bRegionalDangerReady=bCampaignReady;
 }else bRegionalDangerReady=false;
 // Advance every region, even when no hero exists or no region is visited.
 // At most one civic step per phase transition; never replay a hitch backlog.
 const int32 CivicPhase=MoonfallLivingSimulation::Phase(Now,MoonfallLivingSimulation::CivicGrowthPeriod);
 if(MoonfallLivingSimulation::ShouldAdvanceCivicGrowth(LastCivicGrowthPhase,CivicPhase)){
  using namespace MoonfallLivingSimulation;
  FCivicNetwork Network{};
  int Danger[RegionCount]{},Strain[RegionCount]{};
  EWeather Weather[RegionCount]{};
  for(int32 Z=0;Z<DungeonZoneCount;++Z){
   Network.Regions[Z]={RegionalCivicDevelopment[Z],RegionalCivicReserves[Z],RegionalCivicHouseholds[Z]};
   Danger[Z]=bEnableReactiveRegionalDanger?MoonfallSanctuarySeal::ProtectedDanger(Z,RegionalPressure[Z],RegionalBossVictories[Z],RegionalLunarSeals,RegionalLunarPaid):40;
   Weather[Z]=WeatherFor(Z,Phase(Now,360.f));
   Strain[Z]=bEnableReactiveRegionalDanger?FMath::Clamp(RegionalTradeStrain[Z],0,100):0;
  }
  Network=StepCivicNetwork(Network,Danger,Weather,Strain,&CivicFamilies);
  for(int32 Z=0;Z<DungeonZoneCount;++Z){
   const auto Next=Network.Regions[Z];
   RegionalCivicDevelopment[Z]=Next.Development;
   RegionalCivicReserves[Z]=Next.Reserves;
   RegionalCivicHouseholds[Z]=Next.Households;
  }
 }
 LastCivicGrowthPhase=CivicPhase;
 if(LivingArena.IsValid())LivingArena->UpdateCivicConstruction(this);
 // Retire old ambient actors on the existing four-second pulse, not via
 // a fixed SetLifeSpan that could destroy a conversation or active fight.
 if (AActor* Active=ActiveAmbientEncounter.Get()) {
  if (!IsValid(Active) || Active->IsActorBeingDestroyed()) {
   ResolveFailedSupplyRoute();
   ActiveAmbientEncounter.Reset();
   ActiveAmbientExpiresAt=-1.f;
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
   // A surviving raided trader retreats instead of resuming trade.
   // Reuse the bounded navigation step and existing four-second pulse.
   if(auto* Trader=Cast<AMoonfallWorldNPC>(Active);IsValid(Trader)&&Trader->bAmbientVisitor
      &&Trader->bSupplyCaravan&&Trader->bCaravanRaided&&bHeroReady
      &&FMath::IsFinite(Trader->GetResidentCombatHealth())&&Trader->GetResidentCombatHealth()>0.f){
    const FVector Position=Trader->GetActorLocation();
    if(!Position.ContainsNaN()&&!HeroLocation.ContainsNaN()
       &&MoonfallSupplyEscort::ShouldRetreat(FVector::DistSquared2D(Position,HeroLocation),
          Position.Z-HeroLocation.Z,Now,ActiveAmbientExpiresAt)){
     const int32 RetreatRegion=MoonfallLivingSimulation::RegionFromWorldX(Position.X);
     const FVector Facing=Trader->GetActorForwardVector();
     const double RegionMin=-20250.0+6750.0*RetreatRegion;
     const auto Goal=RetreatRegion>=0?MoonfallSupplyEscort::RetreatGoal(
        Position.X,Position.Y,HeroLocation.X,HeroLocation.Y,Facing.X,Facing.Y,
        RegionMin,RegionMin+6750.0,ActiveSupplyStalls):MoonfallSupplyEscort::FRetreatGoal{};
     if(Goal.Valid){
      Trader->LivingIntent=TEXT("Fleeing attackers");
      if(ActiveSupplyStalls>0)Trader->bFollowerWaypointValid=false;
      Trader->AdvanceFollowerToward(FVector(Goal.X,Goal.Y,Position.Z),Now,25.f,100.f);
      if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World
         ||!IsValid(Trader)||Trader->IsActorBeingDestroyed()||ActiveAmbientEncounter.Get()!=Trader
         ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=World
         ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero||World->IsPaused()
         ||!Trader->bSupplyCaravan||!Trader->bCaravanRaided)return;
      const FVector After=Trader->GetActorLocation();
      const bool bEscapedStep=!After.ContainsNaN()
         &&FVector::Dist2D(After,HeroLocation)>FVector::Dist2D(Position,HeroLocation)+1.0
         &&FVector::DistSquared2D(Position,After)<=101.0*101.0
         &&FMath::Abs(After.Z-Position.Z)<=36.0;
      ActiveSupplyStalls=MoonfallSupplyEscort::RoadStallCount(ActiveSupplyStalls,bEscapedStep,false);
     }
    }else{
     ActiveSupplyStalls=0;
     Trader->LivingIntent=TEXT("Caravan abandoned");
    }
   }
   // Movement outside the director's verified step cannot earn delivery credit.
   if(ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount){
    const FVector Position=Active->GetActorLocation();
    if(Position.ContainsNaN()||ActiveSupplyVerifiedPosition.ContainsNaN()
       ||!MoonfallSupplyEscort::ContinuousPosition(FVector::DistSquared2D(Position,ActiveSupplyVerifiedPosition),
          Position.Z-ActiveSupplyVerifiedPosition.Z)){
     ResolveFailedSupplyRoute();
    }
   }
   if(SupplyEscortOwner.IsValid()){
    const bool bNear=bHeroReady&&SupplyEscortOwner.Get()==Hero&&!Active->GetActorLocation().ContainsNaN()
      &&MoonfallSupplyEscort::Nearby(FVector::DistSquared2D(HeroLocation,Active->GetActorLocation()),
          HeroLocation.Z-Active->GetActorLocation().Z);
    if(bNear)SupplyEscortLastNearbyAt=Now;
    else if(!bHeroReady||SupplyEscortOwner.Get()!=Hero||MoonfallSupplyEscort::ReturnSeconds(Now,SupplyEscortLastNearbyAt)==0){
     SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;
    }
   }
   const bool bWaitForEscort=MoonfallSupplyEscort::WaitForEscort(
      SupplyEscortOwner.IsValid(),bHeroReady&&MoonfallSupplyEscort::Nearby(
         FVector::DistSquared2D(HeroLocation,Active->GetActorLocation()),
         HeroLocation.Z-Active->GetActorLocation().Z),
      MoonfallSupplyEscort::ReturnSeconds(Now,SupplyEscortLastNearbyAt));
   if(ActiveSupplyRegion>=0&&ActiveSupplyRegion<DungeonZoneCount&&bHeroReady
      &&!ActiveSupplyDestination.ContainsNaN()&&MoonfallSupplyEscort::Live(Now,ActiveAmbientExpiresAt)){
    if(auto* Trader=Cast<AMoonfallWorldNPC>(Active)){
     const auto Weather=MoonfallLivingSimulation::WeatherFor(ActiveSupplyRegion,MoonfallLivingSimulation::Phase(Now,360.f));
     const int32 RouteDanger=GetRegionalDanger(ActiveSupplyRegion);
     const bool bInTravelRange=FVector::DistSquared2D(HeroLocation,Trader->GetActorLocation())<FMath::Square(1500.f);
     if(bWaitForEscort)Trader->LivingIntent=TEXT("Waiting for escort");
     else if(MoonfallLivingSimulation::Severe(Weather))Trader->LivingIntent=TEXT("Sheltering from weather");
     else if(RouteDanger<0)Trader->LivingIntent=TEXT("Route unavailable");
     else if(RouteDanger>=65)Trader->LivingIntent=TEXT("Waiting for safer roads");
     else if(bCombatNearby)Trader->LivingIntent=TEXT("Sheltering from combat");
     else if(bTalkingToVisitor)Trader->LivingIntent=TEXT("Speaking with traveler");
     else if(!bInTravelRange)Trader->LivingIntent=TEXT("Waiting on the road");
     if(!bWaitForEscort&&Trader->bAmbientVisitor&&MoonfallLivingSimulation::CanAdvanceCaravan(Weather,
        RouteDanger,bTalkingToVisitor,bCombatNearby)&&bInTravelRange){
      Trader->LivingIntent=TEXT("Delivering supplies");
      const FVector BeforeMove=Trader->GetActorLocation();
      const int32 MovingRegion=ActiveSupplyRegion;
      const FVector MovingDestination=ActiveSupplyDestination;
      const float MovingExpiry=ActiveAmbientExpiresAt;
      const bool bArrived=Trader->AdvanceFollowerToward(ActiveSupplyDestination,Now,40.f,75.f);
      if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World)return;
      if(!IsValid(Trader)||Trader->IsActorBeingDestroyed()||ActiveAmbientEncounter.Get()!=Trader)return;
      if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=World
         ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
      // A movement callback may have replaced or ended the delivery.
      // Never apply progress to a different route or index a stale region.
      if(ActiveSupplyRegion!=MovingRegion||ActiveSupplyRegion<0||ActiveSupplyRegion>=DungeonZoneCount
         ||ActiveSupplyDestination!=MovingDestination||ActiveAmbientExpiresAt!=MovingExpiry
         ||!MoonfallSupplyEscort::Live(World->GetTimeSeconds(),ActiveAmbientExpiresAt))return;
      const FVector AfterMove=Trader->GetActorLocation();
      const FVector CurrentHero=Hero->GetActorLocation();
      if(World->IsPaused())return;
      if(!Trader->bSupplyCaravan||Trader->bCaravanRaided||BeforeMove.ContainsNaN()
         ||AfterMove.ContainsNaN()||!MoonfallSupplyEscort::CreditableMove(
            FVector::DistSquared2D(BeforeMove,AfterMove),AfterMove.Z-BeforeMove.Z)){
       // A relocation is not a valid road step or escort arrival.
       // End the old route so the next pulse cannot reward a teleported trader.
       ResolveFailedSupplyRoute();
       return;
      }
      ActiveSupplyVerifiedPosition=AfterMove;
      // If the same nav waypoint repeatedly fails, allow a bounded lateral
      // retry on the next existing pulse. Alternate with normal navigation
      // so a real path can recover; no extra traces or extended lifetime.
      const bool bForward=MoonfallSupplyEscort::ForwardStep(
          FVector::Dist2D(BeforeMove,ActiveSupplyDestination),
          FVector::Dist2D(AfterMove,ActiveSupplyDestination),FVector::DistSquared2D(BeforeMove,AfterMove));
      ActiveSupplyStalls=MoonfallSupplyEscort::RoadStallCount(ActiveSupplyStalls,bForward,bArrived);
      if(ActiveSupplyStalls>0)Trader->LivingIntent=TEXT("Road obstructed");
      if(MoonfallSupplyEscort::RetryRoadDetour(ActiveSupplyStalls)){
       Trader->bFollowerWaypointValid=false;
       Trader->FollowerBlockedSteps=2+(ActiveSupplyStalls/2%2)*2;
       Trader->NextFollowerPathAt=Now+5.f;
       Trader->LivingIntent=TEXT("Rerouting caravan");
      }
      if(SupplyEscortOwner.Get()==Hero&&!AfterMove.ContainsNaN()&&!CurrentHero.ContainsNaN()
         &&MoonfallSupplyEscort::ForwardStep(FVector::Dist2D(BeforeMove,ActiveSupplyDestination),
             FVector::Dist2D(AfterMove,ActiveSupplyDestination),FVector::DistSquared2D(BeforeMove,AfterMove))){
       ++SupplyEscortTotalSteps;
       if(MoonfallSupplyEscort::Nearby(FVector::DistSquared2D(CurrentHero,AfterMove),
           CurrentHero.Z-AfterMove.Z))++SupplyEscortNearbySteps;
      }
      if(bArrived&&!AfterMove.ContainsNaN()
         &&MoonfallSupplyEscort::Arrived(FVector::Dist2D(AfterMove,ActiveSupplyDestination),
             AfterMove.Z-ActiveSupplyDestination.Z)){
       RegionalPressure[ActiveSupplyRegion]=MoonfallLivingSimulation::DeliveredSupplyPressure(RegionalPressure[ActiveSupplyRegion]);
       const int32 DeliveredRegion=ActiveSupplyRegion;
       ActiveSupplyRegion=INDEX_NONE;
       ActiveSupplyStalls=0;
       const bool bEscortComplete=SupplyEscortOwner.Get()==Hero
         &&MoonfallLivingSimulation::EscortArrivalEligible(SupplyEscortNearbySteps,SupplyEscortTotalSteps)
         &&MoonfallSupplyEscort::Nearby(FVector::DistSquared2D(CurrentHero,AfterMove),
            CurrentHero.Z-AfterMove.Z);
       const bool bRelief=Trader->ActorHasTag(FName(TEXT("MoonfallReliefCaravan")));
       bActiveSupplyRelief=false;
       RegionalTradeStrain[DeliveredRegion]=bRelief
         ?MoonfallLivingSimulation::TradeStrainAfterReliefDelivery(RegionalTradeStrain[DeliveredRegion],bEscortComplete)
         :MoonfallLivingSimulation::TradeStrainAfterDelivery(RegionalTradeStrain[DeliveredRegion],bEscortComplete);
       SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;
       SupplyEscortLastNearbyAt=-1.f;
       if(bEscortComplete)RegionalPressure[DeliveredRegion]=MoonfallLivingSimulation::DeliveredSupplyPressure(RegionalPressure[DeliveredRegion]);
       // Close the attackable cargo state before the persistent reward callback.
       // A delivered merchant has no cargo left to raid even if saving fails.
       Trader->bSupplyCaravan=false;
       bool bDeedCommitted=false;
       const bool bPaid=bEscortComplete&&Hero->AwardSupplyEscortCoins(DeliveredRegion,bRelief,&bDeedCommitted);
       // Payment is a persistent transaction; revalidate before writing
       // presentation or retiring an actor that may have been replaced.
       if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World
          ||!IsValid(Trader)||Trader->IsActorBeingDestroyed()||ActiveAmbientEncounter.Get()!=Trader
          ||ActiveSupplyRegion!=INDEX_NONE||ActiveAmbientExpiresAt!=MovingExpiry
          ||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=World
          ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
       Trader->LivingIntent=TEXT("Delivery complete");
       // Cargo was delivered regardless of whether the personal save committed.
       Trader->Greeting=FText::FromString(bPaid?TEXT("Escort complete. Your delivery payment has been credited.")
         :bDeedCommitted?TEXT("Escort complete. Your good deed has been recorded.")
         :bEscortComplete?TEXT("The delivery arrived, but your personal reward could not be saved.")
         :TEXT("The supplies have arrived safely. The province can breathe a little easier."));
      }
     }
    }
   }
   if (MoonfallLivingSimulation::ShouldRetireAmbient(
           Now,ActiveAmbientExpiresAt,bTalkingToVisitor,bNearbyMonsterBattle)) {
    // A route that never arrived affects supplies once. Raids and completed
    // deliveries already clear the active region and cannot be counted again.
    ResolveFailedSupplyRoute();
    // Detach the retired slot before Destroy dispatches actor callbacks.
    // A replacement encounter must not be cleared by this old retirement.
    ActiveAmbientEncounter.Reset();
    ActiveAmbientExpiresAt=-1.f;
    Active->Destroy();
    if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World
       ||ActiveAmbientEncounter.IsValid())return;
    if(bHeroReady&&(!IsValid(Hero)||Hero->IsActorBeingDestroyed()
       ||Hero->GetWorld()!=World||UGameplayStatics::GetPlayerPawn(this,0)!=Hero
       ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f))return;
   }
  }
 } else {
  ResolveFailedSupplyRoute();
  ActiveAmbientExpiresAt=-1.f;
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
 const double ResidentCelestialSeconds=Hero->GetCelestialClockSeconds();
 const int32 CombatPhase=MoonfallLivingSimulation::Phase(Now,20.f);
 const bool bNewCombatObservation=bCombatNearby && CombatPhase!=LastSocialCombatPhase;
 // Nearby combat is a non-crime danger observation, not proof of a crime.
 const FName CombatRumorId=bNewCombatObservation
     ? FName(*FString::Printf(TEXT("NearbyCombat_%d"),CombatPhase%1024)) : NAME_None;
 bool bPublishedCombat=false;
 bool bGuideBudgetUsed=false;
 bool bPursuitBudgetUsed=false;
 // Routine presentation may unregister residents or replace the pawn.
 // Snapshot the bounded weak registry to keep indices stable during callbacks.
 TArray<TWeakObjectPtr<AMoonfallWorldNPC>,TInlineAllocator<MoonfallLivingSimulation::ResidentRegistryBudget>> PulseResidents;
 PulseResidents.Append(LivingResidents);
 const TWeakObjectPtr<UWorld> ResidentWorld(World);
 const auto LiveResidentPulse=[&](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&ResidentWorld.IsValid()
      &&GetWorld()==ResidentWorld.Get()&&!ResidentWorld->IsPaused()
      &&IsValid(Hero)&&!Hero->IsActorBeingDestroyed()&&Hero->GetWorld()==ResidentWorld.Get()
      &&UGameplayStatics::GetPlayerPawn(this,0)==Hero&&Hero->IsPlayerControlled()
      &&FMath::IsFinite(Hero->Health)&&Hero->Health>0.f
      &&Hero->GetActorLocation().Equals(HeroLocation,50.f);
 };
 const auto LiveResident=[&](AMoonfallWorldNPC* NPC){
  return IsValid(NPC)&&!NPC->IsActorBeingDestroyed()&&NPC->GetWorld()==ResidentWorld.Get()
      &&!NPC->bAmbientVisitor;
 };
 const int32 ResidentCountAtStart=PulseResidents.Num();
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
     NextResidentPulseIndex,ResidentCountAtStart,
     [&](int Index) {
      if(!LiveResidentPulse())return false;
      AMoonfallWorldNPC* NPC=PulseResidents[Index].Get();
      if (!LiveResident(NPC)) return false;
      const float DistSq=FVector::DistSquared2D(HeroLocation,NPC->GetActorLocation());
      return FMath::IsFinite(DistSq) && DistSq<=FMath::Square(1600.f);
     },
     [&](int Index) {
      if(!LiveResidentPulse())return;
      AMoonfallWorldNPC* NPC=PulseResidents[Index].Get();
      if (!LiveResident(NPC)) return;
      const FVector ResidentPosition=NPC->GetActorLocation();
      const double DistSq=FVector::DistSquared2D(HeroLocation,ResidentPosition);
      if (bCombatNearby && MoonfallLivingSimulation::LocalCombatAwareness(DistSq,ResidentPosition.Z-HeroLocation.Z)) {
       NPC->WitnessNearbyDanger(Now);
       if(!LiveResidentPulse()||!LiveResident(NPC))return;
       if (IsValid(Society) && bNewCombatObservation && !NPC->ResidentId.IsNone())
        bPublishedCombat=Society->PublishObservation(NPC->ResidentId,CombatRumorId,HeroLocation,false,180.f)
            || bPublishedCombat;
      }
      if(!LiveResidentPulse()||!LiveResident(NPC))return;
      const bool bTalking=Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC;
      const bool bRecruited=LocalCompanion.Get()==NPC&&IsLocalCompanionOwner(Hero);
      if(bRecruited||ReturningCompanion.Get()==NPC)return;
      const int32 Bond=NPC->GetBondWithHero(Hero);
      if(!bPursuitBudgetUsed&&!bTalking&&HasGuardPursuitEvidence(NPC)){
       if(TryAdvanceWantedGuard(NPC,Hero,bPursuitBudgetUsed)){
        if(LiveResidentPulse()&&LiveResident(NPC)&&NPC->LivingIntent==TEXT("Confronting Suspect"))ConfrontedGuard=NPC;
        return;
       }
       if(bPursuitBudgetUsed)BlockedPursuitIndex=Index;
       if(!LiveResidentPulse()||!LiveResident(NPC))return;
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
      if(!LiveResidentPulse()||!LiveResident(NPC))return;
      NPC->AdvanceLivingRoutine(Now,HeroLocation,
          Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC,
          Bond,bGuide,bHold,ResidentCelestialSeconds);
      if(!LiveResidentPulse()||!LiveResident(NPC))return;
      if (!bCombatNearby && !Hero->bResidentContextOpen && !bTalking && NPC->bUsePersonalityRoutines && !NPC->ResidentId.IsNone()
          && !NPC->SettlementId.IsNone()&&NPC->AllowsAmbientRoutineContact()
          && MoonfallLivingSimulation::ReactionFor(MoonfallLivingSimulation::ERole::Citizen,
               Now-NPC->LastDangerAt)==MoonfallLivingSimulation::EAlertReaction::Normal
          && NPC->LivingIntent!=TEXT("Seeking Shelter") && NPC->LivingIntent!=TEXT("Resting")
          && NPC->LivingIntent!=TEXT("Staying Near Home") && NPC->LivingIntent!=TEXT("Meal Break")
          && MoonfallLivingSimulation::RegionalAllowsSocial(NPC->GetLocalRegionalDanger()))
       SocialCandidates.Add(NPC);
     });
 if(!LiveResidentPulse())return;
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
 if (!IsValid(Hero)||Hero->IsActorBeingDestroyed()||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f)return;
 if (!bCombatNearby && !Hero->bResidentContextOpen) ShareNearbyResidentRumor(TArrayView<const TWeakObjectPtr<AMoonfallWorldNPC>>(SocialCandidates.GetData(),SocialCandidates.Num()));
 // Ambient presentation callbacks may replace the hero or end the world.
 if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||!IsValid(this)||IsActorBeingDestroyed()
    ||GetWorld()!=World||World->IsPaused()||Hero->GetWorld()!=World
    ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
    ||!Hero->GetActorLocation().Equals(HeroLocation,50.f))return;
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
 // Retry blocked placements at different distances on either side without
 // crossing regions or adding ground traces. No per-player saved travel state.
 const float CandidateOffset=MoonfallRoadEncounter::ChooseRetryOffset(
     HeroLocation.X,Hero->GetVelocity().X,
     LastFailedRoadRegion==Region&&LastFailedRoadPhase==Phase?LastFailedRoadOffset:0.f);
 if (CandidateOffset==0.f) return;
 const auto DeferFailedPlacement=[&](){
  LastFailedRoadRegion=Region;
  LastFailedRoadPhase=Phase;
  LastFailedRoadOffset=CandidateOffset;
  NextAmbientEncounterAt=Now+MoonfallRoadEncounter::RetrySeconds;
 };
 const FVector Candidate(HeroLocation.X+CandidateOffset,-2500.f,HeroLocation.Z+600.f);
 if (MoonfallLivingSimulation::RegionFromWorldX(Candidate.X)!=Region) return;
 FCollisionQueryParams FloorQuery(SCENE_QUERY_STAT(MoonfallAmbientRoadGround),false);
 FloorQuery.AddIgnoredActor(Hero);
 FHitResult Ground;
 if (!World->LineTraceSingleByChannel(Ground,Candidate,
       Candidate-FVector(0.f,0.f,1400.f),ECC_Visibility,FloorQuery)
     || !Ground.bBlockingHit || Ground.ImpactNormal.Z<0.7f
     || !LivingArena.IsValid() || !IsValid(LivingArena->DungeonRoad)
     || Ground.GetComponent()!=LivingArena->DungeonRoad
     || Ground.ImpactPoint.ContainsNaN()||Ground.ImpactNormal.ContainsNaN()) {
  DeferFailedPlacement();
  return;
 }
 const FVector SpawnPosition=Ground.ImpactPoint+FVector(0.f,0.f,85.f);
 if (SpawnPosition.ContainsNaN()) {DeferFailedPlacement();return;}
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
 const auto SecurityEvent=MoonfallLivingSimulation::SecurityEncounter(SupplyEvent,CurrentWeather,Security,bTradePact,Phase,
    PlannedEvent==MoonfallLivingSimulation::EEvent::Dispute);
 const auto Market=MoonfallLivingSimulation::MarketSupply(Region,Regime,Danger,
    Regime?Hero->RegionalTreatyMask:0,GetRegionalTradeStrain(Region));
 const auto CivilEvent=MoonfallLivingSimulation::ReliefEncounter(SecurityEvent,CurrentWeather,Danger,Market,GetRegionalTradeStrain(Region));
 const bool bHunt=Hero->IsCompanionPartyRestoreReady()&&Danger>=0&&
     MoonfallChampionLegacy::HuntOpportunity(Hero->Level,RegionalBossVictories[Region],
       Hero->GetLunarChampionWonMask(),Region,MoonfallLivingSimulation::Phase(Now,360.f),CurrentWeather)
     &&(CivilEvent==MoonfallLivingSimulation::EEvent::Patrol||CivilEvent==MoonfallLivingSimulation::EEvent::Monster);
 const int LunarPhase=MoonfallLivingSimulation::Phase(Now,360.f);
 const bool bIncursion=!bHunt&&Hero->IsCompanionPartyRestoreReady()
     &&MoonfallSanctuarySeal::IncursionEligible(Region,LunarPhase,LastLunarIncursionCycle[Region],
       Hero->GetLunarChampionWonMask(),Hero->GetLunarChampionPaidMask(),Hero->GetLunarSanctuarySealMask(),Danger,CurrentWeather,CivilEvent);
 const auto Event=(bHunt||bIncursion)?MoonfallLivingSimulation::EEvent::Monster:CivilEvent;
 const bool bReliefCaravan=Event==MoonfallLivingSimulation::EEvent::Merchant
    &&MoonfallLivingSimulation::NeedsReliefCargo(CurrentWeather,Danger,Market,GetRegionalTradeStrain(Region));
 const auto Territory=MoonfallLivingSimulation::TerritoryControl(Regime,Region,Security,Hero->RegionalTreatyMask,
    MoonfallMoney::DevelopmentWelfare(Development,Regime),Hero->RegionalEscortRewardMask);
 AActor* Spawned=nullptr;
 if (Event==MoonfallLivingSimulation::EEvent::Monster) {
  // A single short-lived, ordinary enemy; no divine IDs or special loot.
  AMoonfallEnemy* Enemy=World->SpawnActorDeferred<AMoonfallEnemy>(
    AMoonfallEnemy::StaticClass(),SpawnTransform,this,nullptr,
    ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
  if (IsValid(Enemy)) {
   Enemy->bBoss=false;
   Enemy->bElite=false;
   const auto NightProfile=MoonfallLivingSimulation::RoadMonsterProfile(
       MoonfallLivingSimulation::CelestialMinute(Hero->GetCelestialClockSeconds()),
       CurrentWeather,Danger,RegionalBossVictories[Region]);
   const auto Lunar=MoonfallSanctuarySeal::ProtectedHunter(Region,LunarPhase,CurrentWeather,Danger,
       RegionalBossVictories[Region],Hero->GetLunarSanctuarySealMask(),Hero->GetLunarChampionPaidMask());
   const bool bChampion=bHunt;
   Enemy->bBoss=bChampion;
   Enemy->bElite=bIncursion;
   Enemy->Health=NightProfile.Health;
   Enemy->AttackDamage=NightProfile.Damage;
   if(bChampion){Enemy->Health=Danger>=65?104.f:96.f;Enemy->AttackDamage=7.f;}
   else if(bIncursion){Enemy->Health=64.f;Enemy->AttackDamage=6.f;}
   else if(Lunar.Active){Enemy->Health=Lunar.Health;Enemy->AttackDamage=Lunar.Damage;}
   if(bIncursion){Enemy->LunarIncursionRegion=Region;Enemy->Tags.AddUnique(FName(TEXT("MoonfallLunarIncursion")));}
   if(bChampion){Enemy->LunarChampionRegion=Region;Enemy->Tags.AddUnique(FName(TEXT("MoonfallLunarChampion")));}
   if(Lunar.Active||bChampion||bIncursion){
    Enemy->Tags.AddUnique(FName(TEXT("MoonfallLunarCorrupted")));
    switch((bChampion||bIncursion)?MoonfallChampionLegacy::RelicSchool(Region):Lunar.ResistanceSchool){
     case 0:Enemy->FlameResistanceBps=1000;break;
     case 1:Enemy->FrostResistanceBps=1000;break;
     case 2:Enemy->ArcaneResistanceBps=1000;break;
     case 4:Enemy->StormResistanceBps=1000;break;
     case 5:Enemy->NatureResistanceBps=1000;break;
     default:break;
    }
   }
   if(NightProfile.Nocturnal)Enemy->Tags.AddUnique(FName(TEXT("MoonfallNocturnalRoadHunter")));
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
     Visitor->DisplayName=FText::FromString(bReliefCaravan?TEXT("Relief Caravan Trader"):bTradePact&&Danger>=0&&Danger<35&&!MoonfallLivingSimulation::Severe(CurrentWeather)?TEXT("Treaty Caravan Trader"):TEXT("Roadside Trader"));
     Visitor->SocialRole=FName(TEXT("Merchant"));
     Visitor->Greeting=FText::FromString(bReliefCaravan?TEXT("Supplies are running short in this province. Help me get this shipment through safely."):MoonfallLivingSimulation::CanStartSupplyCaravan(Event,CurrentWeather,Danger,bTradePact)&&!bTradePact?TEXT("I am carrying supplies along this road. Stay close if you would like to help me reach my destination."):MerchantGreetings[DialogueVariant]);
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
    if(Event==MoonfallLivingSimulation::EEvent::Patrol
       &&MoonfallSanctuarySeal::BeaconOnline(Region,Hero->GetLunarSanctuarySealMask(),Hero->GetLunarChampionPaidMask()))
     Story+=TEXT(" The restored beacon keeps lunar corruption from spreading to the road beasts.");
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
 if (!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World)return;
 if (!IsValid(Spawned)||Spawned->IsActorBeingDestroyed()) {
  DeferFailedPlacement();
  return;
 }
 // Spawn callbacks can change the session. Never leave an unmanaged
 // roadside actor if the original player is no longer available.
 if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=World
    ||UGameplayStatics::GetPlayerPawn(this,0)!=Hero
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f){
  Spawned->Destroy();
  return;
 }
 LastFailedRoadRegion=INDEX_NONE;
 LastFailedRoadPhase=INDEX_NONE;
 LastFailedRoadOffset=0.f;
 // The director owns this one event until its expiry. Waiting on a real
 // conversation or current monster battle never introduces a second event.
 Spawned->SetLifeSpan(0.f);
 ActiveAmbientEncounter=Spawned;
 if(bIncursion)LastLunarIncursionCycle[Region]=MoonfallSanctuarySeal::IncursionCycle(Region,LunarPhase);
 ActiveSupplyRegion=INDEX_NONE;
 bActiveSupplyRelief=false;
 ActiveSupplyDestination=FVector::ZeroVector;ActiveSupplyVerifiedPosition=FVector::ZeroVector;
 ActiveSupplyInitialDistance=0.f;ActiveSupplyStalls=0;SupplyEscortLastNearbyAt=-1.f;
 SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;
 if(MoonfallLivingSimulation::CanStartSupplyCaravan(Event,CurrentWeather,Danger,bTradePact)){
  const int32 RouteLength=MoonfallLivingSimulation::SupplyRouteLength(Region,Phase,bTradePact);
  const float DestinationX=MoonfallLivingSimulation::SupplyRouteDestination(SpawnPosition.X,Region,CandidateOffset,RouteLength);
  if(FMath::Abs(DestinationX-SpawnPosition.X)>40.f){
   if(auto* Trader=Cast<AMoonfallWorldNPC>(Spawned)){
    Trader->bSupplyCaravan=true;
    if(bReliefCaravan)Trader->Tags.AddUnique(FName(TEXT("MoonfallReliefCaravan")));
   }
   ActiveSupplyRegion=Region;
   bActiveSupplyRelief=bReliefCaravan;
   ActiveSupplyDestination=FVector(DestinationX,SpawnPosition.Y,SpawnPosition.Z);
   ActiveSupplyVerifiedPosition=Spawned->GetActorLocation();
   ActiveSupplyInitialDistance=FMath::Abs(DestinationX-SpawnPosition.X);
  }
 }
 ActiveAmbientExpiresAt=Now+100.f;
 if(Spawned->ActorHasTag(FName(TEXT("MoonfallLunarChampion"))))ActiveAmbientExpiresAt=Now+180.f;
 if(ActiveSupplyRegion!=INDEX_NONE)ActiveAmbientExpiresAt=Now+MoonfallLivingSimulation::SupplyRouteLifetime(static_cast<int32>(ActiveSupplyInitialDistance));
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
