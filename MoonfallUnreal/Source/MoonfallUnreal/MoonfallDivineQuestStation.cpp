#include "MoonfallDivineQuestStation.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallEnemy.h"
#include "MoonfallAgeOfGods.h"
#include "MoonfallDivineCombat.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
namespace Age = MoonfallAgeOfGods;
AMoonfallDivineQuestStation::AMoonfallDivineQuestStation(){
 PrimaryActorTick.bCanEverTick=false;
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("QuestRoot"));
}
bool AMoonfallDivineQuestStation::CompleteAuthoredInteraction(AMoonfallHeroPawn* Hero){
 return IsValid(Hero)&&Hero->CommitDivineCampaignStation(this);
}
int32 AMoonfallHeroPawn::GetDivineCampaignRecord(int32 GodIndex) const {
 if(GodIndex<0||GodIndex>=4)return -1;
 if(DivineCampaignRecords.Num()==0)return 0;
 return DivineCampaignRecords.Num()==4?DivineCampaignRecords[GodIndex]:-1;
}
FString AMoonfallHeroPawn::GetDivineCampaignObjective(int32 GodIndex) const {
 Age::Record r;
 if(!Age::Decode(GetDivineCampaignRecord(GodIndex),r))return FString();
 return FString(UTF8_TO_TCHAR(Age::Objective(r,static_cast<Age::God>(GodIndex))));
}
FString AMoonfallHeroPawn::GetDivineCampaignNews(int32 GodIndex) const {
 Age::Record r;
 if(!Age::Decode(GetDivineCampaignRecord(GodIndex),r)||r.Stage==Age::Phase::Hidden)return FString();
 return FString(UTF8_TO_TCHAR(Age::Response(r).News));
}
int32 AMoonfallHeroPawn::GetDivineWarState() const {
 std::array<Age::Record,4> records{};
 for(int i=0;i<4;++i)if(!Age::Decode(GetDivineCampaignRecord(i),records[i]))return -1;
 return static_cast<int32>(Age::Summarize(records).State);
}
bool AMoonfallHeroPawn::CommitDivineCampaignStation(const AMoonfallDivineQuestStation* Station){
 if(!IsValid(Station)||!Station->HasAuthority()||Station->IsActorBeingDestroyed()||
    Station->GetWorld()!=GetWorld()||!Station->bQuestStationEnabled||
    GetActorLocation().ContainsNaN()||Station->GetActorLocation().ContainsNaN()||
    FVector::DistSquared(GetActorLocation(),Station->GetActorLocation())>FMath::Square(300.0))return false;
 if(Station->EventIndex==5)return Station->ChoiceIndex==0&&ClaimDivineCampaignReward(Station->GodIndex);
 return CommitDivineCampaignEvent(Station->GodIndex,Station->EventIndex,Station->ChoiceIndex,false);
}
bool AMoonfallHeroPawn::RecordDivineCampaignVictory(const AMoonfallEnemy* Enemy){
 if(!IsValid(Enemy)||Enemy->GetWorld()!=GetWorld()||!Enemy->HasAuthority()||
    Enemy->IsActorBeingDestroyed()||!Enemy->bBoss||!FMath::IsFinite(Enemy->Health)||
    Enemy->Health>0.f||!Enemy->ActorHasTag(FName(TEXT("MoonfallDivineCampaignBoss"))))return false;
 // Restrict to canonical IDs verified on the current base. Remaining gods
 // require their actual encounter integration and must not inherit this proof.
 int32 GodIndex=INDEX_NONE;
 for(int32 I=0;I<static_cast<int32>(Age::EncounterIds.size());++I){
  if(Enemy->DivineBossId==FName(UTF8_TO_TCHAR(Age::EncounterIds[I]))){GodIndex=I;break;}
 }
 if(!Age::VictoryIntegrated(GodIndex))return false;
 return CommitDivineCampaignEvent(GodIndex,static_cast<int32>(Age::Event::Resolve),0,true);
}
bool AMoonfallHeroPawn::CommitDivineCampaignEvent(int32 GodIndex,int32 EventIndex,int32 ChoiceIndex,bool bBossDefeated){
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!IsPlayerControlled()||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||!FMath::IsFinite(Health)||Health<=0.f||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||
    bEquipBestInProgress||bTalentAllocationInProgress||
    GodIndex<0||GodIndex>=4||EventIndex<0||EventIndex>4||ChoiceIndex<0||ChoiceIndex>3)return false;
 Age::Record r;
 if(!Age::Decode(GetDivineCampaignRecord(GodIndex),r))return false;
 const auto event=static_cast<Age::Event>(EventIndex);
 if(bBossDefeated&&(event!=Age::Event::Resolve||r.Decision!=Age::Choice::Defy))return false;
 const Age::Evidence proof{true,bBossDefeated,!bBossDefeated&&event==Age::Event::Resolve,
     !bBossDefeated&&event==Age::Event::Witness};
 if(!Age::Advance(r,event,proof,static_cast<Age::Choice>(ChoiceIndex)))return false;
 const TArray<int32> Previous=DivineCampaignRecords;
 if(DivineCampaignRecords.Num()==0)DivineCampaignRecords.Init(0,4);
 DivineCampaignRecords[GodIndex]=Age::Encode(r);
 if(!SaveWorldProgress()){DivineCampaignRecords=Previous;return false;}
 return true;
}

bool AMoonfallHeroPawn::IsDivineRewardClaimed(int32 GodIndex) const {
 return GodIndex>=0&&GodIndex<4&&Age::Claimed(DivineRewardClaims,static_cast<Age::God>(GodIndex));
}
bool AMoonfallHeroPawn::ClaimDivineCampaignReward(int32 GodIndex){
 if(GodIndex<0||GodIndex>=4||!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||
    !IsPlayerControlled()||UGameplayStatics::GetPlayerPawn(this,0)!=this||
    !FMath::IsFinite(Health)||Health<=0.f||Level<1||Level>100||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||
    bEquipBestInProgress||bTalentAllocationInProgress||!HasAlignedInventoryInstances()||
    InventoryItemCodes.Num()>=10000||!HasBagRoom())return false;
 std::array<Age::Record,4> records{};
 for(int i=0;i<4;++i)if(!Age::Decode(GetDivineCampaignRecord(i),records[i]))return false;
 const auto god=static_cast<Age::God>(GodIndex);
 if(!ValidateDivineWeaponInstances(DivineRewardClaims,DivineWeaponInstances,BagInstanceIds,InventoryItemCodes,VaultInstanceIds,VaultItemCodes,NextInventoryInstanceId))return false;
 const int NextClaims=Age::Claim(DivineRewardClaims,god,records,true);
 if(NextClaims<0)return false;
 const int Code=MoonfallEquipmentLayout::EncodeFullItem(0,Age::RewardTrait(god),5,
     MoonfallAttributes::LootTier(Level,false,true));
 if(!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Equip))return false;
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 const int64 OldNextId=NextInventoryInstanceId;
 const int64 Instance=AllocateInventoryInstanceId();
 if(Instance<=0)return false;
 const int OldClaims=DivineRewardClaims;
 const TArray<int64> OldRelics=DivineWeaponInstances;
 const int OldSelection=InventorySelection;
 const int Added=InventoryItemCodes.Add(Code);
 BagInstanceIds.Add(Instance);
 DivineRewardClaims=NextClaims;
 if(DivineWeaponInstances.Num()==0)DivineWeaponInstances.Init(0,4);
 DivineWeaponInstances[GodIndex]=Instance;
 MarkEquipmentInventoryDirty();
 if(!SaveWorldProgress()){
  InventoryItemCodes.RemoveAt(Added);
  BagInstanceIds.RemoveAt(Added);
  NextInventoryInstanceId=OldNextId;
  DivineRewardClaims=OldClaims;
  DivineWeaponInstances=OldRelics;
  MarkEquipmentInventoryDirty();
  InventorySelection=OldSelection;
  return false;
 }
 ReconcileCraftedInventorySelection();
 SecondsSinceLastWorldSave=0.f;
 return true;
}

bool AMoonfallHeroPawn::ValidateDivineWeaponInstances(int32 Claims,const TArray<int64>& Relics,
 const TArray<int64>& BagIds,const TArray<int32>& BagCodes,const TArray<int64>& VaultIds,
 const TArray<int32>& VaultCodes,int64 NextId){
 if(Claims<0||Claims>15||NextId<=0)return false;
 if(Relics.Num()==0)return true; // Legacy claims have no known item identity.
 if(Relics.Num()!=4||BagIds.Num()!=BagCodes.Num()||VaultIds.Num()!=VaultCodes.Num())return false;
 std::array<std::int64_t,4> Ids{};
 for(int i=0;i<4;++i)Ids[i]=Relics[i];
 if(!Age::ValidRelicIds(Claims,Ids,NextId))return false;
 for(int i=0;i<4;++i){
  const int64 Id=Relics[i];
  if(Id==0)continue;
  const int Bag=BagIds.Find(Id),Vault=VaultIds.Find(Id);
  if((Bag==INDEX_NONE)==(Vault==INDEX_NONE))return false;
  const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Bag!=INDEX_NONE?BagCodes[Bag]:VaultCodes[Vault]);
  if(!Item.IsValid()||Item.Slot!=0||Item.Rarity!=5)return false;
 }
 return true;
}
bool AMoonfallHeroPawn::IsDivineWeaponInstance(int64 InstanceId) const{
 return InstanceId>0&&DivineWeaponInstances.Num()==4&&DivineWeaponInstances.Contains(InstanceId);
}
FString AMoonfallHeroPawn::GetDivineWeaponName(int64 InstanceId) const{
 if(!IsDivineWeaponInstance(InstanceId))return FString();
 const int Index=DivineWeaponInstances.Find(InstanceId);
 if(Index<0||Index>=4||!IsDivineRewardClaimed(Index))return FString();
 return FString(UTF8_TO_TCHAR(Age::Quests[Index].Relic));
}
FString AMoonfallHeroPawn::GetBagWeaponLabel(int32 BagIndex) const{
 if(!InventoryItemCodes.IsValidIndex(BagIndex))return FString();
 const FString Name=GetDivineWeaponName(GetBagItemInstanceId(BagIndex));
 return Name.IsEmpty()?GetWeaponItemLabel(InventoryItemCodes[BagIndex]):Name;
}

int32 AMoonfallHeroPawn::GetEquippedDivineWeaponIndex() const{
 const int64 Id=WornRuneInstanceIds[0];
 if(!IsDivineWeaponInstance(Id)||!HasAlignedInventoryInstances())return INDEX_NONE;
 const int Index=DivineWeaponInstances.Find(Id);
 if(Index<0||Index>=4||!IsDivineRewardClaimed(Index))return INDEX_NONE;
 const int Bag=BagInstanceIds.Find(Id);
 const int Code=GetEquipmentSlotCode(0);
 if(Code<=0||!InventoryItemCodes.IsValidIndex(Bag)||InventoryItemCodes[Bag]!=Code)return INDEX_NONE;
 const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Code);
 return Item.IsValid()&&Item.Slot==0&&Item.Rarity==5?Index:INDEX_NONE;
}
FString AMoonfallHeroPawn::GetDivineWeaponAbilityText(int32 BagIndex) const{
 const int64 Id=GetBagItemInstanceId(BagIndex);
 if(!IsDivineWeaponInstance(Id))return FString();
 const int Relic=DivineWeaponInstances.Find(Id);
 if(!MoonfallDivineCombat::Valid(Relic)||!IsDivineRewardClaimed(Relic))return FString();
 const auto& P=MoonfallDivineCombat::Profiles[Relic];
 return FString::Printf(TEXT("%s: %s"),UTF8_TO_TCHAR(P.Ability),UTF8_TO_TCHAR(P.Description));
}
