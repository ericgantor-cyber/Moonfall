#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "MoonfallAquaticRewards.h"
#include "MoonfallIslandQuest.h"
#include "MoonfallOceanEvents.h"
#include "MoonfallOceanGathering.h"
#include "MoonfallOceanCrafting.h"
#include "MoonfallFishing.h"
#include "MoonfallLegendaryFishingGuide.h"
#include "MoonfallRegionalFishing.h"
#include "MoonfallRegionalDiscovery.h"
#include "MoonfallRegionalResourceForecast.h"
#include "MoonfallProfessionProgress.h"
#include "MoonfallNorthPreviewGameMode.generated.h"

// Isolated Northern Expanse QA game mode. Never spawns the legacy arena,
// 30-dungeon world, bosses, divine characters or save-state content.
UCLASS()
class MOONFALLUNREAL_API AMoonfallNorthPreviewGameMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AMoonfallNorthPreviewGameMode();
 virtual void StartPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 bool IsProfessionSaveBlocked() const { return bProfessionSaveBlocked; }
 bool IsProfessionSaveDirty() const { return bProfessionDirty; }
 bool IsProfessionSaveEnabled() const { return bProfessionSaveEnabled; }
 bool HasGrottoClaim(int32 Id) const { return Id>=0&&Id<6&&(GrottoGear.Claims&(1u<<Id)); }
 // Rewards and claims are session-only and survive hero respawn.
 bool ClaimGrotto(int32 Index) {
  if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||Index<0||Index>=6||HasGrottoClaim(Index))return false;
  const unsigned Before=GetFormulaDiscoveryMask();
  const bool OK=GrottoGear.Claim(Index,MoonfallAquaticRewards::GuardianRoll(FMath::RandRange(0,99),Guardians.Has(Index)));
  if(OK)RecordRecipeDiscovery(Before);
  bProfessionDirty|=OK; return OK;
 }
 bool RecordGrottoGuardian(int32 Slot,int32 Species) {
  if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!Guardians.Record(Slot,Species))return false;
  Sightings.Discover(Species);
  bProfessionDirty=true;
  return true;
 }
 int32 GetGrottoGuardianCount() const {return Guardians.Count();}
 int32 GetAquaticHuntRank() const {return Guardians.Rank();}
 int32 GetDefeatedAquaticSpeciesCount() const {return Guardians.SpeciesCount();}
 bool HasDefeatedAquaticSpecies(int32 Species) const {return Guardians.HasSpecies(Species);}
 int32 GetGrottoGuardianSpecies(int32 Slot) const {return Guardians.SlotSpecies(Slot);}
 int32 GetGrottoClaimCount() const { return GrottoGear.Count(); }
 int32 GetGrottoSetPieces() const { return GrottoGear.Pieces(); }
 int32 GetGrottoGearRarity(int32 Piece) const { return GrottoGear.Rarity(Piece); }
 int32 GetLastGrottoRewardCode() const { return GrottoGear.LastCode; }
 int32 GetBreathingTonicCharges() const { return GrottoGear.TonicCharges; }
 bool ConsumeBreathingTonic() { const bool OK=GrottoGear.ConsumeTonic(); bProfessionDirty|=OK; return OK; }
 // Wreck discoveries are separate from grotto rewards and reset with the world.
 void DiscoverWreck(int32 Index) {
  if(HasAuthority()&&GetWorld()&&!GetWorld()->IsPaused()&&Index>=0&&Index<2&&!(WreckClaims&(1u<<Index))){
   const unsigned Before=GetFormulaDiscoveryMask();WreckClaims|=uint8(1u<<Index);bProfessionDirty=true;RecordRecipeDiscovery(Before);
  }
 }
 int32 GetWreckDiscoveryCount() const { return int32((WreckClaims&1u)!=0)+int32((WreckClaims&2u)!=0); }
 void DiscoverCave(int32 Index) {
  if(HasAuthority()&&GetWorld()&&!GetWorld()->IsPaused()&&Index>=0&&Index<2&&!(CaveClaims&(1u<<Index))){
   const unsigned Before=GetFormulaDiscoveryMask();CaveClaims|=uint8(1u<<Index);bProfessionDirty=true;RecordRecipeDiscovery(Before);
  }
 }
 int32 GetCaveDiscoveryCount() const { return int32((CaveClaims&1u)!=0)+int32((CaveClaims&2u)!=0); }
 int32 GetIslandQuestProgress(int32 Id) const {
  return Id==0?GetWreckDiscoveryCount():Id==1?GetCaveDiscoveryCount():Id==2?GetGrottoClaimCount():0;
 }
 int32 TalkIslandQuest(int32 Id) {
  const int32 Before=IslandJournal.State(Id); const int32 Result=IslandJournal.Talk(Id,GetIslandQuestProgress(Id));
  bProfessionDirty|=Before!=IslandJournal.State(Id); return Result;
 }
 int32 GetIslandQuestState(int32 Id) const { return IslandJournal.State(Id); }
 int32 GetIslandQuestCount() const { return IslandJournal.Count(); }
 int32 GetIslandReputation() const { return IslandJournal.Reputation(); }
 int32 GetIslandCredits() const { return IslandJournal.Credits; }
 int32 GetIslandTonicPrice() const { return IslandJournal.TonicPrice(); }
 bool BuyIslandTonic() { const bool OK=IslandJournal.BuyTonic(GrottoGear.TonicCharges); bProfessionDirty|=OK; return OK; }
 int32 GetOceanActivity() const;
 void DiscoverRegionalWater(int32 Province) { if(HasAuthority()) bProfessionDirty|=Regions.Visit(Province); }
 int32 GetRegionalVisited() const { return Regions.Count(Regions.Visited); }
 int32 GetRegionalFished() const { return Regions.Count(Regions.Caught); }
 int32 GetRegionalGathered() const { return Regions.Count(Regions.Harvested); }
 int32 GetRegionalCompleted() const { return Regions.Completed(); }
 int32 GetRegionalMilestones(int32 Id) const { return Regions.Milestones(Id); }
 FString GetRegionalResourceForecast(int32 Province,bool Compact=false) const {
  if(!GetWorld())return FString();
  const auto P=MoonfallRegionalResourceForecast::Read(Gathering,Schools,Province,Regions.Visited,GetWorld()->GetTimeSeconds());
  if(!P.Valid)return FString();
  const TCHAR* Names[]={TEXT("Kelp"),TEXT("Pearl"),TEXT("Coral"),TEXT("Salt")};
  const TCHAR* ShortNames[]={TEXT("K"),TEXT("P"),TEXT("C"),TEXT("S")};
  const auto Seconds=[](double Delay){
   return Delay>999.0?FString(TEXT(">999s")):FString::Printf(TEXT("%.0fs"),FMath::CeilToDouble(Delay));
  };
  FString Line;
  for(int I=0;I<4;++I){
   if(I)Line+=Compact?TEXT(" "):TEXT(" | ");
   Line+=Compact?ShortNames[I]:Names[I];
   Line+=TEXT(":");
   if(P.CappedMaterials&(1u<<I))Line+=Compact?TEXT("MAX"):TEXT("capped");
   else if(P.ReadyMaterials&(1u<<I))Line+=Compact?TEXT("OK"):TEXT("ready");
   else if(P.MaterialSeconds[I]>0.0)Line+=Seconds(P.MaterialSeconds[I]);
   else Line+=Compact?TEXT("--"):TEXT("unavailable");
  }
  Line+=FString::Printf(Compact?TEXT(" | F%d"):TEXT(" | Fish stock %d"),P.SchoolStock);
  if(P.NextSchoolSeconds>=0.0)Line+=FString::Printf(TEXT(" +%s"),*Seconds(P.NextSchoolSeconds));
  return Line;
 }
 unsigned GetRegionalMilestoneBits(int32 Id) const { return Regions.MilestoneBits(Id); }
 bool HasDeliveredRegionalContract(int32 Id) const { return Workshop.HasDelivered(Id); }
 MoonfallRegionalDiscovery::FDeliveryPlan GetRegionalDeliveryPlan() const {
  if(Workshop.AvailableMaterials(Gathering)<0||Workshop.RemainingFish(Gathering)<0
     ||GrottoGear.TonicCharges<0||GrottoGear.TonicCharges>3)return {};
  unsigned Missing[MoonfallNorth::ZoneCount]{};
  for(int32 Id=0;Id<MoonfallNorth::ZoneCount;++Id)Missing[Id]=GetRegionalDeliveryMissing(Id);
  return MoonfallRegionalDiscovery::PlanDelivery(Regions.Visited,Regions.Caught,Regions.Harvested,
      Workshop.DeliveredContracts,Missing);
 }
 int32 SuggestedRegionalContract() const {
  const int32 Ready=NextRegionalContract();
  return Ready>=0?Ready:GetRegionalDeliveryPlan().Province;
 }
 FString GetRegionalDeliveryGuidance(bool Compact=false) const {
  const int32 Ready=NextRegionalContract();
  if(Ready>=0)return FString::Printf(TEXT("Delivery %d | READY -> tonic"),Ready+1);
  const auto Plan=GetRegionalDeliveryPlan();
  if(Plan.Province<0)return Workshop.ContractCount()==MoonfallNorth::ZoneCount?
      FString(TEXT("Regional deliveries 9/9 | complete")):FString(TEXT("Delivery unavailable"));
  const int32 Id=Plan.Province;
  if(Compact)return FString::Printf(TEXT("Delivery %d | %d requirements"),Id+1,Plan.Steps);
  FString Line=FString::Printf(TEXT("%s | need:"),UTF8_TO_TCHAR(MoonfallNorth::Zones[Id].Name));
  if(Plan.MissingMilestones&1u)Line+=TEXT(" visit;");
  if(Plan.MissingMilestones&2u)Line+=TEXT(" fish there;");
  if(Plan.MissingMilestones&4u)Line+=TEXT(" gather there;");
  if(Plan.MissingSupplies&2u)Line+=TEXT(" fish;");
  if(Plan.MissingSupplies&4u)Line+=TEXT(" moonkelp;");
  if(Plan.MissingSupplies&8u){
   const TCHAR* Minerals[]={TEXT(""),TEXT(" pearls;"),TEXT(" coral;"),TEXT(" sea salt;")};
   const int32 Mineral=MoonfallOceanCrafting::ContractMineral(Id);
   if(Mineral>=1&&Mineral<=3)Line+=Minerals[Mineral];
  }
  if(Plan.MissingSupplies&16u)Line+=TEXT(" tonic space;");
  if(Plan.Ready())return FString(TEXT("Delivery unavailable"));
  return Line;
 }
 unsigned GetRegionalDeliveryMissing(int32 Id) const {
  if(!MoonfallNorth::ValidZone(Id)||Workshop.HasDelivered(Id)) return 0u;
  return MoonfallRegionalDiscovery::DeliveryMissing(Regions.MilestoneBits(Id),
      Workshop.FirstAvailableFish(Gathering)>=0,Workshop.HasMaterial(0,Gathering),
      Workshop.HasMaterial(MoonfallOceanCrafting::ContractMineral(Id),Gathering),
      GrottoGear.TonicCharges>=0&&GrottoGear.TonicCharges<3);
 }
 bool HasVisitedRegionalWater(int32 Id) const { return Regions.HasVisited(Id); }
 bool DiscoverAquaticCreature(int32 Id) { const bool OK=Sightings.Discover(Id); bProfessionDirty|=OK; return OK; }
 int32 GetAquaticSightingCount() const { return Sightings.Count(); }
 bool HasAquaticSighting(int32 Id) const { return Sightings.Has(Id); }
 int32 GetOceanSpecialtyActions(int32 Material)const{
  return Material==0?GetEffectiveProfessionActions(1):Material>=1&&Material<4?GetEffectiveProfessionActions(2):0;
 }
 float GetOceanHarvestRenewal(int32 Material,bool Prepared,bool Mastered=false,bool Specialist=false)const{
  return MoonfallOceanGathering::SpecializedRecovery(GetEffectiveProfessionActions(6),GetOceanSpecialtyActions(Material),Prepared,Mastered,Specialist);
 }
 int32 GetRegionalHarvestBonus()const{
  return int32(MoonfallOceanGathering::RegionalRenewalBonus(GetEffectiveProfessionActions(6),true));
 }
 // Transient notice, derived only from successful gathering transactions.
 FString LastGatheringAdvancement;
 float LastGatheringAdvancementAt=-1000.f;
 FString GatheringAdvancement(int32 Track,int32 Before) const {
  using namespace MoonfallProfessionProgress;
  const int After=GetProfessionActions(Track),Found=GetDiscoveredProfessionRecipes();
  const auto Gain=TrainingGain(Track,Before,After,Found);
  if(!Gain.Valid||Gain.Actions<=0)return FString();
  const TCHAR* Names[]={TEXT("Fishing"),TEXT("Herbalism"),TEXT("Mining"),TEXT("Cooking"),TEXT("Alchemy"),TEXT("Smithing"),TEXT("Gathering")};
  if(Gain.RankAfter>Gain.RankBefore)return FString::Printf(MasteryGain(Gain.RankBefore,Gain.RankAfter)>0?TEXT("%s mastery rank %d unlocked"):TEXT("%s rank %d"),Names[Track],Gain.RankAfter);
  if(NewlyBanked(Track,Before,After,Found))return FString::Printf(TEXT("%s: find rank folio"),Names[Track]);
  return FString();
 }
 bool CollectOceanResource(int32 Id) {
  if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!MoonfallOceanGathering::IsResource(Id))return false;
  const int32 Material=MoonfallOceanGathering::MaterialType(Id);
  const int32 Province=MoonfallOceanGathering::ResourceProvince(Id);
  const bool bMastered=Regions.Complete(Province);
  const int32 General=GetEffectiveProfessionActions(6),Specialty=GetOceanSpecialtyActions(Material);
  const int32 CandidateKit=Workshop.AvailableFieldKit(Material);
  const bool bSpecialistKit=CandidateKit>=0&&CandidateKit<2;
  const int32 Kit=MoonfallOceanGathering::BenefitsFromKit(General,Specialty,bMastered,bSpecialistKit)?CandidateKit:-1;
  const int32 Track=Material==0?1:2;
  const int32 BeforeGeneral=GetProfessionActions(6),BeforeSpecialty=GetProfessionActions(Track);
  const double Now=GetWorld()->GetTimeSeconds();
  auto NextGathering=Gathering;
  auto NextWorkshop=Workshop;
  const bool OK=NextGathering.Collect(Id,GetOceanActivity(),Now,General,Kit>=0,Specialty,bMastered,bSpecialistKit)
   &&(Kit<0||NextWorkshop.UseFieldKit(Kit));
  if(OK){
   Gathering=NextGathering;
   Workshop=NextWorkshop;
   if(Province>=0)Regions.Gather(Province);
   bProfessionDirty=true;
   FString Notice=GatheringAdvancement(Track,BeforeSpecialty);
   const FString GeneralNotice=GatheringAdvancement(6,BeforeGeneral);
   if(!GeneralNotice.IsEmpty()){if(!Notice.IsEmpty())Notice+=TEXT(" | ");Notice+=GeneralNotice;}
   if(CandidateKit>=0){
    if(!Notice.IsEmpty())Notice+=TEXT(" | ");
    const TCHAR* KitNames[]={TEXT("Herbalist kit"),TEXT("Mining kit"),TEXT("Universal kit")};
    const double Recovery=Gathering.ReadyAt[Id]-Now;
    Notice+=Kit>=0?FString::Printf(TEXT("%s used | renewal %.0fs"),KitNames[Kit],FMath::CeilToDouble(Recovery)):
     FString::Printf(TEXT("Kit saved | renewal %.0fs"),FMath::CeilToDouble(Recovery));
   }
   if(!Notice.IsEmpty()){LastGatheringAdvancement=Notice;LastGatheringAdvancementAt=GetWorld()->GetTimeSeconds();}
  }
  return OK;
 }
 int32 GetFieldKitStock(int32 Type)const{return Workshop.FieldStock(Type);}
 float GetOceanResourceCooldown(int32 Id) const {
  if(!GetWorld())return -1.f;
  const double Remaining=Gathering.RemainingCooldown(Id,GetWorld()->GetTimeSeconds());
  // A positive authoritative cooldown must never round down to ready.
  return Remaining>0.0?FMath::Max(0.001f,float(Remaining)):float(Remaining);
 }
 int32 GetOceanMaterialCount() const { return Gathering.Materials(); }
 int32 GetOceanCatchCount() const { return Gathering.Catches(); }
 bool CanCatchOceanFish() const { return Gathering.CanCatch(); }
 int32 GetFishingSchoolRemaining(int32 Id,int32 Province=-1) const {
  return GetWorld()?Schools[SchoolBank(Province)].Remaining(Id,GetWorld()->GetTimeSeconds()):0;
 }
 bool IsFishingSchoolAvailable(int32 Id,int32 Province=-1) const { return GetFishingSchoolRemaining(Id,Province)>0; }
 bool CatchOceanFish(int32 SchoolId=-1,int32 Province=-1) {
  if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!Gathering.CanCatch()||SchoolId<-1||SchoolId>=MoonfallFishing::SchoolCount) return false;
  const int32 Event=GetOceanActivity();
  if(Event<0||Event>2)return false;
  const double Now=GetWorld()->GetTimeSeconds();
  if(!FMath::IsFinite(Now)||Now<0.0||Province<-1||Province>=MoonfallNorth::ZoneCount)return false;
  const int32 Bank=SchoolBank(Province);
  auto NextSchool=Schools[Bank];
  const bool bSchool=SchoolId>=0&&NextSchool.Take(SchoolId,Now,GetFishingSchoolRecovery());
  const bool bBait=Workshop.Bait>0&&Workshop.Bait<=MoonfallOceanCrafting::BaitCapacity;
  const int32 Rank=MoonfallFishing::Rank(GetEffectiveProfessionActions(0));
  const int32 Bonus=MoonfallRegionalFishing::TrophyBonus(Province,Rank,bSchool)+(bSchool&&Regions.Complete(Province)?2:0);
  const bool bTrophy=FMath::RandRange(0,99)<MoonfallFishing::TrophyChance(GetEffectiveProfessionActions(0),bSchool,Event,bBait)+Bonus+MoonfallProfessionProgress::TrophyMasteryBonus(Rank);
  const int32 Legendary=bSchool?MoonfallFishing::LegendarySpecies(GetEffectiveProfessionActions(0),SchoolId,Event,FMath::RandRange(0,99),bBait):-1;
  const int32 BeforeCatch=GetProfessionActions(0);
  const int32 CatchRoll=FMath::RandRange(0,99);
  const bool bConsumeBait=bBait&&(GetBaitPreservationPercent()==0||
   !MoonfallProfessionProgress::PreserveBait(GetProfessionRank(5),FMath::RandRange(0,99)));
  const bool bCaught=MoonfallOceanCrafting::LandFish(Workshop,Gathering,Event,CatchRoll,
   bSchool?MoonfallFishing::SchoolSpecies(SchoolId):MoonfallRegionalFishing::Preferred(Province,Rank),
   bTrophy,Legendary,bConsumeBait);
  if(bCaught){
   if(bSchool)Schools[Bank]=NextSchool;
   Regions.Fish(Province);
   const FString Notice=GatheringAdvancement(0,BeforeCatch);
   if(!Notice.IsEmpty()){LastGatheringAdvancement=Notice;LastGatheringAdvancementAt=GetWorld()->GetTimeSeconds();}
  }
  bProfessionDirty|=bCaught;
  return bCaught;
 }
 int32 GetFishingBaitCount() const { return Workshop.Bait; }
 int32 GetFishingTrophyMasteryBonus() const {return MoonfallProfessionProgress::TrophyMasteryBonus(GetProfessionRank(0));}
 int32 GetFishingSchoolRecovery() const {return MoonfallProfessionProgress::FishingSchoolRecovery(GetProfessionRank(0));}
 int32 GetBaitPreservationPercent() const {return MoonfallProfessionProgress::BaitPreservationPercent(GetProfessionRank(5));}
 int32 GetLastFishSpecies() const { return Gathering.LastSpecies; }
 bool WasLastFishLegendary() const { return Gathering.LastLegendary; }
 int32 GetLegendaryFishCount() const { return Gathering.Legendaries(); }
 bool HasLegendaryFish(int32 Id) const { return Gathering.HasLegendary(Id); }
 FString GetLegendaryFishingGuidance(int32 Id,int32 Preferred=-2) const {
  const TCHAR* Names[]={TEXT("Dawncrest"),TEXT("Stormcoil"),TEXT("Abyssal Crown")};
  if(Id<0||Id>=MoonfallFishing::LegendaryCount)return FString();
  if(HasLegendaryFish(Id))return FString::Printf(TEXT("%s | FOUND"),Names[Id]);
  if(GetProfessionRank(0)<7)return FString::Printf(TEXT("%s | Fishing R7"),Names[Id]);
  if(!GetWorld()||!Gathering.CanCatch())return FString::Printf(TEXT("%s | unavailable"),Names[Id]);
  const auto P=MoonfallLegendaryFishingGuide::Find(Schools,GetWorld()->GetTimeSeconds(),Regions.Visited,GetEffectiveProfessionActions(0),Id,Preferred);
  if(P.Province==-2)return FString::Printf(TEXT("%s | no known school"),Names[Id]);
  const FString Place=MoonfallNorth::ValidZone(P.Province)?FString(UTF8_TO_TCHAR(MoonfallNorth::Zones[P.Province].Name)):FString(TEXT("Island"));
  return P.WaitSeconds==0.0?FString::Printf(TEXT("%s | %s now"),Names[Id],*Place):
      FString::Printf(TEXT("%s | %s in %.0fs"),Names[Id],*Place,FMath::CeilToDouble(P.WaitSeconds));
 }
 bool WasLastFishTrophy() const { return Gathering.LastTrophy; }
 int32 GetTrophyCatchCount() const { return Gathering.TrophyCatches; }
 int32 GetTrophySpeciesCount(int32 Id) const { return Gathering.Trophies(Id); }
 int32 GetDiscoveredFishSpecies() const { return Gathering.DiscoveredSpecies(); }
 int32 GetLifetimeSpeciesCount(int32 Id) const { return Gathering.Species(Id); }
 int32 GetOceanMaterialStock(int32 Id) const { return Workshop.RemainingMaterial(Id,Gathering); }
 int32 GetOceanFishCount(int32 Id) const { return Workshop.RemainingSpecies(Id,Gathering); }
 int32 GetOceanGatheringRank() const { return GetProfessionRank(6); }
 int32 GetProfessionActions(int32 Id) const {
  return Id==0?Gathering.Catches():Id==1?Gathering.Material(0):
   Id==2?Gathering.Material(1)+Gathering.Material(2)+Gathering.Material(3):
   Id==3?Workshop.CookingCrafts:Id==4?Workshop.AlchemyCrafts:Id==5?Workshop.SmithingCrafts:
   Id==6?Gathering.Materials():0;
 }
 int32 GetDiscoveredProfessionRecipes() const {
  return MoonfallProfessionProgress::ExpeditionRecipes(WreckClaims,CaveClaims,GrottoGear.Claims);
 }
 int32 GetEffectiveProfessionActions(int32 Id) const {
  return MoonfallProfessionProgress::EffectiveActions(GetProfessionActions(Id),Id==0?3:4,GetDiscoveredProfessionRecipes());
 }
 MoonfallProfessionProgress::FProgress GetProfessionProgress(int32 Id) const {
  return MoonfallProfessionProgress::Progress(Id,GetProfessionActions(Id),GetDiscoveredProfessionRecipes());
 }
 MoonfallProfessionProgress::FRankPlan GetProfessionRankPlan(int32 Id,int32 Target) const {
  return MoonfallProfessionProgress::PlanRank(Id,GetProfessionActions(Id),GetDiscoveredProfessionRecipes(),Target);
 }
 int32 GetProfessionRank(int32 Id) const {
  return GetProfessionProgress(Id).Rank;
 }
 int32 GetProvisions() const { return Workshop.Provisions; }
 int32 GetProvisionHealPercent() const {return MoonfallProfessionProgress::ProvisionHealPercent(GetProfessionRank(3));}
 int32 GetTonicDurationSeconds() const {return MoonfallProfessionProgress::TonicDurationSeconds(GetProfessionRank(4));}
 int32 GetRegionalContractCount() const { return Workshop.ContractCount(); }
 int32 NextRegionalContract() const {
  for(int32 I=0;I<MoonfallNorth::ZoneCount;++I)
   if(Regions.Complete(I)&&Workshop.CanDeliver(I,Gathering,GrottoGear)) return I;
  return -1;
 }
 bool DeliverRegionalContract(int32 Id) {
  const bool OK=HasAuthority()&&Regions.Complete(Id)&&Workshop.Deliver(Id,Gathering,GrottoGear);
  bProfessionDirty|=OK; return OK;
 }
 bool ConsumeProvision() { const bool OK=HasAuthority()&&Workshop.ConsumeProvision(); bProfessionDirty|=OK; return OK; }
 unsigned GetFormulaDiscoveryMask() const {return MoonfallOceanCrafting::TreasureMask(WreckClaims,CaveClaims,GrottoGear.Claims);}
 int32 GetRecoveredWorkshopFormulaCount() const {return 7*MoonfallProfessionProgress::CountBits(GetFormulaDiscoveryMask());}
 int32 GetLearnedWorkshopTreasureCount() const {
  return MoonfallOceanCrafting::LearnedTreasureCount(MoonfallProfessionProgress::RecipeRankLimit(GetDiscoveredProfessionRecipes()),GetFormulaDiscoveryMask());
 }
 void RecordRecipeDiscovery(unsigned Before){
  const unsigned After=GetFormulaDiscoveryMask();
  if(!GetWorld()||Before==After)return;
  const int OldRank=MoonfallProfessionProgress::RecipeRankLimit(MoonfallProfessionProgress::CountBits(Before));
  const int NewRank=MoonfallProfessionProgress::RecipeRankLimit(MoonfallProfessionProgress::CountBits(After));
  LastRecipeDiscoveryRank=NewRank>OldRank?NewRank:0;
  LastRecipeDiscoveryCount=0;
  LastOrdinaryRecipeGain=MoonfallOceanCrafting::OrdinaryCatalogGain(OldRank,NewRank);
  LastDiscoveryProfessionRankGains=0;
  LastDiscoveryAdvancedTracks=0;
  LastDiscoveryMasteries=0;
  const int OldFound=MoonfallProfessionProgress::CountBits(Before);
  const int NewFound=MoonfallProfessionProgress::CountBits(After);
  for(int Track=0;Track<MoonfallProfessionProgress::TrackCount;++Track){
   const int Gain=MoonfallProfessionProgress::DiscoveryRankGain(Track,GetProfessionActions(Track),OldFound,NewFound);
   if(Gain>0){
    LastDiscoveryProfessionRankGains+=Gain;++LastDiscoveryAdvancedTracks;
    const int BeforeRank=MoonfallProfessionProgress::Progress(Track,GetProfessionActions(Track),OldFound).Rank;
    LastDiscoveryMasteries+=MoonfallProfessionProgress::MasteryGain(BeforeRank,BeforeRank+Gain);
   }
  }
  for(int F=0;F<MoonfallOceanCrafting::FamilyCount;++F){
   const unsigned Newly=MoonfallOceanCrafting::NewlyLearnedTreasureMask(F,OldRank,Before,NewRank,After);
   LastLearnedTreasure[F]=Newly;
   LastRecipeDiscoveryCount+=MoonfallProfessionProgress::CountBits(Newly);
  }
  LastRecipeDiscoveryAt=GetWorld()->GetTimeSeconds();
 }
 unsigned GetRecentLearnedTreasureMask(int32 Family) const {
  return Family>=0&&Family<MoonfallOceanCrafting::FamilyCount?
   LastLearnedTreasure[Family]&MoonfallOceanCrafting::LearnedTreasureMask(Family,
    MoonfallProfessionProgress::RecipeRankLimit(GetDiscoveredProfessionRecipes()),GetFormulaDiscoveryMask()):0u;
 }
 unsigned LastLearnedTreasure[MoonfallOceanCrafting::FamilyCount]{};
 int32 LastRecipeDiscoveryRank=0,LastRecipeDiscoveryCount=0,LastOrdinaryRecipeGain=0;
 int32 LastDiscoveryProfessionRankGains=0,LastDiscoveryAdvancedTracks=0,LastDiscoveryMasteries=0;
 float LastRecipeDiscoveryAt=-1000.f;
 FString GetFormulaDiscoveryLabel(int32 Recipe) const {
  const int32 Source=MoonfallOceanCrafting::TreasureSource(Recipe);
  if(Source<0)return FString();
  const bool Known=MoonfallOceanCrafting::FormulaKnown(Recipe,GetFormulaDiscoveryMask());
  return FString::Printf(TEXT("%s %d | %s"),Source<2?TEXT("Wreck"):Source<4?TEXT("Cave"):TEXT("Grotto"),
   Source<2?Source+1:Source<4?Source-1:Source-3,Known?TEXT("Recovered"):TEXT("Find folio"));
 }
 bool IsOceanRecipeLearned(int32 Recipe) const {
  using namespace MoonfallOceanCrafting;
  if(!ValidRecipe(Recipe)||!FormulaKnown(Recipe,GetFormulaDiscoveryMask()))return false;
  const int Piece=ArmorPiece(Recipe);
  return RequiredRank(Recipe,Piece>=0?GrottoGear.Rarity(Piece):-1)<=MoonfallProfessionProgress::RecipeRankLimit(GetDiscoveredProfessionRecipes());
 }
 int32 LearnedOceanRecipeCount() const {
  int N=0;for(int I=0;I<MoonfallOceanCrafting::RecipeCount;++I)if(IsOceanRecipeLearned(I))++N;
  return N;
 }
 int32 LearnedOceanRecipeAt(int32 Index) const {
  if(Index<0)return -1;
  for(int I=0;I<MoonfallOceanCrafting::RecipeCount;++I)if(IsOceanRecipeLearned(I)&&Index--==0)return I;
  return -1;
 }
 int32 LearnedOceanRecipeIndex(int32 Recipe) const {
  int N=0;for(int I=0;I<MoonfallOceanCrafting::RecipeCount;++I)if(IsOceanRecipeLearned(I)){if(I==Recipe)return N;++N;}
  return -1;
 }
 int32 LearnedOceanPageCount() const {
  return FMath::Max(1,(LearnedOceanRecipeCount()+MoonfallOceanCrafting::RecipesPerPage-1)/MoonfallOceanCrafting::RecipesPerPage);
 }
 FString GetOceanAdvancementSummary(int32 Recipe) const {
  using namespace MoonfallProfessionProgress;
  const int Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  const int Actions=GetProfessionActions(Track),Found=GetDiscoveredProfessionRecipes();
  const auto P=Progress(Track,Actions,Found);
  switch(NextRequirement(Track,Actions,Found)){
   case NextRankNeed::Mastered:return TEXT("Rank 10 mastered");
   case NextRankNeed::Training:return FString::Printf(TEXT("R%d: %d training left"),P.Rank+1,P.Remaining);
   case NextRankNeed::Folio:return FString::Printf(TEXT("R%d: find folio"),P.Rank+1);
   case NextRankNeed::Both:return FString::Printf(TEXT("R%d: %d training + folio"),P.Rank+1,P.Remaining);
   default:return FString();
  }
 }
 FString GetOceanMasterySummary(int32 Recipe) const {
  using namespace MoonfallProfessionProgress;
  const int Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  const int Actions=GetProfessionActions(Track),Found=GetDiscoveredProfessionRecipes();
  if(Track<0||Actions<0)return FString();
  const auto P=Progress(Track,Actions,Found);
  const auto Plan=PlanNextMastery(Track,Actions,Found);
  if(!Plan.Valid)return FString::Printf(TEXT("R%d | Mastered"),P.Rank);
  const int R=Plan.TargetRank;
  return FString::Printf(TEXT("R%d: %d actions / %d folios | %s"),R,Plan.MissingActions,Plan.MissingFolios,*GetMasteryRewardLabel(Track,R));
 }
 FString GetMasteryRewardLabel(int32 Track,int32 R) const {
  using namespace MoonfallProfessionProgress;
  if(Track<0||Track>=TrackCount||R<1||R>MaxRank)return FString();
  return Track==0?FString::Printf(TEXT("+%d%% trophy"),TrophyMasteryBonus(R)):
   Track==1||Track==2?FString::Printf(TEXT("kit -%ds"),15+int(MoonfallOceanGathering::SpecialistKitBonus((R-1)*4,true))):
   Track==3?FString::Printf(TEXT("%d%% heal"),ProvisionHealPercent(R)):
   Track==4?FString::Printf(TEXT("%ds tonic"),TonicDurationSeconds(R)):
   Track==5?FString::Printf(TEXT("%d%% bait saved"),BaitPreservationPercent(R)):
   FString::Printf(TEXT("region -%ds"),int(MoonfallOceanGathering::RegionalRenewalBonus((R-1)*4,true)));
 }
 FString GetOceanBatchMasteryPreview(int32 Recipe,int32 Actions) const {
  using namespace MoonfallProfessionProgress;
  const int Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  if(Track<0||Actions<0||Actions>MoonfallOceanCrafting::MaxBatchCrafts)return FString();
  const auto F=ForecastActivity(Track,GetProfessionActions(Track),Actions,GetDiscoveredProfessionRecipes());
  switch(Outcome(F)){
   case ActivityOutcome::SupplyOnly:return TEXT(" | Supply only");
   case ActivityOutcome::Mastery:return FString::Printf(TEXT(" | R%d>%d Mastery: %s"),F.RankBefore,F.RankAfter,*GetMasteryRewardLabel(Track,F.RankAfter));
   case ActivityOutcome::Rank:return FString::Printf(TEXT(" | R%d>%d%s"),F.RankBefore,F.RankAfter,F.NeedsFolio?TEXT("; find folio"):TEXT(""));
   case ActivityOutcome::Maxed:return TEXT(" | R10 MAX");
   case ActivityOutcome::Banked:return FString::Printf(TEXT(" | +%d actions banked; find folio"),F.Actions);
   case ActivityOutcome::Progress:return FString::Printf(TEXT(" | +%d actions; R%d needs %d"),F.Actions,F.RankAfter+1,F.ActionsToNext);
   default:return FString();
  }
 }
 int32 GetOceanTrainingTarget(int32 Recipe) const {
  using namespace MoonfallOceanCrafting;
  const int Family=FormulaFamily(Recipe),Track=ProfessionTrack(Recipe);
  if(Family<0||Family>2||Track<0)return 0;
  return MoonfallProfessionProgress::MasteryTrainingTarget(Track,GetProfessionActions(Track),GetDiscoveredProfessionRecipes());
 }
 bool IsOceanMasteryTrainingTarget(int32 Recipe) const {
  using namespace MoonfallProfessionProgress;
  const int Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  const auto Plan=PlanNextMastery(Track,GetProfessionActions(Track),GetDiscoveredProfessionRecipes());
  return GetOceanTrainingTarget(Recipe)>0&&Plan.Valid&&Plan.MissingFolios==0;
 }
 bool IsOceanTrainingBankedTarget(int32 Recipe) const {
  using namespace MoonfallProfessionProgress;
  const int Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  return GetOceanTrainingTarget(Recipe)>0&&NextRequirement(Track,GetProfessionActions(Track),GetDiscoveredProfessionRecipes())==NextRankNeed::Both;
 }
 int32 RecommendOceanFormula(int32 Recipe,int32* PlannedQuantity=nullptr) const {
  if(PlannedQuantity)*PlannedQuantity=0;
  using namespace MoonfallOceanCrafting;
  if(!Generated(Recipe))return -1;
  const int Family=FormulaFamily(Recipe),Rank=GetProfessionRank(ProfessionTrack(Recipe));
  const int Immediate=RecommendFormula(Family,Rank,Guardians.Rank(),Workshop,Gathering,GrottoGear,GetFormulaDiscoveryMask(),GetOceanTrainingTarget(Recipe));
  if(Immediate>=0){
   if(PlannedQuantity)*PlannedQuantity=GetOceanRecommendedQuantity(Immediate,GetOceanRecipeQuote(Immediate));
   return Immediate;
  }
  if(!GetWorld())return -1;
  const double Now=GetWorld()->GetTimeSeconds();
  const unsigned Discovered=GetFormulaDiscoveryMask();
  const int Gatherable=RecommendGatherableFormula(Family,Rank,Guardians.Rank(),Workshop,Gathering,GrottoGear,Now,Regions.Visited,Discovered,&Schools,GetOceanTrainingTarget(Recipe),PlannedQuantity);
  if(Gatherable>=0)return Gatherable;
  const auto Renewal=RecommendRenewingFormula(Family,Rank,Guardians.Rank(),Workshop,Gathering,GrottoGear,Now,Regions.Visited,Discovered,&Schools,GetOceanTrainingTarget(Recipe));
  if(PlannedQuantity)*PlannedQuantity=Renewal.Quantity;
  return Renewal.Recipe;
 }
 MoonfallOceanCrafting::FQuote GetOceanRecipeQuote(int32 Recipe) const {
  const int32 Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  if(Track<0)return {};
  return MoonfallOceanCrafting::Quote(Workshop,Recipe,GetProfessionRank(Track),Guardians.Rank(),Gathering,GrottoGear,GetFormulaDiscoveryMask());
 }
 int32 GetOceanRecommendedQuantity(int32 Recipe,const MoonfallOceanCrafting::FQuote& Q) const {
  using namespace MoonfallOceanCrafting;
  return Q.Recipe==Recipe&&Q.Ready()?RecommendedQuantity(FormulaFamily(Recipe),Q.Available,GetOceanTrainingTarget(Recipe)):0;
 }
 MoonfallOceanCrafting::FBatchRequirements GetOceanBatchRequirements(int32 Recipe,int32 Count) const {
  return MoonfallOceanCrafting::BatchRequirements(Workshop,Recipe,Count,Gathering);
 }
 MoonfallOceanCrafting::FBatchPreview GetOceanBatchPreview(int32 Recipe,int32 Count,const MoonfallOceanCrafting::FQuote& Quote) const {
  return MoonfallOceanCrafting::PreviewBatch(Workshop,Recipe,Count,Quote,Gathering,GrottoGear);
 }
 MoonfallOceanCrafting::FBatchPreview GetOceanBatchPreview(int32 Recipe,int32 Count) const {
  return GetOceanBatchPreview(Recipe,Count,GetOceanRecipeQuote(Recipe));
 }
 FString GetOceanTrainingFeedback(int32 Recipe,int32 Before) const {
  const int Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  const auto Gain=MoonfallProfessionProgress::TrainingGain(Track,Before,GetProfessionActions(Track),GetDiscoveredProfessionRecipes());
  if(!Gain.Valid||Gain.Actions<=0)return FString();
  const TCHAR* Names[]={TEXT("Fishing"),TEXT("Herbalism"),TEXT("Mining"),TEXT("Cooking"),TEXT("Alchemy"),TEXT("Smithing"),TEXT("Gathering")};
  if(Gain.RankAfter>Gain.RankBefore)return FString::Printf(MoonfallProfessionProgress::MasteryGain(Gain.RankBefore,Gain.RankAfter)>0?TEXT(" | %s mastery rank %d -> %d"):TEXT(" | %s rank %d -> %d"),Names[Track],Gain.RankBefore,Gain.RankAfter);
  if(Gain.DiscoveryRequired)return FString::Printf(TEXT(" | +%d actions banked; find folio"),Gain.Actions);
  return FString::Printf(TEXT(" | +%d %s actions"),Gain.Actions,Names[Track]);
 }
 int32 GetOceanProjectedRank(int32 Recipe,int32 Actions) const {
  const int32 Track=MoonfallOceanCrafting::ProfessionTrack(Recipe);
  if(Track<0||Actions<0||Actions>MoonfallOceanCrafting::MaxBatchCrafts)return 0;
  const auto F=MoonfallProfessionProgress::ForecastActivity(Track,GetProfessionActions(Track),Actions,GetDiscoveredProfessionRecipes());
  return F.Valid?F.RankAfter:0;
 }
 FString GetOceanGatheringAdvice(const MoonfallOceanCrafting::FBatchRequirements& Need,int32 Preferred=-2) const {
  if(!GetWorld())return FString();
  const auto Route=MoonfallOceanCrafting::PlanSupplyItinerary(Need,Gathering,GetWorld()->GetTimeSeconds(),Regions.Visited,Preferred);
  unsigned RouteMask=0u;
  for(int I=0;I<Route.Count;++I){
   const int Province=Route.Stops[I].Province;
   if(Province>=-1&&Province<9)RouteMask|=1u<<(Province+1);
  }
  FString FishNote;
  if(Need.Valid&&Need.FishMissing>0){
   if(!Gathering.CanCatch()||Need.FishMissing>MoonfallOceanGathering::MaxSessionCatches-Gathering.Catches())FishNote=TEXT(" | Catch limit or invalid stock");
   else{
    const auto Fish=MoonfallFishing::RecommendFishingSupply(Schools,GetWorld()->GetTimeSeconds(),Regions.Visited,Need.FishMissing,Preferred);
    const auto Trip=MoonfallFishing::PlanFishingItinerary(Schools,GetWorld()->GetTimeSeconds(),Regions.Visited,Need.FishMissing,Preferred,RouteMask);
    const auto Name=[](int Province){
     return MoonfallNorth::ValidZone(Province)?FString(UTF8_TO_TCHAR(MoonfallNorth::Zones[Province].Name)):FString(TEXT("Island"));
    };
    if(Trip.Count>0){
     const FString First=Name(Trip.Provinces[0]);
     FishNote=FString::Printf(TEXT(" | Fish: %s (%d)"),*First,Trip.Units[0]);
     if(Trip.Count>1){
      const FString Second=Name(Trip.Provinces[1]);
      FishNote+=FString::Printf(TEXT(" > %s (%d)%s"),*Second,Trip.Units[1],Trip.Count>2?TEXT(" + more"):TEXT(""));
     }
     FishNote+=FString::Printf(TEXT(" | %d/%d school stock, %d extra stops"),Trip.Ready,Need.FishMissing,Trip.ExtraStops);
    }else if(Fish.Province!=-2){
     const FString Place=MoonfallNorth::ValidZone(Fish.Province)?FString(UTF8_TO_TCHAR(MoonfallNorth::Zones[Fish.Province].Name)):FString(TEXT("Island"));
     FishNote=Fish.Ready>0?FString::Printf(TEXT(" | Fish: %s (%d school stock)"),*Place,Fish.Ready):
      FString::Printf(TEXT(" | Fish: %s %.0fs"),*Place,FMath::CeilToDouble(Fish.NextSeconds));
    }else FishNote=TEXT(" | Go fishing");
    const auto Forecast=MoonfallFishing::ForecastFishingRenewal(Schools,GetWorld()->GetTimeSeconds(),Regions.Visited,Need.FishMissing);
    if(Forecast.Ready<Need.FishMissing){
     if(Forecast.CompleteSeconds>0.0)FishNote+=FString::Printf(TEXT(" | school stock in %.0fs"),FMath::CeilToDouble(Forecast.CompleteSeconds));
     else if(Forecast.Future>0)FishNote+=FString::Printf(TEXT(" | +%d school stock, next %.0fs"),Forecast.Future,FMath::CeilToDouble(Forecast.NextSeconds));
    }
   }
  }
  const auto Renewal=MoonfallOceanCrafting::ForecastSupplyRenewal(Need,Route,Gathering,GetWorld()->GetTimeSeconds(),Regions.Visited);
  const FString RenewalNote=Renewal.CompleteSeconds>=0.0?FString::Printf(TEXT(" | remaining ready in %.0fs"),FMath::CeilToDouble(Renewal.CompleteSeconds)):
   Renewal.NextSeconds>=0.0?FString::Printf(TEXT(" | +%d renew, next %.0fs"),Renewal.FutureUnits,FMath::CeilToDouble(Renewal.NextSeconds)):FString();
  if(Route.Count>1){
   const int First=Route.Stops[0].Province,Second=Route.Stops[1].Province;
   const FString FirstName=MoonfallNorth::ValidZone(First)?FString(UTF8_TO_TCHAR(MoonfallNorth::Zones[First].Name)):FString(TEXT("Island"));
   const FString SecondName=MoonfallNorth::ValidZone(Second)?FString(UTF8_TO_TCHAR(MoonfallNorth::Zones[Second].Name)):FString(TEXT("Island"));
   return FString::Printf(TEXT(" | %s > %s%s | %d/%d ready"),*FirstName,*SecondName,Route.Count>2?TEXT(" + more"):TEXT(""),Route.ReadyUnits,Route.MissingUnits)+RenewalNote+FishNote;
  }
  if(Route.Count==1){
   const auto& Trip=Route.Stops[0];
   const FString Place=MoonfallNorth::ValidZone(Trip.Province)?FString(UTF8_TO_TCHAR(MoonfallNorth::Zones[Trip.Province].Name)):FString(TEXT("Island"));
   if(Trip.ReadyTypes==1){
    const TCHAR* Names[]={TEXT("kelp"),TEXT("pearls"),TEXT("coral"),TEXT("salt")};
    for(int I=0;I<4;++I)if(Trip.Ready[I]>0)
     return FString::Printf(TEXT(" | %s: %d/%d %s ready"),*Place,Trip.Ready[I],Need.Missing[I],Names[I])+RenewalNote+FishNote;
   }
   return FString::Printf(TEXT(" | %s: %d/%d materials ready"),*Place,Trip.ReadyUnits,Trip.MissingUnits)+RenewalNote+FishNote;
  }
  const auto Regional=MoonfallOceanCrafting::GatherNextRegional(Need,Gathering,GetWorld()->GetTimeSeconds(),Regions.Visited,Preferred);
  const auto& Advice=Regional.Advice;
  if(Advice.Material<0)return RenewalNote+FishNote;
  const TCHAR* Names[]={TEXT("kelp"),TEXT("pearls"),TEXT("coral"),TEXT("salt")};
  const FString Place=MoonfallNorth::ValidZone(Regional.Province)?FString(UTF8_TO_TCHAR(MoonfallNorth::Zones[Regional.Province].Name)):FString(TEXT("Island"));
  return Advice.ReadyNodes>0?FString::Printf(TEXT(" | %s: %s ready"),*Place,Names[Advice.Material])+FishNote:
   FString::Printf(TEXT(" | %s: %s %.0fs"),*Place,Names[Advice.Material],Advice.NextSeconds)+FishNote;
 }
 FString GetOceanRecipeBlocker(int32 Recipe,const MoonfallOceanCrafting::FQuote& Q,int32 Preferred=-2) const {
  if(Q.Recipe!=Recipe)return TEXT("Invalid recipe");
  if(Q.Ready())return FString();
  if(!Q.Valid)return TEXT("Invalid recipe");
  if(Q.DiscoveryLocked)return GetFormulaDiscoveryLabel(Recipe);
  if(Q.RankLocked){
   const auto Plan=GetProfessionRankPlan(MoonfallOceanCrafting::ProfessionTrack(Recipe),Q.Required);
   if(!Plan.Valid)return FString::Printf(TEXT("Requires rank %d"),Q.Required);
   if(Plan.MissingFolios>0&&Plan.MissingActions>0)
    return FString::Printf(TEXT("R%d: %d folios + %d actions"),Q.Required,Plan.MissingFolios,Plan.MissingActions);
   if(Plan.MissingFolios>0)return FString::Printf(TEXT("R%d: find %d folio(s)"),Q.Required,Plan.MissingFolios);
   return FString::Printf(TEXT("R%d: %d training actions"),Q.Required,Plan.MissingActions);
  }
  if(Q.HuntLocked)return TEXT("Requires veteran hunt rank");
  if(Q.MissingGear)return TEXT("Recover Tidebound gear first");
  if(Q.MaxRarity)return TEXT("Maximum rarity reached");
  if(Q.TrainingUnavailable)return TEXT("Profession counter limit or invalid stock");
  if(Q.MissingMaterials||Q.MissingFish){
   const TCHAR* Names[]={TEXT("kelp"),TEXT("pearls"),TEXT("coral"),TEXT("salt")};
   FString Need=TEXT("Need:");
   for(int32 I=0;I<4;++I)if(Q.MissingMaterials&(1u<<I))Need+=FString::Printf(TEXT(" %d %s"),FMath::Max(1,MoonfallOceanCrafting::MaterialCost(Recipe,I)-Workshop.RemainingMaterial(I,Gathering)),Names[I]);
   if(Q.MissingFish)Need+=TEXT(" fish");return Need+GetOceanGatheringAdvice(GetOceanBatchRequirements(Recipe,1),Preferred);
  }
  return Q.OutputFull?FString(TEXT("Output storage full")):FString(TEXT("Craft unavailable"));
 }
 FString GetOceanRecipeBlocker(int32 Recipe) const {return GetOceanRecipeBlocker(Recipe,GetOceanRecipeQuote(Recipe));}
 FString GetOceanBatchBlocker(int32 Recipe,int32 Count,const MoonfallOceanCrafting::FQuote& Q,int32 Preferred=-2) const {
  using namespace MoonfallOceanCrafting;
  if(Q.Recipe!=Recipe||!Q.Valid||!BatchRecipe(Recipe)||Count<1||Count>MaxBatchCrafts)return TEXT("Invalid batch");
  if(Q.RankLocked||Q.DiscoveryLocked||Q.HuntLocked)return GetOceanRecipeBlocker(Recipe,Q);
  if(!Workshop.CanRecordCrafts(Recipe,Count))return TEXT("Profession counter limit or invalid stock");
  const int Limit=EmptyStorageBatchLimit(Recipe);
  if(Count>Limit)return FString::Printf(TEXT("Max x%d even with empty storage"),Limit);
  const auto Need=GetOceanBatchRequirements(Recipe,Count);
  const TCHAR* Names[]={TEXT("kelp"),TEXT("pearls"),TEXT("coral"),TEXT("salt")};
  FString Missing;
  for(int I=0;I<4;++I)if(Need.Missing[I]>0)Missing+=FString::Printf(TEXT(" %d %s"),Need.Missing[I],Names[I]);
  if(Need.FishMissing>0)Missing+=FString::Printf(TEXT(" %d fish"),Need.FishMissing);
  if(!Need.Valid)return TEXT("Invalid ingredient stock");
  if(!Missing.IsEmpty())return FString(TEXT("Need:"))+Missing+GetOceanGatheringAdvice(Need,Preferred);
  const int Space=MissingBatchSpace(Workshop,Recipe,Count,GrottoGear);
  if(Space>0)return FString::Printf(TEXT("Free %d output space"),Space);
  if(Space<0)return TEXT("Invalid output stock");
  if(Count>Q.Available)return FString::Printf(TEXT("Requested x%d | Available x%d"),Count,Q.Available);
  return TEXT("Craft unavailable");
 }
 FString GetOceanBatchBlocker(int32 Recipe,int32 Count) const {
  return GetOceanBatchBlocker(Recipe,Count,GetOceanRecipeQuote(Recipe));
 }
 bool CraftOceanRecipe(int32 Recipe) { const bool OK=HasAuthority()&&GetWorld()&&!GetWorld()->IsPaused()
      &&GetOceanRecipeQuote(Recipe).Ready()&&Workshop.Craft(Recipe,Gathering,GrottoGear); bProfessionDirty|=OK; return OK; }
 int32 GetOceanRecipeBatchCount(int32 Recipe) const { return MoonfallOceanCrafting::BatchRecipe(Recipe)?GetOceanRecipeQuote(Recipe).Available:0; }
 bool CraftOceanRecipeBatch(int32 Recipe,int32 Count) {
  const bool OK=HasAuthority()&&GetWorld()&&!GetWorld()->IsPaused()
      &&Count>=2&&Count<=GetOceanRecipeBatchCount(Recipe)&&Workshop.CraftBatch(Recipe,Count,Gathering,GrottoGear);
  bProfessionDirty|=OK; return OK;
 }
 bool CanCraftOceanRecipe(int32 Recipe) const { return GetOceanRecipeQuote(Recipe).Ready(); }
 bool HasOceanCraftMaterial(int32 Id) const { return Workshop.HasMaterial(Id,Gathering); }
 int32 GetAvailableOceanMaterials() const { return Workshop.AvailableMaterials(Gathering); }
 int32 GetAvailableOceanFish() const { return Workshop.RemainingFish(Gathering); }
private:
 bool bProfessionDirty=false,bProfessionSaveBlocked=false,bProfessionSaveEnabled=false;
 int64 ProfessionSequence=0;
 FTimerHandle ProfessionSaveTimer;
 void LoadProfessions();
 void FlushProfessions();
 // One neutral bank and one per authored northern province.
 static int32 SchoolBank(int32 Province) { return MoonfallRegionalFishing::Valid(Province)?Province+1:0; }
 MoonfallFishing::FSchoolStock Schools[MoonfallNorth::ZoneCount+1];
 MoonfallRegionalDiscovery::FProgress Regions;
 MoonfallOceanCrafting::FWorkshop Workshop;
 MoonfallOceanGathering::FCollection Gathering;
 MoonfallOceanEvents::FSightings Sightings;
 MoonfallIslandQuest::FJournal IslandJournal;
 uint8 CaveClaims=0;
 uint8 WreckClaims=0;
 MoonfallAquaticRewards::FSessionGear GrottoGear;
 MoonfallAquaticRewards::FGuardianJournal Guardians;
};
