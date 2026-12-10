#include "MoonfallHeroPawn.h"
#include "MoonfallLocalVoice.h"
#include "MoonfallLocalDialogueAI.h"
#include "MoonfallGeminiScene.h"
#include "MoonfallVoiceDialoguePolicy.h"
#include "MoonfallNpcDialogueContext.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Containers/Ticker.h"
#include "MoonfallGeneratedRecipes.h"
#include "MoonfallMasterMenu.h"
#include "MoonfallCurrencyLayout.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallLunarRuneReward.h"
#include "MoonfallLunarEquipment.h"
#include "MoonfallLunarCombat.h"
#include "MoonfallChampionLegacy.h"
#include "MoonfallSanctuarySeal.h"
#include "MoonfallCombatHUD.h"
#include "MoonfallActorRigComponent.h"
#include "Engine/SkeletalMesh.h"
#include "MoonfallMoney.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "MoonfallRegionalFishing.h"
#include "MoonfallRegionalAtlas.h"
#include "MoonfallStrongholdTravel.h"
#include "MoonfallProfessionUI.h"
#include "MoonfallFishingCastPolicy.h"
#include "MoonfallGearAdvisorPolicy.h"
#include "MoonfallForgeForecast.h"
#include "MoonfallQuestXP.h"
#include "MoonfallQuestJournal.h"
#include "MoonfallImpactFeedback.h"
#include "Misc/GuardValue.h"
#include "MoonfallTalentWeb.h"
#include "MoonfallChronicle.h"
#include "MoonfallChronicleUI.h"
#include "MoonfallSpellBook.h"
#include "MoonfallPersistentSave.h"
#include "MoonfallJourneyGearRewards.h"
#include "MoonfallJourneyMenu.h"
#include "MoonfallMasterySave.h"
#include "MoonfallMasteryOrb.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "MoonfallPhysiqueRules.h"
#include "Animation/Skeleton.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "MoonfallAttackOutcome.h"
#include "MoonfallCombatSoundIdentity.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/EngineVersion.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PhysicsVolume.h"
namespace { int32 ResolveFishingProvince(const APhysicsVolume* Volume); }
#include "MoonfallWaterRules.h"
#include "MoonfallAquaticProfiles.h"
#include "MoonfallWaterCurrent.h"
#include "MoonfallAirPocket.h"
#include "MoonfallGrottoTreasure.h"
#include "NavigationInvokerComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/Engine.h"
#include "HAL/PlatformTime.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "RenderingThread.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"
#include "Interfaces/IPluginManager.h"
#include "MoonfallEnemy.h"
#include "MoonfallDivineAbilities.h"
#include "MoonfallCouncilPolicy.h"
#include "MoonfallDivineCouncil.h"
#include "MoonfallDungeonLayout.h"
#include "MoonfallArena.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallLivingWorldSubsystem.h"
#include "MoonfallCheckpointShrine.h"
#include "MoonfallGroundLoot.h"
#include "MoonfallLootPickupPolicy.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MoonfallCreatorPalette.h"
#include "MoonfallCreatorHair.h"
#include "MoonfallCreatorMarkings.h"
#include "MoonfallCreatorFit.h"
#include "MoonfallCreatorReadiness.h"
#include "Math/RotationMatrix.h"
#include "Math/RandomStream.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AlphaBlend.h"
#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"
#include "CollisionShape.h"
// Equipment stats are intentionally derived from equipped codes, never the
// inventory list: carrying loot cannot accidentally grant combat bonuses.
// Ignore malformed codes so externally edited Blueprint state fails closed.
namespace {
bool IsMasteryCheckpointPreview() {
#if WITH_EDITOR
 return FParse::Param(FCommandLine::Get(),TEXT("MoonfallMasteryPreview"));
#else
 return false;
#endif
}

AMoonfallUnrealGameMode* MasteryPreviewMode(UWorld* World) {
 if(!IsMasteryCheckpointPreview()||!World||World->GetNetMode()!=NM_Standalone)return nullptr;
 auto* Mode=World->GetAuthGameMode<AMoonfallUnrealGameMode>();
 return IsValid(Mode)&&!Mode->IsActorBeingDestroyed()
     &&!Mode->IsA(AMoonfallNorthPreviewGameMode::StaticClass())?Mode:nullptr;
}
namespace InventoryDisplay {
 static const TCHAR* Slots[]={TEXT("Weapon"),TEXT("Armor"),TEXT("Accessory"),TEXT("Head"),TEXT("Shoulders"),TEXT("Hands"),TEXT("Legs"),TEXT("Feet"),TEXT("Ring 1"),TEXT("Neck"),TEXT("Back"),TEXT("Wrists"),TEXT("Waist"),TEXT("Ring 2"),TEXT("Trinket 2"),TEXT("Off-hand"),TEXT("Ring 3"),TEXT("Ring 4"),TEXT("Ring 5"),TEXT("Ring 6"),TEXT("Ring 7"),TEXT("Ring 8"),TEXT("Ring 9"),TEXT("Ring 10")};
 static const TCHAR* Rarities[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Emerald"),TEXT("Legendary")};
 static const TCHAR* Traits[]={TEXT("None"),TEXT("Force"),TEXT("Ward"),TEXT("Focus")};
 static_assert(UE_ARRAY_COUNT(Slots)==MoonfallEquipmentLayout::FullSlotCount,"Search slots must match equipment layout");
 const TCHAR* SlotName(int32 Slot) {
  if(Slot<0||Slot>=UE_ARRAY_COUNT(Slots))return TEXT("Unknown");
  return MoonfallEquipmentLayout::IsRingSlot(Slot)&&MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount?TEXT("Ring"):Slots[Slot];
 }
 FString Describe(int32 Code) {
  const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Code);
  if(!Item.IsValid()||Item.Slot<0||Item.Slot>=UE_ARRAY_COUNT(Slots)||Item.Rarity<0||Item.Rarity>=UE_ARRAY_COUNT(Rarities)||Item.Trait<0||Item.Trait>=UE_ARRAY_COUNT(Traits))return TEXT("Invalid item");
  return FString::Printf(TEXT("%s T%d %s %s"),SlotName(Item.Slot),Item.Tier,Rarities[Item.Rarity],Traits[Item.Trait]);
 }
}
// HUD shows only a fallback message below these inventory viewport dimensions.
bool HasVisibleInventoryPointerSurface(const AController* Controller)
{
 const auto* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) return false;
 int32 W=0,H=0;
 PC->GetViewportSize(W,H);
 return W>=304 && H>=304;
}
// Decode only the expected slot. Equipped fields can contain stale or
// externally edited data; they must not grant combat bonuses.
bool DecodeEquippedItem(int32 Code, int32 ExpectedSlot,
                        int32& OutTrait, int32& OutRarity, int32& OutTier)
{
 // Accept only canonical codes for active player equipment slots.
 if (ExpectedSlot < 0 || ExpectedSlot >= MoonfallEquipmentLayout::ActiveSlotCount
     || !(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount
         ? MoonfallEquipmentLayout::CanWearFullItem(Code,ExpectedSlot,MoonfallEquipmentLayout::ActiveSlotCount)
         : MoonfallEquipmentLayout::ValidFullItem(Code, ExpectedSlot))) return false;
 const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(Code);
 const int32 Trait = Decoded.Trait;
 const int32 Rarity = Decoded.Rarity;
 const int32 Tier = Decoded.Tier;
 OutTrait = Trait;
 OutRarity = Rarity;
 OutTier = Tier;
 return true;
}
int32 ValidEquippedTier(int32 Code, int32 Slot)
{
 int32 Trait = 0, Rarity = 0, Tier = 0;
 return DecodeEquippedItem(Code, Slot, Trait, Rarity, Tier) ? Tier : 0;
}
int32 ValidEquippedRarity(int32 Code, int32 Slot)
{
 int32 Trait = 0, Rarity = 0, Tier = 0;
 return DecodeEquippedItem(Code, Slot, Trait, Rarity, Tier) ? Rarity : 0;
}
float ValidEquippedTraitRarity(int32 Code, int32 Slot, int32 ExpectedTrait)
{
 int32 Trait = 0, Rarity = 0, Tier = 0;
 return DecodeEquippedItem(Code, Slot, Trait, Rarity, Tier) && Trait == ExpectedTrait
   ? static_cast<float>(Rarity) : 0.f;
}
}

namespace {
// One validated snapshot for previews and batch equip. Inactive slots remain
// zero until their runtime storage, stats, loot and persistence are enabled.
MoonfallEquipmentLayout::FLoadout ReadOwnedEquipmentLoadout(const AMoonfallHeroPawn& Hero)
{
 MoonfallEquipmentLayout::FLoadout Equipped{};
 // This legacy helper returns nine positions even after the full layout activates.
 for (int32 Slot = 0; Slot < MoonfallEquipmentLayout::ActiveSlotCount && Slot < MoonfallEquipmentLayout::SlotCount; ++Slot)
  Equipped[Slot] = Hero.GetEquipmentSlotCode(Slot);
 return Equipped;
}
}

int32 AMoonfallHeroPawn::GetRawEquipmentSlotCode(int32 Slot) const
{
 switch (Slot) {
  case 0: return EquippedWeaponCode;
  case 1: return EquippedArmorCode;
  case 2: return EquippedAccessoryCode;
  default: break;
 }
 static_assert(UE_ARRAY_COUNT(ExtraEquippedCodes)==MoonfallEquipmentLayout::FullSlotCount-MoonfallEquipmentLayout::LegacySlotCount,
     "Extra equipment storage must match the canonical layout");
 if (Slot < MoonfallEquipmentLayout::LegacySlotCount || Slot >= MoonfallEquipmentLayout::FullSlotCount) return 0;
 return ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount];
}

bool AMoonfallHeroPawn::ValidateInventoryInstances(const TArray<int64>& Bag,const TArray<int64>& Vault,
    int32 BagCount,int32 VaultCount,int64 Next)
{
 if(Next<1||Bag.Num()!=BagCount||Vault.Num()!=VaultCount||BagCount>10000||VaultCount>MoonfallMoney::VaultMax)return false;
 TSet<int64> Seen;
 Seen.Reserve(BagCount+VaultCount);
 for(const auto* List:{&Bag,&Vault})
  for(int64 Id:*List){
   if(Id<=0||Id>=Next||Seen.Contains(Id))return false;
   Seen.Add(Id);
  }
 return true;
}
bool AMoonfallHeroPawn::HasAlignedInventoryInstances() const{
 return BagInstanceIds.Num()==InventoryItemCodes.Num()&&VaultInstanceIds.Num()==VaultItemCodes.Num();
}
int64 AMoonfallHeroPawn::AllocateInventoryInstanceId(){
 return NextInventoryInstanceId>0&&NextInventoryInstanceId<MAX_int64?NextInventoryInstanceId++:0;
}
void AMoonfallHeroPawn::InitializeLegacyInventoryInstances(){
 BagInstanceIds.Reset();VaultInstanceIds.Reset();NextInventoryInstanceId=1;
 for(int32 I=0;I<InventoryItemCodes.Num();++I)BagInstanceIds.Add(AllocateInventoryInstanceId());
 for(int32 I=0;I<VaultItemCodes.Num();++I)VaultInstanceIds.Add(AllocateInventoryInstanceId());
}
int64 AMoonfallHeroPawn::GetBagItemInstanceId(int32 Index) const{
 return HasAlignedInventoryInstances()&&BagInstanceIds.IsValidIndex(Index)?BagInstanceIds[Index]:0;
}
namespace {
bool RuneGearMetadata(int32 Code,int& Rarity,MoonfallRuneSockets::Target& Gear,bool& Perk){
 const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Code);
 if(!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
      MoonfallEquipmentLayout::EInventoryOperation::Equip))return false;
 using namespace MoonfallRuneSockets;
 const int Slot=Item.Slot;
 if(Slot==0){Gear=Target::Weapon;Perk=true;}
 else if(Slot==1||Slot==3||Slot==4||Slot==5||Slot==6||Slot==7||Slot==10||Slot==11||Slot==12){
  Gear=Target::Armor;Perk=Slot==1||Slot==3;
 }else return false;
 Rarity=Item.Rarity;return Rarity>=0&&Rarity<=5;
}
}
bool AMoonfallHeroPawn::ValidateRuneOwnership(const MoonfallRuneSockets::Ledger& Ledger,
    const TArray<int32>& BagCodes,const TArray<int64>& BagIds,
    const TArray<int32>& VaultCodes,const TArray<int64>& VaultIds,int64 NextId){
 if(!Ledger.Valid()||NextId<=0||Ledger.NextId!=static_cast<uint64_t>(NextId)
    ||BagCodes.Num()!=BagIds.Num()||VaultCodes.Num()!=VaultIds.Num())return false;
 if(Ledger.Items.empty())return true;
 TMap<int64,int32> Codes;
 Codes.Reserve(BagIds.Num()+VaultIds.Num());
 for(int32 I=0;I<BagIds.Num();++I)Codes.Add(BagIds[I],BagCodes[I]);
 for(int32 I=0;I<VaultIds.Num();++I)Codes.Add(VaultIds[I],VaultCodes[I]);
 using namespace MoonfallRuneSockets;
 for(const auto& R:Ledger.Items){
  if(R.Item.Instance>static_cast<uint64_t>(MAX_int64))return false;
  const int32* Code=Codes.Find(static_cast<int64>(R.Item.Instance));
  int Rarity=0;Target Gear=Target::Invalid;bool Perk=false;
  if(!Code||!RuneGearMetadata(*Code,Rarity,Gear,Perk)
    ||R.Rarity!=Rarity||R.Gear!=Gear||R.PerkEligible!=Perk)return false;
  bool Occupied=false;
  for(Rune Id:R.Item.Sockets)if(Id!=Rune::Empty)Occupied=true;
  if(!Occupied)return false;
 }
 return true;
}
bool AMoonfallHeroPawn::HasSocketedBagItem(int32 Index) const{
 const int64 Id=GetBagItemInstanceId(Index);
 for(const auto& R:RuneLedger.Items)if(R.Item.Instance==static_cast<uint64_t>(Id))return true;
 return false;
}
int32 AMoonfallHeroPawn::GetLooseRuneCount(int32 RuneId) const{
 return RuneId>0&&RuneId<MoonfallRuneSockets::RuneCount?RuneLedger.Bag.Counts[RuneId]:0;
}
bool AMoonfallHeroPawn::IsRuneFormulaKnown(int32 Id) const{
 return IsRuneFormulaKnownAtRank(Id,GetRunecraftingRecipeRankLimit());
}
bool AMoonfallHeroPawn::IsRuneFormulaKnownAtRank(int32 Id,int32 LearnedRankLimit) const{
 if(LearnedRankLimit<1||LearnedRankLimit>10)return false;
 const int32 Required=MoonfallGeneratedRecipes::LearnedRank(Id);
 if(Required<=0||Required>LearnedRankLimit)return false;
 const int32 Key=MoonfallGeneratedRecipes::TreasureKey(Id);
 return Key<0||(DungeonTreasureStates.IsValidIndex(Key)&&DungeonTreasureStates[Key]==-1);
}
int32 AMoonfallHeroPawn::GetRecoveredRuneFormulaCount() const{
 return MoonfallGeneratedRecipes::CountRecovered([this](int Id){const int Key=MoonfallGeneratedRecipes::TreasureKey(Id);return DungeonTreasureStates.IsValidIndex(Key)&&DungeonTreasureStates[Key]==-1;});
}
FString AMoonfallHeroPawn::GetRuneFormulaDiscoveryLabel(int32 Id) const{
 const int32 Key=MoonfallGeneratedRecipes::TreasureKey(Id);
 if(Key<0||!IsRuneFormulaKnown(Id))return FString();
 return FString::Printf(TEXT("Z%d D%d C%d | Recovered"),Key/70+1,(Key/14)%5+1,Key%14);
}
int32 AMoonfallHeroPawn::GetRunecraftingRecipeRankLimit() const{
 return MoonfallGeneratedRecipes::DiscoveryRankLimit([this](int Key){
  return DungeonTreasureStates.IsValidIndex(Key)&&DungeonTreasureStates[Key]==-1;
 });
}
MoonfallRuneSockets::ForgeProgress AMoonfallHeroPawn::GetRunecraftingProgress() const{
 auto P=Jewelcrafting;P.RecipeRankLimit=GetRunecraftingRecipeRankLimit();return P;
}
int32 AMoonfallHeroPawn::GetJewelcraftingRank() const{return GetRunecraftingProgress().Rank();}
int32 AMoonfallHeroPawn::GetJewelcraftingRankProgress() const{return GetRunecraftingProgress().RankProgress();}
int32 AMoonfallHeroPawn::GetUnlockedRuneRecipeCount() const{return MoonfallRuneSockets::UnlockedForgeRecipes(GetRunecraftingProgress());}
int32 AMoonfallHeroPawn::GetNextRuneUnlockRank() const{return MoonfallRuneSockets::NextForgeUnlockRank(GetRunecraftingProgress());}
int32 AMoonfallHeroPawn::GetCraftsUntilJewelcraftingRank(int32 Rank) const{return GetRunecraftingProgress().CraftsUntilRank(Rank);}
int32 AMoonfallHeroPawn::GetBagSocketRune(int32 Index,int32 SocketIndex) const{
 if(SocketIndex<0||SocketIndex>2)return 0;
 const int64 Id=GetBagItemInstanceId(Index);
 for(const auto& R:RuneLedger.Items)if(R.Item.Instance==static_cast<uint64_t>(Id))return static_cast<int32>(R.Item.Sockets[SocketIndex]);
 return 0;
}
bool AMoonfallHeroPawn::CanChangeRunes() const{
 return HasAuthority()&&GetWorld()&&!GetWorld()->IsPaused()&&!IsActorBeingDestroyed()&&bWorldProgressInitialized
  &&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress&&!bPersistentSaveWritesBlocked
  &&!bEquipmentCraftInProgress&&!bMerchantSaleInProgress&&!bEquipBestInProgress&&!bTalentAllocationInProgress
  &&FMath::IsFinite(Health)&&Health>0.f&&FMath::IsFinite(MaxHealth)&&MaxHealth>=1.f
  &&!IsRecentlyInCombatForAmbientAI()&&bInventoryOpen&&!bCharacterStatsOpen&&!bSpellBookOpen
  &&!bOptionsOpen&&!bTalentWebOpen&&!bAtlasOpen&&!bResidentContextOpen&&!FocusedResident.IsValid()
  &&HasAlignedInventoryInstances();
}
bool AMoonfallHeroPawn::CraftRune(int32 RuneId){
 return CraftRuneBatch(RuneId,1);
}
bool AMoonfallHeroPawn::CraftRuneBatch(int32 RuneId,int32 Count){
 using namespace MoonfallRuneSockets;
 if(!CanChangeRunes()||RuneId<=0||RuneId>=RuneCount||Count<1||Count>MaxForgeBatch)return false;
 Ledger Before=RuneLedger;const auto OldProgress=Jewelcrafting;const int32 OldSalvage=Salvage;
 auto Progress=GetRunecraftingProgress();
 if(!ForgeBatch(RuneLedger.Bag,Progress,Salvage,static_cast<Rune>(RuneId),Count))return false;
 Jewelcrafting=Progress;
 const auto PreviousJourney=JourneyProgress;
 // Credit only newly committed lifetime craft ordinals, bounded by the ledger.
 for(int32 I=OldProgress.Crafts;I<Progress.Crafts&&JourneyProgress.Counts[2]<MoonfallJourney::Thresholds[2];++I)
  MoonfallJourney::Record(JourneyProgress,MoonfallJourney::ETrack::Crafting,static_cast<std::uint64_t>(I)+1);
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 if(!SaveWorldProgress()){RuneLedger=std::move(Before);Jewelcrafting=OldProgress;Salvage=OldSalvage;JourneyProgress=PreviousJourney;return false;}
 MarkEquipmentInventoryDirty();return true;
}
int32 AMoonfallHeroPawn::GetGeneratedRuneFormulaCount() const{return MoonfallGeneratedRecipes::Count;}
FString AMoonfallHeroPawn::DescribeGeneratedRuneFormula(int32 FormulaId) const{
 using namespace MoonfallRuneSockets;
 const auto F=MoonfallGeneratedRecipes::Decode(FormulaId);
 if(!F.Valid()||!IsRuneFormulaKnown(FormulaId))return TEXT("Recipe not learned");
 FString Result=FString::Printf(TEXT("Formula %d | %s | Rank %d | %d salvage"),F.Id+1,ANSI_TO_TCHAR(Catalog[int(F.Output)].Name),F.RequiredRank,MoonfallGeneratedRecipes::MasteryCost(F.Salvage,GetJewelcraftingRank()));
 const auto Base=ForgeRecipe(F.Output);
 if(Base.Copies>0)Result+=FString::Printf(TEXT(" | %d %s"),Base.Copies,ANSI_TO_TCHAR(Catalog[int(Base.Input)].Name));
 for(int I=0;I<3;++I)Result+=FString::Printf(TEXT(" | %d %s"),F.Copies[I],ANSI_TO_TCHAR(Catalog[int(F.Catalyst[I])].Name));
 const FString Discovery=GetRuneFormulaDiscoveryLabel(FormulaId);
 if(!Discovery.IsEmpty())Result+=TEXT(" | ")+Discovery;
 return Result;
}
bool AMoonfallHeroPawn::CraftGeneratedRuneFormula(int32 FormulaId,int32 Count){
 if(!CanChangeRunes()||!IsRuneFormulaKnown(FormulaId))return false;
 auto Before=RuneLedger;const auto OldProgress=Jewelcrafting;const int32 OldSalvage=Salvage;
 auto Progress=GetRunecraftingProgress();
 if(!MoonfallGeneratedRecipes::Craft(FormulaId,Count,RuneLedger.Bag,Progress,Salvage))return false;
 Jewelcrafting=Progress;
 const auto PreviousJourney=JourneyProgress;
 // Credit only newly committed lifetime craft ordinals, bounded by the ledger.
 for(int32 I=OldProgress.Crafts;I<Progress.Crafts&&JourneyProgress.Counts[2]<MoonfallJourney::Thresholds[2];++I)
  MoonfallJourney::Record(JourneyProgress,MoonfallJourney::ETrack::Crafting,static_cast<std::uint64_t>(I)+1);
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 if(!SaveWorldProgress()){RuneLedger=std::move(Before);Jewelcrafting=OldProgress;Salvage=OldSalvage;JourneyProgress=PreviousJourney;return false;}
 MarkEquipmentInventoryDirty();return true;
}
bool AMoonfallHeroPawn::ChangeBagRune(int32 Index,int64 ExpectedInstanceId,int32 SocketIndex,int32 RuneId){
 using namespace MoonfallRuneSockets;
 if(!CanChangeRunes()||ExpectedInstanceId<=0||GetBagItemInstanceId(Index)!=ExpectedInstanceId
    ||SocketIndex<0||SocketIndex>2||RuneId<0||RuneId>=RuneCount)return false;
 int Rarity=0;Target Gear=Target::Invalid;bool Perk=false;
 if(!RuneGearMetadata(InventoryItemCodes[Index],Rarity,Gear,Perk))return false;
 Ledger Candidate=RuneLedger;
 Candidate.NextId=static_cast<uint64_t>(NextInventoryInstanceId);
 const auto Id=static_cast<uint64_t>(ExpectedInstanceId);
 if(!Candidate.Find(Id)){
  if(!RuneId||Candidate.Items.size()>=Ledger::Capacity)return false;
  ItemRecord R{};R.Item.Instance=Id;R.Rarity=Rarity;R.Gear=Gear;R.PerkEligible=Perk;
  auto It=Candidate.Items.begin();
  while(It!=Candidate.Items.end()&&It->Item.Instance<Id)++It;
  Candidate.Items.insert(It,R);
 }
 if(RuneId? !Candidate.InsertRune(Id,SocketIndex,static_cast<Rune>(RuneId)):!Candidate.RemoveRune(Id,SocketIndex))return false;
 const auto* R=Candidate.Find(Id);
 bool Occupied=false;for(Rune S:R->Item.Sockets)if(S!=Rune::Empty)Occupied=true;
 if(!Occupied&&!Candidate.RemoveItem(Id))return false;
 if(!ValidateRuneOwnership(Candidate,InventoryItemCodes,BagInstanceIds,VaultItemCodes,VaultInstanceIds,NextInventoryInstanceId))return false;
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 Ledger Before=std::move(RuneLedger);RuneLedger=std::move(Candidate);
 if(!SaveWorldProgress()){RuneLedger=std::move(Before);return false;}
 MarkEquipmentInventoryDirty();return true;
}
bool AMoonfallHeroPawn::IsRunePanelOpen() const{
 return bRunePanelOpen&&bInventoryOpen&&!bCharacterStatsOpen&&!bSpellBookOpen&&!bOptionsOpen&&!bAtlasOpen&&!bTalentWebOpen&&!bResidentContextOpen;
}
int32 AMoonfallHeroPawn::GetRunePanelBagIndex() const{
 return RunePanelInstance>0&&HasAlignedInventoryInstances()?BagInstanceIds.Find(RunePanelInstance):INDEX_NONE;
}
int32 AMoonfallHeroPawn::GetRunePanelSocketColor(int32 Socket) const{
 const int32 Index=GetRunePanelBagIndex();
 int Rarity=0;MoonfallRuneSockets::Target Gear=MoonfallRuneSockets::Target::Invalid;bool Perk=false;
 if(!InventoryItemCodes.IsValidIndex(Index)||!RuneGearMetadata(InventoryItemCodes[Index],Rarity,Gear,Perk))return 0;
 return static_cast<int32>(MoonfallRuneSockets::DefaultSocketColor(Rarity,Socket,Gear,Perk));
}
bool AMoonfallHeroPawn::CanOpenRunePanel() const{
 return CanChangeRunes()&&!InventorySearchOverlay.IsValid();
}
void AMoonfallHeroPawn::ToggleRunePanel(){
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen()){bRunePanelOpen=false;RunePrepBookmark.Clear();RunePanelFeedback.Reset();return;}
 if(!CanOpenRunePanel())return;
 ClearRingPointerDrag();ClearRingNavigationFocus();bInventoryScrollbarDragging=false;
 RunePanelInstance=IsInventorySelectionVisible()?GetBagItemInstanceId(InventorySelection):0;
 RunePrepBookmark.Clear();
 RunePanelSocket=0;RunePanelChoice=0;RuneForgeQuantity=1;bRuneForgeMode=GetRunePanelSocketColor(0)==0;bRuneCraftableOnly=false;bRuneFormulaMode=false;
 if(bRuneForgeMode)RunePanelChoice=1;
 RunePanelFeedback.Reset();bRunePanelOpen=true;
}
void AMoonfallHeroPawn::StepRunePanelChoice(int32 Direction){
 if(!IsRunePanelOpen()||(Direction!=1&&Direction!=-1))return;
 using namespace MoonfallRuneSockets;
 if(bRuneFormulaMode){
  using namespace MoonfallGeneratedRecipes;
  const auto Progress=GetRunecraftingProgress();
  const int32 LearnedRankLimit=Progress.RecipeRankLimit;
  if(RuneFormulaStep==StepCount+1){
   const int32 Recovered=BrowseRecovered(RuneFormulaId,Direction,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
   if(Recovered<0){RunePanelFeedback=TEXT("No learned treasure recipes");return;}
   RuneFormulaId=Recovered;RunePanelFeedback.Reset();
  }else if(RuneFormulaStep==StepCount){
   const int32 OutputIndex=(RuneFormulaId%OutputCount+OutputCount+Direction)%OutputCount;
   const int32 Suggested=RecommendKnown(static_cast<Rune>(OutputIndex+1),RuneForgeQuantity,RuneLedger.Bag,Progress,Salvage,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
   if(Suggested>=0)RuneFormulaId=Suggested;
   else {
    const int32 Learned=NavigateLearnedRank(RuneFormulaId,Direction,0,LearnedRankLimit,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
    if(Learned>=0)RuneFormulaId=Learned;
   }
   RunePanelFeedback=Suggested>=0?TEXT("Craftable formula selected"):TEXT("No craftable formula for this rune");
  }else{
   const int32 Learned=NavigateLearnedRank(RuneFormulaId,Direction,RuneFormulaStep,LearnedRankLimit,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
   if(Learned>=0)RuneFormulaId=Learned;
   RunePanelFeedback.Reset();
  }
  RunePanelChoice=int32(Decode(RuneFormulaId).Output);return;
 }
 if(bRuneForgeMode&&bRuneCraftableOnly){
  RunePanelChoice=int32(NextCraftableForgeRecipe(RuneLedger.Bag,GetRunecraftingProgress(),Salvage,RunePanelChoice,Direction));
  RuneForgeQuantity=CraftableQuantity(RuneForgeQuantity,GetAvailableRuneForgeQuantity());
  RunePanelFeedback.Reset();return;
 }
 const int32 ForgeRankLimit=bRuneForgeMode?GetRunecraftingRecipeRankLimit():0;
 for(int I=0;I<RuneCount;++I){
  RunePanelChoice=(RunePanelChoice+RuneCount+Direction)%RuneCount;
  if(bRuneForgeMode){if(RunePanelChoice>0&&ForgeRecipe(static_cast<Rune>(RunePanelChoice)).RequiredRank<=ForgeRankLimit)break;}
  else if(RunePanelChoice==0)break;
  else{
   int Rarity=0;Target Gear=Target::Invalid;bool Perk=false;
   const int32 Index=GetRunePanelBagIndex();
   if(InventoryItemCodes.IsValidIndex(Index)&&RuneGearMetadata(InventoryItemCodes[Index],Rarity,Gear,Perk)
    &&Fits(Rarity,RunePanelSocket,Gear,Perk,static_cast<Rune>(RunePanelChoice)))break;
  }
 }
 RunePanelFeedback.Reset();
}
void AMoonfallHeroPawn::StepRunePanelSocket(int32 Direction){
 if(!IsRunePanelOpen()||(Direction!=1&&Direction!=-1))return;
 if(bRuneForgeMode){
  const int32 Requested=FMath::Clamp(RuneForgeQuantity,1,MoonfallRuneSockets::MaxForgeBatch)+Direction;
  RuneForgeQuantity=bRuneCraftableOnly?MoonfallRuneSockets::CraftableQuantity(Requested,GetAvailableRuneForgeQuantity()):FMath::Clamp(Requested,1,MoonfallRuneSockets::MaxForgeBatch);
  RunePanelFeedback.Reset();
  if(bRuneFormulaMode&&RuneFormulaStep==MoonfallGeneratedRecipes::StepCount&&CanChangeRunes()){
   const auto F=MoonfallGeneratedRecipes::Decode(RuneFormulaId);
   const auto Progress=GetRunecraftingProgress();
   const int32 LearnedRankLimit=Progress.RecipeRankLimit;
   const int32 Suggested=MoonfallGeneratedRecipes::RecommendKnown(F.Output,RuneForgeQuantity,RuneLedger.Bag,Progress,Salvage,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
   if(Suggested>=0)RuneFormulaId=Suggested;
   RunePanelFeedback=Suggested>=0?TEXT("Craftable formula selected"):TEXT("No craftable formula for this quantity");
  }
  return;
 }
 for(int I=0;I<3;++I){
  RunePanelSocket=(RunePanelSocket+3+Direction)%3;
  if(GetRunePanelSocketColor(RunePanelSocket)!=0)break;
 }
 RunePanelChoice=0;RunePanelFeedback.Reset();
}
void AMoonfallHeroPawn::ToggleRuneForgeMode(int32 Direction){
 if(!IsRunePanelOpen()||(Direction!=1&&Direction!=-1))return;
 const int32 Mode=bRuneFormulaMode?3:bRuneForgeMode?(bRuneCraftableOnly?2:1):0;
 SetRunePanelMode((Mode+4+Direction)%4);
}
void AMoonfallHeroPawn::SetRunePanelMode(int32 Mode){
 if(!IsRunePanelOpen()||Mode<0||Mode>3)return;
 const int32 Previous=bRuneFormulaMode?3:bRuneForgeMode?(bRuneCraftableOnly?2:1):0;
 if(Mode==Previous)return;
 RunePrepBookmark.Clear();
 bRuneForgeMode=Mode!=0;bRuneCraftableOnly=Mode==2;bRuneFormulaMode=Mode==3;
 RuneForgeQuantity=1;
 if(bRuneFormulaMode){
  RuneFormulaStep=0;
  const int32 LearnedRankLimit=GetRunecraftingRecipeRankLimit();
  if(!IsRuneFormulaKnownAtRank(RuneFormulaId,LearnedRankLimit))RuneFormulaId=MoonfallGeneratedRecipes::NavigateLearnedRank(-1,1,0,LearnedRankLimit,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
 }
 RunePanelChoice=bRuneFormulaMode?int32(MoonfallGeneratedRecipes::Decode(RuneFormulaId).Output):bRuneForgeMode?1:0;
 if(bRuneCraftableOnly)
  RunePanelChoice=int32(MoonfallRuneSockets::NextCraftableForgeRecipe(RuneLedger.Bag,GetRunecraftingProgress(),Salvage,0,1));
 RunePanelFeedback.Reset();
}
void AMoonfallHeroPawn::OpenRunePrerequisite(){
 if(!IsRunePanelOpen()||!bRuneForgeMode)return;
 using namespace MoonfallRuneSockets;
 if(!CanChangeRunes())return;
 if(bRuneFormulaMode){
  using namespace MoonfallGeneratedRecipes;
  const auto Progress=GetRunecraftingProgress();
  const int32 LearnedRankLimit=Progress.RecipeRankLimit;
  RuneFormulaStep=(RuneFormulaStep+1)%(StepCount+2);
  RunePanelFeedback.Reset();
  if(RuneFormulaStep==StepCount){
   const auto F=Decode(RuneFormulaId);
   const int32 Suggested=RecommendKnown(F.Output,RuneForgeQuantity,RuneLedger.Bag,Progress,Salvage,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
   if(Suggested>=0)RuneFormulaId=Suggested;
   RunePanelFeedback=Suggested>=0?TEXT("Craftable formula selected"):TEXT("No craftable formula for this rune");
  }else if(RuneFormulaStep==StepCount+1){
   const int32 Recovered=IsRuneFormulaKnownAtRank(LastLearnedRuneFormula,LearnedRankLimit)?LastLearnedRuneFormula:BrowseRecovered(-1,1,[this,LearnedRankLimit](int Id){return IsRuneFormulaKnownAtRank(Id,LearnedRankLimit);});
   if(Recovered<0){RuneFormulaStep=0;RunePanelFeedback=TEXT("No learned treasure recipes");}
   else RuneFormulaId=Recovered;
  }
  RunePanelChoice=int32(Decode(RuneFormulaId).Output);
  return;
 }
 Rune Selection=Rune::Empty;int Count=0;
 const bool Returning=RunePrepBookmark.Active();
 bool Training=false;
 if(Returning){if(!RunePrepBookmark.Return(Selection,Count))return;}
 else{
  const auto Goal=static_cast<Rune>(RunePanelChoice);
  const auto Quote=GetRuneForgeQuote();
  Training=RunePrepBookmark.BeginTraining(Goal,RuneForgeQuantity,Quote.TrainingPlan,Selection,Count);
  if(!Training&&!RunePrepBookmark.Begin(Goal,RuneForgeQuantity,Quote.MaterialPlan,Selection,Count))return;
 }
 // Explicit navigation only. Keep crafting a separate confirmation.
 bRuneCraftableOnly=false;
 RunePanelChoice=int32(Selection);RuneForgeQuantity=Count;
 RunePanelFeedback=Returning?FString(TEXT("Original recipe restored")):
     Training?FString(TEXT("Rank training | H: return to goal")):FString(TEXT("Prepare materials | H: return to goal"));
}
FString AMoonfallHeroPawn::GetRunePanelActionBlocker() const{
 using namespace MoonfallRuneSockets;
 if(!CanChangeRunes())return TEXT("Action unavailable right now");
 if(bRuneFormulaMode){
  const auto Q=MoonfallGeneratedRecipes::Inspect(RuneFormulaId,RuneForgeQuantity,RuneLedger.Bag,GetRunecraftingProgress(),Salvage);
  if(!Q.Recipe.Valid())return TEXT("Invalid formula");
  if(!IsRuneFormulaKnown(RuneFormulaId))return TEXT("Recipe not learned");
  if(Q.MissingRankRecipes>0)return FString::Printf(TEXT("Find %d rank recipes"),Q.MissingRankRecipes);
  if(GetJewelcraftingRank()<Q.Recipe.RequiredRank)return FString::Printf(TEXT("Requires rank %d"),Q.Recipe.RequiredRank);
  if(Q.MissingSalvage>0)return FString::Printf(TEXT("Need %d salvage"),Q.MissingSalvage);
  if(Q.MissingSpace>0)return TEXT("Rune storage full");
  if(Q.MissingBase>0)return FString::Printf(TEXT("Need %d lower-quality runes"),Q.MissingBase);
  for(int I=0;I<3;++I)if(Q.MissingCatalysts[I]>0)return FString::Printf(TEXT("Need %d %s"),Q.MissingCatalysts[I],ANSI_TO_TCHAR(Catalog[int(Q.Recipe.Catalyst[I])].Name));
  return Q.Ready()?FString():FString(TEXT("Formula unavailable"));
 }
 if(RunePanelChoice<0||RunePanelChoice>=RuneCount)return TEXT("Invalid rune");
 const Rune Choice=static_cast<Rune>(RunePanelChoice);
 ActionStatus Status=ActionStatus::Invalid;
 if(bRuneForgeMode){
  if(bRuneCraftableOnly&&RunePanelChoice==0)return TEXT("No craftable recipes");
  if(RuneForgeQuantity<1||RuneForgeQuantity>MaxForgeBatch)return TEXT("Invalid craft quantity");
  const auto Quote=QuoteForgeBatch(RuneLedger.Bag,GetRunecraftingProgress(),Salvage,Choice,RuneForgeQuantity);
  if(!Quote.Valid)return TEXT("Invalid rune or craft data");
  if(Quote.RequiredRank>GetRunecraftingRecipeRankLimit())
   return FString::Printf(TEXT("Find %d rank recipes in dungeon treasure"),Quote.RequiredRank-GetRunecraftingRecipeRankLimit());
  if(GetJewelcraftingRank()<Quote.RequiredRank)
   return FString::Printf(TEXT("Rank %d: %d more crafts"),Quote.RequiredRank,GetCraftsUntilJewelcraftingRank(Quote.RequiredRank));
  if(Quote.MissingSalvage>0)return FString::Printf(TEXT("Need %d more salvage | Max %d"),Quote.MissingSalvage,Quote.Available);
  if(Quote.MissingSpace>0)return FString::Printf(TEXT("Need %d free rune slots | Max %d"),Quote.MissingSpace,Quote.Available);
  if(Quote.MissingIngredients>0)return FString::Printf(TEXT("Need %d more runes | Max %d"),Quote.MissingIngredients,Quote.Available);
  return Quote.Ready()?FString():FString(TEXT("Craft unavailable"));
 }else{
  const int32 Index=GetRunePanelBagIndex();
  int Rarity=0;Target Gear=Target::Invalid;bool Perk=false;
  if(!InventoryItemCodes.IsValidIndex(Index)||RunePanelInstance<=0
     ||!RuneGearMetadata(InventoryItemCodes[Index],Rarity,Gear,Perk))return TEXT("Select socketable equipment");
  Loadout Item{};Item.Instance=static_cast<uint64_t>(RunePanelInstance);
  bool Found=false;
  for(const auto& Record:RuneLedger.Items)if(Record.Item.Instance==Item.Instance){
   if(Record.Rarity!=Rarity||Record.Gear!=Gear||Record.PerkEligible!=Perk)return TEXT("Item data mismatch");
   Item=Record.Item;Found=true;break;
  }
  if(!Found&&Choice!=Rune::Empty&&RuneLedger.Items.size()>=Ledger::Capacity)return TEXT("Socket ledger full");
  Status=SocketStatus(RuneLedger.Bag,Item,Rarity,Gear,Perk,RunePanelSocket,Choice);
 }
 switch(Status){
  case ActionStatus::Ready:return FString();
  case ActionStatus::Rank:{
   const int Required=ForgeRecipe(Choice).RequiredRank;
   return FString::Printf(TEXT("Rank %d: %d more crafts"),Required,GetCraftsUntilJewelcraftingRank(Required));
  }
  case ActionStatus::Salvage:return TEXT("Not enough salvage");
  case ActionStatus::Ingredients:return TEXT("Missing lower-quality runes");
  case ActionStatus::Full:return TEXT("Loose rune storage full");
  case ActionStatus::EmptySocket:return TEXT("Socket already empty");
  case ActionStatus::AlreadySocketed:return TEXT("Rune already installed");
  case ActionStatus::NoRune:return TEXT("No loose rune owned");
  case ActionStatus::Incompatible:return TEXT("Incompatible or locked socket");
  default:return TEXT("Invalid rune or item data");
 }
}
void AMoonfallHeroPawn::ConfirmRunePanel(){
 if(!IsRunePanelOpen())return;
 const FString Blocker=GetRunePanelActionBlocker();
 if(!Blocker.IsEmpty()){RunePanelFeedback=Blocker;return;}
 const int32 BeforeRank=bRuneForgeMode?GetJewelcraftingRank():0;
 const int32 BeforeRecipes=bRuneForgeMode?GetUnlockedRuneRecipeCount():0;
 const bool Ok=bRuneFormulaMode?CraftGeneratedRuneFormula(RuneFormulaId,RuneForgeQuantity):bRuneForgeMode?CraftRuneBatch(RunePanelChoice,RuneForgeQuantity):
  ChangeBagRune(GetRunePanelBagIndex(),RunePanelInstance,RunePanelSocket,RunePanelChoice);
 RunePanelFeedback=Ok?(bRuneForgeMode?FString::Printf(TEXT("Crafted %d runes; saved"),RuneForgeQuantity):FString(TEXT("Saved successfully"))):FString(TEXT("Action failed; no change saved"));
 if(Ok&&bRuneForgeMode&&GetJewelcraftingRank()>BeforeRank){
  const int32 NewRecipes=GetUnlockedRuneRecipeCount()-BeforeRecipes;
  RunePanelFeedback=NewRecipes>0?FString::Printf(TEXT("Saved | Rank %d | +%d recipes"),GetJewelcraftingRank(),NewRecipes):
      FString::Printf(TEXT("Saved | Runecrafting rank %d"),GetJewelcraftingRank());
 }
 // Preserve the selected recipe after crafting. Never silently switch to
 // a different output that a repeated confirmation could purchase.
 if(Ok&&bRuneForgeMode&&bRuneCraftableOnly)
  RuneForgeQuantity=MoonfallRuneSockets::CraftableQuantity(RuneForgeQuantity,GetAvailableRuneForgeQuantity());
}
MoonfallRuneSockets::ForgeBatchQuote AMoonfallHeroPawn::GetRuneForgeQuote() const{
 using namespace MoonfallRuneSockets;
 if(!CanChangeRunes()||!bRuneForgeMode||bRuneFormulaMode||RunePanelChoice<=0||RunePanelChoice>=RuneCount)return {};
 return QuoteForgeBatch(RuneLedger.Bag,GetRunecraftingProgress(),Salvage,static_cast<Rune>(RunePanelChoice),RuneForgeQuantity);
}
int32 AMoonfallHeroPawn::GetAvailableRuneForgeQuantity() const{
 if(!CanChangeRunes()||RunePanelChoice<=0||RunePanelChoice>=MoonfallRuneSockets::RuneCount)return 0;
 return MoonfallRuneSockets::AvailableForgeBatch(RuneLedger.Bag,GetRunecraftingProgress(),Salvage,static_cast<MoonfallRuneSockets::Rune>(RunePanelChoice));
}
bool AMoonfallHeroPawn::HandleRunePanelPointer(){
 const bool Open=IsRunePanelOpen();
 if(!Open&&!CanOpenRunePanel())return false;
 const auto* PC=Cast<APlayerController>(Controller);
 int32 W=0,H=0;float X=0.f,Y=0.f;
 if(!PC||!PC->bShowMouseCursor||!PC->GetMousePosition(X,Y))return Open;
 PC->GetViewportSize(W,H);
 if(W<304||H<304||!FMath::IsFinite(X)||!FMath::IsFinite(Y))return Open;
 const auto RuneLayout=MoonfallMenuScale::RunePanel(float(W),float(H));
 X=RuneLayout.View.ToLogical(X);Y=RuneLayout.View.ToLogical(Y);
 if(!Open){
  if(X>=12.f&&X<=152.f&&Y>=100.f&&Y<=132.f){ToggleRunePanel();return true;}
  return false;
 }
 const float PW=RuneLayout.Width,L=RuneLayout.Left,T=RuneLayout.Top;
 if(X<L||X>L+PW||Y<T||Y>T+280.f)return true;
 if(Y>=T+10.f&&Y<T+40.f&&X>=L+PW-40.f){ToggleRunePanel();return true;}
 if(Y>=T+46.f&&Y<T+78.f){SetRunePanelMode(FMath::Clamp(int32((X-L)*4.f/PW),0,3));return true;}
 if(Y>=T+86.f&&Y<T+126.f&&bRuneForgeMode){
  if(X>=L+PW-100.f&&X<L+PW-50.f)StepRunePanelSocket(-1);
  else if(X>=L+PW-50.f)StepRunePanelSocket(1);
  return true;
 }
 if(Y>=T+86.f&&Y<T+126.f&&!bRuneForgeMode){
  const int32 S=FMath::Clamp(int32((X-L)*3.f/PW),0,2);
  if(GetRunePanelSocketColor(S)!=0){RunePanelSocket=S;RunePanelChoice=0;RunePanelFeedback.Reset();}
  return true;
 }
 if(Y>=T+138.f&&Y<T+172.f){if(X<L+45.f)StepRunePanelChoice(-1);else if(X>L+PW-45.f)StepRunePanelChoice(1);return true;}
 if(bRuneFormulaMode&&Y>=T+126.f&&Y<T+138.f){OpenRunePrerequisite();return true;}
 if(bRuneForgeMode&&!bRuneFormulaMode&&Y>=T+190.f&&Y<T+209.f){OpenRunePrerequisite();return true;}
 if(Y>=T+210.f&&Y<T+244.f){ConfirmRunePanel();return true;}
 return true;
}
bool AMoonfallHeroPawn::IsExplicitlyWornBagItem(int32 Index) const{
 const int64 Id=GetBagItemInstanceId(Index);
 if(Id<=0)return false;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
  if(WornRuneInstanceIds[Slot]==Id&&GetRawEquipmentSlotCode(Slot)==InventoryItemCodes[Index])return true;
 return false;
}
bool AMoonfallHeroPawn::IsExactRuneItemWorn(int32 BagIndex) const{return IsExplicitlyWornBagItem(BagIndex);}
void AMoonfallHeroPawn::BindWornRuneInstance(int32 Slot,int32 BagIndex){
 if(Slot<0||Slot>=MoonfallEquipmentLayout::ActiveSlotCount)return;
 int Rarity=0;MoonfallRuneSockets::Target Gear=MoonfallRuneSockets::Target::Invalid;bool Perk=false;
 WornRuneInstanceIds[Slot]=InventoryItemCodes.IsValidIndex(BagIndex)&&RuneGearMetadata(InventoryItemCodes[BagIndex],Rarity,Gear,Perk)
     ?GetBagItemInstanceId(BagIndex):0;
 CachedRuneRevision=0;
}
void AMoonfallHeroPawn::CollectEquippedRuneIds(std::vector<uint64_t>& Out) const{
 using namespace MoonfallRuneSockets;
 Out.clear();
 if(RuneLedger.Items.empty()||!HasAlignedInventoryInstances())return;
 TArray<int32> Worn;GetValidatedEquipmentCodes(Worn);
 TMap<int32,int32> Indices;
 for(int32 Code:Worn)if(Code>0)Indices.Add(Code,INDEX_NONE);
 for(int32 I=0;I<InventoryItemCodes.Num();++I)
  if(int32* Found=Indices.Find(InventoryItemCodes[I]))*Found=*Found==INDEX_NONE?I:-2;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  const int32 Code=Worn[Slot];
  int Rarity=0;Target Gear=Target::Invalid;bool Perk=false;
  if(Code<=0||!RuneGearMetadata(Code,Rarity,Gear,Perk))continue;
  const int64 Bound=WornRuneInstanceIds[Slot];const int32* Unique=Indices.Find(Code);
  const int32 I=Bound>0?BagInstanceIds.Find(Bound):(Unique?*Unique:INDEX_NONE);
  if(!BagInstanceIds.IsValidIndex(I)||InventoryItemCodes[I]!=Code||BagInstanceIds[I]<=0)continue;
  const uint64 Id=static_cast<uint64_t>(BagInstanceIds[I]);
  for(const auto& R:RuneLedger.Items)if(R.Item.Instance==Id){Out.push_back(Id);break;}
 }
}
bool AMoonfallHeroPawn::IsRuneMetaActiveOnBagItem(int32 BagIndex,int32 RuneId) const{
 using namespace MoonfallRuneSockets;
 if(RuneId<=0||RuneId>=RuneCount||RuneColor(static_cast<Rune>(RuneId))!=Color::Meta)return false;
 const int64 Id=GetBagItemInstanceId(BagIndex);
 if(Id<=0)return false;
 std::vector<uint64_t> Equipped;CollectEquippedRuneIds(Equipped);
 bool Worn=false,Installed=false;
 for(auto E:Equipped)if(E==static_cast<uint64_t>(Id))Worn=true;
 if(!Worn)return false;
 for(const auto& R:RuneLedger.Items)if(R.Item.Instance==static_cast<uint64_t>(Id))
  for(Rune S:R.Item.Sockets)if(int(S)==RuneId)Installed=true;
 ColorCounts Colors{};
 return Installed&&EquippedColors(RuneLedger,Equipped,Colors)&&MetaActive(static_cast<Rune>(RuneId),Colors);
}
void AMoonfallHeroPawn::RefreshRuneHealthCapacity(){
 if(!FMath::IsFinite(MaxHealth)||!FMath::IsFinite(Health)||MaxHealth<1.f)return;
 const float Base=MaxHealth-AppliedRuneHealthCapacity;
 if(Base<1.f||Base>100000.f)return;
 const float Desired=FMath::Min(100000.f-Base,2.f*GetEquippedRuneBonuses().Stamina);
 if(Desired==AppliedRuneHealthCapacity)return;
 MaxHealth=Base+Desired;AppliedRuneHealthCapacity=Desired;
 // Equipping vitality cannot heal; removing it can only clamp current HP.
 if(Health>0.f)Health=FMath::Min(Health,MaxHealth);
}
MoonfallRuneSockets::RuneBonuses AMoonfallHeroPawn::GetEquippedRuneBonuses() const{
 using namespace MoonfallRuneSockets;
 if(RuneLedger.Items.empty()||!HasAlignedInventoryInstances())return {};
 const uint64 Fingerprint=GetEquipmentLoadoutFingerprint();
 if(CachedRuneRevision==EquipmentInventoryRevision&&CachedRuneLoadout==Fingerprint
    &&CachedRuneBagCount==InventoryItemCodes.Num())return CachedRuneBonuses;
 std::vector<uint64_t> Equipped;CollectEquippedRuneIds(Equipped);
 RuneBonuses Result{};
 if(!EvaluateEquippedRunes(RuneLedger,Equipped,Result))Result={};
 CachedRuneRevision=EquipmentInventoryRevision;CachedRuneLoadout=Fingerprint;
 CachedRuneBagCount=InventoryItemCodes.Num();CachedRuneBonuses=Result;
 return Result;
}
void AMoonfallHeroPawn::MarkEquipmentInventoryDirty()
{
 ++EquipmentInventoryRevision;
 if(EquipmentInventoryRevision==0)++EquipmentInventoryRevision;
 CachedValidatedInventoryRevision=0;
 CachedRingBonusInventoryRevision=0;
 CachedRuneRevision=0;
 CachedInventoryOrderRevision=0;
}

void AMoonfallHeroPawn::GetValidatedEquipmentCodes(TArray<int32>& OutCodes) const
{
 RefreshValidatedEquipmentSnapshot();
 OutCodes=CachedValidatedEquipmentCodes;
}

void AMoonfallHeroPawn::RefreshValidatedEquipmentSnapshot() const
{
 const uint64 Fingerprint=GetEquipmentLoadoutFingerprint();
 if(CachedValidatedInventoryRevision==EquipmentInventoryRevision
     &&CachedValidatedBagCount==InventoryItemCodes.Num()
     &&CachedValidatedLoadoutFingerprint==Fingerprint
     &&CachedValidatedEquipmentCodes.Num()==MoonfallEquipmentLayout::FullSlotCount){
  return;
 }
 CachedValidatedEquipmentCodes.Init(0,MoonfallEquipmentLayout::FullSlotCount);
 if(!MoonfallEquipmentLayout::ValidFullActiveCount(MoonfallEquipmentLayout::ActiveSlotCount)){
  CachedValidatedInventoryRevision=EquipmentInventoryRevision;
  CachedValidatedLoadoutFingerprint=Fingerprint;
  CachedValidatedBagCount=InventoryItemCodes.Num();
  return;
 }
 // Count the bag once, then validate all active raw references and duplicate
 // multiplicities without rescanning the inventory for every finger.
 TMap<int32,int32> OwnedCounts,RequiredCounts;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  const int32 Code=GetRawEquipmentSlotCode(Slot);
  if(Code&&ValidEquippedTier(Code,Slot)>0)
   ++RequiredCounts.FindOrAdd(Code);
 }
 // Only worn codes need ownership counts. Keep scratch storage bounded by
 // the equipment layout, even with a full 10,000-item inventory.
 for(const auto& Required:RequiredCounts)OwnedCounts.Add(Required.Key,0);
 if(!RequiredCounts.IsEmpty()){
  for(int32 Code:InventoryItemCodes){
   if(int32* Owned=OwnedCounts.Find(Code))++*Owned;
  }
 }
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  const int32 Code=GetRawEquipmentSlotCode(Slot);
  if(!Code||ValidEquippedTier(Code,Slot)<=0)continue;
  const int32* Required=RequiredCounts.Find(Code);
  const int32* Owned=OwnedCounts.Find(Code);
  if(Required&&Owned&&*Owned>=*Required)CachedValidatedEquipmentCodes[Slot]=Code;
 }
 CachedValidatedInventoryRevision=EquipmentInventoryRevision;
 CachedValidatedLoadoutFingerprint=Fingerprint;
  CachedValidatedBagCount=InventoryItemCodes.Num();
}

uint64 AMoonfallHeroPawn::GetEquipmentLoadoutFingerprint() const
{
 uint64 Hash=14695981039346656037ull;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot){
  Hash^=static_cast<uint32>(GetRawEquipmentSlotCode(Slot));
  Hash*=1099511628211ull;
 }
 return Hash;
}

int32 AMoonfallHeroPawn::GetEquipmentSlotCode(int32 Slot) const
{
 if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount) return 0;
 const int32 Code = GetRawEquipmentSlotCode(Slot);
 return GetValidatedEquippedTier(Slot) > 0 ? Code : 0;
}

int32 AMoonfallHeroPawn::GetValidatedEquippedTier(int32 Slot) const
{
 if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount) return 0;
 // All layouts share the same ownership snapshot. The legacy decoder
 // still enforces canonical slot codes; expanded layouts count duplicates.
 RefreshValidatedEquipmentSnapshot();
 return CachedValidatedEquipmentCodes.IsValidIndex(Slot)?ValidEquippedTier(CachedValidatedEquipmentCodes[Slot],Slot):0;
}

int32 AMoonfallHeroPawn::GetCraftEquipmentSlot(int32 Code) const
{
 const int32 Slot=MoonfallEquipmentLayout::DecodeFullItem(Code).Slot;
 if(MoonfallEquipmentLayout::ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount||!MoonfallEquipmentLayout::IsRingSlot(Slot))return Slot;
 MoonfallEquipmentLayout::FFullLoadout Worn{};
 for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I)Worn[I]=GetRawEquipmentSlotCode(I);
 return MoonfallEquipmentLayout::SelectCraftRingSlot(Code,Worn,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes);
}

bool AMoonfallHeroPawn::CanCraftEquipmentCopy(int32 Code,int32 Slot) const
{
 // Preserve the current nine-slot crafting behavior. Expanded crafting
 // must distinguish an unavailable ring target from an actual spare copy.
 if(MoonfallEquipmentLayout::ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount)return true;
 MoonfallEquipmentLayout::FFullLoadout Worn{};
 for(int32 I=0;I<MoonfallEquipmentLayout::FullSlotCount;++I)Worn[I]=GetRawEquipmentSlotCode(I);
 return MoonfallEquipmentLayout::CanCraftFullCopy(Code,Slot,Worn,
     MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes);
}

int32 AMoonfallHeroPawn::GetLootComparisonTier(int32 Slot) const
{
 if(MoonfallEquipmentLayout::ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount
     ||!MoonfallEquipmentLayout::IsRingSlot(Slot))
  return GetValidatedEquippedTier(Slot);
 TArray<int32> Codes;GetValidatedEquipmentCodes(Codes);
 MoonfallEquipmentLayout::FFullLoadout Worn{};
 for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I)Worn[I]=Codes[I];
 return MoonfallEquipmentLayout::FullLootComparisonTier(Worn,Slot,MoonfallEquipmentLayout::ActiveSlotCount);
}

void AMoonfallHeroPawn::RefreshEquipmentTier()
{
 // Apply only to opted-in custom armor when loadout changes.
 if(HasCustomPlayerPhysique())RefreshPlayerPhysique();
 EquipmentTier = 0;
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
  EquipmentTier=FMath::Max(EquipmentTier,ValidEquippedTier(Codes[Slot],Slot));
}

int32 AMoonfallHeroPawn::GetItemPower(int32 ItemCode) const
{
 // Use the same strict decoder as equipped combat stats. No save mutations.
 if (ItemCode <= 0) return 0;
 const int32 Slot = MoonfallEquipmentLayout::DecodeFullItem(ItemCode).Slot;
 if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount) return 0;
 int32 Trait = 0, Rarity = 0, Tier = 0;
 if (!DecodeEquippedItem(ItemCode, Slot, Trait, Rarity, Tier)) return 0;
 return Tier * 100 + Rarity * 10 + (Trait > 0 ? 1 : 0);
}

int32 AMoonfallHeroPawn::GetEquipmentPower() const
{
 int32 Total=0;
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
  Total+=GetItemPower(Codes[Slot]);
 return Total;
}

bool AMoonfallHeroPawn::MatchesValidatedEquipmentSnapshot(const TArray<int32>& Codes) const
{
 if(Codes.Num()!=MoonfallEquipmentLayout::FullSlotCount
     ||!MoonfallEquipmentLayout::ValidFullActiveCount(MoonfallEquipmentLayout::ActiveSlotCount))return false;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
  if(GetRawEquipmentSlotCode(Slot)!=Codes[Slot])return false;
 return true;
}

int32 AMoonfallHeroPawn::GetItemPowerDelta(int32 ItemCode) const
{
 if (!InventoryItemCodes.Contains(ItemCode)) return 0;
 const int32 CandidatePower = GetItemPower(ItemCode);
 if (CandidatePower <= 0) return 0;
 const int32 Slot = MoonfallEquipmentLayout::DecodeFullItem(ItemCode).Slot;
 if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount) return 0;
 if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount
     &&MoonfallEquipmentLayout::IsRingSlot(Slot)){
  TArray<int32> ValidatedCodes;GetValidatedEquipmentCodes(ValidatedCodes);
  MoonfallEquipmentLayout::FFullLoadout Worn{};
  for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I){
   Worn[I]=ValidatedCodes[I];
   if(GetRawEquipmentSlotCode(I)!=ValidatedCodes[I])return 0;
  }
  const int32 Required=MoonfallEquipmentLayout::FullWornCopies(ItemCode,Worn,MoonfallEquipmentLayout::ActiveSlotCount)+1;
  const int32 Copies=MoonfallEquipmentLayout::FullOwnedCopies(ItemCode,InventoryItemCodes,Required);
  const int32 Target=MoonfallEquipmentLayout::FullRingQuickEquipTarget(ItemCode,Worn,
      MoonfallEquipmentLayout::ActiveSlotCount,Copies);
  return Target<0?0:CandidatePower-GetItemPower(Worn[Target]);
 }
 return CandidatePower - GetItemPower(GetEquipmentSlotCode(Slot));
}

int32 AMoonfallHeroPawn::GetProjectedSetPieceCount(int32 Affix, int32 CandidateCode) const
{
 if (Affix < 1 || Affix > 3 || !InventoryItemCodes.Contains(CandidateCode)
     || GetItemPower(CandidateCode) <= 0) return 0;
 const int32 Slot = MoonfallEquipmentLayout::DecodeFullItem(CandidateCode).Slot;
 if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount) return 0;
 int32 CandidateTrait = 0, CandidateRarity = 0, CandidateTier = 0;
 if (!DecodeEquippedItem(CandidateCode, Slot, CandidateTrait, CandidateRarity, CandidateTier))
  return 0;
 if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount
     &&MoonfallEquipmentLayout::IsRingSlot(Slot)){
  TArray<int32> ValidatedCodes;GetValidatedEquipmentCodes(ValidatedCodes);
  MoonfallEquipmentLayout::FFullLoadout Worn{};
  for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I){
   Worn[I]=ValidatedCodes[I];
   if(GetRawEquipmentSlotCode(I)!=ValidatedCodes[I])return GetSetPieceCount(Affix);
  }
  int32 CurrentPieces=0;
  for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I){
   int32 T=0,R=0,Ti=0;
   if(DecodeEquippedItem(Worn[I],I,T,R,Ti)&&T==Affix&&R>=1)++CurrentPieces;
  }
  const int32 Required=MoonfallEquipmentLayout::FullWornCopies(CandidateCode,Worn,MoonfallEquipmentLayout::ActiveSlotCount)+1;
  const int32 Copies=MoonfallEquipmentLayout::FullOwnedCopies(CandidateCode,InventoryItemCodes,Required);
  const int32 Target=MoonfallEquipmentLayout::FullRingQuickEquipTarget(CandidateCode,Worn,
      MoonfallEquipmentLayout::ActiveSlotCount,Copies);
  // No spare or destination means the current set remains unchanged.
  if(Target<0)return CurrentPieces;
  int32 PreviousTrait=0,PreviousRarity=0,PreviousTier=0;
  const bool bCurrentValid=DecodeEquippedItem(Worn[Target],Target,
      PreviousTrait,PreviousRarity,PreviousTier);
  return FMath::Clamp(CurrentPieces
      -(bCurrentValid&&PreviousRarity>=1&&PreviousTrait==Affix?1:0)
      +(CandidateRarity>=1&&CandidateTrait==Affix?1:0),0,MoonfallEquipmentLayout::ActiveSlotCount);
 }
 const int32 CurrentCode = GetEquipmentSlotCode(Slot);
 int32 PreviousTrait = 0, PreviousRarity = 0, PreviousTier = 0;
 const bool bCurrentValid = DecodeEquippedItem(CurrentCode, Slot, PreviousTrait, PreviousRarity, PreviousTier);
 return FMath::Clamp(GetSetPieceCount(Affix)
     - (bCurrentValid && PreviousRarity >= 1 && PreviousTrait == Affix ? 1 : 0)
     + (CandidateRarity >= 1 && CandidateTrait == Affix ? 1 : 0), 0, MoonfallEquipmentLayout::ActiveSlotCount);
}

bool AMoonfallHeroPawn::HasLegendaryPerk(int32 Slot) const
{
 const int32 Code = GetEquipmentSlotCode(Slot);
 int32 Trait = 0, Rarity = 0, Tier = 0;
 return DecodeEquippedItem(Code, Slot, Trait, Rarity, Tier) && Rarity == 5;
}

int32 AMoonfallHeroPawn::GetSetPieceCount(int32 Affix) const
{
 if(Affix<1||Affix>3)return 0;
 int32 Pieces=0;
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  int32 Trait=0,Rarity=0,Tier=0;
  if(DecodeEquippedItem(Codes[Slot],Slot,Trait,Rarity,Tier)&&Trait==Affix&&Rarity>=1)++Pieces;
 }
 return Pieces;
}

MoonfallAttributes::FPrimary AMoonfallHeroPawn::GetPrimaryAttributes() const
{
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
 const auto Tier=[this,&Codes](int32 Slot){return Codes.IsValidIndex(Slot)?ValidEquippedTier(Codes[Slot],Slot):0;};
 auto Primary=MoonfallAttributes::BuildArmorPrimary(MoonfallAttributes::BuildPrimary(Level,Tier(0),Tier(1),Tier(2)),
   Tier(3),Tier(4),Tier(6));
 const auto Runes=GetEquippedRuneBonuses();
 Primary.Strength+=Runes.Strength;Primary.Intellect+=Runes.Intellect;
 Primary.Stamina+=Runes.Stamina;
 return Primary;
}

float AMoonfallHeroPawn::GetSpeedBonus() const
{
 const auto Feet=MoonfallEquipmentLayout::DecodeFullItem(GetEquipmentSlotCode(
   static_cast<int32>(MoonfallEquipmentLayout::EFullSlot::Feet)));
 return MoonfallAttributes::GearSpeedBps(Feet.Tier,Feet.Rarity)*0.0001f;
}

float AMoonfallHeroPawn::GetLeechBonus() const
{
 const auto Wrists=MoonfallEquipmentLayout::DecodeFullItem(GetEquipmentSlotCode(
   static_cast<int32>(MoonfallEquipmentLayout::EFullSlot::Wrists)));
 const auto Hands=MoonfallEquipmentLayout::DecodeFullItem(GetEquipmentSlotCode(
   static_cast<int32>(MoonfallEquipmentLayout::EFullSlot::Hands)));
 return MoonfallAttributes::GearLeechBps(Wrists.Tier,Wrists.Rarity,Hands.Tier,Hands.Rarity)*0.0001f;
}

void AMoonfallHeroPawn::ApplyConfirmedLeech(float Damage)
{
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()
     || !FMath::IsFinite(Damage) || Damage <= 0.f
     || !FMath::IsFinite(Health) || !FMath::IsFinite(MaxHealth)
     || Health <= 0.f || Health >= MaxHealth) return;
 const float Heal = FMath::Min(MaxHealth-Health, Damage*GetLeechBonus());
 if (!FMath::IsFinite(Heal) || Heal <= 0.f) return;
 Health = FMath::Min(MaxHealth, Health+Heal);
 OnHealthChanged(Health, MaxHealth);
}

float AMoonfallHeroPawn::GetEffectiveWalkSpeed() const
{
 const float Base=FMath::IsFinite(NormalWalkSpeed)&&NormalWalkSpeed>0.f?NormalWalkSpeed:600.f;
 const float Bonus=GetSpeedBonus();
 const float Speed=Base*(1.f+(FMath::IsFinite(Bonus)?Bonus:0.f));
 return FMath::IsFinite(Speed)&&Speed>0.f?Speed:600.f;
}

int32 AMoonfallHeroPawn::GetMight() const
{
 return FMath::Clamp(10 + FMath::Max(0, Level - 1) / 2
   + GetValidatedEquippedTier(0) + GetRaceMightBonus(), 10, 100);
}

int32 AMoonfallHeroPawn::GetInsight() const
{
 return FMath::Clamp(10 + FMath::Max(0, Level - 1) / 2
   + GetValidatedEquippedTier(2) + GetRaceInsightBonus(), 10, 100);
}

int32 AMoonfallHeroPawn::GetResolve() const
{
 return FMath::Clamp(10 + FMath::Max(0, Level - 1) / 2
   + GetValidatedEquippedTier(1) + GetRaceResolveBonus(), 10, 100);
}

MoonfallEquipmentLayout::FRingBonuses AMoonfallHeroPawn::GetNativeRingBonuses() const
{
 // Ring bonuses apply to every supported active layout, including one ring.
 if(MoonfallEquipmentLayout::ActiveSlotCount<=MoonfallEquipmentLayout::LegacySlotCount)return {};
 const uint64 Fingerprint=GetEquipmentLoadoutFingerprint();
 if(CachedRingBonusInventoryRevision==EquipmentInventoryRevision
     &&CachedRingBonusBagCount==InventoryItemCodes.Num()
     &&CachedRingBonusLoadoutFingerprint==Fingerprint)return CachedNativeRingBonuses;
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& ValidatedCodes=CachedValidatedEquipmentCodes;
 MoonfallEquipmentLayout::FFullLoadout Worn{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  Worn[Slot]=ValidatedCodes[Slot];
  if(GetRawEquipmentSlotCode(Slot)!=ValidatedCodes[Slot]){
   CachedNativeRingBonuses={};
   CachedRingBonusInventoryRevision=EquipmentInventoryRevision;
   CachedRingBonusLoadoutFingerprint=Fingerprint;
  CachedRingBonusBagCount=InventoryItemCodes.Num();
   return CachedNativeRingBonuses;
  }
 }
 CachedNativeRingBonuses=MoonfallEquipmentLayout::BuildRingBonusesValidated(
     Worn,MoonfallEquipmentLayout::ActiveSlotCount);
 CachedRingBonusInventoryRevision=EquipmentInventoryRevision;
 CachedRingBonusLoadoutFingerprint=Fingerprint;
  CachedRingBonusBagCount=InventoryItemCodes.Num();
 return CachedNativeRingBonuses;
}

float AMoonfallHeroPawn::GetRingLuckBonus() const
{
 return GetNativeRingBonuses().LuckBps * 0.0001f;
}

float AMoonfallHeroPawn::GetExtraAffixBonus(int32 Trait) const
{
 if(Trait<1||Trait>3)return 0.f;
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
 int32 RaritySum=0, LegendaryPieces=0;
 for(int32 Slot=MoonfallEquipmentLayout::LegacySlotCount;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  if(MoonfallEquipmentLayout::IsRingSlot(Slot))continue;
  const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Codes[Slot]);
  if(Item.IsValid()&&Item.Trait==Trait){
   RaritySum+=Item.Rarity;
   if(Item.Rarity==5)++LegendaryPieces;
  }
 }
 return (MoonfallAttributes::ExtraAffixBps(RaritySum)+MoonfallAttributes::LegendaryAffixBps(LegendaryPieces))*0.0001f;
}

float AMoonfallHeroPawn::GetCriticalChance() const
{
 const float TraitCrit = ValidEquippedTraitRarity(GetEquipmentSlotCode(0), 0, 1) * 0.008f;
 return MoonfallAttributes::UnitRating(MoonfallAttributes::SecondaryRating(0.05f + TraitCrit + GetExtraAffixBonus(1) + MoonfallAttributes::TwoPieceSetBonus(1,GetSetPieceCount(1))
   + GetNativeRingBonuses().CritBps * 0.0001f + GetEquippedRuneBonuses().CritBps*0.0001f,
   0.05f, 0.25f));
}

void AMoonfallHeroPawn::GetWaterTraversalBonuses(float& OutBreath, float& OutSwim) const
{
 // One validated snapshot; unequipped, malformed and duplicate unowned items confer no bonus.
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
 const auto FocusRarity = [&](int32 Slot) {
  int32 Trait=0, Rarity=0, Tier=0;
  return Codes.IsValidIndex(Slot) && DecodeEquippedItem(Codes[Slot],Slot,Trait,Rarity,Tier)
      && Trait==3 ? Rarity : -1;
 };
 int32 BreathRarity=FMath::Max(FocusRarity(2),FocusRarity(9));
 int32 SwimRarity=FocusRarity(7);
 int32 Pieces=0;
 if (bPersistentSaveWritesBlocked && GetWorld()) {
  const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  if (IsValid(Preview)) {
   BreathRarity=FMath::Max(BreathRarity,Preview->GetGrottoGearRarity(0));
   SwimRarity=FMath::Max(SwimRarity,Preview->GetGrottoGearRarity(1));
   Pieces=Preview->GetGrottoSetPieces();
  }
 }
 OutBreath=MoonfallWaterRules::SetBreathMultiplier(
     MoonfallWaterRules::GearBreathMultiplier(bRaceChosen,RaceId,BreathRarity),Pieces);
 OutSwim=MoonfallWaterRules::SetSwimMultiplier(
     MoonfallWaterRules::GearSwimMultiplier(SwimRarity),Pieces);
}

float AMoonfallHeroPawn::GetHasteBonus() const
{
 const int32 SetPieces=GetSetPieceCount(3);
 const float TraitHaste = ValidEquippedTraitRarity(GetEquipmentSlotCode(2), 2, 3) * 0.006f;
 return MoonfallAttributes::UnitRating(MoonfallAttributes::SecondaryRating(TraitHaste + GetExtraAffixBonus(3) + MoonfallAttributes::TwoPieceSetBonus(3,SetPieces)
   + MoonfallAttributes::FourPieceSetBps(3,SetPieces)*0.0001f
   + MoonfallAttributes::LegendaryHasteBonus(HasLegendaryPerk(2))
   + GetNativeRingBonuses().HasteBps * 0.0001f + GetEquippedRuneBonuses().HasteBps*0.0001f,
   0.f, 0.20f));
}

float AMoonfallHeroPawn::GetMasteryBonus() const
{
 int32 ExtraTierTotal=0,PrimaryTierTotal=0;
 RefreshValidatedEquipmentSnapshot();
 const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
 if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount){
  for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
   if(MoonfallEquipmentLayout::IsRingSlot(Slot))continue;
   const int32 Tier=MoonfallEquipmentLayout::DecodeFullItem(Codes[Slot]).Tier;
   if(Slot<MoonfallEquipmentLayout::LegacySlotCount)PrimaryTierTotal+=Tier;
   else ExtraTierTotal+=Tier;
  }
 }else{
  for(int32 Slot=MoonfallEquipmentLayout::LegacySlotCount;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
   ExtraTierTotal+=ValidEquippedTier(Codes[Slot],Slot);
  PrimaryTierTotal=ValidEquippedTier(Codes[0],0)+ValidEquippedTier(Codes[1],1)+ValidEquippedTier(Codes[2],2);
 }
 const int32 SetPieces=GetSetPieceCount(1);
 const float GearMastery=MoonfallAttributes::GearMasteryRating(PrimaryTierTotal+ExtraTierTotal);
 return MoonfallAttributes::SecondaryRating(GearMastery + MoonfallAttributes::ThreePieceSetBonus(1,SetPieces)
   + MoonfallAttributes::FourPieceSetBps(1,SetPieces)*0.0001f
   + GetNativeRingBonuses().MasteryBps * 0.0001f,
   0.f, 0.16f);
}

float AMoonfallHeroPawn::GetVersatilityBonus() const
{
 const int32 SetPieces=GetSetPieceCount(2);
 const float TraitVersatility = ValidEquippedTraitRarity(GetEquipmentSlotCode(1), 1, 2) * 0.005f;
 return MoonfallAttributes::SecondaryRating(TraitVersatility + GetExtraAffixBonus(2) + MoonfallAttributes::TwoPieceSetBonus(2,SetPieces)
   + MoonfallAttributes::FourPieceSetBps(2,SetPieces)*0.0001f
   + GetNativeRingBonuses().VersatilityBps * 0.0001f,
   0.f, 0.12f);
}

const FString& AMoonfallHeroPawn::MoonfallWorldSlot() const {
 static const FString Campaign(TEXT("MoonfallPersistentWorldV1"));
 static const FString Preview(TEXT("MoonfallMasteryPreviewWorldV1"));
 static const FString Custom(TEXT("MoonfallCustomPlayerWorldV1"));
 static const FString CustomPreview(TEXT("MoonfallCustomPlayerMasteryPreviewWorldV1"));
 static const FString Pilot(TEXT("MoonfallCustomPlayerPilotWorldV1"));
 static const FString PilotPreview(TEXT("MoonfallCustomPlayerPilotMasteryPreviewWorldV1"));
 if(MoonfallEquipmentLayout::bV19EditorPreview){
  static const FString GearCampaign(TEXT("MoonfallV19EditorCampaignWorldV1"));
  static const FString GearMastery(TEXT("MoonfallV19EditorMasteryWorldV1"));
  static const FString GearCustom(TEXT("MoonfallV19EditorCustomWorldV1"));
  static const FString GearCustomMastery(TEXT("MoonfallV19EditorCustomMasteryWorldV1"));
  static const FString GearPilot(TEXT("MoonfallV19EditorPilotWorldV1"));
  static const FString GearPilotMastery(TEXT("MoonfallV19EditorPilotMasteryWorldV1"));
  if(UsesCustomPlayerSaveSlot()&&UsesCustomPlayerPilotSaveSlot())
   return IsMasteryCheckpointPreview()?GearPilotMastery:GearPilot;
  if(UsesCustomPlayerSaveSlot())return IsMasteryCheckpointPreview()?GearCustomMastery:GearCustom;
  return IsMasteryCheckpointPreview()?GearMastery:GearCampaign;
 }
 if(UsesCustomPlayerSaveSlot()&&UsesCustomPlayerPilotSaveSlot())
  return IsMasteryCheckpointPreview()?PilotPreview:Pilot;
 if(UsesCustomPlayerSaveSlot())return IsMasteryCheckpointPreview()?CustomPreview:Custom;
 return IsMasteryCheckpointPreview()?Preview:Campaign;
}

AMoonfallHeroPawn::AMoonfallHeroPawn()
{
 CharacterRig = CreateDefaultSubobject<UMoonfallActorRigComponent>(TEXT("CharacterPresentationRig"));
 PrimaryActorTick.bCanEverTick = true;
 DungeonNavigationInvoker = CreateDefaultSubobject<UNavigationInvokerComponent>(
   TEXT("DungeonNavigationInvoker"));
 // Small active navmesh radius helps keep 30 long dungeon lanes affordable.
 DungeonNavigationInvoker->SetGenerationRadii(3000.f, 5000.f);
 SwimPoseAnchor=CreateDefaultSubobject<USceneComponent>(TEXT("SwimPoseAnchor"));
 SwimPoseAnchor->SetupAttachment(GetRootComponent());
 CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
 CameraBoom->SetupAttachment(GetRootComponent());
 CameraBoom->TargetArmLength = CameraDistance;
 CameraBoom->bUsePawnControlRotation = true;
 // Use the native swept camera probe; do not add rotation lag or a second trace.
 CameraBoom->bDoCollisionTest = true;
 CameraBoom->ProbeChannel = ECC_Camera;
 CameraBoom->ProbeSize = 18.f;
 CameraBoom->bEnableCameraRotationLag = false;
 CameraBoom->bEnableCameraLag = false;
 FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
 FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
 FollowCamera->bUsePawnControlRotation = false;
 FollowCamera->SetFieldOfView(90.f);
 // Preserve vertical framing as the window widens; FOV is referenced to 16:9.
 FollowCamera->AspectRatio=16.f/9.f;
 FollowCamera->bConstrainAspectRatio=false;
 FollowCamera->bOverrideAspectRatioAxisConstraint=true;
 FollowCamera->AspectRatioAxisConstraint=AspectRatio_MaintainYFOV;
 bUseControllerRotationYaw = false;
 GetCharacterMovement()->bOrientRotationToMovement = true;
 GetCharacterMovement()->JumpZVelocity = 600.f;
 NormalWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
 // Native geometry makes five distinct finishing sequences available even to
 // characters without a skeletal mesh or an authored animation asset.
 FinisherSlashA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FinisherSlashA"));
 FinisherSlashA->SetupAttachment(GetRootComponent());
 FinisherSlashB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FinisherSlashB"));
 FinisherSlashB->SetupAttachment(GetRootComponent());
 static ConstructorHelpers::FObjectFinder<UStaticMesh> SlashMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> AdornmentMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
 if(AdornmentMesh.Succeeded())MoralityAdornmentMesh=AdornmentMesh.Object;
 for (UStaticMeshComponent* Slash : {FinisherSlashA, FinisherSlashB}) {
  if (SlashMesh.Succeeded()) Slash->SetStaticMesh(SlashMesh.Object);
  Slash->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Slash->SetGenerateOverlapEvents(false);
  Slash->SetCanEverAffectNavigation(false);
  Slash->SetAbsolute(true,true,true);
  Slash->SetCastShadow(false);
  Slash->SetHiddenInGame(true);
 }
 FinisherFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("FinisherFlash"));
 FinisherFlash->SetupAttachment(GetRootComponent());
 FinisherFlash->SetAbsolute(true,true,true);
 FinisherFlash->SetIntensity(0.f);
 FinisherFlash->SetAttenuationRadius(420.f);
 FinisherFlash->SetVisibility(false);
}
void AMoonfallHeroPawn::CacheStartingSanctuaryAnchor() {
 if (bHasStartingSanctuaryAnchor || !GetWorld()) return;
 for (TActorIterator<AMoonfallArena> It(GetWorld()); It; ++It) {
  const AMoonfallArena* Arena = *It;
  if (!IsValid(Arena) || !Arena->bEnableStartingSanctuary) continue;
  const FVector Anchor = Arena->GetStartingSanctuaryLocation();
  if (!Anchor.ContainsNaN() && Anchor.SizeSquared() < 1.0e14f) {
   StartingSanctuaryAnchor = Anchor;
   bHasStartingSanctuaryAnchor = true;
  }
  break; // Never follow a different authored arena on later HUD frames.
 }
}

void AMoonfallHeroPawn::RecordFirstlightAction(
 MoonfallFirstlightTutorial::EAction Action) {
 if (bStartingSanctuaryPlaced && IsNearStartingSanctuary())
  FirstlightTutorial.Mark(Action);
}

AMoonfallEnemy* AMoonfallHeroPawn::GetRecentCompanionAssistTarget(float& Age) const {
 Age=-1.f;
 if(!GetWorld()||!IsRecentlyInCombatForAmbientAI())return nullptr;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(RecentCompanionAssistHitAt)
     ||Now<RecentCompanionAssistHitAt||Now-RecentCompanionAssistHitAt>5.f)return nullptr;
 Age=Now-RecentCompanionAssistHitAt;
 return RecentCompanionAssistTarget.Get();
}
bool AMoonfallHeroPawn::IsRecentlyInCombatForAmbientAI() const {
 if (!GetWorld() || !FMath::IsFinite(Health) || Health<=0.f
     || !FMath::IsFinite(CombatRecoveryEndsAt)) return false;
 const float Now=GetWorld()->GetTimeSeconds();
 return FMath::IsFinite(Now) && CombatRecoveryEndsAt>Now;
}
bool AMoonfallHeroPawn::IsNearStartingSanctuary() const {
 if (!bHasStartingSanctuaryAnchor || GetActorLocation().ContainsNaN()) return false;
 return FVector::DistSquared2D(GetActorLocation(), StartingSanctuaryAnchor)
   <= FMath::Square(1450.f);
}

void AMoonfallHeroPawn::TryPlaceNewCharacterAtSanctuary() {
 if (bStartingSanctuaryPlaced || !GetWorld() || bPersistentSaveWritesBlocked
     || UGameplayStatics::DoesSaveGameExist(MoonfallWorldSlot(), 0)) return;
 for (TActorIterator<AMoonfallArena> It(GetWorld()); It; ++It) {
  const AMoonfallArena* Arena = *It;
  if (!IsValid(Arena) || !Arena->bEnableStartingSanctuary) continue;
  const FVector Start = Arena->GetStartingSanctuaryLocation();
  if (!Start.ContainsNaN()
      && TeleportTo(Start, GetActorRotation(), false, false)) {
   InitialSpawnTransform = GetActorTransform();
   bHasInitialSpawnTransform = true;
   RespawnCheckpointLocation = GetActorLocation();
   bHasRespawnCheckpointLocation = true;
   bStartingSanctuaryPlaced = true;
   StartingSanctuaryAnchor = Start;
   bHasStartingSanctuaryAnchor = true;
   // Shrine discovery remains in the shrine's own overlap/spawn checks.
   for (TActorIterator<AMoonfallCheckpointShrine> ShrineIt(GetWorld()); ShrineIt; ++ShrineIt)
    if (IsValid(*ShrineIt)) ShrineIt->CheckHeroAtSpawn(this);
  }
  break; // Never move between multiple authored arenas.
 }
}

void AMoonfallHeroPawn::BeginPlay() {
 Super::BeginPlay();
 CelestialSessionAnchor=GetWorld()?GetWorld()->GetTimeSeconds():0.0;
 // The Northern preview must never load or overwrite the campaign slot.
 if (GetWorld() && IsValid(GetWorld()->GetAuthGameMode())
     && GetWorld()->GetAuthGameMode()->IsA(AMoonfallNorthPreviewGameMode::StaticClass()))
  bPersistentSaveWritesBlocked = true;
 // Blueprint defaults are applied after the native constructor. Capture the
 // actual authored walk speed before sprint/guard begin changing MaxWalkSpeed.
 if (GetCharacterMovement()) {
  const float AuthoredWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
  NormalWalkSpeed = FMath::IsFinite(AuthoredWalkSpeed) && AuthoredWalkSpeed > 0.f
      ? AuthoredWalkSpeed : 600.f;
  GetCharacterMovement()->MaxWalkSpeed = NormalWalkSpeed;
  GetCharacterMovement()->GetNavAgentPropertiesRef().bCanSwim = true;
  GetCharacterMovement()->MaxSwimSpeed = NormalWalkSpeed * MoonfallWaterRules::SurfaceSpeedScale;
 }
 int32 SavedPreference = 0;
 if (GConfig) GConfig->GetInt(TEXT("Moonfall.Graphics"), TEXT("FrameGenerationPreference"), SavedPreference, GGameUserSettingsIni);
 FrameGenerationPreference = FMath::Clamp(SavedPreference, 0, 2);
 if (GConfig) GConfig->GetBool(TEXT("Moonfall.Accessibility"), TEXT("ReduceMotion"), bReduceMotion, GGameUserSettingsIni);
 if(IsLocallyControlled()&&GConfig)GConfig->GetFloat(TEXT("Moonfall.Camera"),TEXT("ZoomDistance"),CameraDistance,GGameUserSettingsIni);
 if(IsLocallyControlled()&&GConfig)GConfig->GetFloat(TEXT("Moonfall.Camera"),TEXT("BaseFov"),CameraBaseFov,GGameUserSettingsIni);
 CameraBaseFov=MoonfallImpactFeedback::SafeFov(CameraBaseFov);
 if(IsLocallyControlled()&&GConfig)GConfig->GetInt(TEXT("Moonfall.Camera"),TEXT("FovMode"),CameraFovMode,GGameUserSettingsIni);
 CameraFovMode=MoonfallImpactFeedback::SafeFovMode(CameraFovMode);
 if(IsLocallyControlled()&&GConfig)GConfig->GetInt(TEXT("Moonfall.Camera"),TEXT("Shoulder"),CameraShoulder,GGameUserSettingsIni);
 CameraShoulder=MoonfallImpactFeedback::SafeShoulder(CameraShoulder);
 if(IsValid(FollowCamera))FollowCamera->SetFieldOfView(CameraBaseFov);
 CameraDistance=MoonfallImpactFeedback::SafeZoom(CameraDistance);
 if(IsValid(CameraBoom))CameraBoom->TargetArmLength=CameraDistance;
 if (GConfig) GConfig->GetBool(TEXT("Moonfall.Gameplay"), TEXT("AutoLootEnabled"), bAutoLootEnabled, GGameUserSettingsIni);
 // Keep the inventory-selected combat hand across relaunches without changing
 // the established world-save schema or risking a checkpoint migration.
 if (GConfig) GConfig->GetBool(TEXT("Moonfall.Gameplay"), TEXT("RightHandSpellReadied"), bRightHandSpellReadied, GGameUserSettingsIni);
 if (GConfig) GConfig->GetFloat(TEXT("Moonfall.Accessibility"), TEXT("CombatTextScale"), CombatTextScale, GGameUserSettingsIni);
 CombatTextScale = FMath::Clamp(FMath::RoundToFloat(CombatTextScale * 4.f) / 4.f, 0.75f, 2.f);
 if (GConfig) GConfig->GetFloat(TEXT("Moonfall.Accessibility"), TEXT("BossWarningScale"), BossWarningScale, GGameUserSettingsIni);
 BossWarningScale = FMath::Clamp(FMath::RoundToFloat(BossWarningScale * 4.f) / 4.f, 1.f, 2.f);
 // No FG vendor plugin or runtime capability integration has been added.
 bFrameGenerationAvailable = false;
 const TSharedPtr<IPlugin> FSR = IPluginManager::Get().FindPlugin(TEXT("FSR"));
 const TSharedPtr<IPlugin> DLSS = IPluginManager::Get().FindPlugin(TEXT("DLSS"));
 bFrameGenerationPluginDetected = (FSR.IsValid() && FSR->IsEnabled()) || (DLSS.IsValid() && DLSS->IsEnabled());
 // Detection is only a hint, never proof of a supported frame-generation runtime.
 // Remember the level-authored spawn before a save load can relocate us.
 // A map with no PlayerStart may still have a valid placed hero pawn.
 const FVector SpawnLocation = GetActorLocation();
 bHasInitialSpawnTransform = !SpawnLocation.ContainsNaN()
     && SpawnLocation.SizeSquared() < 1.0e14f;
 if (bHasInitialSpawnTransform) {
  InitialSpawnTransform = GetActorTransform();
  RespawnCheckpointLocation = SpawnLocation;
  bHasRespawnCheckpointLocation = true;
 }
 const bool bLoadedWorldProgress = LoadWorldProgress();
 // Recheck once on the next game tick: GameMode may create the arena after
 // this hero's BeginPlay. Neither pass can override a returning player's save.
 if (!bLoadedWorldProgress && !bPersistentSaveWritesBlocked
     && !UGameplayStatics::DoesSaveGameExist(MoonfallWorldSlot(), 0)
     && GetWorld()) {
  TryPlaceNewCharacterAtSanctuary();
  GetWorldTimerManager().SetTimerForNextTick(
    this, &AMoonfallHeroPawn::TryPlaceNewCharacterAtSanctuary);
 }
 if(!bLoadedWorldProgress&&!bPersistentSaveWritesBlocked)InitializeLegacyInventoryInstances();
 bWorldProgressInitialized = true;
 if(IsMasteryCheckpointPreview()&&GetWorld()){
  ReconcileMasteryOrbOverlaps();
  GetWorldTimerManager().SetTimerForNextTick(this,&AMoonfallHeroPawn::ReconcileMasteryOrbOverlaps);
 }
 RefreshPlayerPhysique();
 // Returning saves also need the Sanctuary location for contextual guidance.
 // Find it once now and retry once next tick if the GameMode spawns the arena later.
 CacheStartingSanctuaryAnchor();
 if (!bHasStartingSanctuaryAnchor && GetWorld()) {
  GetWorldTimerManager().SetTimerForNextTick(
    this, &AMoonfallHeroPawn::CacheStartingSanctuaryAnchor);
 }
 if (!bPersistentSaveWritesBlocked) RestorePendingWorldEquipmentDrops();
 // When a shrine spawned before this pawn, BeginPlay overlap notifications
 // may have happened before save load was complete. A one-time scan after
 // the saved position and shrine ledger are restored closes that gap.
 if (GetWorld()) {
  for (TActorIterator<AMoonfallCheckpointShrine> It(GetWorld()); It; ++It)
   if (IsValid(*It)) It->CheckHeroAtSpawn(this);
 }
}
void AMoonfallHeroPawn::ClearMoralityAdornments()
{
 if(IsValid(MoralityCrownFire))MoralityCrownFire->DestroyComponent();
 MoralityCrownFire=nullptr;
 if(IsValid(MoralityCrownGlow))MoralityCrownGlow->DestroyComponent();
 MoralityCrownGlow=nullptr;
 for(UStaticMeshComponent* Piece:MoralityAdornmentPieces)
  if(IsValid(Piece))Piece->DestroyComponent();
 MoralityAdornmentPieces.Reset();
 CurrentMoralityAdornmentStage=0;
}

void AMoonfallHeroPawn::RefreshMoralityAdornments()
{
 if(IsActorBeingDestroyed()||GetNetMode()==NM_DedicatedServer||!GetWorld()||!GetRootComponent())return;
 const int32 Stage=Health>0.f&&FMath::IsFinite(Health)?MoonfallWorldPolicy::AlignmentAdornmentStage(MoralityAlignment):0;
 const bool bCrown=FMath::Abs(Stage)==2;
 const bool bRadiant=Stage>0;
 const float HalfHeight=GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
 const FVector CrownCenter(0.f,0.f,HalfHeight+18.f);
 const float WorldNow=GetWorld()->GetTimeSeconds();
 const float FinisherAge=WorldNow-NativeFinisherStartedAt;
 const bool bFinisher=FMath::IsFinite(FinisherAge)&&FinisherAge>=0.f&&FinisherAge<NativeFinisherDuration;
 const bool bCombat=FMath::IsFinite(WorldNow)&&FMath::IsFinite(CombatRecoveryEndsAt)&&WorldNow<CombatRecoveryEndsAt;
 const auto Seraph=MoonfallWorldPolicy::SeraphVisuals(MoralityAlignment,bCombat,bFinisher,bReduceMotion);
 const float Flourish=MoonfallWorldPolicy::SeraphFinisherEnvelope(FinisherAge,bReduceMotion);
 const float AscensionAge=WorldNow-AscensionPresentationStartedAt;
 const float AscensionCue=Health>0.f&&((bRadiant&&AscensionPresentationPath==1)||(Stage<0&&AscensionPresentationPath==2))
     ?MoonfallWorldPolicy::AscensionEnvelope(AscensionAge,bReduceMotion):0.f;
 const float WingSpread=bRadiant?FMath::Min(1.65f,Seraph.WingSpread-(bFinisher&&!bReduceMotion?0.20f*(1.f-Flourish):0.f)+0.35f*AscensionCue)
      :1.f+0.35f*AscensionCue;
 const double RepairNow=FPlatformTime::Seconds();
 const bool bStageChanged=Stage!=CurrentMoralityAdornmentStage;
 bool bDamagedLayout=false;
 if(Stage!=0&&!bStageChanged&&FMath::IsFinite(RepairNow)&&RepairNow>=NextMoralityAdornmentRepairAt){
  bDamagedLayout=MoralityAdornmentPieces.Num()!=(bCrown?18:12)||
      (bCrown&&!IsValid(MoralityCrownGlow));
  if(!bDamagedLayout){
   for(const UStaticMeshComponent* Piece:MoralityAdornmentPieces)
    if(!IsValid(Piece)||!Piece->IsRegistered()||Piece->GetAttachParent()!=GetRootComponent()){
     bDamagedLayout=true;break;
    }
  }
 }
 if(bStageChanged||bDamagedLayout){
  NextMoralityAdornmentRepairAt=RepairNow+2.0;
  ClearMoralityAdornments();
  if(Stage!=0&&IsValid(MoralityAdornmentMesh)){
   CurrentMoralityAdornmentStage=Stage;
   UMaterialInterface* Material=bRadiant?RadiantAdornmentMaterial:AbyssalAdornmentMaterial;
   const auto AddPiece=[&](const FVector& From,const FVector& To,float Width,float Depth,bool bSpire=false){
    UStaticMeshComponent* Piece=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
    if(!IsValid(Piece))return;
    Piece->SetupAttachment(GetRootComponent());
    Piece->SetMobility(EComponentMobility::Movable);
    UStaticMesh* AuthoredMesh=bRadiant?(bSpire?SeraphCrownSpireMesh:SeraphFeatherMesh):nullptr;
    Piece->SetStaticMesh(IsValid(AuthoredMesh)?AuthoredMesh:MoralityAdornmentMesh);
    if(IsValid(Material))Piece->SetMaterial(0,Material);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetGenerateOverlapEvents(false);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetCastShadow(false);
    Piece->SetRelativeLocation((From+To)*0.5f);
    Piece->SetRelativeRotation(FRotationMatrix::MakeFromZ(To-From).Rotator());
    Piece->SetRelativeScale3D(FVector(Width/100.f,Depth/100.f,(To-From).Size()/100.f));
    MoralityAdornmentPieces.Add(Piece);
    Piece->RegisterComponent();
   };
   // Twelve separate tapered feathers form mirrored wings behind the shoulders.
   // The abyssal silhouette sweeps lower; the celestial silhouette rises higher.
   for(int32 Side=-1;Side<=1;Side+=2){
    for(int32 Feather=0;Feather<6;++Feather){
     const float T=Feather/5.f;
     const FVector From(-30.f,Side*(13.f+25.f*T),HalfHeight*0.38f-22.f*T);
     const FVector To(-55.f-32.f*T,Side*(112.f+20.f*T),HalfHeight*0.38f+(bRadiant?82.f:60.f)-T*(bRadiant?144.f:170.f));
     AddPiece(From,To,23.f-5.f*T,12.f);
    }
   }
   if(bCrown){
    // Six rising flame-shaped spires arranged around an open, floating crown.
    for(int32 Index=0;Index<6;++Index){
     const float Angle=Index*PI/3.f;
     const FVector Radial(FMath::Cos(Angle),FMath::Sin(Angle),0.f);
     AddPiece(CrownCenter+Radial*17.f,CrownCenter+Radial*23.f+FVector(0.f,0.f,22.f+(Index%2)*9.f),14.f,14.f,true);
    }
    MoralityCrownGlow=NewObject<UPointLightComponent>(this,NAME_None,RF_Transient);
    if(IsValid(MoralityCrownGlow)){
     MoralityCrownGlow->SetupAttachment(GetRootComponent());
     MoralityCrownGlow->SetMobility(EComponentMobility::Movable);
     MoralityCrownGlow->SetRelativeLocation(CrownCenter+FVector(0.f,0.f,10.f));
     MoralityCrownGlow->SetLightColor(bRadiant?FLinearColor(1.f,0.82f,0.45f):FLinearColor(1.f,0.06f,0.015f));
     MoralityCrownGlow->SetAttenuationRadius(190.f);
     MoralityCrownGlow->SetIntensity(350.f);
     MoralityCrownGlow->SetCastShadows(false);
     MoralityCrownGlow->RegisterComponent();
    }
   }
  }
 }
 // Keep the bounded component count and adjust only the radiant wing pose.
 if(Stage!=0&&CurrentMoralityAdornmentStage==Stage&&MoralityAdornmentPieces.Num()==(bCrown?18:12)
     &&(bRadiant||AscensionCue>0.f||bAscensionPoseApplied)){
  for(int32 Index=0;Index<12;++Index){
   UStaticMeshComponent* Piece=MoralityAdornmentPieces[Index];
   if(!IsValid(Piece))continue;
   const int32 Side=Index<6?-1:1;
   const float T=(Index%6)/5.f;
   const FVector From(-30.f,Side*(13.f+25.f*T),HalfHeight*0.38f-22.f*T);
   const FVector To(-55.f-32.f*T,Side*(112.f+20.f*T)*WingSpread,
       HalfHeight*0.38f+(bRadiant?82.f:60.f)-T*(bRadiant?144.f:170.f));
   const FTransform Pose(FRotationMatrix::MakeFromZ(To-From).Rotator(),
       (From+To)*0.5f,FVector((23.f-5.f*T)/100.f,12.f/100.f,(To-From).Size()/100.f));
   if(!Piece->GetRelativeTransform().Equals(Pose,0.001f))Piece->SetRelativeTransform(Pose);
  }
 }
 if(bCrown&&IsValid(MoralityCrownGlow)){
  const float Intensity=(bRadiant?Seraph.CrownIntensity:350.f)+250.f*AscensionCue;
  if(!FMath::IsNearlyEqual(MoralityCrownGlow->Intensity,Intensity))
   MoralityCrownGlow->SetIntensity(Intensity);
 }
 bAscensionPoseApplied=AscensionCue>0.f;
 // Authored looping fire is optional; the native crown and glow remain
 // visible even without it. Reduced-motion mode suppresses moving particles.
 UNiagaraSystem* SelectedFire=bRadiant&&IsValid(SeraphCrownFireSystem)?SeraphCrownFireSystem:CrownFireSystem;
 const bool bFire=bCrown&&CurrentMoralityAdornmentStage==Stage&&!bReduceMotion&&IsValid(SelectedFire);
 if(IsValid(MoralityCrownFire)&&(!bFire||MoralityCrownFire->GetAsset()!=SelectedFire)){
  MoralityCrownFire->DestroyComponent();MoralityCrownFire=nullptr;
 }
 if(bFire&&!IsValid(MoralityCrownFire)){
  MoralityCrownFire=NewObject<UNiagaraComponent>(this,NAME_None,RF_Transient);
  if(IsValid(MoralityCrownFire)){
   MoralityCrownFire->SetupAttachment(GetRootComponent());
   MoralityCrownFire->SetRelativeLocation(CrownCenter);
   MoralityCrownFire->SetAutoActivate(false);
   MoralityCrownFire->SetAsset(SelectedFire);
   MoralityCrownFire->RegisterComponent();
   MoralityCrownFire->Activate(true);
  }
 }
}

void AMoonfallHeroPawn::RefreshImmersionVisual(bool bForce)
{
 if (IsActorBeingDestroyed() || GetNetMode() == NM_DedicatedServer)
  return;
 const double Now = FPlatformTime::Seconds();
 if (!FMath::IsFinite(Now) || (!bForce && Now < NextImmersionVisualRefreshAt)) return;
 NextImmersionVisualRefreshAt = Now + 0.25;
 RefreshMoralityAdornments();
 if(!IsValid(CharacterRig))return;
 static const FName ImmersionControl(TEXT("WaterImmersion"));
 static const FName WearControl(TEXT("Combat.DamageWear"));
 static const FName FatigueControl(TEXT("Combat.Fatigue"));
 const bool bImmersion=CharacterRig->MaterialScalars.Contains(ImmersionControl);
 const bool bWear=CharacterRig->MaterialScalars.Contains(WearControl);
 const bool bFatigue=CharacterRig->MaterialScalars.Contains(FatigueControl);
 static const FName RadianceControl(TEXT("Morality.Radiance"));
 static const FName CorruptionControl(TEXT("Morality.Corruption"));
 static const FName AngelicControl(TEXT("Morality.Angelic"));
 static const FName DemonicControl(TEXT("Morality.Demonic"));
 const bool bRadiance=CharacterRig->MaterialScalars.Contains(RadianceControl);
 const bool bCorruption=CharacterRig->MaterialScalars.Contains(CorruptionControl);
 const bool bAngelic=CharacterRig->MaterialScalars.Contains(AngelicControl);
 const bool bDemonic=CharacterRig->MaterialScalars.Contains(DemonicControl);
 static const FName SeraphEyesControl(TEXT("Morality.SeraphEyes"));
 static const FName SeraphRunesControl(TEXT("Morality.SeraphRunes"));
 const bool bSeraphEyes=CharacterRig->MaterialScalars.Contains(SeraphEyesControl);
 const bool bSeraphRunes=CharacterRig->MaterialScalars.Contains(SeraphRunesControl);
 if (!bImmersion && !bWear && !bFatigue && !bRadiance && !bCorruption && !bAngelic && !bDemonic && !bSeraphEyes && !bSeraphRunes) return;
 const float SeraphRadiance=Health>0.f&&FMath::IsFinite(Health)?MoonfallWorldPolicy::SeraphVisuals(MoralityAlignment,false,false,true).Radiance:0.f;
 if(bSeraphEyes)CharacterRig->SetRigMaterialScalar(SeraphEyesControl,SeraphRadiance);
 if(bSeraphRunes)CharacterRig->SetRigMaterialScalar(SeraphRunesControl,SeraphRadiance);
 // Re-resolve changed rigs and retry authored parameters even without a
 // swim-state transition. Identical scalar writes are already suppressed.
 if (bImmersion)
  CharacterRig->SetRigMaterialScalar(ImmersionControl,
      bWaterSwimming ? (bWaterSubmerged ? 1.f : 0.5f) : 0.f);
 // Authored overlays only; never change original hero geometry or textures.
 float Signal=0.f;
 if (bWear && UMoonfallActorRigComponent::TryQuantizeResourceVisual(Health,MaxHealth,true,Signal))
  CharacterRig->SetRigMaterialScalar(WearControl,Signal);
 if (bFatigue && UMoonfallActorRigComponent::TryQuantizeResourceVisual(Stamina,MaxStamina,true,Signal))
  CharacterRig->SetRigMaterialScalar(FatigueControl,Signal);
 // Optional authored overlays, including zero resets during redemption.
 if(bRadiance || bCorruption || bAngelic || bDemonic){
  const auto Visuals=MoonfallWorldPolicy::AlignmentVisuals(MoralityAlignment);
  if(bRadiance)CharacterRig->SetRigMaterialScalar(RadianceControl,Visuals.Radiance);
  if(bCorruption)CharacterRig->SetRigMaterialScalar(CorruptionControl,Visuals.Corruption);
  if(bAngelic)CharacterRig->SetRigMaterialScalar(AngelicControl,Visuals.Angelic);
  if(bDemonic)CharacterRig->SetRigMaterialScalar(DemonicControl,Visuals.Demonic);
 }
}

bool AMoonfallHeroPawn::IsOwnedEquipmentVisual(const UStaticMeshComponent* Visual) const
{
 return IsValid(Visual) && Visual->GetOwner() == this && Visual->IsRegistered()
     && IsValid(GetMesh()) && Visual->GetAttachParent() == GetMesh()
     && Visual->GetAttachChildren().IsEmpty() && IsValid(Visual->GetStaticMesh())
     && Visual->GetCollisionEnabled() == ECollisionEnabled::NoCollision
     && !Visual->GetGenerateOverlapEvents() && !Visual->IsSimulatingPhysics();
}

bool AMoonfallHeroPawn::IsSafeEquipmentVisual(const UStaticMeshComponent* Visual) const
{
 return IsOwnedEquipmentVisual(Visual) && IsValid(GetMesh()->GetSkeletalMeshAsset())
     && Visual->GetAttachSocketName() != NAME_None
     && GetMesh()->DoesSocketExist(Visual->GetAttachSocketName());
}

bool AMoonfallHeroPawn::MatchesEquipmentVisualFit(const FMoonfallEquipmentVisualEntry& Entry) const
{
 const UStaticMeshComponent* Visual = Entry.Component.Get();
 return IsSafeEquipmentVisual(Visual) && Entry.FittedBody.IsValid()
     && Entry.FittedBody.Get() == GetMesh()->GetSkeletalMeshAsset()
     && Entry.FittedPiece.Get() == Visual->GetStaticMesh()
     && Entry.FittedSocket == Visual->GetAttachSocketName();
}

bool AMoonfallHeroPawn::RegisterEquipmentVisual(UStaticMeshComponent* Visual, int32 Slot, int32 ItemCode)
{
 return RegisterLayeredEquipmentVisual(Visual, Slot, ItemCode, NAME_None, 0);
}

bool AMoonfallHeroPawn::RegisterLayeredEquipmentVisual(UStaticMeshComponent* Visual, int32 Slot, int32 ItemCode, FName CoverageGroup, int32 LayerPriority)
{
 return RegisterProgressionEquipmentVisual(Visual, Slot, ItemCode, ItemCode, CoverageGroup, LayerPriority);
}

bool AMoonfallHeroPawn::MatchesEquipmentVisualCode(int32 Slot, int32 FirstItemCode, int32 LastItemCode, int32 WornCode)
{
 if (Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount
     || !MoonfallEquipmentLayout::CanWearFullItem(FirstItemCode, Slot, MoonfallEquipmentLayout::ActiveSlotCount)
     || !MoonfallEquipmentLayout::CanWearFullItem(LastItemCode, Slot, MoonfallEquipmentLayout::ActiveSlotCount)
     || !MoonfallEquipmentLayout::CanWearFullItem(WornCode, Slot, MoonfallEquipmentLayout::ActiveSlotCount))
  return false;
 const auto First = MoonfallEquipmentLayout::DecodeFullItem(FirstItemCode);
 const auto Last = MoonfallEquipmentLayout::DecodeFullItem(LastItemCode);
 const auto Worn = MoonfallEquipmentLayout::DecodeFullItem(WornCode);
 return First.Slot == Last.Slot && First.Trait == Last.Trait && First.Rarity == Last.Rarity
     && Worn.Slot == First.Slot && Worn.Trait == First.Trait && Worn.Rarity == First.Rarity
     && First.Tier <= Worn.Tier && Worn.Tier <= Last.Tier;
}

bool AMoonfallHeroPawn::RegisterProgressionEquipmentVisual(UStaticMeshComponent* Visual, int32 Slot, int32 ItemCode, int32 LastItemCode, FName CoverageGroup, int32 LayerPriority)
{
 if (!IsInGameThread() || IsTemplate() || IsActorBeingDestroyed() || !IsSafeEquipmentVisual(Visual) || ItemCode <= 0
     || Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount
     || LayerPriority < 0 || LayerPriority > 255 || (CoverageGroup.IsNone() && LayerPriority != 0)
     || !MatchesEquipmentVisualCode(Slot, ItemCode, LastItemCode, ItemCode))
  return false;
 return RegisterEquipmentVisualEntry(Visual,Slot,ItemCode,LastItemCode,INDEX_NONE,CoverageGroup,LayerPriority);
}

bool AMoonfallHeroPawn::RegisterMagicalWeaponVisual(UStaticMeshComponent* Visual,EMoonfallWeaponMoveset Style,FName CoverageGroup,int32 LayerPriority)
{
 const int32 StyleId=static_cast<int32>(Style);
 if(!IsInGameThread()||IsTemplate()||IsActorBeingDestroyed()||!IsSafeEquipmentVisual(Visual)
     ||!MoonfallSpellBook::MagicalWeaponVisualMatches(StyleId,StyleId,true)
     ||LayerPriority<0||LayerPriority>255||(CoverageGroup.IsNone()&&LayerPriority!=0))return false;
 return RegisterEquipmentVisualEntry(Visual,0,0,0,StyleId,CoverageGroup,LayerPriority);
}

bool AMoonfallHeroPawn::MatchesEquipmentVisualEntryCode(const FMoonfallEquipmentVisualEntry& Entry,int32 Code) const
{
 if(Entry.MagicalStyle==INDEX_NONE)
  return MatchesEquipmentVisualCode(Entry.Slot,Entry.ItemCode,Entry.LastItemCode,Code);
 if(Entry.Slot!=0||!MoonfallEquipmentLayout::CanWearFullItem(Code,0,MoonfallEquipmentLayout::ActiveSlotCount))return false;
 return MoonfallSpellBook::MagicalWeaponVisualMatches(Entry.MagicalStyle,static_cast<int32>(GetWeaponMovesetForCode(Code)),true);
}

float AMoonfallHeroPawn::GetWeaponAttunementVisualStrength(int32 School) const
{
 if(!IsInGameThread()||IsTemplate()||IsActorBeingDestroyed()||!bWorldProgressInitialized
     ||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||bEquipmentCraftInProgress
     ||bEquipBestInProgress||bMerchantSaleInProgress||bTalentAllocationInProgress
     ||bReduceMotion||GetNetMode()==NM_DedicatedServer)return 0.f;
 int32 Trait=0,Rarity=0,Tier=0;
 if(!DecodeEquippedItem(GetEquipmentSlotCode(0),0,Trait,Rarity,Tier))return 0.f;
 return MoonfallSpellBook::AttunementVisualStrength(School,Trait,Tier,Rarity,Trait==3?GetSetPieceCount(3):0);
}

bool AMoonfallHeroPawn::RegisterEquipmentVisualEntry(UStaticMeshComponent* Visual,int32 Slot,int32 ItemCode,int32 LastItemCode,int32 MagicalStyle,FName CoverageGroup,int32 LayerPriority)
{
 EquipmentVisualEntries.RemoveAll([](const FMoonfallEquipmentVisualEntry& Entry) { return !Entry.Component.IsValid(); });
 for (const auto& Entry : EquipmentVisualEntries)
  if (Entry.Component.Get() == Visual)
   return Entry.Slot == Slot && Entry.ItemCode == ItemCode && Entry.LastItemCode == LastItemCode
       && Entry.MagicalStyle == MagicalStyle
       && Entry.CoverageGroup == CoverageGroup && Entry.LayerPriority == LayerPriority
       && MatchesEquipmentVisualFit(Entry);
 // Hard cap keeps wardrobe work bounded, even with many accessory variants.
 if (EquipmentVisualEntries.Num() >= 64) return false;
 FMoonfallEquipmentVisualEntry Entry;
 Entry.Component = Visual;
 Entry.FittedBody = GetMesh()->GetSkeletalMeshAsset();
 Entry.FittedPiece = Visual->GetStaticMesh();
 Entry.FittedSocket = Visual->GetAttachSocketName();
 Entry.Slot = Slot;
 Entry.ItemCode = ItemCode;
 Entry.LastItemCode = LastItemCode;
 Entry.MagicalStyle = MagicalStyle;
 Entry.bOriginalVisibility = Visual->IsVisible();
 Entry.CoverageGroup = CoverageGroup;
 Entry.LayerPriority = LayerPriority;
 EquipmentVisualEntries.Add(Entry);
 // Avoid displaying a piece before the committed loadout is available.
 Visual->SetVisibility(false, false);
 NextEquipmentVisualRefreshAt = 0.0;
 return true;
}

bool AMoonfallHeroPawn::UnregisterEquipmentVisual(UStaticMeshComponent* Visual)
{
 if (!IsInGameThread() || IsTemplate() || !IsValid(Visual)) return false;
 const int32 Index = EquipmentVisualEntries.IndexOfByPredicate(
     [Visual](const FMoonfallEquipmentVisualEntry& Entry) { return Entry.Component.Get() == Visual; });
 if (Index == INDEX_NONE) return false;
 const bool bOriginal = EquipmentVisualEntries[Index].bOriginalVisibility;
 const bool bRestore = MatchesEquipmentVisualFit(EquipmentVisualEntries[Index]);
 EquipmentVisualEntries.RemoveAtSwap(Index);
 NextEquipmentVisualRefreshAt = 0.0;
 if (bRestore && IsSafeEquipmentVisual(Visual) && Visual->IsVisible() != bOriginal)
  Visual->SetVisibility(bOriginal, false);
 return true;
}

bool AMoonfallHeroPawn::RefitEquipmentVisual(UStaticMeshComponent* Visual)
{
 if (!IsInGameThread() || IsTemplate() || IsActorBeingDestroyed() || !IsSafeEquipmentVisual(Visual))
  return false;
 auto* Entry = EquipmentVisualEntries.FindByPredicate(
     [Visual](const FMoonfallEquipmentVisualEntry& Candidate) { return Candidate.Component.Get() == Visual; });
 // A different piece or socket requires an explicit new registration.
 if (!Entry || Entry->FittedPiece.Get() != Visual->GetStaticMesh()
     || Entry->FittedSocket != Visual->GetAttachSocketName())
  return false;
 if (MatchesEquipmentVisualFit(*Entry)) return true;
 Entry->FittedBody = GetMesh()->GetSkeletalMeshAsset();
 // Preserve the originally captured visibility and equipment identity.
 // The next committed-loadout refresh determines actual visibility.
 if (Visual->IsVisible()) Visual->SetVisibility(false, false);
 NextEquipmentVisualRefreshAt = 0.0;
 return true;
}

void AMoonfallHeroPawn::GetEquipmentAppearanceSnapshot(TArray<EMoonfallEquipmentAppearanceState>& OutStates) const
{
 using State = EMoonfallEquipmentAppearanceState;
 OutStates.Init(State::Unavailable, MoonfallEquipmentLayout::ActiveSlotCount);
 if (!CanAccessEquipmentAppearance()) return;
 TArray<int32> Codes;
 GetValidatedEquipmentCodes(Codes);
 for (const auto& Entry : EquipmentVisualEntries)
 {
  const int32 Slot = Entry.Slot;
  if (!OutStates.IsValidIndex(Slot) || !Codes.IsValidIndex(Slot) || Codes[Slot] <= 0
      || !MatchesEquipmentVisualFit(Entry)
      || !MatchesEquipmentVisualEntryCode(Entry, Codes[Slot])) continue;
  OutStates[Slot] = AccumulateAppearanceState(OutStates[Slot], Entry.bAppearanceEnabled);
 }
}

bool AMoonfallHeroPawn::CanAccessEquipmentAppearance() const
{
 return IsInGameThread() && !IsTemplate() && !IsActorBeingDestroyed()
     && GetNetMode() != NM_DedicatedServer && IsLocallyControlled()
     && FMath::IsFinite(Health) && Health > 0.f && !EquipmentVisualEntries.IsEmpty()
     && bWorldProgressInitialized && !bWorldProgressLoadInProgress && !bWorldProgressSaveInProgress
     && !bEquipmentCraftInProgress && !bEquipBestInProgress && !bMerchantSaleInProgress
     && !bTalentAllocationInProgress;
}

EMoonfallEquipmentAppearanceState AMoonfallHeroPawn::GetEquipmentSlotAppearanceState(int32 Slot) const
{
 using State = EMoonfallEquipmentAppearanceState;
 if (!CanAccessEquipmentAppearance() || Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount)
  return State::Unavailable;
 TArray<int32> Codes;
 GetValidatedEquipmentCodes(Codes);
 if (!Codes.IsValidIndex(Slot) || Codes[Slot] <= 0) return State::Unavailable;
 State Current = State::Unavailable;
 for (const auto& Entry : EquipmentVisualEntries)
 {
  if (Entry.Slot != Slot || !MatchesEquipmentVisualFit(Entry)
      || !MatchesEquipmentVisualEntryCode(Entry, Codes[Slot])) continue;
  Current = AccumulateAppearanceState(Current, Entry.bAppearanceEnabled);
  if (Current == State::Mixed) break;
 }
 return Current;
}

bool AMoonfallHeroPawn::SetEquipmentSlotAppearanceEnabled(int32 Slot, bool bEnabled)
{
 if (!CanAccessEquipmentAppearance() || Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount)
  return false;
 TArray<int32> Codes;
 GetValidatedEquipmentCodes(Codes);
 if (!Codes.IsValidIndex(Slot) || Codes[Slot] <= 0) return false;
 bool bMatched = false;
 bool bChanged = false;
 for (auto& Entry : EquipmentVisualEntries)
 {
  if (Entry.Slot != Slot || !MatchesEquipmentVisualFit(Entry)
      || !MatchesEquipmentVisualEntryCode(Entry, Codes[Slot])) continue;
  bMatched = true;
  if (Entry.bAppearanceEnabled == bEnabled) continue;
  Entry.bAppearanceEnabled = bEnabled;
  bChanged = true;
 }
 if (bChanged)
 {
  // Re-evaluate all coverage groups even if the equipment menu is paused.
  RefreshEquipmentVisuals();
  NextEquipmentVisualRefreshAt = 0.0;
 }
 return bMatched;
}

bool AMoonfallHeroPawn::SetEquipmentAppearanceEnabled(UStaticMeshComponent* Visual, bool bEnabled)
{
 if (!IsInGameThread() || IsTemplate() || IsActorBeingDestroyed() || !IsSafeEquipmentVisual(Visual))
  return false;
 auto* Entry = EquipmentVisualEntries.FindByPredicate(
     [Visual](const FMoonfallEquipmentVisualEntry& Candidate) { return Candidate.Component.Get() == Visual; });
 if (!Entry || !MatchesEquipmentVisualFit(*Entry)) return false;
 if (Entry->bAppearanceEnabled == bEnabled) return true;
 Entry->bAppearanceEnabled = bEnabled;
 // Hiding is immediate. Showing must wait for validated equipment and layers.
 if (!bEnabled && Visual->IsVisible()) Visual->SetVisibility(false, false);
 // Re-evaluate coverage while a local character menu is paused, but only
 // against a committed loadout. Otherwise the bounded refresh will retry.
 if (CanAccessEquipmentAppearance()) RefreshEquipmentVisuals();
 NextEquipmentVisualRefreshAt = 0.0;
 return true;
}

bool AMoonfallHeroPawn::CollectCustomPlayerGarments(FGarmentParts& Outer,FGarmentParts& Under) const
{
 // Do not infer age or eligibility from appearance. Only reviewed adult
 // custom-player rigs explicitly enabled by their author are eligible.
 if(!IsInGameThread()||IsTemplate()||IsActorBeingDestroyed()||!IsLocallyControlled()
    ||GetNetMode()==NM_DedicatedServer||!bEnableAdultModularWardrobe
    ||!HasCustomPlayerPhysique()||!bWorldProgressInitialized
    ||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress)return false;
 const FName BodyTag(TEXT("Moonfall.ModularAdultBody"));
 const FName OuterTag(TEXT("Moonfall.ModularOuterGarment"));
 const FName UnderTag(TEXT("Moonfall.ModularUnderGarment"));
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body)||!Body->IsRegistered())return false;
 const USkeletalMesh* BodyAsset=Body->GetSkeletalMeshAsset();
 if(!Body->ComponentHasTag(BodyTag)||!IsValid(BodyAsset)||!IsValid(BodyAsset->GetSkeleton()))return false;
 TInlineComponentArray<USkeletalMeshComponent*> Components;
 GetComponents(Components);
 // Preflight the entire authored wardrobe before changing any visibility.
 // Unrelated skeletal attachments and the original body are never touched.
 for(auto* Part:Components){
  if(!IsValid(Part)||Part==Body)continue;
  const bool bOuter=Part->ComponentHasTag(OuterTag),bUnder=Part->ComponentHasTag(UnderTag);
  if(!bOuter&&!bUnder)continue;
  const USkeletalMesh* Asset=Part->GetSkeletalMeshAsset();
  if(bOuter==bUnder||Part->GetOwner()!=this||!Part->IsRegistered()
     ||Part->GetAttachParent()!=Body||!Part->GetAttachChildren().IsEmpty()
     ||!IsValid(Asset)||Asset->GetSkeleton()!=BodyAsset->GetSkeleton()
     ||Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision
     ||Part->GetGenerateOverlapEvents()||Part->IsSimulatingPhysics()
     ||Outer.Num()+Under.Num()>=32)return false;
  (bOuter?Outer:Under).Add(Part);
 }
 return !Outer.IsEmpty()&&!Under.IsEmpty();
}

bool AMoonfallHeroPawn::SetCustomPlayerBodyCoverage(EMoonfallBodyCoverage Coverage,bool bAllowAdultUnclothed)
{
 if(Coverage!=EMoonfallBodyCoverage::Clothed&&Coverage!=EMoonfallBodyCoverage::Underwear
    &&Coverage!=EMoonfallBodyCoverage::Unclothed)return false;
 if(Coverage==EMoonfallBodyCoverage::Unclothed&&!bAllowAdultUnclothed)return false;
 FGarmentParts Outer,Under;
 if(!CollectCustomPlayerGarments(Outer,Under))return false;
 // Restore coverage before revealing or hiding outer garments.
 const bool bShowUnder=Coverage!=EMoonfallBodyCoverage::Unclothed;
 const bool bShowOuter=Coverage==EMoonfallBodyCoverage::Clothed;
 for(auto* Part:Under)Part->SetVisibility(bShowUnder,false);
 for(auto* Part:Outer)Part->SetVisibility(bShowOuter,false);
 return true;
}

bool AMoonfallHeroPawn::GetCustomPlayerBodyCoverage(EMoonfallBodyCoverage& OutCoverage) const
{
 FGarmentParts Outer,Under;
 if(!CollectCustomPlayerGarments(Outer,Under))return false;
 bool bAnyOuter=false,bAnyUnder=false,bAllUnder=true;
 for(const auto* Part:Outer)bAnyOuter|=Part->IsVisible();
 for(const auto* Part:Under){bAnyUnder|=Part->IsVisible();bAllUnder&=Part->IsVisible();}
 OutCoverage=bAnyOuter?EMoonfallBodyCoverage::Clothed:bAnyUnder?EMoonfallBodyCoverage::Underwear:EMoonfallBodyCoverage::Unclothed;
 // Mixed underwear visibility is repaired to clothed by the next action.
 if(bAnyUnder&&!bAllUnder)OutCoverage=EMoonfallBodyCoverage::Unclothed;
 return true;
}

bool AMoonfallHeroPawn::CanUseWardrobeFooter() const
{
 if(!bInventoryOpen||!bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen
    ||bCharacterProfessionsPageOpen||bOptionsOpen||bTalentWebOpen||bSpellBookOpen
    ||bAtlasOpen||bResidentContextOpen||FocusedResident.IsValid()||!FMath::IsFinite(Health)||Health<=0.f)return false;
 const auto* PC=Cast<APlayerController>(Controller);
 if(!PC)return false;
 int32 W=0,H=0;PC->GetViewportSize(W,H);
 const auto V=MoonfallMenuScale::Viewport(float(W),float(H));
 const float PW=FMath::Min(720.f,FMath::Max(280.f,FMath::Min(V.Width-24.f,V.Width*0.48f)));
 const float PH=FMath::Min(860.f,FMath::Max(280.f,V.Height-24.f));
 FBox2D Bounds(ForceInit);
 return GetWardrobeFooterButton(0,0,PW,PH,Bounds);
}

bool AMoonfallHeroPawn::IsWardrobeRevealArmed() const
{
 const double Now=FPlatformTime::Seconds();
 return CanUseWardrobeFooter()&&FMath::IsFinite(Now)&&WardrobeRevealUntil>=Now&&WardrobeRevealUntil-Now<=5.0;
}

bool AMoonfallHeroPawn::StepCustomPlayerCoverage()
{
 if(!CanUseWardrobeFooter())return false;
 EMoonfallBodyCoverage Coverage;
 if(!GetCustomPlayerBodyCoverage(Coverage))return false;
 if(Coverage==EMoonfallBodyCoverage::Underwear){
  const double Now=FPlatformTime::Seconds();
  if(!FMath::IsFinite(Now)){WardrobeRevealUntil=-1.0;return false;}
  if(!IsWardrobeRevealArmed()){
   WardrobeRevealUntil=Now+5.0;
   return true;
  }
  // Ignore rapid duplicate activation across input devices.
  if(WardrobeRevealUntil-Now>4.5)return true;
  WardrobeRevealUntil=-1.0;
  return SetCustomPlayerBodyCoverage(EMoonfallBodyCoverage::Unclothed,true);
 }
 WardrobeRevealUntil=-1.0;
 return SetCustomPlayerBodyCoverage(Coverage==EMoonfallBodyCoverage::Clothed?
    EMoonfallBodyCoverage::Underwear:EMoonfallBodyCoverage::Clothed);
}

void AMoonfallHeroPawn::RefreshEquipmentVisuals()
{
 if (!bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bEquipBestInProgress || bMerchantSaleInProgress
     || bTalentAllocationInProgress || IsActorBeingDestroyed()) return;
 TArray<int32> Codes;
 GetValidatedEquipmentCodes(Codes);
 EquipmentVisualEntries.RemoveAll([](const FMoonfallEquipmentVisualEntry& Entry) { return !Entry.Component.IsValid(); });
 // Only equipped, still-safe components can suppress a lower layer.
 // Equal priorities coexist so multipart armor never hides itself.
 FMoonfallWardrobeLayerPolicy Layers;
 for (const auto& Entry : EquipmentVisualEntries)
 {
  if (!Entry.bAppearanceEnabled || Entry.CoverageGroup.IsNone() || !MatchesEquipmentVisualFit(Entry)
      || !Codes.IsValidIndex(Entry.Slot) || !MatchesEquipmentVisualEntryCode(Entry, Codes[Entry.Slot])) continue;
  Layers.Offer(Entry.CoverageGroup, Entry.LayerPriority, true);
 }
 for (const auto& Entry : EquipmentVisualEntries)
 {
  UStaticMeshComponent* Visual = Entry.Component.Get();
  // A repurposed component is no longer ours to modify. An unchanged
  // attachment on a different body must stay hidden until refitted.
  if (!IsOwnedEquipmentVisual(Visual) || Entry.FittedPiece.Get() != Visual->GetStaticMesh()
      || Entry.FittedSocket != Visual->GetAttachSocketName()) continue;
  const bool bWorn = MatchesEquipmentVisualFit(Entry) && Codes.IsValidIndex(Entry.Slot) && MatchesEquipmentVisualEntryCode(Entry, Codes[Entry.Slot]);
  const bool bVisible = Entry.bAppearanceEnabled && Layers.Shows(Entry.CoverageGroup, Entry.LayerPriority, bWorn);
  if (Visual->IsVisible() != bVisible) Visual->SetVisibility(bVisible, false);
 }
}

void AMoonfallHeroPawn::RefreshSwimPose()
{
 if(!IsValid(SwimPoseAnchor)) return;
 const FRotator Pose(MoonfallWaterRules::SwimPosePitch(
     bWaterSwimming,bWaterSubmerged,bReduceMotion,WaterVerticalSpeed),0.f,0.f);
 if(!SwimPoseAnchor->GetRelativeRotation().Equals(Pose,0.1f))
  SwimPoseAnchor->SetRelativeRotation(Pose);
}
void AMoonfallHeroPawn::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 if(MasterMenuFocusOwner!=INDEX_NONE){
  int32 W=0,H=0;
  if(const auto* PC=Cast<APlayerController>(Controller))PC->GetViewportSize(W,H);
  if(GetMasterMenuFocusPage()==INDEX_NONE||!MoonfallMasterMenu::FocusLayout(W,H).Valid)ClearMasterMenuFocus();
 }
 if(ControllerMoralityPressedAt>=0.0&&(!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f
    ||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen
    ||FocusedResident.IsValid()||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen
    ||bCharacterProfessionsPageOpen||bSpellBookOpen||bQuestLogOpen))
  ControllerMoralityPressedAt=-1.0;
 if(HasAuthority()&&bWorldProgressInitialized&&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress
    &&!bEquipmentCraftInProgress&&!bMerchantSaleInProgress&&!bEquipBestInProgress&&!bTalentAllocationInProgress){
  const float Before=MaxHealth;RefreshRuneHealthCapacity();
  if(Before!=MaxHealth)OnHealthChanged(Health,MaxHealth);
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 }
 if(auto* Pointer=BackpackPointerOwner.Get()){
  int32 PointerW=0,PointerH=0;
  Pointer->GetViewportSize(PointerW,PointerH);
  if(Pointer!=Controller||!CanUseBackpackPointer()||!Pointer->IsInputKeyDown(EKeys::F10)
     ||!Pointer->bShowMouseCursor||!MoonfallCurrencyLayout::ResolveBagButton(PointerW,PointerH).Valid)
   ReleaseBackpackPointer();
 }
 // Only explicitly registered wardrobe components incur a bounded refresh.
 // Read committed inventory state outside synchronous equipment transactions.
 if (!EquipmentVisualEntries.IsEmpty() && !IsActorBeingDestroyed() && GetNetMode() != NM_DedicatedServer)
 {
  const double VisualNow = FPlatformTime::Seconds();
  if (FMath::IsFinite(VisualNow) && VisualNow >= NextEquipmentVisualRefreshAt)
  {
   NextEquipmentVisualRefreshAt = VisualNow + 0.25;
   RefreshEquipmentVisuals();
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  }
 }
 if(WardrobeRevealUntil>=0.0&&!CanUseWardrobeFooter())WardrobeRevealUntil=-1.0;
 if(InventorySearchOverlay.IsValid()&&(!CanOpenInventorySearch()||InventorySearchController.Get()!=Controller))CloseInventorySearch();
 // Wall-clock interval, independent of simulation dilation and clamped timers.
 // Menus and defeat never pollute the last gameplay sample.
 if (IsLocallyControlled()) {
  const double Now=FPlatformTime::Seconds();
  const bool bGameplay=GetWorld() && !GetWorld()->IsPaused()
      && FMath::IsFinite(Health) && Health>0.f && !bOptionsOpen && !bInventoryOpen
      && !bAtlasOpen && !bTalentWebOpen && !bResidentContextOpen && !FocusedResident.IsValid()
      && !bCharacterStatsOpen && !bCharacterRacePageOpen && !bCharacterRepPageOpen
      && !bCharacterProfessionsPageOpen && !bSpellBookOpen && !bQuestLogOpen
      && !bWorldProgressLoadInProgress && !bWorldProgressSaveInProgress;
  PerformanceAudit.Observe(Now,bGameplay);
  if (bGameplay) UpdateRecoverySnapshot(Now);
  // Throttled estimates from the engine; no GPU flush or profiler capture.
  if (!bGameplay) { StageAuditWarmupUntil=Now+1.0; }
  else if (StageAuditWarmupUntil>=0 && Now>=StageAuditWarmupUntil) {
   // Keep the pre-menu reading while the menu is open; start a fresh
   // consecutive sample window after returning to gameplay.
   StageAudit.Reset();
   StageAuditWarmupUntil=-1;
   NextStageAuditAt=Now;
  }
  if (bGameplay && StageAuditWarmupUntil<0 && GDynamicRHI && GetNetMode()!=NM_DedicatedServer
       && Now>=NextStageAuditAt) {
   NextStageAuditAt=Now+0.25;
   StageAudit.Observe(FPlatformTime::ToMilliseconds(GGameThreadTime),
       FPlatformTime::ToMilliseconds(GRenderThreadTime),
       FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
  }
 }

 // A nonfinite frame delta must not poison the persistent autosave or
 // defeat/respawn timers, leaving the hero unable to save or respawn.
 const float SafeTimerDelta = FMath::IsFinite(DeltaSeconds)
     ? FMath::Clamp(DeltaSeconds, 0.f, 0.25f) : 0.f;
 // Native swimming mode, never a height-only guess about whether the hero is in water.
 const bool bWasSwimming = bWaterSwimming;
 const bool bWasSubmerged = bWaterSubmerged;
 WaterCameraDepth = 0.f;
 WaterBreathingDepth = 0.f;
 WaterStrokeSpeed = 0.f;
 WaterVerticalSpeed = 0.f;
 WaterCurrentStrength = 0.f;
 bWaterSwimming = FMath::IsFinite(Health) && Health > 0.f && GetCharacterMovement()
     && GetCharacterMovement()->IsSwimming();
 // An input queued in one movement mode must not execute in the other.
 if(bWasSwimming!=bWaterSwimming){
  SwordBuffer.Clear();
  DodgeBuffer.Clear();
  BufferedDodgeDirection = FVector::ZeroVector;
 }
 bWaterSubmerged = false;
 float WaterEyeDepth = 0.f;
 bool bValidWaterSurface = false;
 FVector WaterRelativePosition = FVector::ZeroVector;
 FVector WaterEyePosition = FVector::ZeroVector;
 FBox WaterVolumeBounds(ForceInit);
 TWeakObjectPtr<APhysicsVolume> SampledWaterVolume;
 if (bWaterSwimming) {
  APhysicsVolume* Volume = GetPhysicsVolume();
  if (IsValid(Volume) && Volume->bWaterVolume) {
   SampledWaterVolume=Volume;
   WaterVolumeBounds=Volume->GetComponentsBoundingBox(true);
   WaterEyePosition=GetPawnViewLocation();
   const FBox& Bounds=WaterVolumeBounds;
   const FVector& Eye=WaterEyePosition;
   // Authored water physics volumes must use their upper boundary as the surface.
   bValidWaterSurface = Bounds.IsValid && !Eye.ContainsNaN()
       && FMath::IsFinite(Bounds.Max.Z);
   if (bValidWaterSurface) {
    WaterEyeDepth = Bounds.Max.Z - Eye.Z;
    const FVector Center = Bounds.GetCenter();
    WaterRelativePosition = GetActorLocation()-FVector(Center.X,Center.Y,Bounds.Max.Z);
    bWaterSubmerged = FMath::IsFinite(WaterEyeDepth) && WaterEyeDepth > 0.f;
    WaterBreathingDepth=bWaterSubmerged?FMath::Max(0.f,WaterEyeDepth):0.f;
    if (IsValid(FollowCamera)) {
     const FVector CameraPosition = FollowCamera->GetComponentLocation();
     if (!CameraPosition.ContainsNaN() && Bounds.IsInsideOrOn(CameraPosition))
      WaterCameraDepth = FMath::Max(0.f,float(Bounds.Max.Z-CameraPosition.Z));
    }
   }
  }
 }
 bInsideAirPocket = false;
 if (bWaterSwimming && bWaterSubmerged && GetCapsuleComponent()) {
  const FVector& Eye=WaterEyePosition;
  if (!Eye.ContainsNaN()) {
   // Fast path: reuse cached capsule overlaps.
   AirPocketActorScratch.Reset();
   GetCapsuleComponent()->GetOverlappingActors(AirPocketActorScratch, AMoonfallAirPocket::StaticClass());
   for (AActor* Actor : AirPocketActorScratch) {
    const auto* Pocket=Cast<AMoonfallAirPocket>(Actor);
    if (IsValid(Pocket) && Pocket->ContainsEye(Eye)) {
     bInsideAirPocket=true;
     break;
    }
   }
   AirPocketActorScratch.Reset();
   // Cache nearby candidates, not breathing permission. Exact containment
   // is still checked every frame; movement beyond 10 cm refreshes the cache.
   if (!bInsideAirPocket && GetWorld()) {
    const double Now=GetWorld()->GetTimeSeconds();
    if (MoonfallWaterRules::RefreshPocketCandidates(Now,LastAirPocketQueryTime,
        FVector::DistSquared(Eye,LastAirPocketQueryEye))) {
     NearbyAirPocketCandidates.Reset();
     AirPocketOverlapScratch.Reset();
     FCollisionObjectQueryParams Objects;
     Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
     FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallAirPocketEye),false,this);
     GetWorld()->OverlapMultiByObjectType(AirPocketOverlapScratch,Eye,FQuat::Identity,Objects,
         FCollisionShape::MakeSphere(25.f),Params);
     for (const FOverlapResult& Hit : AirPocketOverlapScratch)
      if (auto* Pocket=Cast<AMoonfallAirPocket>(Hit.GetActor()))
       if (IsValid(Pocket)) NearbyAirPocketCandidates.AddUnique(TWeakObjectPtr<AMoonfallAirPocket>(Pocket));
     AirPocketOverlapScratch.Reset();
     LastAirPocketQueryEye=Eye;
     LastAirPocketQueryTime=Now;
    }
    for (const auto& Candidate : NearbyAirPocketCandidates) {
     const auto* Pocket=Candidate.Get();
     if (IsValid(Pocket) && Pocket->ContainsEye(Eye)) {
      bInsideAirPocket=true;
      break;
     }
    }
   }
  }
 } else {
  NearbyAirPocketCandidates.Reset();
  // Release unusually large scratch allocations when leaving underwater play.
  if(AirPocketActorScratch.Max()>64)AirPocketActorScratch.Empty();
  if(AirPocketOverlapScratch.Max()>128)AirPocketOverlapScratch.Empty();
  LastAirPocketQueryTime=-1.0;
 }
 if (bWaterSwimming) {
  const FVector Velocity = GetVelocity();
  if (!Velocity.ContainsNaN()) {
   WaterStrokeSpeed = float(Velocity.Size2D());
   WaterVerticalSpeed = float(Velocity.Z);
  }
 }
 RefreshAirPocketGuide();
 RefreshSwimPose();
 RefreshImmersionVisual(bWasSwimming != bWaterSwimming || bWasSubmerged != bWaterSubmerged);
 // Smooth the short pose using the existing hero Tick, never a new timer.
 if(GetWorld()&&!bReduceMotion&&Health>0.f){
  const float Age=GetWorld()->GetTimeSeconds()-AscensionPresentationStartedAt;
  if((Age>=0.f&&Age<MoonfallWorldPolicy::AscensionPresentationSeconds)||bAscensionPoseApplied)
   RefreshMoralityAdornments();
 }else if(bAscensionPoseApplied)RefreshMoralityAdornments();
 if (bWasSwimming != bWaterSwimming || bWasSubmerged != bWaterSubmerged) {
  OnSwimmingStateChanged(bWaterSwimming,bWaterSubmerged);
  if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()) return;
 }
 // Resolve the dedicated preview once for both discovery and current input.
 if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()) return;
 TWeakObjectPtr<UWorld> WaterPreviewWorld;
 TWeakObjectPtr<AMoonfallNorthPreviewGameMode> WaterPreviewMode;
 if (bWaterSwimming && bValidWaterSurface && bPersistentSaveWritesBlocked
     && SampledWaterVolume.IsValid() && GetPhysicsVolume()==SampledWaterVolume.Get()
     && UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("DeepWatersPreview")) {
  WaterPreviewWorld=GetWorld();
  WaterPreviewMode=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
 }
 // Discover wrecks only while actually swimming through their open interiors.
 if (IsLocallyControlled() && WaterPreviewMode.IsValid()) {
  if (auto* Preview = WaterPreviewMode.Get()) {
   const int32 Province=ResolveFishingProvince(GetPhysicsVolume());
   if(MoonfallRegionalFishing::Valid(Province)) Preview->DiscoverRegionalWater(Province);
   else {
   const FVector WreckCenters[] = {FVector(-2200,-1250,-260),FVector(2200,1250,-260)};
   for (int32 I=0; I<2; ++I) {
    const FVector Offset=WaterRelativePosition-WreckCenters[I];
    if (!Offset.ContainsNaN() && FMath::Abs(Offset.X)<=180.f
        && FMath::Abs(Offset.Y)<=100.f && FMath::Abs(Offset.Z)<=90.f)
     Preview->DiscoverWreck(I);
   }
   const FVector CaveCenters[] = {FVector(-3800,2200,-255),FVector(3800,-2200,-255)};
   const auto* Volume=GetPhysicsVolume();
   if (IsValid(Volume) && Volume==SampledWaterVolume.Get() && WaterVolumeBounds.IsValid) {
    const FVector Extent=WaterVolumeBounds.GetExtent();
    if (Extent.X>=6000.0 && Extent.Y>=4500.0) {
     for (int32 I=0; I<2; ++I) {
      const FVector Offset=WaterRelativePosition-CaveCenters[I];
      if (!Offset.ContainsNaN() && FMath::Abs(Offset.X)<=180.f
          && FMath::Abs(Offset.Y)<=160.f && FMath::Abs(Offset.Z)<=70.f)
       Preview->DiscoverCave(I);
     }
    }
   }
  }
  }
 }
 if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()) return;
 const bool bNeedsBreath = bWaterSubmerged && !bInsideAirPocket;
 // Swim through native collision, never teleport or bypass the movement component.
 const bool bCanSteerWater=bWaterSwimming && bValidWaterSurface && SampledWaterVolume.IsValid()
     && GetPhysicsVolume()==SampledWaterVolume.Get() && CanSteerSwimming();
 WaterVerticalIntent=MoonfallWaterRules::ResolveVerticalIntent(WaterVerticalIntent,bCanSteerWater,WaterEyeDepth);
 if (WaterVerticalIntent != 0)
  AddMovementInput(FVector::UpVector, float(WaterVerticalIntent));
 // Gentle horizontal flow only in the dedicated preview. Native movement
 // retains collision, acceleration limits and full player steering authority.
 if (bCanSteerWater && bPersistentSaveWritesBlocked
     && WaterPreviewWorld.Get()==GetWorld() && WaterPreviewMode.IsValid()
     && SampledWaterVolume.IsValid() && GetPhysicsVolume()==SampledWaterVolume.Get()) {
  const FVector Flow=MoonfallWaterCurrent::Input(WaterRelativePosition,WaterVerticalIntent>0,bInsideAirPocket);
  WaterCurrentStrength=float(Flow.Size());
  if (WaterCurrentStrength>0.f)
   AddMovementInput(Flow.GetSafeNormal(),WaterCurrentStrength);
 }
 if (bWaterSwimming) {
  GetWaterTraversalBonuses(WaterBreathScale,WaterSwimScale);
  if (auto* Movement = GetCharacterMovement())
   Movement->MaxSwimSpeed = NormalWalkSpeed * MoonfallWaterRules::SurfaceSpeedScale * WaterSwimScale;
 } else {
  WaterBreathScale = MoonfallWaterRules::BreathMultiplier(bRaceChosen,RaceId);
  WaterSwimScale = 1.f;
  if (auto* Movement = GetCharacterMovement())
   Movement->MaxSwimSpeed = NormalWalkSpeed * MoonfallWaterRules::SurfaceSpeedScale;
 }
 const float BreathScale = WaterBreathScale;
 const auto* SwimMovement=GetCharacterMovement();
 WaterBreathExertion=MoonfallWaterRules::BreathExertion(bNeedsBreath,
     float(GetVelocity().Size()),IsValid(SwimMovement)?SwimMovement->MaxSwimSpeed:0.f,
     bNeedsBreath&&IsRecentlyInCombatForAmbientAI());
 const bool bWaterPaused = !GetWorld() || GetWorld()->IsPaused();
 float ProtectedSeconds=0.f;
 if (bPersistentSaveWritesBlocked && FMath::IsFinite(Health) && Health>0.f
     && FMath::IsFinite(WaterTonicRemaining))
  ProtectedSeconds=FMath::Clamp(WaterTonicRemaining,0.f,SafeTimerDelta);
 if (!FMath::IsFinite(Health) || Health <= 0.f || !bPersistentSaveWritesBlocked)
  WaterTonicRemaining = 0.f;
 else
  WaterTonicRemaining = MoonfallWaterRules::AdvanceTonic(WaterTonicRemaining,SafeTimerDelta,bWaterPaused,MoonfallWaterRules::MaxMasteryTonicDuration);
 if (bPersistentSaveWritesBlocked && GetWorld() && bWaterSwimming
     && MoonfallWaterRules::ShouldUseTonic(Oxygen,WaterTonicRemaining,bNeedsBreath,bWaterPaused)) {
  auto* Preview = GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  if (IsValid(Preview) && Preview->ConsumeBreathingTonic()) {
   WaterTonicRemaining = float(Preview->GetTonicDurationSeconds());
   Oxygen = MoonfallWaterRules::MaxAir;
   ProtectedSeconds=SafeTimerDelta;
  }
 }
 const bool bDrowningPulse = MoonfallWaterRules::AdvanceBreathFrame(Oxygen,DrowningExposureSeconds,
     SafeTimerDelta,bWaterSwimming,bNeedsBreath,bWaterPaused,ProtectedSeconds,BreathScale,WaterBreathExertion);
 if (bDrowningPulse && FMath::IsFinite(MaxHealth) && MaxHealth > 0.f) {
  TGuardValue<bool> DrowningGuard(bApplyingDrowningDamage, true);
  TGuardValue<bool> NoBlockGuard(bIncomingDamageDodgeOnly, true);
  TGuardValue<bool> NoSourceGuard(bHasIncomingDamageSource, false);
  ApplyMoonfallDamage(MaxHealth * MoonfallWaterRules::DrowningHealthFraction);
  if (!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()) return;
 }
 if (bPersistentSaveWritesBlocked && GetWorld()) {
  const float SchoolScanNow = GetWorld()->GetTimeSeconds();
  if (FMath::IsFinite(SchoolScanNow)
      && (!FMath::IsFinite(NextFishingSchoolScan) || SchoolScanNow >= NextFishingSchoolScan))
   RefreshFishingSchools(SchoolScanNow);
 }
 if (Fishing.Stage!=MoonfallFishing::EStage::Idle) {
  const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
  bool bCaughtThisTick=false;
  const auto PreviousStage=Fishing.Stage;
  const bool bEligible=CanContinueFishing();
  if (Fishing.Advance(Now,bEligible)) {
   FishingEndNotice=MoonfallFishing::EEndNotice::None;
   auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
   // Reel completion awards directly to profession stock, regardless of
   // ground auto-loot settings. No F pickup or physical loot actor.
   bFishingCaught=IsValid(Preview)&&IsFishingWaterValid(true)&&Preview->CatchOceanFish(FishingSchoolId,FishingProvince);
   FishingNoticeUntil=Now+4.f;
   bCaughtThisTick=bFishingCaught;
  }
  if (Fishing.Stage==MoonfallFishing::EStage::Idle) {
   FishingWaterVolume.Reset();
   const auto EndNotice=MoonfallFishing::EndNotice(PreviousStage,Fishing.Stage,bEligible,Now);
   if (EndNotice!=MoonfallFishing::EEndNotice::None) {
    FishingEndNotice=EndNotice;
    bFishingCaught=false;
    FishingNoticeUntil=FMath::IsFinite(Now)&&Now>=0.f?Now+4.f:0.f;
   }
  }
  SyncFishingPresentation(bCaughtThisTick);
 }
 // Throttled automatic pickup uses the same authoritative world-loot collection API as manual pickup.
 if (bAutoLootEnabled && FMath::IsFinite(DeltaSeconds) && DeltaSeconds > 0.f && Health > 0.f
     && HasAuthority() && FMath::IsFinite(Health) && !IsActorBeingDestroyed()
     && !bWorldProgressSaveInProgress && !bWorldProgressLoadInProgress && !FocusedResident.IsValid()
     && !bCharacterStatsOpen && !bCharacterRacePageOpen && !bCharacterRepPageOpen
     && !bCharacterProfessionsPageOpen && !bSpellBookOpen && !bQuestLogOpen
     && !bTalentWebOpen && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bResidentContextOpen) {
  if (!FMath::IsFinite(AutoLootElapsed) || AutoLootElapsed < 0.f) AutoLootElapsed = 0.f;
  AutoLootElapsed += FMath::Min(DeltaSeconds, 1.f);
  if (AutoLootElapsed >= 0.35f) {
   AutoLootElapsed = FMath::Fmod(AutoLootElapsed, 0.35f);
   TGuardValue<bool> AutoLootGuard(bAutoLootDispatch,true);
   PickupNearestGroundLoot();
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  }
 } else AutoLootElapsed = 0.f;
 // Only track pointer motion while dragging the inventory scrollbar.
 if (bInventoryScrollbarDragging) {
  if (!bInventoryOpen || bCharacterStatsOpen || bOptionsOpen || !FMath::IsFinite(Health) || Health < 0.f)
   bInventoryScrollbarDragging = false;
  else
   ScrollInventoryToMouseTrack();
 }
 if(RingDragCode>0&&(!CanEditEquippedRings()
     ||!HasVisibleInventoryPointerSurface(Controller)
     ||RingDragInventoryRevision!=EquipmentInventoryRevision
     ||RingDragLoadoutFingerprint!=GetEquipmentLoadoutFingerprint()))
  ClearRingPointerDrag();
 if(RingNavigationIndex!=INDEX_NONE&&!CanFocusRingNavigation())ClearRingNavigationFocus();
 // Latch interruption until explicit acknowledgement: resuming out of
 // combat must not resurrect a held swap or turn confirm into bag equip.
 if(RingNavigationSwapSource!=INDEX_NONE&&!bRingNavigationSwapInterrupted
     &&(!CanEditEquippedRings()||RingNavigationSwapRevision!=EquipmentInventoryRevision
         ||RingNavigationSwapFingerprint!=GetEquipmentLoadoutFingerprint()))
  bRingNavigationSwapInterrupted=true;
 // Dialogue focus and modal state must agree. A stale focused resident
 // otherwise blocks movement/attacks and keeps enemy AI paused indefinitely.
 // This is a cheap pointer check, with no per-frame actor search or trace.
 if (!bResidentContextOpen && FocusedResident.IsValid()) {
  CloseResidentContext();
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 }
 // A streaming/despawned resident must not leave player cursor or input locked.
 if (bResidentContextOpen) {
  const AMoonfallWorldNPC* Resident = FocusedResident.Get();
  // Check cheap safety/range every tick. Full LOS is revalidated only
  // on actual choices, avoiding a world trace on every player frame.
  const float Range = IsValid(Resident) && FMath::IsFinite(Resident->InteractRange)
      ? FMath::Clamp(Resident->InteractRange, 50.f, 400.f) : 0.f;
  if (!IsValid(Resident) || Resident->IsActorBeingDestroyed() || Resident->GetWorld()!=GetWorld()
      || !FMath::IsFinite(Health) || Health <= 0.f || bOptionsOpen || bInventoryOpen ||
      Range <= 0.f || GetActorLocation().ContainsNaN() ||
      Resident->GetActorLocation().ContainsNaN() ||
      FVector::DistSquared(GetActorLocation(), Resident->GetActorLocation()) > FMath::Square(Range)) {
   CloseResidentContext();
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  }
 }
 if(PendingVaultCode!=0&&!IsVaultConfirmationCurrent())ClearMerchantConfirmation();
 if(PendingBagUpgradeCapacity!=0&&!IsBagUpgradeConfirmationCurrent())ClearMerchantConfirmation();
 // Combat or changed equipment invalidates a pending trade even if the menu stays open.
 if(bMerchantConfirmPending&&!IsMerchantConfirmationCurrent())ClearMerchantConfirmation();
 // Replay one deliberately buffered dodge before a pending sword swing.
 if (DodgeBuffer.HasPending()) {
  const float DodgeNow = GetWorld() ? GetWorld()->GetTimeSeconds() : -1.f;
  const bool bCanDodge = GetWorld() && FMath::IsFinite(Health) && Health > 0.f
     && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bTalentWebOpen
     && !bResidentContextOpen && !FocusedResident.IsValid()
     && !IsActorBeingDestroyed() && !bResolvingCombatAction
     && !bWorldProgressLoadInProgress && !bWorldProgressSaveInProgress
     && !bEquipmentCraftInProgress && !bTalentAllocationInProgress
     && !bCharacterStatsOpen && !bCharacterRacePageOpen && !bCharacterRepPageOpen
     && !bCharacterProfessionsPageOpen && !bSpellBookOpen && !bQuestLogOpen
     && GetCharacterMovement() && !GetCharacterMovement()->IsSwimming()
     && FMath::IsFinite(NextDodgeAt) && FMath::IsFinite(DamageImmunityUntil)
     && FMath::IsFinite(DodgeCooldown) && DodgeCooldown>0.f
     && FMath::IsFinite(Stamina) && FMath::IsFinite(MaxStamina) && MaxStamina>0.f
     && FMath::IsFinite(DodgeStaminaCost) && DodgeStaminaCost>=0.f && Stamina>=DodgeStaminaCost
     && FMath::IsFinite(DodgeLaunchSpeed) && DodgeLaunchSpeed>0.f
     && !BufferedDodgeDirection.ContainsNaN() && !BufferedDodgeDirection.IsNearlyZero();
  if (DodgeBuffer.Consume(DodgeNow, FMath::Max(NextDodgeAt, DamageImmunityUntil), bCanDodge)) {
   SwordBuffer.Clear(); // A committed defensive replay owns this dispatch.
   TGuardValue<bool> DispatchGuard(bDispatchingBufferedDodge, true);
   Dodge();
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  }
  // Consume also clears expired or invalid input without dispatching.
  if (!DodgeBuffer.HasPending()) BufferedDodgeDirection = FVector::ZeroVector;
 }
 // A second click shortly before recovery may queue exactly one next swing.
 // No extra timer, animation, actor scan, trace, or stamina charge per frame.
 // All modal/defense transitions discard it before an attack can resolve.
 if (SwordBuffer.HasPending()) {
  const float CombatNow = GetWorld() ? GetWorld()->GetTimeSeconds() : -1.f;
  const bool bCanDispatchBufferedMelee = GetWorld() && Health > 0.f
    && FMath::IsFinite(Health) && !bOptionsOpen && !bInventoryOpen
    && !bAtlasOpen && !bTalentWebOpen && !bResidentContextOpen
    && !FocusedResident.IsValid() && !bGuarding && !bRightHandSpellReadied
    && !bResolvingCombatAction && !DodgeBuffer.HasPending()
    && HasAuthority() && !GetWorld()->IsPaused() && !bRespawnInProgress
    && BufferedSwordWeaponInstance==WornRuneInstanceIds[0]
    && BufferedSwordWeaponCode==GetEquipmentSlotCode(0)
    && BufferedSwordWeaponStyle==static_cast<int32>(GetEquippedWeaponMoveset())
    && !IsActorBeingDestroyed() && !bWorldProgressLoadInProgress && !bWorldProgressSaveInProgress
    && !bEquipmentCraftInProgress && !bTalentAllocationInProgress
    && !bCharacterStatsOpen && !bCharacterRacePageOpen && !bCharacterRepPageOpen
    && !bCharacterProfessionsPageOpen && !bSpellBookOpen && !bQuestLogOpen;
  if (SwordBuffer.Consume(CombatNow, NextMeleeAttackAt, bCanDispatchBufferedMelee))
   MeleeAttack();
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 // Keep one save slot forever; only alive characters overwrite the checkpoint.
 if (Health > 0.f) {
  RevealAtlasAtWorldLocation();
  DefeatElapsedSeconds = 0.f;
  if (!FMath::IsFinite(SecondsSinceLastWorldSave)) SecondsSinceLastWorldSave = 0.f;
  SecondsSinceLastWorldSave += SafeTimerDelta;
  SecondsSinceLastWorldSave = FMath::Clamp(SecondsSinceLastWorldSave, 0.f, CharacterAutosaveIntervalSeconds);
  // A failed synchronous save must not retry on every rendered frame.
  // Keep the normal two-minute cadence and leave manual transactions unaffected.
  if (SecondsSinceLastWorldSave >= CharacterAutosaveIntervalSeconds && GetWorld()
      && FMath::IsFinite(GetWorld()->GetTimeSeconds())
      && bWorldProgressInitialized && !bWorldProgressLoadInProgress && !bPersistentSaveWritesBlocked) {
   const float SaveNow = GetWorld()->GetTimeSeconds();
   if (!FMath::IsFinite(NextSafeCheckpointAt)) NextSafeCheckpointAt = SaveNow;
   if (SaveNow >= NextSafeCheckpointAt) {
    if (SaveWorldProgress()) SecondsSinceLastWorldSave = 0.f;
    else NextSafeCheckpointAt = SaveNow + CharacterAutosaveRetrySeconds;
   }
  }
 } else {
  // Give players unlimited time to select equipment while defeated.
  if (!bInventoryOpen) {
   if(!FMath::IsFinite(DefeatElapsedSeconds)||DefeatElapsedSeconds<0.f)DefeatElapsedSeconds=0.f;
   DefeatElapsedSeconds=FMath::Min(3.f,DefeatElapsedSeconds+SafeTimerDelta);
   if (DefeatElapsedSeconds >= 3.f) RespawnAtCheckpoint();
  }
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 UpdateNativeFinisher(DeltaSeconds);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 // Expire the visible combo stage even if the player stops attacking.
 // Also discard defeated or destroyed targets to avoid a stale combo HUD.
 if (HitComboStage > 0 && GetWorld()) {
  const float ComboNow = GetWorld()->GetTimeSeconds();
  const float ComboWindow = FMath::IsFinite(HitComboWindowSeconds)
      ? FMath::Clamp(HitComboWindowSeconds, 0.5f, 4.f) : 2.f;
  const AMoonfallEnemy* ComboTarget = LastHitComboTarget.Get();
  if (!FMath::IsFinite(Health) || Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || !IsValid(ComboTarget)
       || bTalentWebOpen || bResidentContextOpen || FocusedResident.IsValid()
       || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen
       || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
       || ComboTarget->IsActorBeingDestroyed() || ComboTarget->GetWorld()!=GetWorld()
       || !FMath::IsFinite(ComboTarget->Health) || ComboTarget->Health <= 0.f
       || !FMath::IsFinite(ComboNow) || !FMath::IsFinite(LastSuccessfulHitAt)
      || ComboNow < LastSuccessfulHitAt || ComboNow - LastSuccessfulHitAt > ComboWindow) {
   HitComboStage = 0;
   LastHitComboTarget.Reset();
   LastSuccessfulHitAt = -100.f;
  }
 }
 // Bounded camera impulse, no camera shake object or spawned effects.
 // Never allow invalid frame time or camera impulse to contaminate the boom.
 if (!FMath::IsFinite(ImpactCameraOffset)) ImpactCameraOffset = 0.f;
 // Reduced Motion can also be set directly by a Blueprint. Never retain
 // a hidden impulse that could reappear if the setting is switched off.
 const bool bCameraModal=bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bQuestLogOpen
     ||bResidentContextOpen||FocusedResident.IsValid()||bSpellBookOpen||bCharacterStatsOpen
     ||bCharacterRacePageOpen||bCharacterRepPageOpen||bCharacterProfessionsPageOpen
     ||bRespawnInProgress||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||GetWorld()->IsPaused()
     ||!FMath::IsFinite(Health)||Health<=0.f;
 if (bReduceMotion || bCameraModal) {
  ImpactCameraOffset = 0.f;
  LastOffensiveImpactAt = -100.f;
 }
 const float SafeCameraDelta = FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.1f) : 0.f;
 if(bCameraPreferencesDirty&&FPlatformTime::Seconds()>=CameraPreferencesFlushAt)FlushCameraPreferences();
 const float CameraNow=GetWorld()->GetTimeSeconds();
 const float CameraFinisherAge=CameraNow-NativeFinisherStartedAt;
 const bool bCameraFinisher=FMath::IsFinite(CameraFinisherAge)&&CameraFinisherAge>=0.f&&CameraFinisherAge<NativeFinisherDuration;
 const bool bCameraCombat=FMath::IsFinite(CameraNow)&&FMath::IsFinite(CombatRecoveryEndsAt)&&CameraNow<CombatRecoveryEndsAt;
 const FVector CameraVelocity=GetVelocity();
 const bool bCameraSprint=bSprintHeld&&!bSprintExhausted&&!bGuarding&&!bWaterSwimming
     &&!CameraVelocity.ContainsNaN()&&CameraVelocity.SizeSquared2D()>FMath::Square(10.f)
     &&FMath::IsFinite(Stamina)&&Stamina>0.f;
 const auto CameraFraming=MoonfallImpactFeedback::Framing(CameraDistance,CameraBaseFov,bCameraSprint,bCameraCombat,bWaterSwimming,bCameraFinisher,bReduceMotion,bCameraModal,CameraFovMode);
 const float SafeDistance=CameraFraming.Distance;
 const bool bHasCamera=IsValid(CameraBoom);
 const float CurrentCameraDistance = bHasCamera && FMath::IsFinite(CameraBoom->TargetArmLength)
     ? FMath::Clamp(CameraBoom->TargetArmLength, 250.f, 874.f) : SafeDistance;
 const auto CameraFrame=MoonfallImpactFeedback::AdaptiveCamera(
     FMath::Clamp(ImpactCameraOffset, 0.f, 24.f),CurrentCameraDistance,SafeDistance,SafeCameraDelta,bReduceMotion,bCameraModal);
 ImpactCameraOffset=CameraFrame.Offset;
 if(bHasCamera)CameraBoom->TargetArmLength=CameraFrame.Distance;
 if(bHasCamera){
  // SocketOffset participates in the spring arm's native collision sweep.
  const float Shoulder=MoonfallImpactFeedback::ShoulderOffset(CameraShoulder,CameraDistance,bCameraCombat,bWaterSwimming,bCameraFinisher,bReduceMotion,bCameraModal);
  FVector Socket=CameraBoom->SocketOffset;
  if(Socket.ContainsNaN())Socket=FVector::ZeroVector;
  Socket.Y=MoonfallImpactFeedback::AdvanceShoulder(static_cast<float>(Socket.Y),Shoulder,SafeCameraDelta,bReduceMotion);
  CameraBoom->SocketOffset=Socket;
 }
 if(IsValid(FollowCamera)){
  // When the native sweep compresses the arm, avoid additional wide-angle distortion.
  const bool bObstructed=bHasCamera&&CameraBoom->IsCollisionFixApplied();
  CameraObstructionHold=bCameraModal||bReduceMotion?0.f:MoonfallImpactFeedback::ObstructionHold(CameraObstructionHold,bObstructed,SafeCameraDelta);
  const bool bSuppressDynamic=bObstructed||CameraObstructionHold>0.f;
  const float Fov=MoonfallImpactFeedback::AdvanceFov(FollowCamera->FieldOfView,bSuppressDynamic?MoonfallImpactFeedback::SafeFov(CameraBaseFov):CameraFraming.Fov,SafeCameraDelta,bReduceMotion);
  if(!FMath::IsNearlyEqual(FollowCamera->FieldOfView,Fov,.001f)||!FMath::IsFinite(FollowCamera->FieldOfView))FollowCamera->SetFieldOfView(Fov);
 }
 // Mana regenerates during gameplay and while a menu is open.
 const float SafeRecoveryDelta = FMath::IsFinite(DeltaSeconds) ? FMath::Clamp(DeltaSeconds, 0.f, 0.1f) : 0.f;
 const float MenuRecoveryBoost = (bOptionsOpen || bInventoryOpen || bAtlasOpen) && FMath::IsFinite(MenuRecoveryMultiplier)
     ? FMath::Clamp(MenuRecoveryMultiplier, 1.f, 2.f) : 1.f;
 // WoW-style pacing: combat mana regenerates more slowly; resting restores full pace.
 const bool bInCombatRecoveryWindow = GetWorld() && GetWorld()->GetTimeSeconds() < CombatRecoveryEndsAt;
 const float CombatManaFactor = bInCombatRecoveryWindow
     ? (FMath::IsFinite(CombatManaRegenMultiplier)
         ? FMath::Clamp(CombatManaRegenMultiplier, 0.f, 1.f) : 0.5f) : 1.f;
 if (FMath::IsFinite(Health) && Health > 0.f && FMath::IsFinite(Mana) && FMath::IsFinite(MaxMana) && MaxMana > 0.f
     && FMath::IsFinite(ManaRegenPerSecond) && ManaRegenPerSecond > 0.f && Mana >= 0.f && Mana < MaxMana
     && SafeRecoveryDelta>0.f) {
  const int32 OwnedAccessoryCode = GetEquipmentSlotCode(2);
  Mana = FMath::Min(MaxMana, Mana + FMath::Clamp(ManaRegenPerSecond, 0.f, 250.f) * (1.f + GetRaceManaRegenBonus()) * MenuRecoveryBoost * CombatManaFactor
      * (1.f + MoonfallAttributes::AccessoryTierManaBonus(ValidEquippedTier(OwnedAccessoryCode, 2))
        + MoonfallAttributes::AccessoryFocusManaBonus(ValidEquippedTraitRarity(OwnedAccessoryCode, 2, 3) > 0.f)
        + MoonfallAttributes::AccessoryRarityManaBonus(ValidEquippedRarity(OwnedAccessoryCode, 2))
        + MoonfallAttributes::ThreePieceSetBonus(3,GetSetPieceCount(3))
        + MoonfallAttributes::InsightManaBonus(GetInsight()))
      * SafeRecoveryDelta);
 }
 // Recovery in any menu, including the Atlas, is bounded and never revives a defeated hero.
 if ((bOptionsOpen || bInventoryOpen || bAtlasOpen) && Health > 0.f && FMath::IsFinite(Health)
     && FMath::IsFinite(MaxHealth) && MaxHealth > 0.f && Health < MaxHealth
     && FMath::IsFinite(MenuHealthRegenPerSecond) && MenuHealthRegenPerSecond > 0.f
     && GetWorld() && GetWorld()->GetTimeSeconds() >= MenuHealthRegenStartsAt
     && !bInCombatRecoveryWindow) {
  const float BeforeRegen = Health;
  Health = FMath::Min(MaxHealth, Health + FMath::Clamp(MenuHealthRegenPerSecond, 0.f, 20.f)
      * SafeRecoveryDelta);
  if (Health > BeforeRegen) {
   OnHealthChanged(Health, MaxHealth);
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  }
 }
 // Sprint drains only while moving, and never drains while a menu is open.
 const float StaminaDelta = SafeRecoveryDelta;
 // Exhaustion requires releasing sprint before another burst; guard and dodge
 // immediately cancel sprint speed so defense cannot inherit a free boost.
 if (!FMath::IsFinite(Stamina) || !FMath::IsFinite(MaxStamina) || MaxStamina <= 0.f) {
  // Invalid runtime/Blueprint values should not spread through movement or HUD.
  bSprintExhausted = true;
 } else {
  Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);
  if (bSprintHeld && Stamina <= 0.f) bSprintExhausted = true;
 }
 const bool bCanSprint = !bWaterSwimming && bSprintHeld && !bSprintExhausted && !bGuarding && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && FMath::IsFinite(Health) && Health > 0.f
     && !bTalentWebOpen && !bResidentContextOpen && !FocusedResident.IsValid()
     && !bCharacterStatsOpen && !bCharacterRacePageOpen && !bCharacterRepPageOpen && !bCharacterProfessionsPageOpen && !bSpellBookOpen && !bQuestLogOpen
     && !IsActorBeingDestroyed() && !bWorldProgressLoadInProgress && !bWorldProgressSaveInProgress
     && FMath::IsFinite(Stamina) && FMath::IsFinite(MaxStamina) && MaxStamina > 0.f
     && FMath::IsFinite(SprintStaminaDrainPerSecond) && SprintStaminaDrainPerSecond > 0.f
     && FMath::IsFinite(SprintSpeedMultiplier) && SprintSpeedMultiplier > 1.f
     && GetVelocity().SizeSquared2D() > FMath::Square(10.f)
     && GetLastMovementInputVector().SizeSquared2D() > 0.01f
     && GetWorld() && GetWorld()->GetTimeSeconds() >= DamageImmunityUntil;
 if (bCanSprint && Stamina > 0.f) {
  // Cap runtime tuning so a large Blueprint value cannot overflow stamina drain.
  Stamina = FMath::Max(0.f, Stamina - FMath::Clamp(SprintStaminaDrainPerSecond, 0.f, 250.f) * StaminaDelta);
  // Sprint must not shorten a longer dodge/guard cooldown.
  if (GetWorld()) {
   const float SprintRecoveryAt = GetWorld()->GetTimeSeconds() + 0.8f;
   StaminaRegenStartsAt = FMath::Max(FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : SprintRecoveryAt, SprintRecoveryAt);
  }
  if (Stamina <= 0.f) bSprintExhausted = true;
 }
 const bool bSprinting = bCanSprint && !bSprintExhausted;
 TickPlayerPhysique(SafeTimerDelta,bSprinting);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 // Invalid Blueprint resource tuning cannot leave the hero guarding forever.
 // BreakGuard also restores movement speed and clears the counterattack window.
 if (bGuarding && !bOptionsOpen && Health > 0.f && GetWorld()
     && (!FMath::IsFinite(Stamina) || !FMath::IsFinite(MaxStamina)
         || MaxStamina <= 0.f || !FMath::IsFinite(GuardStaminaCost)
         || GuardStaminaCost < 0.f)) {
  BreakGuard();
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 }
 // Sustained guarding is a deliberate defensive commitment. Drain only on
 // playable frames and never allow invalid Blueprint values to corrupt stamina.
 if (bGuarding && !bOptionsOpen && Health > 0.f && GetWorld()
     && FMath::IsFinite(Stamina) && FMath::IsFinite(MaxStamina) && MaxStamina > 0.f
     && FMath::IsFinite(GuardStaminaCost) && GuardStaminaCost >= 0.f) {
  const float GuardDrain = FMath::IsFinite(GuardStaminaDrainPerSecond)
    ? FMath::Clamp(GuardStaminaDrainPerSecond, 0.f, 30.f) : 0.f;
  Stamina = FMath::Clamp(Stamina - GuardDrain * StaminaDelta, 0.f, MaxStamina);
  if (GuardDrain > 0.f) StaminaRegenStartsAt = FMath::Max(
      FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : GetWorld()->GetTimeSeconds(),
      GetWorld()->GetTimeSeconds() + 0.8f);
  // Guard cannot continue in a state where even a base block is impossible.
  // Positive-cost guards break at the threshold; zero-cost guards break at zero.
  if (Stamina <= 0.f || (GuardStaminaCost > 0.f && Stamina < GuardStaminaCost)){
   BreakGuard();
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  }
 }
 if (IsValid(GetCharacterMovement())) {
  const float WalkSpeed = GetEffectiveWalkSpeed();
  // Ramp into sprint without allowing boosted speed during guard, dodges,
  // menus, death, exhaustion or a released sprint key.
  if (bSprinting) {
   const float RequestedSpeed = WalkSpeed * FMath::Clamp(SprintSpeedMultiplier, 1.f, 2.5f);
   const float TargetSpeed = FMath::IsFinite(RequestedSpeed) ? RequestedSpeed : WalkSpeed;
   GetCharacterMovement()->MaxWalkSpeed = FMath::FInterpTo(
       FMath::IsFinite(GetCharacterMovement()->MaxWalkSpeed)
           ? FMath::Clamp(GetCharacterMovement()->MaxWalkSpeed, WalkSpeed, TargetSpeed) : WalkSpeed,
       TargetSpeed, StaminaDelta, FMath::IsFinite(SprintAccelerationRate)
           ? FMath::Clamp(SprintAccelerationRate, 1.f, 20.f) : 9.f);
  } else if (bGuarding && !bOptionsOpen && Health > 0.f) {
   // Guarding is deliberate, not a full-speed retreat. Invalid tuning uses
   // normal speed instead of passing nonfinite values to CharacterMovement.
   const float GuardMultiplier = FMath::IsFinite(GuardMoveSpeedMultiplier)
       ? FMath::Clamp(GuardMoveSpeedMultiplier, 0.2f, 1.f) : 1.f;
   GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * GuardMultiplier;
  } else {
   GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
  }
 }
 // Stamina powers dodges independently of spell mana and regenerates after exertion.
 if (FMath::IsFinite(Health) && Health > 0.f && !bSprinting && !bGuarding && GetWorld() && GetWorld()->GetTimeSeconds() >= StaminaRegenStartsAt
     && FMath::IsFinite(Stamina) && FMath::IsFinite(MaxStamina) && MaxStamina > 0.f
     && FMath::IsFinite(StaminaRegenPerSecond) && StaminaRegenPerSecond > 0.f
     && Stamina<MaxStamina && StaminaDelta>0.f) {
  Stamina = FMath::Clamp(Stamina + FMath::Clamp(StaminaRegenPerSecond, 0.f, 250.f) * (1.f + GetRaceStaminaRegenBonus()) * StaminaDelta * MenuRecoveryBoost
    * (1.f + MoonfallAttributes::ResolveStaminaBonus(GetResolve()))
    * (1.f+SkillMasteryBonus(MoonfallSkillMastery::Skill::Survival)), 0.f, MaxStamina);
 }
}
void AMoonfallHeroPawn::SetupPlayerInputComponent(UInputComponent* Input)
{
 Super::SetupPlayerInputComponent(Input);
 Input->BindAction(TEXT("ResidentVoice"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleResidentVoice);
 Input->BindAction(TEXT("ResidentText"), IE_Pressed, this, &AMoonfallHeroPawn::OpenResidentTextDialogue);
 Input->BindAxis(TEXT("MoveForward"), this, &AMoonfallHeroPawn::MoveForward);
 Input->BindAxis(TEXT("MoveRight"), this, &AMoonfallHeroPawn::MoveRight);
 Input->BindAxis(TEXT("Turn"), this, &AMoonfallHeroPawn::Turn);
 Input->BindAxis(TEXT("LookUp"), this, &AMoonfallHeroPawn::LookUp);
 Input->BindAction(TEXT("ZoomIn"), IE_Pressed, this, &AMoonfallHeroPawn::ZoomCameraIn);
 Input->BindAction(TEXT("ZoomOut"), IE_Pressed, this, &AMoonfallHeroPawn::ZoomCameraOut);
 Input->BindAction(TEXT("Jump"), IE_Pressed, this, &AMoonfallHeroPawn::TryJump);
 Input->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
 Input->BindAction(TEXT("ControllerConfirm"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerConfirm);
 Input->BindAction(TEXT("ControllerConfirm"), IE_Released, this, &AMoonfallHeroPawn::ControllerConfirmRelease);
 Input->BindAction(TEXT("ControllerBack"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerBack);
 Input->BindAction(TEXT("ControllerLootOrSalvage"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerLootOrSalvage);
 Input->BindAction(TEXT("ControllerLeftShoulder"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerLeftShoulder);
 Input->BindAction(TEXT("ControllerRightShoulder"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerRightShoulder);
 Input->BindAction(TEXT("CastLeft"), IE_Pressed, this, &AMoonfallHeroPawn::CastLeft);
 Input->BindAction(TEXT("ResidentMouseClick"), IE_Pressed, this, &AMoonfallHeroPawn::ResidentContextMouseClick);
 Input->BindAction(TEXT("BackpackPointer"), IE_Pressed, this, &AMoonfallHeroPawn::BeginBackpackPointer);
 Input->BindAction(TEXT("BackpackPointer"), IE_Released, this, &AMoonfallHeroPawn::ReleaseBackpackPointer);
 Input->BindAction(TEXT("RightHandAction"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerRightTrigger);
 Input->BindAction(TEXT("ResidentMouseClick"), IE_Released, this, &AMoonfallHeroPawn::ReleaseInventoryPointer);
 Input->BindAction(TEXT("CastRight"), IE_Pressed, this, &AMoonfallHeroPawn::CastRight);
 Input->BindAction(TEXT("CastRightMouse"), IE_Pressed, this, &AMoonfallHeroPawn::CastRightMouse);
 Input->BindAction(TEXT("ResidentContext"), IE_Pressed, this, &AMoonfallHeroPawn::OpenFocusedResidentContext);
 Input->BindAction(TEXT("DualCast"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerLeftTrigger);
 Input->BindAction(TEXT("Dodge"), IE_Pressed, this, &AMoonfallHeroPawn::Dodge);
 Input->BindAction(TEXT("Sprint"), IE_Pressed, this, &AMoonfallHeroPawn::BeginSprint);
 Input->BindAction(TEXT("Sprint"), IE_Released, this, &AMoonfallHeroPawn::EndSprint);
 Input->BindAction(TEXT("ControllerSprintOrSearch"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerSprintOrSearch);
 Input->BindAction(TEXT("ControllerSprintOrSearch"), IE_Released, this, &AMoonfallHeroPawn::ControllerSprintOrSearchRelease);
 Input->BindAction(TEXT("Guard"), IE_Pressed, this, &AMoonfallHeroPawn::BeginGuard);
 Input->BindAction(TEXT("Guard"), IE_Released, this, &AMoonfallHeroPawn::EndGuard);
 Input->BindAction(TEXT("ControllerRightStick"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerRightStickPress);
 Input->BindAction(TEXT("ControllerRightStick"), IE_Released, this, &AMoonfallHeroPawn::ControllerRightStickRelease);
 Input->BindAction(TEXT("GraphicsQuality"), IE_Pressed, this, &AMoonfallHeroPawn::CycleGraphicsQuality);
 Input->BindAction(TEXT("DisplayMode"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleDisplayMode);
 Input->BindAction(TEXT("BugReport"), IE_Pressed, this, &AMoonfallHeroPawn::ExportBugReport);
 Input->BindAction(TEXT("CharacterSave"), IE_Pressed, this, &AMoonfallHeroPawn::RequestCharacterSave);
 Input->BindAction(TEXT("CharacterSaveExit"), IE_Pressed, this, &AMoonfallHeroPawn::RequestCharacterSaveExit);
 Input->BindAction(TEXT("Options"), IE_Pressed, this, &AMoonfallHeroPawn::OpenOptions);
 Input->BindAction(TEXT("MasterMenuFocus"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleMasterMenuFocus);
 Input->BindAction(TEXT("MasterMenuPrevious"), IE_Pressed, this, &AMoonfallHeroPawn::PreviousMasterMenuPage);
 Input->BindAction(TEXT("MasterMenuNext"), IE_Pressed, this, &AMoonfallHeroPawn::NextMasterMenuPage);
 Input->BindAction(TEXT("Atlas"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleAtlas);
 Input->BindAction(TEXT("ChronicleFocus"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleAtlasChronicleFocus);
 Input->BindAction(TEXT("QuestLog"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleQuestLog);
 Input->BindAction(TEXT("Inventory"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleInventory);
 Input->BindAction(TEXT("InventorySearch"), IE_Pressed, this, &AMoonfallHeroPawn::OpenInventorySearch);
 Input->BindAction(TEXT("CharacterStats"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleCharacterStats);
 Input->BindAction(TEXT("SpellBook"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleSpellBookShortcut);
 Input->BindAction(TEXT("TalentWeb"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleTalentWeb);
 Input->BindAction(TEXT("TalentSpend"), IE_Pressed, this, &AMoonfallHeroPawn::TalentSpendSelected);
 Input->BindAction(TEXT("TalentClose"), IE_Pressed, this, &AMoonfallHeroPawn::TalentCloseWeb);
 Input->BindAction(TEXT("TalentBranchPrevious"), IE_Pressed, this, &AMoonfallHeroPawn::TalentPreviousBranch);
 Input->BindAction(TEXT("TalentBranchNext"), IE_Pressed, this, &AMoonfallHeroPawn::TalentNextBranch);
 Input->BindAction(TEXT("InventorySalvage"), IE_Pressed, this, &AMoonfallHeroPawn::InventorySalvage);
 Input->BindAction(TEXT("UpgradeGear"), IE_Pressed, this, &AMoonfallHeroPawn::UpgradeSelectedInventoryItem);
 Input->BindAction(TEXT("RunePanel"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleRunePanel);
 Input->BindAction(TEXT("ForgeFive"), IE_Pressed, this, &AMoonfallHeroPawn::ForgeFiveSelectedInventoryItem);
 Input->BindAction(TEXT("AscendGear"), IE_Pressed, this, &AMoonfallHeroPawn::AscendSelectedInventoryItem);
 Input->BindAction(TEXT("ReforgeGear"), IE_Pressed, this, &AMoonfallHeroPawn::ReforgeSelectedInventoryItem);
 Input->BindAction(TEXT("EquipBest"), IE_Pressed, this, &AMoonfallHeroPawn::EquipBestInventoryAction);
 Input->BindAction(TEXT("PickupLoot"), IE_Pressed, this, &AMoonfallHeroPawn::PickupNearestGroundLoot);
 Input->BindAction(TEXT("Fishing"), IE_Pressed, this, &AMoonfallHeroPawn::FishingAction);
 Input->BindAction(TEXT("RacePower"), IE_Pressed, this, &AMoonfallHeroPawn::TriggerRacePower);
 Input->BindAction(TEXT("MoralityAscension"), IE_Pressed, this, &AMoonfallHeroPawn::TriggerMoralityAscension);
 Input->BindAction(TEXT("ControllerMoralityPower"), IE_Pressed, this, &AMoonfallHeroPawn::ControllerMoralityPowerPressed);
 Input->BindAction(TEXT("ControllerMoralityPower"), IE_Released, this, &AMoonfallHeroPawn::ControllerMoralityPowerReleased);
 Input->BindAction(TEXT("OptionsUp"), IE_Pressed, this, &AMoonfallHeroPawn::OptionsUp);
 Input->BindAction(TEXT("OptionsDown"), IE_Pressed, this, &AMoonfallHeroPawn::OptionsDown);
 Input->BindAction(TEXT("OptionsLeft"), IE_Pressed, this, &AMoonfallHeroPawn::OptionsLeft);
 Input->BindAction(TEXT("OptionsRight"), IE_Pressed, this, &AMoonfallHeroPawn::OptionsRight);
}
bool AMoonfallHeroPawn::CanOpenInventorySearch() const {
 return IsLocallyControlled()&&FMath::IsFinite(Health)&&Health>0.f&&bInventoryOpen
   &&!bCharacterStatsOpen&&!bSpellBookOpen&&!bOptionsOpen&&!bAtlasOpen&&!bTalentWebOpen
   &&!bResidentContextOpen&&!FocusedResident.IsValid()&&!IsActorBeingDestroyed();
}
void AMoonfallHeroPawn::SetInventorySearchText(const FString& Text) {
 if(!CanOpenInventorySearch())return;
 FString Next=Text.Left(64).TrimStartAndEnd();
 if(Next==InventorySearchText)return;
 ClearRingPointerDrag();ClearRingNavigationFocus();bInventoryScrollbarDragging=false;
 InventorySearchText=MoveTemp(Next);
 InventoryViewStart=0;
 KeepInventorySelectionVisible();
}
void AMoonfallHeroPawn::ControllerSprintOrSearch() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 bRuneSearchPress=false;
 if(bInventoryOpen){
  if(HasRingNavigationFocus())return;
  bRuneSearchPress=true;RuneSearchPressedAt=FPlatformTime::Seconds();return;
 }
 BeginSprint();
}
void AMoonfallHeroPawn::ControllerSprintOrSearchRelease(){
 EndSprint();
 if(!bRuneSearchPress)return;
 bRuneSearchPress=false;
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(!bInventoryOpen||HasRingNavigationFocus())return;
 if(FPlatformTime::Seconds()-RuneSearchPressedAt>=0.45){ToggleRunePanel();return;}
 TGuardValue<bool> Entry(bInventorySearchControllerEntry,true);
 OpenInventorySearch();
}
void AMoonfallHeroPawn::OpenInventorySearch() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen())return;
 if(!CanOpenInventorySearch()||InventorySearchOverlay.IsValid()||!GetWorld())return;
 auto* PC=Cast<APlayerController>(Controller);
 auto* Viewport=GetWorld()->GetGameViewport();
 if(!IsValid(PC)||!IsValid(Viewport))return;
 ClearRingPointerDrag();ClearRingNavigationFocus();bInventoryScrollbarDragging=false;
 const TWeakObjectPtr<AMoonfallHeroPawn> WeakThis(this);
 const TSharedRef<SEditableTextBox> Editor=SNew(SEditableTextBox)
  .Text(FText::FromString(InventorySearchText))
  .HintText(FText::FromString(TEXT("e.g. rare ring T5")))
  .SelectAllTextWhenFocused(true)
  .OnTextCommitted_Lambda([WeakThis](const FText& Text,ETextCommit::Type Commit){
   if(auto* Hero=WeakThis.Get()){
    if(!Hero->InventorySearchOverlay.IsValid())return;
    // Moving focus to a button must not close the dialog before its click.
    if(Commit==ETextCommit::OnEnter){
     Hero->SetInventorySearchText(Text.ToString());
     Hero->CloseInventorySearch();
    }else if(Commit==ETextCommit::OnCleared)Hero->CloseInventorySearch();
   }
  });
 const TWeakPtr<SEditableTextBox> WeakEditor(Editor);
 TSharedPtr<SButton> FirstPreset;
 const auto ApplyPreset=[WeakThis](const TCHAR* Query){
  if(auto* Hero=WeakThis.Get())if(Hero->InventorySearchOverlay.IsValid()){
   Hero->SetInventorySearchText(FString(Query));
   Hero->CloseInventorySearch();
  }
  return FReply::Handled();
 };
 const auto RarityButton=[WeakThis](const TCHAR* Label,int32 Rarity)->TSharedRef<SButton>{
  return SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(2.f,6.f))
   .Text(FText::FromString(Label))
   .OnClicked_Lambda([WeakThis,Rarity](){
    if(auto* Hero=WeakThis.Get())if(Hero->InventorySearchOverlay.IsValid()){
     Hero->SetInventoryRarityFilter(Rarity);
     Hero->CloseInventorySearch();
    }
    return FReply::Handled();
   });
 };
 InventorySearchOverlay=SNew(SOverlay)
  +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
  [
   SNew(SBox).WidthOverride(288.f)
   [
    SNew(SBorder).Padding(FMargin(12.f))
    [
     SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,0.f,0.f,8.f)
     [SNew(STextBlock).Text(FText::FromString(TEXT("Search equipment")))]
     +SVerticalBox::Slot().AutoHeight()
     [Editor]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,8.f,0.f,0.f)
     [
      SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)
      [SAssignNew(FirstPreset,SButton).HAlign(HAlign_Center).ContentPadding(FMargin(3.f,10.f))
       .Text(FText::FromString(TEXT("Ring"))).OnClicked_Lambda([ApplyPreset](){return ApplyPreset(TEXT("Ring"));})]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)
      [SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(3.f,10.f))
       .Text(FText::FromString(TEXT("Weapon"))).OnClicked_Lambda([ApplyPreset](){return ApplyPreset(TEXT("Weapon"));})]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)
      [SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(3.f,10.f))
       .Text(FText::FromString(TEXT("Armor"))).OnClicked_Lambda([ApplyPreset](){return ApplyPreset(TEXT("Armor"));})]
     ]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,6.f,0.f,2.f)
     [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Quality: %s"),*GetInventoryFilterLabel())))]
     +SVerticalBox::Slot().AutoHeight()
     [
      SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(1.f)[RarityButton(TEXT("All"),-1)]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(1.f)[RarityButton(TEXT("Common"),0)]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(1.f)[RarityButton(TEXT("Uncommon"),1)]
     ]
     +SVerticalBox::Slot().AutoHeight()
     [
      SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(1.f)[RarityButton(TEXT("Rare"),2)]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(1.f)[RarityButton(TEXT("Epic"),3)]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(1.f)[RarityButton(TEXT("Emerald"),4)]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(1.f)[RarityButton(TEXT("Legendary"),5)]
     ]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,4.f,0.f,0.f)
     [
      SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4.f,6.f))
      .Text(FText::FromString(TEXT("Reset all filters")))
      .OnClicked_Lambda([WeakThis](){
       if(auto* Hero=WeakThis.Get())if(Hero->InventorySearchOverlay.IsValid()){
        Hero->ResetInventoryFilters();
        Hero->CloseInventorySearch();
       }
       return FReply::Handled();
      })
     ]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,8.f,0.f,0.f)
     [
      SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f,0.f,4.f,0.f)
      [
       SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4.f,12.f))
       .Text(FText::FromString(TEXT("Apply")))
       .OnClicked_Lambda([WeakThis,WeakEditor](){
        if(auto* Hero=WeakThis.Get())if(Hero->InventorySearchOverlay.IsValid()){
         if(const auto Box=WeakEditor.Pin())Hero->SetInventorySearchText(Box->GetText().ToString());
         Hero->CloseInventorySearch();
        }
        return FReply::Handled();
       })
      ]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f,0.f)
      [
       SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4.f,12.f))
       .Text(FText::FromString(TEXT("Clear")))
       .OnClicked_Lambda([WeakThis](){
        if(auto* Hero=WeakThis.Get())if(Hero->InventorySearchOverlay.IsValid()){
         Hero->SetInventorySearchText(FString());
         Hero->CloseInventorySearch();
        }
        return FReply::Handled();
       })
      ]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f,0.f,0.f,0.f)
      [
       SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4.f,12.f))
       .Text(FText::FromString(TEXT("Cancel")))
       .OnClicked_Lambda([WeakThis](){
        if(auto* Hero=WeakThis.Get())Hero->CloseInventorySearch();
        return FReply::Handled();
       })
      ]
     ]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,8.f,0.f,0.f)
     [SNew(STextBlock).Text(FText::FromString(TEXT("Tab / D-pad: focus | Enter / A: select")))]
    ]
   ]
  ];
 InventorySearchViewport=Viewport;
 InventorySearchController=PC;
 Viewport->AddViewportWidgetContent(InventorySearchOverlay.ToSharedRef(),100);
 FInputModeUIOnly Mode;
 if(bInventorySearchControllerEntry&&FirstPreset.IsValid())Mode.SetWidgetToFocus(FirstPreset);
 else Mode.SetWidgetToFocus(Editor);
 PC->SetInputMode(Mode);
 PC->bShowMouseCursor=true;
}
void AMoonfallHeroPawn::CloseInventorySearch() {
 if(!InventorySearchOverlay.IsValid())return;
 const TSharedPtr<SWidget> Overlay=InventorySearchOverlay;
 InventorySearchOverlay.Reset();
 auto* Viewport=InventorySearchViewport.Get();
 auto* PC=InventorySearchController.Get();
 InventorySearchViewport.Reset();InventorySearchController.Reset();
 if(IsValid(Viewport))Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
 if(IsValid(PC)&&PC->GetPawn()==this){
  PC->SetInputMode(FInputModeGameOnly());
  PC->bShowMouseCursor=bInventoryOpen||bOptionsOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen;
 }
}
bool AMoonfallHeroPawn::MatchesInventoryFilter(int32 Index) const {
 if(!InventoryItemCodes.IsValidIndex(Index))return false;
 if(InventoryRarityFilter==-1&&InventorySearchText.IsEmpty())return true;
 const auto Item=MoonfallEquipmentLayout::DecodeFullItem(InventoryItemCodes[Index]);
 if(!Item.IsValid()||(InventoryRarityFilter!=-1&&Item.Rarity!=InventoryRarityFilter))return false;
 if(InventorySearchText.IsEmpty())return true;
 using namespace InventoryDisplay;
 if(Item.Slot<0||Item.Slot>=UE_ARRAY_COUNT(Slots)||Item.Rarity<0||Item.Rarity>=UE_ARRAY_COUNT(Rarities)||Item.Trait<0||Item.Trait>=UE_ARRAY_COUNT(Traits))return false;
 const TCHAR* Slot=SlotName(Item.Slot);
 const FString Label=FString::Printf(TEXT("%s %s %s T%d tier %d"),Slot,Rarities[Item.Rarity],Traits[Item.Trait],Item.Tier,Item.Tier);
 if(ParsedInventorySearchText!=InventorySearchText){
  ParsedInventorySearchTerms.Reset();
  InventorySearchText.ParseIntoArrayWS(ParsedInventorySearchTerms);
  ParsedInventorySearchText=InventorySearchText;
 }
 for(int32 TermIndex=0;TermIndex<ParsedInventorySearchTerms.Num();++TermIndex){
  const FString& Term=ParsedInventorySearchTerms[TermIndex];
  if(Term.Equals(TEXT("tier"),ESearchCase::IgnoreCase)&&ParsedInventorySearchTerms.IsValidIndex(TermIndex+1)&&ParsedInventorySearchTerms[TermIndex+1].IsNumeric()){
   if(ParsedInventorySearchTerms[++TermIndex]!=FString::FromInt(Item.Tier))return false;
   continue;
  }
  bool bRarityTerm=false;
  for(const TCHAR* Rarity:Rarities)if(Term.Equals(Rarity,ESearchCase::IgnoreCase)){bRarityTerm=true;break;}
  if(bRarityTerm){if(!Term.Equals(Rarities[Item.Rarity],ESearchCase::IgnoreCase))return false;continue;}
  const FString TierToken=Term.Mid(1);
  if(Term.StartsWith(TEXT("T"),ESearchCase::IgnoreCase)&&!TierToken.IsEmpty()&&TierToken.IsNumeric()){
   if(!Term.Equals(FString::Printf(TEXT("T%d"),Item.Tier),ESearchCase::IgnoreCase))return false;
   continue;
  }
  bool bTraitTerm=false;
  for(const TCHAR* Trait:Traits)if(Term.Equals(Trait,ESearchCase::IgnoreCase)){bTraitTerm=true;break;}
  if(bTraitTerm){if(!Term.Equals(Traits[Item.Trait],ESearchCase::IgnoreCase))return false;continue;}
  if(!Label.Contains(Term,ESearchCase::IgnoreCase))return false;
 }
 return true;
}
bool AMoonfallHeroPawn::IsInventorySelectionVisible() const {
 return MatchesInventoryFilter(InventorySelection);
}
FString AMoonfallHeroPawn::GetInventoryFilterLabel() const {
 static const TCHAR* Labels[]={TEXT("All"),TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Emerald"),TEXT("Legendary")};
 return Labels[FMath::Clamp(InventoryRarityFilter+1,0,6)];
}
void AMoonfallHeroPawn::SetInventoryRarityFilter(int32 Rarity) {
 if(!CanOpenInventorySearch()||Rarity< -1||Rarity>5||Rarity==InventoryRarityFilter)return;
 ClearRingPointerDrag();ClearRingNavigationFocus();bInventoryScrollbarDragging=false;
 InventoryRarityFilter=Rarity;
 InventoryViewStart=0;
 KeepInventorySelectionVisible();
}
void AMoonfallHeroPawn::ResetInventoryFilters() {
 if(!CanOpenInventorySearch())return;
 ClearRingPointerDrag();ClearRingNavigationFocus();bInventoryScrollbarDragging=false;
 InventoryRarityFilter=-1;
 InventorySearchText.Reset();
 InventoryViewStart=0;
 KeepInventorySelectionVisible();
}
void AMoonfallHeroPawn::CycleInventoryRarityFilter() {
 SetInventoryRarityFilter((FMath::Clamp(InventoryRarityFilter,-1,5)+2)%7-1);
}
TArray<int32> AMoonfallHeroPawn::GetInventoryDisplayOrder() const
{
 TArray<int32> Order;
 const int32 Count = InventoryItemCodes.Num();
 // Reuse the same sorted order for HUD rendering, hit testing and keyboard
 // selection. Keep an exact source snapshot as a guard against direct C++
 // inventory edits that bypass the normal revisioned mutation paths.
 if(CachedInventoryOrderRevision==EquipmentInventoryRevision
    &&CachedInventoryOrderMode==InventorySortMode&&CachedInventoryFilter==InventoryRarityFilter
    &&CachedInventorySearchText==InventorySearchText&&CachedInventoryOrderSource==InventoryItemCodes)
  return CachedInventoryOrder;
 Order.Reserve(Count);
 for (int32 Index = 0; Index < Count; ++Index) if(MatchesInventoryFilter(Index))Order.Add(Index);
 // Sort only a temporary index array. Persistent inventory and equipped slots
 // never change. Original position is the stable tie-breaker for duplicates.
 if(InventorySortMode!=0&&Order.Num()>1){
  struct FSortKey {int32 Slot=0,Rarity=-1,Tier=-1;};
  TArray<FSortKey> Keys;
  Keys.SetNum(Count);
  for(const int32 Index:Order){
   const auto Decoded=MoonfallEquipmentLayout::DecodeFullItem(InventoryItemCodes[Index]);
   FSortKey& Key=Keys[Index];
   Key.Slot=MoonfallEquipmentLayout::FullInventorySortSlot(Decoded,MoonfallEquipmentLayout::ActiveSlotCount);
   if(Decoded.IsValid()){Key.Rarity=Decoded.Rarity;Key.Tier=Decoded.Tier;}
  }
  Order.Sort([this,&Keys](int32 A, int32 B) {
  const FSortKey& KA=Keys[A];
  const FSortKey& KB=Keys[B];
  const int32 SlotA=KA.Slot,SlotB=KB.Slot;
  const int32 RarityA=KA.Rarity,RarityB=KB.Rarity;
  const int32 TierA=KA.Tier,TierB=KB.Tier;
  if (InventorySortMode == 1) {
   if (RarityA != RarityB) return RarityA > RarityB;
   if (TierA != TierB) return TierA > TierB;
   if (SlotA != SlotB) return SlotA < SlotB;
  } else {
   if (SlotA != SlotB) return SlotA < SlotB;
   if (RarityA != RarityB) return RarityA > RarityB;
   if (TierA != TierB) return TierA > TierB;
  }
  return A < B;
  });
 }
 CachedInventoryOrder=Order;
 CachedInventoryOrderSource=InventoryItemCodes;
 CachedInventoryOrderRevision=EquipmentInventoryRevision;
 CachedInventoryOrderMode=InventorySortMode;
 CachedInventoryFilter=InventoryRarityFilter;
 CachedInventorySearchText=InventorySearchText;
 return Order;
}

bool AMoonfallHeroPawn::ScrollInventoryToMouseTrack()
{
 if (!HasVisibleInventoryPointerSurface(Controller)) {
  bInventoryScrollbarDragging = false;
  return false;
 }
 if (!FMath::IsFinite(Health) || Health < 0.f || !bInventoryOpen || bCharacterStatsOpen || bOptionsOpen
     || bSpellBookOpen || bTalentWebOpen || bAtlasOpen || bResidentContextOpen) {
  bInventoryScrollbarDragging = false;
  return false;
 }
 const APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) {
  bInventoryScrollbarDragging = false;
  return false;
 }
 int32 Width = 0, Height = 0;
 float MouseX = 0.f, MouseY = 0.f;
 PC->GetViewportSize(Width, Height);
 if (Width <= 0 || Height <= 0 || !PC->GetMousePosition(MouseX, MouseY)
     || !FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY)) {
  bInventoryScrollbarDragging = false;
  return false;
 }
 const int32 Rows = GetInventoryVisibleRows();
 if (Rows <= 0) { bInventoryScrollbarDragging = false; return false; }
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth = FMath::Min(720.f, FMath::Max(280.f,
   FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)));
 const float PanelHeight = FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f));
 const float Left = BagViewport.Width - PanelWidth - 12.f;
 const float Top = (BagViewport.Height - PanelHeight) * 0.5f;
 const float TrackX = Left + PanelWidth - 11.f;
 const float TrackY = Top + 145.f;
 const float RowSpacing = FMath::Max(21.f, (PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / Rows);
 const float TrackHeight = RowSpacing * Rows;
 // Initial click requires the track. Once dragging, clamped vertical motion
 // continues even when the cursor moves horizontally beyond its narrow track.
 if (!bInventoryScrollbarDragging &&
     (MouseX < TrackX - 8.f || MouseX > TrackX + 8.f ||
      MouseY < TrackY || MouseY > TrackY + TrackHeight))
  return false;
 const int32 Count = GetInventoryDisplayOrder().Num();
 // A bag may shrink while dragging after a salvage or item transfer.
 // Cancel the drag rather than keeping a stale scrollbar gesture alive.
 if (Count <= Rows) {
  bInventoryScrollbarDragging = false;
  InventoryViewStart = 0;
  return false;
 }
 bInventoryScrollbarDragging = true;
 const float ThumbHeight = FMath::Max(14.f, TrackHeight * Rows / Count);
 const float Travel = FMath::Max(1.f, TrackHeight - ThumbHeight);
 const float Fraction = FMath::Clamp((MouseY - TrackY - ThumbHeight * 0.5f) / Travel, 0.f, 1.f);
 InventoryViewStart = FMath::Clamp(FMath::RoundToInt(Fraction * (Count - Rows)), 0, Count - Rows);
 return true;
}

bool AMoonfallHeroPawn::HitTestInventoryCloseButton() const
{
 if (!HasVisibleInventoryPointerSurface(Controller) || bSpellBookOpen || bTalentWebOpen || bAtlasOpen || bResidentContextOpen
     || !FMath::IsFinite(Health) || Health < 0.f || !bInventoryOpen || bOptionsOpen)
  return false;
 const APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) return false;
 int32 Width = 0, Height = 0;
 float MouseX = 0.f, MouseY = 0.f;
 PC->GetViewportSize(Width, Height);
 if (Width <= 0 || Height <= 0 || !PC->GetMousePosition(MouseX, MouseY)
     || !FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY))
  return false;
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth = FMath::Min(720.f, FMath::Max(280.f,
   FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)));
 const float PanelHeight = FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f));
 const float Left = BagViewport.Width - PanelWidth - 12.f;
 const float Top = (BagViewport.Height - PanelHeight) * 0.5f;
 const float SortWidth = PanelWidth < 550.f ? 105.f : 172.f;
 const float SortX = Left + PanelWidth - SortWidth - 14.f;
 const float CloseX = bCharacterStatsOpen ? Left + PanelWidth - 42.f : SortX - 36.f;
 return MouseX >= CloseX && MouseX <= CloseX + 28.f &&
        MouseY >= Top + 14.f && MouseY <= Top + 42.f;
}

bool AMoonfallHeroPawn::HitTestInventorySortButton() const
{
 if (!HasVisibleInventoryPointerSurface(Controller) || bSpellBookOpen || bTalentWebOpen || bAtlasOpen || bResidentContextOpen
     || !FMath::IsFinite(Health) || Health < 0.f || !bInventoryOpen || bCharacterStatsOpen || bOptionsOpen)
  return false;
 const APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) return false;
 int32 Width = 0, Height = 0;
 float MouseX = 0.f, MouseY = 0.f;
 PC->GetViewportSize(Width, Height);
 if (Width <= 0 || Height <= 0 || !PC->GetMousePosition(MouseX, MouseY)
     || !FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY)) return false;
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth = FMath::Min(720.f, FMath::Max(280.f, FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)));
 const float PanelHeight = FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f));
 // Right-docked inventory. Match MoonfallCombatHUD Canvas geometry exactly.
 const float Left = BagViewport.Width - PanelWidth - 12.f;
 const float Top = (BagViewport.Height - PanelHeight) * 0.5f;
 const float SortWidth = PanelWidth < 550.f ? 105.f : 172.f;
 const float SortX = Left + PanelWidth - SortWidth - 14.f;
 const float SortY = Top + 14.f;
 return MouseX >= SortX && MouseX <= SortX + SortWidth &&
        MouseY >= SortY && MouseY <= SortY + 28.f;
}

bool AMoonfallHeroPawn::HitTestInventorySearchButton() const {
 if(!CanOpenInventorySearch()||!HasVisibleInventoryPointerSurface(Controller))return false;
 const auto* PC=Cast<APlayerController>(Controller);
 int32 W=0,H=0;float X=0.f,Y=0.f;
 PC->GetViewportSize(W,H);
 if(!PC->GetMousePosition(X,Y)||!FMath::IsFinite(X)||!FMath::IsFinite(Y))return false;
 const auto BagViewport=MoonfallMenuScale::Viewport(float(W),float(H));
 X=BagViewport.ToLogical(X);Y=BagViewport.ToLogical(Y);
 const float PanelWidth=FMath::Min(720.f,FMath::Max(280.f,FMath::Min(BagViewport.Width-24.f,BagViewport.Width*0.48f)));
 const float PanelHeight=FMath::Min(860.f,FMath::Max(280.f,BagViewport.Height-24.f));
 const float Left=BagViewport.Width-PanelWidth-12.f,Top=(BagViewport.Height-PanelHeight)*0.5f;
 return X>=Left+PanelWidth-112.f&&X<=Left+PanelWidth-14.f&&Y>=Top+44.f&&Y<=Top+59.f;
}

bool AMoonfallHeroPawn::HitTestInventoryEquipButton() const
{
 if (!HasVisibleInventoryPointerSurface(Controller) || bSpellBookOpen || bTalentWebOpen || bAtlasOpen || bResidentContextOpen
     || !FMath::IsFinite(Health) || Health < 0.f || !bInventoryOpen || bCharacterStatsOpen || bOptionsOpen
     || !IsInventorySelectionVisible()) return false;
 const APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) return false;
 int32 Width = 0, Height = 0;
 float MouseX = 0.f, MouseY = 0.f;
 PC->GetViewportSize(Width, Height);
 if (Width <= 0 || Height <= 0 || !PC->GetMousePosition(MouseX, MouseY)
     || !FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY)) return false;
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth = FMath::Min(720.f, FMath::Max(280.f,
     FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)));
 if (PanelWidth < 550.f) return false; // compact layout leaves this button hidden
 const float PanelHeight = FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f));
 const float Left = BagViewport.Width - PanelWidth - 12.f;
 const float Top = (BagViewport.Height - PanelHeight) * 0.5f;
 const float EquipX = Left + PanelWidth - 186.f;
 const float EquipY = Top + 87.f;
 return MouseX >= EquipX && MouseX <= EquipX + 172.f &&
        MouseY >= EquipY && MouseY <= EquipY + 30.f;
}

bool AMoonfallHeroPawn::CanFocusRingNavigation() const
{
 if(MoonfallEquipmentLayout::ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount
     ||!bInventoryOpen||bCharacterStatsOpen||bSpellBookOpen||bOptionsOpen
     ||bTalentWebOpen||bAtlasOpen||bResidentContextOpen||FocusedResident.IsValid())return false;
 const APlayerController* PC=Cast<APlayerController>(Controller);
 if(!PC)return false;
 int32 Width=0,Height=0;PC->GetViewportSize(Width,Height);
 return Width>=300&&Height>=444;
}

bool AMoonfallHeroPawn::HasRingNavigationFocus() const
{
 return RingNavigationIndex>=0&&CanFocusRingNavigation()
     &&MoonfallEquipmentLayout::RingSlot(RingNavigationIndex)>=0
     &&MoonfallEquipmentLayout::RingSlot(RingNavigationIndex)<MoonfallEquipmentLayout::ActiveSlotCount;
}

int32 AMoonfallHeroPawn::GetFocusedRingIndex() const
{
 return HasRingNavigationFocus()?RingNavigationIndex:INDEX_NONE;
}

int32 AMoonfallHeroPawn::GetRingNavigationSwapSource() const
{
 return HasRingNavigationFocus()&&!bRingNavigationSwapInterrupted?RingNavigationSwapSource:INDEX_NONE;
}
bool AMoonfallHeroPawn::IsRingNavigationSwapInterrupted() const
{
 return HasRingNavigationFocus()&&RingNavigationSwapSource!=INDEX_NONE&&bRingNavigationSwapInterrupted;
}
void AMoonfallHeroPawn::ClearRingNavigationSwap()
{
 RingNavigationSwapSource=INDEX_NONE;
 RingNavigationSwapCode=0;
 RingNavigationSwapRevision=0;
 RingNavigationSwapFingerprint=0;
 bRingNavigationSwapInterrupted=false;
}
void AMoonfallHeroPawn::ClearRingNavigationFocus()
{
 RingNavigationIndex=INDEX_NONE;
 ClearRingNavigationSwap();
}
void AMoonfallHeroPawn::ArmOrCancelRingNavigationSwap()
{
 if(RingNavigationSwapSource!=INDEX_NONE){ClearRingNavigationSwap();return;}
 if(!HasRingNavigationFocus()||!CanEditEquippedRings())return;
 const int32 Code=GetEquipmentSlotCode(MoonfallEquipmentLayout::RingSlot(RingNavigationIndex));
 if(Code<=0)return;
 RingNavigationSwapSource=RingNavigationIndex;
 RingNavigationSwapCode=Code;
 RingNavigationSwapRevision=EquipmentInventoryRevision;
 RingNavigationSwapFingerprint=GetEquipmentLoadoutFingerprint();
}
void AMoonfallHeroPawn::ConfirmRingNavigationAction()
{
 if(!HasRingNavigationFocus())return;
 if(RingNavigationSwapSource!=INDEX_NONE){
  const int32 Source=RingNavigationSwapSource,Code=RingNavigationSwapCode;
  const bool bValid=!bRingNavigationSwapInterrupted&&CanEditEquippedRings()&&RingNavigationSwapRevision==EquipmentInventoryRevision
      &&RingNavigationSwapFingerprint==GetEquipmentLoadoutFingerprint()
      &&GetEquipmentSlotCode(MoonfallEquipmentLayout::RingSlot(Source))==Code;
  ClearRingNavigationSwap();
  if(bValid&&Source!=RingNavigationIndex)MoveEquippedRing(Source,RingNavigationIndex);
  return; // Never fall through to equipping a bag item after a canceled swap.
 }
 if(CanEditEquippedRings()&&IsInventorySelectionVisible())EquipInventoryRing(InventorySelection,RingNavigationIndex);
}

int32 AMoonfallHeroPawn::HitTestInventoryRingStrip() const
{
 if(MoonfallEquipmentLayout::ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount
     ||!bInventoryOpen||bCharacterStatsOpen||bSpellBookOpen||bOptionsOpen
     ||bTalentWebOpen||bAtlasOpen||!HasVisibleInventoryPointerSurface(Controller))return INDEX_NONE;
 const APlayerController* PC=Cast<APlayerController>(Controller);
 if(!PC||!PC->bShowMouseCursor)return INDEX_NONE;
 int32 Width=0,Height=0;float MouseX=0.f,MouseY=0.f;
 PC->GetViewportSize(Width,Height);
 if(Width<=0||Height<=0||!PC->GetMousePosition(MouseX,MouseY)
     ||!FMath::IsFinite(MouseX)||!FMath::IsFinite(MouseY))return INDEX_NONE;
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth=FMath::Min(720.f,FMath::Max(280.f,FMath::Min(BagViewport.Width-24.f,BagViewport.Width*0.48f)));
 const float PanelHeight=FMath::Min(860.f,FMath::Max(280.f,BagViewport.Height-24.f));
 if(PanelHeight<420.f)return INDEX_NONE;
 const float Left=BagViewport.Width-PanelWidth-12.f,Top=(BagViewport.Height-PanelHeight)*0.5f;
 const float HelpOffset=PanelHeight>=500.f?270.f:230.f;
 const float RingX=Left+18.f,RingY=Top+PanelHeight-HelpOffset+20.f;
 const float RingWidth=(PanelWidth-36.f)/MoonfallEquipmentLayout::RingSlotCount;
 for(int32 Index=0;Index<MoonfallEquipmentLayout::RingSlotCount;++Index){
  if(MoonfallEquipmentLayout::RingSlot(Index)>=MoonfallEquipmentLayout::ActiveSlotCount)break;
  const float X=RingX+Index*RingWidth;
  if(MouseX>=X&&MouseX<X+RingWidth-2.f&&MouseY>=RingY&&MouseY<RingY+18.f)return Index;
 }
 return INDEX_NONE;
}

int32 AMoonfallHeroPawn::GetInventoryVisibleRows() const
{
 int32 ViewWidth = 0;
 int32 ViewHeight = 720;
 if (APlayerController* Controller = Cast<APlayerController>(GetController()))
  Controller->GetViewportSize(ViewWidth, ViewHeight);
 // Match the Canvas panel height and reserve footer/stat space.
 const auto BagViewport=MoonfallMenuScale::Viewport(float(ViewWidth),float(ViewHeight));
 const float PanelHeight = FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f));
 return FMath::Clamp(FMath::FloorToInt((PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / 25.f), 2, 20);
}

void AMoonfallHeroPawn::ReconcileRemovedInventorySelection(int32 RemovedIndex)
{
 // Only call after a committed removal. Never retarget a removed selection.
 if(RemovedIndex!=INDEX_NONE){
  if(InventorySelection==RemovedIndex)InventorySelection=INDEX_NONE;
  else if(InventorySelection>RemovedIndex)--InventorySelection;
 }
 ReconcileCraftedInventorySelection();
}

void AMoonfallHeroPawn::ReconcileCraftedInventorySelection()
{
 // Crafting may change the selected item's rarity, trait or tier. Never
 // silently select another item when the crafted item leaves the filter.
 if(IsInventorySelectionVisible()){
  KeepInventorySelectionVisible();
 }else{
  InventorySelection=INDEX_NONE;
  const int32 MaxStart=FMath::Max(0,GetInventoryDisplayOrder().Num()-GetInventoryVisibleRows());
  InventoryViewStart=FMath::Clamp(InventoryViewStart,0,MaxStart);
 }
}

void AMoonfallHeroPawn::KeepInventorySelectionVisible()
{
 const TArray<int32> Visible=GetInventoryDisplayOrder();
 const int32 Count=Visible.Num();
 if(!Visible.Contains(InventorySelection))InventorySelection=Count>0?Visible[0]:INDEX_NONE;
 const int32 Rows = GetInventoryVisibleRows();
 const int32 MaxStart = FMath::Max(0, Count - Rows);
 const int32 DisplaySelection = Visible.Find(InventorySelection);
 const int32 SelectedRow = DisplaySelection == INDEX_NONE ? 0 : DisplaySelection;
 InventoryViewStart = FMath::Clamp(InventoryViewStart, 0, MaxStart);
 if (SelectedRow < InventoryViewStart)
  InventoryViewStart = SelectedRow;
 else if (SelectedRow >= InventoryViewStart + Rows)
  InventoryViewStart = SelectedRow - Rows + 1;
 InventoryViewStart = FMath::Clamp(InventoryViewStart, 0, MaxStart);
}

int32 AMoonfallHeroPawn::HitTestInventoryRow() const
{
 if (!HasVisibleInventoryPointerSurface(Controller) || bSpellBookOpen || bTalentWebOpen || bAtlasOpen || bResidentContextOpen
     || !FMath::IsFinite(Health) || Health < 0.f || !bInventoryOpen || bCharacterStatsOpen || bOptionsOpen)
  return INDEX_NONE;
 const APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) return INDEX_NONE;
 int32 Width = 0, Height = 0;
 float MouseX = 0.f, MouseY = 0.f;
 PC->GetViewportSize(Width, Height);
 if (Width <= 0 || Height <= 0 || !PC->GetMousePosition(MouseX, MouseY)
     || !FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY))
  return INDEX_NONE;
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth = FMath::Min(720.f, FMath::Max(280.f, FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)));
 const float PanelHeight = FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f));
 // Right-docked inventory. Match MoonfallCombatHUD Canvas geometry exactly.
 const float Left = BagViewport.Width - PanelWidth - 12.f;
 const float Top = (BagViewport.Height - PanelHeight) * 0.5f;
 const int32 Rows = GetInventoryVisibleRows();
 if (Rows <= 0 || InventoryItemCodes.IsEmpty()) return INDEX_NONE;
 const float Spacing = FMath::Max(21.f, (PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / Rows);
 const float FirstY = Top + 145.f;
 // Reject the entire non-row area before copying the filtered/sorted order.
 // Actual occupied-row bounds still apply after resolving the current page.
 if (MouseX < Left + 12.f || MouseX >= Left + PanelWidth - 16.f ||
     MouseY < FirstY || MouseY >= FirstY + Rows * Spacing)
  return INDEX_NONE;
 const TArray<int32> Order = GetInventoryDisplayOrder();
 const int32 Count = Order.Num();
 const int32 Start = FMath::Clamp(InventoryViewStart, 0, FMath::Max(0, Count - Rows));
 const int32 End = FMath::Min(Count, Start + Rows);
 if (MouseY >= FirstY + (End - Start) * Spacing) return INDEX_NONE;
 const int32 RelativeRow = FMath::FloorToInt((MouseY - FirstY) / Spacing);
 const int32 DisplayPosition = Start + RelativeRow;
 if (DisplayPosition < Start || DisplayPosition >= End) return INDEX_NONE;
 return DisplayPosition >= Start && DisplayPosition < End && Order.IsValidIndex(DisplayPosition)
   && InventoryItemCodes.IsValidIndex(Order[DisplayPosition])
   ? Order[DisplayPosition] : INDEX_NONE;
}

// Dropping onto the bag's empty visible rows is as valid as an occupied row.
// No item selection, sorting or index lookup is needed for this gesture.
bool AMoonfallHeroPawn::HitTestInventoryBagDropSurface() const
{
 if(!CanEditEquippedRings()||!HasVisibleInventoryPointerSurface(Controller))return false;
 const APlayerController* PC=Cast<APlayerController>(Controller);
 if(!PC||!PC->bShowMouseCursor)return false;
 int32 Width=0,Height=0;float MouseX=0.f,MouseY=0.f;
 PC->GetViewportSize(Width,Height);
 if(Width<=0||Height<=0||!PC->GetMousePosition(MouseX,MouseY)
     ||!FMath::IsFinite(MouseX)||!FMath::IsFinite(MouseY))return false;
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth=FMath::Min(720.f,FMath::Max(280.f,FMath::Min(BagViewport.Width-24.f,BagViewport.Width*0.48f)));
 const float PanelHeight=FMath::Min(860.f,FMath::Max(280.f,BagViewport.Height-24.f));
 if(PanelHeight<420.f)return false;
 const float Left=BagViewport.Width-PanelWidth-12.f,Top=(BagViewport.Height-PanelHeight)*0.5f;
 const int32 Rows=GetInventoryVisibleRows();
 const float Spacing=FMath::Max(21.f,(PanelHeight-(PanelHeight>=500.f?430.f:390.f))/Rows);
 const float FirstY=Top+145.f;
 return MouseX>=Left+12.f&&MouseX<Left+PanelWidth-16.f
     &&MouseY>=FirstY&&MouseY<FirstY+Rows*Spacing;
}

void AMoonfallHeroPawn::QueueCameraPreferenceSave(){
 if(!IsLocallyControlled()||!GConfig)return;
 GConfig->SetFloat(TEXT("Moonfall.Camera"),TEXT("ZoomDistance"),MoonfallImpactFeedback::SafeZoom(CameraDistance),GGameUserSettingsIni);
 GConfig->SetFloat(TEXT("Moonfall.Camera"),TEXT("BaseFov"),MoonfallImpactFeedback::SafeFov(CameraBaseFov),GGameUserSettingsIni);
 GConfig->SetInt(TEXT("Moonfall.Camera"),TEXT("FovMode"),MoonfallImpactFeedback::SafeFovMode(CameraFovMode),GGameUserSettingsIni);
 GConfig->SetInt(TEXT("Moonfall.Camera"),TEXT("Shoulder"),MoonfallImpactFeedback::SafeShoulder(CameraShoulder),GGameUserSettingsIni);
 bCameraPreferencesDirty=true;
 CameraPreferencesFlushAt=FPlatformTime::Seconds()+1.0;
}
void AMoonfallHeroPawn::FlushCameraPreferences(){
 if(!bCameraPreferencesDirty||!GConfig)return;
 GConfig->Flush(false,GGameUserSettingsIni);
 bCameraPreferencesDirty=false;
}
void AMoonfallHeroPawn::ZoomCameraIn() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen()){StepRunePanelChoice(-1);return;}
 if (bTalentWebOpen) {
  bTalentRespecArmed=false;
  int ViewW=1280,ViewH=720;
  if (const APlayerController* PC=Cast<APlayerController>(Controller))
   PC->GetViewportSize(ViewW,ViewH);
  const auto Layout=MoonfallTalentWeb::ForViewport(ViewW,ViewH,TalentWebFirstTier);
  if (Layout.Valid) TalentWebFirstTier=FMath::Clamp(Layout.FirstTier+(-1),1,
      MoonfallTalentWeb::MaxTier-Layout.VisibleTiers+1);
  return;
 }
 if(bInventoryOpen&&bCharacterStatsOpen&&bCharacterProfessionsPageOpen&&!bOptionsOpen) { StepProfessionScroll(-1); return; }
 if (bAtlasOpen) { if (bQuestLogOpen) { StepQuestLog(-1); return; } AtlasZoom = FMath::Clamp((FMath::IsFinite(AtlasZoom) ? AtlasZoom : 1.f) + 0.2f, 0.8f, 1.8f); return; }
 if (FMath::IsFinite(Health) && Health >= 0.f && !bOptionsOpen && bInventoryOpen && !bCharacterStatsOpen) {
  if (bSpellBookOpen) return;
  InventoryViewStart = FMath::Max(0, FMath::Min(InventoryViewStart, FMath::Max(0, GetInventoryDisplayOrder().Num() - GetInventoryVisibleRows())) - 1);
  return;
 }
 if (Health <= 0.f || bOptionsOpen || bInventoryOpen) return;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed() || bResidentContextOpen || FocusedResident.IsValid()) return;
 CameraDistance = MoonfallImpactFeedback::StepZoom(CameraDistance,-1);
 QueueCameraPreferenceSave();
}
void AMoonfallHeroPawn::ZoomCameraOut() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen()){StepRunePanelChoice(1);return;}
 if (bTalentWebOpen) {
  bTalentRespecArmed=false;
  int ViewW=1280,ViewH=720;
  if (const APlayerController* PC=Cast<APlayerController>(Controller))
   PC->GetViewportSize(ViewW,ViewH);
  const auto Layout=MoonfallTalentWeb::ForViewport(ViewW,ViewH,TalentWebFirstTier);
  if (Layout.Valid) TalentWebFirstTier=FMath::Clamp(Layout.FirstTier+(1),1,
      MoonfallTalentWeb::MaxTier-Layout.VisibleTiers+1);
  return;
 }
 if(bInventoryOpen&&bCharacterStatsOpen&&bCharacterProfessionsPageOpen&&!bOptionsOpen) { StepProfessionScroll(1); return; }
 if (bAtlasOpen) { if (bQuestLogOpen) { StepQuestLog(1); return; } AtlasZoom = FMath::Clamp((FMath::IsFinite(AtlasZoom) ? AtlasZoom : 1.f) - 0.2f, 0.8f, 1.8f); return; }
 if (FMath::IsFinite(Health) && Health >= 0.f && !bOptionsOpen && bInventoryOpen && !bCharacterStatsOpen) {
  if (bSpellBookOpen) return;
  const int32 MaxStart = FMath::Max(0, GetInventoryDisplayOrder().Num() - GetInventoryVisibleRows());
  InventoryViewStart = FMath::Clamp(InventoryViewStart, 0, MaxStart);
  InventoryViewStart = FMath::Min(MaxStart, InventoryViewStart + 1);
  return;
 }
 if (Health <= 0.f || bOptionsOpen || bInventoryOpen) return;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed() || bResidentContextOpen || FocusedResident.IsValid()) return;
 CameraDistance = MoonfallImpactFeedback::StepZoom(CameraDistance,1);
 QueueCameraPreferenceSave();
}
void AMoonfallHeroPawn::ControllerLeftShoulder()
{
 // A physical controller action supersedes any held inventory mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(StepMasterMenuFocus(-1))return;
 if(IsRunePanelOpen()){ToggleRuneForgeMode(-1);return;}
 if(HasRingNavigationFocus())return;
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if (bAtlasOpen && bQuestLogOpen && !bOptionsOpen && !bResidentContextOpen && !FocusedResident.IsValid()) { StepQuestLogPage(-1); return; }
 if (bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bTalentWebOpen) { TalentPreviousBranch(); return; }
 if (bInventoryOpen && bCharacterStatsOpen && !bSpellBookOpen
     && !bCharacterRacePageOpen && !bCharacterRepPageOpen && !bCharacterProfessionsPageOpen) {
  const auto Appearance=GetEquipmentSlotAppearanceState(3);
  if (Appearance!=EMoonfallEquipmentAppearanceState::Unavailable)
   SetEquipmentSlotAppearanceEnabled(3,Appearance!=EMoonfallEquipmentAppearanceState::Enabled);
  return;
 }
 if (bInventoryOpen) { ReforgeSelectedInventoryItem(); return; }
 CastLeft();
}
void AMoonfallHeroPawn::ControllerRightShoulder()
{
 // A physical controller action supersedes any held inventory mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(StepMasterMenuFocus(1))return;
 if(IsRunePanelOpen()){ToggleRuneForgeMode(1);return;}
 if(HasRingNavigationFocus())return;
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if (bAtlasOpen && bQuestLogOpen && !bOptionsOpen && !bResidentContextOpen && !FocusedResident.IsValid()) { StepQuestLogPage(1); return; }
 if (bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bTalentWebOpen) { TalentNextBranch(); return; }
 if (bInventoryOpen && bCharacterStatsOpen && !bSpellBookOpen
     && !bCharacterRacePageOpen && !bCharacterRepPageOpen && !bCharacterProfessionsPageOpen) {
  const auto Appearance=GetEquipmentSlotAppearanceState(10);
  if (Appearance!=EMoonfallEquipmentAppearanceState::Unavailable)
   SetEquipmentSlotAppearanceEnabled(10,Appearance!=EMoonfallEquipmentAppearanceState::Enabled);
  return;
 }
 if (bInventoryOpen) { ForgeFiveSelectedInventoryItem(); return; }
 CastRight();
}
void AMoonfallHeroPawn::ControllerLootOrSalvage()
{
 // A physical controller action supersedes any held inventory mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 // One X press owns one action; keyboard F and Delete remain independent.
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if(bOptionsOpen){if(!bCelestialWaitOpen)RequestCharacterSave();return;}
 if (bOptionsOpen || bTalentWebOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bAtlasOpen) { ToggleQuestLog(); return; }
 if (bCharacterStatsOpen && StepCustomPlayerCoverage()) return;
 if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 if (bTalentWebOpen || bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bInventoryOpen) { InventorySalvage(); return; }
 if (!bWaterSwimming && TryFishingAction()) return;
 PickupNearestGroundLoot();
}
void AMoonfallHeroPawn::ControllerLeftTrigger()
{
 // A physical controller action supersedes any held inventory mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(HasRingNavigationFocus())return;
 // Preserve Equip Best's existing zero-health inventory policy; its own
 // validated transaction remains authoritative. Never cast at zero health.
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health < 0.f) return;
 if (bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bTalentWebOpen) { TalentConfirmRespec(); return; }
 if (bInventoryOpen) { EquipBestInventoryAction(); return; }
 if (Health <= 0.f) return;
 CastBoth();
}
void AMoonfallHeroPawn::ControllerRightTrigger()
{
 // A physical controller action supersedes any held inventory mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(HasRingNavigationFocus())return;
 // Route physical RT once; mouse combat continues to call RightHandAction.
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if (bTalentWebOpen || bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bInventoryOpen) { UpgradeSelectedInventoryItem(); return; }
 RightHandAction();
}
void AMoonfallHeroPawn::ControllerBack()
{
 // A physical controller action supersedes any held inventory mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(GetMasterMenuFocusPage()!=INDEX_NONE){ClearMasterMenuFocus();return;}
 if(IsRunePanelOpen()){ToggleRunePanel();return;}
 if(HasRingNavigationFocus()){ClearRingNavigationFocus();return;}
 // Choose one route before a modal transition can expose gameplay input.
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health < 0.f) return;
 // Match Escape: a defeated player may close an open bag, never craft or dodge.
 if (Health == 0.f) { if (bInventoryOpen) OpenOptions(); return; }
 if (bTalentWebOpen) { TalentCloseWeb(); return; }
 if (bOptionsOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()) { OpenOptions(); return; }
 if (bInventoryOpen && (bCharacterStatsOpen || bSpellBookOpen)) { OpenOptions(); return; }
 if (bInventoryOpen) { AscendSelectedInventoryItem(); return; }
 Dodge();
}
void AMoonfallHeroPawn::ControllerConfirm()
{
 // A physical controller action supersedes any held inventory mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(ConfirmMasterMenuFocus())return;
 if(IsRunePanelOpen()){ConfirmRunePanel();return;}
 if(HasRingNavigationFocus()){ConfirmRingNavigationAction();return;}
 // One A press takes exactly one route, even when a synchronous UI callback
 // closes or opens another panel. Keyboard C, Enter and Space stay separate.
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if (bTalentWebOpen) { TalentSpendSelected(); return; }
 if (bOptionsOpen) { ConfirmCelestialWait(); return; }
 if (bAtlasOpen&&bQuestLogOpen) { ToggleSelectedQuestTracking(); return; }
 if (bAtlasOpen&&!bAtlasChronicleFocus&&!HasWaterProfessionsPage()&&IsStrongholdTravelUnlocked(AtlasSelectedRegion)){RequestStrongholdTravel();return;}
 if (bResidentContextOpen) { TryJump(); return; }
 if (bOptionsOpen || bAtlasOpen || FocusedResident.IsValid()) return;
 // Spellbook already owns D-pad hand assignment. A must not swap panels.
 if (bInventoryOpen && bSpellBookOpen) return;
 if (bInventoryOpen && bCharacterStatsOpen) { ToggleTalentWeb(); return; }
 if (bInventoryOpen) { ToggleCharacterStats(); return; }
 const bool bWasJumpPressed=bPressedJump;
 TryJump();
 bControllerJumpStarted=!bWasJumpPressed && bPressedJump;
}
void AMoonfallHeroPawn::ControllerConfirmRelease()
{
 if (!bControllerJumpStarted) return;
 bControllerJumpStarted=false;
 StopJumping();
}
void AMoonfallHeroPawn::StopJumping()
{
 bControllerJumpStarted=false;
 Super::StopJumping();
}
void AMoonfallHeroPawn::RefreshAirPocketGuide()
{
 if (!bWaterSubmerged || bInsideAirPocket || !CanSteerSwimming()) {
  GuidedAirPocket.Reset(); LastAirGuideTime=-1.0; return;
 }
 auto* World=GetWorld();
 if (!IsValid(World)) return;
 const double Now=World->GetTimeSeconds();
 if (!FMath::IsFinite(Now)) { GuidedAirPocket.Reset(); LastAirGuideTime=-1.0; return; }
 if (LastAirGuideTime>=0.0 && Now>=LastAirGuideTime && Now-LastAirGuideTime<0.5) return;
 LastAirGuideTime=Now;
 const auto* PreviousGuide=GuidedAirPocket.Get();
 GuidedAirPocket.Reset();
 const auto* Volume=GetPhysicsVolume();
 const FVector Eye=GetPawnViewLocation();
 if (!IsValid(Volume) || Volume->IsActorBeingDestroyed() || Volume->GetWorld()!=World
     || !Volume->bWaterVolume || Eye.ContainsNaN()) return;
 const FBox Bounds=Volume->GetComponentsBoundingBox(true);
 if (!Bounds.IsValid || Bounds.Min.ContainsNaN() || Bounds.Max.ContainsNaN() || !Bounds.IsInsideOrOn(Eye)) return;
 // The containment query has already released its results before this guide runs.
 // Reuse capacity without retaining collision hits between calls.
 AirPocketOverlapScratch.Reset();
 FCollisionObjectQueryParams Objects;
 Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallAirGuide),false,this);
 World->OverlapMultiByObjectType(AirPocketOverlapScratch,Eye,FQuat::Identity,Objects,FCollisionShape::MakeSphere(1200.f),Params);
 struct FGuideCandidate {
  TWeakObjectPtr<AMoonfallAirPocket> Pocket;
  FVector Center;
  double EdgeDistance;
 };
 TArray<FGuideCandidate,TInlineAllocator<8>> Candidates;
 TSet<AMoonfallAirPocket*> Seen;
 for (const FOverlapResult& Hit:AirPocketOverlapScratch) {
  auto* Pocket=Cast<AMoonfallAirPocket>(Hit.GetActor());
  FVector Center; float Radius=0.f;
  if (!IsValid(Pocket) || Pocket->IsActorBeingDestroyed() || Pocket->GetWorld()!=World || Seen.Contains(Pocket)
      || !Pocket->GetBreathingSphere(Center,Radius) || !Bounds.IsInsideOrOn(Center)) continue;
  Seen.Add(Pocket);
  const double Edge=MoonfallWaterRules::GuideEdgeDistance(FVector::Dist(Eye,Center),Radius);
  if (Edge>=0.0) Candidates.Add({TWeakObjectPtr<AMoonfallAirPocket>(Pocket),Center,MoonfallWaterRules::GuidePriority(Edge,Pocket==PreviousGuide)});
 }
 AirPocketOverlapScratch.Reset();
 Candidates.Sort([](const FGuideCandidate& A,const FGuideCandidate& B) {
  return A.EdgeDistance<B.EdgeDistance;
 });
 // Try the closest eight candidates, not just the closest obstructed one.
 for (int32 I=0;I<FMath::Min(Candidates.Num(),8);++I) {
  const auto& Candidate=Candidates[I];
  if (!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World||GetPhysicsVolume()!=Volume) return;
  auto* Pocket=Candidate.Pocket.Get();
  if (!IsValid(Pocket)||Pocket->IsActorBeingDestroyed()||Pocket->GetWorld()!=World) continue;
  FCollisionQueryParams SightParams(SCENE_QUERY_STAT(MoonfallAirGuideSight),false,this);
  SightParams.AddIgnoredActor(Pocket);
  FHitResult Hit;
  if (!World->LineTraceSingleByChannel(Hit,Eye,Candidate.Center,ECC_Visibility,SightParams)) {
   if (!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World||GetPhysicsVolume()!=Volume) return;
   if (!Candidate.Pocket.IsValid()||Pocket->IsActorBeingDestroyed()||Pocket->GetWorld()!=World) continue;
   GuidedAirPocket=Candidate.Pocket;
   break;
  }
 }
}

bool AMoonfallHeroPawn::GetAirPocketGuide(FVector& Direction,float& DistanceMeters) const
{
 Direction=FVector::ZeroVector; DistanceMeters=0.f;
 const auto* Pocket=GuidedAirPocket.Get();
 const auto* Volume=GetPhysicsVolume();
 FVector Center; float Radius=0.f;
 if (!bWaterSubmerged || bInsideAirPocket || !CanSteerSwimming() || !IsValid(Pocket)
     || !IsValid(Volume) || !Volume->bWaterVolume || !Pocket->GetBreathingSphere(Center,Radius)) return false;
 const FBox Bounds=Volume->GetComponentsBoundingBox(true);
 const FVector Eye=GetPawnViewLocation();
 if (!Bounds.IsValid || Eye.ContainsNaN() || !Bounds.IsInsideOrOn(Eye) || !Bounds.IsInsideOrOn(Center)) return false;
 const FVector Delta=Center-Eye;
 const double Distance=Delta.Size();
 if (!FMath::IsFinite(Distance) || Distance<=Radius || Distance>1200.0) return false;
 Direction=Delta/Distance;
 DistanceMeters=float((Distance-Radius)/100.0);
 return true;
}

bool AMoonfallHeroPawn::CanSteerSwimming() const
{
 const auto* Movement=GetCharacterMovement();
 return IsValid(Movement) && Movement->IsSwimming() && IsLocallyControlled()
     && !IsActorBeingDestroyed() && FMath::IsFinite(Health) && Health>0.f
     && GetWorld() && !GetWorld()->IsPaused() && !bWorldProgressLoadInProgress && !bWorldProgressSaveInProgress
     && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bTalentWebOpen
     && !bCharacterStatsOpen && !bCharacterRacePageOpen && !bCharacterRepPageOpen
     && !bCharacterProfessionsPageOpen && !bSpellBookOpen && !bQuestLogOpen
     && !bResidentContextOpen && !FocusedResident.IsValid();
}
void AMoonfallHeroPawn::CheckJumpInput(float DeltaTime)
{
 // Only the existing grounded jump may receive an isolated preview bonus.
 // Restore authored tuning after the engine consumes the input, even on rejection.
 auto* Movement=GetCharacterMovement();
 if(bPressedJump&&IsValid(Movement)&&Movement->IsMovingOnGround()
     &&FMath::IsFinite(Movement->JumpZVelocity)&&Movement->JumpZVelocity>0.f
     &&!bWorldProgressSaveInProgress&&!bEquipmentCraftInProgress&&!bTalentAllocationInProgress
     &&FMath::IsFinite(Health)&&Health>0.f){
  const float Bonus=SkillMasteryBonus(MoonfallSkillMastery::Skill::Agility);
  const float Boosted=Movement->JumpZVelocity*(1.f+Bonus);
  if(Bonus>0.f&&FMath::IsFinite(Boosted)){
   TGuardValue<float> ScopedJumpVelocity(Movement->JumpZVelocity,Boosted);
   Super::CheckJumpInput(DeltaTime);
   return;
  }
 }
 Super::CheckJumpInput(DeltaTime);
}
void AMoonfallHeroPawn::TryJump()
{
 if (bTalentWebOpen) return;
 if (!GetWorld() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress) return;
 if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 // A or Space cannot leak into Jump while dialogue is still open.
 if (bResidentContextOpen) {
  if (!FocusedResident.IsValid()) {
   CloseResidentContext();
   return;
  }
  if (!bOptionsOpen && !bInventoryOpen && !bAtlasOpen)
   ChooseResidentContextAction(ResidentContextSelection);
  return;
 }
 // Jump must obey the same defeated/menu input locks as Dodge and Cast.
 if (!FMath::IsFinite(Health) || FocusedResident.IsValid() || IsActorBeingDestroyed()) return;
 if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen) return;
 if (GetCharacterMovement() && GetCharacterMovement()->IsSwimming()) {
  WaterVerticalIntent = CanSteerSwimming() && WaterVerticalIntent!=1 ? 1 : 0;
  return;
 }
 // A genuine jump supersedes execution visuals; a rejected jump does not.
 if(bResolvingCombatAction||GetWorld()->IsPaused())return;
 if(CanJump()){
  TGuardValue<bool> JumpAction(bResolvingCombatAction,true);
  const TWeakObjectPtr<UWorld> JumpWorld=GetWorld();
  const TWeakObjectPtr<AController> JumpController=GetController();
  CancelExecutionPresentation();
  if(!IsValid(this)||IsActorBeingDestroyed()||!JumpWorld.IsValid()||GetWorld()!=JumpWorld.Get()
      ||GetController()!=JumpController.Get()||GetWorld()->IsPaused()||IsFinisherPresentationBlocked()
      ||bRespawnInProgress||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||!CanJump())return;
 }
 Jump();
}
void AMoonfallHeroPawn::MoveForward(float Value)
{

 if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid() || !FMath::IsFinite(Value)) return;
 if (bTalentWebOpen) return;
 if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed()) return;
 if (!GetWorld() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress) return;
 if (Controller && !FMath::IsNearlyZero(Value))
 {
  const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
  if (Yaw.ContainsNaN()) return;
  AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
 }
}
void AMoonfallHeroPawn::MoveRight(float Value)
{

 if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid() || !FMath::IsFinite(Value)) return;
 if (bTalentWebOpen) return;
 if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed()) return;
 if (!GetWorld() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress) return;
 if (Controller && !FMath::IsNearlyZero(Value))
 {
  const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
  if (Yaw.ContainsNaN()) return;
  AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
 }
}
void AMoonfallHeroPawn::Turn(float Value) { if (FishingPointerOwner.IsValid()) return; if (BackpackPointerOwner.IsValid()) return; if (!GetWorld() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress) return; if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return; if (!FMath::IsFinite(Health) || FocusedResident.IsValid() || IsActorBeingDestroyed()) return; if (Health > 0.f && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bTalentWebOpen && !bResidentContextOpen && FMath::IsFinite(Value)) AddControllerYawInput(Value); }
void AMoonfallHeroPawn::LookUp(float Value) { if (FishingPointerOwner.IsValid()) return; if (BackpackPointerOwner.IsValid()) return; if (!GetWorld() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress) return; if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return; if (!FMath::IsFinite(Health) || FocusedResident.IsValid() || IsActorBeingDestroyed()) return; if (Health > 0.f && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bTalentWebOpen && !bResidentContextOpen && FMath::IsFinite(Value)) AddControllerPitchInput(Value); }
void AMoonfallHeroPawn::ApplyConfirmedHitFeedback(float Now, float Damage, bool bBoss, bool bLethal)
{
 const auto Feedback = MoonfallImpactFeedback::ConfirmedHit(
     ImpactCameraOffset, LastOffensiveImpactAt, Now, Damage, HitComboStage,
     bBoss, bLethal, bReduceMotion,
     bOptionsOpen || bInventoryOpen || bAtlasOpen || bTalentWebOpen
         || bResidentContextOpen || FocusedResident.IsValid() || bSpellBookOpen
         || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
         || bCharacterProfessionsPageOpen || bQuestLogOpen
         || !FMath::IsFinite(Health) || Health <= 0.f);
 ImpactCameraOffset = Feedback.Offset;
 LastOffensiveImpactAt = Feedback.LastAt;
}

bool AMoonfallHeroPawn::TryCast(int32 School, int32 Hand, float Multiplier)
{
 if (!HasAuthority() || !GetWorld() || GetWorld()->IsPaused() || IsActorBeingDestroyed()
     || bRespawnInProgress || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bTalentAllocationInProgress) return false;
 if (bResolvingCombatAction) return false;
 TGuardValue<bool> CombatActionGuard(bResolvingCombatAction, true);
 if (bTalentWebOpen) return false;
 if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return false;
 static const float Costs[6] = {16.f,13.f,22.f,25.f,18.f,14.f};
 static const float Cooldowns[6] = {0.8f,0.65f,1.2f,2.f,1.f,0.9f};
 // Explicit Z/X and controller spell shortcuts use this same authority.
 // Do not cast into a focused NPC interaction even if its menu flag is stale.
 if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen
     || bResidentContextOpen || FocusedResident.IsValid() || !GetWorld()
     || School < 0 || School >= 6 || Hand < 0 || Hand > 1
     || !FMath::IsFinite(Multiplier) || Multiplier <= 0.f
     || Multiplier > 2.f) return false;
 const float Time = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Health) || !FMath::IsFinite(MaxHealth) || MaxHealth <= 0.f || Health > MaxHealth || !FMath::IsFinite(MaxMana) || MaxMana <= 0.f || !FMath::IsFinite(Mana) || !FMath::IsFinite(SpellPowerMultiplier) || SpellPowerMultiplier <= 0.f || Mana > MaxMana || Mana < Costs[School] * Multiplier) return false;
 const float Haste = GetHasteBonus();
 float Remaining = 0.f;
 if (!MoonfallSpellBook::TryCooldownRemaining(Cooldowns[School], Time, LastCastTime[Hand], Haste, Remaining)
     || Remaining > 0.f) return false;
 const bool bDualCast = Hand == 0 && Multiplier == 2.f;
 const int32 PreparedTechnique=SageTechniques[Hand];
 const bool bTechniqueEarned=HasSageTechnique(PreparedTechnique);
 const int32 OtherTechnique=SageTechniques[1-Hand];
 // Dual casting is one resource transaction, not two callback-driven casts.
 if (bDualCast && (LeftSpell != School || RightSpell != School
     || !MoonfallSpellBook::TryCooldownRemaining(Cooldowns[School], Time, LastCastTime[1], Haste, Remaining)
     || Remaining > 0.f)) return false;
 if (School == 3 && Health >= MaxHealth) return false;
 // Capture presentation data before combo/posture callbacks can mutate the
 // target. Emit after committing mana and cooldown, without retaining it.
 FVector ResolvedImpactPoint = FVector::ZeroVector;
 FVector ResolvedImpactOrigin = FVector::ZeroVector;
 float ResolvedImpactDamage = 0.f;
 float ConfirmedLeechDamage = 0.f;
 int32 ResolvedComboStage = 0;
 bool bResolvedCritical = false;
 bool bResolvedKill = false;
 bool bResolvedSpellRiposte=false,bResolvedSpellReaction=false;
 float ResolvedHealing=0.f;
 // Capture a small set of enemy-only contacts before primary callbacks.
 struct FSplashContact {
  TWeakObjectPtr<AMoonfallEnemy> Target;
  FVector Position;
  double DistanceSquared;
  uint32 Id;
 };
 TArray<FSplashContact,TInlineAllocator<8>> SplashContacts;
 TWeakObjectPtr<AMoonfallEnemy> SplashPrimary;
 TWeakObjectPtr<AActor> SplashEncounterOwner;
 bool bSplashDungeon=false;
 int32 SplashChamber=-1;
 const FName DungeonTag(TEXT("MoonfallDungeonEncounter"));
 const auto ValidSplashTarget=[this,&SplashEncounterOwner,&bSplashDungeon,&SplashChamber,DungeonTag](const AMoonfallEnemy* Extra){
  if(!IsValid(Extra)||Extra->IsActorBeingDestroyed()||Extra->GetWorld()!=GetWorld()
      ||!Extra->HasLiveEncounterParent()||!FMath::IsFinite(Extra->Health)||Extra->Health<=0.f
      ||!FMath::IsFinite(Extra->GetMaxHealthAtSpawn())||Extra->GetMaxHealthAtSpawn()<=0.f)return false;
  return MoonfallSpellBook::SameSplashEncounter(bSplashDungeon,Extra->ActorHasTag(DungeonTag),
      SplashEncounterOwner.IsValid()&&Extra->GetOwner()==SplashEncounterOwner.Get(),
      SplashChamber,Extra->DungeonChamberIndex);
 };
 FVector SplashCenter=FVector::ZeroVector;
 const FVector CastPosition=GetActorLocation();
 float SplashBase=0.f;
 MoonfallSpellBook::FCriticalSchoolEffect CriticalEffect{};
 const auto SplashPolicy=MoonfallSpellBook::Splash(School);
 // All targets in one cast use the same mastery snapshot.
 const int SchoolMasteryRank=GetElementMasteryRank(School);
 const int EchoZone=MoonfallSkillMastery::EchoRegion(School);
 const int PartnerSchool=MoonfallSkillMastery::SynthesisPartner(School);
 const int RegionVictories=GetDefeatedDungeonBossCount(EchoZone);
 const auto EchoSignature=MoonfallSkillMastery::EvolvedEcho(School,SchoolMasteryRank,RegionVictories);
 const auto Evolution=MoonfallSkillMastery::AnalyzeEvolution(School,SchoolMasteryRank,
     GetElementMasteryRank(PartnerSchool),RegionVictories,
     GetDefeatedDungeonBossCount(MoonfallSkillMastery::EchoRegion(PartnerSchool)),GetTotalDefeatedDungeonBosses());
 const auto EvolutionEffects=MoonfallSkillMastery::EvolutionFor(School,Evolution);
 const auto CastWeaponStyle=GetEquippedWeaponMoveset();
 const auto MagicMoveset=MoonfallSpellBook::MagicalMoveset(static_cast<int32>(CastWeaponStyle),School);
 const int32 CastSlot=MoonfallSpellBook::CastMontageSlot(static_cast<int32>(CastWeaponStyle),School,Hand,bDualCast);
 TWeakObjectPtr<UAnimMontage> AuthoredCastMontage;
 TWeakObjectPtr<UNiagaraSystem> AuthoredCastBurst;
 FName CastBurstSocket=NAME_None;
 const int32 CastWeaponCode=GetEquipmentSlotCode(0);
 const int64 CastWeaponInstance=WornRuneInstanceIds[0];
 const TWeakObjectPtr<UWorld> CastWorld=GetWorld();
 const uint32 CastFeedbackEpoch=SpellFXEpoch;
 const auto CastPresentationLive=[&](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&CastWorld.IsValid()&&GetWorld()==CastWorld.Get()
      &&!GetWorld()->IsPaused()&&!IsFinisherPresentationBlocked()&&!bRespawnInProgress
      &&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress
      &&GetEquipmentSlotCode(0)==CastWeaponCode&&WornRuneInstanceIds[0]==CastWeaponInstance
      &&GetEquippedWeaponMoveset()==CastWeaponStyle;
 };
 const auto ExecutionOwnsPresentation=[this](){
  if(!GetWorld())return false;
  const float Age=GetWorld()->GetTimeSeconds()-NativeFinisherStartedAt;
  const float Duration=bReduceMotion?0.22f:NativeFinisherDuration;
  return ActiveExecutionMontage.IsValid()||PendingFinishers.Num()>0
      ||(FMath::IsFinite(Age)&&FMath::IsFinite(Duration)&&Age>=0.f&&Age<Duration);
 };
 if(CastSlot>=0){
  if(const auto* Set=WeaponMontageSets.Find(CastWeaponStyle)){
   if(Set->CastMontages.Num()<=18&&Set->CastMontages.IsValidIndex(CastSlot))
    AuthoredCastMontage=Set->CastMontages[CastSlot].Get();
   if(Set->CastBurstSystems.Num()<=6&&Set->CastBurstSystems.IsValidIndex(School)){
    AuthoredCastBurst=Set->CastBurstSystems[School].Get();
    CastBurstSocket=Set->CastBurstSocket;
   }
  }
 }
 int32 MagicTrait=0,MagicRarity=0,MagicTier=0;
 const bool bMagicWeapon=DecodeEquippedItem(GetEquipmentSlotCode(0),0,MagicTrait,MagicRarity,MagicTier);
 auto Attunement=bMagicWeapon?MoonfallSpellBook::TotalWeaponAttunement(School,MagicTrait,MagicTier,MagicRarity,
     MagicTrait==3?GetSetPieceCount(3):0):MoonfallSpellBook::FWeaponAttunement{};
 const auto RuneEffects=GetEquippedRuneBonuses();
 if(School==0)Attunement.Primary+=RuneEffects.FlameBps*0.0001f;
 if(School==1)Attunement.Primary+=RuneEffects.FrostBps*0.0001f;
 if(School==3)Attunement.Healing+=RuneEffects.HealingBps*0.0001f;

 if (School != 3) {
  if (!IsValid(FollowCamera)) return false;
  FHitResult Hit;
  const FVector Origin = FollowCamera->GetComponentLocation();
  const FVector End = Origin + FollowCamera->GetForwardVector() * 1800.f;
  if (Origin.ContainsNaN() || End.ContainsNaN()) return false;
  FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallSpell), false, this);
  if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Params)) return false;
  if(AMoonfallWorldNPC* Resident=Cast<AMoonfallWorldNPC>(Hit.GetActor())){
   // Same first-hit ray and damage transaction as melee; healing never enters.
   // Resident hits grant no enemy combo, leech, loot or mastery rewards.
   const float ResidentSpellDamage=(18.f+School*5.f)*Multiplier*SpellPowerMultiplier;
   const FVector ResidentImpact=Hit.ImpactPoint;
   bool bResidentKill=false;
   const float Applied=CommitResidentCombatDamage(Resident,ResidentSpellDamage,bResidentKill);
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return Applied>0.f;
   if(Applied<=0.f)return false;
   ResetMeleeHitCombo();
   ResolvedImpactDamage=Applied;
   ResolvedImpactPoint=ResidentImpact;
   ResolvedImpactOrigin=Origin;
   bResolvedKill=bResidentKill;
  }else{
  AMoonfallEnemy* Enemy = Cast<AMoonfallEnemy>(Hit.GetActor());
  if (!IsValid(Enemy) || Enemy->Health <= 0.f) return false;
  if (Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld() || !Enemy->HasLiveEncounterParent()) return false;
  // Reject corrupted target resource state before damage, mana cost or combo rewards.
  if (!FMath::IsFinite(Enemy->Health) || !FMath::IsFinite(Enemy->GetMaxHealthAtSpawn())
      || Enemy->GetMaxHealthAtSpawn() <= 0.f) return false;
  // The first successful hostile spell shortly after a perfect parry is
  // empowered. Misses, invalid targets and healing cannot spend the opening.
  const bool bCounterReady = FMath::IsFinite(ParryCounterUntil) && Time <= ParryCounterUntil
      && FMath::IsFinite(ParryCounterDamageMultiplier) && ParryCounterDamageMultiplier >= 1.f;
  const float CounterMultiplier = bCounterReady
      ? FMath::Clamp(ParryCounterDamageMultiplier, 1.f, 2.f) : 1.f;
  // Distinct spell schools exert different stance pressure. All posture gains
  // depend on real health damage and stop when the target dies.
  static const float SchoolPostureWeights[6] = {0.8f, 0.65f, 1.35f, 0.f, 1.15f, 0.9f};
  // Force weapon affix adds a modest spell damage bonus, independent of tiers.
  const int32 OwnedWeaponCode = GetEquipmentSlotCode(0);
  const float WeaponDamageBonus = 1.f
      + MoonfallAttributes::WeaponTierSpellBonus(ValidEquippedTier(OwnedWeaponCode, 0))
      + MoonfallAttributes::WeaponForceSpellBonus(ValidEquippedTraitRarity(OwnedWeaponCode, 0, 1) > 0.f)
      + MoonfallAttributes::WeaponRaritySpellBonus(ValidEquippedRarity(OwnedWeaponCode, 0));
  const float MomentumBonus = Time <= FinisherMomentumUntil
      && FMath::IsFinite(FinisherMomentumDamageMultiplier)
    ? FMath::Clamp(FinisherMomentumDamageMultiplier, 1.f, 1.5f) : 1.f;
  // Every connected same-target attack earns its own stage bonus.
  // Twelve connected attacks can chain, but damage caps at the stage-four
  // bonus. Longer sequences unlock posture milestones, not runaway damage.
  // at defaults. The current hit is not allowed to invent a previous hit.
  const float ComboWindow = FMath::IsFinite(HitComboWindowSeconds)
      ? FMath::Clamp(HitComboWindowSeconds, 0.5f, 4.f) : 2.f;
  // Combo power must be earned on the SAME living target. Moving to a
  // different enemy starts its own chain rather than inheriting free damage.
  const bool bSameTarget = LastHitComboTarget.IsValid() && LastHitComboTarget.Get() == Enemy;
  const bool bComboAlive = bSameTarget && Time >= LastSuccessfulHitAt && Time - LastSuccessfulHitAt <= ComboWindow;
  const int32 IncomingStage = bComboAlive ? FMath::Clamp(HitComboStage, 0, 12) : 0;
  const float ComboStepBonus = FMath::IsFinite(HitComboDamagePerStage)
      ? FMath::Clamp(HitComboDamagePerStage, 0.f, 0.12f) : 0.f;
  // After stage 12, the next connected hit begins a new chain rather than
  // looping the last animation and its damage bonus forever.
  const int32 EffectiveIncomingStage = IncomingStage == 12 ? 0 : IncomingStage;
  const float HitComboMultiplier = 1.f + ComboStepBonus * FMath::Clamp(EffectiveIncomingStage, 0, 3);
  // Secondary stats: Mastery adds reliable power, Versatility scales offense
  // and Critical Strike provides an occasional 1.5x hostile spell hit.
  // Crit is rolled only after a valid enemy was acquired.
  const bool bCriticalSpell = FMath::FRand() < GetCriticalChance();
  const float MightMultiplier = 1.f + MoonfallAttributes::MightSpellBonus(GetMight());
  // Arcana and distance-weighted Agility share a capped hostile spell bonus.
  // Healing never enters this branch; invalid allocations grant no bonus.
  const double TargetDistanceCm = FVector::Dist(GetActorLocation(),Enemy->GetActorLocation());
  const float TalentMagicMultiplier = static_cast<float>(
      MoonfallTalents::HostileSpellDamageMultiplier(Level,TalentRanks,TargetDistanceCm));
  const bool bAquaticSpellTarget=Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
  const bool bReactionEligible=!Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
      &&!bAquaticSpellTarget;

  CriticalEffect=MoonfallSpellBook::CriticalSchoolEffect(School,bCriticalSpell,
      int(ValidEquippedTraitRarity(OwnedWeaponCode,0,3)),bReactionEligible);
  const auto ReactionKind=bReactionEligible&&MoonfallSpellBook::MarkActive(Enemy->ElementMark,Time)
      ?MoonfallSpellBook::ReactionPair(Enemy->ElementMark.School,School):MoonfallSpellBook::ReactionId::None;
  const float Reaction=bReactionEligible
      ?MoonfallSpellBook::ReactionMultiplier(Enemy->ElementMark,School,Time,Enemy->bBoss):1.f;
  const FVector LunarTargetLocation=Enemy->GetActorLocation();
  const bool bLunarEligible=bReactionEligible&&CanUseCampaignElementMastery()
      &&!CastPosition.ContainsNaN()&&!LunarTargetLocation.ContainsNaN()
      &&CastPosition.Y<=-1800.f&&LunarTargetLocation.Y<=-1800.f
      &&!IsNearStartingSanctuary()&&!Enemy->ActorHasTag(DungeonTag);
  const int LunarRegion=MoonfallLivingSimulation::RegionFromWorldX(CastPosition.X);
  const int LunarTargetRegion=MoonfallLivingSimulation::RegionFromWorldX(LunarTargetLocation.X);
  const bool bLearnedLunarArcana=MoonfallLunarCombat::LearnedSchool(JourneyProgress,
      static_cast<uint32>(DefeatedDungeonBossMask),School,SchoolMasteryRank);
  const float LunarMultiplier=MoonfallLunarCombat::DirectMultiplier(
      LunarRegion,LunarTargetRegion,MoonfallLivingSimulation::Phase(Time,360.f),School,bLunarEligible)
      *MoonfallLunarCombat::LearnedMultiplier(LunarRegion,LunarTargetRegion,School,bLunarEligible,bLearnedLunarArcana)
      *MoonfallChampionLegacy::RelicDamage(LunarChampionWonMask,LunarChampionPaidMask,
          LunarRegion,LunarTargetRegion,School,bLunarEligible,
          Enemy->ActorHasTag(FName(TEXT("MoonfallLunarCorrupted"))));
  const float SpellDamage = (18.f + School * 5.f) * Multiplier * SpellPowerMultiplier * LunarMultiplier
    * WeaponDamageBonus * CounterMultiplier * MomentumBonus * HitComboMultiplier
    * (1.f + GetMasteryBonus()) * (1.f + GetVersatilityBonus()) * ((GetWorld() && GetWorld()->GetTimeSeconds() < RacePowerActiveUntil && (RaceId == 1 || RaceId == 9 || RaceId == 10)) ? 1.15f : 1.f)
    * MoonfallAttributes::CriticalMultiplier(bCriticalSpell,bCriticalSpell&&HasLegendaryPerk(0)) * MightMultiplier * TalentMagicMultiplier
     * (1.f + MoonfallAttributes::SpellBonusBps(GetPrimaryAttributes().Intellect)*0.0001f)
     * (1.f+SkillMasteryBonus(MoonfallSkillMastery::Skill::Arcane))
     * (1.f+ElementMasteryBonus(School)) * Attunement.Primary * MagicMoveset.Primary
     * MoonfallSpellBook::ResistanceMultiplier(School,MoonfallSkillMastery::TotalEchoPenetration(MoonfallSpellBook::ArcaneMasteryResistance(School,Enemy->ElementalResistanceBps(School),SchoolMasteryRank),EchoSignature.PenetrationBps,EvolutionEffects.Penetration)) * Reaction
     * (bAquaticSpellTarget?MoonfallAquatic::SpellAffinity(Enemy->AquaticProfileId,School):1.f);
  // Reject invalid damage before spending mana or consuming a hard-earned counter.
  if (!FMath::IsFinite(SpellDamage) || SpellDamage <= 0.f) return false;
  if(SplashPolicy.Cap>0&&!CastPosition.ContainsNaN()
      &&!Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
      &&!Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))){
   SplashCenter=Enemy->GetActorLocation();
   if(!SplashCenter.ContainsNaN()){
    SplashPrimary=Enemy;
    bSplashDungeon=Enemy->ActorHasTag(DungeonTag);
    SplashEncounterOwner=Enemy->GetOwner();
    SplashChamber=Enemy->DungeonChamberIndex;
    // Exclude critical, combo, counter and momentum bonuses from secondary hits.
    // The primary still uses the original full damage pipeline.
    // Apply the spell soft cap only once, after each secondary's resistance.
    SplashBase=(18.f+School*5.f)*Multiplier*SpellPowerMultiplier*WeaponDamageBonus
      *(1.f+MoonfallAttributes::SpellBonusBps(GetPrimaryAttributes().Intellect)*0.0001f);
    TArray<FOverlapResult> Overlaps;
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    Objects.AddObjectTypesToQuery(ECC_WorldStatic);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallSpellSplash),false,this);
    GetWorld()->OverlapMultiByObjectType(Overlaps,SplashCenter,FQuat::Identity,Objects,
        FCollisionShape::MakeSphere(SplashPolicy.Radius),Query);
    for(const auto& Overlap:Overlaps){
     auto* Extra=Cast<AMoonfallEnemy>(Overlap.GetActor());
     if(!ValidSplashTarget(Extra)||Extra==Enemy
         ||Extra->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
         ||Extra->ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))))continue;
     const FVector P=Extra->GetActorLocation();
     const double D=FVector::DistSquared(P,SplashCenter);
     if(P.ContainsNaN()||!FMath::IsFinite(D)||D>FMath::Square(SplashPolicy.Radius))continue;
     if(SplashContacts.ContainsByPredicate([Extra](const FSplashContact& C){return C.Target.Get()==Extra;}))continue;
     const FSplashContact Contact{TWeakObjectPtr<AMoonfallEnemy>(Extra),P,D,Extra->GetUniqueID()};
     const auto Before=[](const FSplashContact& A,const FSplashContact& B){
      return A.DistanceSquared<B.DistanceSquared||(A.DistanceSquared==B.DistanceSquared&&A.Id<B.Id);
     };
     if(SplashContacts.Num()<8)SplashContacts.Add(Contact);
     else if(Before(Contact,SplashContacts.Last()))SplashContacts.Last()=Contact;
     else continue;
     SplashContacts.Sort(Before);
    }
   }
  }
  const float HealthBeforeSpell = Enemy->Health;
  {
   const int32 SpellStyle=MoonfallOmniattack::SpellExecutionStyle(School,Enemy->bBoss);
   const bool bEligibleSpell=SpellStyle>0&&!Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
       &&!Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")));
   TGuardValue<TWeakObjectPtr<AMoonfallEnemy>> TargetGuard(ContextualFinisherTarget,TWeakObjectPtr<AMoonfallEnemy>(Enemy));
   TGuardValue<int32> StyleGuard(ContextualFinisherStyle,bEligibleSpell?SpellStyle:0);
   TGuardValue<int32> SchoolGuard(ContextualFinisherSchool,bEligibleSpell?School:INDEX_NONE);
   TGuardValue<bool> SecondaryGuard(bContextualFinisherSecondary,false);
   TGuardValue<int32> WeaponGuard(ContextualFinisherWeapon,static_cast<int32>(CastWeaponStyle));
   TGuardValue<int32> CodeGuard(ContextualFinisherWeaponCode,CastWeaponCode);
   TGuardValue<int64> InstanceGuard(ContextualFinisherWeaponInstance,CastWeaponInstance);
   if(School==2&&bReactionEligible)
    Enemy->TakeArcaneDispelDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));
   else
    Enemy->TakeSpellDamage(MoonfallAttributes::SpellHitDamage(SpellDamage,Multiplier));
  }
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
  // Damage callbacks may destroy the target or replace its resource state.
  const auto TargetUsable = [Enemy]() {
   return IsValid(Enemy) && !Enemy->IsActorBeingDestroyed() && FMath::IsFinite(Enemy->Health);
  };
  // A valid hostile cast is combat even if enemy defenses absorb all HP damage.
  // Combo stages, posture, and counter rewards still require real damage.
  CombatRecoveryEndsAt = FMath::Max(
       FMath::IsFinite(CombatRecoveryEndsAt) ? CombatRecoveryEndsAt : 0.f,
       Time + (FMath::IsFinite(CombatRecoverySeconds)
       ? FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f));
  const float ActualSpellDamage = TargetUsable()
      ? FMath::Clamp(HealthBeforeSpell - Enemy->Health, 0.f, HealthBeforeSpell) : 0.f;
  if (ActualSpellDamage > 0.f) {
   if(bAquaticSpellTarget&&TargetUsable()&&Enemy->Health>0.f){
    if(School==1)Enemy->ApplyAquaticFrost(Time);
    else if(School==4)Enemy->ApplyAquaticStorm(Time);
   }
   if(bReactionEligible&&TargetUsable()){
    RecordSageDiscovery(School,Reaction>1.f?static_cast<int32>(ReactionKind):0,ActualSpellDamage);
    if(CanUseCampaignElementMastery()&&FMath::IsFinite(Health)&&Health>0.f)
     MoonfallFirstlightTutorial::RecordSageEncounter(SageEncounterBits,Enemy->RaceId,
         Enemy->bBoss?2:Enemy->bElite?1:0,ActualSpellDamage,true);
   }
   if(bReactionEligible&&TargetUsable()&&Enemy->Health>0.f){
    if(Reaction>1.f&&ReactionKind!=MoonfallSpellBook::ReactionId::None&&FMath::IsFinite(Time+1.5f)){
     Enemy->LastElementReaction=ReactionKind;
     Enemy->LastElementReactionUntil=Time+1.5f;
    }
    MoonfallSpellBook::CommitElementMark(Enemy->ElementMark,School,Time,Enemy->bBoss);
   }
   if(bReactionEligible&&TargetUsable()&&Enemy->Health>0.f)
    MoonfallSpellBook::CommitDebuff(Enemy->ElementDebuffs,School,Time,!Enemy->bBoss&&!Enemy->bElite);
   if(HasAuthority()&&bReactionEligible&&TargetUsable()&&Enemy->Health>0.f&&!Enemy->bBoss&&!Enemy->bElite){
    if(Enemy->ElementPeriodicSource.Get()!=this)Enemy->ElementPeriodic={};
    if(School==1)Enemy->ElementDebuffs.ChillSlow=MoonfallSpellBook::CombinedFrostSlow(SchoolMasteryRank,EchoSignature.ExtraSlow,EvolutionEffects.Slow);
    MoonfallSpellBook::CommitCriticalFreeze(Enemy->ElementDebuffs,Time,CriticalEffect,true);
    Enemy->DelayElementalRecovery(Time,FMath::Min(0.65f,CriticalEffect.RecoverySeconds));
    if(MoonfallSpellBook::ApplyPeriodic(Enemy->ElementPeriodic,School,ActualSpellDamage*MoonfallSpellBook::PeriodicMasteryScale(School,SchoolMasteryRank)*CriticalEffect.PeriodicScale*Attunement.Periodic*MagicMoveset.Periodic*EchoSignature.Periodic*EvolutionEffects.Periodic,Time,true))
     Enemy->ElementPeriodicSource=this;
    if(Reaction>1.f&&ReactionKind!=MoonfallSpellBook::ReactionId::None){
     const auto Effect=MoonfallSpellBook::ApplyReactionEffect(ReactionKind,Enemy->ElementDebuffs,
         Enemy->ElementPeriodic,ActualSpellDamage,Time,true);
     // A deliberate Arcane strike following Nature's mark can bind a living foe.
     if(School==2&&ReactionKind==MoonfallSpellBook::ReactionId::WildGrowth
         &&MoonfallSpellBook::BloodBendingRace(Enemy->RaceId)
         &&MoonfallSpellBook::TryBloodBind(Enemy->ElementDebuffs,Time,true,
             MoonfallSpellBook::BloodBendingUnlocked(SchoolMasteryRank,GetElementMasteryRank(5),GetTotalDefeatedDungeonBosses()),
             ActualSpellDamage)){
      Enemy->LastElementReactionUntil=Time+1.5f;
     }
     const int32 Technique=MoonfallSpellBook::ActiveTechnique(PreparedTechnique,School,
         static_cast<int32>(ReactionKind),bTechniqueEarned,bDualCast,OtherTechnique);
     if(Technique!=0)MoonfallSpellBook::ApplySageTechnique(Technique,Enemy->ElementDebuffs,Time,true);
     if(Effect.PeriodicChanged)Enemy->ElementPeriodicSource=this;
     Enemy->DelayElementalRecovery(Time,Effect.RecoverySeconds);
    }
   }
   if(HealthBeforeSpell>0.f&&Enemy->Health<=0.f
      &&!Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
      &&!Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))){
    const auto Challenge=Enemy->bBoss?MoonfallSkillMastery::Challenge::Boss:Enemy->bElite?MoonfallSkillMastery::Challenge::Elite:MoonfallSkillMastery::Challenge::Standard;
    AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::SpellVictory,Challenge);
    AwardElementVictory(School,Challenge);
   }
   ConfirmedLeechDamage = ActualSpellDamage;
   if (FMath::IsFinite(ActualSpellDamage) && !Hit.ImpactPoint.ContainsNaN()) {
    ResolvedImpactPoint = Hit.ImpactPoint;
    ResolvedImpactOrigin = Origin;
    ResolvedImpactDamage = ActualSpellDamage;
    bResolvedCritical = bCriticalSpell;
    bResolvedKill = Enemy->Health <= 0.f;
    bResolvedSpellRiposte=bCounterReady;
    bResolvedSpellReaction=Reaction>1.f&&ReactionKind!=MoonfallSpellBook::ReactionId::None;
   }
   RecentCompanionAssistTarget=Enemy;RecentCompanionAssistHitAt=Time;
   HitComboStage = bComboAlive ? (IncomingStage >= 12 ? 1 : IncomingStage + 1) : 1;
   LastHitComboTarget = Enemy;
   LastSuccessfulHitAt = Time;
   ResolvedComboStage = HitComboStage;
   ApplyConfirmedHitFeedback(Time, ActualSpellDamage, Enemy->bBoss, Enemy->Health <= 0.f);
   // Milestones are earned only once per uninterrupted same-target chain.
   // Each fourth hit (4, 8, 12) adds bounded posture pressure, but no
   // area hit, free health, or repeated reward when the chain is capped.
   const bool bNewPostureMilestone = HitComboStage > IncomingStage
       && (HitComboStage == 4 || HitComboStage == 8 || HitComboStage == 12);
   if (bNewPostureMilestone && Enemy->Health > 0.f
       && FMath::IsFinite(HitComboFourthHitPosture) && HitComboFourthHitPosture > 0.f)
    Enemy->ApplyPostureDamage(FMath::Clamp(HitComboFourthHitPosture, 0.f, 30.f));
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
   if (TargetUsable() && bNewPostureMilestone && Enemy->Health > 0.f)
    Enemy->RegisterComboMilestone(HitComboStage);
   // A lethal hit may have already started finisher choreography in
   // TakeSpellDamage. Never interrupt that finisher with a basic combo montage.
   // Nonlethal hits use their authored slot, without requiring every slot.
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
   if (TargetUsable() && Enemy->Health > 0.f && !bReduceMotion && CastPresentationLive()
       && !ExecutionOwnsPresentation() && HitComboStage >= 1 && HitComboStage <= 12
       && ComboMontages.IsValidIndex(HitComboStage - 1) && GetMesh()) {
    if (UAnimInstance* Anim = GetMesh()->GetAnimInstance()) {
     // An idle animation instance can use the cast-specific asset after
     // the paid transaction; otherwise preserve existing combo behavior.
     if(!AuthoredCastMontage.IsValid()||Anim->IsAnyMontagePlaying()){
      if (UAnimMontage* Montage = ComboMontages[HitComboStage - 1].Get())
       Anim->Montage_Play(Montage, 1.f);
     }
    }
   }
  }
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
  if (TargetUsable() && ActualSpellDamage > 0.f && Enemy->Health > 0.f
      && FMath::IsFinite(OffensiveSpellPostureMultiplier) && OffensiveSpellPostureMultiplier > 0.f) {
   const float ExtraPosture = ActualSpellDamage * 0.25f * SchoolPostureWeights[School]
       * FMath::Clamp(OffensiveSpellPostureMultiplier, 0.f, 3.f);
   if (FMath::IsFinite(ExtraPosture) && ExtraPosture > 0.f)
    Enemy->ApplyPostureDamage(FMath::Min(ExtraPosture, 100.f));
  }
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
  if (bCounterReady && ActualSpellDamage > 0.f) {
   // A perfect-parry counter also pressures posture, making the next stance
   // break attainable without handing out free pressure on a miss or no-op.
   if (TargetUsable() && Enemy->Health > 0.f && FMath::IsFinite(ParryCounterPostureDamage)
       && ParryCounterPostureDamage > 0.f)
    Enemy->ApplyPostureDamage(FMath::Clamp(ParryCounterPostureDamage, 0.f, 100.f));
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
   ParryCounterUntil = -1.f;
  }
  } // Enemy-only effects and rewards.

 }
 Mana -= Costs[School] * Multiplier;
 LastCastTime[Hand] = Time;
 if (bDualCast) LastCastTime[1] = Time;
 // Secondary damage is resolved only after a paid, confirmed primary hit.
 // No extra combo, leech or cast notification. Each confirmed secondary defeat
 // earns one school mastery reward, independently of the primary target.
 if(ConfirmedLeechDamage>0.f&&FMath::IsFinite(SplashBase)&&SplashBase>0.f){
  int32 AppliedCount=0;
  for(const auto& Contact:SplashContacts){
   if(AppliedCount>=SplashPolicy.Cap)break;
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return true;
   if(GetWorld()->IsPaused()||bRespawnInProgress||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||bEquipmentCraftInProgress
       ||bTalentAllocationInProgress||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen
       ||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen
       ||bCharacterProfessionsPageOpen||bSpellBookOpen||bQuestLogOpen||bResidentContextOpen
       ||FocusedResident.IsValid()||GetActorLocation().ContainsNaN()
       ||!MoonfallOmniattack::ContactStillLocal(FVector::DistSquared(CastPosition,GetActorLocation())))break;
   auto* Extra=Contact.Target.Get();
   if(!ValidSplashTarget(Extra)||Extra==SplashPrimary.Get()
       ||Extra->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
       ||Extra->ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))))continue;
   const FVector P=Extra->GetActorLocation();
   if(P.ContainsNaN()||!MoonfallOmniattack::ContactStillLocal(FVector::DistSquared(P,Contact.Position))
       ||FVector::DistSquared(P,SplashCenter)>FMath::Square(SplashPolicy.Radius))continue;
   FCollisionQueryParams Sight(SCENE_QUERY_STAT(MoonfallSpellSplashSight),false,this);
   if(auto* Primary=SplashPrimary.Get())Sight.AddIgnoredActor(Primary);
   FHitResult Block;
   if(GetWorld()->LineTraceSingleByChannel(Block,SplashCenter,P,ECC_Visibility,Sight)
       &&Block.GetActor()!=Extra)continue;
   const float Damage=MoonfallAttributes::SpellHitDamage(SplashBase
       *MoonfallSpellBook::ResistanceMultiplier(School,Extra->ElementalResistanceBps(School)),Multiplier)
       *MoonfallSpellBook::SplashScale(School,AppliedCount)*MoonfallSpellBook::StormMasterySplash(School,SchoolMasteryRank)*CriticalEffect.SplashScale*Attunement.Splash*MagicMoveset.Splash*EchoSignature.Splash*EvolutionEffects.Splash;
   if(FMath::IsFinite(Damage)&&Damage>0.f){
    ++AppliedCount;
    const auto Challenge=Extra->bBoss?MoonfallSkillMastery::Challenge::Boss:
        Extra->bElite?MoonfallSkillMastery::Challenge::Elite:MoonfallSkillMastery::Challenge::Standard;
    {
     TGuardValue<TWeakObjectPtr<AMoonfallEnemy>> TargetGuard(ContextualFinisherTarget,Contact.Target);
     TGuardValue<int32> StyleGuard(ContextualFinisherStyle,MoonfallOmniattack::SpellExecutionStyle(School,Extra->bBoss));
     TGuardValue<int32> SchoolGuard(ContextualFinisherSchool,School);
     TGuardValue<bool> SecondaryGuard(bContextualFinisherSecondary,true);
     TGuardValue<int32> WeaponGuard(ContextualFinisherWeapon,static_cast<int32>(CastWeaponStyle));
     TGuardValue<int32> CodeGuard(ContextualFinisherWeaponCode,CastWeaponCode);
     TGuardValue<int64> InstanceGuard(ContextualFinisherWeaponInstance,CastWeaponInstance);
     Extra->TakeSpellDamage(Damage);
    }
    const auto* Defeated=Contact.Target.Get();
    if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
    if(IsValid(Defeated)&&FMath::IsFinite(Defeated->Health)&&Defeated->Health<=0.f)
     AwardElementVictory(School,Challenge);
   }
  }
 }
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
 if (School != 3) ApplyConfirmedLeech(ConfirmedLeechDamage);
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
 if (School == 3) {
  const float Before=Health;
  const bool bCombat=IsRecentlyInCombatForAmbientAI();
  Health = FMath::Min(MaxHealth, Health + 24.f * Multiplier * SpellPowerMultiplier*(1.f+ElementMasteryBonus(3))*MoonfallSpellBook::RestorationMasteryScale(GetElementMasteryRank(3))*Attunement.Healing*MagicMoveset.Healing*EchoSignature.Healing*EvolutionEffects.Healing);
  ResolvedHealing=FMath::IsFinite(Health)&&FMath::IsFinite(Before)?FMath::Max(0.f,Health-Before):0.f;
  AwardRestorationMastery(Health-Before,Time,bCombat);
  if(bCombat)RecordSageDiscovery(3,0,Health-Before);
  OnHealthChanged(Health, MaxHealth);
 }
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
 // Report the captured combo only after the spell resource transaction.
 if (ResolvedComboStage > 0) OnSuccessfulHitCombo(ResolvedComboStage, Hand == 0);
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
 // One native outcome per paid cast, not per splash or hand. Healing
 // uses actual restored health, while existing hostile Blueprint hooks stay.
 bool bPlayedSpellVariant=false;
 const auto ContactFeedbackLive=[&](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&CastWorld.IsValid()&&GetWorld()==CastWorld.Get()
      &&!GetWorld()->IsPaused()&&CastFeedbackEpoch==SpellFXEpoch
      &&FMath::IsFinite(Health)&&Health>0.f;
 };
 if(ContactFeedbackLive()){
  if(School==3&&ResolvedHealing>0.f)
   TryPlayPlayerSpellFeedback(School,GetActorLocation(),ResolvedHealing,Multiplier,bDualCast,false,false,false,false);
  else if(ResolvedImpactDamage>0.f)
   bPlayedSpellVariant=TryPlayPlayerSpellFeedback(School,ResolvedImpactPoint,ResolvedImpactDamage,Multiplier,
       bDualCast,bResolvedCritical,bResolvedSpellRiposte,bResolvedSpellReaction,bResolvedKill);
 }
 // Presentation is optional. Only a committed, confirmed hostile hit may
 // emit effects, and reduced motion suppresses both authored and fallback FX.
 if (ContactFeedbackLive() && !bPlayedSpellVariant && ResolvedImpactDamage > 0.f && !bReduceMotion
     && GetNetMode()!=NM_DedicatedServer && !ResolvedImpactPoint.ContainsNaN()
     && !ResolvedImpactOrigin.ContainsNaN()) {
  static const FColor SpellColors[6] = {FColor(245, 60, 39), FColor(65, 204, 245), FColor(168, 72, 236), FColor(72, 230, 130), FColor(245, 224, 64), FColor(76, 178, 68)};
  const FColor ImpactColor = SpellColors[School];
  if (!TryPlayAuthoredSpellImpact(School, ResolvedImpactPoint, Multiplier)
      && ContactFeedbackLive()
      && !bReduceMotion && GetNetMode()!=NM_DedicatedServer) {
   const auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr;
   const auto Profile=MoonfallImpactFeedback::SpellFXProfile(Settings?Settings->GetVisualEffectQuality():2);
   const float FXNow=GetWorld()->GetTimeSeconds();
   if(MoonfallImpactFeedback::AllowFallbackFX(FXNow,LastFallbackSpellFXAt,Profile)){
    LastFallbackSpellFXAt=FXNow;
    const float Size=24.f*FMath::Clamp(Multiplier,0.5f,2.f);
    DrawDebugSphere(GetWorld(),ResolvedImpactPoint,Size,Profile.Segments,ImpactColor,false,0.22f,0,Profile.Thickness);
    DrawDebugLine(GetWorld(),ResolvedImpactOrigin,ResolvedImpactPoint,ImpactColor,false,0.12f,0,Profile.Thickness*0.75f);
   }
  }
 }
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return true;
 // One optional animation for a paid cast, including dual casts. Never
 // replace active finisher/combo montages or animate a changed weapon.
 if(!bResolvedKill&&!bReduceMotion&&GetNetMode()!=NM_DedicatedServer
     &&CastPresentationLive()&&!ExecutionOwnsPresentation()
     &&FMath::IsFinite(Health)&&Health>0.f&&GetEquippedWeaponMoveset()==CastWeaponStyle
     &&!bOptionsOpen&&!bInventoryOpen&&!bAtlasOpen&&!bTalentWebOpen
     &&!bCharacterStatsOpen&&!bCharacterRacePageOpen&&!bCharacterRepPageOpen
     &&!bCharacterProfessionsPageOpen&&!bSpellBookOpen&&!bQuestLogOpen
     &&!bResidentContextOpen&&!FocusedResident.IsValid()&&GetMesh()){
  if(UAnimInstance* Anim=GetMesh()->GetAnimInstance()){
   if(!Anim->IsAnyMontagePlaying()){
    if(UAnimMontage* Montage=AuthoredCastMontage.Get())
     Anim->Montage_Play(Montage,1.f);
   }
  }
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
 // Impact effects get first use of the shared budget. A cast burst is
 // optional, once per committed cast, including Restoration and dual casts.
 if(AuthoredCastBurst.IsValid()&&!CastBurstSocket.IsNone()&&CastPresentationLive()
     &&GetEquipmentSlotCode(0)==CastWeaponCode&&GetEquippedWeaponMoveset()==CastWeaponStyle
     &&FMath::IsFinite(Health)&&Health>0.f&&!bOptionsOpen&&!bInventoryOpen
     &&!bAtlasOpen&&!bTalentWebOpen&&!bCharacterStatsOpen&&!bCharacterRacePageOpen
     &&!bCharacterRepPageOpen&&!bCharacterProfessionsPageOpen&&!bSpellBookOpen
     &&!bQuestLogOpen&&!bResidentContextOpen&&!FocusedResident.IsValid()
     &&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress
     &&GetMesh()&&GetMesh()->DoesSocketExist(CastBurstSocket)){
  TryPlayBoundedSpellFX(AuthoredCastBurst.Get(),GetMesh()->GetSocketLocation(CastBurstSocket),Multiplier);
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
 BugBreadcrumbs.Record(MoonfallDiagnostics::EEvent::SpellCast,FPlatformTime::Seconds());
 OnSpellCast(School, Hand == 0);
 if (bDualCast && IsValid(this) && !IsActorBeingDestroyed() && GetWorld())
  OnSpellCast(School, false);
 if (IsValid(this) && !IsActorBeingDestroyed() && GetWorld() && ResolvedImpactDamage > 0.f)
  OnSpellImpact(School, Hand == 0, ResolvedImpactPoint, ResolvedImpactDamage,
    bResolvedCritical, bResolvedKill);
 return true;
}
bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(int32 School, const FVector& Point, float Multiplier)
{
 // Visual-only: this function never changes mana, damage, or targeting.
 if (!bEnableAuthoredSpellVFX || bReduceMotion || IsActorBeingDestroyed()
     || !GetWorld() || GetNetMode()==NM_DedicatedServer || Point.ContainsNaN()
     || !FMath::IsFinite(Multiplier) || Multiplier<=0.f
     || School<0 || School>=6 || School==3 || !SpellImpactSystems.IsValidIndex(School)) return false;
 return TryPlayBoundedSpellFX(SpellImpactSystems[School].Get(),Point,Multiplier);
}
void AMoonfallHeroPawn::TryPlayCombatImpactSound(USoundBase* Sound,const FVector& Point,bool bImportant,float Now,
 float Volume,float Pitch,bool bExecution)
{
 // All native sword, spell, enemy and execution contacts share the budget.
 if(!IsValid(Sound)||Point.ContainsNaN()||!MoonfallAttackOutcome::ValidImpactAudio(Volume,Pitch))return;
 if(!GetWorld()||GetWorld()->IsPaused()||GetNetMode()==NM_DedicatedServer||IsActorBeingDestroyed())return;
 const float Lane=bExecution?ExecutionContactVolume:bImportant?ImportantContactVolume:AmbientContactVolume;
 Volume=MoonfallAttackOutcome::CombatGain(Volume,CombatImpactVolume,Lane);
 if(Volume<=0.f)return;
 const bool bHasMix=IsValid(EnemyImpactAttenuation.Get())&&IsValid(EnemyImpactConcurrency.Get());
 // Older finisher assets remain audible without newly configured banks.
 if(!bExecution&&!bHasMix)return;
 if(bExecution?!MoonfallAttackOutcome::MayPlayExecutionImpactSound(Now,LastEnemyImpactSoundAt)
     :!MoonfallAttackOutcome::MayPlayPrioritizedImpactSound(Now,LastEnemyImpactSoundAt,LastImportantEnemyImpactSoundAt,bImportant))return;
 if(Now<LastEnemyImpactSoundAt||Now<LastImportantEnemyImpactSoundAt)
  LastImportantEnemyImpactSoundAt=-100.f;
 LastEnemyImpactSoundAt=Now;
 if(bImportant)LastImportantEnemyImpactSoundAt=Now;
 USoundAttenuation* Attenuation=bHasMix?EnemyImpactAttenuation.Get():nullptr;
 if(bHasMix){
  if(bExecution&&IsValid(ExecutionImpactAttenuation.Get()))Attenuation=ExecutionImpactAttenuation.Get();
  else if(bImportant&&IsValid(ImportantImpactAttenuation.Get()))Attenuation=ImportantImpactAttenuation.Get();
 }
 UGameplayStatics::PlaySoundAtLocation(this,Sound,Point,FMath::Clamp(Volume,0.f,1.f),FMath::Clamp(Pitch,.5f,2.f),0.f,
     Attenuation,bHasMix?EnemyImpactConcurrency.Get():nullptr);
}

void AMoonfallHeroPawn::TryPlayEnemyContactFeedback(FName Outcome,const FVector& Point,bool bRelicContact,int32 RelicProfile,FName GuardFeedback)
{
 // All enemy audio and Niagara share this local viewer, never per-attacker pools.
 if(bPublishingEnemyContactFeedback||!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||GetWorld()->IsPaused()
     ||GetNetMode()==NM_DedicatedServer||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f
     ||bRespawnInProgress||bWorldProgressLoadInProgress
     ||Point.ContainsNaN()||GetActorLocation().ContainsNaN()
     ||FVector::DistSquared(GetActorLocation(),Point)>FMath::Square(2200.0))return;
 if(Outcome!=FName(TEXT("Hit"))&&Outcome!=FName(TEXT("Parry"))&&Outcome!=FName(TEXT("Dodge"))
     &&Outcome!=FName(TEXT("Cover"))&&Outcome!=FName(TEXT("Miss"))&&Outcome!=FName(TEXT("NoDamage"))
     &&Outcome!=FName(TEXT("Guard"))&&Outcome!=FName(TEXT("GuardBreak")))return;
 // A confirmed guard overrides only damage/no-damage presentation, never a parry or dodge.
 const bool bUseGuard=(Outcome==FName(TEXT("Hit"))||Outcome==FName(TEXT("NoDamage")))&&
     (GuardFeedback==FName(TEXT("Guard"))||GuardFeedback==FName(TEXT("GuardBreak")));
 const FName FallbackOutcome=bUseGuard?Outcome:NAME_None;
 if(bUseGuard)Outcome=GuardFeedback;
 TGuardValue<bool> FeedbackGuard(bPublishingEnemyContactFeedback,true);
 UWorld* const FeedbackWorld=GetWorld();
 const uint32 FeedbackEpoch=SpellFXEpoch;
 const uint32 ContactCombatEpoch=CombatLifecycleEpoch;
 const float Now=FeedbackWorld->GetTimeSeconds();
 const bool bImportant=Outcome==FName(TEXT("Hit"))||Outcome==FName(TEXT("Parry"))||Outcome==FName(TEXT("Dodge"))
     ||Outcome==FName(TEXT("Guard"))||Outcome==FName(TEXT("GuardBreak"));
 const bool bHit=Outcome==FName(TEXT("Hit"));
 const bool bDefended=Outcome==FName(TEXT("Parry"))||Outcome==FName(TEXT("Guard"))||Outcome==FName(TEXT("GuardBreak"));
 const bool bRelicAudio=MoonfallImpactFeedback::UseRelicContactAudio(bRelicContact,bHit,bDefended);
 const auto* Sound=EnemyImpactSounds.Find(Outcome);
 const FName RelicKey=bRelicAudio?FName(*(FString(TEXT("Relic."))+Outcome.ToString())):NAME_None;
 const char* ProfileName=MoonfallImpactFeedback::RelicProfileName(RelicProfile);
 const FName IndividualKey=bRelicAudio&&ProfileName[0]?FName(*(FString(TEXT("Relic."))+UTF8_TO_TCHAR(ProfileName)+TEXT(".")+Outcome.ToString())):NAME_None;
 bool bHasRelicVariant=false;
 if(bRelicAudio){
  if(const auto* Variant=EnemyImpactSounds.Find(RelicKey);Variant&&IsValid(Variant->Get())){
   Sound=Variant;
   bHasRelicVariant=true;
  }
  if(!IndividualKey.IsNone()){
   if(const auto* Variant=EnemyImpactSounds.Find(IndividualKey);Variant&&IsValid(Variant->Get())){
    Sound=Variant;
    bHasRelicVariant=true;
   }
  }
 }
 if((!Sound||!IsValid(Sound->Get()))&&bDefended&&FallbackOutcome==FName(TEXT("Hit")))
  Sound=EnemyImpactSounds.Find(FallbackOutcome);
 if(Sound&&IsValid(Sound->Get()))
  TryPlayCombatImpactSound(Sound->Get(),Point,bImportant,Now,1.f,
      MoonfallImpactFeedback::RelicFallbackPitch(bRelicContact,bHit,bDefended,bHasRelicVariant));
 if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=FeedbackWorld||!IsValid(FeedbackWorld)||FeedbackWorld->IsPaused()
     ||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f||bReduceMotion||!bEnableAuthoredSpellVFX
     ||FeedbackEpoch!=SpellFXEpoch||!IsCombatLifecycleCurrent(ContactCombatEpoch))return;
 const auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr;
 // The sound call may have moved the viewer. Recompute distance rather
 // than using the pre-audio location or consuming a distant particle slot.
 if(!MoonfallImpactFeedback::AllowEnemyImpactVisual(FVector::DistSquared(GetActorLocation(),Point),
      Settings?Settings->GetVisualEffectQuality():2,bImportant))return;
 const auto* Effect=EnemyImpactEffects.Find(Outcome);
 if(bRelicAudio){
  if(const auto* Variant=EnemyImpactEffects.Find(RelicKey);Variant&&IsValid(Variant->Get()))Effect=Variant;
  if(!IndividualKey.IsNone()){
   if(const auto* Variant=EnemyImpactEffects.Find(IndividualKey);Variant&&IsValid(Variant->Get()))Effect=Variant;
  }
 }
 if((!Effect||!IsValid(Effect->Get()))&&bDefended&&FallbackOutcome==FName(TEXT("Hit")))
  Effect=EnemyImpactEffects.Find(FallbackOutcome);
 if(Effect&&IsValid(Effect->Get()))
  TryPlayBoundedSpellFX(Effect->Get(),Point,MoonfallImpactFeedback::RelicContactScale(bRelicContact,
      Outcome==FName(TEXT("Hit")),Outcome==FName(TEXT("Parry"))||Outcome==FName(TEXT("Guard"))||Outcome==FName(TEXT("GuardBreak"))),!bImportant,
      MoonfallImpactFeedback::SafeImpactLifetime(bImportant?EnemyImpactLifetime:EnemyAmbientImpactLifetime,
       bImportant?MoonfallImpactFeedback::DefaultEnemyImpactLifetime:MoonfallImpactFeedback::DefaultAmbientImpactLifetime));
}

void AMoonfallHeroPawn::TryPlayPlayerMeleeFeedback(int32 Angle,const FVector& Point,float Damage,bool bCritical,bool bRiposte,bool bKill,bool bSecondary)
{
 const auto Cue=MoonfallImpactFeedback::MeleeCue(Damage,Angle,bCritical,bRiposte,bKill,bSecondary);
 if(Cue==MoonfallImpactFeedback::EMeleeCue::None||bPublishingEnemyContactFeedback||!IsValid(this)
     ||IsActorBeingDestroyed()||!GetWorld()||GetWorld()->IsPaused()||GetNetMode()==NM_DedicatedServer
     ||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f||Point.ContainsNaN()
     ||!MoonfallImpactFeedback::AllowEnemyImpactVisual(FVector::DistSquared(GetActorLocation(),Point),2,true))return;
 TGuardValue<bool> FeedbackGuard(bPublishingEnemyContactFeedback,true);
 UWorld* const FeedbackWorld=GetWorld();
 const uint32 FeedbackEpoch=SpellFXEpoch;
 const FName Key(UTF8_TO_TCHAR(MoonfallImpactFeedback::MeleeCueName(Cue)));
 const FName Fallback(TEXT("Hit"));
 const auto* Sound=PlayerMeleeImpactSounds.Find(Key);
 if(!Sound||!IsValid(Sound->Get()))Sound=PlayerMeleeImpactSounds.Find(Fallback);
 const auto Profile=MoonfallCombatSound::Weapon(static_cast<int>(GetEquippedWeaponMoveset()));
 bool bSpecific=false;
 if(bEnableCombatSoundIdentity&&Profile.Name[0]){
  const FString Style=UTF8_TO_TCHAR(Profile.Name);
  const FName Exact(*(Style+TEXT(".")+Key.ToString()));
  const FName Generic(*(Style+TEXT(".Hit")));
  const auto* Variant=WeaponSpecificImpactSounds.Find(Exact);
  if(!Variant||!IsValid(Variant->Get()))Variant=WeaponSpecificImpactSounds.Find(Generic);
  if(Variant&&IsValid(Variant->Get())){Sound=Variant;bSpecific=true;}
 }
 const float Gain=MoonfallAttackOutcome::CombatGain(1.f,WeaponContactVolume,bEnableCombatSoundIdentity?Profile.Gain:1.f);
 if(Sound)TryPlayCombatImpactSound(Sound->Get(),Point,true,FeedbackWorld->GetTimeSeconds(),Gain,
     bEnableCombatSoundIdentity&&!bSpecific?Profile.Pitch:1.f);
 if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=FeedbackWorld||!IsValid(FeedbackWorld)
     ||FeedbackWorld->IsPaused()||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f
     ||bReduceMotion||!bEnableAuthoredSpellVFX||FeedbackEpoch!=SpellFXEpoch
     ||!MoonfallImpactFeedback::AllowEnemyImpactVisual(FVector::DistSquared(GetActorLocation(),Point),2,true))return;
 const auto* Effect=PlayerMeleeImpactEffects.Find(Key);
 if(!Effect||!IsValid(Effect->Get()))Effect=PlayerMeleeImpactEffects.Find(Fallback);
 if(Effect&&IsValid(Effect->Get()))
  TryPlayBoundedSpellFX(Effect->Get(),Point,MoonfallImpactFeedback::MeleeCueScale(Cue),false,
      MoonfallImpactFeedback::SafeImpactLifetime(PlayerMeleeImpactLifetime,.75f));
}

bool AMoonfallHeroPawn::TryPlayPlayerSpellFeedback(int32 School,const FVector& Point,float Amount,float Multiplier,
 bool bDual,bool bCritical,bool bRiposte,bool bReaction,bool bKill)
{
 const auto Cue=MoonfallImpactFeedback::SpellCue(School,Amount,bDual,bCritical,bRiposte,bReaction,bKill);
 if(Cue==MoonfallImpactFeedback::ESpellCue::None||bPublishingEnemyContactFeedback||!IsValid(this)
     ||IsActorBeingDestroyed()||!GetWorld()||GetWorld()->IsPaused()||GetNetMode()==NM_DedicatedServer
     ||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f||Point.ContainsNaN()
     ||!FMath::IsFinite(Multiplier)||Multiplier<=0.f
     ||!MoonfallImpactFeedback::AllowEnemyImpactVisual(FVector::DistSquared(GetActorLocation(),Point),2,true))return false;
 TGuardValue<bool> FeedbackGuard(bPublishingEnemyContactFeedback,true);
 UWorld* const FeedbackWorld=GetWorld();
 const uint32 FeedbackEpoch=SpellFXEpoch;
 const FString Prefix=UTF8_TO_TCHAR(MoonfallImpactFeedback::SpellSchoolName(School));
 const FName Key(*(Prefix+TEXT(".")+UTF8_TO_TCHAR(MoonfallImpactFeedback::SpellCueName(Cue))));
 const FName Fallback(*(Prefix+(School==3?TEXT(".Heal"):TEXT(".Hit"))));
 const auto* Sound=PlayerSpellContactSounds.Find(Key);
 if(!Sound||!IsValid(Sound->Get()))Sound=PlayerSpellContactSounds.Find(Fallback);
 const bool bAuthoredExact=PlayerSpellContactSounds.Contains(Key)&&Sound&&IsValid(Sound->Get())&&Sound==PlayerSpellContactSounds.Find(Key);
 const auto Profile=MoonfallCombatSound::School(School);
 const float Gain=MoonfallAttackOutcome::CombatGain(1.f,SpellContactVolume,bEnableCombatSoundIdentity?Profile.Gain:1.f);
 if(Sound)TryPlayCombatImpactSound(Sound->Get(),Point,true,FeedbackWorld->GetTimeSeconds(),Gain,
     bEnableCombatSoundIdentity&&!bAuthoredExact?Profile.Pitch:1.f);
 if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=FeedbackWorld||!IsValid(FeedbackWorld)
     ||FeedbackWorld->IsPaused()||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f
     ||bReduceMotion||!bEnableAuthoredSpellVFX||FeedbackEpoch!=SpellFXEpoch
     ||!MoonfallImpactFeedback::AllowEnemyImpactVisual(FVector::DistSquared(GetActorLocation(),Point),2,true))return false;
 const auto* Effect=PlayerSpellContactEffects.Find(Key);
 if(!Effect||!IsValid(Effect->Get()))Effect=PlayerSpellContactEffects.Find(Fallback);
 return Effect&&IsValid(Effect->Get())&&TryPlayBoundedSpellFX(Effect->Get(),Point,
     FMath::Clamp(Multiplier,.5f,2.f)*MoonfallImpactFeedback::SpellCueScale(Cue));
}

bool AMoonfallHeroPawn::TryPlayBoundedSpellFX(UNiagaraSystem* System,const FVector& Point,float Multiplier,bool bAmbientContact,float LifetimeSeconds)
{
 if(!IsValid(System)||!bEnableAuthoredSpellVFX||bReduceMotion||IsActorBeingDestroyed()
     ||bClearingSpellFX||bSpawningSpellFX||!GetWorld()||GetWorld()->IsPaused()||GetNetMode()==NM_DedicatedServer||Point.ContainsNaN()
     ||!FMath::IsFinite(Multiplier)||Multiplier<=0.f)return false;
 TGuardValue<bool> SpawnGuard(bSpawningSpellFX,true);
 const uint32 SpawnEpoch=SpellFXEpoch;
 UWorld* const SpawnWorld=GetWorld();
 const float CleanupDelay=MoonfallImpactFeedback::SafeImpactLifetime(LifetimeSeconds);
 for(int32 I=ActiveSpellImpactFX.Num()-1;I>=0;--I){
  if(ActiveSpellImpactFX[I].Component.IsValid())continue;
  GetWorld()->GetTimerManager().ClearTimer(ActiveSpellImpactFX[I].Cleanup);
  ActiveSpellImpactFX.RemoveAtSwap(I);
 }
 // Keep the four-component upper bound; low quality reduces active effects.
 const auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr;
 const auto Profile=MoonfallImpactFeedback::SpellFXProfile(Settings?Settings->GetVisualEffectQuality():2);
 if (ActiveSpellImpactFX.Num()>=Profile.MaxActive) return false;
 int32 AmbientCount=0;
 for(const auto& Entry:ActiveSpellImpactFX)
  if(Entry.bAmbientContact)++AmbientCount;
 if(!MoonfallImpactFeedback::AllowSharedImpactFX(Profile,ActiveSpellImpactFX.Num(),AmbientCount,bAmbientContact))return false;
 UNiagaraComponent* FX=UNiagaraFunctionLibrary::SpawnSystemAtLocation(
     this,System,Point,FRotator::ZeroRotator,FVector(FMath::Clamp(Multiplier,0.5f,2.f)),
     true,true,ENCPoolMethod::None,true);
 if (!IsValid(FX)) return false;
 // Niagara activation can synchronously notify external code. Do not
 // retain a component or schedule a cleanup timer on a torn-down caster.
 if (!IsValid(this) || IsActorBeingDestroyed() || GetWorld()!=SpawnWorld || !IsValid(SpawnWorld)
     || SpawnWorld->IsPaused() || FX->GetWorld()!=SpawnWorld
     || bReduceMotion || !bEnableAuthoredSpellVFX || SpawnEpoch!=SpellFXEpoch) {
  FX->DestroyComponent();
  return false;
 }
 // Keep the cleanup handle next to its weak component. Finished effects
 // can be pruned without leaving orphaned timers until their deadline.
 FActiveSpellFX Entry;
 Entry.Component=FX;
 Entry.bAmbientContact=bAmbientContact;
 const TWeakObjectPtr<UNiagaraComponent> WeakFX(FX);
 SpawnWorld->GetTimerManager().SetTimer(Entry.Cleanup,FTimerDelegate::CreateLambda([WeakFX](){
  if (UNiagaraComponent* Component=WeakFX.Get()) Component->DestroyComponent();
 }),CleanupDelay,false);
 ActiveSpellImpactFX.Add(Entry);
 return true;
}
void AMoonfallHeroPawn::ClearActiveSpellFX(){
 if(bClearingSpellFX)return;
 TGuardValue<bool> ClearGuard(bClearingSpellFX,true);
 ++SpellFXEpoch;
 auto Pending=MoveTemp(ActiveSpellImpactFX);
 ActiveSpellImpactFX.Reset();
 // Cancel all timers before destroying components; Niagara can notify
 // external code synchronously during destruction.
 if(UWorld* World=GetWorld())
  for(auto& Entry:Pending)World->GetTimerManager().ClearTimer(Entry.Cleanup);
 for(auto& Entry:Pending)
  if(auto* Component=Entry.Component.Get())Component->DestroyComponent();
}
void AMoonfallHeroPawn::CastLeft()
{
 if (IsActorBeingDestroyed() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bTalentAllocationInProgress
     || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 if (bResolvingCombatAction) return;
 if (bTalentWebOpen) return;
 if (bOptionsOpen || bAtlasOpen) return;
 if (bInventoryOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 SwordBuffer.Clear(); // Explicit left-hand spell input overrides queued melee.
 TryCast(LeftSpell, 0, 1.f);
}
void AMoonfallHeroPawn::CastRight()
{
 if (IsActorBeingDestroyed() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bTalentAllocationInProgress
     || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 if (bResolvingCombatAction) return;
 if (bTalentWebOpen) return;
 if (bOptionsOpen || bAtlasOpen) return;
 if (bInventoryOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 SwordBuffer.Clear(); // Explicit right-hand spell input overrides queued melee.
 TryCast(RightSpell, 1, 1.f);
}
void AMoonfallHeroPawn::CastBoth()
{
 if (bOptionsOpen || bAtlasOpen) return;
 if (IsActorBeingDestroyed() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bTalentAllocationInProgress
     || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 if (bInventoryOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bTalentWebOpen) return;
 if (bResolvingCombatAction) return;
 // Cancel queued sword input even if this attempted dual cast cannot resolve.
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 SwordBuffer.Clear();
 if (LeftSpell != RightSpell || !GetWorld()) return;
 // TryCast alone validates the school, both cooldowns and combined mana.
 TryCast(LeftSpell, 0, 2.f);
}
// Right-hand input mirrors equipped-hand combat: the same click/trigger
// invokes weapon melee or the prepared right-hand spell. Explicit Z/X and
// shoulder spell shortcuts continue working regardless of this selection.
void AMoonfallHeroPawn::RightHandAction()
{
 if (IsActorBeingDestroyed() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bTalentAllocationInProgress
     || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 if (bResolvingCombatAction) return;

 // RT and primary-action input must not dispatch either attack path while
 // a menu, the Atlas, or NPC dialogue owns input. Keep this shared gate
 // even though TryCast/MeleeAttack also enforce their own safety checks.
 if (!GetWorld() || Health <= 0.f || !FMath::IsFinite(Health)
     || bOptionsOpen || bInventoryOpen || bAtlasOpen || bResidentContextOpen
     || FocusedResident.IsValid()) return;
 if (bTalentWebOpen) return;
 // Buffer one additional sword press only within the final 180ms of recovery.
 // Spells retain their existing immediate cast path and never queue a sword.
 if (!bRightHandSpellReadied && !bGuarding) {
  const float CombatNow = GetWorld()->GetTimeSeconds();
  // Do not replace an accepted defensive input with a sword press.
  if(DodgeBuffer.RetainForRecovery(CombatNow, FMath::Max(NextDodgeAt, DamageImmunityUntil))){SwordBuffer.Clear();return;}
  if (SwordBuffer.Queue(CombatNow, NextMeleeAttackAt)) {
   BufferedSwordWeaponInstance=WornRuneInstanceIds[0];
   BufferedSwordWeaponCode=GetEquipmentSlotCode(0);
   BufferedSwordWeaponStyle=static_cast<int32>(GetEquippedWeaponMoveset());
   return;
  }
 }
 SwordBuffer.Clear();
 if (bRightHandSpellReadied) CastRight();
 else MeleeAttack();
}

bool AMoonfallHeroPawn::ReadyRightHandSpell(int32 School)
{
 if (!GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bEquipmentCraftInProgress || bTalentWebOpen
     || bWorldProgressSaveInProgress || bResolvingCombatAction || FocusedResident.IsValid()) return false;
 // Equipping from a future spell/favorites panel is allowed while its
 // inventory UI is open; casting never leaks through the open menu.
 if (School < 0 || School >= 6 || Health <= 0.f || !FMath::IsFinite(Health)
     || bOptionsOpen || bAtlasOpen || bResidentContextOpen) return false;
 RightSpell = School;
 SageTechniques[1]=0;
 SwordBuffer.Clear();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 bRightHandSpellReadied = true;
 if (GConfig) {
  GConfig->SetBool(TEXT("Moonfall.Gameplay"), TEXT("RightHandSpellReadied"), true, GGameUserSettingsIni);
  GConfig->Flush(false, GGameUserSettingsIni);
 }
 TGuardValue<bool> LoadoutCallbackGuard(bResolvingCombatAction, true);
 OnRightHandLoadoutChanged(true, RightSpell);
 return true;
}

void AMoonfallHeroPawn::ReadyRightHandWeapon()
{
 if (!GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bEquipmentCraftInProgress || bTalentWebOpen
     || bWorldProgressSaveInProgress || bResolvingCombatAction || FocusedResident.IsValid()) return;
 if (Health <= 0.f || !FMath::IsFinite(Health) || bOptionsOpen
     || bAtlasOpen || bResidentContextOpen) return;
 // Changing the equipped hand must not inherit a queued old sword swing.
 SwordBuffer.Clear();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 bRightHandSpellReadied = false;
 if (GConfig) {
  GConfig->SetBool(TEXT("Moonfall.Gameplay"), TEXT("RightHandSpellReadied"), false, GGameUserSettingsIni);
  GConfig->Flush(false, GGameUserSettingsIni);
 }
 TGuardValue<bool> LoadoutCallbackGuard(bResolvingCombatAction, true);
 OnRightHandLoadoutChanged(false, RightSpell);
}

// P opens directly from gameplay or any inventory page. Repeating P closes
// the entire overlay so the user returns to play. No movement key is reused.
void AMoonfallHeroPawn::ToggleSpellBookShortcut()
{
 if(HandleMasterMenuShortcut(MoonfallMasterMenu::Abilities))return;
 bRunePanelOpen=false;
 if (bTalentWebOpen) return;
 // The Atlas owns map input. A P press must not silently close the map
 // through ToggleInventory() and open an unrelated modal behind it.
 if (bOptionsOpen || bAtlasOpen || bResidentContextOpen
     || FocusedResident.IsValid() || Health <= 0.f
     || !FMath::IsFinite(Health)) return;
 if (!bInventoryOpen) {
  // Reuse the safe modal entry path: stop movement, guard and sprint, and
  // give the mouse cursor to the inventory before showing the spell book.
  ToggleInventory();
  if (bInventoryOpen) ToggleSpellBook();
  return;
 }
 if (bSpellBookOpen) {
  ToggleInventory(); // Also clears the spell-book state and frees the cursor.
  return;
 }
 ToggleSpellBook();
}

// The grimoire is still an inventory page for the B/Select and mouse tabs.
unsigned AMoonfallHeroPawn::GetLearnedSageMask() const{
 unsigned Mask=0;for(int Id=1;Id<=6;++Id)if(HasSageTechnique(Id))Mask|=1u<<(Id-1);
 return Mask;
}
void AMoonfallHeroPawn::ToggleSpellBook()
{
 if (bTalentWebOpen) return;
 if (!bInventoryOpen || bOptionsOpen || bAtlasOpen || bResidentContextOpen
     || Health <= 0.f || !FMath::IsFinite(Health)) return;
 bSpellBookOpen = !bSpellBookOpen;
 if (bSpellBookOpen) {
  bCharacterStatsOpen = false;
  SpellBookSelection = MoonfallSpellBook::NormalizeLearnedEntry(SpellBookSelection,GetLearnedSageMask());
  RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::OpenSpellbook);
 }
 bInventoryScrollbarDragging = false;
}

bool AMoonfallHeroPawn::EquipSpellBookSelection(bool bLeftHand)
{
 if (!GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bEquipmentCraftInProgress || bTalentWebOpen
     || bWorldProgressSaveInProgress || bResolvingCombatAction || FocusedResident.IsValid()) return false;
 if (!bInventoryOpen || !bSpellBookOpen || bCharacterStatsOpen || bOptionsOpen
     || bAtlasOpen || bResidentContextOpen || Health <= 0.f
     || !FMath::IsFinite(Health)
     || (!MoonfallSpellBook::IsValid(SpellBookSelection)&&!MoonfallSpellBook::IsSageEntry(SpellBookSelection))) return false;
 if(MoonfallSpellBook::IsSageEntry(SpellBookSelection)){
  const int32 Id=MoonfallSpellBook::SageTechniqueId(SpellBookSelection);
  if(!HasSageTechnique(Id))return false;
  const int32 School=MoonfallSpellBook::TechniqueSchool(Id);
  if(bLeftHand){
   SwordBuffer.Clear();
   DodgeBuffer.Clear();
   BufferedDodgeDirection = FVector::ZeroVector;
   LeftSpell=School;SageTechniques[0]=Id;return true;
  }
  if(!ReadyRightHandSpell(School))return false;
  if(!IsValid(this)||IsActorBeingDestroyed()||RightSpell!=School||!bRightHandSpellReadied)return false;
  SageTechniques[1]=Id;return true;
 }
 if (bLeftHand) {
  SwordBuffer.Clear();
  DodgeBuffer.Clear();
  BufferedDodgeDirection = FVector::ZeroVector;
  SageTechniques[0]=0;
  LeftSpell = SpellBookSelection;
  // Already persisted in the existing world-save format; normal autosave
  // handles the change. No spell can be cast while this panel is visible.
  return true;
 }
 return ReadyRightHandSpell(SpellBookSelection);
}

MoonfallSpellBook::FCastState AMoonfallHeroPawn::GetSpellBookCastState(
 int32 School, bool bLeftHand) const
{
 if (!GetWorld())
  return {MoonfallSpellBook::EReadiness::Invalid,0.f,0.f};
 return MoonfallSpellBook::Evaluate(School,Mana,MaxMana,Health,MaxHealth,
     SpellPowerMultiplier,GetWorld()->GetTimeSeconds(),
     LastCastTime[bLeftHand ? 0 : 1],GetHasteBonus());
}

bool AMoonfallHeroPawn::HandleSpellBookPointer()
{
 if (!bInventoryOpen || bCharacterStatsOpen || bOptionsOpen || bAtlasOpen
     || bResidentContextOpen || Health <= 0.f) return false;
 APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) return false;
 int32 W = 0, H = 0;
 float X = 0.f, Y = 0.f;
 PC->GetViewportSize(W,H);
 if (W <= 0 || H <= 0 || !PC->GetMousePosition(X,Y)
     || !FMath::IsFinite(X) || !FMath::IsFinite(Y)) return false;
 const auto Rect = MoonfallSpellBook::Layout(static_cast<float>(W), static_cast<float>(H), bSpellBookOpen);
 if(bSpellBookOpen)SpellBookSelection=MoonfallSpellBook::NormalizeLearnedEntry(SpellBookSelection,GetLearnedSageMask());
 const bool bSagePage=MoonfallSpellBook::IsSageEntry(SpellBookSelection);
 const int Hit = MoonfallSpellBook::Hit(Rect,X,Y,bSpellBookOpen,bSagePage);
 if (Hit == MoonfallSpellBook::None) return false;
 if (Hit == MoonfallSpellBook::Tab) ToggleSpellBook();
 else if (Hit == MoonfallSpellBook::Close) ToggleSpellBook();
 else if (Hit == MoonfallSpellBook::SagePage){
  const int First=MoonfallSpellBook::LearnedSageAt(0,GetLearnedSageMask());
  if(bSagePage)SpellBookSelection=0;
  else if(First>0)SpellBookSelection=First+5;
 }
 else if (Hit == MoonfallSpellBook::EquipLeft) EquipSpellBookSelection(true);
 else if (Hit == MoonfallSpellBook::EquipRight) EquipSpellBookSelection(false);
 else if (bSagePage&&Hit>=MoonfallSpellBook::SageRowActionBase&&Hit<MoonfallSpellBook::SageRowActionBase+6)
 {
  const int Id=MoonfallSpellBook::LearnedSageAt(Hit-MoonfallSpellBook::SageRowActionBase,GetLearnedSageMask());
  if(Id>0)SpellBookSelection=Id+5;
 }
 else if (MoonfallSpellBook::IsValid(Hit)) SpellBookSelection = Hit;
 return true;
}

// Equip from the existing inventory favorites strip, not a gameplay hotkey.
// 0 is the equipped weapon (or unarmed); 1..6 are the existing spell schools.
bool AMoonfallHeroPawn::EquipRightHandFavorite(int32 FavoriteIndex)
{
 if (!GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bEquipmentCraftInProgress || bTalentWebOpen
     || bWorldProgressSaveInProgress || bResolvingCombatAction || FocusedResident.IsValid()) return false;
 if (!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen || bOptionsOpen || bAtlasOpen
     || bResidentContextOpen || Health <= 0.f || !FMath::IsFinite(Health)
     || FavoriteIndex < 0 || FavoriteIndex > 6) return false;
 if (FavoriteIndex == 0) {
  ReadyRightHandWeapon();
  return true;
 }
 return ReadyRightHandSpell(FavoriteIndex - 1);
}

int32 AMoonfallHeroPawn::HitTestRightHandFavorite() const
{
 if (!bInventoryOpen || bCharacterStatsOpen || bOptionsOpen || bAtlasOpen
     || Health <= 0.f) return INDEX_NONE;
 const APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor) return INDEX_NONE;
 int32 Width = 0, Height = 0;
 float MouseX = 0.f, MouseY = 0.f;
 PC->GetViewportSize(Width, Height);
 if (Width <= 0 || Height <= 0 || !PC->GetMousePosition(MouseX, MouseY)
     || !FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY)) return INDEX_NONE;
 // Keep these coordinates identical to the seven-button inventory HUD.
 const auto BagViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=BagViewport.ToLogical(MouseX);MouseY=BagViewport.ToLogical(MouseY);
 const float PanelWidth = FMath::Min(720.f,
     FMath::Max(280.f, FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)));
 const float PanelHeight = FMath::Min(860.f,
     FMath::Max(280.f, BagViewport.Height - 24.f));
 const float Left = BagViewport.Width - PanelWidth - 12.f;
 const float Top = (BagViewport.Height - PanelHeight) * 0.5f;
 const float StripX = Left + 18.f;
 const float StripY = Top + 119.f;
 const float SlotWidth = (PanelWidth - 36.f) / 7.f;
 if (MouseX < StripX || MouseX >= StripX + 7.f * SlotWidth
     || MouseY < StripY || MouseY >= StripY + 22.f) return INDEX_NONE;
 return FMath::Clamp(FMath::FloorToInt((MouseX - StripX) / SlotWidth), 0, 6);
}

// One reset path for missed and fully absorbed sword swings.
void AMoonfallHeroPawn::ResetMeleeHitCombo()
{
 HitComboStage = 0;
 LastHitComboTarget.Reset();
 LastSuccessfulHitAt = -100.f;
}

// Native UE5 melee, independent from spell casting. One bounded visibility
// sweep stops at cover and cannot damage enemies behind an intervening wall.
// No animation asset is required; the Blueprint event can add authored trails.
// Residents use the same first-obstruction sweep, but never receive enemy
 // XP, loot, combo, riposte or skill-mastery rewards. A lethal hit commits
 // morality first; failed saves leave the resident alive at prior health.
// Stable resident IDs share the bounded, already serialized morality ledger.
int32 AMoonfallHeroPawn::GetResidentDialogueOutcome(FName ResidentId) const {
 if(!IsCompanionPartyRestoreReady()||ResidentId.IsNone()||!SupportsResidentContract(ResidentId))return INDEX_NONE;
 const FString Id=ResidentId.ToString();
 if(Id.Len()>87)return INDEX_NONE;
 const FName Key(*FString::Printf(TEXT("Dialogue.%s"),*Id),FNAME_Find);
 const int32* Choice=Key.IsNone()?nullptr:ResolvedMoralityChoices.Find(Key);
 return Choice?*Choice:INDEX_NONE;
}
bool AMoonfallHeroPawn::HasResidentContractMemory(FName ResidentId) const {
 if(!IsCompanionPartyRestoreReady()||ResidentId.IsNone()||!SupportsResidentContract(ResidentId))return false;
 const FString Id=ResidentId.ToString();
 if(Id.Len()>87)return false;
 const FName Key(*FString::Printf(TEXT("Contract.%s"),*Id),FNAME_Find);
 const int32* Choice=Key.IsNone()?nullptr:ResolvedMoralityChoices.Find(Key);
 return Choice&&*Choice==static_cast<int32>(MoonfallWorldPolicy::MoralityChoice::HelpResident)
      &&GetResidentQuestState(ResidentId)==2;
}
bool AMoonfallHeroPawn::IsResidentDeathRecorded(const AMoonfallWorldNPC* Resident) const {
 if(!IsCompanionPartyRestoreReady()||!IsValid(Resident)||Resident->GetWorld()!=GetWorld()
    ||Resident->bAmbientVisitor||Resident->ResidentId.IsNone()||Resident->IsProtectedResident())return false;
 const FString Id=Resident->ResidentId.ToString();
 if(Id.Len()>82)return false; // "ResidentDeath." + ID <= existing 96-character key cap.
 const FName Key(*FString::Printf(TEXT("ResidentDeath.%s"),*Id),FNAME_Find);
 const int32* Choice=Key.IsNone()?nullptr:ResolvedMoralityChoices.Find(Key);
 return Choice&&*Choice==static_cast<int32>(MoonfallWorldPolicy::MoralityChoice::Cruelty);
}
float AMoonfallHeroPawn::CommitResidentCombatDamage(AMoonfallWorldNPC* Resident,float Damage,bool& bLethal) {
 bLethal=false;
 if(!HasAuthority()||!IsValid(Resident)||Resident->GetWorld()!=GetWorld()
    ||Resident->IsActorBeingDestroyed()||Resident->bResidentDefeated
    ||Resident->IsProtectedResident()||IsResidentDeathRecorded(Resident)||!bWorldProgressInitialized
    ||bPersistentSaveWritesBlocked) {
  return 0.f;
 }
 const float Before=Resident->ResidentCombatHealth;
 const float After=MoonfallWorldPolicy::ResidentHealthAfterStrike(Before,Damage,false);
 if(!FMath::IsFinite(Before)||!FMath::IsFinite(After)||After>=Before){
  return 0.f;
 }
 const bool bWouldKill=After<=0.f;
 const bool bCaravanLoot=Resident->bAmbientVisitor&&Resident->bSupplyCaravan&&Resident->ResidentId.IsNone();
 const bool bFirstCaravanAttack=bCaravanLoot&&!Resident->bCaravanRaided;
 FMoonfallWorldLootRecord CaravanDrop;
 bool bCaravanDropSaved=false;
 if(bWouldKill||bFirstCaravanAttack){
  if(bWorldProgressSaveInProgress||bWorldProgressLoadInProgress||bMerchantSaleInProgress
     ||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress)return 0.f;
  TGuardValue<bool> TransactionGuard(bMerchantSaleInProgress,true);
  // Transient visitors have no stable identity; never persist their deaths.
  FName DeathKey=NAME_None;
  if(bWouldKill&&!Resident->bAmbientVisitor&&!Resident->ResidentId.IsNone()){
   const FString Id=Resident->ResidentId.ToString();
   if(Id.Len()>82||ResolvedMoralityChoices.Num()>=1024){
    return 0.f;
   }
   DeathKey=FName(*FString::Printf(TEXT("ResidentDeath.%s"),*Id));
   if(ResolvedMoralityChoices.Contains(DeathKey)){return 0.f;}
   ResolvedMoralityChoices.Add(DeathKey,static_cast<int32>(MoonfallWorldPolicy::MoralityChoice::Cruelty));
  }
  const int32 PreviousAlignment=MoralityAlignment;
  if(bWouldKill)MoralityAlignment=MoonfallWorldPolicy::AlignmentAfterResidentKill(
      PreviousAlignment,true,false,false,25);
  // Initiating a raid is evil even if the trader escapes. Charge once per
  // caravan, and only after a confirmed hit can be committed to the save.
  if(bFirstCaravanAttack)MoralityAlignment=MoonfallWorldPolicy::AlignmentAfterDeed(MoralityAlignment,-10,true);
  const int64 PreviousWallet=WalletCopper;
  const int32 PreviousDrops=PendingWorldLoot.Num();
  if(bWouldKill&&bCaravanLoot){
   // A small coin reward and one normal equipment roll, never an enemy XP
   // or elite/boss reward. Reserve the cargo in the same save as morality.
   WalletCopper+=MoonfallMoney::BoundedRewardCredit(200,WalletCopper);
   const FVector DropLocation=Resident->GetActorLocation()+FVector(0,0,45.f);
   const FName LevelId(*UGameplayStatics::GetCurrentLevelName(this,true));
   if(PreviousDrops<512&&!LevelId.IsNone()&&!DropLocation.ContainsNaN()&&DropLocation.SizeSquared()<1.0e14f){
    const int32 OldAffix=LastLootAffix,OldSlot=LastLootSlot,OldRarity=LastLootRarity,
       OldTier=LastLootTier,OldUpgrade=LastLootUpgrade;
    const int32 Code=RollEquipmentCode(false,false);
    // Last-loot presentation is updated only by actual collection.
    LastLootAffix=OldAffix;LastLootSlot=OldSlot;LastLootRarity=OldRarity;
    LastLootTier=OldTier;LastLootUpgrade=OldUpgrade;
    const FGuid DropId=FGuid::NewGuid();
    if(ValidMoonfallItemCode(Code)&&DropId.IsValid()
       &&!PendingWorldLoot.ContainsByPredicate([&](const FMoonfallWorldLootRecord& R){return R.DropId==DropId;})){
     CaravanDrop.DropId=DropId;CaravanDrop.ItemCode=Code;CaravanDrop.LevelId=LevelId;CaravanDrop.Location=DropLocation;
     PendingWorldLoot.Add(CaravanDrop);
     bCaravanDropSaved=true;
    }
   }
  }
  if(!SaveWorldProgress()){
   MoralityAlignment=PreviousAlignment;
   WalletCopper=PreviousWallet;
   PendingWorldLoot.SetNum(PreviousDrops);
   if(!DeathKey.IsNone())ResolvedMoralityChoices.Remove(DeathKey);
   return 0.f;
  }
  if(bWouldKill)Resident->bResidentDefeated=true;
 }
 bLethal=bWouldKill;
 Resident->ResidentCombatHealth=After;
 const float Applied=Before-After;
 if(bFirstCaravanAttack){
  if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
   Mode->NotifySupplyCaravanHit(this,Resident);
  // A transient trader may already have lost its director slot. Still
  // remember the committed raid for this actor, avoiding repeat evil credit.
  Resident->bCaravanRaided=true;
 }
 if(bWouldKill){
  if(auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
   Mode->PublishResidentKillWitnesses(this,Resident);
  Resident->SetActorEnableCollision(false);
  Resident->SetActorHiddenInGame(true);
  Resident->Destroy();
  // The durable record survives failed actor spawning and reloads. Do not
  // grant a second item directly or use the temporary enemy-drop fallback.
  if(bCaravanDropSaved&&IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld()
     &&FName(*UGameplayStatics::GetCurrentLevelName(this,true))==CaravanDrop.LevelId
     &&PendingWorldLoot.ContainsByPredicate([&](const FMoonfallWorldLootRecord& R){return R.DropId==CaravanDrop.DropId;})){
   FActorSpawnParameters Params;
   Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
   if(auto* Loot=GetWorld()->SpawnActor<AMoonfallGroundLoot>(
      AMoonfallGroundLoot::StaticClass(),CaravanDrop.Location,FRotator::ZeroRotator,Params)){
    if(IsValid(Loot)&&!Loot->IsActorBeingDestroyed()){
     Loot->SetPersistentDropId(CaravanDrop.DropId);
     if(Loot->GetPersistentDropId()!=CaravanDrop.DropId){Loot->Destroy();}
     else{
      Loot->InitializeLoot(CaravanDrop.ItemCode);
      if(IsValid(Loot)&&!Loot->IsActorBeingDestroyed()&&Loot->GetItemCode()!=CaravanDrop.ItemCode)Loot->Destroy();
     }
    }
   }
  }
 }
 return Applied;
}

void AMoonfallHeroPawn::ResolveResidentMeleeHit(AMoonfallWorldNPC* Resident,float DamageScale,const FVector& ImpactPoint) {
 ResetMeleeHitCombo();
 const int32 Angle=CurrentSwordAngle;
 const float Tier=static_cast<float>(GetValidatedEquippedTier(0));
 const float Damage=(18.f+Tier*1.15f)*DamageScale;
 bool bLethal=false;
 const FVector ConfirmedPoint=ImpactPoint;
 const TWeakObjectPtr<UWorld> ContactWorld=GetWorld();
 const uint32 ContactEpoch=SpellFXEpoch;
 const float Applied=CommitResidentCombatDamage(Resident,Damage,bLethal);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 OnMeleeSwing(Angle,Applied>0.f);
 if(Applied>0.f&&IsValid(this)&&!IsActorBeingDestroyed()&&!ConfirmedPoint.ContainsNaN()){
  OnMeleeImpact(Angle,ConfirmedPoint,Applied,false,bLethal);
  if(IsValid(this)&&!IsActorBeingDestroyed()&&ContactWorld.IsValid()&&GetWorld()==ContactWorld.Get()
      &&ContactEpoch==SpellFXEpoch)
   TryPlayPlayerMeleeFeedback(Angle,ConfirmedPoint,Applied,false,false,bLethal,false);
 }
}

namespace {
// Each extra arc stops at its first visibility obstruction, even if that
// obstruction is a protected resident. Only hostile enemy actors can cleave.
struct FSwordCleaveContact {
 TWeakObjectPtr<AMoonfallEnemy> Target;
 FVector CapturedPosition=FVector::ZeroVector;
 FHitResult Hit;
};
bool TraceSwordCleave(UWorld* World,const FVector& Start,
    const FVector& Facing,float Reach,float Radius,float Yaw,const FCollisionQueryParams& Params,
    FSwordCleaveContact& Out) {
 if(!World||Yaw==0.f)return false;
 const FVector SideEnd=Start+Facing.RotateAngleAxis(Yaw,FVector::UpVector)*Reach;
 if(!World->SweepSingleByChannel(Out.Hit,Start,SideEnd,FQuat::Identity,ECC_Visibility,
     FCollisionShape::MakeSphere(Radius),Params))return false;
 auto* Extra=Cast<AMoonfallEnemy>(Out.Hit.GetActor());
 if(!IsValid(Extra)||Extra->IsActorBeingDestroyed()||Extra->GetWorld()!=World
     ||!Extra->HasLiveEncounterParent()||!FMath::IsFinite(Extra->Health)||Extra->Health<=0.f)return false;
 Out.CapturedPosition=Extra->GetActorLocation();
 if(Out.CapturedPosition.ContainsNaN())return false;
 Out.Target=Extra;
 return true;
}
}

EMoonfallShieldStyle AMoonfallHeroPawn::GetEquippedShieldStyle() const
{
 constexpr int32 Slot=static_cast<int32>(MoonfallEquipmentLayout::EFullSlot::OffHand);
 if(Slot>=MoonfallEquipmentLayout::ActiveSlotCount)return EMoonfallShieldStyle::None;
 const int32 Code=GetEquipmentSlotCode(Slot);
 if(Code<=0)return EMoonfallShieldStyle::None;
 const auto* Style=ShieldStyles.Find(Code);
 if(Style)return static_cast<uint8>(*Style)<=4u?*Style:EMoonfallShieldStyle::None;
 if(ShieldProgressionStyles.Num()>64)return EMoonfallShieldStyle::None;
 MoonfallOmniattack::FShieldStyleChoice Choice;
 for(const auto& Binding:ShieldProgressionStyles){
  if(MatchesEquipmentVisualCode(Slot,Binding.FirstItemCode,Binding.LastItemCode,Code))
   Choice.Offer(static_cast<int32>(Binding.Style));
  if(Choice.Conflicted)break;
 }
 return static_cast<EMoonfallShieldStyle>(Choice.Resolve());
}

float AMoonfallHeroPawn::GetEquippedShieldProtection() const
{
 const auto Style=GetEquippedShieldStyle();
 if(Style==EMoonfallShieldStyle::None||!MoonfallOmniattack::ShieldCompatibleWeapon(static_cast<int32>(GetEquippedWeaponMoveset())))return 0.f;
 return MoonfallOmniattack::ShieldMitigation(static_cast<int32>(Style),
     GetValidatedEquippedTier(static_cast<int32>(MoonfallEquipmentLayout::EFullSlot::OffHand)));
}

EMoonfallWeaponMoveset AMoonfallHeroPawn::GetEquippedWeaponMoveset() const
{
 return GetWeaponMovesetForCode(GetEquipmentSlotCode(0));
}
EMoonfallWeaponMoveset AMoonfallHeroPawn::GetWeaponMovesetForCode(int32 Code) const
{
 int32 Trait=0,Rarity=0,Tier=0;
 if(!DecodeEquippedItem(Code,0,Trait,Rarity,Tier))return EMoonfallWeaponMoveset::BalancedSword;
 const auto* Style=WeaponMovesets.Find(Code);
 if(Style){
  if(static_cast<uint8>(*Style)>=MoonfallOmniattack::WeaponStyleCount)return EMoonfallWeaponMoveset::BalancedSword;
  return *Style;
 }
 // Refuse oversized authored lists rather than silently ignoring overlaps.
 if(WeaponProgressionMovesets.Num()>64)return EMoonfallWeaponMoveset::BalancedSword;
 MoonfallOmniattack::FWeaponStyleChoice Choice;
 for(const auto& Binding:WeaponProgressionMovesets){
  if(MatchesEquipmentVisualCode(0,Binding.FirstItemCode,Binding.LastItemCode,Code))
   Choice.Offer(static_cast<int32>(Binding.Moveset));
  if(Choice.Conflicted)break;
 }
 if(Choice.Conflicted)return EMoonfallWeaponMoveset::BalancedSword;
 if(Choice.Selected>=0)return static_cast<EMoonfallWeaponMoveset>(Choice.Resolve());
 return static_cast<EMoonfallWeaponMoveset>(MoonfallOmniattack::NativeWeaponStyle(Trait,Rarity,Tier));
}

FString AMoonfallHeroPawn::GetWeaponItemLabel(int32 Code) const{
 return FString(UTF8_TO_TCHAR(MoonfallOmniattack::WeaponStyle(static_cast<int32>(GetWeaponMovesetForCode(Code))).Name));
}
bool AMoonfallHeroPawn::IsSwordFlowForEquippedWeapon() const
{
 return LastSwingWeaponCode==GetEquipmentSlotCode(0)
     &&LastSwingWeaponInstance==WornRuneInstanceIds[0]
     &&LastSwingWeaponStyle==static_cast<int32>(GetEquippedWeaponMoveset());
}

void AMoonfallHeroPawn::MeleeAttack()
{
 if (!HasAuthority() || !GetWorld() || GetWorld()->IsPaused() || IsActorBeingDestroyed()
     || bRespawnInProgress || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bTalentAllocationInProgress) return;
 if (bResolvingCombatAction) return;
 TGuardValue<bool> CombatActionGuard(bResolvingCombatAction, true);

 if (!GetWorld() || Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen
     || bResidentContextOpen || FocusedResident.IsValid() || bGuarding
     || !FMath::IsFinite(Health) || !FMath::IsFinite(Stamina)
     || !FMath::IsFinite(MaxStamina) || MaxStamina <= 0.f
     || !FMath::IsFinite(MeleeStaminaCost) || MeleeStaminaCost < 0.f
     || !FMath::IsFinite(MeleeAttackCooldown) || MeleeAttackCooldown <= 0.f
     || !FMath::IsFinite(MeleeAttackRange) || MeleeAttackRange <= 0.f) return;
 if (bTalentWebOpen) return;
 if (bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(NextMeleeAttackAt)
     || Now < NextMeleeAttackAt) return;
 if(DodgeBuffer.RetainForRecovery(Now, FMath::Max(NextDodgeAt, DamageImmunityUntil)))return; // Direct melee honors the same defense priority.
 const float Cost = FMath::Clamp(MeleeStaminaCost, 0.f, 50.f);
 if (Stamina < Cost) return;
 const FVector Facing = GetActorForwardVector().GetSafeNormal2D();
 const FVector Position = GetActorLocation();
 if (Facing.ContainsNaN() || Facing.IsNearlyZero() || Position.ContainsNaN()) return;

 // A click spends its stamina and recovery even when it misses. Do not
 // advance the angle on menu clicks, invalid input or cooldown spam.
 SwordBuffer.Clear(); // Direct Blueprint melee calls cannot double-fire a queued click.
 const bool bCounterReady = FMath::IsFinite(ParryCounterUntil) && Now <= ParryCounterUntil
     && FMath::IsFinite(ParryCounterDamageMultiplier) && ParryCounterDamageMultiplier >= 1.f;
 const auto ReadSwordGuard = [&](AMoonfallEnemy* Target) -> int32 {
  if (!IsValid(Target) || Target->IsActorBeingDestroyed() || !Target->bElite || Target->bBoss
      || Target->GetWorld()!=GetWorld() || !Target->HasLiveEncounterParent()
      || !FMath::IsFinite(Target->Health) || Target->Health <= 0.f)
   return -1;
  const FVector ToHero = (Position - Target->GetActorLocation()).GetSafeNormal2D();
  const FVector TargetForward=Target->GetActorForwardVector().GetSafeNormal2D();
  if (ToHero.ContainsNaN() || ToHero.IsNearlyZero() || TargetForward.ContainsNaN() || TargetForward.IsNearlyZero())
   return -1;
  return MoonfallOmniattack::ActiveGuard(Target->SwordGuardAngle,Now,Target->SwordGuardUntil,
      Target->PostureBrokenUntil,FVector::DotProduct(TargetForward,ToHero));
 };
 const int32 WeaponStyleIndex=static_cast<int32>(GetEquippedWeaponMoveset());
 const int32 SwingWeaponCode=GetEquipmentSlotCode(0);
 const int64 SwingWeaponInstance=WornRuneInstanceIds[0];
 const TWeakObjectPtr<UWorld> SwingWorld=GetWorld();
 if(LastSwingWeaponCode!=SwingWeaponCode||LastSwingWeaponStyle!=WeaponStyleIndex
     ||LastSwingWeaponInstance!=SwingWeaponInstance){
  MoonfallOmniattack::Reset(SwordFlow);
  ResetMeleeHitCombo();
  CurrentSwordAngle=-1;
  SwordFlowStep=0;
  LastSwingWeaponInstance=SwingWeaponInstance;
  LastSwingWeaponCode=SwingWeaponCode;
  LastSwingWeaponStyle=WeaponStyleIndex;
 }
 // Recent actual target gives priority to openings and known reach.
 AMoonfallEnemy* Prior = LastHitComboTarget.Get();
 int32 AvoidAngle = -1, PreferAngle = -1;
 unsigned ReachableAngles=0;
 if (IsValid(Prior) && !Prior->IsActorBeingDestroyed() && Prior->GetWorld()==GetWorld()
     && Prior->HasLiveEncounterParent()
     && FMath::IsFinite(Prior->Health) && Prior->Health>0.f
     && FMath::IsFinite(LastSuccessfulHitAt) && Now >= LastSuccessfulHitAt
     && Now - LastSuccessfulHitAt <= 2.f) {
  const FVector Delta = Prior->GetActorLocation() - Position;
  if (!Delta.ContainsNaN() && Delta.SizeSquared() <= FMath::Square(430.f)
      && FVector::DotProduct(Facing, Delta.GetSafeNormal2D()) >= 0.5f){
   if(!bCounterReady)AvoidAngle = ReadSwordGuard(Prior);
   // Underwater attacks use pitch; keep their original selection policy.
   if(!bWaterSwimming){
    const float Forward=FVector::DotProduct(Facing,Delta);
    const float SideSquared=FMath::Max(0.f,static_cast<float>(Delta.SizeSquared2D())-Forward*Forward);
    float TargetRadius=0.f, TargetHalfHeight=0.f;
    Prior->GetSimpleCollisionCylinder(TargetRadius,TargetHalfHeight);
    ReachableAngles=MoonfallOmniattack::ReachMask(MeleeAttackRange,Forward,SideSquared,TargetRadius,
        static_cast<float>(Delta.Z-65.f),TargetHalfHeight,WeaponStyleIndex);
   }
   // Bias only a recent, nearby target; the real sweep remains authoritative.
   const float Reach=FMath::Clamp(MeleeAttackRange,60.f,350.f);
   if(!bWaterSwimming&&ReachableAngles==0u)AvoidAngle=-1;
   if((bWaterSwimming||ReachableAngles!=0u)&&Delta.SizeSquared()<=FMath::Square(Reach+50.f)){
    const bool bExposed=FMath::IsFinite(Prior->PostureBrokenUntil)&&Now<Prior->PostureBrokenUntil;
    PreferAngle=MoonfallOmniattack::PreferredAngle(Prior->Posture,Prior->MaxPosture,bExposed,bCounterReady);
   }
  }
 }
 // One local broadphase query per accepted armed land swing, only when
 // there is no stronger known guard/posture or riposte preference.
 const float Tier = static_cast<float>(GetValidatedEquippedTier(0));
 if(Tier>0.f&&!bWaterSwimming&&!bCounterReady&&PreferAngle<0){
  const float CrowdReach=FMath::Clamp(MeleeAttackRange,60.f,350.f);
  TArray<FOverlapResult> CrowdHits;
  FCollisionObjectQueryParams CrowdObjects;
  CrowdObjects.AddObjectTypesToQuery(ECC_WorldStatic);
  CrowdObjects.AddObjectTypesToQuery(ECC_WorldDynamic);
  CrowdObjects.AddObjectTypesToQuery(ECC_Pawn);
  FCollisionQueryParams CrowdQuery(SCENE_QUERY_STAT(MoonfallSwordCrowd),false,this);
  GetWorld()->OverlapMultiByObjectType(CrowdHits,Position,FQuat::Identity,CrowdObjects,
      FCollisionShape::MakeSphere(CrowdReach+80.f),CrowdQuery);
  MoonfallOmniattack::FCrowd Crowd;
  unsigned CrowdReachable=0;
  AMoonfallEnemy* OpeningTarget=nullptr;
  unsigned OpeningMask=0;
  TSet<AMoonfallEnemy*> Seen;
  const FVector Right=FVector::CrossProduct(FVector::UpVector,Facing);
  for(const auto& Candidate:CrowdHits){
   auto* Target=Cast<AMoonfallEnemy>(Candidate.GetActor());
   if(!IsValid(Target)||Target->IsActorBeingDestroyed()||Seen.Contains(Target)
       ||Target->GetWorld()!=GetWorld()||!Target->HasLiveEncounterParent()
       ||!FMath::IsFinite(Target->Health)||Target->Health<=0.f)continue;
   const FVector Offset=Target->GetActorLocation()-Position;
   if(Offset.ContainsNaN()||FMath::Abs(Offset.Z)>140.f
       ||Offset.SizeSquared2D()>FMath::Square(CrowdReach+80.f))continue;
   const FVector Direction=Offset.GetSafeNormal2D();
   if(Direction.IsNearlyZero())continue;
   Seen.Add(Target);
   // Reuse this overlap candidate's cylinder; real sweeps still own contact.
   const float ForwardDot=static_cast<float>(FVector::DotProduct(Facing,Direction));
   if(ReachableAngles==0&&(CrowdReachable!=15u||ForwardDot>=0.5f)){
    const float Forward=static_cast<float>(FVector::DotProduct(Facing,Offset));
    const float SideSquared=FMath::Max(0.f,static_cast<float>(Offset.SizeSquared2D())-Forward*Forward);
    float Radius=0.f,HalfHeight=0.f;
    Target->GetSimpleCollisionCylinder(Radius,HalfHeight);
    const unsigned CandidateMask=MoonfallOmniattack::ReachMask(MeleeAttackRange,Forward,SideSquared,Radius,
        static_cast<float>(Offset.Z-65.f),HalfHeight,WeaponStyleIndex);
    CrowdReachable|=CandidateMask;
    if(ForwardDot>=0.5f&&CandidateMask!=0u){OpeningTarget=Target;OpeningMask=CandidateMask;}
   }
   Crowd.Add(ForwardDot,static_cast<float>(FVector::DotProduct(Right,Direction)));
   if(Crowd.Left==2u&&Crowd.Center==2u&&Crowd.Right==2u)break;
  }
  // A lone frontal opponent can inform the first swing, including after a
  // target switch. Never pick a guard from an ambiguous pack or override a
  // reachable recent opponent. Collision still decides actual damage.
  if(ReachableAngles==0u&&Crowd.Left+Crowd.Center+Crowd.Right==1u&&IsValid(OpeningTarget)){
   ReachableAngles=OpeningMask;
   AvoidAngle=ReadSwordGuard(OpeningTarget);
   const bool bExposed=FMath::IsFinite(OpeningTarget->PostureBrokenUntil)&&Now<OpeningTarget->PostureBrokenUntil;
   PreferAngle=MoonfallOmniattack::PreferredAngle(OpeningTarget->Posture,OpeningTarget->MaxPosture,bExposed,false);
  }
  ReachableAngles=MoonfallOmniattack::ContextReachMask(ReachableAngles,CrowdReachable);
  if(PreferAngle<0)PreferAngle=MoonfallOmniattack::CrowdPreference(Crowd);
 }
 CurrentSwordAngle = MoonfallOmniattack::Next(SwordFlow,
     static_cast<unsigned>(FMath::RandHelper(MoonfallOmniattack::FairRollCount)), AvoidAngle, PreferAngle, ReachableAngles);
 SwordFlowStep = SwordFlow.Step;
 const auto Attack = MoonfallOmniattack::StyledProfile(CurrentSwordAngle,WeaponStyleIndex);
 const float MeleeRate = MoonfallAttributes::MeleeHasteRate(GetHasteBonus());
 NextMeleeAttackAt = Now + FMath::Clamp(MeleeAttackCooldown * Attack.RecoveryScale / MeleeRate, 0.1f, 1.5f);
 CancelExecutionPresentation(); // Accepted new swing owns presentation priority.
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||Health<=0.f)return;
 Stamina = FMath::Clamp(Stamina - Cost, 0.f, MaxStamina);
 // Count a committed melee action, never a menu click or cooldown spam.
 RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SwingSword);
 StaminaRegenStartsAt = FMath::Max(
     FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : 0.f,
     Now + 0.35f);
 CombatRecoveryEndsAt = FMath::Max(
     FMath::IsFinite(CombatRecoveryEndsAt) ? CombatRecoveryEndsAt : 0.f,
     Now + 3.f);

 const FVector Start = Position + FVector(0.f, 0.f, bWaterSwimming ? 0.f : 65.f);
 // Each angle has a distinct swept reach and contact width. Single-hit
 // visibility sweeps retain the first obstruction and never hit through walls.
 FVector StrikeDirection = Facing;
 if (bWaterSwimming && Controller) {
  const float Pitch = Controller->GetControlRotation().GetNormalized().Pitch;
  if (FMath::IsFinite(Pitch)) {
   const float Radians = FMath::DegreesToRadians(FMath::Clamp(Pitch,-60.f,60.f));
   StrikeDirection = Facing * FMath::Cos(Radians) + FVector::UpVector * FMath::Sin(Radians);
  }
 }
 const FVector End = Start + StrikeDirection * FMath::Clamp(MeleeAttackRange * Attack.RangeScale, 60.f, 350.f);
 FHitResult Hit;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallMelee), false, this);
 Params.AddIgnoredActor(this);
 bool bBlocked = GetWorld()->SweepSingleByChannel(
     Hit, Start, End, FQuat::Identity, ECC_Visibility,
     FCollisionShape::MakeSphere(Attack.Radius), Params);
 AMoonfallEnemy* Enemy = bBlocked ? Cast<AMoonfallEnemy>(Hit.GetActor()) : nullptr;
 bool bLivingTarget = IsValid(Enemy) && !Enemy->IsActorBeingDestroyed() && Enemy->GetWorld()==GetWorld()
     && Enemy->HasLiveEncounterParent() && FMath::IsFinite(Enemy->Health)
     && Enemy->Health > 0.f;
 // Snapshot all contact queries before montage or damage callbacks can move
 // targets, destroy an obstruction, or change the player's equipped weapon.
 TArray<FSwordCleaveContact,TInlineAllocator<MoonfallOmniattack::CleaveSlots>> CleaveContacts;
 const bool bDirectResident=bBlocked&&IsValid(Cast<AMoonfallWorldNPC>(Hit.GetActor()));
 if(Tier>0.f&&!bWaterSwimming&&!bDirectResident){
  const float CleaveReach=FMath::Clamp(MeleeAttackRange*Attack.RangeScale,60.f,350.f);
  for(int32 Slot=0;Slot<MoonfallOmniattack::CleaveSlots;++Slot){
   FSwordCleaveContact Contact;
   if(!TraceSwordCleave(GetWorld(),Start,Facing,CleaveReach,Attack.Radius,
       MoonfallOmniattack::CleaveYaw(CurrentSwordAngle,Slot),Params,Contact))continue;
   if(Contact.Target.Get()==Enemy||CleaveContacts.ContainsByPredicate(
       [&](const FSwordCleaveContact& Item){return Item.Target==Contact.Target;}))continue;
   CleaveContacts.Add(MoveTemp(Contact));
  }
  // A side contact can become the full-strength primary. An intentional
  // direct NPC interaction remains on its original protected damage path.
  if(!bLivingTarget&&CleaveContacts.Num()>0){
   Enemy=CleaveContacts[0].Target.Get();
   Hit=CleaveContacts[0].Hit;
   CleaveContacts.RemoveAt(0);
   bBlocked=true;
   bLivingTarget=IsValid(Enemy)&&!Enemy->IsActorBeingDestroyed()
       &&Enemy->GetWorld()==GetWorld()&&Enemy->HasLiveEncounterParent()
       &&FMath::IsFinite(Enemy->Health)&&Enemy->Health>0.f;
  }
 }
 // Capture the primary actor too; a montage callback may move/destroy it.
 const TWeakObjectPtr<AActor> CommittedContact(bBlocked?Hit.GetActor():nullptr);
 const FVector CommittedContactPosition=CommittedContact.IsValid()?CommittedContact->GetActorLocation():FVector::ZeroVector;
 const bool bCommittedWater=bWaterSwimming;
 const int32 CommittedAngle=CurrentSwordAngle;
 const auto CanResolveCommittedSwing=[&](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld()&&FMath::IsFinite(Health)&&Health>0.f
      &&SwingWorld.IsValid()&&GetWorld()==SwingWorld.Get()&&!GetWorld()->IsPaused()
      &&!bRespawnInProgress&&HasAuthority()
      &&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress&&!bEquipmentCraftInProgress
      &&!bTalentAllocationInProgress&&!bOptionsOpen&&!bInventoryOpen&&!bAtlasOpen
      &&!bTalentWebOpen&&!bResidentContextOpen&&!FocusedResident.IsValid()
      &&!bCharacterStatsOpen&&!bCharacterRacePageOpen&&!bCharacterRepPageOpen
      &&!bCharacterProfessionsPageOpen&&!bSpellBookOpen&&!bQuestLogOpen&&!bGuarding
      &&bWaterSwimming==bCommittedWater&&CurrentSwordAngle==CommittedAngle
      &&GetEquipmentSlotCode(0)==SwingWeaponCode
      &&WornRuneInstanceIds[0]==SwingWeaponInstance
      &&static_cast<int32>(GetEquippedWeaponMoveset())==WeaponStyleIndex
      &&!GetActorLocation().ContainsNaN()
      &&MoonfallOmniattack::ContactStillLocal(FVector::DistSquared(Position,GetActorLocation()));
 };
 // A committed melee attack should animate even on a miss or killing blow.
 // Predict the next connected combo animation without granting a combo stage:
 // only TakeMeleeDamage below may advance combat progress or posture.
 const float ComboWindow = FMath::IsFinite(HitComboWindowSeconds)
     ? FMath::Clamp(HitComboWindowSeconds, 0.5f, 4.f) : 2.f;
 const bool bNextSameTarget = bLivingTarget && LastHitComboTarget.Get() == Enemy
     && FMath::IsFinite(LastSuccessfulHitAt) && Now >= LastSuccessfulHitAt
     && Now - LastSuccessfulHitAt <= ComboWindow;
 const int32 NextSwingStage = bNextSameTarget && HitComboStage >= 1
     && HitComboStage < 12 ? HitComboStage + 1 : 1;
 if (!bReduceMotion && GetMesh()) {
  // Style-specific authored assets are optional. Finisher anticipation
  // affects presentation only; actual finisher bonuses require damage.
  const auto* WeaponMontages=Tier>0.f&&!bCommittedWater?WeaponMontageSets.Find(static_cast<EMoonfallWeaponMoveset>(WeaponStyleIndex)):nullptr;
  const bool bValidWeaponMontages=WeaponMontages&&WeaponMontages->AngleMontages.Num()<=4
      &&WeaponMontages->FinisherAngleMontages.Num()<=4;
  UAnimMontage* Montage=nullptr;
  if(bValidWeaponMontages){
   if(bNextSameTarget&&MoonfallOmniattack::ComboFinisher(NextSwingStage-1,true)
       &&WeaponMontages->FinisherAngleMontages.IsValidIndex(CurrentSwordAngle))
    Montage=WeaponMontages->FinisherAngleMontages[CurrentSwordAngle].Get();
   if(!IsValid(Montage)&&WeaponMontages->AngleMontages.IsValidIndex(CurrentSwordAngle))
    Montage=WeaponMontages->AngleMontages[CurrentSwordAngle].Get();
  }
  if(!IsValid(Montage))
   Montage = SwordAngleMontages.IsValidIndex(CurrentSwordAngle)
      ? SwordAngleMontages[CurrentSwordAngle].Get() : nullptr;
  if (!Montage && ComboMontages.IsValidIndex(NextSwingStage - 1))
   Montage = ComboMontages[NextSwingStage - 1].Get();
  if (Montage) {
   if (UAnimInstance* Anim = GetMesh()->GetAnimInstance()) {
    const UAnimMontage* Active=Anim->GetCurrentActiveMontage();
    const bool bSwordActive=IsValid(Active)&&Anim->Montage_IsPlaying(Active)
        &&(SwordAngleMontages.ContainsByPredicate([Active](const auto& Entry){return Entry.Get()==Active;})
           ||ComboMontages.ContainsByPredicate([Active](const auto& Entry){return Entry.Get()==Active;})
           ||(bValidWeaponMontages&&(WeaponMontages->AngleMontages.ContainsByPredicate(
               [Active](const auto& Entry){return Entry.Get()==Active;})
              ||WeaponMontages->FinisherAngleMontages.ContainsByPredicate(
               [Active](const auto& Entry){return Entry.Get()==Active;}))));
    if(bSwordActive&&bNextSameTarget&&NextSwingStage>1){
     // Keep the authored curve; override only the blend time of this play.
     FAlphaBlendArgs Blend(Montage->BlendIn);
     Blend.BlendTime=MoonfallOmniattack::ChainBlendTime(NextMeleeAttackAt-Now,
         MoonfallOmniattack::ComboFinisher(NextSwingStage-1,true));
     Anim->Montage_PlayWithBlendIn(Montage,Blend,MeleeRate,
         EMontagePlayReturnType::MontageLength,0.f,true);
    }else{
     Anim->Montage_Play(Montage, MeleeRate);
    }
   }
  }
 }
 if(!CanResolveCommittedSwing())return;
 if(bBlocked){
  AActor* ContactActor=CommittedContact.Get();
  if(!IsValid(ContactActor)||ContactActor->IsActorBeingDestroyed()
      ||CommittedContactPosition.ContainsNaN()||ContactActor->GetActorLocation().ContainsNaN()
      ||!MoonfallOmniattack::ContactStillLocal(FVector::DistSquared(CommittedContactPosition,ContactActor->GetActorLocation()))){
   ResetMeleeHitCombo();
   OnMeleeSwing(CommittedAngle,false);
   return;
  }
  Enemy=Cast<AMoonfallEnemy>(ContactActor);
 }
 if (bBlocked && !bLivingTarget) {
  if (AMoonfallWorldNPC* Resident=Cast<AMoonfallWorldNPC>(Hit.GetActor())) {
   ResolveResidentMeleeHit(Resident,Attack.DamageScale,Hit.ImpactPoint);
   return;
  }
 }
 if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld()
     || !Enemy->HasLiveEncounterParent() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {
  ResetMeleeHitCombo(); // Committed misses break the momentum chain.
  OnMeleeSwing(CurrentSwordAngle, false);
  return;
 }
 const float Might = static_cast<float>(GetMight());
 // Might MELEE bonuses apply to every connected melee attack, including
 // unarmed hits (Tier 0), not just sword-equipped attacks. Existing angle,
 // stamina, misses and cooldowns retain their established behavior.
 const float TalentMeleeMultiplier = static_cast<float>(
     MoonfallTalents::DamageMultiplier(Level, TalentRanks, MoonfallTalents::Stat::MeleeDamage));
 const float AngleBonus = Attack.DamageScale;
 const float GuardScale = MoonfallOmniattack::GuardDamageScale(CurrentSwordAngle, ReadSwordGuard(Enemy), bCounterReady);
 const float CounterMultiplier = bCounterReady ? FMath::Clamp(ParryCounterDamageMultiplier, 1.f, 2.f) : 1.f;
 // Same bounded, same-target combo rule as spell combat: a miss or a
 // different target earns no inherited power, and hit 13 starts at stage 1.
 const int32 IncomingStage = bNextSameTarget ? FMath::Clamp(HitComboStage, 0, 12) : 0;
 const int32 EffectiveIncomingStage = IncomingStage == 12 ? 0 : IncomingStage;
 const float ComboStep = FMath::IsFinite(HitComboDamagePerStage)
     ? FMath::Clamp(HitComboDamagePerStage, 0.f, 0.12f) : 0.f;
 const float HitComboMultiplier = 1.f + ComboStep
     * FMath::Clamp(EffectiveIncomingStage, 0, 3);
 // Roll only for a valid connected target, never for an empty swing.
 const bool bCriticalMelee = FMath::FRand() < GetCriticalChance();
 const float CriticalScale = MoonfallAttributes::CriticalMultiplier(bCriticalMelee,HasLegendaryPerk(0));
 const auto Primary = GetPrimaryAttributes();
 const float Damage = (18.f + Tier * 1.15f
     + FMath::Clamp(FMath::IsFinite(Might) ? Might : 0.f, 0.f, 200.f) * 0.12f)
     * AngleBonus * HitComboMultiplier * GuardScale * CounterMultiplier * (1.f + GetMasteryBonus())
     * (1.f + GetVersatilityBonus()) * TalentMeleeMultiplier * CriticalScale
      * (1.f + MoonfallAttributes::MeleeBonusBps(Primary)*0.0001f)
      * (1.f + MoonfallAttributes::MeleeLevelBonusBps(Level)*0.0001f)
      * (1.f+SkillMasteryBonus(MoonfallSkillMastery::Skill::Swordsmanship))
      * (Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))?MoonfallAquatic::SwordAffinity(Enemy->AquaticProfileId,CurrentSwordAngle):1.f);
 if (!FMath::IsFinite(Damage) || Damage <= 0.f) {
  ResetMeleeHitCombo();
  OnMeleeSwing(CurrentSwordAngle, false);
  return;
 }
 const TWeakObjectPtr<AMoonfallEnemy> PrimaryReactionTarget(Enemy);
 const TWeakObjectPtr<UWorld> ContactFeedbackWorld=GetWorld();
 const uint32 ContactFeedbackEpoch=SpellFXEpoch;
 const float HealthBefore = Enemy->Health;
 const int32 ResolvedSwordAngle = CurrentSwordAngle;
 const FVector ResolvedSwordImpact = Hit.ImpactPoint;
 // Shared enemy health, posture, phase and loot resolution. No mana used.
 const bool bExposed = Enemy->bPostureFinisherAvailable
     && FMath::IsFinite(Enemy->PostureBrokenUntil) && Now < Enemy->PostureBrokenUntil;
 const auto BaseExecution = MoonfallOmniattack::Execution(ResolvedSwordAngle,WeaponStyleIndex,
     Tier>0.f&&!bCommittedWater&&!Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
     &&!Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))),
     Enemy->bBoss,Enemy->bElite,bExposed,bCounterReady,HealthBefore,Enemy->GetMaxHealthAtSpawn());
 const bool bDodgeExecution=MoonfallOmniattack::DodgeExecutionReady(Now,DodgeExecutionUntil,
     DodgeExecutionTarget.Get()==Enemy);
 const auto Execution=MoonfallOmniattack::DodgeExecution(BaseExecution,bDodgeExecution,
     Enemy->bBoss,Enemy->bElite,bCounterReady,HealthBefore,Enemy->GetMaxHealthAtSpawn());
 {
  TGuardValue<TWeakObjectPtr<AMoonfallEnemy>> TargetGuard(ContextualFinisherTarget,PrimaryReactionTarget);
  TGuardValue<int32> StyleGuard(ContextualFinisherStyle,Execution.Style);
  TGuardValue<int32> SchoolGuard(ContextualFinisherSchool,INDEX_NONE);
  TGuardValue<bool> SecondaryGuard(bContextualFinisherSecondary,false);
  TGuardValue<int32> WeaponGuard(ContextualFinisherWeapon,Execution.Style>0?WeaponStyleIndex:INDEX_NONE);
  TGuardValue<int32> CodeGuard(ContextualFinisherWeaponCode,SwingWeaponCode);
  TGuardValue<int64> InstanceGuard(ContextualFinisherWeaponInstance,SwingWeaponInstance);
  // Preserve the shared damage cap, ward, posture, boss phases and reward pipeline.
  const float ExecutionDamage=Damage*Execution.DamageScale;
  Enemy->TakeMeleeDamage(MoonfallAttributes::MeleeHitDamage(
      FMath::IsFinite(ExecutionDamage)?ExecutionDamage:Damage));
 }
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
 if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health)) {
  ResetMeleeHitCombo();
  OnMeleeSwing(ResolvedSwordAngle, false);
  return;
 }
 const float Dealt = FMath::Clamp(HealthBefore - Enemy->Health, 0.f, HealthBefore);
 const bool bConnected = Dealt > 0.f;
 if(bConnected&&bDodgeExecution){
  DodgeExecutionTarget.Reset();
  DodgeExecutionUntil=-1.f;
 }
 if (bConnected) RecordPlayerPhysiqueHit(Now,Tier>=15.f);
 const bool bResolvedSwordKill = bConnected && Enemy->Health <= 0.f;
 if(bResolvedSwordKill&&HealthBefore>0.f
    &&!Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
    &&!Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))){
  const auto Challenge=Enemy->bBoss?MoonfallSkillMastery::Challenge::Boss:Enemy->bElite?MoonfallSkillMastery::Challenge::Elite:MoonfallSkillMastery::Challenge::Standard;
  AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::MeleeVictory,Challenge);
  if(ResolvedSwordAngle==0)AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::HeavyVictory,Challenge);
 }
 const bool bResolvedSwordRiposte = bConnected && bCounterReady;
 // Re-arm anticipation using the target's actual remaining stance after
 // pressure resolution. Cleave victims use their own posture and guard.
 const auto RefreshSwordGuard=[&](AMoonfallEnemy* Target,bool bRiposte){
  if(!IsValid(Target)||Target->IsActorBeingDestroyed()||Target->GetWorld()!=GetWorld()
      ||!Target->HasLiveEncounterParent()||!FMath::IsFinite(Target->Health)||Target->Health<=0.f
      ||!Target->bElite||Target->bBoss||!FMath::IsFinite(Target->PostureBrokenUntil)
      ||Now<Target->PostureBrokenUntil)return;
  const float GuardWindow=MoonfallOmniattack::GuardRecoveryWindow(Target->Posture,Target->MaxPosture,bRiposte);
  Target->SwordGuardAngle=GuardWindow>0.f?MoonfallOmniattack::AnticipatedGuard(ResolvedSwordAngle):-1;
  Target->SwordGuardUntil=Target->SwordGuardAngle>=0?Now+GuardWindow:-1.f;
 };
 const bool bEmitSwordImpact = bConnected && FMath::IsFinite(Dealt)
     && !ResolvedSwordImpact.ContainsNaN() && MoonfallOmniattack::ValidAngle(ResolvedSwordAngle);
 // One native cue per swing: prefer primary, otherwise first measured cleave.
 FVector CuePoint=ResolvedSwordImpact;
 float CueDamage=bEmitSwordImpact?Dealt:0.f;
 bool bCueSecondary=false,bCueKill=bResolvedSwordKill;
 if (bConnected) {
  RecentCompanionAssistTarget=Enemy;RecentCompanionAssistHitAt=Now;
  // Shared spell/sword riposte is consumed only by actual damage.
  if (bCounterReady) {
   ParryCounterUntil = -1.f;
   if (Enemy->Health > 0.f && FMath::IsFinite(ParryCounterPostureDamage)
       && ParryCounterPostureDamage > 0.f)
    Enemy->ApplyPostureDamage(FMath::Clamp(ParryCounterPostureDamage, 0.f, 100.f));
  }
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
  if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health)) { ResetMeleeHitCombo(); return; }
  // Low sweeps pressure posture; the original enemy posture-break caps apply.
  if (Enemy->Health > 0.f)
   Enemy->ApplyPostureDamage(Dealt * Attack.PostureScale * (1.f+SkillMasteryBonus(MoonfallSkillMastery::Skill::Strength))
       * MoonfallOmniattack::GuardPostureScale(ResolvedSwordAngle,GuardScale,Tier>0.f&&!bCommittedWater));
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
  if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health)) { ResetMeleeHitCombo(); return; }
  const float Window = FMath::IsFinite(HitComboWindowSeconds)
      ? FMath::Clamp(HitComboWindowSeconds, 0.5f, 4.f) : 2.f;
  const bool bContinues = LastHitComboTarget.Get() == Enemy
      && Now >= LastSuccessfulHitAt && Now - LastSuccessfulHitAt <= Window;
  const int32 PreviousStage = bContinues ? FMath::Clamp(HitComboStage, 0, 12) : 0;
  HitComboStage = bContinues && PreviousStage < 12 ? PreviousStage + 1 : 1;
  LastHitComboTarget = Enemy;
  LastSuccessfulHitAt = Now;
  ApplyConfirmedHitFeedback(Now, Dealt, Enemy->bBoss, Enemy->Health <= 0.f);
  if (Enemy->Health > 0.f && (HitComboStage == 4 || HitComboStage == 8
      || HitComboStage == 12)) {
   Enemy->ApplyPostureDamage(FMath::Clamp(HitComboFourthHitPosture, 0.f, 30.f));
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
   if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || !FMath::IsFinite(Enemy->Health)) { ResetMeleeHitCombo(); return; }
   Enemy->RegisterComboMilestone(HitComboStage);
   if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
  }
  // The swing montage already played at attack commitment, even on a
  // missed or lethal strike. Do not restart it upon damage resolution.
  // The equipped sword is the right-hand action. The Blueprint event must
  // not label these hits as left-hand casts.
  RefreshSwordGuard(PrimaryReactionTarget.Get(),bResolvedSwordRiposte);
  OnSuccessfulHitCombo(HitComboStage, false);
 } else {
  // Fully absorbed strikes cannot retain a powered combo.
  ResetMeleeHitCombo();
 }
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
 // Resolve the captured contacts, even if the primary absorbed the hit.
 // A single strike has one stamina charge, combo, critical roll and leech.
 const bool bCleaveFinisher=MoonfallOmniattack::ComboFinisher(IncomingStage,bConnected);
 const float CleaveBase=Damage/(HitComboMultiplier*GuardScale*CounterMultiplier)
     *MoonfallOmniattack::CleaveFinisherScale(bCleaveFinisher)
     *MoonfallOmniattack::WeaponStyle(WeaponStyleIndex).Cleave;
 if(FMath::IsFinite(CleaveBase)&&CleaveBase>0.f){
  int32 SecondaryIndex=0;
  for(const auto& Contact:CleaveContacts){
   if(SecondaryIndex>=MoonfallOmniattack::CleaveTargetCap(ResolvedSwordAngle))break;
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()
       ||!FMath::IsFinite(Health)||Health<=0.f)return;
   if(!CanResolveCommittedSwing())break;
   AMoonfallEnemy* Extra=Contact.Target.Get();
   if(!IsValid(Extra)||Extra==Enemy||Extra->IsActorBeingDestroyed()
       ||Extra->GetWorld()!=GetWorld()||!Extra->HasLiveEncounterParent()
       ||!FMath::IsFinite(Extra->Health)||Extra->Health<=0.f)continue;
   // A target that teleported away since contact commitment cannot be hit.
   const FVector ExtraPosition=Extra->GetActorLocation();
   if(ExtraPosition.ContainsNaN()||!MoonfallOmniattack::ContactStillLocal(FVector::DistSquared(ExtraPosition,Contact.CapturedPosition)))continue;
   const float SideGuardScale=MoonfallOmniattack::GuardDamageScale(ResolvedSwordAngle,ReadSwordGuard(Extra),false);
   const float SideDamage=CleaveBase*MoonfallOmniattack::CleaveDamageScale(ResolvedSwordAngle,SecondaryIndex)
       *SideGuardScale;
   if(!FMath::IsFinite(SideDamage)||SideDamage<=0.f)continue;
   ++SecondaryIndex;
   const float SideBefore=Extra->Health;
   Extra->TakeMeleeDamage(MoonfallAttributes::MeleeHitDamage(SideDamage));
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
   Extra=Contact.Target.Get();
   if(!IsValid(Extra)||Extra->IsActorBeingDestroyed()||!FMath::IsFinite(Extra->Health))continue;
   const float SideDealt=FMath::Clamp(SideBefore-Extra->Health,0.f,SideBefore);
   if(SideDealt<=0.f)continue;
   // Secondary posture pressure is half the primary per-damage rate.
   if(Extra->Health>0.f)Extra->ApplyPostureDamage(SideDealt*Attack.PostureScale*MoonfallOmniattack::CleavePostureRate(bCleaveFinisher)
       *MoonfallOmniattack::GuardPostureScale(ResolvedSwordAngle,SideGuardScale,Tier>0.f&&!bCommittedWater));
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
   Extra=Contact.Target.Get();
   if(IsValid(Extra)&&!Extra->IsActorBeingDestroyed()&&FMath::IsFinite(Extra->Health)&&Extra->Health>0.f){
    RefreshSwordGuard(Extra,false);
    Extra->NotifySwordHitReaction(ResolvedSwordAngle,SideDealt,true,bCleaveFinisher,bReduceMotion);
   }
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
   Extra=Contact.Target.Get();
   if(IsValid(Extra)&&!Extra->IsActorBeingDestroyed()&&FMath::IsFinite(Extra->Health)
       &&!Contact.Hit.ImpactPoint.ContainsNaN()){
    if(CueDamage<=0.f&&FMath::IsFinite(SideDealt)){
     CuePoint=Contact.Hit.ImpactPoint;CueDamage=SideDealt;
     bCueSecondary=true;bCueKill=Extra->Health<=0.f;
    }
    OnMeleeImpact(ResolvedSwordAngle,Contact.Hit.ImpactPoint,SideDealt,false,Extra->Health<=0.f);
   }
  }
 }
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health) || Health<=0.f) return;
 if (bConnected) ApplyConfirmedLeech(Dealt);
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;
 if(bConnected&&Tier>0.f&&!bCommittedWater&&CanResolveCommittedSwing()){
  if(auto* ReactionTarget=PrimaryReactionTarget.Get())
   ReactionTarget->NotifySwordHitReaction(ResolvedSwordAngle,Dealt,false,bCleaveFinisher,bReduceMotion);
 }
 if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health) || Health<=0.f) return;
 OnMeleeSwing(CurrentSwordAngle, bConnected);
 if (bEmitSwordImpact && IsValid(this) && !IsActorBeingDestroyed() && GetWorld())
  OnMeleeImpact(ResolvedSwordAngle, ResolvedSwordImpact, Dealt,
    bResolvedSwordRiposte, bResolvedSwordKill);
 if(IsValid(this)&&!IsActorBeingDestroyed()&&ContactFeedbackWorld.IsValid()
     &&GetWorld()==ContactFeedbackWorld.Get()&&ContactFeedbackEpoch==SpellFXEpoch&&CueDamage>0.f)
  TryPlayPlayerMeleeFeedback(ResolvedSwordAngle,CuePoint,CueDamage,bCriticalMelee&&!bCueSecondary,
      bResolvedSwordRiposte&&!bCueSecondary,bCueKill,bCueSecondary);
}

void AMoonfallHeroPawn::BreakGuard()
{
 if (!bGuarding || !GetWorld()) return;
 EndGuard();
 // Losing guard also forfeits any outstanding counterattack opportunity.
 ParryCounterUntil = -1.f;
 const float RecoverySeconds = FMath::IsFinite(GuardBreakRecoverySeconds)
    ? FMath::Clamp(GuardBreakRecoverySeconds, 0.f, 3.f) : 1.f;
 GuardBrokenUntil = GetWorld()->GetTimeSeconds() + RecoverySeconds;
 OnGuardBroken();
}

void AMoonfallHeroPawn::ControllerRightStickPress()
{
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(HasRingNavigationFocus())return; // Do not abandon a focused ring transaction for Atlas.
 if (IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f) return;
 if (bOptionsOpen) { ExportBugReport(); return; }
 if (bTalentWebOpen || bOptionsOpen || bResidentContextOpen || FocusedResident.IsValid()) return;
 if (bAtlasOpen) { ToggleAtlasChronicleFocus(); return; }
 if(IsRunePanelOpen()&&bRuneFormulaMode){OpenRunePrerequisite();return;}
 // R3 opens the Atlas from the bag or its subpages, never from live combat.
 if (bInventoryOpen) { ToggleAtlas(); return; }
 if (bGuarding) return;
 BeginGuard();
 bControllerGuardStarted = bGuarding;
}
void AMoonfallHeroPawn::ControllerRightStickRelease()
{
 if (!bControllerGuardStarted) return;
 EndGuard();
}
void AMoonfallHeroPawn::BeginGuard()
{

 if (IsActorBeingDestroyed() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bResolvingCombatAction || bCharacterStatsOpen || bCharacterRacePageOpen
     || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen
     || bEquipmentCraftInProgress || bTalentAllocationInProgress
     || bOptionsOpen || bInventoryOpen || bAtlasOpen || Health <= 0.f || !FMath::IsFinite(Health) || bResidentContextOpen || !GetWorld() || bGuarding
     // Do not stack a fresh parry window on top of dodge invulnerability.
     || GetWorld()->GetTimeSeconds() < DamageImmunityUntil
     || GetWorld()->GetTimeSeconds() < GuardBrokenUntil
     || !FMath::IsFinite(Stamina) || !FMath::IsFinite(MaxStamina) || MaxStamina <= 0.f
     || !FMath::IsFinite(GuardStaminaCost) || GuardStaminaCost < 0.f
     || FocusedResident.IsValid()
     || Stamina < GuardStaminaCost) return;
 if (bTalentWebOpen) return;
 // Guard and parry cooldown timestamps must be finite before committing stamina or stance.
 const float GuardNow = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(GuardNow) || !FMath::IsFinite(DamageImmunityUntil)
     || !FMath::IsFinite(GuardBrokenUntil) || !FMath::IsFinite(NextParryAt)) return;
 // Only an accepted guard can interrupt execution presentation.
 TGuardValue<bool> GuardAction(bResolvingCombatAction,true);
 const TWeakObjectPtr<UWorld> GuardWorld=GetWorld();
 const TWeakObjectPtr<AController> GuardController=GetController();
 CancelExecutionPresentation();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GuardWorld.IsValid()||GetWorld()!=GuardWorld.Get()
    ||GetController()!=GuardController.Get()||GetWorld()->IsPaused()||IsFinisherPresentationBlocked()
    ||bRespawnInProgress||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
    ||bEquipmentCraftInProgress||bTalentAllocationInProgress||bGuarding
    ||!FMath::IsFinite(Stamina)||Stamina<GuardStaminaCost)return;
 // Blocking/parrying supersedes queued actions.
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 SwordBuffer.Clear();
 // A new guard stance cancels held sprint instead of resuming it on release.
 EndSprint();
 bGuarding = true;
 if (GetCharacterMovement()) {
  const float GuardMultiplier = FMath::IsFinite(GuardMoveSpeedMultiplier)
      ? FMath::Clamp(GuardMoveSpeedMultiplier, 0.2f, 1.f) : 1.f;
  GetCharacterMovement()->MaxWalkSpeed = GetEffectiveWalkSpeed() * GuardMultiplier;
 }
 const float Now = GetWorld()->GetTimeSeconds();
 // Holding guard cannot repeatedly open parry windows.
 if (Now >= NextParryAt && FMath::IsFinite(ParryWindowSeconds)
     && FMath::IsFinite(ParryCooldownSeconds)) {
  ParryWindowEndsAt = Now + FMath::Clamp(ParryWindowSeconds, 0.05f, 0.3f);
  NextParryAt = Now + FMath::Clamp(ParryCooldownSeconds, 0.3f, 2.f);
 } else {
  ParryWindowEndsAt = -1.f;
 }
}
void AMoonfallHeroPawn::EndGuard()
{
 bControllerGuardStarted = false;
 const bool bWasGuarding = bGuarding;
 bGuarding = false;
 ParryWindowEndsAt = -1.f;
 if (bWasGuarding && GetCharacterMovement())
  GetCharacterMovement()->MaxWalkSpeed = GetEffectiveWalkSpeed();
 // Guard stance cannot refill stamina for free; preserve longer dodge/impact delays.
 if (bWasGuarding && GetWorld())
  StaminaRegenStartsAt = FMath::Max(FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : GetWorld()->GetTimeSeconds(), GetWorld()->GetTimeSeconds() + 0.4f);
}
bool AMoonfallHeroPawn::HasCustomPlayerPhysique() const {
 const USkeletalMeshComponent* Body=GetMesh();
 return IsPlayerControlled() && ActorHasTag(FName(TEXT("Moonfall.CustomPlayer")))
     && IsValid(Body) && Body->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerBody")));
}
bool AMoonfallHeroPawn::CanTrainPlayerPhysique() const {
 return HasAuthority() && HasCustomPlayerPhysique() && GetWorld() && !GetWorld()->IsPaused()
     && !IsActorBeingDestroyed() && bWorldProgressInitialized && !bWorldProgressLoadInProgress
     && !bWorldProgressSaveInProgress && !bPersistentSaveWritesBlocked && FMath::IsFinite(Health) && Health>0.f
     && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bTalentWebOpen
     && !bCharacterStatsOpen && !bCharacterRacePageOpen && !bCharacterRepPageOpen
     && !bCharacterProfessionsPageOpen && !bSpellBookOpen && !bQuestLogOpen && !bResidentContextOpen && !FocusedResident.IsValid();
}
FString AMoonfallHeroPawn::GetPlayerPhysiqueSummary() const {
 if(!HasCustomPlayerPhysique())return FString();
 return FString::Printf(TEXT("Physique: %s | Upper %d%% | Core %d%% | Legs %d%% | Conditioning %d%%"),
     MoonfallPhysique::StageName(PlayerMuscle),MoonfallPhysique::Percent(PlayerUpperBody),
     MoonfallPhysique::Percent(PlayerCore),MoonfallPhysique::Percent(PlayerLegs),MoonfallPhysique::Percent(PlayerConditioning));
}
bool AMoonfallHeroPawn::HasPlayerPhysiqueVisuals() const {
 if(!HasCustomPlayerPhysique())return false;
 const USkeletalMesh* Asset=GetMesh()->GetSkeletalMeshAsset();
 return IsValid(Asset)&&Asset->FindMorphTarget(FName(TEXT("MF_PlayerConditioning")))
    &&(Asset->FindMorphTarget(FName(TEXT("MF_PlayerMuscle")))
    ||(Asset->FindMorphTarget(FName(TEXT("MF_PlayerUpperBody")))
    &&Asset->FindMorphTarget(FName(TEXT("MF_PlayerCore")))
    &&Asset->FindMorphTarget(FName(TEXT("MF_PlayerLegs")))));
}
bool AMoonfallHeroPawn::IsCompatibleCustomPlayerPhysiqueBody(const USkeletalMesh* Previous,const USkeletalMesh* NewBody,bool bHasAnimationInstance) {
 if(!IsValid(NewBody)||!IsValid(NewBody->GetSkeleton()))return false;
 if(!NewBody->FindMorphTarget(FName(TEXT("MF_PlayerUpperBody")))
     ||!NewBody->FindMorphTarget(FName(TEXT("MF_PlayerCore")))
     ||!NewBody->FindMorphTarget(FName(TEXT("MF_PlayerLegs")))
     ||!NewBody->FindMorphTarget(FName(TEXT("MF_PlayerConditioning"))))return false;
 // Never silently swap an animated mesh onto an incompatible skeleton.
 if(IsValid(Previous)&&Previous->GetSkeleton()!=NewBody->GetSkeleton())return false;
 if(!IsValid(Previous)&&bHasAnimationInstance)return false;
 return true;
}
bool AMoonfallHeroPawn::AssignCustomPlayerPhysiqueBody(USkeletalMesh* NewBody) {
 if(!HasAuthority()||!HasCustomPlayerPhysique()||IsActorBeingDestroyed())return false;
 USkeletalMeshComponent* Body=GetMesh();
 const USkeletalMesh* Previous=Body->GetSkeletalMeshAsset();
 const bool bHasAuthoredAnimation=Body->GetAnimClass()!=nullptr||Body->GetAnimInstance()!=nullptr;
 if(!IsCompatibleCustomPlayerPhysiqueBody(Previous,NewBody,bHasAuthoredAnimation))return false;
 if(Previous!=NewBody){
  // Release any adapter-owned material overrides before changing an existing
  // body. A failed restoration must not carry the old material onto a new rig.
  if(IsValid(CharacterRig)&&IsValid(Previous)){
   CharacterRig->RefreshRig();
   if(CharacterRig->ActiveRigMesh==Body&&!CharacterRig->PrepareRigForAssetChange())return false;
  }
  ReleaseCustomPlayerColors();
  Body->SetSkeletalMesh(NewBody,true);
 }
 if(IsActorBeingDestroyed()||!HasCustomPlayerPhysique()||GetMesh()!=Body
     ||Body->GetSkeletalMeshAsset()!=NewBody)return false;
 if(IsValid(CharacterRig))CharacterRig->RefreshRig();
 RefreshPlayerPhysique();
 return true;
}
bool AMoonfallHeroPawn::GetPlayerPhysiquePresentation(float& UpperBody,float& Core,float& Legs,float& Conditioning) const {
 UpperBody=Core=Legs=Conditioning=0.f;
 if(!HasCustomPlayerPhysique())return false;
 UpperBody=MoonfallPhysique::Sanitize(bPhysiquePresentationInitialized?DisplayedPhysique[0]:PlayerUpperBody);
 Core=MoonfallPhysique::Sanitize(bPhysiquePresentationInitialized?DisplayedPhysique[1]:PlayerCore);
 Legs=MoonfallPhysique::Sanitize(bPhysiquePresentationInitialized?DisplayedPhysique[2]:PlayerLegs);
 Conditioning=MoonfallPhysique::Sanitize(bPhysiquePresentationInitialized?DisplayedPhysique[3]:PlayerConditioning);
 return true;
}
void AMoonfallHeroPawn::ApplyPhysiqueMorphs(USkeletalMeshComponent* Component,bool bUseEarnedSnapshot) const {
 if(!IsValid(Component))return;
 const USkeletalMesh* Asset=Component->GetSkeletalMeshAsset();
 if(!IsValid(Asset))return;
 static const FName Whole(TEXT("MF_PlayerMuscle")),Upper(TEXT("MF_PlayerUpperBody")),
     Core(TEXT("MF_PlayerCore")),Legs(TEXT("MF_PlayerLegs")),
     Conditioning(TEXT("MF_PlayerConditioning"));
 // Resolve each morph once per application; mesh swaps still read the live asset.
 const bool bHasWhole=Asset->FindMorphTarget(Whole)!=nullptr;
 const bool bHasUpper=Asset->FindMorphTarget(Upper)!=nullptr;
 const bool bHasCore=Asset->FindMorphTarget(Core)!=nullptr;
 const bool bHasLegs=Asset->FindMorphTarget(Legs)!=nullptr;
 const bool bHasConditioning=Asset->FindMorphTarget(Conditioning)!=nullptr;
 const bool bRegional=bHasUpper&&bHasCore&&bHasLegs;
 const bool bUseWhole=MoonfallPhysique::UseWholeBody(bRegional,bHasWhole);
 const auto Apply=[&](FName Name,bool bPresent,float Weight){
  if(bPresent)Component->SetMorphTarget(Name,MoonfallPhysique::Sanitize(Weight));
 };
 float U=!bUseEarnedSnapshot&&bPhysiquePresentationInitialized?DisplayedPhysique[0]:PlayerUpperBody;
 float C=!bUseEarnedSnapshot&&bPhysiquePresentationInitialized?DisplayedPhysique[1]:PlayerCore;
 float L=!bUseEarnedSnapshot&&bPhysiquePresentationInitialized?DisplayedPhysique[2]:PlayerLegs;
 float E=!bUseEarnedSnapshot&&bPhysiquePresentationInitialized?DisplayedPhysique[3]:PlayerConditioning;
 if(UsesCustomPlayerSaveSlot()&&HasCustomPlayerPhysique()&&ValidCustomPhysiqueBaseline(CustomPhysiqueBaseline)&&CustomPhysiqueBaseline.Num()==4
    &&GetMesh()->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedPhysique")))){
  U=MoonfallPhysique::BaselineVisual(CustomPhysiqueBaseline[0]/100.f,U);
  C=MoonfallPhysique::BaselineVisual(CustomPhysiqueBaseline[1]/100.f,C);
  L=MoonfallPhysique::BaselineVisual(CustomPhysiqueBaseline[2]/100.f,L);
  E=MoonfallPhysique::BaselineVisual(CustomPhysiqueBaseline[3]/100.f,E);
 }
 Apply(Whole,bHasWhole,bUseWhole?MoonfallPhysique::WholeBody(U,C,L):0.f);
 Apply(Upper,bHasUpper,bUseWhole?0.f:U);
 Apply(Core,bHasCore,bUseWhole?0.f:C);
 Apply(Legs,bHasLegs,bUseWhole?0.f:L);
 Apply(Conditioning,bHasConditioning,E);
}
bool AMoonfallHeroPawn::ApplyPlayerPhysiqueToPreview(USkeletalMeshComponent* Preview) const {
 if(!HasPlayerPhysiqueVisuals()||!IsValid(Preview)||Preview==GetMesh()
     ||!Preview->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerPreview")))
     ||!IsValid(Preview->GetSkeletalMeshAsset())
     ||Preview->GetSkeletalMeshAsset()!=GetMesh()->GetSkeletalMeshAsset())return false;
 // A paused or on-demand capture must show earned progress, not a stale intermediate blend.
 ApplyPhysiqueMorphs(Preview,true);
 return true;
}
// Only explicitly authored modular pieces sharing the player's rig are eligible.
static bool IsCompatiblePhysiqueArmor(const USkeletalMeshComponent* Body,const USkeletalMeshComponent* Armor)
{
 if(!IsValid(Body)||!IsValid(Armor)||Armor==Body||Armor->GetOwner()!=Body->GetOwner()
     ||!Armor->ComponentHasTag(FName(TEXT("Moonfall.CustomPlayerArmor"))))return false;
 const USkeletalMesh* BodyAsset=Body->GetSkeletalMeshAsset();
 const USkeletalMesh* ArmorAsset=Armor->GetSkeletalMeshAsset();
 return IsValid(BodyAsset)&&IsValid(ArmorAsset)&&IsValid(BodyAsset->GetSkeleton())
     &&BodyAsset->GetSkeleton()==ArmorAsset->GetSkeleton();
}
void AMoonfallHeroPawn::RefreshPlayerPhysique() {
 if(!HasCustomPlayerPhysique())return;
 USkeletalMeshComponent* Body=GetMesh();
 // Record even the missing-asset state. A later mesh assignment invalidates
 // the cache, while an absent mesh must not cause a per-frame component scan.
 LastPhysiqueBody=Body;
 LastPhysiqueAsset=Body->GetSkeletalMeshAsset();
 if(!bPhysiquePresentationInitialized){
  DisplayedPhysique[0]=MoonfallPhysique::Sanitize(PlayerUpperBody);
  DisplayedPhysique[1]=MoonfallPhysique::Sanitize(PlayerCore);
  DisplayedPhysique[2]=MoonfallPhysique::Sanitize(PlayerLegs);
  DisplayedPhysique[3]=MoonfallPhysique::Sanitize(PlayerConditioning);
  bPhysiquePresentationInitialized=true;
  PhysiqueVisualSeconds=0.f;
 }
 LastPhysiqueVisualStep=MoonfallPhysique::VisualKey(DisplayedPhysique[0],DisplayedPhysique[1],DisplayedPhysique[2],DisplayedPhysique[3]);
 PhysiqueArmorCache.Reset();
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():0.f;
 NextPhysiqueArmorRefreshAt=MoonfallPhysique::NextVisualRefresh(Now);
 if(!IsValid(Body->GetSkeletalMeshAsset()))return;
 ApplyPhysiqueMorphs(Body);
 RefreshCustomPlayerShape();
 RefreshCustomGarmentFit();
 RefreshCustomPlayerColors();
 RefreshCustomHair();
 TInlineComponentArray<USkeletalMeshComponent*> Components;
 GetComponents(Components);
 for(USkeletalMeshComponent* Component:Components)
  if(IsCompatiblePhysiqueArmor(Body,Component)){
   PhysiqueArmorCache.Add(Component);
   ApplyPhysiqueMorphs(Component);
  }
}
void AMoonfallHeroPawn::TickPhysiquePresentation(float DeltaSeconds){
 if(!bPhysiquePresentationInitialized||!IsValid(GetMesh())||!IsValid(GetMesh()->GetSkeletalMeshAsset()))return;
 const float Target[]={PlayerUpperBody,PlayerCore,PlayerLegs,PlayerConditioning};
 bool bNeedsBlend=false;
 for(int32 I=0;I<4;++I)
  bNeedsBlend=bNeedsBlend||DisplayedPhysique[I]!=MoonfallPhysique::Sanitize(Target[I]);
 if(!bNeedsBlend){PhysiqueVisualSeconds=0.f;return;}
 // Reduced motion avoids visible body transitions while preserving earned growth.
 if(bReduceMotion){
  for(int32 I=0;I<4;++I)DisplayedPhysique[I]=MoonfallPhysique::Sanitize(Target[I]);
  PhysiqueVisualSeconds=0.f;
  RefreshPlayerPhysique();
  return;
 }
 if(!FMath::IsFinite(DeltaSeconds)||DeltaSeconds<=0.f)return;
 if(!FMath::IsFinite(PhysiqueVisualSeconds)||PhysiqueVisualSeconds<0.f)PhysiqueVisualSeconds=0.f;
 PhysiqueVisualSeconds+=FMath::Min(DeltaSeconds,0.25f);
 // At most ten presentation updates per second. No actor/component search here.
 if(PhysiqueVisualSeconds<0.1f)return;
 const float Step=FMath::Min(PhysiqueVisualSeconds,0.25f);
 PhysiqueVisualSeconds=0.f;
 for(int32 I=0;I<4;++I)
  DisplayedPhysique[I]=MoonfallPhysique::BlendVisual(DisplayedPhysique[I],Target[I],Step);
 ApplyPhysiqueMorphs(GetMesh());
 for(int32 I=PhysiqueArmorCache.Num()-1;I>=0;--I){
  USkeletalMeshComponent* Armor=PhysiqueArmorCache[I].Get();
  if(!IsCompatiblePhysiqueArmor(GetMesh(),Armor)){
   PhysiqueArmorCache.RemoveAtSwap(I);continue;
  }
  ApplyPhysiqueMorphs(Armor);
 }
 LastPhysiqueVisualStep=MoonfallPhysique::VisualKey(DisplayedPhysique[0],DisplayedPhysique[1],DisplayedPhysique[2],DisplayedPhysique[3]);
}
void AMoonfallHeroPawn::AdvancePlayerPhysique(float UpperGain,float CoreGain,float LegsGain,float ConditioningGain) {
 if (!CanTrainPlayerPhysique()) return;
 const float U=MoonfallPhysique::Advance(PlayerUpperBody,UpperGain);
 const float C=MoonfallPhysique::Advance(PlayerCore,CoreGain);
 const float L=MoonfallPhysique::Advance(PlayerLegs,LegsGain);
 const float E=MoonfallPhysique::Advance(PlayerConditioning,ConditioningGain);
 if(U==PlayerUpperBody&&C==PlayerCore&&L==PlayerLegs&&E==PlayerConditioning)return;
 PlayerUpperBody=U;PlayerCore=C;PlayerLegs=L;PlayerConditioning=E;
 PlayerMuscle=MoonfallPhysique::WholeBody(U,C,L);
 // The earned values update immediately; the visible mesh follows gradually.
 // Existing autosave persists earned values only, never interpolation state.
}
void AMoonfallHeroPawn::RecordPlayerPhysiqueHit(float Now,bool bHeavy) {
 if(!CanTrainPlayerPhysique()||!FMath::IsFinite(Now))return;
 // Recover safely from time resets and invalid transient cooldowns.
 if(!FMath::IsFinite(NextPhysiqueHitAt)||NextPhysiqueHitAt>Now+0.75f)NextPhysiqueHitAt=Now;
 if(Now<NextPhysiqueHitAt)return;
 NextPhysiqueHitAt=Now+0.75f;
 const auto Gain=MoonfallPhysique::Melee(bHeavy);
 AdvancePlayerPhysique(Gain.Upper,Gain.Core,Gain.Legs,Gain.Conditioning);
}
void AMoonfallHeroPawn::TickPlayerPhysique(float DeltaSeconds,bool bSprinting) {
 if(!HasCustomPlayerPhysique()){
  for(float& Seconds:PlayerMovementTrainingSeconds)Seconds=0.f;
  LastPhysiqueBody.Reset();LastPhysiqueAsset.Reset();LastPhysiqueVisualStep=-1;
  NextPhysiqueArmorRefreshAt=0.f;
  bPhysiquePresentationInitialized=false;PhysiqueVisualSeconds=0.f;
  PhysiqueArmorCache.Reset();
  return;
 }
 // Late possession/mesh assignment must restore cosmetics even while idle.
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():0.f;
 if(LastPhysiqueBody.Get()!=GetMesh()||LastPhysiqueAsset.Get()!=GetMesh()->GetSkeletalMeshAsset()
     ||LastPhysiqueVisualStep<0
     ||(IsValid(GetMesh()->GetSkeletalMeshAsset())
        &&MoonfallPhysique::VisualRefreshDue(Now,NextPhysiqueArmorRefreshAt)))RefreshPlayerPhysique();
 TickPhysiquePresentation(DeltaSeconds);
 if(!CanTrainPlayerPhysique()||!IsValid(GetCharacterMovement())){
  for(float& Seconds:PlayerMovementTrainingSeconds)Seconds=0.f;return;
 }
 const FVector V=GetVelocity(), Input=GetLastMovementInputVector();
 int32 Mode=0;
 if(!V.ContainsNaN()&&!Input.ContainsNaN()){
  if(bWaterSwimming&&GetCharacterMovement()->IsSwimming()
      &&MoonfallPhysique::HasAlignedMovement(V.X,V.Y,V.Z,Input.X,Input.Y,WaterVerticalIntent))Mode=3;
  else if(GetCharacterMovement()->IsMovingOnGround()
      &&MoonfallPhysique::HasAlignedMovement(V.X,V.Y,0.0,Input.X,Input.Y,0.0))Mode=bSprinting?2:1;
 }
 if(Mode==0)return;
 if(MoonfallPhysique::AccumulateMovement(PlayerMovementTrainingSeconds[Mode-1],DeltaSeconds)){
  const auto Gain=MoonfallPhysique::Movement(Mode);
  AdvancePlayerPhysique(Gain.Upper,Gain.Core,Gain.Legs,Gain.Conditioning);
 }
}
void AMoonfallHeroPawn::BeginSprint() {

 // Menu and defeat inputs must not latch a sprint for later gameplay.
 if (bOptionsOpen || bInventoryOpen || bAtlasOpen || Health <= 0.f || bResidentContextOpen) return;
 if (!FMath::IsFinite(Health) || FocusedResident.IsValid() || IsActorBeingDestroyed()) return;
 if (bTalentWebOpen) return;
 if (!GetWorld() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 // Holding or repeating the press must not bypass exhaustion.
 if (!bSprintHeld) {
  // An empty pool cannot be bypassed by tapping sprint repeatedly.
  const bool bValidStamina = FMath::IsFinite(Stamina) && FMath::IsFinite(MaxStamina)
      && FMath::IsFinite(SprintRestartStamina) && MaxStamina > 0.f;
  const float Required = bValidStamina ? FMath::Clamp(SprintRestartStamina, 0.f, MaxStamina) : 0.f;
  bSprintExhausted = !bValidStamina || Stamina < Required || Stamina <= 0.f;
 }
 bSprintHeld = true;
}
void AMoonfallHeroPawn::EndSprint() {
 bSprintHeld = false;
 bSprintExhausted = false;
 if (GetCharacterMovement()) GetCharacterMovement()->MaxWalkSpeed = GetEffectiveWalkSpeed();
}

void AMoonfallHeroPawn::Dodge()
{
 if (IsActorBeingDestroyed() || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bCharacterStatsOpen || bCharacterRacePageOpen || bCharacterRepPageOpen
     || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen
     || bEquipmentCraftInProgress || bTalentAllocationInProgress
     || bOptionsOpen || bInventoryOpen || bAtlasOpen || FocusedResident.IsValid() || bResidentContextOpen || Health <= 0.f || !GetWorld()) return;
 if (bTalentWebOpen) return;
 if (bResolvingCombatAction) return;
 if (!FMath::IsFinite(Health)) return;
 if (GetCharacterMovement() && GetCharacterMovement()->IsSwimming()) {
  if (!CanSteerSwimming()) WaterVerticalIntent=0;
  else if (!bDispatchingBufferedDodge) WaterVerticalIntent = WaterVerticalIntent == -1 ? 0 : -1;
  DodgeBuffer.Clear();
  BufferedDodgeDirection = FVector::ZeroVector;
  return;
 }
 const float Now = GetWorld()->GetTimeSeconds();
 // Nonfinite cooldown timestamps must not allow repeated dodges or immunity.
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(NextDodgeAt)
     || !FMath::IsFinite(DamageImmunityUntil)
     || !FMath::IsFinite(DodgeCooldown) || DodgeCooldown <= 0.f
     || !FMath::IsFinite(Stamina) || !FMath::IsFinite(MaxStamina)
     || !FMath::IsFinite(DodgeStaminaCost) || MaxStamina <= 0.f
     || DodgeStaminaCost < 0.f || Stamina < DodgeStaminaCost
     || !FMath::IsFinite(DodgeLaunchSpeed) || DodgeLaunchSpeed <= 0.f) return;
 // Prefer live input for responsive controller/keyboard dodges. On frames
 // without new input, use the most recently consumed movement direction.
 const FVector PendingDirection = GetPendingMovementInputVector().GetSafeNormal2D();
 const FVector LastDirection = GetLastMovementInputVector().GetSafeNormal2D();
 const FVector ForwardDirection = GetActorForwardVector().GetSafeNormal2D();
 const FVector LiveDirection = !PendingDirection.IsNearlyZero() ? PendingDirection
     : (!LastDirection.IsNearlyZero() ? LastDirection : ForwardDirection);
 const FVector Direction = bDispatchingBufferedDodge ? BufferedDodgeDirection : LiveDirection;
 if (Direction.ContainsNaN() || Direction.IsNearlyZero()) return;
 if (Now < NextDodgeAt || Now < DamageImmunityUntil) {
  if (!bDispatchingBufferedDodge && DodgeBuffer.Queue(Now,FMath::Max(NextDodgeAt,DamageImmunityUntil))) {
   BufferedDodgeDirection = Direction;
   SwordBuffer.Clear();
  } else if (!DodgeBuffer.HasPending()) {
   BufferedDodgeDirection = FVector::ZeroVector;
  }
  return;
 }
 TGuardValue<bool> CombatActionGuard(bResolvingCombatAction, true);
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 SwordBuffer.Clear(); // Dodge always wins over a pending attack.
 CancelExecutionPresentation();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||Health<=0.f)return;
 Stamina = FMath::Clamp(Stamina - DodgeStaminaCost, 0.f, MaxStamina);
 StaminaRegenStartsAt = FMath::Max(FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : Now, Now + 0.8f);
 if (GetCharacterMovement()) GetCharacterMovement()->MaxWalkSpeed = NormalWalkSpeed;
 // Dodge takes priority over sprint. Releasing Sprint permits a fresh attempt.
 bSprintExhausted = true;
 EndGuard();
 // Even if a Blueprint changes cooldown at runtime, dodges cannot restart
 // inside the 0.24s immunity window or schedule a nonfinite cooldown.
 NextDodgeAt = Now + FMath::Clamp(DodgeCooldown, 0.24f, 5.f);
 DamageImmunityUntil = Now + 0.24f;
 PerfectDodgeWindowStartedAt = Now;
 PerfectDodgeWindowUntil = Now + 0.14f;
 LaunchCharacter(Direction * FMath::Clamp(DodgeLaunchSpeed, 250.f, 1200.f), true, false);
 RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::PerformDodge);
}

float AMoonfallHeroPawn::GetParryCounterRemaining() const
{
 const UWorld* World = GetWorld();
 if (!World || !FMath::IsFinite(Health) || Health <= 0.f
     || !FMath::IsFinite(ParryCounterUntil) || !FMath::IsFinite(ParryCounterDamageMultiplier)
     || ParryCounterDamageMultiplier < 1.f) return 0.f;
 const float Now = World->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || Now >= ParryCounterUntil) return 0.f;
 return FMath::Clamp(ParryCounterUntil - Now, 0.f, 5.f);
}

void AMoonfallHeroPawn::RewardPerfectDodge() {
 TryRewardPerfectDodge();
}

bool AMoonfallHeroPawn::TryRewardPerfectDodge() {
 // Rewards are earned only during live gameplay, not behind paused overlays.
 if (!HasAuthority() || !GetWorld() || GetWorld()->IsPaused() || IsActorBeingDestroyed()
     || bRespawnInProgress || bWaterSwimming || bCelestialWaitOpen || bCelestialWaitInProgress
     || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bEquipmentCraftInProgress || bTalentAllocationInProgress || bCharacterStatsOpen
     || bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen
     || bSpellBookOpen || bQuestLogOpen
     || Health <= 0.f || bOptionsOpen || bInventoryOpen
     || !FMath::IsFinite(Health) || bAtlasOpen || bTalentWebOpen
     || bResidentContextOpen || FocusedResident.IsValid()) return false;
 const float Now = GetWorld()->GetTimeSeconds();
 // Invalid or expired windows must never grant an unearned dodge reward.
 if (!MoonfallCombatInputBuffer::PerfectDodgeRewardEligible(Now,PerfectDodgeWindowStartedAt,
       PerfectDodgeWindowUntil,DamageImmunityUntil,LastPerfectDodgeRewardAt)) return false;
 LastPerfectDodgeRewardAt = Now;
 PerfectDodgeWindowStartedAt = -1.f;
 PerfectDodgeWindowUntil = -1.f;
 // Only the existing verified perfect-dodge reward, not button presses.
 AdvancePlayerPhysique(0.f,0.0005f,0.0008f,0.0006f);
 // Invalid Blueprint resource values must never contaminate the combat HUD.
 if (FMath::IsFinite(MaxMana) && MaxMana > 0.f && FMath::IsFinite(Mana))
  Mana = FMath::Clamp(Mana + 8.f, 0.f, MaxMana);
 // Restore stamina only from a finite, capped reward on a true perfect dodge.
 // The one-second reward gate above prevents repeated hits from farming stamina.
 if (FMath::IsFinite(MaxStamina) && MaxStamina > 0.f && FMath::IsFinite(Stamina)
     && FMath::IsFinite(PerfectDodgeStaminaReward) && PerfectDodgeStaminaReward > 0.f) {
  Stamina = FMath::Clamp(Stamina + FMath::Clamp(PerfectDodgeStaminaReward, 0.f, 25.f), 0.f, MaxStamina);
 }
 return true;
}

void AMoonfallHeroPawn::RegisterDodgeExecutionOpening(AMoonfallEnemy* Attacker)
{
 if(!GetWorld()||IsActorBeingDestroyed()||IsFinisherPresentationBlocked()
     ||!IsValid(Attacker)||Attacker->IsActorBeingDestroyed()||Attacker->GetWorld()!=GetWorld()
     ||!FMath::IsFinite(Attacker->Health)||Attacker->Health<=0.f||Attacker->bBoss
     ||Attacker->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))
     ||Attacker->ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))))return;
 const float Now=GetWorld()->GetTimeSeconds();
 // Must follow the successful reward in this same committed attack.
 if(!FMath::IsFinite(Now)||Now<0.f||LastPerfectDodgeRewardAt!=Now)return;
 DodgeExecutionTarget=Attacker;
 DodgeExecutionUntil=Now+1.25f;
}

bool AMoonfallHeroPawn::ApplyMoonfallDodgeOnlyDamageFrom(float Amount, const FVector& SourceLocation) {
 // Invulnerability from timed dodges still wins; only blocking and parrying
 // are bypassed. Restore the scoped state before returning to the caller.
 TGuardValue<bool> DodgeOnlyGuard(bIncomingDamageDodgeOnly, true);
 return ApplyMoonfallDamageFrom(Amount, SourceLocation);
}

bool AMoonfallHeroPawn::ApplyDirectionalSwordDamageFrom(float Amount, const FVector& SourceLocation, int32 Angle) {
 TGuardValue<int32> AngleGuard(IncomingSwordAngle, MoonfallOmniattack::ValidAngle(Angle) ? Angle : -1);
 return ApplyMoonfallDamageFrom(Amount, SourceLocation);
}

bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom(float Amount, const FVector& SourceLocation) {
 if (SourceLocation.ContainsNaN()) return false;
 TGuardValue<bool> ParryResultGuard(bLastIncomingHitParried, false);
 TGuardValue<FVector> SourceGuard(IncomingDamageSource, SourceLocation);
 TGuardValue<bool> HasSourceGuard(bHasIncomingDamageSource, true);
 ApplyMoonfallDamage(Amount);
 return bLastIncomingHitParried;
}

bool AMoonfallHeroPawn::ApplyMoonfallDamageFromMeasured(float Amount,const FVector& SourceLocation,float& ActualDamage,bool bRelicContact,int32 RelicProfile,FName* GuardFeedback) {
 ActualDamage=0.f;
 if(GuardFeedback)*GuardFeedback=NAME_None;
 TGuardValue<FName*> GuardResult(PendingIncomingGuardFeedback,GuardFeedback);
 TGuardValue<bool> RelicGuard(bPendingIncomingRelicContact,bRelicContact);
 TGuardValue<int32> RelicProfileGuard(PendingIncomingRelicProfile,bRelicContact?RelicProfile:0);
 TGuardValue<float*> ResultGuard(PendingIncomingDamageResult,&ActualDamage);
 return ApplyMoonfallDamageFrom(Amount, SourceLocation);
}

bool AMoonfallHeroPawn::ApplyMoonfallDodgeOnlyDamageFromMeasured(float Amount,const FVector& SourceLocation,float& ActualDamage) {
 ActualDamage=0.f;
 TGuardValue<float*> ResultGuard(PendingIncomingDamageResult,&ActualDamage);
 return ApplyMoonfallDodgeOnlyDamageFrom(Amount,SourceLocation);
}
bool AMoonfallHeroPawn::ApplyDirectionalSwordDamageFromMeasured(float Amount,const FVector& SourceLocation,int32 Angle,float& ActualDamage,FName* GuardFeedback) {
 ActualDamage=0.f;
 if(GuardFeedback)*GuardFeedback=NAME_None;
 TGuardValue<FName*> GuardResult(PendingIncomingGuardFeedback,GuardFeedback);
 TGuardValue<float*> ResultGuard(PendingIncomingDamageResult,&ActualDamage);
 return ApplyDirectionalSwordDamageFrom(Amount,SourceLocation,Angle);
}

float AMoonfallHeroPawn::GetEquipmentArmorMitigation(bool bIncludeShield) const
{
 const int32 OwnedArmorCode = GetEquipmentSlotCode(1);
 const float ShieldProtection=bIncludeShield?GetEquippedShieldProtection():0.f;
 const auto Runes=GetEquippedRuneBonuses();
 const float Base=MoonfallAttributes::EquipmentMitigation(ValidEquippedTier(OwnedArmorCode, 1),
   ValidEquippedTraitRarity(OwnedArmorCode, 1, 2) > 0.f,
   ValidEquippedRarity(OwnedArmorCode, 1), GetVersatilityBonus(),
   GetSetPieceCount(2), HasLegendaryPerk(1), ShieldProtection);
 return FMath::Min(MoonfallAttributes::EquipmentArmorCeiling,Base+(Runes.ProtectionBps+Runes.GuardianBps)*0.0001f);
}
 
void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount) {
 // Claim the result sink before any validation or synchronous event. A
 // nested hit gets its own result, never this outer call's stack storage.
 float* const ActualDamageResult=PendingIncomingDamageResult;
 PendingIncomingDamageResult=nullptr;
 FName* const GuardFeedbackResult=PendingIncomingGuardFeedback;
 PendingIncomingGuardFeedback=nullptr;
 if(GuardFeedbackResult)*GuardFeedbackResult=NAME_None;
 // Consume the cosmetic flag before any synchronous callbacks can deal nested damage.
 const bool bRelicContact=bPendingIncomingRelicContact;
 const int32 RelicProfile=PendingIncomingRelicProfile;
 bPendingIncomingRelicContact=false;
 PendingIncomingRelicProfile=0;
 if(ActualDamageResult)*ActualDamageResult=0.f;
 // Consume per-impact metadata before callbacks can cause another damage event.
 const int32 GuardAngle = bHasIncomingDamageSource && !bIncomingDamageDodgeOnly ? IncomingSwordAngle : -1;
 IncomingSwordAngle = -1;
 // Reject invalid hero vitals and damage before guard math or HUD updates.
 if (Health <= 0.f || !FMath::IsFinite(Health) || !FMath::IsFinite(MaxHealth)
     || MaxHealth <= 0.f || !FMath::IsFinite(Amount) || Amount <= 0.f || !GetWorld()) return;
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(DamageImmunityUntil)
     || GetWorld()->GetTimeSeconds() < DamageImmunityUntil) return;
 // Measure this impact at its actual health mutation, after synchronous defense callbacks.
 // Ward armor affix provides a small, capped flat mitigation bonus.
 const float ArmorMitigation=GetEquipmentArmorMitigation();
 const bool bRacialWard = bRaceChosen && (RaceId == 3 || RaceId == 7 || RaceId == 8)
   && Now < RacePowerActiveUntil;
 const float ArmoredDamage = bApplyingDrowningDamage ? Amount : Amount * (1.f - ArmorMitigation) * (bRacialWard ? 0.85f : 1.f);
 float DamageAfterGuard = ArmoredDamage;
 const TWeakObjectPtr<UWorld> DefenseWorld=GetWorld();
 const uint32 DefenseEpoch=SpellFXEpoch;
 const uint32 DefenseCombatEpoch=CombatLifecycleEpoch;
 const FVector DefensePoint=GetActorLocation()+FVector::UpVector*65.f;
 float ConfirmedBlocked=0.f;
 bool bConfirmedGuardBreak=false;
 // Enemy attacks must come from the front 150-degree guard cone.
 // Older environment damage with no provided origin retains its guard behavior.
 // Guard follows the hero mesh/actor facing, not the orbiting camera.
 // Movement currently orients the character independently of view yaw.
 const FVector GuardForward = GetActorForwardVector().GetSafeNormal2D();
 const FVector ToSource = (IncomingDamageSource - GetActorLocation()).GetSafeNormal2D();
 const bool bFrontAttack = !bHasIncomingDamageSource || ToSource.IsNearlyZero()
  || FVector::DotProduct(GuardForward, ToSource) >= 0.258819f;
 // Heavy attacks exert greater guard pressure. Invalid tuning values fail closed.
 const bool bValidGuardCost = FMath::IsFinite(GuardStaminaCost) && GuardStaminaCost >= 0.f
     && FMath::IsFinite(GuardImpactStaminaScale) && GuardImpactStaminaScale >= 0.f;
 const float HitGuardCost = bValidGuardCost && FMath::IsFinite(MaxStamina) && MaxStamina > 0.f
     ? GuardStaminaCost + FMath::Clamp(ArmoredDamage * FMath::Min(GuardImpactStaminaScale, 1.f), 0.f, MaxStamina)
     : 0.f;
 // Perfect timing negates impact stamina altogether. The guard stance
 // still costs stamina while held, and normal blocks retain heavy-hit pressure.
 // Perfect parries are deliberate responses to a known, front-facing
 // attacker. Environmental damage without a source may still be blocked.
 const bool bPerfectParry = !bIncomingDamageDodgeOnly && bGuarding && bHasIncomingDamageSource && bFrontAttack
     && FMath::IsFinite(ParryWindowEndsAt) && FMath::IsFinite(NextParryAt)
     && Now <= ParryWindowEndsAt && Now <= NextParryAt;
 // Assisted guard matches the incoming direction without another key.
 // Heavy high/low strikes exert distinct stamina pressure; perfect timing is unchanged.
 const float RequiredGuardCost = bPerfectParry ? 0.f :
     HitGuardCost * MoonfallOmniattack::GuardCostScale(GuardAngle);
 if (!bIncomingDamageDodgeOnly && bGuarding && bFrontAttack && !bOptionsOpen
     && FMath::IsFinite(Stamina) && FMath::IsFinite(MaxStamina) && MaxStamina > 0.f
     && bValidGuardCost && FMath::IsFinite(RequiredGuardCost)
     && Stamina >= RequiredGuardCost) {
  // Successful blocks and parries both count as active combat.
  CombatRecoveryEndsAt = FMath::Max(
       FMath::IsFinite(CombatRecoveryEndsAt) ? CombatRecoveryEndsAt : 0.f,
       Now + (FMath::IsFinite(CombatRecoverySeconds)
      ? FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f));
  // Physical defense uses the same stamina pool as sprinting and dodging.
  Stamina = FMath::Clamp(Stamina - RequiredGuardCost, 0.f, MaxStamina);
  // Guard impacts cannot shorten an existing dodge/sprint recovery delay.
  StaminaRegenStartsAt = FMath::Max(FMath::IsFinite(StaminaRegenStartsAt) ? StaminaRegenStartsAt : Now, Now + 0.8f);
  if (bPerfectParry) {
   // Perfect timing returns a small amount of mana as well as stamina.
   if (FMath::IsFinite(Mana) && FMath::IsFinite(MaxMana) && MaxMana > 0.f
       && FMath::IsFinite(PerfectParryManaReward) && PerfectParryManaReward > 0.f)
    Mana = FMath::Clamp(Mana + FMath::Clamp(PerfectParryManaReward, 0.f, 15.f), 0.f, MaxMana);
   bLastIncomingHitParried = bHasIncomingDamageSource;
   DamageAfterGuard = 0.f;
   ParryWindowEndsAt = -1.f;
   // Malformed tuning must not preserve a previous counterattack window.
   ParryCounterUntil = -1.f;
   if (FMath::IsFinite(ParryCounterWindowSeconds) && ParryCounterWindowSeconds > 0.f)
    ParryCounterUntil = Now + FMath::Clamp(ParryCounterWindowSeconds, 0.f, 5.f);
   if (FMath::IsFinite(PerfectParryStaminaReward) && PerfectParryStaminaReward > 0.f)
    Stamina = FMath::Clamp(Stamina + PerfectParryStaminaReward, 0.f, MaxStamina);
  } else {
   DamageAfterGuard *= 0.4f;
  }
  ConfirmedBlocked=ArmoredDamage-DamageAfterGuard;
  OnGuardImpact(ArmoredDamage - DamageAfterGuard, bPerfectParry);
  // Blueprint feedback may synchronously defeat or destroy the defending pawn.
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()
      || !FMath::IsFinite(Health) || Health <= 0.f) return;
  if (MoonfallOmniattack::ValidAngle(GuardAngle))
   OnDirectionalGuardImpact(GuardAngle, bPerfectParry);
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()
      || !FMath::IsFinite(Health) || Health <= 0.f) return;
  if (Stamina < GuardStaminaCost && bGuarding) {
   bConfirmedGuardBreak=true;
   BreakGuard();
  }
 } else if (!bIncomingDamageDodgeOnly && bGuarding && bFrontAttack) {
  // Insufficient stamina breaks guard without granting free damage reduction.
  bConfirmedGuardBreak=true;
  BreakGuard();
 }
 // Defense callbacks may synchronously defeat or destroy the hero.
 if (IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)
     || Health <= 0.f || !FMath::IsFinite(DamageAfterGuard) || DamageAfterGuard < 0.f) return;
 const float PreviousHealth = Health;
 Health = FMath::Max(0.f, Health - DamageAfterGuard);
 // Taking actual health damage interrupts the perfect-parry offensive opening.
 // Fully blocked/parried hits leave it intact.
 const float DamageTaken = PreviousHealth - Health;
 if(ActualDamageResult)*ActualDamageResult=FMath::IsFinite(DamageTaken)&&DamageTaken>0.f?DamageTaken:0.f;
 if (DamageTaken > 0.f) {
  LastRealDamageAt = Now; // Real HP damage only; not a parry, miss or blocked blow.
  PerfectDodgeWindowStartedAt = -1.f;
  PerfectDodgeWindowUntil = -1.f;
  CancelExecutionPresentation();
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  DodgeExecutionTarget.Reset();
  DodgeExecutionUntil=-1.f;
  CombatRecoveryEndsAt = FMath::Max(
       FMath::IsFinite(CombatRecoveryEndsAt) ? CombatRecoveryEndsAt : 0.f,
       Now + (FMath::IsFinite(CombatRecoverySeconds)
       ? FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f));
  // Prevent immediate menu healing after taking combat damage.
  MenuHealthRegenStartsAt = Now + (FMath::IsFinite(MenuHealthRegenDelaySeconds)
       ? FMath::Clamp(MenuHealthRegenDelaySeconds, 0.f, 10.f) : 3.f);
  ParryCounterUntil = -1.f;
  // Only real health damage cancels a queued follow-up sword attack.
  // Fully blocked and parried hits leave the queue untouched.
  DodgeBuffer.Clear();
  BufferedDodgeDirection = FVector::ZeroVector;
  SwordBuffer.Clear();
  // A real injury breaks the aggressive momentum chain. Parries and blocks
  // still preserve it, so defensive skill matters.
  FinisherMomentumUntil = -1.f;
  HitComboStage = 0;
  LastHitComboTarget.Reset();
  LastSuccessfulHitAt = -100.f;
 }
 if (Health <= 0.f) {
  ReleaseBackpackPointer();
  CloseResidentContext();
  // Closing dialogue may synchronously respawn or destroy the hero.
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||Health>0.f)return;
  WaterVerticalIntent = 0;
  DrowningExposureSeconds = 0.f;
  WaterTonicRemaining = 0.f;
  // Prevent lingering movement/jump input from carrying through defeat.
  StopJumping();
  if (GetCharacterMovement()) GetCharacterMovement()->StopMovementImmediately();
  // Clear any held sprint so a later respawn cannot inherit it.
  EndSprint();
  EndGuard();
  RecentCompanionAssistTarget.Reset();RecentCompanionAssistHitAt=-100.f;
  // Defeat also closes the 141-node constellation. Without this, its HUD
  // can cover defeat and lock movement after the next shrine respawn.
  bTalentWebOpen = false;
  bTalentRespecArmed = false;
  // Defeat clears every gameplay menu so the death/respawn screen stays visible.
  bInventoryOpen = false;
  ClearRingNavigationFocus();
  ClearRingPointerDrag();
  CloseInventorySearch();
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||Health>0.f)return;
  bCharacterStatsOpen = false;
  bCharacterRacePageOpen = false;
  bCharacterRepPageOpen = false;
  bCharacterProfessionsPageOpen = false;
  bSpellBookOpen = false;
  bOptionsOpen = false;
  CharacterExitArmedAt=-1.0;CharacterSaveStatus.Reset();
  bCelestialWaitOpen=false;CelestialWaitStatus.Reset();
  bAtlasOpen = false;
  bQuestLogOpen = false; bJourneyPageOpen=false; JourneyMenuSelection=0; JourneyMenuFeedback.Reset();
  QuestLogSelection = 0;
  bInventoryScrollbarDragging = false;
  AtlasDiscoveredShrineLocations.Reset();
  AtlasDiscoveredShrineNames.Reset();
  bAtlasHasActiveRespawnShrineLocation = false;
  if (APlayerController* PC = Cast<APlayerController>(Controller))
   PC->bShowMouseCursor = false;
 }
 if (Health <= 0.f || !FMath::IsFinite(Health) || bReduceMotion) {
  ImpactCameraOffset = 0.f;
  LastOffensiveImpactAt = -100.f;
 } else if (FMath::IsFinite(DamageTaken) && DamageTaken > 0.f) {
  const float SafeImpulse = FMath::IsFinite(ImpactCameraOffset)
      ? FMath::Clamp(ImpactCameraOffset, 0.f, 24.f) : 0.f;
  ImpactCameraOffset = FMath::Clamp(SafeImpulse + FMath::Min(DamageTaken * 0.5f, 18.f), 0.f, 24.f);
 }
 if (DamageTaken>0.f && FMath::IsFinite(DamageTaken))
  BugBreadcrumbs.Record(MoonfallDiagnostics::EEvent::DamageTaken,FPlatformTime::Seconds());
 OnDamageImpact(DamageTaken);
 // Impact feedback may destroy the pawn or replace it during a transition.
 if(IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld())
  OnHealthChanged(Health, MaxHealth);
 // Publish optional defensive contact only after the damage transaction.
 // No damage changes, extra parry/dodge publication, or cue on respawn.
 const auto GuardCue=MoonfallAttackOutcome::GuardCue(ConfirmedBlocked,bPerfectParry,bConfirmedGuardBreak);
 if(GuardCue!=MoonfallAttackOutcome::EGuardCue::None&&IsValid(this)&&!IsActorBeingDestroyed()
     &&DefenseWorld.IsValid()&&GetWorld()==DefenseWorld.Get()&&DefenseEpoch==SpellFXEpoch
     &&IsCombatLifecycleCurrent(DefenseCombatEpoch)){
  if(GuardFeedbackResult)*GuardFeedbackResult=FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::GuardCueName(GuardCue)));
  else TryPlayEnemyContactFeedback(FName(UTF8_TO_TCHAR(MoonfallAttackOutcome::GuardCueName(GuardCue))),DefensePoint,bRelicContact,RelicProfile);
 }
}


void AMoonfallHeroPawn::CycleGraphicsQuality() {
 if (!GEngine) return;
 UGameUserSettings* Settings = GEngine->GetGameUserSettings();
 if (!Settings) return;
 const int32 CurrentQuality=Settings->GetOverallScalabilityLevel();
 const int32 Next = CurrentQuality<0||CurrentQuality>3 ? 0 : (CurrentQuality + 1) % 4;
 float Scale=100.f,Normalized=0.f,MinScale=50.f,MaxScale=100.f;
 Settings->GetResolutionScaleInformationEx(Scale,Normalized,MinScale,MaxScale);
 Settings->SetOverallScalabilityLevel(Next);
 float AppliedScale=100.f;
 Settings->GetResolutionScaleInformationEx(AppliedScale,Normalized,MinScale,MaxScale);
 if(FMath::IsFinite(Scale)&&FMath::IsFinite(MinScale)&&FMath::IsFinite(MaxScale)&&MinScale<=MaxScale)
  Settings->SetResolutionScaleValueEx(FMath::Clamp(Scale,MinScale,MaxScale));
 BugBreadcrumbs.Record(MoonfallDiagnostics::EEvent::GraphicsChanged,FPlatformTime::Seconds());
 PerformanceAudit.Reset();
 StageAudit.Reset();
 StageAuditWarmupUntil=FPlatformTime::Seconds()+1.0;
 Settings->ApplySettings(false);
 Settings->SaveSettings();
}
void AMoonfallHeroPawn::ToggleDisplayMode() {
 if (!GEngine) return;
 UGameUserSettings* Settings = GEngine->GetGameUserSettings();
 if (!Settings) return;
 const EWindowMode::Type Next = Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen;
 Settings->SetFullscreenMode(Next);
 BugBreadcrumbs.Record(MoonfallDiagnostics::EEvent::GraphicsChanged,FPlatformTime::Seconds());
 PerformanceAudit.Reset();
 StageAudit.Reset();
 StageAuditWarmupUntil=FPlatformTime::Seconds()+1.0;
 Settings->ApplySettings(false);
 Settings->SaveSettings();
}

void AMoonfallHeroPawn::SelectCharacterReputation(int32 FactionIndex)
{
 // Selection is strictly read-only and only valid while C -> Reputation is open.
 if (FactionIndex < 0 || FactionIndex >= 5
     || !bInventoryOpen || !bCharacterStatsOpen || !bCharacterRepPageOpen
     || bOptionsOpen || Health <= 0.f || !FMath::IsFinite(Health)) return;
 CharacterRepSelection = FactionIndex;
}

bool AMoonfallHeroPawn::HasWaterProfessionsPage() const
{
 return bPersistentSaveWritesBlocked && GetWorld()
     && GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()
     && UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("DeepWatersPreview");
}

void AMoonfallHeroPawn::StepProfessionScroll(int32 Direction) {
 if(!bInventoryOpen||!bCharacterStatsOpen||!bCharacterProfessionsPageOpen||!HasWaterProfessionsPage()||bOptionsOpen) return;
 int32 W=0,H=0;
 if(const auto* PC=Cast<APlayerController>(Controller)) PC->GetViewportSize(W,H);
 const auto CharacterViewport=MoonfallMenuScale::Viewport(float(W),float(H));
 const float PanelH=FMath::Min(860.f,FMath::Max(280.f,CharacterViewport.Height-24.f));
 ProfessionScroll=MoonfallProfessionUI::Step(ProfessionScroll,MoonfallProfessionUI::Rows(PanelH),Direction);
}
void AMoonfallHeroPawn::StepCharacterPage(int32 Direction)
{
 const int32 Count=HasWaterProfessionsPage()?4:3;
 const int32 Current=bCharacterProfessionsPageOpen&&Count==4?3:bCharacterRepPageOpen?2:bCharacterRacePageOpen?1:0;
 SelectCharacterPage((Current+(Direction<0?Count-1:1))%Count);
}

void AMoonfallHeroPawn::SelectCharacterPage(int32 Page)
{
 // Read-only navigation. Reject invalid pages and hidden/defeated modals.
 if (Page < 0 || Page > (HasWaterProfessionsPage()?3:2) || !bCharacterStatsOpen || !bInventoryOpen
     || bOptionsOpen || Health <= 0.f || !FMath::IsFinite(Health)) return;
 WardrobeRevealUntil=-1.0;
 bCharacterRacePageOpen = Page == 1;
 bCharacterRepPageOpen = Page == 2;
 if(Page==3&&!bCharacterProfessionsPageOpen) ProfessionScroll=0;
 bCharacterProfessionsPageOpen = Page == 3;
}

void AMoonfallHeroPawn::ToggleCharacterRacePage()
{
 // C cycles combined Attributes & Gear -> Ancestry -> Reputation -> Attributes.
 StepCharacterPage(1);
}

void AMoonfallHeroPawn::ToggleCharacterStats()
{
 if(HandleMasterMenuShortcut(MoonfallMasterMenu::Character))return;
 bRunePanelOpen=false;
 if (bTalentWebOpen) return;
 if (bOptionsOpen || Health <= 0.f || !FMath::IsFinite(Health)) return;
 // The C character sheet must open directly, without first pressing B.
 // Reuse inventory opening to apply its movement, mouse and modal cleanup.
 if (!bInventoryOpen) {
  ToggleInventory();
  if (!bInventoryOpen) return;
  bCharacterStatsOpen = true;
  bCharacterRacePageOpen = false;
  bCharacterRepPageOpen = false;
  bCharacterProfessionsPageOpen = false;
  return;
 }
 // C stays the character shortcut: first press opens Attributes, subsequent
 // presses cycle the three combined Stats & Gear, Ancestry and Reputation pages.
 if (bCharacterStatsOpen) { ToggleCharacterRacePage(); return; }
 bCharacterStatsOpen = true;
 bCharacterRacePageOpen = false;
  bCharacterRepPageOpen = false;
  bCharacterProfessionsPageOpen = false;
 bSpellBookOpen = false;
 bInventoryScrollbarDragging = false;
}

int32 AMoonfallHeroPawn::GetMoralityPathQuestProgress(int32 Path) const {
 namespace J=MoonfallQuestJournal;
 using MoonfallWorldPolicy::MoralityChoice;
 if(Path<0||Path>=J::PathCount||!IsCompanionPartyRestoreReady())return INDEX_NONE;
 // A fixed catalogue, never a world scan or an unbounded ledger traversal.
 struct FPathKeys { FName Resident,Dialogue,Contract; };
 static const auto Keys=[] {
  TArray<FPathKeys> Out;
  Out.Reserve(J::ResidentCount);
  for(const auto& Entry:J::Residents){
   const FString Id=UTF8_TO_TCHAR(Entry.Id);
   Out.Add({FName(*Id),FName(*FString::Printf(TEXT("Dialogue.%s"),*Id)),FName(*FString::Printf(TEXT("Contract.%s"),*Id))});
  }
  return Out;
 }();
 int32 Progress=0;
 for(const auto& Key:Keys){
  const int32* Choice=ResolvedMoralityChoices.Find(Path==2?Key.Contract:Key.Dialogue);
  if(!Choice)continue;
  const bool bAid=*Choice==static_cast<int32>(MoralityChoice::Generosity)
       ||*Choice==static_cast<int32>(MoralityChoice::Mercy)
       ||*Choice==static_cast<int32>(MoralityChoice::ProtectSettlement);
  const bool bThreat=*Choice==static_cast<int32>(MoralityChoice::Cruelty);
  const bool bService=*Choice==static_cast<int32>(MoralityChoice::HelpResident)
       &&Path==2&&GetResidentQuestState(Key.Resident)==2;
  if((Path==0&&bAid)||(Path==1&&bThreat)||bService)++Progress;
  if(Progress>=J::PathTarget(Path))return J::PathTarget(Path);
 }
 return Progress;
}
int32 AMoonfallHeroPawn::GetActiveDiplomaticQuest() const {
 if(!IsCompanionPartyRestoreReady()||!MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,
    static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask)))return INDEX_NONE;
 return MoonfallQuestJournal::NextDiplomaticQuest(RegionalTreatyMask);
}
MoonfallQuestJournal::FMask AMoonfallHeroPawn::GetActiveQuestMask() const {
 namespace J=MoonfallQuestJournal;
 namespace W=MoonfallWorldQuest;
 J::FMask Mask{};
 static const auto Keys=[] {
  TArray<FName> Out;
  for(const auto& Entry:J::Residents) Out.Add(FName(UTF8_TO_TCHAR(Entry.Id)));
  return Out;
 }();
 for(int I=0;I<J::ResidentCount;++I)
  if(GetResidentQuestState(Keys[I])==1) Mask.Add(I);
 for(int Zone=0;Zone<W::ZoneCount;++Zone) {
  int Seen=0,Won=0;
  for(int Dungeon=0;Dungeon<5;++Dungeon) {
   Seen+=HasDiscoveredDungeon(Zone,Dungeon)?1:0;
   Won+=HasDefeatedDungeonBoss(Zone,Dungeon)?1:0;
  }
  if(Seen<5) Mask.Add(J::ResidentCount+Zone*2);
  if(Seen>0&&Won<5) Mask.Add(J::ResidentCount+Zone*2+1);
 }
 const int Path=J::PathForAlignment(MoralityAlignment);
 if(J::PathActive(Path,MoralityAlignment,GetMoralityPathQuestProgress(Path)))Mask.Add(J::PathStart+Path);
 const int Diplomatic=GetActiveDiplomaticQuest();
 if(Diplomatic>=0)Mask.Add(J::DiplomacyStart+Diplomatic);
 return Mask;
}
MoonfallQuestJournal::FMask AMoonfallHeroPawn::GetTrackedQuestMask() const {
 namespace J=MoonfallQuestJournal;
 namespace W=MoonfallWorldQuest;
 if(bManualQuestTracking) return ManualQuestMask&GetActiveQuestMask();
 static const auto Keys=[] {
  TArray<FName> Out;
  for(const auto& Entry:J::Residents) Out.Add(FName(UTF8_TO_TCHAR(Entry.Id)));
  return Out;
 }();
 int States[J::ResidentCount]{};
 for(int I=0;I<J::ResidentCount;++I) States[I]=GetResidentQuestState(Keys[I]);
 const auto C=J::Summarize(States,J::ResidentCount,Salvage);
 int Seen[W::ZoneCount]{},Won[W::ZoneCount]{};
 for(int Z=0;Z<W::ZoneCount;++Z)
  for(int D=0;D<5;++D) {
   Seen[Z]+=HasDiscoveredDungeon(Z,D)?1:0;
   Won[Z]+=HasDefeatedDungeonBoss(Z,D)?1:0;
  }
 const FVector Location=GetActorLocation();
 const int LocalRegion=Location.ContainsNaN()?-1:MoonfallLivingSimulation::RegionFromWorldX(Location.X);
 const bool bLocalGoal=J::HasLocalGoal(Seen,Won,LocalRegion);
 const int ResidentSlots=J::ResidentTrackingSlots(C,bLocalGoal);
 const int LocalReserve=bLocalGoal&&ResidentSlots<J::MaxTracked?1:0;
 const int Path=J::PathForAlignment(MoralityAlignment);
 const bool bTrackPath=ResidentSlots+LocalReserve<J::MaxTracked&&J::PathActive(Path,MoralityAlignment,GetMoralityPathQuestProgress(Path));
 const int Diplomatic=GetActiveDiplomaticQuest();
 const bool bTrackDiplomatic=Diplomatic>=0&&ResidentSlots+LocalReserve+(bTrackPath?1:0)<J::MaxTracked;
 const auto G=W::Select(Seen,Won,W::MaxVisible-ResidentSlots-(bTrackPath?1:0)-(bTrackDiplomatic?1:0),LocalRegion);
 J::FMask Mask{};
 for(int I=0;I<ResidentSlots;++I) Mask.Add(C.TrackedIndices[I]);
 if(bTrackPath)Mask.Add(J::PathStart+Path);
 if(bTrackDiplomatic)Mask.Add(J::DiplomacyStart+Diplomatic);
 for(int I=0;I<G.Count;++I) Mask.Add(J::ResidentCount+G.Indices[I]);
 return Mask;
}
void AMoonfallHeroPawn::ToggleQuestLog() {
 if(HandleMasterMenuShortcut(MoonfallMasterMenu::Quests))return;
 if(IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||bOptionsOpen||bTalentWebOpen) return;
 if(!bAtlasOpen) {
  ToggleAtlas();
  if(!bAtlasOpen) return;
  bQuestLogOpen=true;
 } else bQuestLogOpen=!bQuestLogOpen;
 bJourneyPageOpen=false;
 JourneyMenuFeedback.Reset();
 QuestLogSelection=0;
}
void AMoonfallHeroPawn::ToggleJourneyPage(){
 if(!bAtlasOpen||!bQuestLogOpen||bOptionsOpen||IsActorBeingDestroyed()||Health<=0.f||!FMath::IsFinite(Health))return;
 bJourneyPageOpen=!bJourneyPageOpen;
 JourneyMenuSelection=bJourneyPageOpen?MoonfallJourneyUI::FirstAvailable(GetJourneyAvailableMask()):0;
 JourneyMenuFeedback.Reset();
}
void AMoonfallHeroPawn::ConfirmJourneySelection(){
 if(!bJourneyPageOpen||!bAtlasOpen||!bQuestLogOpen)return;
 JourneyMenuSelection=FMath::Clamp(JourneyMenuSelection,0,8);
 if(!GetJourneyRewardCode(JourneyMenuSelection/3,JourneyMenuSelection%3)){
  JourneyMenuFeedback=TEXT("Milestone locked or already claimed");return;
 }
 if(!HasBagRoom()){JourneyMenuFeedback=TEXT("Bag full - free a slot");return;}
 JourneyMenuFeedback=ClaimJourneyReward(JourneyMenuSelection/3,JourneyMenuSelection%3)
  ?TEXT("Reward saved to bag"):TEXT("Claim unavailable - no reward spent");
}
void AMoonfallHeroPawn::StepQuestLog(int32 Direction) {
 if(!bAtlasOpen||!bQuestLogOpen||(Direction!=1&&Direction!=-1)) return;
 if(bJourneyPageOpen){JourneyMenuSelection=MoonfallJourneyUI::Step(JourneyMenuSelection,Direction*3);JourneyMenuFeedback.Reset();return;}
 const int Last=FMath::Max(0,MoonfallQuestJournal::Count(GetActiveQuestMask())-1);
 QuestLogSelection=FMath::Clamp(FMath::Clamp(QuestLogSelection,0,Last)+Direction,0,Last);
}
void AMoonfallHeroPawn::StepQuestLogPage(int32 Direction) {
 if (!bAtlasOpen || !bQuestLogOpen || bOptionsOpen || IsActorBeingDestroyed()
     || !FMath::IsFinite(Health) || Health<=0.f || (Direction!=-1 && Direction!=1)) return;
 const auto* PC=Cast<APlayerController>(Controller);
 if (!PC) return;
 int32 ViewW=0, ViewH=0;
 PC->GetViewportSize(ViewW,ViewH);
 if (ViewW<300 || ViewH<240) return;
 if(bJourneyPageOpen){JourneyMenuSelection=MoonfallJourneyUI::Step(JourneyMenuSelection,Direction);JourneyMenuFeedback.Reset();return;}
 namespace J=MoonfallQuestJournal;
 const auto AtlasViewport=MoonfallMenuScale::Viewport(float(ViewW),float(ViewH));
 QuestLogSelection=J::SelectPage(QuestLogSelection,J::PageRows(AtlasViewport.Height),
     J::Count(GetActiveQuestMask()),Direction);
}
void AMoonfallHeroPawn::ToggleSelectedQuestTracking() {
 if(!bAtlasOpen||!bQuestLogOpen||Health<=0.f||!FMath::IsFinite(Health)) return;
 if(bJourneyPageOpen){ConfirmJourneySelection();return;}
 namespace J=MoonfallQuestJournal;
 const auto Active=GetActiveQuestMask();
 const int Count=J::Count(Active);
 if(Count<=0) return;
 QuestLogSelection=FMath::Clamp(QuestLogSelection,0,Count-1);
 const int Id=J::EntryAt(Active,QuestLogSelection);
 if(Id<0) return;
 const auto Before=GetTrackedQuestMask();
 const auto After=J::Toggle(Before,Active,Id);
 // An unsuccessful attempt to track an eighth quest must not disable auto tracking.
 if(After==Before) return;
 ManualQuestMask=After;
 bManualQuestTracking=true;
}
void AMoonfallHeroPawn::ResetQuestTracking() {
 if(!bAtlasOpen||!bQuestLogOpen||bJourneyPageOpen) return;
 bManualQuestTracking=false;
 ManualQuestMask={};
}
void AMoonfallHeroPawn::ToggleAtlasChronicleFocus() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(bInventoryOpen&&!bCharacterStatsOpen&&!bSpellBookOpen){CycleInventoryRarityFilter();return;}
 // Tab / R3 belongs to the Atlas reader; talent branches use their own controls.
 if (bTalentWebOpen) return;
 // Tab remains the Atlas Chronicle shortcut and NEVER changes C pages.
 if (!bAtlasOpen || Health <= 0.f || bOptionsOpen) return;
 if (bQuestLogOpen) { ToggleJourneyPage(); return; }
 ResetStrongholdTravelSelection();
 bAtlasChronicleFocus = !bAtlasChronicleFocus;
 // An untouched selection follows the recommended revealed chapter. Once a
 // chapter tab is selected, it stays readable until the region changes.
 if (bAtlasChronicleFocus && AtlasChronicleChapter < 0) {
  const auto State = MoonfallChronicle::Summarize(
    FMath::Clamp(AtlasSelectedRegion, 0, 5),
    static_cast<uint32>(DiscoveredDungeonMask),
    static_cast<uint32>(DefeatedDungeonBossMask));
  AtlasChronicleChapter = State.Valid ? State.FeaturedBeat : 0;
 }
}
void AMoonfallHeroPawn::StepAtlasChronicle(int32 Direction) {
 if (!bAtlasOpen || !bAtlasChronicleFocus || (Direction != -1 && Direction != 1)) return;
 const auto State = MoonfallChronicle::Summarize(
   FMath::Clamp(AtlasSelectedRegion, 0, 5),
   static_cast<uint32>(DiscoveredDungeonMask),
   static_cast<uint32>(DefeatedDungeonBossMask));
 AtlasChronicleChapter = MoonfallChronicleUI::NextChapter(
   AtlasChronicleChapter, State.Valid ? State.FeaturedBeat : 0, Direction,
   MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask))!=nullptr);
}
namespace {
 void NotifyGuardModalEntry(const AMoonfallHeroPawn* Hero){
  if(!IsValid(Hero)||!Hero->GetWorld()||!Hero->HasAuthority())return;
  if(auto* Mode=Hero->GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
   Mode->CancelGuardWarningForModalEntry(Hero);
 }
}
namespace {
 const TCHAR* StrongholdShrineIds[6]={TEXT("waystation_ashen"),TEXT("waystation_moonveil"),TEXT("waystation_hollows"),TEXT("waystation_foundry"),TEXT("waystation_frost"),TEXT("waystation_eclipse")};
}
bool AMoonfallHeroPawn::IsStrongholdTravelUnlocked(int32 Zone) const {
 return Zone>=0&&Zone<6&&IsCompanionPartyRestoreReady()&&GetDefeatedDungeonBossCount(Zone)==5
   &&HasDiscoveredShrine(FName(StrongholdShrineIds[Zone]));
}
bool AMoonfallHeroPawn::CanRequestStrongholdTravel(int32 Zone) const {
 const auto* Movement=GetCharacterMovement();
 return !(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||!IsLocallyControlled()
    ||GetNetMode()!=NM_Standalone||UGameplayStatics::GetPlayerPawn(this,0)!=this
    ||!bAtlasOpen||bAtlasChronicleFocus||HasWaterProfessionsPage()||bQuestLogOpen||bOptionsOpen||bInventoryOpen||bTalentWebOpen||bResidentContextOpen
    ||FocusedResident.IsValid()||bWaterSwimming||bPersistentSaveWritesBlocked
    ||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||bMerchantSaleInProgress
    ||bRespawnInProgress||bCelestialWaitOpen||bCelestialWaitInProgress||bSpellBookOpen
    ||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen||bCharacterProfessionsPageOpen||bRunePanelOpen
    ||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||!IsValid(Movement)||!Movement->IsMovingOnGround()
    ||IsRecentlyInCombatForAmbientAI()||!IsStrongholdTravelUnlocked(Zone));
}
bool AMoonfallHeroPawn::IsStrongholdTravelArmed() const {
 return CanRequestStrongholdTravel(AtlasSelectedRegion)&&MoonfallStrongholdTravel::Phase(
    AtlasSelectedRegion,PendingStrongholdTravelZone,FPlatformTime::Seconds(),StrongholdTravelConfirmAt)
    !=MoonfallStrongholdTravel::Confirmation::Unarmed;
}
void AMoonfallHeroPawn::ResetStrongholdTravelSelection(){
 PendingStrongholdTravelZone=INDEX_NONE;StrongholdTravelConfirmAt=0.0;
 StrongholdTravelStatus.Reset();StrongholdTravelStatusZone=INDEX_NONE;StrongholdTravelStatusUntil=0.0;
}
FString AMoonfallHeroPawn::GetStrongholdTravelLabel(int32 Zone) const {
 if(Zone<0||Zone>=6)return TEXT("TRAVEL LOCKED");
 if(!IsCompanionPartyRestoreReady())return TEXT("LOADING PROGRESS");
 const int32 Victories=GetDefeatedDungeonBossCount(Zone);
 if(Victories<5)return FString::Printf(TEXT("CLEAR BOSSES %d/5"),Victories);
 if(!HasDiscoveredShrine(FName(StrongholdShrineIds[Zone])))return TEXT("VISIT STRONGHOLD");
 if(IsRecentlyInCombatForAmbientAI())return TEXT("IN COMBAT");
 if(bAtlasChronicleFocus)return TEXT("RETURN TO MAP TO TRAVEL");
 if(StrongholdTravelStatusZone==Zone&&!StrongholdTravelStatus.IsEmpty()&&FPlatformTime::Seconds()<StrongholdTravelStatusUntil)return StrongholdTravelStatus;
 if(!CanRequestStrongholdTravel(Zone))return TEXT("TRAVEL UNAVAILABLE");
 const double Now=FPlatformTime::Seconds();
 if(MoonfallStrongholdTravel::Phase(Zone,PendingStrongholdTravelZone,Now,StrongholdTravelConfirmAt)
    !=MoonfallStrongholdTravel::Confirmation::Unarmed){
  const int32 Seconds=FMath::Clamp(FMath::CeilToInt(StrongholdTravelConfirmAt+MoonfallStrongholdTravel::ConfirmLifetime-Now),1,13);
  return FString::Printf(TEXT("CONFIRM TRAVEL [A] (%ds)"),Seconds);
 }
 return TEXT("FAST TRAVEL [A]");
}
bool AMoonfallHeroPawn::RequestStrongholdTravel(){
 const int32 Zone=AtlasSelectedRegion;
 StrongholdTravelStatus.Reset(); StrongholdTravelStatusZone=Zone;
 const auto Reject=[this](const TCHAR* Reason){
  PendingStrongholdTravelZone=INDEX_NONE; StrongholdTravelConfirmAt=0.0;
  StrongholdTravelStatus=Reason;StrongholdTravelStatusUntil=FPlatformTime::Seconds()+4.0;return false;
 };
 if(!CanRequestStrongholdTravel(Zone))return Reject(TEXT("TRAVEL UNAVAILABLE"));
 const double Now=FPlatformTime::Seconds();
 if(!MoonfallStrongholdTravel::CanArm(Now))return Reject(TEXT("INVALID TRAVEL CLOCK"));
 const auto Phase=MoonfallStrongholdTravel::Phase(Zone,PendingStrongholdTravelZone,Now,StrongholdTravelConfirmAt);
 if(Phase==MoonfallStrongholdTravel::Confirmation::Unarmed){
  PendingStrongholdTravelZone=Zone;StrongholdTravelConfirmAt=Now+MoonfallStrongholdTravel::ArmDelay;return true;
 }
 if(Phase==MoonfallStrongholdTravel::Confirmation::Waiting)return false;
 PendingStrongholdTravelZone=INDEX_NONE;StrongholdTravelConfirmAt=0.0;
 const AMoonfallCheckpointShrine* Destination=nullptr;
 for(TActorIterator<AMoonfallCheckpointShrine> It(GetWorld());It;++It){
  if(IsValid(*It)&&!It->IsActorBeingDestroyed()&&It->ShrineId==FName(StrongholdShrineIds[Zone])){
   if(Destination)return Reject(TEXT("INVALID DESTINATION"));
   Destination=*It;
  }
 }
 if(!IsValid(Destination))return Reject(TEXT("DESTINATION MISSING"));
 FVector Target=Destination->GetRespawnLocation();
 const FVector Origin=GetActorLocation();
 if(Target.ContainsNaN()||Origin.ContainsNaN()||Target.SizeSquared()>=1.0e14
    ||MoonfallLivingSimulation::RegionFromWorldX(Target.X)!=Zone)return Reject(TEXT("INVALID DESTINATION"));
 const auto* Capsule=GetCapsuleComponent();
 if(!IsValid(Capsule)||GetActorQuat().ContainsNaN())return false;
 float Radius=0.f,HalfHeight=0.f;
 Capsule->GetScaledCapsuleSize(Radius,HalfHeight);
 if(!FMath::IsFinite(Radius)||!FMath::IsFinite(HalfHeight)||Radius<=0.f||HalfHeight<Radius)return false;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallStrongholdTravel),false,this);
 // Resolve actual static walkable ground, not merely an empty point above a shrine.
 FHitResult Floor;
 const FVector Foot=Target-FVector(0,0,HalfHeight);
 if(!GetWorld()->LineTraceSingleByChannel(Floor,Foot+FVector(0,0,80),Foot-FVector(0,0,180),ECC_Visibility,Params)
    ||!Floor.bBlockingHit||!IsValid(Floor.GetComponent())||Floor.ImpactPoint.ContainsNaN()
    ||Floor.ImpactNormal.ContainsNaN()||Floor.ImpactNormal.Z<0.7f
    ||Floor.GetComponent()->Mobility!=EComponentMobility::Static
    ||Floor.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)return Reject(TEXT("UNSAFE GROUND"));
 Target=Floor.ImpactPoint+FVector(0,0,HalfHeight+3.f);
 if(Target.ContainsNaN()||Target.SizeSquared()>=1.0e14||MoonfallLivingSimulation::RegionFromWorldX(Target.X)!=Zone)return Reject(TEXT("INVALID DESTINATION"));
 for(TActorIterator<AMoonfallEnemy> It(GetWorld());It;++It){
  const auto* Enemy=*It;
  if(!IsValid(Enemy)||Enemy->IsActorBeingDestroyed()||Enemy->Health<=0.f)continue;
  if(!FMath::IsFinite(Enemy->Health)||Enemy->GetActorLocation().ContainsNaN()
    ||FVector::DistSquared(Enemy->GetActorLocation(),Origin)<=FMath::Square(1200.f)
    ||FVector::DistSquared(Enemy->GetActorLocation(),Target)<=FMath::Square(1200.f))return Reject(TEXT("ENEMIES NEARBY"));
 }
 const FVector Extent(Radius,Radius,HalfHeight);
 const FBox LandingBounds(Target-Extent,Target+Extent);
 for(TActorIterator<APhysicsVolume> It(GetWorld());It;++It){
  const auto* Volume=*It;
  if(!IsValid(Volume)||!Volume->bWaterVolume)continue;
  const FBox Bounds=Volume->GetComponentsBoundingBox(true);
  if(!Bounds.IsValid||Bounds.Min.ContainsNaN()||Bounds.Max.ContainsNaN()||Bounds.Intersect(LandingBounds))return Reject(TEXT("UNSAFE WATER"));
 }
 if(GetWorld()->OverlapBlockingTestByChannel(Target,GetActorQuat(),ECC_Pawn,FCollisionShape::MakeCapsule(Radius,HalfHeight),Params)
    ||GetWorld()->OverlapBlockingTestByProfile(Target,GetActorQuat(),Capsule->GetCollisionProfileName(),FCollisionShape::MakeCapsule(Radius,HalfHeight),Params))return Reject(TEXT("LANDING BLOCKED"));
 if(!TeleportTo(Target,GetActorRotation(),false,false))return Reject(TEXT("LANDING BLOCKED"));
 // Teleport overlaps can synchronously destroy or replace the player or movement component.
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!IsLocallyControlled()
    ||UGameplayStatics::GetPlayerPawn(this,0)!=this||!FMath::IsFinite(Health)||Health<=0.f)return true;
 if(auto* CurrentMovement=GetCharacterMovement();IsValid(CurrentMovement))CurrentMovement->StopMovementImmediately();
 if(IsValid(this)&&!IsActorBeingDestroyed()&&bAtlasOpen&&!bQuestLogOpen&&!bAtlasChronicleFocus)ToggleAtlas();
 return true;
}
void AMoonfallHeroPawn::ToggleAtlas() {
 if(HandleMasterMenuShortcut(MoonfallMasterMenu::World))return;
 ResetStrongholdTravelSelection();
 bRunePanelOpen=false;
 if (bTalentWebOpen) { ToggleTalentWeb(); return; }
 if (Health <= 0.f || !FMath::IsFinite(Health) || bOptionsOpen) return;
 // Blueprint and corrupt transient values must never poison projected map pixels.
 AtlasZoom = FMath::Clamp(FMath::IsFinite(AtlasZoom) ? AtlasZoom : 1.f, 0.8f, 1.8f);
 AtlasPanY = FMath::Clamp(FMath::IsFinite(AtlasPanY) ? AtlasPanY : -2500.f, -12000.f, 12000.f);
 if (FocusedResident.IsValid()) CloseResidentContext();
 if (!bAtlasOpen) {
  if(Fishing.Stage!=MoonfallFishing::EStage::Idle)CancelFishingWithFeedback();
  DodgeBuffer.Clear();
  BufferedDodgeDirection = FVector::ZeroVector;
  SwordBuffer.Clear();
  AtlasChronicleChapter = -1;
  bAtlasChronicleFocus = false;
  if (HasWaterProfessionsPage()) RefreshRegionalWaypoints();
  if (bInventoryOpen) ToggleInventory();
  StopJumping();
  if (GetCharacterMovement()) GetCharacterMovement()->StopMovementImmediately();
  EndSprint();
  EndGuard();
  // Discover active, already-visited shrines from their real actors once
  // per Atlas opening. No per-frame world actor scan or new save fields.
  AtlasDiscoveredShrineLocations.Reset();
  AtlasDiscoveredShrineNames.Reset();
  bAtlasHasActiveRespawnShrineLocation = false;
  AtlasActiveRespawnShrineLocation = FVector::ZeroVector;
  if (GetWorld()) {
   TSet<FName> SeenShrineIds;
   for (TActorIterator<AMoonfallCheckpointShrine> It(GetWorld()); It; ++It) {
    const AMoonfallCheckpointShrine* Shrine = *It;
    if (!IsValid(Shrine) || Shrine->ShrineId.IsNone()
        || !HasDiscoveredShrine(Shrine->ShrineId)
        || SeenShrineIds.Contains(Shrine->ShrineId)) continue;
    const FVector ShrinePos = Shrine->GetActorLocation();
    if (!FMath::IsFinite(ShrinePos.X) || !FMath::IsFinite(ShrinePos.Y)) continue;
    if (AtlasDiscoveredShrineLocations.Num() >= 64) break;
    SeenShrineIds.Add(Shrine->ShrineId);
    // Keep Atlas and world labels identical, while caching only discovered shrines.
    const FString ShrineTitle = Shrine->GetMapDisplayName();
    AtlasDiscoveredShrineLocations.Add(ShrinePos);
    AtlasDiscoveredShrineNames.Add(ShrineTitle.Left(36));
    if (ActiveShrineId == Shrine->ShrineId
        && IsCurrentRespawnLocation(Shrine->GetRespawnLocation())) {
     AtlasActiveRespawnShrineLocation = ShrinePos;
     bAtlasHasActiveRespawnShrineLocation = true;
    }
   }
  }
 }
 if(!bAtlasOpen)ReleaseBackpackPointer();
 bAtlasOpen = !bAtlasOpen;
 if(bAtlasOpen)NotifyGuardModalEntry(this);
 bQuestLogOpen = false; bJourneyPageOpen=false; JourneyMenuSelection=0; JourneyMenuFeedback.Reset();
 if (APlayerController* PC = Cast<APlayerController>(Controller)) PC->bShowMouseCursor = bAtlasOpen;
}
void AMoonfallHeroPawn::ToggleInventory() {
 if(HandleMasterMenuShortcut(MoonfallMasterMenu::Inventory))return;
 bRunePanelOpen=false;bRuneSearchPress=false;
 ReleaseBackpackPointer();
 if (bTalentWebOpen) { ToggleTalentWeb(); return; }
 if (bAtlasOpen) { bAtlasOpen = false; bQuestLogOpen = false; bJourneyPageOpen=false; JourneyMenuSelection=0; JourneyMenuFeedback.Reset(); if (APlayerController* PC = Cast<APlayerController>(Controller)) PC->bShowMouseCursor = false; }
 if (FocusedResident.IsValid()) CloseResidentContext();
 if (bOptionsOpen || !FMath::IsFinite(Health) || Health < 0.f) return;
 if (!bInventoryOpen) {
  StopJumping();
  if (GetCharacterMovement()) GetCharacterMovement()->StopMovementImmediately();
  EndSprint();
  EndGuard();
  if(Fishing.Stage!=MoonfallFishing::EStage::Idle)CancelFishingWithFeedback();
  SwordBuffer.Clear(); // Clear before the inventory becomes interactive.
  DodgeBuffer.Clear();
  BufferedDodgeDirection = FVector::ZeroVector;
  ReconcileCraftedInventorySelection();
 }
 bInventoryOpen = !bInventoryOpen;
 if(bInventoryOpen)NotifyGuardModalEntry(this);
 if(!bInventoryOpen)CloseInventorySearch();
 bInventoryScrollbarDragging = false;
 ClearRingNavigationFocus();
 ClearRingPointerDrag();
 if (APlayerController* PC = Cast<APlayerController>(Controller))
  PC->bShowMouseCursor = bInventoryOpen;
 if (!bInventoryOpen) {
  bCharacterStatsOpen = false;
  bCharacterRacePageOpen = false;
  bCharacterRepPageOpen = false;
  bCharacterProfessionsPageOpen = false;
  bSpellBookOpen = false;
 }
}
void AMoonfallHeroPawn::EquipSelectedInventoryItem() {
 if(IsRunePanelOpen())return;
 if (!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen || !InventoryItemCodes.IsValidIndex(InventorySelection)) return;
 if(IsInventorySelectionVisible())EquipInventoryItem(InventorySelection);
}
void AMoonfallHeroPawn::SalvageSelectedInventoryItem() {
 if (bInventoryOpen && !bCharacterStatsOpen && !bSpellBookOpen) if(IsInventorySelectionVisible())SalvageInventoryItem(InventorySelection);
}
void AMoonfallHeroPawn::InventorySalvage() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen())return;
 if(bCharacterStatsOpen){StepCustomPlayerCoverage();return;}
 if(HasRingNavigationFocus()){if(RingNavigationSwapSource==INDEX_NONE)UnequipRing(RingNavigationIndex);return;}
 SalvageSelectedInventoryItem();
}
namespace {
 constexpr int32 InventorySalvageCap = 100000000;
 int32 InventorySalvageReward(int32 Code) {
  if(!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
      MoonfallEquipmentLayout::EInventoryOperation::Equip))return 0;
  return 1 + ((Code / 1000) % 10) * 2 + (Code % 1000) / 5;
 }
}
bool AMoonfallHeroPawn::IsInventorySalvagePayoutCapped(int32 InventoryIndex) const {
 if(!InventoryItemCodes.IsValidIndex(InventoryIndex)||Salvage<0||Salvage>InventorySalvageCap)return false;
 const int32 Reward=InventorySalvageReward(InventoryItemCodes[InventoryIndex]);
 return Reward>0&&Reward>InventorySalvageCap-Salvage;
}
bool AMoonfallHeroPawn::SalvageInventoryItem(int32 InventoryIndex)
{
 if(!HasAlignedInventoryInstances())return false;
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bPersistentSaveWritesBlocked) return false;
 if (bEquipmentCraftInProgress) return false;
 if (bEquipBestInProgress || bMerchantSaleInProgress) return false;
 // Enforce the inventory owner's modal restrictions for direct C++/Blueprint calls.
 if (bTalentWebOpen || FocusedResident.IsValid()) return false;
 if (!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen || bOptionsOpen
     || bAtlasOpen || bResidentContextOpen || Health <= 0.f
     || !FMath::IsFinite(Health)
     || !InventoryItemCodes.IsValidIndex(InventoryIndex)) return false;
 const int32 Code = InventoryItemCodes[InventoryIndex];
 if (Code <= 0) return false;
 // The final inventory copy of equipped gear is protected. Extra duplicates
 // may be salvaged because the worn code remains represented in the bag.
 MoonfallEquipmentLayout::FFullLoadout Worn{};
 for (int32 Slot = 0; Slot < MoonfallEquipmentLayout::ActiveSlotCount; ++Slot)
  Worn[Slot] = GetRawEquipmentSlotCode(Slot);
 if (!MoonfallEquipmentLayout::CanRemoveFullCopy(Code,Worn,
     MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes)) return false;
 // Use the same reward and capacity calculation as the read-only HUD hint.
 constexpr int32 MaxSalvage = InventorySalvageCap;
 // Reject a corrupt balance rather than silently normalizing it during a sale.
 if (Salvage < 0 || Salvage > MaxSalvage || bWorldProgressSaveInProgress) return false;
 const int32 SalvageReward = InventorySalvageReward(Code);
 // Never destroy an item for a truncated or zero payout at the currency cap.
 // The player keeps the item until the entire reward fits in the ledger.
 if (SalvageReward <= 0 || SalvageReward > MaxSalvage - Salvage) return false;
 // Salvage is irreversible only after both the bag and reward are saved.
 TGuardValue<bool> TransactionGuard(bMerchantSaleInProgress,true);
 if(HasSocketedBagItem(InventoryIndex)||IsExplicitlyWornBagItem(InventoryIndex))return false;
 const int32 PreviousSalvage=Salvage;
 Salvage = PreviousSalvage + SalvageReward;
 const int64 RemovedInstanceId=BagInstanceIds[InventoryIndex];
 BagInstanceIds.RemoveAt(InventoryIndex);
 InventoryItemCodes.RemoveAt(InventoryIndex);
 MarkEquipmentInventoryDirty();
 if (!SaveWorldProgress()) {
  BagInstanceIds.Insert(RemovedInstanceId,InventoryIndex);
  InventoryItemCodes.Insert(Code,InventoryIndex);
  Salvage=PreviousSalvage;
  MarkEquipmentInventoryDirty();
  return false;
 }
 ReconcileRemovedInventorySelection(InventoryIndex);
 return true;
}
bool AMoonfallHeroPawn::UpgradeInventoryItem(int32 InventoryIndex)
{
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bPersistentSaveWritesBlocked || IsRecentlyInCombatForAmbientAI()
     || bEquipBestInProgress || bMerchantSaleInProgress || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f) return false;
 // Craft the selected inventory item on explicit input. If it is worn,
 // upgrade that equipped slot too, without auto-equipping other bag items.
 if (bEquipmentCraftInProgress || bTalentWebOpen || bAtlasOpen || bResidentContextOpen
     || FocusedResident.IsValid() || !bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen
     || bOptionsOpen || Health <= 0.f
     || !FMath::IsFinite(Health)
     || !InventoryItemCodes.IsValidIndex(InventoryIndex)) return false;
 const int32 Code = InventoryItemCodes[InventoryIndex];
 if (Code <= 0) return false;
 const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(Code);
 const int32 Slot = GetCraftEquipmentSlot(Code);
 if(!CanCraftEquipmentCopy(Code,Slot))return false;
 if(Slot>=0&&Slot<MoonfallEquipmentLayout::ActiveSlotCount&&WornRuneInstanceIds[Slot]>0
    &&GetRawEquipmentSlotCode(Slot)==Code&&!IsExplicitlyWornBagItem(InventoryIndex))return false;
 const int32 Rarity = Decoded.Rarity;
 const int32 Tier = Decoded.Tier;
 if (!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Upgrade)) return false;
 // A selected item matching the worn slot upgrades both representations.
 // Other items remain unchanged even when they share the same item code.
 const int32 EquippedCode = GetEquipmentSlotCode(Slot);
 const bool bUpgradingEquipped = Code == EquippedCode;
 // Preserve the actual worn tier BEFORE equipping the crafted item.
 // Reading after EquipInventoryItem reports zero gain for worn upgrades.
 const int32 PreviousEquippedTier = GetValidatedEquippedTier(Slot);
 // Higher tiers and rarities consume more of the salvage recovered from drops.
 const int32 Cost = MoonfallForgeForecast::Cost(Tier, Rarity);
 if (Cost <= 0 || Salvage < Cost) return false;
 const int32 NewCode = MoonfallEquipmentLayout::FullUpgradeCode(Code,MoonfallEquipmentLayout::ActiveSlotCount);
 if (NewCode <= 0) return false;
 TGuardValue<bool> CraftGuard(bEquipmentCraftInProgress, true);
 InventoryItemCodes[InventoryIndex] = NewCode;
 MarkEquipmentInventoryDirty();
 // Reuse the existing equip path so all derived stats, notably armor HP,
 // update together. Roll back the inventory mutation on unexpected failure.
 if (bUpgradingEquipped && !EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot)) {
  InventoryItemCodes[InventoryIndex] = Code;
  MarkEquipmentInventoryDirty();
  return false;
 }
 Salvage -= Cost;
 ReconcileCraftedInventorySelection();
 LastLootUpgrade = (Tier + 1) - PreviousEquippedTier;
 if (bUpgradingEquipped && Slot == 1 && PreviousEquippedTier != Tier + 1)
  OnHealthChanged(Health, MaxHealth);
 AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::CompletedCraft);
 if (IsValid(this) && !IsActorBeingDestroyed()) OnEquipmentCrafted(NewCode, Cost);
 return true;
}

bool AMoonfallHeroPawn::ReforgeInventoryItemAffix(int32 InventoryIndex)
{
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bPersistentSaveWritesBlocked || IsRecentlyInCombatForAmbientAI()
     || bEquipBestInProgress || bMerchantSaleInProgress || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f) return false;
 // Explicit crafting inside inventory only. Common/uncommon traits cannot be
 // reforged; rare and higher retain their tier and quality unchanged.
 if (bEquipmentCraftInProgress || bTalentWebOpen || bAtlasOpen || bResidentContextOpen
     || FocusedResident.IsValid() || !bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen
     || bOptionsOpen || Health <= 0.f
     || !FMath::IsFinite(Health)
     || !InventoryItemCodes.IsValidIndex(InventoryIndex)) return false;
 const int32 Code = InventoryItemCodes[InventoryIndex];
 if (Code <= 0) return false;
 const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(Code);
 const int32 Affix = Decoded.Trait;
 const int32 Slot = GetCraftEquipmentSlot(Code);
 if(!CanCraftEquipmentCopy(Code,Slot))return false;
 if(Slot>=0&&Slot<MoonfallEquipmentLayout::ActiveSlotCount&&WornRuneInstanceIds[Slot]>0
    &&GetRawEquipmentSlotCode(Slot)==Code&&!IsExplicitlyWornBagItem(InventoryIndex))return false;
 const int32 Rarity = Decoded.Rarity;
 const int32 Tier = Decoded.Tier;
 if (!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Reforge)) return false;
 // Reforge always yields a different nonzero affix, including for a
 // traitless Rare item. Weapon results are deterministic.
 const int32 Cost = MoonfallSpellBook::ReforgeSalvageCost(Tier,Rarity);
 if (Cost<=0||Salvage < Cost) return false;
 // Weapons advance a predictable rune cycle; other slots retain their
 // existing random reforge behavior and economy.
 const int32 NewAffix = Slot==0?MoonfallSpellBook::NextWeaponRune(Affix)
     : Affix == 0 ? FMath::RandRange(1, 3)
     : 1 + ((Affix - 1 + FMath::RandRange(1, 2)) % 3);
 if(NewAffix<1||NewAffix>3||NewAffix==Affix)return false;
 const int32 NewCode = MoonfallEquipmentLayout::FullReforgeCode(Code,NewAffix,MoonfallEquipmentLayout::ActiveSlotCount);
 if (NewCode <= 0) return false;
 const int32 EquippedCode = GetEquipmentSlotCode(Slot);
 const bool bReforgingEquipped = Code == EquippedCode;
 const int32 PreviousEquippedTier = GetValidatedEquippedTier(Slot);
 TGuardValue<bool> CraftGuard(bEquipmentCraftInProgress, true);
 InventoryItemCodes[InventoryIndex] = NewCode;
 MarkEquipmentInventoryDirty();
 // Keep the bag and the worn item in sync, including direct combat bonuses.
 // Roll back and leave salvage untouched if that sync unexpectedly fails.
 if (bReforgingEquipped && !EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot)) {
  InventoryItemCodes[InventoryIndex] = Code;
  MarkEquipmentInventoryDirty();
  return false;
 }
 Salvage -= Cost;
 ReconcileCraftedInventorySelection();
 LastLootAffix = NewAffix;
 AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::CompletedCraft);
 if (IsValid(this) && !IsActorBeingDestroyed()) OnEquipmentReforged(NewCode, Cost);
 return true;
}

void AMoonfallHeroPawn::ReforgeSelectedInventoryItem()
{
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen())return;
 if (bTalentWebOpen) return;
 if (!bCharacterStatsOpen && !bSpellBookOpen) if(IsInventorySelectionVisible())ReforgeInventoryItemAffix(InventorySelection);
}

bool AMoonfallHeroPawn::AscendInventoryItemRarity(int32 InventoryIndex)
{
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bPersistentSaveWritesBlocked || IsRecentlyInCombatForAmbientAI()
     || bEquipBestInProgress || bMerchantSaleInProgress || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f) return false;
 // Explicit inventory-only crafting. Ascension does not change tier or affix.
 if (bEquipmentCraftInProgress || bTalentWebOpen || bAtlasOpen || bResidentContextOpen
     || FocusedResident.IsValid() || !bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen
     || bOptionsOpen || Health <= 0.f
     || !FMath::IsFinite(Health)
     || !InventoryItemCodes.IsValidIndex(InventoryIndex)) return false;
 if(HasSocketedBagItem(InventoryIndex))return false;
 const int32 Code = InventoryItemCodes[InventoryIndex];
 if (Code <= 0) return false;
 const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(Code);
 const int32 Slot = GetCraftEquipmentSlot(Code);
 if(!CanCraftEquipmentCopy(Code,Slot))return false;
 if(Slot>=0&&Slot<MoonfallEquipmentLayout::ActiveSlotCount&&WornRuneInstanceIds[Slot]>0
    &&GetRawEquipmentSlotCode(Slot)==Code&&!IsExplicitlyWornBagItem(InventoryIndex))return false;
 const int32 Rarity = Decoded.Rarity;
 const int32 Tier = Decoded.Tier;
 if (!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Ascend)) return false;
 // Rising rank requires progressively more materials, but costs remain
 // bounded. Validate the entire transaction before editing inventory.
 const int32 Cost = 20 + Tier * 3 + Rarity * 15;
 if (Salvage < Cost) return false;
 const int32 EquippedCode = GetEquipmentSlotCode(Slot);
 const bool bAscendingEquipped = Code == EquippedCode;
 const int32 PreviousEquippedTier = GetValidatedEquippedTier(Slot);
 const int32 NewCode = MoonfallEquipmentLayout::FullAscendCode(Code,MoonfallEquipmentLayout::ActiveSlotCount);
 if (NewCode <= 0) return false;
 TGuardValue<bool> CraftGuard(bEquipmentCraftInProgress, true);
 InventoryItemCodes[InventoryIndex] = NewCode;
 MarkEquipmentInventoryDirty();
 if (bAscendingEquipped && !EquipInventoryItemWithPreviousTier(InventoryIndex, PreviousEquippedTier, Slot)) {
  InventoryItemCodes[InventoryIndex] = Code;
  MarkEquipmentInventoryDirty();
  return false;
 }
 Salvage -= Cost;
 ReconcileCraftedInventorySelection();
 LastLootRarity = Rarity + 1;
 AwardConfirmedSkillMastery(MoonfallSkillMastery::Action::CompletedCraft);
 if (IsValid(this) && !IsActorBeingDestroyed()) OnEquipmentAscended(NewCode, Cost);
 return true;
}

void AMoonfallHeroPawn::AscendSelectedInventoryItem()
{
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen())return;
 if (bTalentWebOpen) return;
 if (!bCharacterStatsOpen && !bSpellBookOpen) if(IsInventorySelectionVisible())AscendInventoryItemRarity(InventorySelection);
}

int32 AMoonfallHeroPawn::ForgeInventoryItemLevels(int32 InventoryIndex, int32 MaxLevels)
{
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bPersistentSaveWritesBlocked || IsRecentlyInCombatForAmbientAI()
     || bEquipBestInProgress || bMerchantSaleInProgress || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f) return 0;
 if (bEquipmentCraftInProgress) return 0;
 // Reject the wrong inventory page before initiating any batch transaction.
 if (!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen
     || bOptionsOpen || Health <= 0.f
     || !FMath::IsFinite(Health)
     || !InventoryItemCodes.IsValidIndex(InventoryIndex)) return 0;
 // Reuse validated, transactional one-tier crafting for every step.
 // No special currency discount, overflow, or forced equipment changes.
 const int32 Limit = FMath::Clamp(MaxLevels, 0, 5);
 int32 Upgraded = 0;
 const int32 InitialCode = InventoryItemCodes[InventoryIndex];
 const int64 InitialInstanceId = GetBagItemInstanceId(InventoryIndex);
 if (!ValidMoonfallItemCode(InitialCode) || InitialInstanceId <= 0) return 0;
 for (int32 Step = 0; Step < Limit; ++Step) {
  // A synchronous crafting notification may destroy the hero, close the
  // inventory, or begin another transaction. Stop before touching the bag.
  if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()
      || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked
      || bTalentAllocationInProgress || bEquipmentCraftInProgress || bEquipBestInProgress || bMerchantSaleInProgress
      || !bInventoryOpen || bOptionsOpen || bCharacterStatsOpen || bSpellBookOpen
      || bTalentWebOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()
      || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f
      || !FMath::IsFinite(Health) || Health <= 0.f || IsRecentlyInCombatForAmbientAI()) break;
  // Craft callbacks can change inventory selection or contents. Never
  // apply the next upgrade to an unrelated item that moved into this slot.
  if (!InventoryItemCodes.IsValidIndex(InventoryIndex)
      || GetBagItemInstanceId(InventoryIndex) != InitialInstanceId
      || InventoryItemCodes[InventoryIndex] != InitialCode + Upgraded) break;
  if (!UpgradeInventoryItem(InventoryIndex)) break;
  ++Upgraded;
 }
 return Upgraded;
}

void AMoonfallHeroPawn::ForgeFiveSelectedInventoryItem()
{
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen()){OpenRunePrerequisite();return;}
 if (bTalentWebOpen) return;
 if (!bCharacterStatsOpen && !bSpellBookOpen) if(IsInventorySelectionVisible())ForgeInventoryItemLevels(InventorySelection, 5);
}

void AMoonfallHeroPawn::UpgradeSelectedInventoryItem()
{
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen())return;
 if (bTalentWebOpen) return;
 if (!bCharacterStatsOpen && !bSpellBookOpen) if(IsInventorySelectionVisible())UpgradeInventoryItem(InventorySelection);
}

void AMoonfallHeroPawn::ConfirmCelestialWait(){
 if(!bOptionsOpen||!FMath::IsFinite(Health)||Health<=0.f)return;
 if(!bCelestialWaitOpen){
  CharacterExitArmedAt=-1.0;CharacterSaveStatus.Reset();
  bCelestialWaitOpen=true;CelestialWaitHours=1;CelestialWaitStatus.Reset();return;
 }
 if(TryWaitCelestialHours(CelestialWaitHours)){
  bCelestialWaitOpen=false;CelestialWaitStatus.Reset();
 }else CelestialWaitStatus=TEXT("Wait at safe sanctuary ground.");
}
void AMoonfallHeroPawn::AdjustCelestialWait(int32 Direction){
 if(!bOptionsOpen||!bCelestialWaitOpen||(Direction!=1&&Direction!=-1))return;
 CelestialWaitHours=FMath::Clamp(CelestialWaitHours+Direction,1,24);
 CelestialWaitStatus.Reset();
}
void AMoonfallHeroPawn::OpenOptions() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE){ClearMasterMenuFocus();return;}
 if(IsRunePanelOpen()){ToggleRunePanel();return;}
 if(bOptionsOpen&&bCelestialWaitOpen){bCelestialWaitOpen=false;CelestialWaitStatus.Reset();return;}
 if(HasRingNavigationFocus()){ClearRingNavigationFocus();return;}
 if (bTalentWebOpen) { ToggleTalentWeb(); return; }
 if (bResidentContextOpen || FocusedResident.IsValid()) { CloseResidentContext(); return; }
 // The bag is the sole exception: Esc/X closes it without opening Options.
 if (Health == 0.f && bInventoryOpen) { ToggleInventory(); return; }
 // The defeat screen owns other input until respawn; do not reopen other gameplay menus.
 if (Health <= 0.f || !FMath::IsFinite(Health)) return;
 if (bAtlasOpen) { ToggleAtlas(); return; }
 if (bInventoryOpen) {
  if (bCharacterStatsOpen) {
   // Esc backs out of character details to the bag without closing the inventory.
   bCharacterStatsOpen = false;
   bCharacterRacePageOpen = false;
  bCharacterRepPageOpen = false;
  bCharacterProfessionsPageOpen = false;
   bInventoryScrollbarDragging = false;
   return;
  }
  if (bSpellBookOpen) { bSpellBookOpen = false; return; }
  ToggleInventory(); // Same cleanup path as the mouse close button.
  return;
 }
 if (!bOptionsOpen) {
  StopJumping();
  if (GetCharacterMovement()) GetCharacterMovement()->StopMovementImmediately();
  EndSprint();
  EndGuard();
  if(Fishing.Stage!=MoonfallFishing::EStage::Idle)CancelFishingWithFeedback();
  SwordBuffer.Clear(); // Menu entry cancels a queued attack.
  DodgeBuffer.Clear();
  BufferedDodgeDirection = FVector::ZeroVector;
 }
 if(!bOptionsOpen)ReleaseBackpackPointer();
 bOptionsOpen = !bOptionsOpen;
 CharacterExitArmedAt=-1.0;CharacterSaveStatus.Reset();
 if(bOptionsOpen)NotifyGuardModalEntry(this);
 bCelestialWaitOpen=false;CelestialWaitStatus.Reset();
 if (bOptionsOpen) RefreshGraphicsMemoryAudit();
 BugBreadcrumbs.Record(bOptionsOpen?MoonfallDiagnostics::EEvent::OptionsOpened:MoonfallDiagnostics::EEvent::OptionsClosed,FPlatformTime::Seconds());
 // Match the inventory close workflow and allow the Options X to be clicked.
 if (APlayerController* PC = Cast<APlayerController>(Controller))
  PC->bShowMouseCursor = bOptionsOpen;
}
void AMoonfallHeroPawn::UpdateRecoverySnapshot(double Now) {
 // Local recovery evidence only. No crash-handler allocations or uploads.
 // Exclude PIE and dedicated servers; one rolling snapshot per local pawn.
 if (!GetWorld() || GetWorld()->WorldType!=EWorldType::Game
     || GetNetMode()==NM_DedicatedServer || !IsLocallyControlled()
     || !FMath::IsFinite(Now)) return;
 if (NextRecoverySnapshotAt<0) { NextRecoverySnapshotAt=Now+10.0; return; }
 if (Now<NextRecoverySnapshotAt) return;
 NextRecoverySnapshotAt=Now+60.0;
 const FString Directory=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("BugReports"),TEXT("Recovery"));
 IFileManager& Files=IFileManager::Get();
 if (!Files.MakeDirectory(*Directory,true)) return;
 if (RecoverySnapshotPath.IsEmpty()) {
  RecoverySnapshotPath=FPaths::Combine(Directory,FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".json"));
 }
 const auto& Sample=PerformanceAudit.Snapshot;
 TSharedRef<FJsonObject> Report=MakeShared<FJsonObject>();
 Report->SetNumberField(TEXT("schema"),1);
 Report->SetStringField(TEXT("kind"),TEXT("moonfall_recovery_snapshot"));
 Report->SetStringField(TEXT("utc"),FDateTime::UtcNow().ToIso8601());
 Report->SetStringField(TEXT("engine"),FEngineVersion::Current().ToString());
 const double SampleAge=PerformanceAudit.SampleAge(Now);
 const bool bSampleReady=SampleAge>=0 && FMath::IsFinite(Sample.AverageFPS)
     && FMath::IsFinite(Sample.OnePercentLowFPS) && FMath::IsFinite(Sample.P95Ms);
 Report->SetBoolField(TEXT("gameplay_sample_ready"),bSampleReady);
 if (bSampleReady) Report->SetNumberField(TEXT("gameplay_sample_age_seconds"),SampleAge);
 if (bSampleReady) {
  Report->SetNumberField(TEXT("average_fps"),Sample.AverageFPS);
  Report->SetNumberField(TEXT("one_percent_low_fps"),Sample.OnePercentLowFPS);
  Report->SetNumberField(TEXT("p95_ms"),Sample.P95Ms);
  Report->SetNumberField(TEXT("hitches"),Sample.Hitches);
 }
 TArray<TSharedPtr<FJsonValue>> Recent;
 for (std::size_t Index=0;Index<BugBreadcrumbs.Size();++Index) {
  const auto Event=BugBreadcrumbs.At(Index);
  const double Age=Now-Event.At;
  if (!FMath::IsFinite(Age) || Age<0 || Age>300.0) continue;
  TSharedRef<FJsonObject> Item=MakeShared<FJsonObject>();
  Item->SetNumberField(TEXT("event_code"),static_cast<int>(Event.Kind));
  Item->SetNumberField(TEXT("seconds_ago"),Age);
  Recent.Add(MakeShared<FJsonValueObject>(Item));
 }
 Report->SetArrayField(TEXT("recent_events"),Recent);
 FString Json;
 const auto Writer=TJsonWriterFactory<>::Create(&Json);
 const FString Temp=RecoverySnapshotPath+TEXT(".tmp");
 if (FJsonSerializer::Serialize(Report,Writer) && Json.Len()<=32768
     && FFileHelper::SaveStringToFile(Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) {
  // Alternate complete files rather than replacing the only good copy.
  const FString Next=RecoverySnapshotPath+TEXT(".next.json");
  const FString Previous=RecoverySnapshotPath+TEXT(".previous.json");
  if (Files.FileExists(*Previous)) Files.Delete(*Previous,false,true,true);
  if (!Files.FileExists(*Previous) &&
      (!Files.FileExists(*Next) || Files.Move(*Previous,*Next,false))) {
   Files.Move(*Next,*Temp,false);
  }
 }
 if (Files.FileExists(*Temp)) Files.Delete(*Temp,false,true,true);
}
void AMoonfallHeroPawn::EndPlay(const EEndPlayReason::Type EndPlayReason) {
 FlushCameraPreferences();
 ClearResidentVoiceRecall();
 ++CombatLifecycleEpoch;
 ClearActiveSpellFX();
 ClearMoralityAdornments();
 ReleaseBackpackPointer();
 CloseInventorySearch();
 ReleaseFishingPointer();
 // Normal teardown removes only this pawn's own recovery snapshot.
 // A leftover file is evidence of an incomplete lifecycle, NOT proof of crash.
 if (!RecoverySnapshotPath.IsEmpty()) {
  IFileManager::Get().Delete(*RecoverySnapshotPath,false,true,true);
  IFileManager::Get().Delete(*(RecoverySnapshotPath+TEXT(".next.json")),false,true,true);
  IFileManager::Get().Delete(*(RecoverySnapshotPath+TEXT(".previous.json")),false,true,true);
  IFileManager::Get().Delete(*(RecoverySnapshotPath+TEXT(".tmp")),false,true,true);
 }
 Super::EndPlay(EndPlayReason);
}
bool AMoonfallHeroPawn::IsCharacterExitArmed() const{
 const double Now=FPlatformTime::Seconds();
 return bOptionsOpen&&!bCelestialWaitOpen&&FMath::IsFinite(Health)&&Health>0.f&&
    FMath::IsFinite(Now)&&CharacterExitArmedAt>=0.0&&Now>=CharacterExitArmedAt&&Now-CharacterExitArmedAt<=30.0;
}
void AMoonfallHeroPawn::RequestCharacterSave(){
 if(!bOptionsOpen||bCelestialWaitOpen||!GetWorld()||!IsLocallyControlled()||
    GetNetMode()!=NM_Standalone||UGameplayStatics::GetPlayerPawn(this,0)!=this||
    bMerchantSaleInProgress||bTalentAllocationInProgress||bResolvingCombatAction||bRespawnInProgress)return;
 CharacterExitArmedAt=-1.0;
 CharacterSaveStatus=SaveWorldProgress()?TEXT("Character saved"):TEXT("Save failed - progress kept in memory");
}
void AMoonfallHeroPawn::RequestCharacterSaveExit(){
 if(!bOptionsOpen||bCelestialWaitOpen||!GetWorld()||!IsLocallyControlled()||
    GetNetMode()!=NM_Standalone||UGameplayStatics::GetPlayerPawn(this,0)!=this||
    bMerchantSaleInProgress||bTalentAllocationInProgress||bResolvingCombatAction||bRespawnInProgress)return;
 APlayerController* PC=Cast<APlayerController>(Controller);
 if(!IsValid(PC)||!FMath::IsFinite(Health)||Health<=0.f||IsActorBeingDestroyed())return;
 const double Now=FPlatformTime::Seconds();
 if(!FMath::IsFinite(Now)||Now<0.0){CharacterExitArmedAt=-1.0;return;}
 if(!IsCharacterExitArmed()){
  CharacterExitArmedAt=Now;CharacterSaveStatus.Reset();return;
 }
 CharacterExitArmedAt=-1.0;
 if(!SaveWorldProgress()){CharacterSaveStatus=TEXT("Save failed - exit cancelled");return;}
 CharacterSaveStatus=TEXT("Character saved");
 UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
}
void AMoonfallHeroPawn::ExportBugReport() {
 // Explicit local action only. No raw logs, saves, account data or network.
 if (!bOptionsOpen || !IsLocallyControlled() || !GetWorld() || IsActorBeingDestroyed()
     || GetNetMode()==NM_DedicatedServer) return;
 const double Now=FPlatformTime::Seconds();
 if (!FMath::IsFinite(Now) || (LastBugReportAt>=0 && Now-LastBugReportAt<5.0)) return;
 LastBugReportAt=Now;
 RefreshGraphicsMemoryAudit();
 const auto& Sample=PerformanceAudit.Snapshot;
 const auto& Stages=StageAudit;
 TSharedRef<FJsonObject> Report=MakeShared<FJsonObject>();
 Report->SetNumberField(TEXT("schema"),1);
 Report->SetStringField(TEXT("kind"),TEXT("moonfall_manual_bug_diagnostics"));
 Report->SetStringField(TEXT("engine"),FEngineVersion::Current().ToString());
 Report->SetStringField(TEXT("utc"),FDateTime::UtcNow().ToIso8601());
 Report->SetStringField(TEXT("gpu"),GRHIAdapterName.Left(128));
 Report->SetStringField(TEXT("rhi"),GDynamicRHI?FString(GDynamicRHI->GetName()).Left(32):TEXT("Unknown"));
 Report->SetBoolField(TEXT("reduced_motion"),bReduceMotion);
 Report->SetNumberField(TEXT("dedicated_video_bytes"),double(AuditDedicatedVideoMemory));
 Report->SetNumberField(TEXT("texture_allocation_bytes"),double(AuditTextureMemory));
 Report->SetNumberField(TEXT("texture_pool_bytes"),double(AuditTexturePool));
 const double SampleAge=PerformanceAudit.SampleAge(Now);
 const bool bSampleReady=SampleAge>=0 && FMath::IsFinite(Sample.AverageFPS)
     && FMath::IsFinite(Sample.OnePercentLowFPS) && FMath::IsFinite(Sample.P95Ms);
 Report->SetBoolField(TEXT("gameplay_sample_ready"),bSampleReady);
 if (bSampleReady) Report->SetNumberField(TEXT("gameplay_sample_age_seconds"),SampleAge);
 Report->SetNumberField(TEXT("frame_samples"),bSampleReady?Sample.Samples:0);
 if (bSampleReady) {
  Report->SetNumberField(TEXT("average_fps"),Sample.AverageFPS);
  Report->SetNumberField(TEXT("one_percent_low_fps"),Sample.OnePercentLowFPS);
  Report->SetNumberField(TEXT("p95_ms"),Sample.P95Ms);
  Report->SetNumberField(TEXT("hitches"),Sample.Hitches);
 }
 if (Stages.Ready()) {
  Report->SetNumberField(TEXT("game_thread_ms"),Stages.Mean[0]);
  Report->SetNumberField(TEXT("render_thread_ms"),Stages.Mean[1]);
  Report->SetNumberField(TEXT("gpu_ms_estimate"),Stages.Mean[2]);
 }
 if (const UGameUserSettings* Settings=GEngine?GEngine->GetGameUserSettings():nullptr) {
  const FIntPoint Resolution=Settings->GetScreenResolution();
  Report->SetNumberField(TEXT("width"),Resolution.X);
  Report->SetNumberField(TEXT("height"),Resolution.Y);
  Report->SetNumberField(TEXT("quality"),Settings->GetOverallScalabilityLevel());
  Report->SetNumberField(TEXT("frame_rate_limit"),Settings->GetFrameRateLimit());
 }
 TArray<TSharedPtr<FJsonValue>> Events;
 for (std::size_t Index=0;Index<BugBreadcrumbs.Size();++Index) {
  const auto Event=BugBreadcrumbs.At(Index);
  const TCHAR* Kind=TEXT("unknown");
  switch (Event.Kind) {
   case MoonfallDiagnostics::EEvent::OptionsOpened: Kind=TEXT("options_opened"); break;
   case MoonfallDiagnostics::EEvent::OptionsClosed: Kind=TEXT("options_closed"); break;
   case MoonfallDiagnostics::EEvent::GraphicsChanged: Kind=TEXT("graphics_changed"); break;
   case MoonfallDiagnostics::EEvent::DamageTaken: Kind=TEXT("damage_taken"); break;
   case MoonfallDiagnostics::EEvent::SpellCast: Kind=TEXT("spell_cast"); break;
  }
  const double Age=Now-Event.At;
  if (!FMath::IsFinite(Age) || Age<0 || Age>300.0) continue;
  TSharedRef<FJsonObject> Item=MakeShared<FJsonObject>();
  Item->SetStringField(TEXT("event"),Kind);
  Item->SetNumberField(TEXT("seconds_ago"),Age);
  Events.Add(MakeShared<FJsonValueObject>(Item));
 }
 Report->SetArrayField(TEXT("recent_events"),Events);
 FString Json;
 const auto Writer=TJsonWriterFactory<>::Create(&Json);
 const FString Directory=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("BugReports"));
 const FString File=FPaths::Combine(Directory,FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".json"));
 const FString Temp=File+TEXT(".tmp");
 IFileManager& Files=IFileManager::Get();
 // Only clean up a temporary file that this invocation attempted to write.
 bool bSaved=false;
 if (FJsonSerializer::Serialize(Report,Writer) && Json.Len()<=32768
     && Files.MakeDirectory(*Directory,true)
     && !Files.FileExists(*File) && !Files.FileExists(*Temp)) {
  bSaved=FFileHelper::SaveStringToFile(Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
      && Files.Move(*File,*Temp,false);
  if (!bSaved && Files.FileExists(*Temp)) Files.Delete(*Temp,false,true,true);
 }
 BugReportStatus=bSaved?TEXT("REPORT SAVED"):TEXT("SAVE FAILED");
}
void AMoonfallHeroPawn::RefreshGraphicsMemoryAudit() {
 AuditDedicatedVideoMemory=AuditTextureMemory=AuditTexturePool=-1;
 if (!IsLocallyControlled() || GetNetMode()==NM_DedicatedServer || !GDynamicRHI) return;
 FTextureMemoryStats Stats;
 RHIGetTextureMemoryStats(Stats);
 // Zero dedicated memory can indicate shared/integrated memory. Do not
 // present it as a confirmed capacity. Texture allocation is not total VRAM use.
 if (Stats.DedicatedVideoMemory>0) AuditDedicatedVideoMemory=Stats.DedicatedVideoMemory;
 if (Stats.AllocatedMemorySize>0) AuditTextureMemory=Stats.AllocatedMemorySize;
 if (Stats.TexturePoolSize>0) AuditTexturePool=Stats.TexturePoolSize;
}
void AMoonfallHeroPawn::OptionsUp() {
 // Switching to directional navigation cancels a pending mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(StepMasterMenuFocusVertical(-1))return;
 if(IsRunePanelOpen()){StepRunePanelChoice(-1);return;}
 if(HasRingNavigationFocus()){ArmOrCancelRingNavigationSwap();return;}
 if (bAtlasOpen&&bQuestLogOpen) { StepQuestLog(-1); return; }
 if (bTalentWebOpen) { TalentMove(0,-1); return; }
 if (bAtlasOpen) {
  const int32 PreviousRegion = AtlasSelectedRegion;
  if(HasWaterProfessionsPage()) { StepRegionalWaypoint(-1); return; }
  AtlasSelectedRegion = FMath::Clamp(AtlasSelectedRegion - 1, 0, 5);
  if (AtlasSelectedRegion != PreviousRegion) {AtlasChronicleChapter = -1;ResetStrongholdTravelSelection();}
  return;
 }
 if (bResidentContextOpen) {
  if (!FocusedResident.IsValid() || !FocusedResident->CanHeroInteract(this)) {
   CloseResidentContext();
   return;
  }
  if (!bOptionsOpen && !bInventoryOpen) {
   ResidentContextSelection = (ResidentContextSelection + GetResidentContextRowCount() - 1) % GetResidentContextRowCount();
   bResidentTurnInPending = false;
  }
  return;
 }
 if (bInventoryOpen) {
  if (bSpellBookOpen) {
   SpellBookSelection = MoonfallSpellBook::StepLearnedEntry(SpellBookSelection,-1,GetLearnedSageMask());
   return;
  }
  if (bCharacterStatsOpen) {
   if(bCharacterProfessionsPageOpen) StepProfessionScroll(-1);
   else if (bCharacterRepPageOpen) SelectCharacterReputation(FMath::Max(0, CharacterRepSelection - 1));
   return; // Never move the hidden bag selection while reading character pages.
  }
  const TArray<int32> DisplayOrder = GetInventoryDisplayOrder();
  const int32 CurrentRow = DisplayOrder.Find(InventorySelection);
  if((CurrentRow==0||DisplayOrder.IsEmpty())&&CanFocusRingNavigation()){
   ClearRingPointerDrag();
   RingNavigationIndex=0;
   return;
  }
  if (DisplayOrder.Num() > 0)
   InventorySelection = DisplayOrder[FMath::Clamp(CurrentRow - 1, 0, DisplayOrder.Num() - 1)];
  KeepInventorySelectionVisible();
  return;
 }
 if(bOptionsOpen&&bCelestialWaitOpen){AdjustCelestialWait(-1);return;}
 if (bOptionsOpen) OptionsSelection = (OptionsSelection + MoonfallPerformance::OptionCount-1) % MoonfallPerformance::OptionCount;
}
void AMoonfallHeroPawn::OptionsDown() {
 // Switching to directional navigation cancels a pending mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(StepMasterMenuFocusVertical(1))return;
 if(IsRunePanelOpen()){StepRunePanelChoice(1);return;}
 if(HasRingNavigationFocus()){ClearRingNavigationFocus();return;}
 if (bAtlasOpen&&bQuestLogOpen) { StepQuestLog(1); return; }
 if (bTalentWebOpen) { TalentMove(0,1); return; }
 if (bAtlasOpen) {
  const int32 PreviousRegion = AtlasSelectedRegion;
  if(HasWaterProfessionsPage()) { StepRegionalWaypoint(1); return; }
  AtlasSelectedRegion = FMath::Clamp(AtlasSelectedRegion + 1, 0, 5);
  if (AtlasSelectedRegion != PreviousRegion) {AtlasChronicleChapter = -1;ResetStrongholdTravelSelection();}
  return;
 }
 if (bResidentContextOpen) {
  if (!FocusedResident.IsValid() || !FocusedResident->CanHeroInteract(this)) {
   CloseResidentContext();
   return;
  }
  if (!bOptionsOpen && !bInventoryOpen) {
   ResidentContextSelection = (ResidentContextSelection + 1) % GetResidentContextRowCount();
   bResidentTurnInPending = false;
  }
  return;
 }
 if (bInventoryOpen) {
  if (bSpellBookOpen) {
   SpellBookSelection = MoonfallSpellBook::StepLearnedEntry(SpellBookSelection,1,GetLearnedSageMask());
   return;
  }
  if (bCharacterStatsOpen) {
   if(bCharacterProfessionsPageOpen) StepProfessionScroll(1);
   else if (bCharacterRepPageOpen) SelectCharacterReputation(FMath::Min(4, CharacterRepSelection + 1));
   return;
  }
  const TArray<int32> DisplayOrder = GetInventoryDisplayOrder();
  const int32 CurrentRow = DisplayOrder.Find(InventorySelection);
  if (DisplayOrder.Num() > 0)
   InventorySelection = DisplayOrder[FMath::Clamp(CurrentRow + 1, 0, DisplayOrder.Num() - 1)];
  KeepInventorySelectionVisible();
  return;
 }
 if(bOptionsOpen&&bCelestialWaitOpen){AdjustCelestialWait(1);return;}
 if (bOptionsOpen) OptionsSelection = (OptionsSelection + 1) % MoonfallPerformance::OptionCount;
}
void AMoonfallHeroPawn::OptionsLeft() {
 // Switching to directional navigation cancels a pending mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(StepMasterMenuFocus(-1))return;
 if(IsRunePanelOpen()){StepRunePanelSocket(-1);return;}
 if(HasRingNavigationFocus()){RingNavigationIndex=FMath::Max(0,RingNavigationIndex-1);return;}
 if (bAtlasOpen&&bQuestLogOpen) { if(bJourneyPageOpen){JourneyMenuSelection=MoonfallJourneyUI::Step(JourneyMenuSelection,-1);JourneyMenuFeedback.Reset();}else ResetQuestTracking(); return; }
 if (bTalentWebOpen) { TalentMove(-1,0); return; }
 if(bResidentContextOpen){NavigateResidentContextHorizontal(-1);return;}
 if (bCharacterStatsOpen && bInventoryOpen) { StepCharacterPage(-1); return; }
 if (bInventoryOpen && bSpellBookOpen) { EquipSpellBookSelection(true); return; }
 if (bAtlasOpen) {
  if (bAtlasChronicleFocus) { StepAtlasChronicle(-1); return; }
  AtlasPanY = FMath::Clamp((FMath::IsFinite(AtlasPanY) ? AtlasPanY : -2500.f) - 750.f, -12000.f, 12000.f);
  return;
 }
 if (bInventoryOpen) {
  if (!bCharacterStatsOpen && !bOptionsOpen) {
   const int32 Current = bRightHandSpellReadied ? FMath::Clamp(RightSpell + 1, 1, 6) : 0;
   EquipRightHandFavorite((Current + 6) % 7);
  }
  return;
 }
 AdjustOption(-1);
}
void AMoonfallHeroPawn::OptionsRight() {
 // Switching to directional navigation cancels a pending mouse gesture.
 ClearRingPointerDrag();
 bInventoryScrollbarDragging=false;
 if(StepMasterMenuFocus(1))return;
 if(IsRunePanelOpen()){StepRunePanelSocket(1);return;}
 if(HasRingNavigationFocus()){
  const int32 Next=RingNavigationIndex+1;
  const int32 Slot=MoonfallEquipmentLayout::RingSlot(Next);
  if(Slot>=0&&Slot<MoonfallEquipmentLayout::ActiveSlotCount)RingNavigationIndex=Next;
  return;
 }
 if (bAtlasOpen&&bQuestLogOpen) { if(bJourneyPageOpen){JourneyMenuSelection=MoonfallJourneyUI::Step(JourneyMenuSelection,1);JourneyMenuFeedback.Reset();}else ToggleSelectedQuestTracking(); return; }
 if (bTalentWebOpen) { TalentMove(1,0); return; }
 if(bResidentContextOpen){NavigateResidentContextHorizontal(1);return;}
 if (bCharacterStatsOpen && bInventoryOpen) { StepCharacterPage(1); return; }
 if (bInventoryOpen && bSpellBookOpen) { EquipSpellBookSelection(false); return; }
 if (bAtlasOpen) {
  if (bAtlasChronicleFocus) { StepAtlasChronicle(1); return; }
  AtlasPanY = FMath::Clamp((FMath::IsFinite(AtlasPanY) ? AtlasPanY : -2500.f) + 750.f, -12000.f, 12000.f);
  return;
 }
 if (bInventoryOpen) {
  if (!bCharacterStatsOpen && !bOptionsOpen) {
   const int32 Current = bRightHandSpellReadied ? FMath::Clamp(RightSpell + 1, 1, 6) : 0;
   EquipRightHandFavorite((Current + 1) % 7);
  }
  return;
 }
 AdjustOption(1);
}
void AMoonfallHeroPawn::AdjustOption(int32 Direction) {
 if(bOptionsOpen&&bCelestialWaitOpen){AdjustCelestialWait(Direction);return;}
 if (!bOptionsOpen || !GEngine || (Direction != -1 && Direction != 1)
     || OptionsSelection < 0 || OptionsSelection >= MoonfallPerformance::OptionCount) return;
 UGameUserSettings* Settings = GEngine->GetGameUserSettings();
 if (!Settings) return;
 if (OptionsSelection == 0) {
  const FIntPoint Resolutions[] = {FIntPoint(1280,720), FIntPoint(1920,1080), FIntPoint(2560,1440), FIntPoint(3840,2160)};
  const FIntPoint CurrentResolution = Settings->GetScreenResolution();
  const int64 CurrentPixels = int64(CurrentResolution.X) * int64(CurrentResolution.Y);
  int32 Target = Direction < 0 ? 0 : 3;
  // Non-preset screen sizes must step relative to the current resolution,
  // rather than incorrectly assuming 1080p.
  if (Direction < 0) {
   for (int32 i = 3; i >= 0; --i) {
    if (int64(Resolutions[i].X) * int64(Resolutions[i].Y) < CurrentPixels) {
     Target = i;
     break;
    }
   }
  } else {
   for (int32 i = 0; i < 4; ++i) {
    if (int64(Resolutions[i].X) * int64(Resolutions[i].Y) > CurrentPixels) {
     Target = i;
     break;
    }
   }
  }
  if (CurrentResolution != Resolutions[Target])
   Settings->SetScreenResolution(Resolutions[Target]);
  else return; // No renderer reconfiguration at the preset boundary.
 } else if (OptionsSelection == 1) {
  float CurrentScale = 100.f;
  float NormalizedScale = 0.f, MinScale = 50.f, MaxScale = 100.f;
  Settings->GetResolutionScaleInformationEx(CurrentScale, NormalizedScale, MinScale, MaxScale);
  const float LowerScale=FMath::Max(50.f, MinScale);
  const float UpperScale=FMath::Min(100.f, MaxScale);
  if (!FMath::IsFinite(CurrentScale) || !FMath::IsFinite(MinScale)
      || !FMath::IsFinite(MaxScale) || LowerScale>UpperScale) return;
  const float NextScale=MoonfallPerformance::StepRenderScale(CurrentScale,MinScale,MaxScale,Direction);
  if (FMath::IsNearlyEqual(CurrentScale, NextScale)) return;
  Settings->SetResolutionScaleValueEx(NextScale);
 } else if (OptionsSelection == 2) {
  const int32 CurrentQuality=Settings->GetOverallScalabilityLevel();
  const int32 NextQuality=CurrentQuality<0 ? (Direction<0?3:0) : FMath::Clamp(CurrentQuality + Direction, 0, 3);
  if (CurrentQuality==NextQuality) return;
  float Scale=100.f,Normalized=0.f,MinScale=50.f,MaxScale=100.f;
  Settings->GetResolutionScaleInformationEx(Scale,Normalized,MinScale,MaxScale);
  Settings->SetOverallScalabilityLevel(NextQuality);
  float AppliedScale=100.f;
  Settings->GetResolutionScaleInformationEx(AppliedScale,Normalized,MinScale,MaxScale);
  if(FMath::IsFinite(Scale)&&FMath::IsFinite(MinScale)&&FMath::IsFinite(MaxScale)&&MinScale<=MaxScale)
   Settings->SetResolutionScaleValueEx(FMath::Clamp(Scale,MinScale,MaxScale));
 } else if (OptionsSelection == 3) {
  FrameGenerationPreference = FMath::Clamp(FrameGenerationPreference + Direction, 0, 2);
  // Store user preference only. The feature remains inactive without vendor integration.
  if (GConfig) {
   GConfig->SetInt(TEXT("Moonfall.Graphics"), TEXT("FrameGenerationPreference"), FrameGenerationPreference, GGameUserSettingsIni);
   GConfig->Flush(false, GGameUserSettingsIni);
  }
  return;
 } else if (OptionsSelection == 4) {
  bReduceMotion = Direction > 0;
  if (bReduceMotion) { ImpactCameraOffset = 0.f; ClearActiveSpellFX(); }
  if (GConfig) {
   GConfig->SetBool(TEXT("Moonfall.Accessibility"), TEXT("ReduceMotion"), bReduceMotion, GGameUserSettingsIni);
   GConfig->Flush(false, GGameUserSettingsIni);
  }
  return;
 } else if (OptionsSelection == 5) {
  CombatTextScale = FMath::Clamp(CombatTextScale + Direction * 0.25f, 0.75f, 2.f);
  if (GConfig) {
   GConfig->SetFloat(TEXT("Moonfall.Accessibility"), TEXT("CombatTextScale"), CombatTextScale, GGameUserSettingsIni);
   GConfig->Flush(false, GGameUserSettingsIni);
  }
  return;
 } else if (OptionsSelection == 6) {
  BossWarningScale = FMath::Clamp(BossWarningScale + Direction * 0.25f, 1.f, 2.f);
  if (GConfig) {
   GConfig->SetFloat(TEXT("Moonfall.Accessibility"), TEXT("BossWarningScale"), BossWarningScale, GGameUserSettingsIni);
   GConfig->Flush(false, GGameUserSettingsIni);
  }
  return;
 } else if (OptionsSelection == 7) {
  // Minus and plus must navigate the three display modes in opposite directions.
  const EWindowMode::Type CurrentMode = Settings->GetFullscreenMode();
  const int32 CurrentIndex = CurrentMode == EWindowMode::Windowed ? 0
      : CurrentMode == EWindowMode::WindowedFullscreen ? 1 : 2;
  const int32 NextIndex = (CurrentIndex + (Direction < 0 ? 2 : 1)) % 3;
  const EWindowMode::Type NextMode = NextIndex == 0 ? EWindowMode::Windowed
      : NextIndex == 1 ? EWindowMode::WindowedFullscreen : EWindowMode::Fullscreen;
  Settings->SetFullscreenMode(NextMode);
 } else if(OptionsSelection==8){
  const float Current=Settings->GetFrameRateLimit();
  const float Next=MoonfallPerformance::StepFrameLimit(Current,Direction);
  if(!FMath::IsFinite(Next)||FMath::IsNearlyEqual(Current,Next))return;
  Settings->SetFrameRateLimit(Next);
 } else if(OptionsSelection==9){
  CameraBaseFov=MoonfallImpactFeedback::StepFov(CameraBaseFov,Direction);
  QueueCameraPreferenceSave();
  return; // Camera preferences do not reconfigure the renderer.
 } else if(OptionsSelection==10){
  CameraShoulder=MoonfallImpactFeedback::StepShoulder(CameraShoulder,Direction);
  QueueCameraPreferenceSave();
  return;
 } else if(OptionsSelection==11){
  CameraFovMode=MoonfallImpactFeedback::StepFovMode(CameraFovMode,Direction);
  QueueCameraPreferenceSave();
  return;
 }
 BugBreadcrumbs.Record(MoonfallDiagnostics::EEvent::GraphicsChanged,FPlatformTime::Seconds());
 PerformanceAudit.Reset();
 StageAudit.Reset();
 StageAuditWarmupUntil=FPlatformTime::Seconds()+1.0;
 Settings->ApplySettings(false);
 Settings->SaveSettings();
}

bool AMoonfallHeroPawn::IsFinisherPresentationBlocked() const
{
 return !FMath::IsFinite(Health)||Health<=0.f||bOptionsOpen||bInventoryOpen||bAtlasOpen
     ||bTalentWebOpen||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen
     ||bCharacterProfessionsPageOpen||bSpellBookOpen||bQuestLogOpen||bResidentContextOpen
     ||FocusedResident.IsValid()||bCelestialWaitOpen||IsRunePanelOpen();
}

int32 AMoonfallHeroPawn::RegisterFinisherKill(bool bShatterKill, bool bBossKill, FVector DefeatedLocation, AMoonfallEnemy* DefeatedEnemy)
{
 if(!IsValid(DefeatedEnemy)||DefeatedEnemy->GetWorld()!=GetWorld()||!HasAuthority()
     ||!DefeatedEnemy->TryClaimFinisherReward())return 0;
 if (!FMath::IsFinite(Health)||Health<=0.f||!GetWorld()||IsActorBeingDestroyed()) {
  DefeatedEnemy->BeginFinisherDefeat(1);
  return 0;
 }
 const float Now = GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.f){DefeatedEnemy->BeginFinisherDefeat(1);return 0;}
 // A confirmed finisher is combat, not a safe rest window.
 CombatRecoveryEndsAt = FMath::Max(
       FMath::IsFinite(CombatRecoveryEndsAt) ? CombatRecoveryEndsAt : 0.f,
       Now + (FMath::IsFinite(CombatRecoverySeconds)
     ? FMath::Clamp(CombatRecoverySeconds, 0.f, 12.f) : 5.f));
 const float Window = FMath::IsFinite(FinisherChainWindowSeconds)
   ? FMath::Clamp(FinisherChainWindowSeconds, 0.5f, 10.f) : 4.f;
 const bool bContinueChain = Now >= LastFinisherKillAt && Now - LastFinisherKillAt <= Window;
 FinisherSequenceCount = bContinueChain
   ? FMath::Min(FinisherSequenceCount + 1, 1000000) : 1;
 FinisherChainCount = FMath::Min(FinisherSequenceCount, 5);
 LastFinisherKillAt = Now;
 const int32 ChainStep = (FinisherSequenceCount - 1) % 5 + 1;
 const bool bContextual = IsValid(DefeatedEnemy) && ContextualFinisherTarget.Get()==DefeatedEnemy
     && ContextualFinisherStyle>=1 && ContextualFinisherStyle<=5;
 const int32 PeriodicSchool=DefeatedEnemy->GetPeriodicExecutionSchool();
 const int32 PeriodicStyle=MoonfallOmniattack::SpellExecutionStyle(PeriodicSchool,bBossKill);
 const int32 Style = bContextual ? ContextualFinisherStyle : (PeriodicStyle>0?PeriodicStyle:ChainStep);
 // Every confirmed kill contributes capped momentum, independent of queued
 // visual playback. Boss and shatter kills earn stronger resource rewards.
 const float KillRewardScale = bBossKill ? 2.f : (bShatterKill ? 1.5f : 1.f);
 if (FMath::IsFinite(MaxStamina) && MaxStamina > 0.f && FMath::IsFinite(Stamina)
     && FMath::IsFinite(FinisherStaminaRestore) && FinisherStaminaRestore > 0.f)
  Stamina = FMath::Clamp(Stamina + FMath::Clamp(FinisherStaminaRestore, 0.f, 25.f)
      * KillRewardScale, 0.f, MaxStamina);
 if (FMath::IsFinite(MaxMana) && MaxMana > 0.f && FMath::IsFinite(Mana)
     && FMath::IsFinite(FinisherManaRestore) && FinisherManaRestore > 0.f)
  Mana = FMath::Clamp(Mana + FMath::Clamp(FinisherManaRestore, 0.f, 25.f)
      * KillRewardScale, 0.f, MaxMana);
 if (FinisherChainCount >= 3 && FMath::IsFinite(FinisherMomentumDurationSeconds)
     && FinisherMomentumDurationSeconds >= 1.f)
  FinisherMomentumUntil = Now + FMath::Clamp(FinisherMomentumDurationSeconds, 1.f, 12.f);
 // Remote, menu-hidden or headless kills resolve defeat without ghost choreography.
 FPendingFinisher Pending;
 Pending.Target = DefeatedLocation;
 Pending.Style = Style;
 Pending.ChainStep = ChainStep;
 Pending.WeaponStyle = bContextual?ContextualFinisherWeapon:INDEX_NONE;
 Pending.School = bContextual?ContextualFinisherSchool:(PeriodicStyle>0?PeriodicSchool:INDEX_NONE);
 Pending.bSecondary = bContextual?bContextualFinisherSecondary:PeriodicStyle>0;
 Pending.WeaponCode = bContextual?ContextualFinisherWeaponCode:INDEX_NONE;
 Pending.WeaponInstance = bContextual?ContextualFinisherWeaponInstance:0;
 Pending.Enemy = DefeatedEnemy;
 Pending.bShatter = bShatterKill;
 Pending.bBoss = bBossKill;
 Pending.RequestedAt = Now;
 Pending.RequestedOrigin = GetActorLocation();
 // Even a skipped or overflowed take should retain the actual defeating weapon.
 DefeatedEnemy->SetFinisherDefeatWeapon(Pending.WeaponStyle);
 if (IsFinisherPresentationBlocked() || GetNetMode()==NM_DedicatedServer
     ||GetWorld()->IsPaused()||bRespawnInProgress||bWorldProgressLoadInProgress
     ||!IsValid(FinisherSlashA)||!IsValid(FinisherSlashB)||!IsValid(FinisherFlash)
     ||(Pending.WeaponCode!=INDEX_NONE&&(Pending.WeaponCode!=GetEquipmentSlotCode(0)
        ||Pending.WeaponInstance!=WornRuneInstanceIds[0]))
     || !MoonfallOmniattack::CanReplayExecution(0.f,0.0,FVector::DistSquared(Pending.Target,Pending.RequestedOrigin))) {
  if (IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Style);
  return Style;
 }
 const float ActiveDuration=bReduceMotion?0.22f:NativeFinisherDuration;
 if (PendingFinishers.Num()>0||(Now>=NativeFinisherStartedAt&&Now-NativeFinisherStartedAt<ActiveDuration)
     ||ActiveExecutionMontage.IsValid()) {
  // A kill may arrive after the logical clock expires but before Tick retires
  // its montage. Queue it rather than losing the old montage's ownership.
  // Estimate the earliest available presentation slot using the same motion
  // clock as playback. Excess kills resolve immediately without losing rewards.
  float Wait=FMath::Max(0.f,ActiveDuration-(Now-NativeFinisherStartedAt));
  for(const FPendingFinisher& Queued:PendingFinishers){
   if(!Queued.Enemy.IsValid()||!MoonfallOmniattack::CanQueueExecution(Now-Queued.RequestedAt+Wait))continue;
   Wait+=MoonfallOmniattack::ExecutionMotion(Queued.Style,Queued.WeaponStyle,Queued.bBoss,bReduceMotion).Duration;
  }
  if(PendingFinishers.Num()<MaxPendingFinishers&&MoonfallOmniattack::CanQueueExecution(Wait)) PendingFinishers.Add(Pending);
  else if(IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Style);
  return Style;
 }
 StartFinisherPresentation(Pending);
 return Style;
}

void AMoonfallHeroPawn::StartFinisherPresentation(const FPendingFinisher& Pending)
{
 if(!GetWorld())return;
 TGuardValue<bool> CombatActionGuard(bResolvingCombatAction,true);
 const uint32 Epoch=++ExecutionPresentationEpoch;
 const TWeakObjectPtr<UWorld> PresentationWorld=GetWorld();
 const auto ContextLive=[this,Epoch,PresentationWorld,&Pending](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&PresentationWorld.IsValid()
      &&GetWorld()==PresentationWorld.Get()&&!GetWorld()->IsPaused()
      &&Epoch==ExecutionPresentationEpoch&&!IsFinisherPresentationBlocked()
      &&(Pending.WeaponCode==INDEX_NONE||(Pending.WeaponCode==GetEquipmentSlotCode(0)
         &&Pending.WeaponInstance==WornRuneInstanceIds[0]));
 };
 AMoonfallEnemy* DefeatedEnemy=Pending.Enemy.Get();
 if(IsValid(DefeatedEnemy)) DefeatedEnemy->SetFinisherDefeatWeapon(Pending.WeaponStyle);
 if(IsValid(DefeatedEnemy)) DefeatedEnemy->BeginFinisherDefeat(Pending.Style);
 if(!ContextLive())return;
 NativeFinisherStartedAt=GetWorld()->GetTimeSeconds();
 ActiveExecutionVictim=Pending.Enemy;
 NativeFinisherOrigin=GetActorLocation();
 NativeFinisherTarget=Pending.Target;
 NativeFinisherForward=(NativeFinisherTarget-NativeFinisherOrigin).GetSafeNormal2D();
 if(NativeFinisherForward.IsNearlyZero())NativeFinisherForward=GetActorForwardVector().GetSafeNormal2D();
 NativeFinisherStyle=FMath::Clamp(Pending.Style,1,5);
 NativeFinisherWeapon=Pending.WeaponStyle;
 NativeFinisherSchool=Pending.School;
 bNativeFinisherSecondary=Pending.bSecondary;
 NativeFinisherWeaponCode=Pending.WeaponCode;
 NativeFinisherWeaponInstance=Pending.WeaponInstance;
 bNativeFinisherShatter=Pending.bShatter;
 bNativeFinisherBoss=Pending.bBoss;
 const auto Motion=MoonfallOmniattack::ExecutionMotion(NativeFinisherStyle,NativeFinisherWeapon,bNativeFinisherBoss,bReduceMotion);
 NativeFinisherDuration=Motion.Duration;
 bExecutionImpactPlayed=false;
 ActiveExecutionMontage.Reset();
 if(!bReduceMotion&&GetMesh()&&NativeFinisherSchool==INDEX_NONE){
  if(UAnimInstance* Anim=GetMesh()->GetAnimInstance()){
   UAnimMontage* Montage=nullptr;
   float PlaybackRate=0.f;
   bool bWeaponTake=false;
   const auto TryTake=[&](UAnimMontage* Candidate,bool bWeapon){
    if(IsValid(Montage)||!IsValid(Candidate))return;
    const float Rate=MoonfallOmniattack::ExecutionMontageRate(Candidate->GetPlayLength(),Candidate->RateScale,NativeFinisherDuration);
    if(Rate<=0.f)return;
    Montage=Candidate;PlaybackRate=Rate;bWeaponTake=bWeapon;
   };
   const int32 VariantSlot=MoonfallOmniattack::ExecutionVariantSlot(NativeFinisherWeapon,NativeFinisherStyle);
   static_assert(UE_ARRAY_COUNT(ExecutionAlternateNext)==MoonfallOmniattack::ExecutionVariantCount,"Execution slot count");
   // Do not animate a weapon the hero has since put away.
   if(VariantSlot>=0&&NativeFinisherWeaponCode==GetEquipmentSlotCode(0)
       &&NativeFinisherWeaponInstance==WornRuneInstanceIds[0]
       &&NativeFinisherWeapon==static_cast<int32>(GetEquippedWeaponMoveset())){
    if(const auto* Set=WeaponMontageSets.Find(static_cast<EMoonfallWeaponMoveset>(NativeFinisherWeapon))){
     const int32 Slot=NativeFinisherStyle-1;
     UAnimMontage* Alternate=Set->AlternateExecutionMontages.Num()<=5&&Set->AlternateExecutionMontages.IsValidIndex(Slot)
         ?Set->AlternateExecutionMontages[Slot].Get():nullptr;
     UAnimMontage* Primary=Set->ExecutionMontages.Num()<=5&&Set->ExecutionMontages.IsValidIndex(Slot)
         ?Set->ExecutionMontages[Slot].Get():nullptr;
     if(ExecutionAlternateNext[VariantSlot])TryTake(Alternate,true);
     TryTake(Primary,true);
     TryTake(Alternate,true);
    }
   }
   if(FinisherMontages.IsValidIndex(NativeFinisherStyle-1))
    TryTake(FinisherMontages[NativeFinisherStyle-1].Get(),false);
   if(IsValid(Montage)){
    ActiveExecutionMontage=Montage;
    const float Played=Anim->Montage_Play(Montage,PlaybackRate);
    if(!ContextLive())return;
    if(!FMath::IsFinite(Played)||Played<=0.f)ActiveExecutionMontage.Reset();
    else if(bWeaponTake&&VariantSlot>=0)ExecutionAlternateNext[VariantSlot]=!ExecutionAlternateNext[VariantSlot];
   }
  }
 }
 if(Epoch!=ExecutionPresentationEpoch||!ContextLive())return;
 OnFinisherChain(Pending.ChainStep,Pending.bShatter,Pending.bBoss);
 if(ContextLive()){
  if(NativeFinisherSchool!=INDEX_NONE)
   OnSpellExecutionStarted(NativeFinisherSchool,NativeFinisherTarget,NativeFinisherDuration,bNativeFinisherSecondary);
  else
   OnContextualExecution(NativeFinisherStyle,NativeFinisherWeapon,NativeFinisherTarget,NativeFinisherDuration);
 }
}

void AMoonfallHeroPawn::PlayExecutionImpactCue()
{
 // One local cue per presentation, including reduced-motion mode.
 if(bExecutionImpactPlayed)return;
 bExecutionImpactPlayed=true;
 if(!GetWorld()||GetNetMode()==NM_DedicatedServer||IsFinisherPresentationBlocked()
     ||GetWorld()->IsPaused()||!IsLocallyControlled()||NativeFinisherTarget.ContainsNaN())return;
 TGuardValue<bool> ContactGuard(bResolvingCombatAction,true);
 const TWeakObjectPtr<UWorld> ContactWorld=GetWorld();
 const uint32 ContactEpoch=ExecutionPresentationEpoch;
 const uint32 ContactFXEpoch=SpellFXEpoch;
 const auto Impact=MoonfallImpactFeedback::ExecutionContact(ImpactCameraOffset,LastOffensiveImpactAt,
     GetWorld()->GetTimeSeconds(),NativeFinisherSchool!=INDEX_NONE
         ?MoonfallOmniattack::SpellExecutionImpactProfile(NativeFinisherSchool,bNativeFinisherSecondary).Light
         :MoonfallOmniattack::ExecutionImpactProfile(NativeFinisherWeapon).Light,
     bNativeFinisherBoss,bNativeFinisherShatter,bReduceMotion,false);
 ImpactCameraOffset=Impact.Offset;
 LastOffensiveImpactAt=Impact.LastAt;
 // Muting the optional sound does not mute the contact event or camera cue.
 if(NativeFinisherSchool!=INDEX_NONE)
  OnSpellExecutionContact(NativeFinisherSchool,NativeFinisherTarget,bNativeFinisherBoss,bNativeFinisherShatter,bNativeFinisherSecondary,bReduceMotion);
 else
  OnExecutionContact(NativeFinisherStyle,NativeFinisherWeapon,NativeFinisherTarget,bNativeFinisherBoss,bNativeFinisherShatter,bReduceMotion);
 if(!IsValid(this)||IsActorBeingDestroyed()||!ContactWorld.IsValid()||GetWorld()!=ContactWorld.Get()
    ||ContactEpoch!=ExecutionPresentationEpoch||GetWorld()->IsPaused()||IsFinisherPresentationBlocked()
    ||!IsLocallyControlled())return;
 TGuardValue<bool> FeedbackGuard(bPublishingEnemyContactFeedback,true);
 USoundBase* Sound=bNativeFinisherBoss?BossFinisherImpactSound.Get():nullptr;
 if(!IsValid(Sound)&&bNativeFinisherShatter)Sound=ShatterFinisherImpactSound.Get();
 const int32 Slot=NativeFinisherStyle-1;
 if(!IsValid(Sound)&&NativeFinisherSchool!=INDEX_NONE&&SpellFinisherImpactSounds.Num()<=6
     &&SpellFinisherImpactSounds.IsValidIndex(NativeFinisherSchool))
  Sound=SpellFinisherImpactSounds[NativeFinisherSchool].Get();
 if(!IsValid(Sound)&&NativeFinisherSchool==INDEX_NONE&&NativeFinisherWeapon>=0&&NativeFinisherWeapon<MoonfallOmniattack::WeaponStyleCount
     &&NativeFinisherWeaponCode==GetEquipmentSlotCode(0)
     &&NativeFinisherWeaponInstance==WornRuneInstanceIds[0]){
  if(const auto* Set=WeaponMontageSets.Find(static_cast<EMoonfallWeaponMoveset>(NativeFinisherWeapon)))
   if(Set->ExecutionImpactSounds.Num()<=5&&Set->ExecutionImpactSounds.IsValidIndex(Slot))
    Sound=Set->ExecutionImpactSounds[Slot].Get();
 }
 if(!IsValid(Sound)&&NativeFinisherSchool==INDEX_NONE&&FinisherImpactSounds.IsValidIndex(Slot))Sound=FinisherImpactSounds[Slot].Get();
 const FVector ContactPoint=NativeFinisherTarget+FVector::UpVector*65.f;
 if(IsValid(Sound))
  TryPlayCombatImpactSound(Sound,ContactPoint,true,GetWorld()->GetTimeSeconds(),FinisherImpactVolume,
      NativeFinisherSchool!=INDEX_NONE&&!bNativeFinisherBoss
       ?MoonfallOmniattack::SpellExecutionImpactProfile(NativeFinisherSchool,bNativeFinisherSecondary).Pitch
       :MoonfallOmniattack::ExecutionSoundPitch(NativeFinisherWeapon,bNativeFinisherBoss),true);
 // Muted audio must not suppress the optional visual contact. Revalidate
 // both presentation epochs because external callbacks may cancel either.
 if(!IsValid(this)||IsActorBeingDestroyed()||!ContactWorld.IsValid()||GetWorld()!=ContactWorld.Get()
     ||ContactEpoch!=ExecutionPresentationEpoch||ContactFXEpoch!=SpellFXEpoch||GetWorld()->IsPaused()
     ||IsFinisherPresentationBlocked()||!IsLocallyControlled()||bReduceMotion
     ||!MoonfallImpactFeedback::AllowEnemyImpactVisual(FVector::DistSquared(GetActorLocation(),ContactPoint),2,true))return;
 const TObjectPtr<UNiagaraSystem>* Effect=bNativeFinisherBoss?FinisherContactEffects.Find(FName(TEXT("Boss"))):nullptr;
 if((!Effect||!IsValid(Effect->Get()))&&bNativeFinisherShatter)
  Effect=FinisherContactEffects.Find(FName(TEXT("Shatter")));
 if(!Effect||!IsValid(Effect->Get())){
  const FName Key(NativeFinisherSchool!=INDEX_NONE
      ?*FString::Printf(TEXT("Spell%d"),NativeFinisherSchool):*FString::Printf(TEXT("Style%d"),NativeFinisherStyle));
  Effect=FinisherContactEffects.Find(Key);
 }
 if(Effect&&IsValid(Effect->Get()))
  TryPlayBoundedSpellFX(Effect->Get(),ContactPoint,bNativeFinisherBoss?1.5f:bNativeFinisherShatter?1.25f:1.f,
      false,MoonfallImpactFeedback::SafeImpactLifetime(FinisherContactLifetime,.9f));
}

void AMoonfallHeroPawn::CancelExecutionPresentation()
{
 // Release state before stopping a montage: animation callbacks may run synchronously.
 TGuardValue<bool> CombatActionGuard(bResolvingCombatAction,true);
 ++ExecutionPresentationEpoch;
 const TWeakObjectPtr<UAnimMontage> MontageToStop=ActiveExecutionMontage;
 ActiveExecutionMontage.Reset();
 TArray<FPendingFinisher> Skipped=MoveTemp(PendingFinishers);
 PendingFinishers.Reset();
 NativeFinisherStartedAt=-100.f;
 bExecutionImpactPlayed=true;
 const TWeakObjectPtr<AMoonfallEnemy> Victim=ActiveExecutionVictim;
 ActiveExecutionVictim.Reset();
 if(auto* Enemy=Victim.Get())Enemy->ReleaseFinisherDefeat();
 for(const FPendingFinisher& Pending:Skipped)
  if(auto* WaitingEnemy=Pending.Enemy.Get())WaitingEnemy->BeginFinisherDefeat(Pending.Style);
 if(IsValid(FinisherSlashA))FinisherSlashA->SetHiddenInGame(true);
 if(IsValid(FinisherSlashB))FinisherSlashB->SetHiddenInGame(true);
 if(IsValid(FinisherFlash))FinisherFlash->SetVisibility(false);
 if(UAnimMontage* Montage=MontageToStop.Get())
  if(GetMesh())if(UAnimInstance* Anim=GetMesh()->GetAnimInstance())
   if(Anim->Montage_IsPlaying(Montage))Anim->Montage_Stop(0.08f,Montage);
}

void AMoonfallHeroPawn::UpdateNativeFinisher(float DeltaSeconds)
{
 if(!GetWorld())return;
 const float Now=GetWorld()->GetTimeSeconds();
 float Age=Now-NativeFinisherStartedAt;
 float Duration=bReduceMotion?0.22f:NativeFinisherDuration;
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(Age)||!FMath::IsFinite(Duration)||Duration<=0.f){
  CancelExecutionPresentation();
  return;
 }
 const bool bMissingFinisherVisuals=!IsValid(FinisherSlashA)||!IsValid(FinisherSlashB)||!IsValid(FinisherFlash);
 const bool bBlocked=IsFinisherPresentationBlocked()||GetNetMode()==NM_DedicatedServer||bMissingFinisherVisuals
     ||GetWorld()->IsPaused()||bRespawnInProgress||bWorldProgressLoadInProgress;
 // Active visuals never follow a new weapon or trail behind a moving hero.
 if(Age>=0.f&&Age<Duration&&(!MoonfallOmniattack::ExecutionTravelSafe(FVector::DistSquared(GetActorLocation(),NativeFinisherOrigin))
     ||(NativeFinisherWeaponCode!=INDEX_NONE&&(NativeFinisherWeaponCode!=GetEquipmentSlotCode(0)
        ||NativeFinisherWeaponInstance!=WornRuneInstanceIds[0])))){
  CancelExecutionPresentation();
  return;
 }
 if(bBlocked||(bReduceMotion&&ActiveExecutionMontage.IsValid())){
  TGuardValue<bool> CombatActionGuard(bResolvingCombatAction,true);
  const uint32 StopEpoch=++ExecutionPresentationEpoch;
  const TWeakObjectPtr<UWorld> StopWorld=GetWorld();
  const TWeakObjectPtr<UAnimMontage> MontageToStop=ActiveExecutionMontage;
  ActiveExecutionMontage.Reset();
  if(UAnimMontage* Montage=MontageToStop.Get())
   if(GetMesh())if(UAnimInstance* Anim=GetMesh()->GetAnimInstance())
    if(Anim->Montage_IsPlaying(Montage))Anim->Montage_Stop(0.08f,Montage);
  if(!IsValid(this)||IsActorBeingDestroyed()||!StopWorld.IsValid()||GetWorld()!=StopWorld.Get()
      ||StopEpoch!=ExecutionPresentationEpoch)return;
 }
 if(bBlocked){
  // Move the queue out before callbacks; never replay it on menu close.
  TArray<FPendingFinisher> Skipped=MoveTemp(PendingFinishers);
  PendingFinishers.Reset();
  NativeFinisherStartedAt=-100.f;
 bExecutionImpactPlayed=true;
  const TWeakObjectPtr<AMoonfallEnemy> Victim=ActiveExecutionVictim;
  ActiveExecutionVictim.Reset();
  if(auto* Enemy=Victim.Get())Enemy->ReleaseFinisherDefeat();
  for(const FPendingFinisher& Pending:Skipped)
   if(auto* WaitingEnemy=Pending.Enemy.Get())WaitingEnemy->BeginFinisherDefeat(Pending.Style);
  if(IsValid(FinisherSlashA))FinisherSlashA->SetHiddenInGame(true);
  if(IsValid(FinisherSlashB))FinisherSlashB->SetHiddenInGame(true);
  if(IsValid(FinisherFlash))FinisherFlash->SetVisibility(false);
  return;
 }
 // Retire the previous authored take before starting another, even if its
 // blend or asset timing outlasted the bounded native presentation clock.
 if((!FMath::IsFinite(Age)||Age<0.f||Age>=Duration)&&ActiveExecutionMontage.IsValid()){
  TGuardValue<bool> CombatActionGuard(bResolvingCombatAction,true);
  const uint32 RetireEpoch=ExecutionPresentationEpoch;
  const TWeakObjectPtr<UWorld> RetireWorld=GetWorld();
  const TWeakObjectPtr<UAnimMontage> RetiredMontage=ActiveExecutionMontage;
  ActiveExecutionMontage.Reset();
  if(UAnimMontage* Montage=RetiredMontage.Get())
   if(GetMesh())if(UAnimInstance* Anim=GetMesh()->GetAnimInstance())
    if(Anim->Montage_IsPlaying(Montage))Anim->Montage_Stop(0.08f,Montage);
  if(!IsValid(this)||IsActorBeingDestroyed()||!RetireWorld.IsValid()||GetWorld()!=RetireWorld.Get()
      ||RetireEpoch!=ExecutionPresentationEpoch||IsFinisherPresentationBlocked())return;
 }
 // Natural completion leaves the victim on its own collapse clock. A later
 // guard or jump must not re-release an already completed presentation.
 if(Age>=Duration)ActiveExecutionVictim.Reset();
 // Discard stale presentations rather than yanking the player toward old kills.
 while(Age>=Duration&&PendingFinishers.Num()>0){
  const FPendingFinisher Pending=PendingFinishers[0];
  PendingFinishers.RemoveAt(0);
  const FVector Position=GetActorLocation();
  if(!Pending.Enemy.IsValid()||Pending.Enemy->IsActorBeingDestroyed()||Pending.Enemy->GetWorld()!=GetWorld()
       ||(Pending.WeaponCode!=INDEX_NONE&&(Pending.WeaponCode!=GetEquipmentSlotCode(0)
       ||Pending.WeaponInstance!=WornRuneInstanceIds[0]))
       ||!MoonfallOmniattack::CanReplayExecution(Now-Pending.RequestedAt,
       FVector::DistSquared(Position,Pending.RequestedOrigin),FVector::DistSquared(Position,Pending.Target))){
   const uint32 SkippedEpoch=ExecutionPresentationEpoch;
   const TWeakObjectPtr<UWorld> SkippedWorld=GetWorld();
   if(auto* WaitingEnemy=Pending.Enemy.Get())WaitingEnemy->BeginFinisherDefeat(Pending.Style);
   if(!IsValid(this)||IsActorBeingDestroyed()||!SkippedWorld.IsValid()||GetWorld()!=SkippedWorld.Get()
       ||SkippedEpoch!=ExecutionPresentationEpoch||IsFinisherPresentationBlocked())return;
   continue;
  }
  const TWeakObjectPtr<UWorld> ReplayWorld=GetWorld();
  const uint32 ExpectedEpoch=ExecutionPresentationEpoch+1u;
  StartFinisherPresentation(Pending);
  if(!IsValid(this)||IsActorBeingDestroyed()||!ReplayWorld.IsValid()||GetWorld()!=ReplayWorld.Get()
     ||ExpectedEpoch!=ExecutionPresentationEpoch||IsFinisherPresentationBlocked()||GetWorld()->IsPaused()
     ||!IsValid(FinisherSlashA)||!IsValid(FinisherSlashB)||!IsValid(FinisherFlash))return;
  Age=Now-NativeFinisherStartedAt;
  if(!FMath::IsFinite(Age)||Age<0.f||Age>=NativeFinisherDuration)return;
  Duration=bReduceMotion?0.22f:NativeFinisherDuration;
  break;
 }
 const auto AudioMotion=MoonfallOmniattack::ExecutionMotion(NativeFinisherStyle,NativeFinisherWeapon,bNativeFinisherBoss,bReduceMotion);
 if(MoonfallOmniattack::ExecutionCueDue(Age,Duration,AudioMotion.Impact,bExecutionImpactPlayed)){
  const uint32 CueEpoch=ExecutionPresentationEpoch;
  const TWeakObjectPtr<UWorld> CueWorld=GetWorld();
  PlayExecutionImpactCue();
  if(!IsValid(this)||IsActorBeingDestroyed()||!CueWorld.IsValid()||GetWorld()!=CueWorld.Get()
      ||CueEpoch!=ExecutionPresentationEpoch||IsFinisherPresentationBlocked()||GetWorld()->IsPaused()
      ||!IsValid(FinisherSlashA)||!IsValid(FinisherSlashB)||!IsValid(FinisherFlash))return;
 }
 if(!FMath::IsFinite(Age)||Age<0.f||Age>=Duration||bReduceMotion){
  if(UAnimMontage* Montage=ActiveExecutionMontage.Get()){
   UAnimInstance* Anim=GetMesh()?GetMesh()->GetAnimInstance():nullptr;
   if(!Anim||!Anim->Montage_IsPlaying(Montage))ActiveExecutionMontage.Reset();
  }
  FinisherSlashA->SetHiddenInGame(true);
  FinisherSlashB->SetHiddenInGame(true);
  FinisherFlash->SetVisibility(false);
  return;
 }
 const float T = FMath::Clamp(Age / Duration, 0.f, 1.f);
 const auto Motion=MoonfallOmniattack::ExecutionMotion(NativeFinisherStyle,NativeFinisherWeapon,bNativeFinisherBoss,false);
 const float Envelope = FMath::Sin(T * PI);
 const auto ImpactProfile=MoonfallOmniattack::ExecutionImpactProfile(NativeFinisherWeapon);
 const float ContactBlend=MoonfallOmniattack::ExecutionTrailContact(Age,Motion.Duration*Motion.Impact,Motion.Duration);
 if(NativeFinisherSchool!=INDEX_NONE){
  const auto Element=MoonfallOmniattack::SpellExecutionImpactProfile(NativeFinisherSchool,bNativeFinisherSecondary);
  FinisherSlashA->SetHiddenInGame(true);
  FinisherSlashB->SetHiddenInGame(true);
  FinisherFlash->SetWorldLocation(NativeFinisherTarget+FVector::UpVector*65.f);
  FinisherFlash->SetLightColor(FLinearColor(Element.R,Element.G,Element.B));
  FinisherFlash->SetAttenuationRadius(420.f*Element.Radius);
  FinisherFlash->SetIntensity(FMath::Min(2900.f,(bNativeFinisherBoss?2600.f:1800.f)*Element.Light*ContactBlend));
  FinisherFlash->SetVisibility(ContactBlend>0.f);
  return;
 }
 // Snapshot facing and style on kill so moving or chaining the next attack
 // does not bend this finisher's trajectory toward an unrelated target.
 const FVector Origin = NativeFinisherOrigin;
 const FVector Forward = NativeFinisherForward;
 const FVector Side = FVector::CrossProduct(FVector::UpVector, Forward);
 const int32 Style = FMath::Clamp(NativeFinisherStyle, 1, 5);
 // Five distinct readable movements: crossing cleave, rising strike,
 // double sweep, spinning slash, and final descending execution.
 const float Spin = (Style == 4 ? 2.f * PI : PI) * T;
 const float Sweep = FMath::Sin((T - 0.5f) * PI);
 const float Lateral = Style == 1 ? 110.f * Sweep
   : Style == 2 ? -65.f + 130.f * T
   : Style == 3 ? 130.f * Sweep
   : Style == 4 ? 115.f * FMath::Cos(Spin)
   : 70.f * FMath::Sin(Spin);
 const float Height = Style == 2 ? 55.f + T * 150.f
   : Style == 5 ? 245.f - T * 165.f
   : 105.f + 60.f * FMath::Sin(Spin);
 const float Reach=FMath::Clamp(static_cast<float>(FVector::Dist2D(Origin,NativeFinisherTarget)),35.f,160.f);
 const FVector SweepCenter = Origin + Forward * (Reach*(0.60f+0.40f*Envelope))
    + Side * (Lateral*Motion.Width) + FVector::UpVector * Height;
 const FVector ContactCenter=NativeFinisherTarget+FVector::UpVector*65.f;
 const FVector Center=FMath::Lerp(SweepCenter,ContactCenter,ContactBlend*0.75f);
 const float BladeLength = (bNativeFinisherBoss ? 3.2f : (bNativeFinisherShatter ? 2.8f : 2.25f))*ImpactProfile.Length;
 const float Tilt = Style == 2 ? 70.f - 140.f * T
   : Style == 5 ? -70.f + 140.f * T : 110.f * Sweep;
 const FRotator SlashRotation = FRotationMatrix::MakeFromX(Forward).Rotator()
   + FRotator(Tilt, 0.f, Style == 4 ? FMath::RadiansToDegrees(Spin) : 35.f * Sweep);
 FinisherSlashA->SetWorldLocationAndRotation(Center, SlashRotation);
 FinisherSlashA->SetWorldScale3D(FVector(BladeLength * Envelope, 0.055f*ImpactProfile.Thickness, 0.025f*ImpactProfile.Thickness));
 FinisherSlashA->SetHiddenInGame(bReduceMotion);
 FinisherSlashB->SetWorldLocationAndRotation(Center + Side * 35.f - FVector::UpVector * 30.f,
   SlashRotation + FRotator(Style == 3 ? -55.f : 48.f, 0.f, 0.f));
 FinisherSlashB->SetWorldScale3D(FVector(BladeLength * ImpactProfile.Secondary * Envelope, 0.045f*ImpactProfile.Thickness, 0.023f*ImpactProfile.Thickness));
 FinisherSlashB->SetHiddenInGame(bReduceMotion || Style == 2);
 // Center the impact light on the defeated target, not the traveling blade trail.
 FinisherFlash->SetWorldLocation(NativeFinisherTarget+FVector::UpVector*65.f);
 FinisherFlash->SetLightColor(bNativeFinisherShatter ? FLinearColor(1.f, 0.25f, 0.8f)
   : FLinearColor(ImpactProfile.R,ImpactProfile.G,ImpactProfile.B));
 const float Contact=MoonfallOmniattack::ExecutionContact(Age,Motion.Duration*Motion.Impact,Motion.Duration*0.20f);
 FinisherFlash->SetAttenuationRadius(420.f*ImpactProfile.Radius);
 FinisherFlash->SetIntensity(FMath::Min(2900.f,(bNativeFinisherBoss?2600.f:1800.f)*ImpactProfile.Light*Contact));
 FinisherFlash->SetVisibility(Contact>0.f);
}

AMoonfallUnrealGameMode* AMoonfallHeroPawn::GetMasteryPreviewOwner() const
{
 if(!HasAuthority()||!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()
    ||!IsPlayerControlled()||!IsLocallyControlled()
    ||UGameplayStatics::GetPlayerPawn(this,0)!=this
    ||!bWorldProgressInitialized||bWorldProgressLoadInProgress||bPersistentSaveWritesBlocked)
  return nullptr;
 return MasteryPreviewMode(GetWorld());
}
float AMoonfallHeroPawn::SkillMasteryBonus(MoonfallSkillMastery::Skill Skill) const
{
 const auto* Mode=GetMasteryPreviewOwner();
 return Mode?MoonfallSkillMastery::PassiveBonusBps(Mode->MasterySessionLedger,Skill)*0.0001f:0.f;
}
void AMoonfallHeroPawn::AwardConfirmedSkillMastery(MoonfallSkillMastery::Action Action, MoonfallSkillMastery::Challenge Challenge)
{
 if(!FMath::IsFinite(Health)||Health<=0.f||bWorldProgressSaveInProgress)return;
 if(auto* Mode=GetMasteryPreviewOwner()){
  if(MoonfallSkillMastery::TryAward(Mode->MasterySessionLedger,Action,true,Mode->MasterySessionLedger,Challenge))
   Mode->bMasteryLedgerRestored=true;
 }
}
bool AMoonfallHeroPawn::CanUseCampaignElementMastery() const{
 if(IsMasteryCheckpointPreview()||!HasAuthority()||!GetWorld()||GetNetMode()!=NM_Standalone
    ||IsActorBeingDestroyed()||!IsPlayerControlled()||!IsLocallyControlled()
    ||UGameplayStatics::GetPlayerPawn(this,0)!=this||!bWorldProgressInitialized
    ||bWorldProgressLoadInProgress||bPersistentSaveWritesBlocked)return false;
 const auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>();
 return IsValid(Mode)&&!Mode->IsActorBeingDestroyed()&&!Mode->IsA(AMoonfallNorthPreviewGameMode::StaticClass());
}
int32 AMoonfallHeroPawn::GetElementMasteryXP(int32 School) const{
 if(!MoonfallSkillMastery::IsElementSchool(School))return -1;
 if(const auto* Mode=GetMasteryPreviewOwner())
  return MoonfallSkillMastery::Valid(Mode->MasterySessionLedger)?Mode->MasterySessionLedger.ElementXP[School]:-1;
 return CanUseCampaignElementMastery()&&MoonfallSkillMastery::Valid(CampaignElementMastery)
     ?CampaignElementMastery.ElementXP[School]:-1;
}
int32 AMoonfallHeroPawn::GetElementMasteryRank(int32 School) const{
 return MoonfallSkillMastery::Rank(GetElementMasteryXP(School));
}
bool AMoonfallHeroPawn::HasSageTechnique(int32 Id) const{
 const int School=MoonfallSpellBook::TechniqueSchool(Id),Partner=MoonfallSpellBook::TechniquePartner(Id);
 return School>=0&&Partner>=0&&MoonfallSpellBook::TechniqueUnlocked(Id,
     GetElementMasteryRank(School),GetElementMasteryRank(Partner),GetTotalDefeatedDungeonBosses(),GetSageDiscoveryBits());
}
void AMoonfallHeroPawn::RecordSageDiscovery(int32 School,int32 Reaction,float ConfirmedAmount){
 if(!CanUseCampaignElementMastery()||bWorldProgressSaveInProgress
    ||!FMath::IsFinite(Health)||Health<=0.f)return;
 MoonfallFirstlightTutorial::RecordSageDiscovery(SageDiscoveryBits,School,Reaction,ConfirmedAmount,true);
}
float AMoonfallHeroPawn::ElementMasteryBonus(int32 School) const{
 const int Rank=GetElementMasteryRank(School);
 const int Partner=MoonfallSkillMastery::SynthesisPartner(School);
 if(Partner<0)return 0.f;
 if(Rank<0||Rank>MoonfallSkillMastery::MaxRank)return 0.f;
 const auto Fusion=MoonfallSkillMastery::Synthesis(School,Rank,
     GetElementMasteryRank(Partner),GetTotalDefeatedDungeonBosses());
 const auto Echo=MoonfallSkillMastery::BossEcho(School,
     GetDefeatedDungeonBossCount(MoonfallSkillMastery::EchoRegion(School)));
 return MoonfallSkillMastery::CombinedElementBonusBps(Rank,Fusion.BonusBps,Echo.BonusBps)*0.0001f;
}
void AMoonfallHeroPawn::AwardElementVictory(int32 School,MoonfallSkillMastery::Challenge Challenge){
 if(!FMath::IsFinite(Health)||Health<=0.f||bWorldProgressSaveInProgress)return;
 if(auto* Mode=GetMasteryPreviewOwner()){
  if(MoonfallSkillMastery::TryAwardElementVictory(Mode->MasterySessionLedger,School,true,Mode->MasterySessionLedger,Challenge))
   Mode->bMasteryLedgerRestored=true;
 }else if(CanUseCampaignElementMastery()){
  MoonfallSkillMastery::TryAwardElementVictory(CampaignElementMastery,School,true,CampaignElementMastery,Challenge);
 }
}
void AMoonfallHeroPawn::AwardRestorationMastery(float ActualHeal,float Now,bool Combat){
 if(!FMath::IsFinite(Health)||Health<=0.f||bWorldProgressSaveInProgress)return;
 bool Earned=false;
 if(auto* Mode=GetMasteryPreviewOwner()){
  Earned=MoonfallSkillMastery::TryAwardRestoration(Mode->MasterySessionLedger,ActualHeal,MaxHealth,
       Combat,Now,NextRestorationMasteryAt,Mode->MasterySessionLedger);
  if(Earned)Mode->bMasteryLedgerRestored=true;
 }else if(CanUseCampaignElementMastery()){
  Earned=MoonfallSkillMastery::TryAwardRestoration(CampaignElementMastery,ActualHeal,MaxHealth,
       Combat,Now,NextRestorationMasteryAt,CampaignElementMastery);
 }
 if(Earned)NextRestorationMasteryAt=Now+MoonfallSkillMastery::RestorationAwardInterval;
}
int32 AMoonfallHeroPawn::GetSkillMasteryXP(int32 SkillIndex) const
{
 const auto* Mode=GetMasteryPreviewOwner();
 return Mode?MoonfallSkillMastery::XPFor(Mode->MasterySessionLedger,static_cast<MoonfallSkillMastery::Skill>(SkillIndex)):-1;
}
int32 AMoonfallHeroPawn::GetSkillMasteryRank(int32 SkillIndex) const
{
 return MoonfallSkillMastery::Rank(GetSkillMasteryXP(SkillIndex));
}

bool AMoonfallHeroPawn::TryCollectMasteryOrb(int32 Region,int32 Index,MoonfallSkillMastery::Orb Kind)
{
 if(!FMath::IsFinite(Health)||Health<=0.f||bWorldProgressSaveInProgress
     ||!MoonfallSkillMastery::IsRouteID(Region,Index))return false;
 auto* Mode=GetMasteryPreviewOwner();
 if(!Mode||!MoonfallSkillMastery::TryCollectWithTrailReward(Mode->MasterySessionLedger,Region,Index,Kind,true,Mode->MasterySessionLedger))return false;
 Mode->bMasteryLedgerRestored=true;
 return true;
}
void AMoonfallHeroPawn::PossessedBy(AController* NewController)
{
 // No queued action or reward window may cross controller ownership.
 PerfectDodgeWindowStartedAt = -1.f;
 PerfectDodgeWindowUntil = -1.f;
 DodgeExecutionTarget.Reset();
 DodgeExecutionUntil=-1.f;
 SwordBuffer.Clear();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 CancelExecutionPresentation();
 Super::PossessedBy(NewController);
 // The first player can possess an already initialized pawn after BeginPlay.
 // Defer until the controller's pawn and the local player identity are settled.
 if(HasAuthority()&&GetWorld()&&!IsActorBeingDestroyed()&&bWorldProgressInitialized
     &&IsMasteryCheckpointPreview()&&IsValid(NewController)&&NewController->IsPlayerController())
  GetWorldTimerManager().SetTimerForNextTick(this,&AMoonfallHeroPawn::ReconcileMasteryOrbOverlaps);
}
void AMoonfallHeroPawn::UnPossessed()
{
 PerfectDodgeWindowStartedAt = -1.f;
 PerfectDodgeWindowUntil = -1.f;
 DodgeExecutionTarget.Reset();
 DodgeExecutionUntil=-1.f;
 SwordBuffer.Clear();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 CancelExecutionPresentation();
 Super::UnPossessed();
}
bool AMoonfallHeroPawn::TeleportTo(const FVector& DestLocation, const FRotator& DestRotation, bool bIsATest, bool bNoCheck)
{
 // Navigation probes must not discard the player's real input.
 if(bIsATest)return Super::TeleportTo(DestLocation,DestRotation,bIsATest,bNoCheck);
 // Clear before relocation, including a blocked attempt: overlap callbacks
 // must not dispatch an action accepted at the previous location.
 PerfectDodgeWindowStartedAt = -1.f;
 PerfectDodgeWindowUntil = -1.f;
 DodgeExecutionTarget.Reset();
 DodgeExecutionUntil=-1.f;
 SwordBuffer.Clear();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 TGuardValue<bool> CombatActionGuard(bResolvingCombatAction, true);
 const TWeakObjectPtr<UWorld> TravelWorld=GetWorld();
 CancelExecutionPresentation();
 if(!IsValid(this)||IsActorBeingDestroyed()||!TravelWorld.IsValid()||GetWorld()!=TravelWorld.Get())return false;
 return Super::TeleportTo(DestLocation,DestRotation,bIsATest,bNoCheck);
}
void AMoonfallHeroPawn::ReconcileMasteryOrbOverlaps()
{
 if(!GetMasteryPreviewOwner())return;
 for(TActorIterator<AMoonfallMasteryOrb> It(GetWorld());It;++It)
  if(IsValid(*It))It->CheckHeroAtSpawn(this);
}
int32 AMoonfallHeroPawn::GetRegionMasteryOrbCount(int32 Region) const
{
 const auto* Mode=GetMasteryPreviewOwner();
 return Mode?MoonfallSkillMastery::RegionOrbCount(Mode->MasterySessionLedger,Region):-1;
}
int32 AMoonfallHeroPawn::GetCompletedMasteryTrails(int32 Region) const
{
 const auto* Mode=GetMasteryPreviewOwner();
 return Mode?MoonfallSkillMastery::CompletedTrails(Mode->MasterySessionLedger,Region):-1;
}

int32 AMoonfallHeroPawn::GetMasteryTrailOrbCount(int32 Region,int32 Trail) const
{
 const auto* Mode=GetMasteryPreviewOwner();
 return Mode?MoonfallSkillMastery::TrailOrbCount(Mode->MasterySessionLedger,Region,Trail):-1;
}

void AMoonfallHeroPawn::AwardExperience(int32 Amount)
{
 if (Amount <= 0 || Health <= 0.f || Level >= 100) return;
 if (!GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress) return;
 // Validate the progression ledger and recovery inputs before mutating either.
 if (!FMath::IsFinite(Health) || !FMath::IsFinite(MaxHealth) || MaxHealth <= 0.f
     || Health > MaxHealth || !FMath::IsFinite(Mana) || !FMath::IsFinite(MaxMana) || MaxMana < 0.f
     || Mana < 0.f || Mana > MaxMana
     || Level < 1 || Experience < 0 || Experience > 1000000
     || ExperienceToNextLevel != 100 + (Level - 1) * 55) return;
 const int32 PreviousLevel = Level;
 Experience = FMath::Min(1000000, Experience + FMath::Clamp(Amount, 0, 100000));
 while (Experience >= ExperienceToNextLevel && Level < 100) {
  Experience -= ExperienceToNextLevel;
  ++Level;
  ExperienceToNextLevel = 100 + (Level - 1) * 55;
  MaxHealth += MoonfallAttributes::LevelHealthGain(1);
  SpellPowerMultiplier = MoonfallAttributes::LevelSpellPowerMultiplier(Level);
  Health = FMath::Min(MaxHealth, Health + 12.f);
  Mana = FMath::Min(MaxMana, Mana + 10.f);
 }
 if (Level >= 100) Experience = 0;
 // Publish only the final coherent progression state. A Blueprint listener
 // must not run between level mutations or before the max-level XP reset.
 if (Level != PreviousLevel) OnHealthChanged(Health, MaxHealth);
}

int32 AMoonfallHeroPawn::RollEquipmentCode(bool bEliteEnemy, bool bBossEnemy)
{
 if (!FMath::IsFinite(Health) || Health <= 0.f || Level < 1 || Level > 100) return 0;
 // Roll randomized item stats once at death; pickup is handled separately.
 // Keep boss/elite rewards meaningful: guaranteed epic for bosses, at least rare
 // for elites. Regular enemies use weighted chances with a modest level bias.
 const int32 NewTier = MoonfallAttributes::LootTier(Level,bEliteEnemy,bBossEnemy);
 const int32 LootRoll = FMath::RandRange(0, 9999);
 // Rarity uses the same owned-ring Luck budget across encounter ranks.
 LastLootRarity = MoonfallAttributes::LootRarityPrecise(Level,bEliteEnemy,bBossEnemy,LootRoll,
     GetNativeRingBonuses().LuckBps);
 LastLootTier = NewTier;
 // Enemy rank influences quality, not gear slot: any enemy can drop
 // equipment for any of the nine player slots.
 LastLootSlot = MoonfallEquipmentLayout::FullLootCategorySlot(
     FMath::RandRange(0, MoonfallEquipmentLayout::FullLootCategoryCount(MoonfallEquipmentLayout::ActiveSlotCount)-1),
     MoonfallEquipmentLayout::ActiveSlotCount);
 // Rare and better drops carry one randomized trait. Lower rarities may
 // roll a trait, but common items never do. These are encoded in item IDs.
 LastLootAffix = LastLootRarity == 0 ? 0
   : (LastLootRarity == 1 && FMath::RandRange(0, 99) < 60
     ? 0 : FMath::RandRange(1, 3));
 const int32 PreviousTier = GetLootComparisonTier(LastLootSlot);
 LastLootUpgrade = NewTier - PreviousTier;
 // Compact item code: affix (100000s), slot (10000s), rarity (1000s),
 // tier (units). Distinct drops persist until the player salvages them.
 const int32 ItemCode = MoonfallEquipmentLayout::EncodeFullItem(LastLootSlot,LastLootAffix,LastLootRarity,NewTier);
 return ItemCode;
}

// Legacy direct grant remains available for scripted rewards. Enemy deaths
// instead spawn a ground actor, so equipment is not auto-collected on kills.
void AMoonfallHeroPawn::AwardEquipmentDrop(bool bEliteEnemy, bool bBossEnemy)
{
 if(!HasAlignedInventoryInstances())return;
 if (!HasAuthority() || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return;
 if (!FMath::IsFinite(Health) || Health <= 0.f || !GetWorld() || IsActorBeingDestroyed()
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked) return;
 // Scripted rewards must honor the same persistent inventory capacity as
 // ground pickups. Do not roll or mutate last-loot UI when the bag is full.
 if (InventoryItemCodes.Num() >= 10000) return;
 if (!HasBagRoom()) return;
 TGuardValue<bool> TransactionGuard(bMerchantSaleInProgress,true);
 const int32 OldLootAffix = LastLootAffix;
 const int32 OldLootSlot = LastLootSlot;
 const int32 OldLootRarity = LastLootRarity;
 const int32 OldLootTier = LastLootTier;
 const int32 OldLootUpgrade = LastLootUpgrade;
 const int32 OldSelection = InventorySelection;
 const int32 ItemCode = RollEquipmentCode(bEliteEnemy, bBossEnemy);
 if (!ValidMoonfallItemCode(ItemCode)) return;
 // Keep every valid scripted reward in the bag without equipping it.
 // The paginated inventory supports growth beyond the former 30-slot limit.
 const int32 AddedIndex = InventoryItemCodes.Add(ItemCode);
 BagInstanceIds.Add(AllocateInventoryInstanceId());
 MarkEquipmentInventoryDirty();
 if (!SaveWorldProgress()) {
  InventoryItemCodes.RemoveAt(AddedIndex);
  BagInstanceIds.RemoveAt(AddedIndex);
  MarkEquipmentInventoryDirty();
  InventorySelection = OldSelection;
  LastLootAffix = OldLootAffix;
  LastLootSlot = OldLootSlot;
  LastLootRarity = OldLootRarity;
  LastLootTier = OldLootTier;
  LastLootUpgrade = OldLootUpgrade;
  return;
 }
 ReconcileCraftedInventorySelection();
 SecondsSinceLastWorldSave = 0.f;
 // Rewards are inventory choices only. Never auto-equip scripted drops;
 // the player chooses when to change weapon, armor, or accessory.
}
bool AMoonfallHeroPawn::CollectGroundEquipmentCode(int32 ItemCode)
{
 return CollectGroundEquipmentCodeImpl(ItemCode, INDEX_NONE);
}

bool AMoonfallHeroPawn::CollectDungeonTreasureCode(
 int32 ItemCode, int32 Zone, int32 Dungeon, int32 Chamber)
{
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5
     || Chamber <= 0 || Chamber >= 13) return false;
 const int32 Key = (Zone * 5 + Dungeon) * 14 + Chamber;
 if (!DungeonTreasureStates.IsValidIndex(Key)
     || DungeonTreasureStates[Key] != ItemCode || ItemCode <= 0) return false;
 return CollectGroundEquipmentCodeImpl(ItemCode, Key);
}

bool AMoonfallHeroPawn::CollectPersistedGroundEquipmentCode(int32 ItemCode, const FGuid& DropId)
{
 if (!HasAuthority() || bWorldProgressSaveInProgress || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (!DropId.IsValid() || bPersistentSaveWritesBlocked) return false;
 if (!GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress) return false;
 const FName LevelId(*UGameplayStatics::GetCurrentLevelName(this, true));
 const int32 Index = PendingWorldLoot.IndexOfByPredicate(
  [&](const FMoonfallWorldLootRecord& Record) {
   return Record.DropId == DropId && Record.ItemCode == ItemCode && Record.LevelId == LevelId;
  });
 if (Index == INDEX_NONE) return false;
 const FMoonfallWorldLootRecord Previous = PendingWorldLoot[Index];
 PendingWorldLoot.RemoveAt(Index);
 if (CollectGroundEquipmentCodeImpl(ItemCode, INDEX_NONE)) return true;
 PendingWorldLoot.Insert(Previous, Index);
 return false;
}

bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl(int32 ItemCode, int32 DungeonTreasureKey)
{
 if(!HasAlignedInventoryInstances())return false;
 if (!HasAuthority() || bWorldProgressSaveInProgress || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (Health <= 0.f || ItemCode <= 0) return false;
 // The shared transaction is also reached by direct Blueprint/C++ callers.
 if (!FMath::IsFinite(Health) || !GetWorld() || GetWorld()->IsPaused() || IsActorBeingDestroyed()
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked
     || bOptionsOpen || bInventoryOpen || bAtlasOpen || bTalentWebOpen
     || bCharacterStatsOpen || bResidentContextOpen || FocusedResident.IsValid()) return false;
 if (bCharacterRacePageOpen || bCharacterRepPageOpen || bCharacterProfessionsPageOpen
     || bSpellBookOpen || bQuestLogOpen) return false;
 if (!MoonfallEquipmentLayout::CanOperateFull(ItemCode,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Equip)) return false;
 const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(ItemCode);
 const int32 Affix = Decoded.Trait;
 const int32 SlotIndex = Decoded.Slot;
 const int32 Rarity = Decoded.Rarity;
 const int32 Tier = Decoded.Tier;
 // Ground loot remains in the world until it is safely recorded.
 // SaveGameToSlot is synchronous here; a failed save must leave pickup and
 // all last-loot UI values untouched, even when this code already exists.
 if (InventoryItemCodes.Num() >= 10000) return false;
 if (!HasBagRoom()) return false;
 TGuardValue<bool> TransactionGuard(bMerchantSaleInProgress,true);
 const int32 OldLootAffix = LastLootAffix;
 const int32 OldLootSlot = LastLootSlot;
 const int32 OldLootRarity = LastLootRarity;
 const int32 OldLootTier = LastLootTier;
 const int32 OldLootUpgrade = LastLootUpgrade;
 const int32 AddedIndex = InventoryItemCodes.Add(ItemCode);
 BagInstanceIds.Add(AllocateInventoryInstanceId());
 MarkEquipmentInventoryDirty();
 // Dungeon treasure is claimed in the SAME synchronous save as inventory.
 // If writing fails, restore both fields before another pickup attempt.
 const int32 PreviousTreasureState = DungeonTreasureKey != INDEX_NONE
   && DungeonTreasureStates.IsValidIndex(DungeonTreasureKey)
   ? DungeonTreasureStates[DungeonTreasureKey] : 0;
 if (DungeonTreasureKey != INDEX_NONE) {
  if (PreviousTreasureState != ItemCode) {
   InventoryItemCodes.RemoveAt(AddedIndex);
  BagInstanceIds.RemoveAt(AddedIndex);
  MarkEquipmentInventoryDirty();
   return false;
  }
  DungeonTreasureStates[DungeonTreasureKey] = -1;
 }
 LastLootAffix = Affix;
 LastLootSlot = SlotIndex;
 LastLootRarity = Rarity;
 LastLootTier = Tier;
 const int32 EquippedTier = GetLootComparisonTier(SlotIndex);
 LastLootUpgrade = Tier - EquippedTier;
 const auto OldRunes=RuneLedger.Bag;
 if(DungeonTreasureKey!=INDEX_NONE){
  using namespace MoonfallRuneSockets;
  RuneLedger.Bag.Grant(RollRuneDrop(DropSource::Dungeon,Level,FMath::RandRange(0,9999),FMath::RandRange(0,9999),FMath::RandRange(0,9999)));
 }
 if (!SaveWorldProgress()) {
  RuneLedger.Bag=OldRunes;
  InventoryItemCodes.RemoveAt(AddedIndex);
  BagInstanceIds.RemoveAt(AddedIndex);
  MarkEquipmentInventoryDirty();
  if (DungeonTreasureKey != INDEX_NONE)
   DungeonTreasureStates[DungeonTreasureKey] = PreviousTreasureState;
  LastLootAffix = OldLootAffix;
  LastLootSlot = OldLootSlot;
  LastLootRarity = OldLootRarity;
  LastLootTier = OldLootTier;
  LastLootUpgrade = OldLootUpgrade;
  return false;
 }
 // Publish pickup feedback only after the inventory and claim are durable.
 LastCollectedEquipmentCode=ItemCode;
 const int32 RecoveredFormula=MoonfallGeneratedRecipes::TreasureFormula(DungeonTreasureKey);
 LastCollectedRuneFormula=IsRuneFormulaKnown(RecoveredFormula)?RecoveredFormula:-1;
 if(LastCollectedRuneFormula>=0)LastLearnedRuneFormula=LastCollectedRuneFormula;
 LastCollectedEquipmentAt=GetWorld()->GetTimeSeconds();
 LastCollectedEquipmentGain=0;
 if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount){
  TArray<int32> Validated;GetValidatedEquipmentCodes(Validated);
  MoonfallEquipmentLayout::FFullLoadout Worn{};
  for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)Worn[Slot]=Validated[Slot];
  const int32 Copies=MoonfallEquipmentLayout::FullOwnedCopies(ItemCode,InventoryItemCodes);
  LastCollectedEquipmentGain=MoonfallEquipmentLayout::FullCandidateImprovement(ItemCode,Worn,
      MoonfallEquipmentLayout::ActiveSlotCount,Copies);
 }else{
  LastCollectedEquipmentGain=MoonfallEquipmentLayout::CandidateImprovement(ItemCode,
      ReadOwnedEquipmentLoadout(*this),MoonfallEquipmentLayout::ActiveSlotCount);
 }
 // This pickup was saved synchronously; avoid a duplicate autosave next Tick.
 SecondsSinceLastWorldSave = 0.f;
 return true;
}

bool AMoonfallHeroPawn::RegisterPersistentEquipmentDrops(const TArray<FMoonfallWorldLootRecord>& Drops,int32 RuneRewardId)
{
 if (!HasAuthority() || bWorldProgressSaveInProgress || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (!GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked
     || Drops.IsEmpty() || Drops.Num() > 3 || PendingWorldLoot.Num() + Drops.Num() > 512) return false;
 const FName LevelId(*UGameplayStatics::GetCurrentLevelName(this, true));
 if (LevelId.IsNone()) return false;
 TSet<FGuid> Batch;
 for (const FMoonfallWorldLootRecord& Record : Drops) {
  if (!Record.DropId.IsValid() || Batch.Contains(Record.DropId)
      || Record.LevelId != LevelId || !ValidMoonfallItemCode(Record.ItemCode)
      || Record.Location.ContainsNaN() || Record.Location.SizeSquared() >= 1.0e14f
      || PendingWorldLoot.ContainsByPredicate([&](const FMoonfallWorldLootRecord& Existing)
         { return Existing.DropId == Record.DropId; })) return false;
  Batch.Add(Record.DropId);
 }
 {
  TGuardValue<bool> TransactionGuard(bMerchantSaleInProgress,true);
  const int32 Before = PendingWorldLoot.Num();
  const auto OldRunes=RuneLedger.Bag;
  if(RuneRewardId>0&&RuneRewardId<MoonfallRuneSockets::RuneCount)
   RuneLedger.Bag.Grant(static_cast<MoonfallRuneSockets::Rune>(RuneRewardId));
  PendingWorldLoot.Append(Drops);
  if (!SaveWorldProgress()) { PendingWorldLoot.SetNum(Before);RuneLedger.Bag=OldRunes;return false; }
 }
 for (const FMoonfallWorldLootRecord& Record : Drops) {
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  if (AMoonfallGroundLoot* Loot = GetWorld()->SpawnActor<AMoonfallGroundLoot>(
      AMoonfallGroundLoot::StaticClass(), Record.Location, FRotator::ZeroRotator, Params)) {
   if (!IsValid(Loot) || Loot->IsActorBeingDestroyed()) continue;
   Loot->SetPersistentDropId(Record.DropId);
   // Reject partially initialized pickups instead of allowing an untracked
   // collect or recording a missing restored drop as present.
   if (Loot->GetPersistentDropId() != Record.DropId) {
    Loot->Destroy();
    continue;
   }
   Loot->InitializeLoot(Record.ItemCode);
   if (!IsValid(Loot) || Loot->IsActorBeingDestroyed()
       || Loot->GetItemCode() != Record.ItemCode) {
    if (IsValid(Loot)) Loot->Destroy();
    continue;
   }
  }
 }
 return true;
}

void AMoonfallHeroPawn::RestorePendingWorldEquipmentDrops()
{
 if (!GetWorld() || bPersistentSaveWritesBlocked) return;
 const FName LevelId(*UGameplayStatics::GetCurrentLevelName(this, true));
 TSet<FGuid> Expected, Present;
 for (const FMoonfallWorldLootRecord& Record : PendingWorldLoot)
  if (Record.LevelId == LevelId) Expected.Add(Record.DropId);
 for (TActorIterator<AMoonfallGroundLoot> It(GetWorld()); It; ++It) {
  AMoonfallGroundLoot* Loot = *It;
  if (!IsValid(Loot) || !Loot->GetPersistentDropId().IsValid()) continue;
  const FGuid Id = Loot->GetPersistentDropId();
  const int32 MatchingRecord = PendingWorldLoot.IndexOfByPredicate(
   [&](const FMoonfallWorldLootRecord& Record) {
    return Record.LevelId == LevelId && Record.DropId == Id
      && Record.ItemCode == Loot->GetItemCode();
   });
  if (!Expected.Contains(Id) || Present.Contains(Id) || MatchingRecord == INDEX_NONE
      || Loot->IsActorBeingDestroyed()) { Loot->Destroy(); continue; }
  Present.Add(Id);
 }
 for (const FMoonfallWorldLootRecord& Record : PendingWorldLoot) {
  if (Record.LevelId != LevelId || Present.Contains(Record.DropId)) continue;
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  if (AMoonfallGroundLoot* Loot = GetWorld()->SpawnActor<AMoonfallGroundLoot>(
      AMoonfallGroundLoot::StaticClass(), Record.Location, FRotator::ZeroRotator, Params)) {
   if (!IsValid(Loot) || Loot->IsActorBeingDestroyed()) continue;
   Loot->SetPersistentDropId(Record.DropId);
   // Reject partially initialized pickups instead of allowing an untracked
   // collect or recording a missing restored drop as present.
   if (Loot->GetPersistentDropId() != Record.DropId) {
    Loot->Destroy();
    continue;
   }
   Loot->InitializeLoot(Record.ItemCode);
   if (!IsValid(Loot) || Loot->IsActorBeingDestroyed()
       || Loot->GetItemCode() != Record.ItemCode) {
    if (IsValid(Loot)) Loot->Destroy();
    continue;
   }
   Present.Add(Record.DropId);
  }
 }
}

void AMoonfallHeroPawn::SpawnGroundEquipmentDrop(bool bEliteEnemy, bool bBossEnemy, FVector DefeatedLocation)
{
 if (!GetWorld() || Health <= 0.f) return;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed() || bWorldProgressLoadInProgress) return;
 const int32 DropCount = bBossEnemy ? 3 : (bEliteEnemy ? 2 : 1);
 const FVector Origin = DefeatedLocation.ContainsNaN() ? GetActorLocation() : DefeatedLocation;
 if (Origin.ContainsNaN() || Origin.SizeSquared() >= 1.0e14f) return;
 const FName LevelId(*UGameplayStatics::GetCurrentLevelName(this, true));
 if (LevelId.IsNone()) return;
 TArray<FMoonfallWorldLootRecord> Drops;
 for (int32 Drop = 0; Drop < DropCount; ++Drop) {
  const int32 ItemCode = RollEquipmentCode(bEliteEnemy, bBossEnemy);
  if (ItemCode <= 0) continue;
  const float Angle = 2.f * PI * static_cast<float>(Drop) / static_cast<float>(DropCount);
  const float Spread = DropCount == 1 ? 0.f : 105.f;
  FMoonfallWorldLootRecord Record;
  Record.DropId = FGuid::NewGuid();
  Record.ItemCode = ItemCode;
  Record.LevelId = LevelId;
  Record.Location = Origin + FVector(Spread * FMath::Cos(Angle),
   Spread * FMath::Sin(Angle), 45.f);
  if (Record.Location.ContainsNaN() || Record.Location.SizeSquared() >= 1.0e14f) continue;
  Drops.Add(Record);
 }
 if(Drops.IsEmpty())return;
 using namespace MoonfallRuneSockets;
 const auto Source=bBossEnemy?DropSource::Boss:bEliteEnemy?DropSource::Elite:DropSource::Enemy;
 const auto Reward=RollRuneDrop(Source,Level,FMath::RandRange(0,9999),FMath::RandRange(0,9999),FMath::RandRange(0,9999));
 if(RegisterPersistentEquipmentDrops(Drops,static_cast<int32>(Reward)))return;
 // Failed disk writes retain temporary drops in the current session.
 UE_LOG(LogTemp, Warning, TEXT("Moonfall durable loot save failed; spawning temporary loot."));
 for (const FMoonfallWorldLootRecord& Record : Drops) {
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  if (AMoonfallGroundLoot* Loot = GetWorld()->SpawnActor<AMoonfallGroundLoot>(
      AMoonfallGroundLoot::StaticClass(), Record.Location, FRotator::ZeroRotator, Params)) {
   if (!IsValid(Loot) || Loot->IsActorBeingDestroyed()) continue;
   Loot->InitializeLoot(Record.ItemCode);
  }
 }
}

bool AMoonfallHeroPawn::IsFishingWaterValid(bool bCheckSight) const {
 const auto* Volume=FishingWaterVolume.Get();
 if (!IsValid(Volume)||Volume->IsActorBeingDestroyed()||!Volume->bWaterVolume
     ||Volume->GetWorld()!=GetWorld()||FishingBobber.ContainsNaN()) return false;
 if(!MoonfallFishingCastPolicy::SameCastProvince(FishingProvince,ResolveFishingProvince(Volume)))return false;
 const FBox B=Volume->GetComponentsBoundingBox(true);
 if (!B.IsValid||B.Min.ContainsNaN()||B.Max.ContainsNaN()
     ||!MoonfallFishing::OnCastSurface(FishingBobber.X,FishingBobber.Y,FishingBobber.Z,
         B.Min.X,B.Min.Y,B.Max.X,B.Max.Y,B.Max.Z)) return false;
 if (bCheckSight) {
  const FVector Eye=GetPawnViewLocation();
  if (Eye.ContainsNaN()||!GetWorld()
      ||!MoonfallFishingCastPolicy::BankHeight(Eye.Z,B.Max.Z)) return false;
  const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  if(!IsValid(Preview)||!MoonfallFishing::InCastRange(
      FVector::DistSquared2D(Eye,FishingBobber),MoonfallFishing::CastReach(Preview->GetEffectiveProfessionActions(0)))) return false;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallFishingAnchorSight),false,this);
  FHitResult Hit;
  if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,FishingBobber,ECC_Visibility,Query)) return false;
 }
 return true;
}

bool AMoonfallHeroPawn::CanContinueFishing() const {
 const auto* Movement=GetCharacterMovement();
 return HasAuthority() && GetWorld() && !GetWorld()->IsPaused() && bPersistentSaveWritesBlocked
     && !IsActorBeingDestroyed() && FMath::IsFinite(Health) && Health>0.f
     && FMath::IsFinite(GetWorld()->GetTimeSeconds()) && !GetActorLocation().ContainsNaN()
     && !bCharacterRacePageOpen && !bCharacterRepPageOpen && !bCharacterProfessionsPageOpen
     && IsValid(Movement) && Movement->IsMovingOnGround() && !bWaterSwimming
     && !bOptionsOpen && !bInventoryOpen && !bAtlasOpen && !bTalentWebOpen
     && !bCharacterStatsOpen && !bSpellBookOpen && !bQuestLogOpen
     && !bWorldProgressLoadInProgress && !bWorldProgressSaveInProgress && !bRespawnInProgress
     && !bResidentContextOpen && !FocusedResident.IsValid()
     && !IsRecentlyInCombatForAmbientAI()
     && GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()
     && UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("DeepWatersPreview")
     && (Fishing.Stage==MoonfallFishing::EStage::Idle ||
         (IsFishingWaterValid(false) && FVector::DistSquared(GetActorLocation(),FishingOrigin)<=FMath::Square(35.f)));
}

namespace {
int32 ResolveFishingProvince(const APhysicsVolume* Volume) {
 if(!IsValid(Volume)||Volume->IsActorBeingDestroyed()) return -1;
 // Cache immutable tag names only, never the volume's mutable tag membership.
 static const TArray<FName> ProvinceTags=[](){
  TArray<FName> Tags;
  Tags.Reserve(MoonfallNorth::ZoneCount);
  for(int32 I=0;I<MoonfallNorth::ZoneCount;++I)
   Tags.Emplace(*FString::Printf(TEXT("MoonfallFishingProvince_%d"),I));
  return Tags;
 }();
 int32 Region=-1;
 for(int32 I=0;I<MoonfallNorth::ZoneCount;++I) {
  if(Volume->ActorHasTag(ProvinceTags[I])) {
   if(Region>=0) return -1;
   Region=I;
  }
 }
 return Region;
}
bool DeepWaterSchoolPoint(const FBox& Bounds,int32 Id,float Now,FVector& Out) {
 if(!Bounds.IsValid||Bounds.Min.ContainsNaN()||Bounds.Max.ContainsNaN()
     ||MoonfallFishing::SchoolSpecies(Id)<0||!FMath::IsFinite(Now)||Now<0.f) return false;
 const auto Size=Bounds.GetSize();
 if(Size.ContainsNaN()||Size.X<600||Size.Y<600) return false;
 const auto Point=MoonfallFishing::SchoolPosition(Id,Now,Size.X,Size.Y);
 Out=FVector(Bounds.Min.X+Point.X,Bounds.Min.Y+Point.Y,Bounds.Max.Z+2.f);
 return !Out.ContainsNaN()&&MoonfallFishing::OnCastSurface(Out.X,Out.Y,Out.Z,
     Bounds.Min.X,Bounds.Min.Y,Bounds.Max.X,Bounds.Max.Y,Bounds.Max.Z);
}
}

int32 AMoonfallHeroPawn::GetCurrentRegionalWaterProvince() const {
 if(!HasWaterProfessionsPage())return -1;
 const auto* Volume=GetPhysicsVolume();
 return IsValid(Volume)&&Volume->bWaterVolume?ResolveFishingProvince(Volume):-1;
}

bool AMoonfallHeroPawn::HasRegionalWaypoint() const {
 return HasWaterProfessionsPage()&&MoonfallNorth::ValidZone(RegionalWaypoint)&&
  (RegionalWaypointAvailable&(1u<<RegionalWaypoint))&&!RegionalWaypointLocation.ContainsNaN();
}

void AMoonfallHeroPawn::RefreshRegionalWaypoints() {
 RegionalWaypointAvailable=0;
 if(!HasWaterProfessionsPage()) { RegionalWaypoint=-1; return; }
 const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
 uint32 Seen=0,Duplicate=0;
 FVector Locations[MoonfallNorth::ZoneCount];
 for(TActorIterator<APhysicsVolume> It(GetWorld());It;++It) {
  if(!IsValid(*It)||!It->bWaterVolume) continue;
  const int32 Id=ResolveFishingProvince(*It);
  if(!MoonfallNorth::ValidZone(Id)||!Preview->HasVisitedRegionalWater(Id)) continue;
  const uint32 Bit=1u<<Id;
  if(Seen&Bit) { Duplicate|=Bit; continue; }
  Seen|=Bit;
  const FBox B=It->GetComponentsBoundingBox(true);
  if(!B.IsValid||B.Min.ContainsNaN()||B.Max.ContainsNaN()||B.GetSize().X<1200||B.GetSize().Y<1200) continue;
  // Aim at the authored western bank, not underwater or at a teleport point.
  Locations[Id]=FVector(B.Min.X-300,B.GetCenter().Y,B.Max.Z);
  RegionalWaypointAvailable|=Bit;
 }
 RegionalWaypointAvailable&=~Duplicate;
 if(MoonfallNorth::ValidZone(RegionalWaypoint)&&(RegionalWaypointAvailable&(1u<<RegionalWaypoint)))
  RegionalWaypointLocation=Locations[RegionalWaypoint];
 else RegionalWaypoint=-1;
}

void AMoonfallHeroPawn::SelectRegionalWaypoint(int32 Id) {
 if(!bAtlasOpen||bQuestLogOpen||!HasWaterProfessionsPage()) return;
 if(Id!=-1&&(!MoonfallNorth::ValidZone(Id)||!(RegionalWaypointAvailable&(1u<<Id)))) return;
 RegionalWaypoint=Id;
 RefreshRegionalWaypoints();
}

void AMoonfallHeroPawn::StepRegionalWaypoint(int32 Direction) {
 SelectRegionalWaypoint(MoonfallRegionalAtlas::Step(RegionalWaypoint,Direction,RegionalWaypointAvailable));
}

void AMoonfallHeroPawn::RefreshFishingSchools(float Now) {
 NearbyFishingSchools.Reset();
 NextFishingSchoolScan=FMath::IsFinite(Now)?Now+1.f:0.f;
 // Active sessions never show school candidates; skip their extra eligibility/geometry queries.
 if(!FMath::IsFinite(Now)||Now<0.f||Fishing.Stage!=MoonfallFishing::EStage::Idle||!CanContinueFishing()) return;
 const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
 if(!IsValid(Preview)||!Preview->CanCatchOceanFish()) return;
 const FVector Start=GetPawnViewLocation();
 const FVector Forward=GetActorForwardVector().GetSafeNormal2D();
 if(Start.ContainsNaN()||Forward.ContainsNaN()||Forward.IsNearlyZero()) return;
 const float Reach=MoonfallFishing::CastReach(Preview->GetEffectiveProfessionActions(0));
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallSchoolSight),false,this);
 for(TActorIterator<APhysicsVolume> It(GetWorld());It;++It) {
  if(!IsValid(*It)||It->IsActorBeingDestroyed()||!It->bWaterVolume) continue;
  const FBox Bounds=It->GetComponentsBoundingBox(true);
  if(!Bounds.IsValid||Bounds.Min.ContainsNaN()||Bounds.Max.ContainsNaN()
      ||!MoonfallFishingCastPolicy::BankHeight(Start.Z,Bounds.Max.Z)) continue;
  const int32 Province=ResolveFishingProvince(*It);
  for(int32 Id=0;Id<MoonfallFishing::SchoolCount;++Id) {
   const int32 Remaining=Preview->GetFishingSchoolRemaining(Id,Province);
   if(Remaining<=0) continue;
   FVector Target;
   if(!DeepWaterSchoolPoint(Bounds,Id,Now,Target)
       ||!MoonfallFishingCastPolicy::SchoolCandidate(FVector::DistSquared2D(Start,Target),Reach,
           FVector::DotProduct(Forward,(Target-Start).GetSafeNormal2D()))) continue;
   FHitResult Hit;
   if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,Target,ECC_Visibility,Params)) NearbyFishingSchools.Add({Target,MoonfallFishing::SchoolSpecies(Id),Remaining});
  }
 }
}

bool AMoonfallHeroPawn::CanUseBackpackPointer() const {
 return IsLocallyControlled()&&GetWorld()&&!GetWorld()->IsPaused()&&!IsActorBeingDestroyed()
  &&FMath::IsFinite(Health)&&Health>0.f&&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress
  &&!bOptionsOpen&&!bInventoryOpen&&!bAtlasOpen&&!bTalentWebOpen&&!bResidentContextOpen
  &&!bCharacterStatsOpen&&!bCharacterRacePageOpen&&!bCharacterRepPageOpen&&!bCharacterProfessionsPageOpen
  &&!bSpellBookOpen&&!bQuestLogOpen&&!FocusedResident.IsValid()
  &&Fishing.Stage==MoonfallFishing::EStage::Idle&&!FishingPointerOwner.IsValid();
}
void AMoonfallHeroPawn::BeginBackpackPointer(){
 if(!CanUseBackpackPointer()||BackpackPointerOwner.IsValid())return;
 auto* PC=Cast<APlayerController>(Controller);
 if(!IsValid(PC)||PC->bShowMouseCursor)return;
 int32 W=0,H=0;
 PC->GetViewportSize(W,H);
 if(!MoonfallCurrencyLayout::ResolveBagButton(W,H).Valid)return;
 BackpackPointerOwner=PC;
 FInputModeGameAndUI Mode;
 Mode.SetHideCursorDuringCapture(false);
 PC->SetInputMode(Mode);
 PC->bShowMouseCursor=true;
}
void AMoonfallHeroPawn::ReleaseBackpackPointer(){
 auto* PC=BackpackPointerOwner.Get();
 BackpackPointerOwner.Reset();
 if(!IsValid(PC)||PC->GetPawn()!=this)return;
 PC->SetInputMode(FInputModeGameOnly());
 PC->bShowMouseCursor=bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen||FocusedResident.IsValid();
}
void AMoonfallHeroPawn::FishingAction() {
 if(BackpackPointerOwner.IsValid())ReleaseBackpackPointer();
 const bool bWasIdle=Fishing.Stage==MoonfallFishing::EStage::Idle;
 if(!TryFishingAction()||!bWasIdle||Fishing.Stage!=MoonfallFishing::EStage::Waiting||!IsLocallyControlled()) return;
 // Keyboard fishing owns a free pointer only while waiting for or hooking a bite.
 if(auto* PC=Cast<APlayerController>(Controller)) {
  if(!PC->bShowMouseCursor) {
   FishingPointerOwner=PC;
   FInputModeGameAndUI Mode;
   Mode.SetHideCursorDuringCapture(false);
   PC->SetInputMode(Mode);
   PC->bShowMouseCursor=true;
  }
 }
}
void AMoonfallHeroPawn::ReleaseFishingPointer() {
 auto* PC=FishingPointerOwner.Get();
 FishingPointerOwner.Reset();
 if(!IsValid(PC)||PC->GetPawn()!=this) return;
 PC->SetInputMode(FInputModeGameOnly());
 // A menu/dialogue may have opened while the fishing session ended.
 PC->bShowMouseCursor=bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen||FocusedResident.IsValid();
}
void AMoonfallHeroPawn::SyncFishingPresentation(bool bCaught) {
 if(Fishing.Stage==MoonfallFishing::EStage::Idle||Fishing.Stage==MoonfallFishing::EStage::Reeling) ReleaseFishingPointer();
 const int32 Next=static_cast<int32>(Fishing.Stage);
 if(FishingVisualStage==Next&&!bCaught) return;
 FishingVisualStage=Next;
 if(!IsLocallyControlled()||GetNetMode()==NM_DedicatedServer) return;
 USoundBase* Sound=bCaught?FishingCatchSound:
  Fishing.Stage==MoonfallFishing::EStage::Waiting?FishingCastSound:
  Fishing.Stage==MoonfallFishing::EStage::Bite?FishingBiteSound:
  Fishing.Stage==MoonfallFishing::EStage::Reeling?FishingReelSound:nullptr;
 if(IsValid(Sound)) UGameplayStatics::PlaySound2D(this,Sound);
}

void AMoonfallHeroPawn::CancelFishingWithFeedback() {
 if (Fishing.Stage!=MoonfallFishing::EStage::Idle) {
  const float Now=GetWorld()?GetWorld()->GetTimeSeconds():-1.f;
  FishingEndNotice=MoonfallFishing::EEndNotice::Interrupted;
  bFishingCaught=false;
  FishingNoticeUntil=FMath::IsFinite(Now)&&Now>=0.f?Now+4.f:0.f;
 }
 Fishing.Cancel();
 FishingWaterVolume.Reset();
 SyncFishingPresentation();
}

bool AMoonfallHeroPawn::TryFishingAction() {
 if (!CanContinueFishing()) { CancelFishingWithFeedback(); return false; }
 const float Now=GetWorld()->GetTimeSeconds();
 if (Fishing.Stage!=MoonfallFishing::EStage::Idle) {
  if (!IsFishingWaterValid(true)) { CancelFishingWithFeedback(); return false; }
  const auto PreviousStage=Fishing.Stage;
  const bool bHooked=Fishing.Hook(Now);
  if(Fishing.Stage==MoonfallFishing::EStage::Idle){
   FishingWaterVolume.Reset();
   FishingEndNotice=MoonfallFishing::EndNotice(PreviousStage,Fishing.Stage,true,Now);
   bFishingCaught=false;
   FishingNoticeUntil=FMath::IsFinite(Now)&&Now>=0.f?Now+4.f:0.f;
   SyncFishingPresentation();
   return false;
  }
  if(bHooked)SyncFishingPresentation();
  return true;
 }
 const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
 if (!IsValid(Preview) || !Preview->CanCatchOceanFish()) return false;
 const FVector Start=GetPawnViewLocation();
 const FVector Forward=GetActorForwardVector().GetSafeNormal2D();
 if(Start.ContainsNaN()||Forward.ContainsNaN()||Forward.IsNearlyZero()) return false;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallFishingCast),false,this);
 FishingSchoolId=-1;
 FishingProvince=-1;
 // Prefer the nearest visible school in the same cast cone; ordinary water stays valid.
 FVector BestSchool=FVector::ZeroVector;
 const float MaxReach=MoonfallFishing::CastReach(Preview->GetEffectiveProfessionActions(0));
 double BestDistance=FMath::Square(MaxReach);
 unsigned BestVolumeId=0;
 int32 BestSchoolId=-1;
 int32 BestProvince=-1;
 APhysicsVolume* BestVolume=nullptr;
 for(TActorIterator<APhysicsVolume> It(GetWorld());It;++It) {
  if(!IsValid(*It)||It->IsActorBeingDestroyed()||!It->bWaterVolume) continue;
  const FBox Bounds=It->GetComponentsBoundingBox(true);
  if(!Bounds.IsValid||Bounds.Min.ContainsNaN()||Bounds.Max.ContainsNaN()
      ||!MoonfallFishingCastPolicy::BankHeight(Start.Z,Bounds.Max.Z)) continue;
  const int32 Province=ResolveFishingProvince(*It);
  const unsigned VolumeId=It->GetUniqueID();
  for(int32 Id=0;Id<MoonfallFishing::SchoolCount;++Id) {
   if(!Preview->IsFishingSchoolAvailable(Id,Province)) continue;
   FVector Target;
   if(!DeepWaterSchoolPoint(Bounds,Id,Now,Target)) continue;
   const double Distance=FVector::DistSquared2D(Start,Target);
   if(!MoonfallFishingCastPolicy::SchoolCandidate(Distance,MaxReach,
       FVector::DotProduct(Forward,(Target-Start).GetSafeNormal2D()))
       ||!MoonfallFishingCastPolicy::PreferSchool(Distance,VolumeId,Id,BestDistance,BestVolumeId,BestSchoolId)) continue;
   FHitResult Hit;
   if(GetWorld()->LineTraceSingleByChannel(Hit,Start,Target,ECC_Visibility,Params)) continue;
   BestDistance=Distance; BestVolumeId=VolumeId; BestSchool=Target; BestSchoolId=Id; BestProvince=Province; BestVolume=*It;
  }
 }
 if(BestSchoolId>=0) {
  if(!IsValid(BestVolume)||BestVolume->IsActorBeingDestroyed()||!BestVolume->bWaterVolume
      ||BestVolume->GetWorld()!=GetWorld()||!MoonfallFishingCastPolicy::SameCastProvince(BestProvince,ResolveFishingProvince(BestVolume))
      ||!Preview->IsFishingSchoolAvailable(BestSchoolId,BestProvince))return false;
  if(!Fishing.Start(Now,MoonfallFishing::SchoolWait(MoonfallFishing::CastWait(FMath::FRand(),Preview->GetEffectiveProfessionActions(0))),Preview->GetEffectiveProfessionActions(0))) return false;
  FishingSchoolId=BestSchoolId; FishingProvince=BestProvince; FishingOrigin=GetActorLocation(); FishingBobber=BestSchool; FishingWaterVolume=BestVolume; FishingNoticeUntil=0.f; FishingEndNotice=MoonfallFishing::EEndNotice::None;
  SyncFishingPresentation();
  return true;
 }
 // Select a single open-water target before starting the fishing session.
 // The stable preference avoids casting into a side volume when a clear
 // forward cast exists elsewhere. Only improving candidates need a trace.
 APhysicsVolume* BestOpenVolume=nullptr;
 FVector BestOpenTarget=FVector::ZeroVector;
 int32 BestAngle=-1;
 double BestOpenDistance=0.0;
 unsigned BestOpenVolumeId=0;
 constexpr float Angles[]={0.f,-20.f,20.f,-40.f,40.f};
 for (TActorIterator<APhysicsVolume> It(GetWorld());It;++It) {
  auto* Volume=*It;
  if(!IsValid(Volume)||Volume->IsActorBeingDestroyed()||!Volume->bWaterVolume) continue;
  const FBox Bounds=Volume->GetComponentsBoundingBox(true);
  if(!Bounds.IsValid||Bounds.Min.ContainsNaN()||Bounds.Max.ContainsNaN()
      ||!MoonfallFishingCastPolicy::BankHeight(Start.Z,Bounds.Max.Z)) continue;
  const unsigned VolumeId=Volume->GetUniqueID();
  for(int32 AngleIndex=0;AngleIndex<UE_ARRAY_COUNT(Angles);++AngleIndex) {
   const FVector Direction=Forward.RotateAngleAxis(Angles[AngleIndex],FVector::UpVector);
   for(float Reach : {250.f,450.f,650.f,850.f,MaxReach}) {
    FVector Target=Start+Direction*Reach;
    Target.Z=Bounds.Max.Z+2.f;
    if(!MoonfallFishing::OnCastSurface(Target.X,Target.Y,Target.Z,Bounds.Min.X,Bounds.Min.Y,
        Bounds.Max.X,Bounds.Max.Y,Bounds.Max.Z)
        ||!MoonfallFishing::InCastRange(FVector::DistSquared2D(Start,Target),MaxReach)) continue;
    const double Distance=FVector::DistSquared2D(Start,Target);
    if(!MoonfallFishingCastPolicy::PreferOpenWater(AngleIndex,Distance,VolumeId,
        BestAngle,BestOpenDistance,BestOpenVolumeId))continue;
    FHitResult Hit;
    if(GetWorld()->LineTraceSingleByChannel(Hit,Start,Target,ECC_Visibility,Params)) continue;
    BestOpenVolume=Volume;BestOpenTarget=Target;BestAngle=AngleIndex;
    BestOpenDistance=Distance;BestOpenVolumeId=VolumeId;
   }
  }
 }
 if(auto* Volume=BestOpenVolume;IsValid(Volume)&&!Volume->IsActorBeingDestroyed()&&Volume->bWaterVolume){
  if(!Fishing.Start(Now,MoonfallFishing::CastWait(FMath::FRand(),Preview->GetEffectiveProfessionActions(0)),Preview->GetEffectiveProfessionActions(0))) return false;
  FishingOrigin=GetActorLocation();
  FishingBobber=BestOpenTarget;
  FishingWaterVolume=Volume;
  FishingProvince=ResolveFishingProvince(Volume);
  FishingNoticeUntil=0.f; FishingEndNotice=MoonfallFishing::EEndNotice::None;
  SyncFishingPresentation();
  return true;
 }
 return false;
}

bool AMoonfallHeroPawn::TryMouseFishingAction() {
 // Right-click can only interact with an existing bobber, never initiate a cast.
 if (Fishing.Stage==MoonfallFishing::EStage::Idle || !GetWorld() || GetWorld()->IsPaused()) return false;
 auto* PC=Cast<APlayerController>(Controller);
 if(!IsValid(PC)) return false;
 FVector Eye,Direction;
 if(PC->bShowMouseCursor) {
  if(!PC->DeprojectMousePositionToWorld(Eye,Direction)) return false;
 } else {
  FRotator View; PC->GetPlayerViewPoint(Eye,View); Direction=View.Vector();
 }
 Direction=Direction.GetSafeNormal();
 if(Eye.ContainsNaN()||Direction.ContainsNaN()||Direction.IsNearlyZero()||FishingBobber.ContainsNaN()) return false;
 const double Along=FVector::DotProduct(FishingBobber-Eye,Direction);
 if(!FMath::IsFinite(Along)||Along<=0.0||Along>20000.0||
     FVector::DistSquared(Eye+Direction*Along,FishingBobber)>FMath::Square(85.f)) return false;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallMouseFishing),false,this);
 FHitResult Block;
 if(GetWorld()->LineTraceSingleByChannel(Block,Eye,FishingBobber,ECC_Visibility,Query)) return false;
 // Consume a bobber click even if the water became invalid; never cast a combat spell at it.
 if(!CanContinueFishing()){CancelFishingWithFeedback();return true;}
 TryFishingAction();
 return true;
}
void AMoonfallHeroPawn::PickupNearestGroundLoot()
{

 // Do not pick up world items while a resident conversation owns input.
 if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || !GetWorld() || bResidentContextOpen) return;
 if (bTalentWebOpen) return;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bCharacterStatsOpen || FocusedResident.IsValid()) return;
 if (!HasAuthority() || bWorldProgressSaveInProgress || bCharacterRacePageOpen
     || bCharacterRepPageOpen || bCharacterProfessionsPageOpen || bSpellBookOpen || bQuestLogOpen) return;
 // Stop before allocating candidate arrays when paused or no longer the local pawn.
 if (GetWorld()->IsPaused() || UGameplayStatics::GetPlayerPawn(this,0)!=this
     || (bAutoLootDispatch&&!bAutoLootEnabled)) return;
 // Only the isolated preview may collect its session-only grotto discoveries.
 if (bPersistentSaveWritesBlocked) {
  if (bSpellBookOpen || bQuestLogOpen) return;
  if ((bWaterSwimming || !bAutoLootDispatch) && GetCapsuleComponent()
      && GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()) {
   TArray<AActor*> Chests;
   GetCapsuleComponent()->GetOverlappingActors(Chests, AMoonfallGrottoTreasure::StaticClass());
   TArray<TWeakObjectPtr<AMoonfallGrottoTreasure>, TInlineAllocator<8>> ChestCandidates;
   for (AActor* Actor : Chests)
    if (auto* Chest = Cast<AMoonfallGrottoTreasure>(Actor); IsValid(Chest)) ChestCandidates.Add(Chest);
   const TWeakObjectPtr<UWorld> ClaimWorld=GetWorld();
   for (const auto& Candidate : ChestCandidates) {
    if (!IsValid(this)||IsActorBeingDestroyed()||!ClaimWorld.IsValid()||GetWorld()!=ClaimWorld.Get()
        ||!HasAuthority()||!bPersistentSaveWritesBlocked||!FMath::IsFinite(Health)||Health<=0.f
        ||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||FocusedResident.IsValid()
        ||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen
        ||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen
        ||bCharacterProfessionsPageOpen||bSpellBookOpen||bQuestLogOpen
        ||ClaimWorld->IsPaused()||UGameplayStatics::GetPlayerPawn(this,0)!=this
        ||(bAutoLootDispatch&&(!bWaterSwimming||!bAutoLootEnabled))) break;
    if (auto* Chest=Candidate.Get(); IsValid(Chest)&&!Chest->IsActorBeingDestroyed())
     Chest->TryClaim(this,!bAutoLootDispatch);
   }
  }
  return;
 }
 // A full bag cannot accept ground gear. Avoid a world scan every 350ms
 // until capacity becomes available; the separate preview path stays above.
 if (!bWorldProgressInitialized || GetWorld()->IsPaused() || !HasBagRoom()) return;
 // No arbitrary six-drop or candidate cap: nearby loot remains collectible.
 // World scans happen at a throttled interval for automatic collection.
 const FVector HeroPosition = GetActorLocation();
 if (HeroPosition.ContainsNaN()) return;
 // Most pickups fit on the stack; larger groups still grow without a hard cap.
 struct FPickupCandidate {
  TWeakObjectPtr<AMoonfallGroundLoot> Loot;
  MoonfallLootPickup::FOrder Order;
  MoonfallLootPickup::FQuality Quality;
 };
 TArray<FPickupCandidate, TInlineAllocator<16>> NearbyLoot;
 for (TActorIterator<AMoonfallGroundLoot> It(GetWorld()); It; ++It) {
  AMoonfallGroundLoot* Candidate = *It;
  if (!IsValid(Candidate) || Candidate->IsActorBeingDestroyed() || Candidate->GetItemCode() <= 0) continue;
  const FVector LootPosition = Candidate->GetActorLocation();
  if(LootPosition.ContainsNaN())continue;
  const FVector Delta=LootPosition-HeroPosition;
  double DistanceSq=0.0;
  if(!MoonfallLootPickup::TryReachDistance(Delta.X,Delta.Y,Delta.Z,DistanceSq))continue;
  const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Candidate->GetItemCode());
  if(!MoonfallEquipmentLayout::CanOperateFull(Candidate->GetItemCode(),MoonfallEquipmentLayout::ActiveSlotCount,
       MoonfallEquipmentLayout::EInventoryOperation::Equip))continue;
  NearbyLoot.Add(FPickupCandidate{Candidate,{DistanceSq,Candidate->GetUniqueID(),Delta.Z},{Item.Rarity,Item.Tier}});
 }
 // Automatic collection protects higher rarity loot when space is scarce;
 // manual collection remains nearest first. Snapshot before sorting; callbacks cannot invalidate
 // the comparator or make a removed actor eligible for a second pickup.
 const int32 Room=FMath::Max(0,BagCapacity-InventoryItemCodes.Num());
 // Only pay for preflight sight traces when the bag could be contested.
 // Blocked drops must not make an otherwise spacious bag reorder its loot.
 if(MoonfallLootPickup::PrioritizeQuality(bAutoLootDispatch,Room,NearbyLoot.Num())){
  NearbyLoot.RemoveAll([this](const FPickupCandidate& Candidate){
   const auto* Loot=Candidate.Loot.Get();
   return !IsValid(Loot)||!Loot->IsReachableFrom(this);
  });
 }
 const bool bQualityPriority=MoonfallLootPickup::PrioritizeQuality(bAutoLootDispatch,
     Room,NearbyLoot.Num());
 NearbyLoot.Sort([bQualityPriority](const FPickupCandidate& A,const FPickupCandidate& B){
  if(bQualityPriority)return MoonfallLootPickup::QualityBefore(A.Order,A.Quality,B.Order,B.Quality);
  return MoonfallLootPickup::Before(A.Order,B.Order);
 });
 const TWeakObjectPtr<UWorld> PickupWorld=GetWorld();
 for (const FPickupCandidate& Candidate : NearbyLoot) {
  if (!IsValid(this)||IsActorBeingDestroyed()||!PickupWorld.IsValid()||GetWorld()!=PickupWorld.Get()
      ||!GetWorld()||GetWorld()->IsPaused()||!FMath::IsFinite(Health)||Health<=0.f
      ||!HasAuthority()||bPersistentSaveWritesBlocked||bWorldProgressSaveInProgress||bWorldProgressLoadInProgress
      ||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen||FocusedResident.IsValid()
      ||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen
      ||bCharacterProfessionsPageOpen||bSpellBookOpen||bQuestLogOpen
      ||UGameplayStatics::GetPlayerPawn(this,0)!=this||!HasBagRoom()
      ||(bAutoLootDispatch&&!bAutoLootEnabled))break;
  // Rejected or blocked loot stays in the world; auto-equip is never triggered.
  if (AMoonfallGroundLoot* Loot=Candidate.Loot.Get();IsValid(Loot)) Loot->TryCollect();
 }
}

void AMoonfallHeroPawn::SetAutoLootEnabled(bool bEnabled)
{
 bAutoLootEnabled = bEnabled;
 AutoLootElapsed = 0.f;
 if (GConfig) {
  GConfig->SetBool(TEXT("Moonfall.Gameplay"), TEXT("AutoLootEnabled"), bAutoLootEnabled, GGameUserSettingsIni);
  GConfig->Flush(false, GGameUserSettingsIni);
 }
}

void AMoonfallHeroPawn::EquipBestInventoryAction() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen())return; if (!bCharacterStatsOpen && !bSpellBookOpen) EquipBestInventoryUpgrades(); }

int32 AMoonfallHeroPawn::GetEquipmentUpgradeScore(int32 InventoryIndex) const
{
 // Arsenal-style preview: equipment comparison is independent of current HP.
 // Only an explicit equip request needs a valid living pawn.
 if (!bInventoryOpen || bOptionsOpen
     || !InventoryItemCodes.IsValidIndex(InventoryIndex)) return 0;
 if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount){
  TArray<int32> ValidatedCodes;GetValidatedEquipmentCodes(ValidatedCodes);
  MoonfallEquipmentLayout::FFullLoadout EquippedCodes{};
  for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
   EquippedCodes[Slot]=ValidatedCodes[Slot];
   if(GetRawEquipmentSlotCode(Slot)!=ValidatedCodes[Slot])return 0;
  }
  const int32 Candidate=InventoryItemCodes[InventoryIndex];
  const int32 Required=MoonfallEquipmentLayout::FullWornCopies(Candidate,EquippedCodes,MoonfallEquipmentLayout::ActiveSlotCount)+1;
  const int32 OwnedCopies=MoonfallEquipmentLayout::FullOwnedCopies(Candidate,InventoryItemCodes,Required);
  return MoonfallEquipmentLayout::FullCandidateImprovement(Candidate,EquippedCodes,
      MoonfallEquipmentLayout::ActiveSlotCount,OwnedCopies);
 }
 const MoonfallEquipmentLayout::FLoadout EquippedCodes = ReadOwnedEquipmentLoadout(*this);
 return MoonfallEquipmentLayout::CandidateImprovement(InventoryItemCodes[InventoryIndex], EquippedCodes,
     MoonfallEquipmentLayout::ActiveSlotCount);
}

int32 AMoonfallHeroPawn::GetRecommendedEquipmentIndex() const
{
 // Validate worn ownership once, then scan the inventory once. The candidate
 // is already owned by construction, so no nested bag searches are needed.
 if (!bInventoryOpen || bOptionsOpen) return INDEX_NONE;
 if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount){
  TArray<int32> ValidatedCodes;GetValidatedEquipmentCodes(ValidatedCodes);
  MoonfallEquipmentLayout::FFullLoadout EquippedCodes{};
  for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
   EquippedCodes[Slot]=ValidatedCodes[Slot];
   if(GetRawEquipmentSlotCode(Slot)!=ValidatedCodes[Slot])return INDEX_NONE;
  }
  TMap<int32,int32> OwnedCounts;
  for(int32 Code:InventoryItemCodes)++OwnedCounts.FindOrAdd(Code);
  int32 FullBestIndex=INDEX_NONE,FullBestImprovement=0;
  for(int32 Index=0;Index<InventoryItemCodes.Num();++Index){
   const int32 Code=InventoryItemCodes[Index];
   int32* Copies=OwnedCounts.Find(Code);
   if(!Copies||*Copies<=0)continue;
   // Identical codes have identical scores. Evaluate only the first bag
   // occurrence, preserving the original stable tie-break by index.
   const int32 PhysicalCopies=*Copies;
   *Copies=0;
   const int32 Improvement=MoonfallEquipmentLayout::FullCandidateImprovement(Code,
       EquippedCodes,MoonfallEquipmentLayout::ActiveSlotCount,PhysicalCopies);
   if(Improvement>FullBestImprovement){FullBestImprovement=Improvement;FullBestIndex=Index;}
  }
  return FullBestIndex;
 }
 const MoonfallEquipmentLayout::FLoadout EquippedCodes = ReadOwnedEquipmentLoadout(*this);
 const MoonfallEquipmentLayout::FCandidateAdvisor Advisor(EquippedCodes,MoonfallEquipmentLayout::ActiveSlotCount);
 int32 BestIndex = INDEX_NONE;
 int32 BestImprovement = 0;
 for (int32 Index = 0; Index < InventoryItemCodes.Num(); ++Index) {
  const int32 Improvement = Advisor.Improvement(InventoryItemCodes[Index]);
  if (Improvement > BestImprovement) {
   BestImprovement = Improvement;
   BestIndex = Index;
  }
 }
 return BestIndex;
}

int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()
{
 if (!HasAuthority() || !bWorldProgressInitialized || bMerchantSaleInProgress
     || !GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bPersistentSaveWritesBlocked) return 0;
 if (bEquipmentCraftInProgress || bEquipBestInProgress || bWorldProgressLoadInProgress
     || !HasAlignedInventoryInstances() || GetWorld()->IsPaused() || bWorldProgressSaveInProgress) return 0;
 // Only a deliberate input while viewing inventory can change worn equipment.
 if (bTalentWebOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()
     || bCharacterStatsOpen || bSpellBookOpen || !FMath::IsFinite(Health)
     || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f) return 0;
 if (!bInventoryOpen || bOptionsOpen || Health < 0.f) return 0;
 if (MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount) return EquipBestExpandedLoadout();
 // Use validated owned gear and a single inventory pass. Set-aware plan
 // considers matching affixes together without lowering any slot's tier/rarity.
 const MoonfallEquipmentLayout::FLoadout EquippedCodes = ReadOwnedEquipmentLoadout(*this);
 MoonfallEquipmentLayout::FPlanner Planner(EquippedCodes,
     IsRecentlyInCombatForAmbientAI(),MoonfallEquipmentLayout::ActiveSlotCount);
 for (int32 Index = 0; Index < InventoryItemCodes.Num(); ++Index)
  Planner.Add(InventoryItemCodes[Index], Index);
 const auto Plan = Planner.Finish();
 int64 PlannedInstances[MoonfallEquipmentLayout::SlotCount]{};
 int64 InitialBindings[MoonfallEquipmentLayout::SlotCount]{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  PlannedInstances[Slot]=GetBagItemInstanceId(Plan.Indices[Slot]);
  InitialBindings[Slot]=WornRuneInstanceIds[Slot];
 }
 // Blueprint equipment notifications may synchronously invoke Equip Best again.
 TGuardValue<bool> BatchGuard(bEquipBestInProgress, true);
 int32 UpgradesEquipped = 0;
 for (int32 Slot = 0; Slot < MoonfallEquipmentLayout::ActiveSlotCount; ++Slot) {
  // A Blueprint callback may destroy this pawn or close the inventory.
  // Revalidate before reading combat state, equipment, or bag contents.
  if (!IsValid(this) || IsActorBeingDestroyed()) break;
  if (!GetWorld() || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f
      || GetWorld()->IsPaused() || !HasAlignedInventoryInstances() || bWorldProgressSaveInProgress) break;
  if (!bInventoryOpen || bOptionsOpen || bCharacterStatsOpen || bSpellBookOpen
      || bTalentWebOpen || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid()
      || !FMath::IsFinite(Health) || Health < 0.f || bPersistentSaveWritesBlocked
      || bWorldProgressLoadInProgress || bTalentAllocationInProgress || bEquipmentCraftInProgress) break;
  // Recheck combat and exact ownership/index after any Blueprint callback.
  if (Slot != 0 && IsRecentlyInCombatForAmbientAI()) continue;
  // Do not overwrite an explicit gear change made by an earlier callback.
  if (GetEquipmentSlotCode(Slot) != EquippedCodes[Slot] || WornRuneInstanceIds[Slot]!=InitialBindings[Slot]) continue;
  const int32 PlannedIndex = Plan.Indices[Slot];
  if (PlannedIndex < 0 || Plan.Codes[Slot] <= 0) continue;
  const int64 Instance=PlannedInstances[Slot];
  if(Instance<=0)continue;
  int32 Index = PlannedIndex;
  // Recover the exact physical item, not another copy with different runes.
  if(GetBagItemInstanceId(Index)!=Instance)Index=BagInstanceIds.Find(Instance);
  if (!InventoryItemCodes.IsValidIndex(Index)
      || InventoryItemCodes[Index] != Plan.Codes[Slot] || GetBagItemInstanceId(Index)!=Instance) continue;
  if (EquipInventoryItem(Index)) ++UpgradesEquipped;
 }
 if (IsValid(this) && !IsActorBeingDestroyed()) OnBestLoadoutEquipped(UpgradesEquipped);
 return UpgradesEquipped;
}

int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()
{
 // Called only after the shared public entry point's modal/reentry checks.
 TGuardValue<bool> BatchGuard(bEquipBestInProgress,true);
 const auto CanContinue=[this](){
  return IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld()&&bInventoryOpen&&!bOptionsOpen
   &&!GetWorld()->IsPaused()&&HasAlignedInventoryInstances()&&!bWorldProgressSaveInProgress
   &&!bCharacterStatsOpen&&!bSpellBookOpen&&!bTalentWebOpen&&!bAtlasOpen
   &&!bResidentContextOpen&&!FocusedResident.IsValid()&&FMath::IsFinite(Health)
   &&FMath::IsFinite(MaxHealth)&&MaxHealth>=1.f
   &&Health>=0.f&&!bPersistentSaveWritesBlocked&&!bWorldProgressLoadInProgress
   &&!bTalentAllocationInProgress&&!bEquipmentCraftInProgress;
 };
 const auto ReadRaw=[this](){
  MoonfallEquipmentLayout::FFullLoadout Worn{};
  for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
   Worn[Slot]=GetRawEquipmentSlotCode(Slot);
  return Worn;
 };
 if(!CanContinue())return 0;
 const auto Initial=ReadRaw();
 if(!MoonfallEquipmentLayout::IsFullLoadoutOwned(Initial,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes))return 0;
 // First optimize fixed-slot gear with rings frozen, then optimize rings
 // against the actual resulting gear. This is a bounded two-stage plan,
 // not a claim of global optimality over both categories.
 MoonfallEquipmentLayout::FFullPlanner Fixed(Initial,IsRecentlyInCombatForAmbientAI(),MoonfallEquipmentLayout::ActiveSlotCount,true);
 for(int32 Index=0;Index<InventoryItemCodes.Num();++Index)Fixed.Add(InventoryItemCodes[Index],Index);
 const auto FixedPlan=Fixed.Finish();
 int64 PlannedInstances[MoonfallEquipmentLayout::FullSlotCount]{};
 int64 InitialBindings[MoonfallEquipmentLayout::FullSlotCount]{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  PlannedInstances[Slot]=GetBagItemInstanceId(FixedPlan.Indices[Slot]);
  InitialBindings[Slot]=WornRuneInstanceIds[Slot];
 }
 int32 Applied=0;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot){
  if(!CanContinue())break;
  if(MoonfallEquipmentLayout::IsRingSlot(Slot)||GetRawEquipmentSlotCode(Slot)!=Initial[Slot]
      ||WornRuneInstanceIds[Slot]!=InitialBindings[Slot])continue;
  if(Slot!=0&&IsRecentlyInCombatForAmbientAI())continue;
  const int32 PlannedIndex=FixedPlan.Indices[Slot];
  // A retained worn item has index -1. Never search the bag for a duplicate
  // and re-equip it; only recover indices originally assigned to bag candidates.
  if(PlannedIndex<0||FixedPlan.Codes[Slot]<=0)continue;
  const int64 Instance=PlannedInstances[Slot];
  if(Instance<=0)continue;
  int32 Index=PlannedIndex;
  // Preserve the exact planned physical copy and its attached runes.
  if(GetBagItemInstanceId(Index)!=Instance)Index=BagInstanceIds.Find(Instance);
  if(!InventoryItemCodes.IsValidIndex(Index)||InventoryItemCodes[Index]!=FixedPlan.Codes[Slot]
      ||GetBagItemInstanceId(Index)!=Instance)continue;
  if(EquipInventoryItem(Index))++Applied;
 }
 // No Blueprint notifications occur while publishing ring references.
 // Commit the complete ring plan at once so swaps never duplicate a copy
 // or expose a partially applied loadout to autosave or callbacks.
 if(CanContinue()&&Health>0.f&&!IsRecentlyInCombatForAmbientAI()){
  const auto BeforeRings=ReadRaw();
  // A fixed-gear notification may explicitly change a ring. Preserve that
  // choice instead of silently overwriting it with the automatic ring plan.
  bool bRingSelectionChanged=false;
  for(int32 Slot:MoonfallEquipmentLayout::RingSlots){
   if(Slot>=MoonfallEquipmentLayout::ActiveSlotCount)break;
   if(BeforeRings[Slot]!=Initial[Slot]){bRingSelectionChanged=true;break;}
  }
  const auto RingPlan=bRingSelectionChanged?MoonfallEquipmentLayout::FFullPlan{}:
   MoonfallEquipmentLayout::PlanFlexibleRings(BeforeRings,MoonfallEquipmentLayout::ActiveSlotCount,false,InventoryItemCodes);
  if(!bRingSelectionChanged&&RingPlan.Changes>0&&MoonfallEquipmentLayout::IsFullLoadoutOwned(RingPlan.Codes,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes)){
   for(int32 Slot:MoonfallEquipmentLayout::RingSlots){
    if(Slot>=MoonfallEquipmentLayout::ActiveSlotCount)break;
    ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount]=RingPlan.Codes[Slot];
   }
   Applied+=RingPlan.Changes;
   RefreshEquipmentTier();
  }
 }
 if(IsValid(this)&&!IsActorBeingDestroyed())OnBestLoadoutEquipped(Applied);
 return Applied;
}

bool AMoonfallHeroPawn::EquipInventoryItem(int32 InventoryIndex)
{
 if (bEquipmentCraftInProgress) return false;
 return EquipInventoryItemWithPreviousTier(InventoryIndex, -1);
}

bool AMoonfallHeroPawn::EquipInventoryRing(int32 InventoryIndex,int32 RingSlotIndex)
{
 if(!CanEditEquippedRings())return false;
 const int32 Target=MoonfallEquipmentLayout::RingSlot(RingSlotIndex);
 if(Target<0||Target>=MoonfallEquipmentLayout::ActiveSlotCount)return false;
 return EquipInventoryItemWithPreviousTier(InventoryIndex,-1,Target);
}

bool AMoonfallHeroPawn::CanEditEquippedRings() const
{
 return MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount
     &&HasAuthority()&&bWorldProgressInitialized&&!bMerchantSaleInProgress
     &&GetWorld()&&!IsActorBeingDestroyed()&&bInventoryOpen&&!bCharacterStatsOpen
     &&!bOptionsOpen&&!bSpellBookOpen&&!bTalentWebOpen&&!bAtlasOpen
     &&!bResidentContextOpen&&!FocusedResident.IsValid()
     &&FMath::IsFinite(Health)&&Health>0.f&&FMath::IsFinite(MaxHealth)&&MaxHealth>=1.f
     &&Health<=MaxHealth&&!bWorldProgressSaveInProgress
     &&!bPersistentSaveWritesBlocked&&!bWorldProgressLoadInProgress
     &&!bTalentAllocationInProgress&&!bEquipmentCraftInProgress&&!bEquipBestInProgress
     &&!IsRecentlyInCombatForAmbientAI();
}

bool AMoonfallHeroPawn::MoveEquippedRing(int32 FromRingIndex,int32 ToRingIndex)
{
 if(!CanEditEquippedRings())return false;
 const int32 From=MoonfallEquipmentLayout::RingSlot(FromRingIndex);
 const int32 To=MoonfallEquipmentLayout::RingSlot(ToRingIndex);
 MoonfallEquipmentLayout::FFullLoadout Worn{},Next{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot)Worn[Slot]=GetRawEquipmentSlotCode(Slot);
 if(!MoonfallEquipmentLayout::TryMoveFullRing(From,To,Worn,
     MoonfallEquipmentLayout::ActiveSlotCount,false,InventoryItemCodes,Next))return false;
 // Publish both references together before refreshing derived stats.
 ExtraEquippedCodes[From-MoonfallEquipmentLayout::LegacySlotCount]=Next[From];
 ExtraEquippedCodes[To-MoonfallEquipmentLayout::LegacySlotCount]=Next[To];
 RefreshEquipmentTier();
 return true;
}

bool AMoonfallHeroPawn::UnequipRing(int32 RingSlotIndex)
{
 if(!CanEditEquippedRings())return false;
 const int32 Slot=MoonfallEquipmentLayout::RingSlot(RingSlotIndex);
 MoonfallEquipmentLayout::FFullLoadout Worn{},Next{};
 for(int32 I=0;I<MoonfallEquipmentLayout::FullSlotCount;++I)Worn[I]=GetRawEquipmentSlotCode(I);
 if(!MoonfallEquipmentLayout::TryRemoveFullRing(Slot,Worn,
     MoonfallEquipmentLayout::ActiveSlotCount,false,InventoryItemCodes,Next))return false;
 ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount]=Next[Slot];
 RefreshEquipmentTier();
 return true;
}

bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(int32 InventoryIndex, int32 PreviousTierOverride, int32 TargetSlot)
{
 if (!HasAuthority() || !bWorldProgressInitialized || bMerchantSaleInProgress
     || !GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bTalentAllocationInProgress || bPersistentSaveWritesBlocked) return false;
 // Direct callers must honor the same inventory-only modal boundary as UI actions.
 if (bTalentWebOpen || FocusedResident.IsValid()) return false;
 if (!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen || bOptionsOpen
     || bAtlasOpen || bResidentContextOpen || Health < 0.f
     || !FMath::IsFinite(Health) || !FMath::IsFinite(MaxHealth) || MaxHealth < 1.f
     || Health > MaxHealth || bWorldProgressSaveInProgress
     || bWorldProgressLoadInProgress
     || !InventoryItemCodes.IsValidIndex(InventoryIndex)) return false;
 const int32 Code = InventoryItemCodes[InventoryIndex];
 if (Code <= 0) return false;
 // Validate every decoded field before mutating equipped items or health.
 if (!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Equip)) return false;
 const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(Code);
 const int32 Affix = Decoded.Trait;
 const int32 SlotIndex = Decoded.Slot;
 const int32 Tier = Decoded.Tier;
 if(TargetSlot!=INDEX_NONE&&MoonfallEquipmentLayout::IsRingSlot(TargetSlot)
    &&!MoonfallEquipmentLayout::IsRingSlot(SlotIndex))return false;
 // All worn-slot mutations share the combat restriction, including crafted gear.
 if (SlotIndex != 0 && IsRecentlyInCombatForAmbientAI()) return false;
 if (MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount && MoonfallEquipmentLayout::IsRingSlot(SlotIndex)) {
  // Defeated ring recovery remains gated until checkpoint reconciliation
  // understands flexible references and physical copy counts.
  if(Health<=0.f)return false;
  // Public quick equip cannot reenter the ring planner's transaction.
  // The internal crafting replacement has its own preflight and rollback.
  if(!bEquipmentCraftInProgress&&!CanEditEquippedRings())return false;
  MoonfallEquipmentLayout::FFullLoadout Worn{};
  for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I)Worn[I]=GetRawEquipmentSlotCode(I);
  const int32 Target=TargetSlot==INDEX_NONE
      ? MoonfallEquipmentLayout::SelectFullRingTarget(Code,Worn,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes)
      : TargetSlot;
  if(!MoonfallEquipmentLayout::IsRingSlot(Target)||!MoonfallEquipmentLayout::CanWearFullItem(Code,Target,MoonfallEquipmentLayout::ActiveSlotCount))return false;
  auto Candidate=Worn;
  if(bEquipmentCraftInProgress){
   // Crafting already replaced one bag entry; validate the proposed worn
   // replacement rather than the temporarily stale pre-craft reference.
   if(TargetSlot==INDEX_NONE||!Worn[Target]||Worn[Target]==Code)return false;
   Candidate[Target]=Code;
   if(!MoonfallEquipmentLayout::IsFullLoadoutOwned(Candidate,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes))return false;
  }else if(!MoonfallEquipmentLayout::TryAssignFullRing(Code,Target,Worn,MoonfallEquipmentLayout::ActiveSlotCount,false,InventoryItemCodes,Candidate))return false;
  ExtraEquippedCodes[Target-MoonfallEquipmentLayout::LegacySlotCount]=Candidate[Target];
  RefreshEquipmentTier();
  return true;
 }
 // Expanded slots have no legacy Blueprint caches or armor HP side effects.
 // The active-slot validation above rejects out-of-range codes.
 if (SlotIndex >= MoonfallEquipmentLayout::LegacySlotCount) {
  int32& ExtraCode = ExtraEquippedCodes[SlotIndex-MoonfallEquipmentLayout::LegacySlotCount];
  if (ExtraCode == Code) {
   if(Health<=0.f||GetBagItemInstanceId(InventoryIndex)<=0||WornRuneInstanceIds[SlotIndex]==GetBagItemInstanceId(InventoryIndex))return false;
   BindWornRuneInstance(SlotIndex,InventoryIndex);
   return WornRuneInstanceIds[SlotIndex]>0;
  }
  if (Health == 0.f) DefeatedEquipmentSelection[SlotIndex] = Code;
  ExtraCode = Code;
  BindWornRuneInstance(SlotIndex,InventoryIndex);
  RefreshEquipmentTier();
  return true;
 }
 int32* EquippedTier = SlotIndex == 0 ? &WeaponTier : (SlotIndex == 1 ? &ArmorTier : &AccessoryTier);
 int32* EquippedAffix = SlotIndex == 0 ? &WeaponAffix : (SlotIndex == 1 ? &ArmorAffix : &AccessoryAffix);
 int32* EquippedCode = SlotIndex == 0 ? &EquippedWeaponCode
     : (SlotIndex == 1 ? &EquippedArmorCode : &EquippedAccessoryCode);
 if (*EquippedCode == Code && *EquippedTier == Tier && *EquippedAffix == Affix) {
  if(Health<=0.f||GetBagItemInstanceId(InventoryIndex)<=0||WornRuneInstanceIds[SlotIndex]==GetBagItemInstanceId(InventoryIndex))return false;
  if(SlotIndex==0)SwordBuffer.Clear(); // Identical item code can identify a different physical weapon.
  BindWornRuneInstance(SlotIndex,InventoryIndex);
  return WornRuneInstanceIds[SlotIndex]>0;
 }
 // The cached Blueprint tier may be stale; only owned, correctly decoded
 // equipment may influence the max-health delta when changing armor.
 const int32 PreviousTier = PreviousTierOverride >= 0
     ? FMath::Clamp(PreviousTierOverride, 0, 25) : GetValidatedEquippedTier(SlotIndex);
 // Record only the chosen owned code; never add an item to a checkpoint.
 if (Health == 0.f) DefeatedEquipmentSelection[SlotIndex] = Code;
 *EquippedTier = Tier;
 *EquippedAffix = Affix;
 *EquippedCode = Code;
 if(SlotIndex==0)SwordBuffer.Clear(); // Includes crafted weapon replacement.
 BindWornRuneInstance(SlotIndex,InventoryIndex);
 // An explicitly equipped weapon becomes the active right-hand action,
 // just as explicitly equipping a spell readies the spell.
 RefreshEquipmentTier();
 if (SlotIndex == 0 && !bEquipmentCraftInProgress) ReadyRightHandWeapon();
 if (SlotIndex == 1 && PreviousTier != Tier) {
  // Equipping lower-tier armor cannot grant free health, or reduce it below 1.
  const float HealthDelta = MoonfallAttributes::ArmorHealthDelta(PreviousTier,Tier);
  MaxHealth = FMath::Max(1.f, MaxHealth + HealthDelta);
  if (Health > 0.f) Health = FMath::Clamp(Health + HealthDelta, 1.f, MaxHealth);
  else Health = 0.f;
  if (!bEquipmentCraftInProgress) OnHealthChanged(Health, MaxHealth);
 }
 return true;
}


namespace {
// Defined with the faction/relationship helpers below; shared by save migration.
const TArray<FName>& NamedMoonfallResidentIds();
bool IsNamedMoonfallResident(FName Id);
bool ValidMoonfallItemCode(int32 Code) {
 return MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
     MoonfallEquipmentLayout::EInventoryOperation::Equip);
}
// A collision-aware recovery location is safer than reviving at the death site.
// The level generator supplies a PlayerStart; authored worlds can supply more.
bool RestoreMoonfallPlayerStart(AMoonfallHeroPawn* Hero) {
 if (!IsValid(Hero) || !Hero->GetWorld() || Hero->IsActorBeingDestroyed()) return false;
 for (TActorIterator<APlayerStart> It(Hero->GetWorld()); It; ++It) {
  const APlayerStart* Start = *It;
  if (!IsValid(Start) || Start->IsActorBeingDestroyed()
      || Start->GetActorLocation().ContainsNaN() || Start->GetActorLocation().SizeSquared() >= 1.0e14f
      || Start->GetActorRotation().ContainsNaN()) continue;
  if (IsValid(Start) && Hero->TeleportTo(Start->GetActorLocation(),
      Start->GetActorRotation(), false, false)) return true;
 }
 return false;
}
}
bool AMoonfallHeroPawn::RestoreSafeSpawnLocation() {
 // Favor authored PlayerStart actors; use the original placed pawn transform
 // only when a map has no usable PlayerStart. Collision checks stay enabled.
 if (RestoreMoonfallPlayerStart(this)) return true;
 if (!bHasInitialSpawnTransform || InitialSpawnTransform.ContainsNaN()) return false;
 const FVector Location = InitialSpawnTransform.GetLocation();
 if (Location.ContainsNaN() || Location.SizeSquared() >= 1.0e14f) return false;
 return TeleportTo(Location, InitialSpawnTransform.GetRotation().Rotator(), false, false);
}
// Touching a new shrine sets the next death checkpoint, not every autosave.
bool AMoonfallHeroPawn::HasDiscoveredShrine(FName ShrineId) const {
 return !ShrineId.IsNone() && DiscoveredShrineIds.Contains(ShrineId);
}
bool AMoonfallHeroPawn::IsCurrentRespawnLocation(const FVector& Location) const {
 // When a blocked saved shrine recovers at PlayerStart, its ID remains
 // discovered but must not be labeled as the current respawn destination.
 return bHasRespawnCheckpointLocation && !Location.ContainsNaN()
     && !RespawnCheckpointLocation.ContainsNaN()
     && FVector::DistSquared(RespawnCheckpointLocation, Location) <= FMath::Square(10.f);
}
bool AMoonfallHeroPawn::DiscoverShrine(AMoonfallCheckpointShrine* Shrine) {
 if (!HasAuthority() || bWorldProgressSaveInProgress || bMerchantSaleInProgress
     || bEquipmentCraftInProgress || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 const bool bPreviewOnlyShrine = bPersistentSaveWritesBlocked && GetWorld()
     && IsValid(GetWorld()->GetAuthGameMode())
     && GetWorld()->GetAuthGameMode()->IsA(AMoonfallNorthPreviewGameMode::StaticClass());
 if (!GetWorld() || GetWorld()->IsPaused() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || UGameplayStatics::GetPlayerPawn(this,0)!=this) return false;
 if (!IsValid(Shrine) || Shrine->GetWorld() != GetWorld()
     || Shrine->ShrineId.IsNone() || Health <= 0.f || Shrine->IsActorBeingDestroyed()
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || (bPersistentSaveWritesBlocked && !bPreviewOnlyShrine)
     || HasDiscoveredShrine(Shrine->ShrineId)
     || DiscoveredShrineIds.Num() >= 64) return false;
 const FVector ShrineLocation = Shrine->GetActorLocation();
 const FVector HeroLocation = GetActorLocation();
 const FVector NewRespawn = Shrine->GetRespawnLocation();
 if (ShrineLocation.ContainsNaN() || HeroLocation.ContainsNaN()
     || NewRespawn.ContainsNaN() || NewRespawn.SizeSquared() >= 1.0e14f
     || FVector::DistSquared2D(ShrineLocation, HeroLocation) > FMath::Square(220.f)
     || FMath::Abs(ShrineLocation.Z - HeroLocation.Z) > 200.f) return false;
 // A proximity trigger can overlap through walls. Only an unobstructed
 // discovered shrine may become the persisted respawn checkpoint.
 FCollisionQueryParams ShrineSight(SCENE_QUERY_STAT(MoonfallShrineDiscovery), false);
 ShrineSight.AddIgnoredActor(this);
 ShrineSight.AddIgnoredActor(Shrine);
 if (GetWorld()->LineTraceTestByChannel(HeroLocation,
     ShrineLocation + FVector(0.f, 0.f, 80.f), ECC_Visibility, ShrineSight)) return false;
 // Line of sight alone does not prove the saved spawn position is safe.
 // Validate against the *actual scaled character capsule* before replacing
 // the previous working checkpoint. Ignore the hero and shrine geometry.
 const UCapsuleComponent* Capsule = GetCapsuleComponent();
 if (!IsValid(Capsule) || GetActorQuat().ContainsNaN()) return false;
 float CapsuleRadius = 0.f;
 float CapsuleHalfHeight = 0.f;
 Capsule->GetScaledCapsuleSize(CapsuleRadius, CapsuleHalfHeight);
 if (!FMath::IsFinite(CapsuleRadius) || !FMath::IsFinite(CapsuleHalfHeight)
     || CapsuleRadius <= 0.f || CapsuleHalfHeight < CapsuleRadius) return false;
 FCollisionQueryParams SpawnClearance(SCENE_QUERY_STAT(MoonfallShrineSpawnClearance), false);
 SpawnClearance.AddIgnoredActor(this);
 SpawnClearance.AddIgnoredActor(Shrine);
 if (GetWorld()->OverlapBlockingTestByChannel(NewRespawn, GetActorQuat(),
     ECC_Pawn, FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight),
     SpawnClearance) || GetWorld()->OverlapBlockingTestByProfile(NewRespawn, GetActorQuat(),
     Capsule->GetCollisionProfileName(), FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight),
     SpawnClearance)) return false;
 const FName PreviousShrineId = ActiveShrineId;
 const FVector PreviousCheckpoint = RespawnCheckpointLocation;
 const bool bPreviousCheckpointValid = bHasRespawnCheckpointLocation;
 const auto PreviousJourney=JourneyProgress;
 auto NextJourney=PreviousJourney;
 // Prepare the candidate before mutating the shrine or checkpoint ledger.
 if(!bPreviewOnlyShrine&&!MoonfallJourneySave::ReconcileShrines(NextJourney,DiscoveredShrineIds.Num()+1))
  return false;
 DiscoveredShrineIds.Add(Shrine->ShrineId);
 ActiveShrineId = Shrine->ShrineId;
 RespawnCheckpointLocation = NewRespawn;
 bHasRespawnCheckpointLocation = true;
 // Campaign shrines persist atomically; preview shrines are session-local.
 if (!bPreviewOnlyShrine) {
  JourneyProgress=NextJourney;
  if (!SaveWorldProgress()) {
   JourneyProgress=PreviousJourney;
   DiscoveredShrineIds.Remove(Shrine->ShrineId);
   ActiveShrineId = PreviousShrineId;
   RespawnCheckpointLocation = PreviousCheckpoint;
   bHasRespawnCheckpointLocation = bPreviousCheckpointValid;
   return false;
  }
  // Count only a persisted Firstlight discovery, never a failed checkpoint.
  if (Shrine->ShrineId == FName(TEXT("sanctuary_firstlight")))
   RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::DiscoverShrine);
  SecondsSinceLastWorldSave = 0.f;
 }
 // Discovery is rare, so update visual statuses only after a saved change.
 // Old shrines stop showing ACTIVE without a per-frame world scan.
 for (TActorIterator<AMoonfallCheckpointShrine> It(GetWorld()); It; ++It)
  if (IsValid(*It)) It->RefreshShrineDisplay(this);
 OnShrineDiscovered(ActiveShrineId);
 return true;
}
void AMoonfallHeroPawn::RestAtDiscoveredPreviewShrine(AMoonfallCheckpointShrine* Shrine) {
 // The campaign never receives free shrine heals or preview-only save state.
 if (!HasAuthority() || !GetWorld() || GetWorld()->IsPaused() || IsActorBeingDestroyed() || !IsValid(Shrine)
     || UGameplayStatics::GetPlayerPawn(this,0)!=this || bRespawnInProgress
     || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || Shrine->IsActorBeingDestroyed() || Shrine->GetWorld() != GetWorld()
     || !IsValid(GetWorld()->GetAuthGameMode())
     || !GetWorld()->GetAuthGameMode()->IsA(AMoonfallNorthPreviewGameMode::StaticClass())
     || !bPersistentSaveWritesBlocked
     || !HasDiscoveredShrine(Shrine->ShrineId) || !FMath::IsFinite(Health) || Health <= 0.f)
  return;
 const FVector PlayerPos = GetActorLocation();
 const FVector ShrinePos = Shrine->GetActorLocation();
 if (PlayerPos.ContainsNaN() || ShrinePos.ContainsNaN()
     || FVector::DistSquared2D(PlayerPos, ShrinePos) > FMath::Square(220.f)
     || FMath::Abs(PlayerPos.Z - ShrinePos.Z) > 200.f)
  return;
 if (!FMath::IsFinite(MaxHealth) || MaxHealth <= 0.f
     || !FMath::IsFinite(MaxMana) || MaxMana < 0.f
     || !FMath::IsFinite(MaxStamina) || MaxStamina < 0.f)
  return;
 // Match discovery visibility: a trigger overlapping through a wall is not a rest.
 FCollisionQueryParams RestSight(SCENE_QUERY_STAT(MoonfallShrineRest), false);
 RestSight.AddIgnoredActor(this);
 RestSight.AddIgnoredActor(Shrine);
 if (GetWorld()->LineTraceTestByChannel(PlayerPos,
     ShrinePos + FVector(0.f, 0.f, 80.f), ECC_Visibility, RestSight)) return;
 // One event on entering a shrine, not a per-frame healing zone.
 Health = MaxHealth;
 Mana = MaxMana;
 Stamina = MaxStamina;
 OnHealthChanged(Health, MaxHealth);
}

int32 AMoonfallHeroPawn::GetDungeonTreasureState(int32 Zone, int32 Dungeon, int32 Chamber) const
{
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5
     || Chamber <= 0 || Chamber >= 13) return 0;
 const int32 Key = (Zone * 5 + Dungeon) * 14 + Chamber;
 return DungeonTreasureStates.IsValidIndex(Key) ? DungeonTreasureStates[Key] : 0;
}

int32 AMoonfallHeroPawn::GetOrCreateDungeonTreasureCode(
 int32 Zone, int32 Dungeon, int32 Chamber, int32 LayoutSeed)
{
 if (!GetWorld() || IsActorBeingDestroyed() || Level < 1 || Level > 100) return 0;
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5
     || Chamber <= 0 || Chamber >= 13 || Health <= 0.f
     || !FMath::IsFinite(Health) || !bWorldProgressInitialized
     || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked
     || !HasDiscoveredDungeon(Zone, Dungeon)) return 0;
 const int32 Key = (Zone * 5 + Dungeon) * 14 + Chamber;
 if (DungeonTreasureStates.IsValidIndex(Key)) {
  if (DungeonTreasureStates[Key] != 0)
   return ValidMoonfallItemCode(DungeonTreasureStates[Key]) ? DungeonTreasureStates[Key] : 0;
 }
 // Existing treasure remains readable; creating a new record requires a safe transaction.
 if (!HasAuthority() || bWorldProgressSaveInProgress || bMerchantSaleInProgress
     || bEquipmentCraftInProgress || bEquipBestInProgress || bTalentAllocationInProgress) return 0;
 // Use a deterministic seed, independent of framerate and visit order.
 FRandomStream Stream(LayoutSeed ^ (Key * 15427 + 0x6C31));
 const int32 Slot = MoonfallEquipmentLayout::FullLootCategorySlot(
     Stream.RandRange(0, MoonfallEquipmentLayout::FullLootCategoryCount(MoonfallEquipmentLayout::ActiveSlotCount)-1),
     MoonfallEquipmentLayout::ActiveSlotCount);
 const int32 Rarity = Stream.RandRange(2, 5);
 const int32 Affix = Stream.RandRange(0, 3);
 const int32 Tier = FMath::Clamp(Level, 1, 25);
 const int32 Code = MoonfallEquipmentLayout::EncodeFullItem(Slot,Affix,Rarity,Tier);
 const TArray<int32> Previous = DungeonTreasureStates;
 DungeonTreasureStates.SetNumZeroed(420);
 DungeonTreasureStates[Key] = Code;
 if (!SaveWorldProgress()) {
  DungeonTreasureStates = Previous;
  return 0;
 }
 return Code;
}

bool AMoonfallHeroPawn::HasDefeatedDungeonBoss(int32 Zone, int32 Dungeon) const
{
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5) return false;
 return (static_cast<uint32>(DefeatedDungeonBossMask)
     & (1u << (Zone * 5 + Dungeon))) != 0u;
}

int32 AMoonfallHeroPawn::GetDefeatedDungeonBossCount(int32 Zone) const
{
 if (Zone < 0 || Zone >= 6) return 0;
 int32 Count = 0;
 for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon)
  if (HasDefeatedDungeonBoss(Zone, Dungeon)) ++Count;
 return Count;
}

int32 AMoonfallHeroPawn::GetTotalDefeatedDungeonBosses() const
{
 int32 Total = 0;
 for (int32 Zone = 0; Zone < 6; ++Zone)
  Total += GetDefeatedDungeonBossCount(Zone);
 return Total;
}

int32 AMoonfallHeroPawn::GetClearedDungeonZoneCount() const
{
 int32 Cleared = 0;
 for (int32 Zone = 0; Zone < 6; ++Zone)
  if (GetDefeatedDungeonBossCount(Zone) == 5) ++Cleared;
 return Cleared;
}

bool AMoonfallHeroPawn::HasDefeatedDivineGod(FName GodId) const
{
 using namespace MoonfallDivineAbilities;
 return HasDefeat(DivineDefeatHistory,CatalogIdentity(TCHAR_TO_UTF8(*GodId.ToString())));
}
int32 AMoonfallHeroPawn::GetDivineFamilyRecord(int32 Index) const
{
 if(Index<0||Index>=6||!DivineFamilyRecords.IsValidIndex(Index))return MoonfallCouncil::DefaultFamilyRecord;
 return DivineFamilyRecords[Index];
}
int32 AMoonfallHeroPawn::GetDivineFamilyMemory(int32 Index) const
{
 return Index>=0&&Index<6&&DivineFamilyMemories.IsValidIndex(Index)?DivineFamilyMemories[Index]:0;
}
bool AMoonfallHeroPawn::SetDivineFamilyRecord(const AMoonfallDivineCouncil* Council,int32 Index,int32 Record,int32 Memory,int32 ExpectedCursor,int32 NextCursor)
{
 if(!HasAuthority()||GetNetMode()!=NM_Standalone||!GetWorld()||IsActorBeingDestroyed()
    ||!IsCompanionPartyRestoreReady()||IsMasteryCheckpointPreview()||bWorldProgressSaveInProgress
    ||UGameplayStatics::GetPlayerPawn(this,0)!=this||GetWorld()->IsPaused()
    ||GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()
    ||!IsValid(Council)||Council->IsActorBeingDestroyed()||Council->GetWorld()!=GetWorld()||!Council->HasAuthority()
    ||!FMath::IsFinite(Health)||Health<=0.f||!IsPlayerControlled()
    ||ExpectedCursor!=DivineCouncilCursor||!MoonfallCouncil::ValidCouncilCursor(ExpectedCursor)||!MoonfallCouncil::ValidCouncilCursor(NextCursor)
    ||Index<0||Index>=6||!MoonfallCouncil::ValidFamilyRecord(Record)||!MoonfallCouncil::ValidFamilyMemory(Memory)
    ||!MoonfallCouncil::Available(MoonfallCouncil::Pairs[Index],DivineDefeatHistory))return false;
 if((!DivineFamilyRecords.IsEmpty()&&DivineFamilyRecords.Num()!=6)||(!DivineFamilyMemories.IsEmpty()&&DivineFamilyMemories.Num()!=6))return false;
 if(DivineFamilyRecords.IsEmpty())DivineFamilyRecords.Init(MoonfallCouncil::DefaultFamilyRecord,6);
 if(DivineFamilyMemories.IsEmpty())DivineFamilyMemories.Init(0,6);
 DivineFamilyRecords[Index]=Record;DivineFamilyMemories[Index]=Memory;DivineCouncilCursor=NextCursor;return true;
}
bool AMoonfallHeroPawn::RecordDivineTestimony(const AMoonfallDivineCouncil* Council,int32 Speaker)
{
 if(!HasAuthority()||GetNetMode()!=NM_Standalone||!GetWorld()||GetWorld()->IsPaused()||IsActorBeingDestroyed()
    ||!IsCompanionPartyRestoreReady()||IsMasteryCheckpointPreview()||bWorldProgressSaveInProgress
    ||!FMath::IsFinite(Health)||Health<=0.f||!IsPlayerControlled()||UGameplayStatics::GetPlayerPawn(this,0)!=this
    ||GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()
    ||!IsValid(Council)||Council->GetWorld()!=GetWorld()||Council->IsActorBeingDestroyed()||!Council->HasAuthority()
    ||!MoonfallCouncil::ValidTestimonyMask(DivineTestimonyMask))return false;
 const int Next=MoonfallCouncil::HearTestimony(DivineTestimonyMask,static_cast<MoonfallDivineAbilities::God>(Speaker),DivineDefeatHistory);
 if(Next==DivineTestimonyMask)return false;
 DivineTestimonyMask=Next;return true;
}
void AMoonfallHeroPawn::RecordDivineDefeat(const AMoonfallEnemy* DefeatedBoss)
{
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!bWorldProgressInitialized
    ||bWorldProgressLoadInProgress||IsMasteryCheckpointPreview()||GetNetMode()!=NM_Standalone
    ||UGameplayStatics::GetPlayerPawn(this,0)!=this
    ||!IsValid(DefeatedBoss)||DefeatedBoss->GetWorld()!=GetWorld()
    ||!DefeatedBoss->IsConfirmedDivineDefeat())return;
 if(GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>())return;
 using namespace MoonfallDivineAbilities;
 const auto GodId=EncounterIdentity(TCHAR_TO_UTF8(*DefeatedBoss->DivineBossId.ToString()),
    DefeatedBoss->ActorHasTag(FName(TEXT("MoonfallDomEncounter"))));
 DivineDefeatHistory=RecordDefeat(DivineDefeatHistory,GodId);
 // The existing autosave and ordinary reward transactions publish this
 // historical bit. Never issue a nested save from a death callback.
}
bool AMoonfallHeroPawn::MarkDungeonBossDefeated(AMoonfallEnemy* DefeatedBoss)
{
 if (!HasAuthority() || bWorldProgressSaveInProgress || bMerchantSaleInProgress
     || bEquipmentCraftInProgress || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (!GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health) || Health <= 0.f
     || Salvage < 0 || Salvage > 100000000) return false;
 // A raw dungeon ID is not proof of victory. The actual dead, tagged boss
 // must belong to a live dungeon layout in this world.
 if (!IsValid(DefeatedBoss) || DefeatedBoss->GetWorld() != GetWorld()
     || !DefeatedBoss->bBoss || !FMath::IsFinite(DefeatedBoss->Health)
     || DefeatedBoss->Health > 0.f
     || !DefeatedBoss->Tags.Contains(FName(TEXT("MoonfallDungeonBoss"))))
  return false;
 const AMoonfallDungeonLayout* DungeonLayout =
   Cast<AMoonfallDungeonLayout>(DefeatedBoss->GetOwner());
 if (!IsValid(DungeonLayout) || DungeonLayout->GetWorld() != GetWorld()
     || DungeonLayout->IsActorBeingDestroyed() || DefeatedBoss->IsActorBeingDestroyed())
  return false;
 const int32 Zone = DungeonLayout->ZoneIndex;
 const int32 Dungeon = DungeonLayout->DungeonIndex;
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bPersistentSaveWritesBlocked || !GetWorld()
     || !HasDiscoveredDungeon(Zone, Dungeon)
     || HasDefeatedDungeonBoss(Zone, Dungeon)) return false;
 // The 30-bit permanent victory ledger doubles as the idempotency key for
 // completion salvage. No extra save schema or one-shot reward flags needed.
 const int32 PreviousMask = DefeatedDungeonBossMask;
 const int32 PreviousEnding=RecordedChronicleEnding;
 const int32 PreviousSalvage = Salvage;
 const bool bCompletesZone = GetDefeatedDungeonBossCount(Zone) == 4;
 const bool bCompletesWorld = GetTotalDefeatedDungeonBosses() == 29;
 // Base reward grows by region, not framerate or RNG; one final-boss
 // completion pays 20-57 salvage, fifth boss +100 and last world boss +500.
 const int32 BaseReward = 20 + Zone * 5 + Dungeon * 2;
 const int32 CompletionReward = BaseReward + (bCompletesZone ? 100 : 0)
   + (bCompletesWorld ? 500 : 0);
 constexpr int32 MaxSalvage = 100000000;
 const int32 SafeSalvage = FMath::Clamp(Salvage, 0, MaxSalvage);
 const int32 SalvageEarned = FMath::Min(CompletionReward, MaxSalvage - SafeSalvage);
 const auto PreviousJourney=JourneyProgress;
 MoonfallJourney::Record(JourneyProgress,MoonfallJourney::ETrack::Hunts,static_cast<std::uint64_t>(Zone*5+Dungeon+1));
 DefeatedDungeonBossMask |= static_cast<int32>(1u << (Zone * 5 + Dungeon));
 if(bCompletesWorld&&RecordedChronicleEnding==0)
  RecordedChronicleEnding=static_cast<int32>(MoonfallChronicle::EndingForAlignment(MoralityAlignment));
 Salvage = SafeSalvage + SalvageEarned;
 // Save BOTH new ledger and salvage in a single world-save write. A failing
 // save rolls both fields back. Do not notify Blueprint before persistence.
 if (!SaveWorldProgress()) {
  DefeatedDungeonBossMask = PreviousMask;
  JourneyProgress=PreviousJourney;
  RecordedChronicleEnding=PreviousEnding;
  Salvage = PreviousSalvage;
  return false;
 }
 OnDungeonBossVictory(Zone, Dungeon, SalvageEarned);
 if (IsActorBeingDestroyed() || !GetWorld()) return true;
 if (bCompletesZone) OnDungeonZoneCleared(Zone);
 if (IsActorBeingDestroyed() || !GetWorld()) return true;
 if (bCompletesWorld) OnAllDungeonsCleared();
 return true;
}

bool AMoonfallHeroPawn::HasDiscoveredDungeon(int32 Zone, int32 Dungeon) const
{
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5) return false;
 return (static_cast<uint32>(DiscoveredDungeonMask) & (1u << (Zone * 5 + Dungeon))) != 0u;
}

int32 AMoonfallHeroPawn::GetDiscoveredDungeonCount(int32 Zone) const
{
 if (Zone < 0 || Zone >= 6) return 0;
 int32 Count = 0;
 for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon)
  if (HasDiscoveredDungeon(Zone, Dungeon)) ++Count;
 return Count;
}

int32 AMoonfallHeroPawn::GetNextUnchartedDungeonZone() const
{
 for (int32 Zone = 0; Zone < 6; ++Zone)
  if (GetDiscoveredDungeonCount(Zone) < 5) return Zone;
 return INDEX_NONE;
}

int32 AMoonfallHeroPawn::GetTotalDiscoveredDungeons() const
{
 int32 Count = 0;
 for (int32 Zone = 0; Zone < 6; ++Zone)
  Count += GetDiscoveredDungeonCount(Zone);
 return Count;
}

bool AMoonfallHeroPawn::DiscoverDungeonEntrance(int32 Zone, int32 Dungeon)
{
 if (!HasAuthority() || bWorldProgressSaveInProgress || bMerchantSaleInProgress
     || bEquipmentCraftInProgress || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (IsActorBeingDestroyed()) return false;
 if (Zone < 0 || Zone >= 6 || Dungeon < 0 || Dungeon >= 5
     || Health <= 0.f || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bPersistentSaveWritesBlocked || !GetWorld()
     || HasDiscoveredDungeon(Zone, Dungeon)) return false;
 // The first saved entrance discovery and its 100 XP are one transaction.
 if (bTalentAllocationInProgress || bEquipmentCraftInProgress || bEquipBestInProgress
     || !FMath::IsFinite(MaxHealth) || MaxHealth < Health
     || !FMath::IsFinite(Mana) || !FMath::IsFinite(MaxMana) || Mana < 0.f || Mana > MaxMana
     || Level < 1 || Level > 100 || Experience < 0 || Experience > 1000000
     || ExperienceToNextLevel != 100 + (Level - 1) * 55
     || !FMath::IsFinite(SpellPowerMultiplier)) return false;
 const auto Reward = MoonfallQuestXP::PreviewDungeonDiscovery(Level, Experience, ExperienceToNextLevel);
 const int32 PreviousMask = DiscoveredDungeonMask;
 const int32 PreviousLevel = Level, PreviousXP = Experience, PreviousNextXP = ExperienceToNextLevel;
 const float PreviousMaxHealth = MaxHealth, PreviousHealth = Health, PreviousMana = Mana;
 const float PreviousSpellPower = SpellPowerMultiplier;
 const bool bCompletesZone = GetDiscoveredDungeonCount(Zone) == 4;
 const auto PreviousJourney=JourneyProgress;
 MoonfallJourney::Record(JourneyProgress,MoonfallJourney::ETrack::Exploration,static_cast<std::uint64_t>(Zone*5+Dungeon+1));
 DiscoveredDungeonMask |= static_cast<int32>(1u << (Zone * 5 + Dungeon));
 if (Reward.RewardXP > 0) {
  Level = Reward.FinalLevel;
  Experience = Reward.RemainingXP;
  ExperienceToNextLevel = 100 + (Level - 1) * 55;
  if (Reward.LevelsGained > 0) {
   MaxHealth += MoonfallAttributes::LevelHealthGain(Reward.LevelsGained);
   Health = FMath::Min(MaxHealth, Health + 12.f * Reward.LevelsGained);
   Mana = FMath::Min(MaxMana, Mana + 10.f * Reward.LevelsGained);
   SpellPowerMultiplier = MoonfallAttributes::LevelSpellPowerMultiplier(Level);
  }
 }
 // No callbacks until the durable discovery and XP have both committed.
 if (!SaveWorldProgress()) {
  DiscoveredDungeonMask = PreviousMask;
  JourneyProgress=PreviousJourney;
  Level = PreviousLevel; Experience = PreviousXP; ExperienceToNextLevel = PreviousNextXP;
  MaxHealth = PreviousMaxHealth; Health = PreviousHealth; Mana = PreviousMana;
  SpellPowerMultiplier = PreviousSpellPower;
  return false;
 }
 if (Reward.LevelsGained > 0) OnHealthChanged(Health, MaxHealth);
 if (IsActorBeingDestroyed() || !GetWorld()) return true;
 OnDungeonDiscovered(Zone, Dungeon);
 if (IsActorBeingDestroyed() || !GetWorld()) return true;
 // The fifth distinct entrance charts the zone once, after durable saving.
 if (bCompletesZone) OnDungeonZoneCharted(Zone);
 return true;
}

bool AMoonfallHeroPawn::HasExploredAtlasCell(int32 Zone, int32 Column, int32 Row) const
{
 if (Zone < 0 || Zone >= 6 || Column < 0 || Column >= 8 || Row < 0 || Row >= 7
     || ExploredZoneFogMasks.Num() != 6) return false;
 const int32 CellBit = Row * 8 + Column;
 return (static_cast<uint64>(ExploredZoneFogMasks[Zone]) & (1ULL << CellBit)) != 0ULL;
}

void AMoonfallHeroPawn::RevealAtlasAtWorldLocation()
{
 // A fixed six-zone XY grid with at most 336 explored cells (48 saved bytes).
 // Mark once per occupied cell; persistence uses the existing two-minute autosave.
 if (!bWorldProgressInitialized || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked
     || Health <= 0.f || !FMath::IsFinite(Health)) return;
 const FVector Position = GetActorLocation();
 if (!FMath::IsFinite(Position.X) || !FMath::IsFinite(Position.Y)
     || Position.X < -20250.f || Position.X > 20250.f
     || Position.Y < -12000.f || Position.Y > 12000.f) return;
 if (ExploredZoneFogMasks.IsEmpty()) ExploredZoneFogMasks.Init(0, 6);
 if (ExploredZoneFogMasks.Num() != 6) return;
 const int32 Zone = FMath::Clamp(FMath::FloorToInt((Position.X + 20250.f) / 6750.f), 0, 5);
 const float ZoneMinX = -20250.f + Zone * 6750.f;
 const int32 Column = FMath::Clamp(FMath::FloorToInt((Position.X - ZoneMinX) / (6750.f / 8.f)), 0, 7);
 const int32 Row = FMath::Clamp(FMath::FloorToInt((Position.Y + 12000.f) / (24000.f / 7.f)), 0, 6);
 ExploredZoneFogMasks[Zone] |= (1LL << (Row * 8 + Column));
}

void AMoonfallHeroPawn::ToggleTalentWeb() {
 if(HandleMasterMenuShortcut(MoonfallMasterMenu::Skills))return;
 bRunePanelOpen=false;
 if (bTalentWebOpen) {
  bTalentWebOpen=false;
  bTalentRespecArmed=false;
  if (APlayerController* PC=Cast<APlayerController>(Controller))PC->bShowMouseCursor=false;
  return;
 }
 if (!GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || Health<=0.f || !FMath::IsFinite(Health)
     || bOptionsOpen || (bInventoryOpen && (!bCharacterStatsOpen || bSpellBookOpen))
     || bAtlasOpen || bResidentContextOpen || FocusedResident.IsValid())return;
 // Validate first, then leave the character sheet using its normal cleanup.
 if (bInventoryOpen) { ToggleInventory(); if (bInventoryOpen) return; }
 if(Fishing.Stage!=MoonfallFishing::EStage::Idle)CancelFishingWithFeedback();
 StopJumping();
 if (GetCharacterMovement())GetCharacterMovement()->StopMovementImmediately();
 EndSprint();
 EndGuard();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 SwordBuffer.Clear();
 ReleaseBackpackPointer();
 bTalentWebOpen=true;
 NotifyGuardModalEntry(this);
 TalentWebBranch=FMath::Clamp(TalentWebBranch,0,2);
 TalentWebSelected=MoonfallTalentWeb::Root(TalentWebBranch);
 TalentWebFirstTier=1;
 bTalentRespecArmed=false;
 if (APlayerController* PC=Cast<APlayerController>(Controller))PC->bShowMouseCursor=true;
}
void AMoonfallHeroPawn::TalentMove(int32 TierDirection,int32 RowDirection) {
 if (!bTalentWebOpen)return;
 TalentWebSelected=MoonfallTalentWeb::Move(TalentWebSelected,TalentWebBranch,
     FMath::Clamp(TierDirection,-1,1),FMath::Clamp(RowDirection,-1,1));
 int ViewW=1280,ViewH=720;
 if (const APlayerController* PC=Cast<APlayerController>(Controller))
  PC->GetViewportSize(ViewW,ViewH);
 const auto Layout=MoonfallTalentWeb::ForViewport(ViewW,ViewH,TalentWebFirstTier);
 if (Layout.Valid)
  TalentWebFirstTier=MoonfallTalentWeb::FirstTierForSelection(
      TalentWebSelected,TalentWebFirstTier,Layout.VisibleTiers);
 bTalentRespecArmed=false;
}
void AMoonfallHeroPawn::TalentChangeBranch(int32 Direction) {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if (!bTalentWebOpen)return;
 if (Direction!=1 && Direction!=-1)return;
 const int NextBranch=(FMath::Clamp(TalentWebBranch,0,2)+(Direction>0?1:2))%3;
 const int NextSelection=MoonfallTalentWeb::SameTierInBranch(TalentWebSelected,NextBranch);
 if (NextSelection<0)return;
 TalentWebBranch=NextBranch;
 TalentWebSelected=NextSelection;
 int ViewW=1280,ViewH=720;
 if (const APlayerController* PC=Cast<APlayerController>(Controller))
  PC->GetViewportSize(ViewW,ViewH);
 const auto Layout=MoonfallTalentWeb::ForViewport(ViewW,ViewH,TalentWebFirstTier);
 if (Layout.Valid)
  TalentWebFirstTier=MoonfallTalentWeb::FirstTierForSelection(
      TalentWebSelected,TalentWebFirstTier,Layout.VisibleTiers);
 bTalentRespecArmed=false;
}
void AMoonfallHeroPawn::TalentSpendSelected() {
 if(ConfirmMasterMenuFocus())return;
 if(IsRunePanelOpen()){ConfirmRunePanel();return;}
 if(bOptionsOpen&&!bTalentWebOpen){ConfirmCelestialWait();return;}
 if(HasRingNavigationFocus()){ConfirmRingNavigationAction();return;}
 if (!bTalentWebOpen || Health<=0.f || !FMath::IsFinite(Health)
     || IsActorBeingDestroyed() || !GetWorld() || bWorldProgressLoadInProgress
     || bPersistentSaveWritesBlocked)return;
 if (bTalentRespecArmed) {
  // Confirm explicitly using the separate primary action; never repeat reset.
  bTalentRespecArmed=false;
  RespecTalentPoints();
  return;
 }
 if (TalentWebSelected<0 || TalentWebSelected>=MoonfallTalents::NodeCount)return;
 SpendTalentPoint(TalentWebSelected);
}
void AMoonfallHeroPawn::TalentConfirmRespec() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if (!bTalentWebOpen || !GetWorld() || Health<=0.f || !FMath::IsFinite(Health)
     || IsActorBeingDestroyed() || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked)return;
 // Reset button / LT requests or cancels; only the separate confirm action commits.
 bTalentRespecArmed=!bTalentRespecArmed;
}
void AMoonfallHeroPawn::TalentPointerClick() {
 if (!bTalentWebOpen)return;
 const APlayerController* PC=Cast<APlayerController>(Controller);
 if (!PC || !PC->bShowMouseCursor)return;
 int ViewW=0,ViewH=0;
 float X=0.f,Y=0.f;
 PC->GetViewportSize(ViewW,ViewH);
 if (!PC->GetMousePosition(X,Y) || !FMath::IsFinite(X) || !FMath::IsFinite(Y))return;
 const auto Layout=MoonfallTalentWeb::ForViewport(ViewW,ViewH,TalentWebFirstTier);
 if (!Layout.Valid)return;
 X=static_cast<float>(Layout.ToLogical(X));Y=static_cast<float>(Layout.ToLogical(Y));
 if (MoonfallTalentWeb::CloseRect(Layout).Hit(X,Y)) { ToggleTalentWeb();return; }
 for(int B=0;B<3;++B)
  if(MoonfallTalentWeb::BranchTab(Layout,B).Hit(X,Y)) {
   const int NextSelection=MoonfallTalentWeb::SameTierInBranch(TalentWebSelected,B);
   if (NextSelection<0)return;
   TalentWebBranch=B;
   TalentWebSelected=NextSelection;
   TalentWebFirstTier=MoonfallTalentWeb::FirstTierForSelection(
       TalentWebSelected,Layout.FirstTier,Layout.VisibleTiers);
   bTalentRespecArmed=false;
   return;
  }
 if (MoonfallTalentWeb::SpendRect(Layout).Hit(X,Y)) {TalentSpendSelected();return;}
 if (MoonfallTalentWeb::RespecRect(Layout).Hit(X,Y)) {TalentConfirmRespec();return;}
 const int Hit=MoonfallTalentWeb::HitNode(Layout,TalentWebBranch,X,Y);
 if (Hit>=0) {
  TalentWebSelected=Hit;
  bTalentRespecArmed=false;
 }
}

void AMoonfallHeroPawn::TalentNextBranch() { TalentChangeBranch(1); }
void AMoonfallHeroPawn::TalentPreviousBranch() { TalentChangeBranch(-1); }
void AMoonfallHeroPawn::TalentCloseWeb() { if(GetMasterMenuFocusPage()!=INDEX_NONE){ClearMasterMenuFocus();return;} if (bTalentWebOpen) ToggleTalentWeb(); }

int32 AMoonfallHeroPawn::GetAvailableTalentPoints() const {
 MoonfallTalents::Snapshot Snapshot;
 return MoonfallTalents::Evaluate(Level, TalentRanks, Snapshot) == MoonfallTalents::Result::Ok
     ? Snapshot.Available : 0;
}

int32 AMoonfallHeroPawn::GetTalentRank(int32 NodeIndex) const {
 if (NodeIndex < 0 || NodeIndex >= MoonfallTalents::NodeCount) return 0;
 return TalentRanks[NodeIndex];
}

bool AMoonfallHeroPawn::CommitTalentAllocation(const MoonfallTalents::Ranks& Candidate) {
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (bTalentAllocationInProgress) return false;
 TGuardValue<bool> TalentGuard(bTalentAllocationInProgress, true);
 if (!GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || bEquipmentCraftInProgress || bEquipBestInProgress) return false;
 if (!bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bPersistentSaveWritesBlocked || Health <= 0.f) return false;
 MoonfallTalents::Snapshot Before, After;
 if (MoonfallTalents::Evaluate(Level, TalentRanks, Before) != MoonfallTalents::Result::Ok
     || MoonfallTalents::Evaluate(Level, Candidate, After) != MoonfallTalents::Result::Ok)
  return false;
 const MoonfallTalents::Resources PreviousResources{
     MaxHealth, Health, MaxMana, Mana, MaxStamina, Stamina};
 MoonfallTalents::Resources UpdatedResources = PreviousResources;
 if (!MoonfallTalents::ApplyResourceDelta(UpdatedResources, Before, After)) return false;
 const MoonfallTalents::Ranks PreviousRanks = TalentRanks;
 TalentRanks = Candidate;
 MaxHealth = static_cast<float>(UpdatedResources.MaxHealth);
 Health = static_cast<float>(UpdatedResources.Health);
 MaxMana = static_cast<float>(UpdatedResources.MaxMana);
 Mana = static_cast<float>(UpdatedResources.Mana);
 MaxStamina = static_cast<float>(UpdatedResources.MaxStamina);
 Stamina = static_cast<float>(UpdatedResources.Stamina);
 // No points or resource changes survive a failed synchronous save.
 if (!SaveWorldProgress()) {
  TalentRanks = PreviousRanks;
  MaxHealth = static_cast<float>(PreviousResources.MaxHealth);
  Health = static_cast<float>(PreviousResources.Health);
  MaxMana = static_cast<float>(PreviousResources.MaxMana);
  Mana = static_cast<float>(PreviousResources.Mana);
  MaxStamina = static_cast<float>(PreviousResources.MaxStamina);
  Stamina = static_cast<float>(PreviousResources.Stamina);
  return false;
 }
 OnHealthChanged(Health, MaxHealth);
 return true;
}

bool AMoonfallHeroPawn::SpendTalentPoint(int32 NodeIndex) {
 MoonfallTalents::Ranks Candidate = TalentRanks;
 if (MoonfallTalents::Spend(Level, Candidate, NodeIndex) != MoonfallTalents::Result::Ok)
  return false;
 return CommitTalentAllocation(Candidate);
}

bool AMoonfallHeroPawn::RespecTalentPoints() {
 MoonfallTalents::Ranks Candidate = TalentRanks;
 if (MoonfallTalents::Respec(Level, Candidate) != MoonfallTalents::Result::Ok)
  return false;
 return CommitTalentAllocation(Candidate);
}

FString AMoonfallHeroPawn::GetWalletText() const {
 const MoonfallMoney::FWallet Wallet{MoonfallMoney::Valid(WalletCopper)?WalletCopper:0};
 const auto Gold=MoonfallCurrencyLayout::FormatAmount(Wallet.Gold());
 const auto Silver=MoonfallCurrencyLayout::FormatAmount(Wallet.Silver());
 const auto Copper=MoonfallCurrencyLayout::FormatAmount(Wallet.LooseCopper());
 const auto SalvageText=MoonfallCurrencyLayout::FormatAmount(Salvage);
 return FString::Printf(TEXT("%sg %ss %sc | Salvage %s"),UTF8_TO_TCHAR(Gold.c_str()),
  UTF8_TO_TCHAR(Silver.c_str()),UTF8_TO_TCHAR(Copper.c_str()),UTF8_TO_TCHAR(SalvageText.c_str()));
}

bool AMoonfallHeroPawn::AwardEnemyCoins(int32 EnemyLevel,bool bElite,bool bBoss) {
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||!bWorldProgressInitialized||bWorldProgressLoadInProgress||bPersistentSaveWritesBlocked)return false;
 MoonfallMoney::FWallet Wallet{WalletCopper};
 const int64 Reward=MoonfallMoney::BoundedRewardCredit(MoonfallMoney::EnemyReward(EnemyLevel,bElite,bBoss),WalletCopper);
 if(!Wallet.Credit(Reward))return false;
 WalletCopper=Wallet.Copper;
 return true;
}

bool AMoonfallHeroPawn::AwardSupplyEscortCoins(int32 Region,bool bRelief,bool* OutCommitted){
 if(OutCommitted)*OutCommitted=false;
 if(Region<0||Region>=MoonfallLivingSimulation::RegionCount||!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||!bWorldProgressInitialized
    ||bPersistentSaveWritesBlocked||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
    ||bMerchantSaleInProgress||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress)return false;
 const bool bPoliticalReward=MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask));
 // Each completed delivery earns ordinary pay and good alignment. The
 // larger political milestone bonus remains once per region.
 TGuardValue<bool> TransactionGuard(bMerchantSaleInProgress,true);
 const int32 Bit=1<<Region;
 const int32 BeforeMask=RegionalEscortRewardMask;
 const int32 BeforeAlignment=MoralityAlignment;
 const int64 Before=WalletCopper;
 MoonfallMoney::FWallet Wallet{Before};
 const bool bMilestone=bPoliticalReward&&!(BeforeMask&Bit);
 const bool bPaid=Wallet.Credit(MoonfallMoney::BoundedRewardCredit(MoonfallLivingSimulation::EscortCoinReward(bMilestone,bRelief),Before));
 if(bPaid){
  WalletCopper=Wallet.Copper;
  if(bMilestone)RegionalEscortRewardMask|=Bit;
 }
 MoralityAlignment=MoonfallWorldPolicy::AlignmentAfterChoice(
     BeforeAlignment,MoonfallWorldPolicy::MoralityChoice::KeepPromise,true,false);
 if(!SaveWorldProgress()){
  WalletCopper=Before;
  RegionalEscortRewardMask=BeforeMask;
  MoralityAlignment=BeforeAlignment;
  return false;
 }
 // Distinguish a committed deed at a full wallet from a rejected save.
 if(OutCommitted)*OutCommitted=true;
 return bPaid;
}

double AMoonfallHeroPawn::GetCelestialClockSeconds() const {
 const double Now=GetWorld()?GetWorld()->GetTimeSeconds():CelestialSessionAnchor;
 return MoonfallLivingSimulation::AdvanceCelestialClock(CelestialSavedPhase,CelestialSessionAnchor,Now);
}

bool AMoonfallHeroPawn::TryWaitCelestialHours(int32 Hours) {
 // Only explicit local requests in a safe grounded state advance celestial time.
 if(!MoonfallLivingSimulation::ValidCelestialWait(Hours)||!GetWorld()
    ||GetWorld()->IsPaused()||GetNetMode()!=NM_Standalone||!HasAuthority()
    ||!IsPlayerControlled()||!IsLocallyControlled()||UGameplayStatics::GetPlayerPawn(this,0)!=this
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||!bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
    ||bPersistentSaveWritesBlocked||bEquipmentCraftInProgress||bMerchantSaleInProgress
    ||bEquipBestInProgress||bTalentAllocationInProgress||bCelestialWaitInProgress
    ||bResolvingCombatAction||bInventoryOpen||bAtlasOpen||bTalentWebOpen
    ||bResidentContextOpen||FocusedResident.IsValid()||IsRecentlyInCombatForAmbientAI())return false;
 const auto* Movement=GetCharacterMovement();
 const FVector Position=GetActorLocation(),Velocity=GetVelocity();
 if(!IsValid(Movement)||!Movement->IsMovingOnGround()||Position.ContainsNaN()
    ||Velocity.ContainsNaN()||Velocity.SizeSquared()>FMath::Square(10.f)
    ||!IsNearStartingSanctuary())return false;
 const double Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<CelestialSessionAnchor
    ||!FMath::IsFinite(CelestialSessionAnchor)||CelestialSessionAnchor<0.0
    ||!MoonfallLivingSimulation::ValidCelestialSave(CelestialSavedPhase)||CelestialSavedPhase<0.0)return false;
 // One bounded-by-world-population scan per explicit request, not a tick.
 for(TActorIterator<AMoonfallEnemy> It(GetWorld());It;++It){
  const auto* Enemy=*It;
  if(!IsValid(Enemy)||Enemy->IsActorBeingDestroyed()||Enemy->Health<=0.f)continue;
  if(!FMath::IsFinite(Enemy->Health)||Enemy->GetActorLocation().ContainsNaN()
     ||FVector::DistSquared(Position,Enemy->GetActorLocation())<=FMath::Square(1200.f))return false;
 }
 TGuardValue<bool> WaitGuard(bCelestialWaitInProgress,true);
 const double PreviousPhase=CelestialSavedPhase,PreviousAnchor=CelestialSessionAnchor;
 CelestialSavedPhase=MoonfallLivingSimulation::WaitCelestialClock(GetCelestialClockSeconds(),Hours);
 CelestialSessionAnchor=Now;
 if(!SaveWorldProgress()){
  CelestialSavedPhase=PreviousPhase;
  CelestialSessionAnchor=PreviousAnchor;
  return false;
 }
 SecondsSinceLastWorldSave=0.f;
 return true;
}

void AMoonfallHeroPawn::RecordLunarChampionDefeat(const AMoonfallEnemy* Boss){
 if(!CanUseCampaignElementMastery()||!IsValid(Boss)||Boss->GetWorld()!=GetWorld()
    ||!Boss->IsConfirmedLunarChampionDefeat()||!FMath::IsFinite(Health)||Health<=0.f
    ||!MoonfallChampionLegacy::Valid(LunarChampionWonMask,LunarChampionPaidMask))return;
 // Ordinary reward saves and the next safe pulse persist the earned bit.
 LunarChampionWonMask|=MoonfallChampionLegacy::Bit(Boss->LunarChampionRegion);
}
bool AMoonfallHeroPawn::TryDeliverLunarChampionReward(){
 if(!CanUseCampaignElementMastery()||!FMath::IsFinite(Health)||Health<=0.f
    ||bRespawnInProgress||bWorldProgressSaveInProgress||bMerchantSaleInProgress
    ||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress
    ||bResolvingCombatAction||GetWorld()->IsPaused()||IsRecentlyInCombatForAmbientAI()
    ||!HasAlignedInventoryInstances())return false;
 const int Region=MoonfallChampionLegacy::Pending(LunarChampionWonMask,LunarChampionPaidMask);
 if(Region<0)return false;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.f||Now<NextLunarChampionRewardAt)return false;
 const int Code=MoonfallChampionLegacy::Reward(Region,MoonfallEquipmentLayout::ActiveSlotCount);
 if(!Code||!HasBagRoom()||InventoryItemCodes.Num()>=10000||
    NextInventoryInstanceId<=0||NextInventoryInstanceId>=MAX_int64)return false;
 // Full bags do not consume the retry window. Throttle actual transaction failures.
 NextLunarChampionRewardAt=Now+60.f;
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 const int64 OldNext=NextInventoryInstanceId;
 const int OldPaid=LunarChampionPaidMask;
 const int64 Id=AllocateInventoryInstanceId();
 if(Id<=0){NextInventoryInstanceId=OldNext;return false;}
 const int Added=InventoryItemCodes.Add(Code);
 BagInstanceIds.Add(Id);
 LunarChampionPaidMask|=MoonfallChampionLegacy::Bit(Region);
 MarkEquipmentInventoryDirty();
 if(!SaveWorldProgress()){
  LunarChampionPaidMask=OldPaid;
  InventoryItemCodes.RemoveAt(Added);BagInstanceIds.RemoveAt(Added);
  NextInventoryInstanceId=OldNext;MarkEquipmentInventoryDirty();return false;
 }
 // The next safe world pulse may deliver the next distinct pending reward.
 NextLunarChampionRewardAt=Now;
 ReconcileCraftedInventorySelection();
 JourneyMenuFeedback=FString::Printf(TEXT("Awakened %s | Legendary reward"),UTF8_TO_TCHAR(MoonfallChampionLegacy::RelicName(Region)));
 return true;
}
bool AMoonfallHeroPawn::TryAttuneLunarSanctuary(AMoonfallCheckpointShrine* Shrine){
 if(!CanUseCampaignElementMastery()||GetWorld()->IsPaused()||!FMath::IsFinite(Health)||Health<=0.f
    ||!IsValid(Shrine)||!Shrine->HasAuthority()||Shrine->IsActorBeingDestroyed()||Shrine->GetWorld()!=GetWorld()
    ||!HasDiscoveredShrine(Shrine->ShrineId)||bRespawnInProgress||bWorldProgressSaveInProgress
    ||bMerchantSaleInProgress||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress
    ||bResolvingCombatAction||IsRecentlyInCombatForAmbientAI()||bInventoryOpen||bSpellBookOpen
    ||bOptionsOpen||bAtlasOpen||bTalentWebOpen||bQuestLogOpen||bResidentContextOpen)return false;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.f||Now<NextLunarAttunementAttemptAt)return false;
 const int R=MoonfallSanctuarySeal::Region(TCHAR_TO_UTF8(*Shrine->ShrineId.ToString()));
 if(!MoonfallSanctuarySeal::Solve(R,LeftSpell,LunarSanctuarySealMask,LunarChampionWonMask,LunarChampionPaidMask))return false;
 const FVector P=Shrine->GetActorLocation(),H=GetActorLocation();
 if(P.ContainsNaN()||H.ContainsNaN()||FVector::DistSquared(P,H)>FMath::Square(220.f))return false;
 FCollisionQueryParams Sight(SCENE_QUERY_STAT(MoonfallLunarSanctuary),false,this);
 Sight.AddIgnoredActor(Shrine);
 if(GetWorld()->LineTraceTestByChannel(H,P+FVector(0.f,0.f,80.f),ECC_Visibility,Sight))return false;
 const auto OldBag=RuneLedger.Bag;
 const int OldMask=LunarSanctuarySealMask;
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 const auto Rune=MoonfallSanctuarySeal::Reward(R);
 if(!RuneLedger.Bag.Grant(Rune)){
  JourneyMenuFeedback=RuneLedger.Bag.Valid()?TEXT("Rune stack full | Free space and revisit shrine"):
      TEXT("Rune inventory unavailable | Seal not consumed");
  RunePanelFeedback=JourneyMenuFeedback;
  NextLunarAttunementAttemptAt=Now+8.f;
  return false;
 }
 LunarSanctuarySealMask|=MoonfallChampionLegacy::Bit(R);
 if(!SaveWorldProgress()){
  RuneLedger.Bag=OldBag;
  LunarSanctuarySealMask=OldMask;
  NextLunarAttunementAttemptAt=Now+8.f;
  JourneyMenuFeedback=TEXT("Seal not saved | Revisit shrine to retry");
  RunePanelFeedback=JourneyMenuFeedback;
  return false;
 }
 JourneyMenuFeedback=MoonfallSanctuarySeal::MysteryComplete(LunarSanctuarySealMask,LunarChampionPaidMask)
     ?TEXT("Six seals united | Moonfall mystery revealed"):TEXT("Lunar sanctuary seal solved");
 RunePanelFeedback=FString::Printf(TEXT("Sanctuary reward: %s"),UTF8_TO_TCHAR(MoonfallRuneSockets::Catalog[static_cast<int>(Rune)].Name));
 return true;
}
bool AMoonfallHeroPawn::TryAttuneNearbyLunarSanctuary(){
 if(!CanUseCampaignElementMastery()||GetWorld()->IsPaused()||!FMath::IsFinite(Health)||Health<=0.f
    ||bInventoryOpen||bSpellBookOpen||bOptionsOpen||bAtlasOpen||bTalentWebOpen||bQuestLogOpen
    ||bResidentContextOpen||IsRecentlyInCombatForAmbientAI()||!IsValid(GetCapsuleComponent()))return false;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<0.f||Now<NextLunarAttunementAttemptAt)return false;
 // Skip overlap enumeration entirely unless the current spell can solve an earned seal.
 bool bEligible=false;
 for(int R=0;R<6&&!bEligible;++R)
  bEligible=MoonfallSanctuarySeal::Solve(R,LeftSpell,LunarSanctuarySealMask,LunarChampionWonMask,LunarChampionPaidMask);
 if(!bEligible)return false;
 TArray<AActor*> Nearby;
 GetCapsuleComponent()->GetOverlappingActors(Nearby,AMoonfallCheckpointShrine::StaticClass());
 for(AActor* Actor:Nearby){
  auto* Shrine=Cast<AMoonfallCheckpointShrine>(Actor);
  if(!IsValid(Shrine)||!TryAttuneLunarSanctuary(Shrine))continue;
  if(IsValid(this)&&!IsActorBeingDestroyed()&&IsValid(Shrine)&&!Shrine->IsActorBeingDestroyed())
   Shrine->RefreshShrineDisplay(this);
  return true;
 }
 return false;
}
bool AMoonfallHeroPawn::TryRecordLunarDiscovery() {
 if(!HasAuthority()||!IsPlayerControlled()||!GetWorld()||IsActorBeingDestroyed()
    ||!FMath::IsFinite(Health)||Health<=0.f||!bWorldProgressInitialized
    ||bPersistentSaveWritesBlocked||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
    ||bMerchantSaleInProgress||bEquipmentCraftInProgress||bEquipBestInProgress
    ||bTalentAllocationInProgress||bResolvingCombatAction||bRespawnInProgress)return false;
 const FVector Location=GetActorLocation();
 if(Location.ContainsNaN()||Location.Y>-1800.f||IsNearStartingSanctuary())return false;
 const float Now=GetWorld()->GetTimeSeconds();
 if(!FMath::IsFinite(Now)||Now<NextLunarDiscoveryAttemptAt)return false;
 const int Region=MoonfallLivingSimulation::RegionFromWorldX(Location.X);
 if(!MoonfallLivingSimulation::LunarSurgeActive(Region,MoonfallLivingSimulation::Phase(Now,360.f)))return false;
 const auto Previous=JourneyProgress;
 auto Candidate=Previous;
 if(!MoonfallJourneySave::RecordLunarDiscovery(Candidate,Region))return false;
 // Commit the regional cache, rune and discovery together. Never auto-equip.
 // Throttle failed attempts, including full bags, without consuming the cache.
 NextLunarDiscoveryAttemptAt=Now+60.f;
 if(!HasAlignedInventoryInstances()||!HasBagRoom()||InventoryItemCodes.Num()>=10000||
    NextInventoryInstanceId<=0||NextInventoryInstanceId>=MAX_int64)return false;
 const auto Cache=MoonfallLunarEquipment::ForRegion(Region,MoonfallEquipmentLayout::ActiveSlotCount);
 if(!Cache.Code)return false;
 const auto Reward=MoonfallLunarRune::ForRegion(Region);
 const auto PreviousBag=RuneLedger.Bag;
 const int64 PreviousNextId=NextInventoryInstanceId;
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 if(!RuneLedger.Bag.Grant(Reward))return false;
 const int64 Id=AllocateInventoryInstanceId();
 if(Id<=0){RuneLedger.Bag=PreviousBag;NextInventoryInstanceId=PreviousNextId;return false;}
 const int32 AddedIndex=InventoryItemCodes.Add(Cache.Code);
 BagInstanceIds.Add(Id);
 JourneyProgress=Candidate;
 MarkEquipmentInventoryDirty();
 if(!SaveWorldProgress()){
  JourneyProgress=Previous;
  RuneLedger.Bag=PreviousBag;
  InventoryItemCodes.RemoveAt(AddedIndex);
  BagInstanceIds.RemoveAt(AddedIndex);
  NextInventoryInstanceId=PreviousNextId;
  MarkEquipmentInventoryDirty();
  return false;
 }
 ReconcileCraftedInventorySelection();
 JourneyMenuFeedback=FString::Printf(TEXT("Recovered %s cache"),UTF8_TO_TCHAR(Cache.Name));
 RunePanelFeedback=FString::Printf(TEXT("Lunar discovery: %s rune"),UTF8_TO_TCHAR(MoonfallRuneSockets::Catalog[static_cast<int>(Reward)].Name));
 return true;
}

int32 AMoonfallHeroPawn::GetJourneyAvailableMask() const {
 return static_cast<int32>(MoonfallJourney::Available(JourneyProgress));
}
int32 AMoonfallHeroPawn::GetJourneyRewardCode(int32 Milestone,int32 Choice) const {
 if(Milestone<0||Milestone>=3||Choice<0||Choice>=3||
    !(GetJourneyAvailableMask()&(1<<Milestone))||Level<1||Level>100)return 0;
 // Fixed milestone tiers make offers stable across level-ups and reloads.
 const int32 Tier=5+Milestone*5;
 return MoonfallJourney::BuildChoices(Milestone,Tier,MoonfallEquipmentLayout::ActiveSlotCount)[Choice];
}
bool AMoonfallHeroPawn::ClaimJourneyReward(int32 Milestone,int32 Choice) {
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||!bWorldProgressInitialized||bPersistentSaveWritesBlocked||bWorldProgressLoadInProgress
    ||bWorldProgressSaveInProgress||bMerchantSaleInProgress||bEquipmentCraftInProgress
    ||bEquipBestInProgress||bTalentAllocationInProgress||bResolvingCombatAction
    ||!HasAlignedInventoryInstances()||!HasBagRoom()||InventoryItemCodes.Num()>=10000
    ||NextInventoryInstanceId<=0||NextInventoryInstanceId>=MAX_int64)return false;
 if(!GetJourneyRewardCode(Milestone,Choice))return false;
 const int32 Tier=5+Milestone*5;
 const MoonfallJourney::FOffer Offer{static_cast<unsigned>(Milestone),Tier,
    MoonfallJourney::BuildChoices(Milestone,Tier,MoonfallEquipmentLayout::ActiveSlotCount)};
 MoonfallJourney::FClaim Candidate{};
 if(!MoonfallJourney::PrepareReward(JourneyProgress,Offer,static_cast<unsigned>(Choice),
    MoonfallEquipmentLayout::ActiveSlotCount,true,Candidate)||!ValidMoonfallItemCode(Candidate.ItemCode))return false;
 TGuardValue<bool> Guard(bMerchantSaleInProgress,true);
 const auto PreviousJourney=JourneyProgress;
 const int64 PreviousNextId=NextInventoryInstanceId;
 const int64 Id=AllocateInventoryInstanceId();
 if(Id<=0)return false;
 const int32 AddedIndex=InventoryItemCodes.Add(Candidate.ItemCode);
 BagInstanceIds.Add(Id);
 JourneyProgress=Candidate.Progress;
 MarkEquipmentInventoryDirty();
 if(!SaveWorldProgress()){
  JourneyProgress=PreviousJourney;
  InventoryItemCodes.RemoveAt(AddedIndex);
  BagInstanceIds.RemoveAt(AddedIndex);
  NextInventoryInstanceId=PreviousNextId;
  MarkEquipmentInventoryDirty();
  return false;
 }
 ReconcileCraftedInventorySelection();
 SecondsSinceLastWorldSave=0.f;
 return true;
}

bool AMoonfallHeroPawn::SaveWorldProgress() {
 if (!HasAuthority() || bWorldProgressSaveInProgress || bEquipBestInProgress) return false;
 // A placed, AI-controlled or secondary custom pawn must never overwrite
 // the single local custom campaign slot. Initial loading stays independent
 // of possession order; only the primary standalone player may publish it.
 if (UsesCustomPlayerSaveSlot()
     && (!GetWorld() || GetNetMode()!=NM_Standalone || !HasCustomPlayerPhysique()
         || !IsLocallyControlled() || UGameplayStatics::GetPlayerPawn(this,0)!=this))
  return false;
 TGuardValue<bool> SaveGuard(bWorldProgressSaveInProgress,true);
 if (GetWorld() && IsValid(GetWorld()->GetAuthGameMode())
     && GetWorld()->GetAuthGameMode()->IsA(AMoonfallNorthPreviewGameMode::StaticClass()))
  return false;
 if (bEquipmentCraftInProgress) return false;
 // Wait until initial save restoration finishes. During respawn TeleportTo and
 // OnHealthChanged can synchronously notify Blueprint listeners, which must
 // not save half-restored inventory, quests, equipment or shrine progress.
 // Also protect existing incompatible/unreadable save slots.
 if (!bWorldProgressInitialized || bWorldProgressLoadInProgress
     || bPersistentSaveWritesBlocked || !bHasRespawnCheckpointLocation
     || RespawnCheckpointLocation.ContainsNaN()
     || RespawnCheckpointLocation.SizeSquared() >= 1.0e14f) return false;
 if (Health <= 0.f || !GetWorld() || !FMath::IsFinite(MaxHealth)) return false;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed()) return false;
 // A legacy reader may clamp old records for compatibility, but a current
 // writer must not replace a valid slot with silently truncated progression.
 if (MaxHealth<=0.f || Health>MaxHealth || Level<1 || Level>100
     || Experience<0 || Experience>1000000
     || ExperienceToNextLevel!=100+(Level-1)*55
     || Salvage<0 || Salvage>100000000 || RaceId<0 || RaceId>11
     || LeftSpell<0 || LeftSpell>100 || RightSpell<0 || RightSpell>5) return false;
 // Prevent saving a rank ledger that this exact V13 loader would reject.
 MoonfallTalents::Snapshot ValidTalentSnapshot;
 if (MoonfallTalents::Evaluate(Level, TalentRanks, ValidTalentSnapshot) != MoonfallTalents::Result::Ok) return false;
 // The save stores permanent health capacity only. Talent capacity is
 // restored from validated ranks and must never stack across reloads.
 const double BaseHealthCap = static_cast<double>(MaxHealth)
     - ValidTalentSnapshot.Flat[static_cast<int>(MoonfallTalents::Stat::Health)] - AppliedRuneHealthCapacity;
 if (!std::isfinite(BaseHealthCap) || BaseHealthCap < 1.0 || BaseHealthCap > 100000.0)
  return false;
 // Existing saves have no V12 fog grid; initialize it without erasing other data.
 if (ExploredZoneFogMasks.IsEmpty()) ExploredZoneFogMasks.Init(0, 6);
 if (ExploredZoneFogMasks.Num() != 6) return false;
 const uint64 AllowedFogBits = (1ULL << 56) - 1ULL;
 for (const int64 Mask : ExploredZoneFogMasks)
  if ((static_cast<uint64>(Mask) & ~AllowedFogBits) != 0ULL) return false;
 RevealAtlasAtWorldLocation();
 // Never create a save that this version's loader will reject on reload.
 // The source collection remains intact if its supported serialized size
 // would be exceeded; ground drops are not consumed in that case.
 if (InventoryItemCodes.Num() > 10000 || ResidentQuestStates.Num() > MoonfallQuestJournal::MaxStoredRecords
     || DiscoveredShrineIds.Num() > 64
     || (static_cast<uint32>(DiscoveredDungeonMask) & ~((1u << 30) - 1u)) != 0u
     || PendingWorldLoot.Num() > 512
     || DungeonTreasureStates.Num() > 420
     || (static_cast<uint32>(DefeatedDungeonBossMask) & ~((1u << 30) - 1u)) != 0u
     || (static_cast<uint32>(DefeatedDungeonBossMask)
         & ~static_cast<uint32>(DiscoveredDungeonMask)) != 0u) return false;
 for (int32 Index = 0; Index < DungeonTreasureStates.Num(); ++Index) {
  const int32 Code = DungeonTreasureStates[Index];
  if (Code != 0 && Code != -1 && !ValidMoonfallItemCode(Code)) return false;
  if (Code != 0 && (Index % 14 == 0 || Index % 14 == 13)) return false;
 }
 // The loader only restores known residents with accepted or completed
 // contracts. Never save quest entries it would silently discard.
 int ActiveQuestRecords=0;
 for (const auto& Entry : ResidentQuestStates) {
  if (!IsNamedMoonfallResident(Entry.Key) || (Entry.Value != 1 && Entry.Value != 2))
   return false;
  if (Entry.Value==1 && ++ActiveQuestRecords>MoonfallQuestJournal::MaxActive) return false;
 }
 // Reputation and bond maps must round-trip without silently dropping keys
 // or clamping values on the next load.
 static const FName SaveFactionIds[] = {FName(TEXT("Wanderers")),
  FName(TEXT("VerdantCircle")), FName(TEXT("StoneHearth")),
  FName(TEXT("MoonCoven")), FName(TEXT("AshenClans"))};
 for (const auto& Entry : FactionReputation)
  if (!SaveFactionIds[0].IsNone() &&
      !((Entry.Key == SaveFactionIds[0]) || (Entry.Key == SaveFactionIds[1])
       || (Entry.Key == SaveFactionIds[2]) || (Entry.Key == SaveFactionIds[3])
       || (Entry.Key == SaveFactionIds[4])) || Entry.Value < -100 || Entry.Value > 100)
   return false;
 for (const auto& Entry : ResidentBonds) {
  if (!IsNamedMoonfallResident(Entry.Key) || Entry.Value < -100 || Entry.Value > 100) return false;
 }
 if(!MoonfallWorldPolicy::ValidCompanionParty(!CompanionParty.ResidentId.IsNone(),CompanionParty.Stance,
     CompanionParty.Health,CompanionParty.AbilityReadyUtc)
     ||(!CompanionParty.ResidentId.IsNone()&&!IsNamedMoonfallResident(CompanionParty.ResidentId)))return false;
 if(CompanionGear.Num()>MoonfallQuestJournal::ResidentCount)return false;
 for(const auto& Entry:CompanionGear){
  if(!IsNamedMoonfallResident(Entry.Key))return false;
  for(int32 Slot=0;Slot<3;++Slot){const int32 Code=Entry.Value.Get(Slot);
   if(Code!=0&&!MoonfallGearAdvisor::Valid(Code,Slot))return false;
  }
 }
 if(CompanionProfiles.Num()>MoonfallQuestJournal::ResidentCount)return false;
 for(const auto& Entry:CompanionProfiles)
  if(!IsNamedMoonfallResident(Entry.Key)||Entry.Value<=0||
      !MoonfallWorldPolicy::ValidCompanionProfile(static_cast<uint32>(Entry.Value)))return false;
 TSet<FGuid> UniqueWorldDrops;
 for (const FMoonfallWorldLootRecord& Record : PendingWorldLoot) {
  if (!Record.DropId.IsValid() || UniqueWorldDrops.Contains(Record.DropId)
      || !ValidMoonfallItemCode(Record.ItemCode) || Record.LevelId.IsNone()
      || Record.Location.ContainsNaN() || Record.Location.SizeSquared() >= 1.0e14f) return false;
  UniqueWorldDrops.Add(Record.DropId);
 }
 for (const int32 Code : InventoryItemCodes)
  if (!ValidMoonfallItemCode(Code)) return false;
 // Keep the equipped references consistent with the bag; otherwise the loader
 // would silently clear an equipped slot on the next launch.
 MoonfallEquipmentLayout::FFullLoadout WornCodes{};
 for (int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot)
  WornCodes[Slot]=GetRawEquipmentSlotCode(Slot);
 // Reject inactive or unowned references across the entire 24-slot storage.
 // Keep the V17 writer until the remaining native systems are activated.
 constexpr int32 SaveSlotCount=MoonfallEquipmentLayout::ActiveSlotCount;
 constexpr int32 EquipmentSaveVersion=SaveSlotCount==MoonfallEquipmentLayout::FullSlotCount?19:
     SaveSlotCount==MoonfallEquipmentLayout::SixteenSlotCount?18:17;
 static_assert(SaveSlotCount==MoonfallEquipmentLayout::SlotCount ||
     SaveSlotCount==MoonfallEquipmentLayout::SixteenSlotCount ||
     SaveSlotCount==MoonfallEquipmentLayout::FullSlotCount,"Unsupported persistent equipment layout");
 // Only the explicitly isolated editor preview may write V19 equipment.
 static_assert(EquipmentSaveVersion==17||(WITH_EDITOR&&MoonfallEquipmentLayout::bV19EditorPreview&&EquipmentSaveVersion==19),"Expanded equipment requires isolated editor preview");
 static_assert(!MoonfallEquipmentLayout::bV19EditorPreview||WITH_EDITOR,"V19 must never run in a packaged build");
 if (!MoonfallEquipmentLayout::IsFullLoadoutOwned(WornCodes,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes)) return false;
 MoonfallEquipmentLayout::FFullLoadout CheckedWorn{};
 if (!MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(
     WornCodes.data(),MoonfallEquipmentLayout::LegacySlotCount,
     WornCodes.data(),SaveSlotCount,EquipmentSaveVersion,InventoryItemCodes,CheckedWorn)) return false;
 // A V7 save must be readable by our own loader. Reject duplicate, empty,
 // or inconsistent shrine IDs rather than overwriting the last valid slot
 // with a ledger that LoadWorldProgress() would reject on the next launch.
 TSet<FName> UniqueShrines;
 for (const FName Id : DiscoveredShrineIds) {
  if (Id.IsNone() || UniqueShrines.Contains(Id)) return false;
  UniqueShrines.Add(Id);
 }
 if ((!ActiveShrineId.IsNone() && !UniqueShrines.Contains(ActiveShrineId))
     || (ActiveShrineId.IsNone() && !UniqueShrines.IsEmpty())) return false;
 // The checkpoint is the saved shrine, not the hero's airborne position.
 // Falling or jumping must not suppress progress saves or ground-loot pickup.
 // Still reject invalid world positions, and validate the shrine above.
 if (GetActorLocation().ContainsNaN() || GetActorLocation().SizeSquared() >= 1.0e14f) return false;
 UMoonfallPersistentSave* Save = Cast<UMoonfallPersistentSave>(
     UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if (!Save) return false;
 MoonfallJourneySave::FWords JourneyWords{};
 if(!MoonfallJourneySave::Encode(JourneyProgress,JourneyWords))return false;
 if(!MoonfallChampionLegacy::Valid(LunarChampionWonMask,LunarChampionPaidMask))return false;
 Save->LunarChampionWonMask=LunarChampionWonMask;
 Save->LunarChampionPaidMask=LunarChampionPaidMask;
 if(!MoonfallSanctuarySeal::Valid(LunarSanctuarySealMask,LunarChampionPaidMask))return false;
 Save->LunarSanctuarySealMask=LunarSanctuarySealMask;
 Save->JourneyRewardVersion=MoonfallJourneySave::Version;
 for(const auto Word:JourneyWords)Save->JourneyRewardWords.Add(static_cast<int64>(Word));
 if(!MoonfallLivingSimulation::ValidCelestialSave(CelestialSavedPhase)||CelestialSavedPhase<0.0||
    !FMath::IsFinite(CelestialSessionAnchor)||CelestialSessionAnchor<0.0||
    !FMath::IsFinite(GetWorld()->GetTimeSeconds())||GetWorld()->GetTimeSeconds()<CelestialSessionAnchor)return false;
 Save->CelestialClockSeconds=GetCelestialClockSeconds();
 auto* CivicMode=(!IsMasteryCheckpointPreview()&&GetNetMode()==NM_Standalone)?
     GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
 if(IsValid(CivicMode)){
  if(UGameplayStatics::GetPlayerPawn(this,0)!=this)return false;
  const int64 Utc=FDateTime::UtcNow().ToUnixTimestamp();
  if(!MoonfallLivingSimulation::ValidCivicUtc(Utc)||!CivicMode->CaptureCivicGrowth(Save->CivicGrowthRecords,Save->CivicFamilyHomes,Save->CivicFamilyChildren,Save->CivicFamilyLineages,Save->CivicFamilyProperty))return false;
  Save->CivicGrowthVersion=6;Save->CivicGrowthSavedUtc=Utc;
 }
 // Never overwrite the shrine checkpoint with the hero's current position.
 Save->CheckpointLocation = RespawnCheckpointLocation;
 Save->ActiveShrineId = ActiveShrineId;
 Save->DiscoveredShrineIds = DiscoveredShrineIds;
 Save->ExploredZoneFogMasks = ExploredZoneFogMasks;
 Save->DiscoveredDungeonMask = DiscoveredDungeonMask;
 Save->DefeatedDungeonBossMask = DefeatedDungeonBossMask;
 Save->DungeonTreasureStates = DungeonTreasureStates;
 Save->PendingWorldLoot = PendingWorldLoot;
 Save->RaceId = FMath::Clamp(RaceId, 0, 11);
 if(MoralityAlignment!=MoonfallWorldPolicy::ClampAlignment(MoralityAlignment))return false;
 if(ResolvedMoralityChoices.Num()>1024)return false;
 for(const auto& Pair:ResolvedMoralityChoices)
  if(Pair.Key.IsNone()||Pair.Key.ToString().Len()>96||Pair.Value<0||Pair.Value>9)return false;
 if(!MoonfallChronicle::ValidEnding(RecordedChronicleEnding,static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask)))return false;
 Save->RecordedChronicleEnding=RecordedChronicleEnding;
 if(RegionalTreasuryCopper.Num()!=MoonfallMoney::TreasuryRegions)return false;
 for(const int64 Balance:RegionalTreasuryCopper)
  if(!MoonfallMoney::ValidTreasury(Balance,RecordedChronicleEnding))return false;
 Save->RegionalTreasuryCopper=RegionalTreasuryCopper;
 if(RegionalDevelopmentRanks.Num()!=MoonfallMoney::TreasuryRegions)return false;
 for(const int32 Rank:RegionalDevelopmentRanks)
  if(!MoonfallMoney::ValidDevelopment(Rank,RecordedChronicleEnding))return false;
 Save->RegionalDevelopmentRanks=RegionalDevelopmentRanks;
 if(!MoonfallLivingSimulation::ValidTreatyMask(RegionalTreatyMask,RecordedChronicleEnding))return false;
 Save->RegionalTreatyMask=RegionalTreatyMask;
 if(RegionalEscortRewardMask<0||RegionalEscortRewardMask>63||(RegionalEscortRewardMask!=0&&RecordedChronicleEnding==0))return false;
 Save->RegionalEscortRewardMask=RegionalEscortRewardMask;
 Save->MoralityAlignment=MoralityAlignment;
 Save->ResolvedMoralityChoices=ResolvedMoralityChoices;
 Save->FactionReputation = FactionReputation;
 Save->ResidentBonds = ResidentBonds;
 if(!IsMasteryCheckpointPreview()){
  if(ResidentVoiceSavedTopics.Num()>int32(MoonfallVoiceDialogue::RecallCapacity))return false;
  for(const auto& Pair:ResidentVoiceSavedTopics)
   if(!IsNamedMoonfallResident(Pair.Key)||!MoonfallVoiceDialogue::ValidRecallCode(Pair.Value))return false;
  Save->ResidentVoiceSavedTopics=ResidentVoiceSavedTopics;
 }
 Save->CompanionProfiles = CompanionProfiles;
 Save->CompanionGear = CompanionGear;
 Save->CompanionParty = CompanionParty;
 Save->ResidentQuestStates = ResidentQuestStates;
 Save->bRaceChosen = bRaceChosen;
 Save->PlayerMuscle=MoonfallPhysique::Sanitize(PlayerMuscle);
 Save->PlayerConditioning=MoonfallPhysique::Sanitize(PlayerConditioning);
 Save->bPlayerRegionalPhysique=true;
 Save->PlayerUpperBody=MoonfallPhysique::Sanitize(PlayerUpperBody);
 Save->PlayerCore=MoonfallPhysique::Sanitize(PlayerCore);
 Save->PlayerLegs=MoonfallPhysique::Sanitize(PlayerLegs);
 if(!ValidCustomPlayerIdentity(CustomPlayerGivenName,CustomPlayerSurname,CustomPlayerBackground)
    ||!ValidCustomAppearanceDraft(CustomAppearanceDraft)||!ValidCustomCommittedShape(CustomCommittedShape)||!MoonfallCreatorPalette::Valid(CustomCommittedColors)||!ValidCustomPhysiqueBaseline(CustomPhysiqueBaseline)||!MoonfallCreatorHair::Valid(CustomHairChoices)||!MoonfallCreatorMarkings::Valid(CustomMarkings))return false;
 if(UsesCustomPlayerSaveSlot()){
  Save->CustomPlayerGivenName=CustomPlayerGivenName;
  Save->CustomPlayerSurname=CustomPlayerSurname;
  Save->CustomPlayerBackground=CustomPlayerBackground;
  Save->CustomAppearanceDraft=CustomAppearanceDraft;
  Save->CustomCommittedShape=CustomCommittedShape;
  Save->CustomCommittedColors=CustomCommittedColors;
  Save->CustomPhysiqueBaseline=CustomPhysiqueBaseline;
  Save->CustomHairChoices=CustomHairChoices;
  Save->CustomMarkings=CustomMarkings;
 }
 const float Cooldown = GetRacePowerCooldownRemaining();
 Save->RacePowerReadyUtc = Cooldown > 0.f
     ? FDateTime::UtcNow().ToUnixTimestamp() + FMath::CeilToInt64(FMath::Min(Cooldown, 45.f)) : 0;
 const float AscensionWait=GetAscensionCooldownRemaining();
 Save->AscensionReadyUtc=AscensionWait>0.f?FDateTime::UtcNow().ToUnixTimestamp()+FMath::CeilToInt64(AscensionWait):0;
 Save->Level = FMath::Clamp(Level, 1, 100);
 Save->TalentRanks.Reserve(MoonfallTalents::NodeCount);
 for (const int32 Rank : TalentRanks) Save->TalentRanks.Add(Rank);
 Save->Experience = FMath::Clamp(Experience, 0, 1000000);
 if(!MoonfallMoney::Valid(WalletCopper))return false;
 Save->WalletCopper=WalletCopper;
 if(MerchantRestockUtc.Num()!=MoonfallMoney::StockGroups)return false;
 for(const int64 Deadline:MerchantRestockUtc)if(!MoonfallMoney::ValidRestock(Deadline))return false;
 Save->MerchantRestockUtc=MerchantRestockUtc;
 if(MerchantBuybackRecords.Num()>MoonfallQuestJournal::ResidentCount)return false;
 for(const auto& Pair:MerchantBuybackRecords){
  if(!IsNamedMoonfallResident(Pair.Key)||Pair.Value.Count<1||Pair.Value.Count>MoonfallMoney::FBuybackHistory::Capacity)return false;
  FMoonfallBuybackRecord Record;
  for(int32 I=0;I<Pair.Value.Count;++I){
   const auto Entry=Pair.Value.Get(I);
   const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Entry.Code);
   if(!ValidMoonfallItemCode(Entry.Code)||!MoonfallMoney::ValidHistoricalSale(Entry.PriceVersion,Item.Tier,Item.Rarity,Item.Trait,Entry.Price))return false;
   FMoonfallBuybackEntry SavedEntry;SavedEntry.Code=Entry.Code;SavedEntry.Price=Entry.Price;SavedEntry.PriceVersion=Entry.PriceVersion;
   Record.Entries.Add(SavedEntry);
  }
  Save->MerchantBuybackRecords.Add(Pair.Key,MoveTemp(Record));
 }
 Save->Salvage = FMath::Clamp(Salvage, 0, 100000000);
 Save->MaxHealth = static_cast<float>(BaseHealthCap);
 // Retain inventory and the worn IDs so replacing gear never wipes old loot.
 if(!MoonfallMoney::ValidBagCapacity(BagCapacity))return false;
 if(VaultItemCodes.Num()>MoonfallMoney::VaultMax)return false;
 for(const int32 Code:VaultItemCodes)if(!ValidMoonfallItemCode(Code))return false;
 Save->VaultItemCodes=VaultItemCodes;
 Save->BagCapacity=BagCapacity;
 if(!ValidateInventoryInstances(BagInstanceIds,VaultInstanceIds,InventoryItemCodes.Num(),VaultItemCodes.Num(),NextInventoryInstanceId))return false;
 auto RuneSnapshot=RuneLedger;
 RuneSnapshot.NextId=static_cast<uint64_t>(NextInventoryInstanceId);
 std::vector<uint64_t> RuneWords;
 if(!Jewelcrafting.Valid()||!ValidateRuneOwnership(RuneSnapshot,InventoryItemCodes,BagInstanceIds,VaultItemCodes,VaultInstanceIds,NextInventoryInstanceId)
    ||!MoonfallRuneSockets::EncodeLedger(RuneSnapshot,RuneWords))return false;
 Save->RuneLedgerVersion=1;
 Save->JewelcraftingCompleted=Jewelcrafting.Crafts;
 for(auto Word:RuneWords){
  if(Word>static_cast<uint64_t>(MAX_int64))return false;
  Save->RuneLedgerWords.Add(static_cast<int64>(Word));
 }
 Save->InventoryIdentityVersion=1;
 Save->NextInventoryInstanceId=NextInventoryInstanceId;
 Save->BagInstanceIds=BagInstanceIds;
 Save->VaultInstanceIds=VaultInstanceIds;
 Save->InventoryItemCodes = InventoryItemCodes;
 Save->EquippedWeaponCode = EquippedWeaponCode;
 Save->EquippedArmorCode = EquippedArmorCode;
 Save->EquippedAccessoryCode = EquippedAccessoryCode;
 // Canonical versioned equipment record; legacy mirrors remain intact for migration.
 Save->Version=EquipmentSaveVersion;
 Save->EquippedSlotCodes.Init(0,SaveSlotCount);
 for(int32 Slot=0;Slot<SaveSlotCount;++Slot)
  Save->EquippedSlotCodes[Slot]=CheckedWorn[Slot];
 Save->WornRuneInstanceIds.Init(0,SaveSlotCount);
 for(int32 Slot=0;Slot<SaveSlotCount;++Slot){
  const int64 Id=WornRuneInstanceIds[Slot];
  if(Id<=0)continue;
  const int32 I=BagInstanceIds.Find(Id);
  if(!InventoryItemCodes.IsValidIndex(I)||InventoryItemCodes[I]!=CheckedWorn[Slot])return false;
  Save->WornRuneInstanceIds[Slot]=Id;
 }
 Save->LeftSpell = LeftSpell;
 Save->RightSpell = RightSpell;
 if(IsMasteryCheckpointPreview()){
  const auto* Mode=MasteryPreviewMode(GetWorld());
  if(!Mode||!IsPlayerControlled()||!IsLocallyControlled()
     ||UGameplayStatics::GetPlayerPawn(this,0)!=this
     ||!MoonfallMasterySave::Write(Mode->MasterySessionLedger,*Save))return false;
 }else{
  if(!CanUseCampaignElementMastery()||!MoonfallMasterySave::WriteCampaign(CampaignElementMastery,*Save)
     ||!MoonfallFirstlightTutorial::SageDiscoveryValid(SageDiscoveryBits))return false;
  Save->SageDiscoveryBits=static_cast<int32>(SageDiscoveryBits);
  if(!MoonfallFirstlightTutorial::SageEncounterValid(SageEncounterBits))return false;
  Save->SageEncounterBits=static_cast<int64>(SageEncounterBits);
  if(!MoonfallDivineAbilities::ValidDefeatHistory(DivineDefeatHistory))return false;
  Save->DivineDefeatHistory=DivineDefeatHistory;
  if(!DivineFamilyRecords.IsEmpty()&&DivineFamilyRecords.Num()!=6)return false;
  for(int32 Record:DivineFamilyRecords)if(!MoonfallCouncil::ValidFamilyRecord(Record))return false;
  Save->DivineFamilyRecords=DivineFamilyRecords;
  if(!DivineFamilyMemories.IsEmpty()&&(DivineFamilyMemories.Num()!=6||DivineFamilyRecords.Num()!=6))return false;
  for(int32 Memory:DivineFamilyMemories)if(!MoonfallCouncil::ValidFamilyMemory(Memory))return false;
  Save->DivineFamilyMemories=DivineFamilyMemories;
  if(!MoonfallCouncil::ValidTestimonyMask(DivineTestimonyMask))return false;
  Save->DivineTestimonyMask=DivineTestimonyMask;
  if(!MoonfallCouncil::ValidCouncilCursor(DivineCouncilCursor))return false;
  Save->DivineCouncilCursor=DivineCouncilCursor;
  const auto SavedTechnique=[this](int Id,int School){
   return MoonfallSpellBook::TechniqueSchool(Id)==School&&HasSageTechnique(Id)?Id:0;
  };
  Save->LeftSageTechnique=SavedTechnique(SageTechniques[0],LeftSpell);
  Save->RightSageTechnique=SavedTechnique(SageTechniques[1],RightSpell);
 }
 const bool bSaved=UGameplayStatics::SaveGameToSlot(Save, MoonfallWorldSlot(), 0);
 if(bSaved)SecondsSinceLastWorldSave=0.f;
 if(bSaved&&IsValid(CivicMode))CivicMode->MarkCivicGrowthInitialized();
 return bSaved;
}
bool AMoonfallHeroPawn::LoadWorldProgress() {
 if (!HasAuthority() || bWorldProgressSaveInProgress || bResolvingCombatAction) return false;
 if (GetWorld() && IsValid(GetWorld()->GetAuthGameMode())
     && GetWorld()->GetAuthGameMode()->IsA(AMoonfallNorthPreviewGameMode::StaticClass()))
  return false;
 if (bEquipmentCraftInProgress) return false;
 if (bMerchantSaleInProgress) return false;
 // Teleport and health notifications can synchronously invoke Blueprint code.
 // Refuse nested loads while the current save is being restored.
 if (bWorldProgressLoadInProgress || bEquipBestInProgress || bTalentAllocationInProgress || !GetWorld() || IsActorBeingDestroyed()) return false;
 if (!FMath::IsFinite(GetWorld()->GetTimeSeconds()) || GetActorRotation().ContainsNaN()) return false;
 if (!UGameplayStatics::DoesSaveGameExist(MoonfallWorldSlot(), 0)) return false;
 ClearResidentVoiceRecall();
 const UMoonfallPersistentSave* Save = Cast<UMoonfallPersistentSave>(
     UGameplayStatics::LoadGameFromSlot(MoonfallWorldSlot(), 0));
 // Refuse newer layouts even when their extra slots happen to be empty;
 // otherwise an older runtime could silently downgrade the save on autosave.
 constexpr int32 MaxEquipmentSaveVersion=MoonfallEquipmentLayout::ActiveSlotCount==MoonfallEquipmentLayout::FullSlotCount?19:
     MoonfallEquipmentLayout::ActiveSlotCount==MoonfallEquipmentLayout::SixteenSlotCount?18:17;
 if (!Save || Save->Version < 1 || Save->Version > MaxEquipmentSaveVersion || !MoonfallMoney::Valid(Save->WalletCopper)) {
  // Protect newer/corrupt-but-detected saves. Calling Tick's two-minute
  // autosave must not replace progress from another Moonfall version.
  bPersistentSaveWritesBlocked = true;
  UE_LOG(LogTemp, Warning, TEXT("Moonfall save slot is unreadable or has an unsupported version; writes disabled."));
  return false;
 }
 if(!MoonfallCreatorMarkings::Valid(Save->CustomMarkings)||(!UsesCustomPlayerSaveSlot()&&!Save->CustomMarkings.IsEmpty())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallCreatorHair::Valid(Save->CustomHairChoices)||(!UsesCustomPlayerSaveSlot()&&!Save->CustomHairChoices.IsEmpty())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!ValidCustomPhysiqueBaseline(Save->CustomPhysiqueBaseline)||
    (!UsesCustomPlayerSaveSlot()&&!Save->CustomPhysiqueBaseline.IsEmpty())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallCreatorPalette::Valid(Save->CustomCommittedColors)||
    (!UsesCustomPlayerSaveSlot()&&!Save->CustomCommittedColors.IsEmpty())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!ValidCustomCommittedShape(Save->CustomCommittedShape)||
    (!UsesCustomPlayerSaveSlot()&&!Save->CustomCommittedShape.IsEmpty())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!ValidCustomAppearanceDraft(Save->CustomAppearanceDraft)||
    (!UsesCustomPlayerSaveSlot()&&!Save->CustomAppearanceDraft.IsEmpty())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!ValidCustomPlayerIdentity(Save->CustomPlayerGivenName,Save->CustomPlayerSurname,Save->CustomPlayerBackground)
    ||(!UsesCustomPlayerSaveSlot()&&(!Save->CustomPlayerGivenName.IsEmpty()||!Save->CustomPlayerSurname.IsEmpty()||Save->CustomPlayerBackground!=0))){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallChampionLegacy::Valid(Save->LunarChampionWonMask,Save->LunarChampionPaidMask)
    ||!MoonfallSanctuarySeal::Valid(Save->LunarSanctuarySealMask,Save->LunarChampionPaidMask)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 MoonfallJourney::FProgress LoadedJourney{};
 MoonfallJourneySave::FWords JourneyWords{};
 const int32 JourneyCount=Save->JourneyRewardWords.Num();
 if(JourneyCount!=0&&JourneyCount!=MoonfallJourneySave::WordCount){
  bPersistentSaveWritesBlocked=true;return false;
 }
 for(int32 I=0;I<JourneyCount;++I)JourneyWords[I]=Save->JourneyRewardWords[I];
 if(!MoonfallJourneySave::Decode(Save->JourneyRewardVersion,JourneyWords.data(),JourneyCount,LoadedJourney)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallDivineAbilities::ValidDefeatHistory(Save->DivineDefeatHistory)
    ||(IsMasteryCheckpointPreview()&&Save->DivineDefeatHistory!=0)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if((!Save->DivineFamilyRecords.IsEmpty()&&Save->DivineFamilyRecords.Num()!=6)
    ||(IsMasteryCheckpointPreview()&&!Save->DivineFamilyRecords.IsEmpty())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 for(int32 Record:Save->DivineFamilyRecords)if(!MoonfallCouncil::ValidFamilyRecord(Record)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!Save->DivineFamilyMemories.IsEmpty()&&(Save->DivineFamilyMemories.Num()!=6||Save->DivineFamilyRecords.Num()!=6||IsMasteryCheckpointPreview())){
  bPersistentSaveWritesBlocked=true;return false;
 }
 for(int32 Memory:Save->DivineFamilyMemories)if(!MoonfallCouncil::ValidFamilyMemory(Memory)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallCouncil::ValidTestimonyMask(Save->DivineTestimonyMask)||(IsMasteryCheckpointPreview()&&Save->DivineTestimonyMask!=0)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallCouncil::ValidCouncilCursor(Save->DivineCouncilCursor)||(IsMasteryCheckpointPreview()&&Save->DivineCouncilCursor!=0)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(Save->ResolvedMoralityChoices.Num()>1024){bPersistentSaveWritesBlocked=true;return false;}
 for(const auto& Pair:Save->ResolvedMoralityChoices){
  if(Pair.Key.IsNone()||Pair.Key.ToString().Len()>96||Pair.Value<0||Pair.Value>9){
   bPersistentSaveWritesBlocked=true;return false;
  }
 }
 if(Save->MoralityAlignment!=MoonfallWorldPolicy::ClampAlignment(Save->MoralityAlignment)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallLivingSimulation::ValidCelestialSave(Save->CelestialClockSeconds)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 // Validate the entire optional ledger before teleport or live-state mutation.
 if(Save->CivicGrowthVersion==0){
  if(!Save->CivicGrowthRecords.IsEmpty()||!Save->CivicFamilyHomes.IsEmpty()||!Save->CivicFamilyChildren.IsEmpty()||!Save->CivicFamilyLineages.IsEmpty()||!Save->CivicFamilyProperty.IsEmpty()||Save->CivicGrowthSavedUtc!=0){bPersistentSaveWritesBlocked=true;return false;}
 }else{
  if((Save->CivicGrowthVersion!=1&&Save->CivicGrowthVersion!=2&&Save->CivicGrowthVersion!=3&&Save->CivicGrowthVersion!=4&&Save->CivicGrowthVersion!=5&&Save->CivicGrowthVersion!=6)||IsMasteryCheckpointPreview()||GetNetMode()!=NM_Standalone
     ||!IsValid(GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>())
     ||Save->CivicGrowthRecords.Num()!=MoonfallLivingSimulation::RegionCount
     ||!MoonfallLivingSimulation::ValidCivicUtc(Save->CivicGrowthSavedUtc)){
   bPersistentSaveWritesBlocked=true;return false;
  }
  using namespace MoonfallLivingSimulation;
  FCivicNetwork CivicNetwork{};
  for(int32 Z=0;Z<RegionCount;++Z){
   const int32 Record=Save->CivicGrowthRecords[Z];
   if(!MoonfallLivingSimulation::ValidCivicRecordVersion(Record,Save->CivicGrowthVersion)){bPersistentSaveWritesBlocked=true;return false;}
   CivicNetwork.Regions[Z]=UnpackCivicGrowthVersion(Record,Save->CivicGrowthVersion);
  }
  if(Save->CivicGrowthVersion>=3){
   if(Save->CivicFamilyHomes.Num()!=CivicFamilyLimit){bPersistentSaveWritesBlocked=true;return false;}
   FCivicFamilies Families{};
   for(int32 Id=0;Id<CivicFamilyLimit;++Id)Families.Home[Id]=Save->CivicFamilyHomes[Id];
   if(Save->CivicGrowthVersion>=4){
    if(Save->CivicFamilyChildren.Num()!=CivicFamilyLimit){bPersistentSaveWritesBlocked=true;return false;}
    for(int32 Id=0;Id<CivicFamilyLimit;++Id)
     if(!RestoreCivicChildren(Families,Id,Save->CivicFamilyChildren[Id])){bPersistentSaveWritesBlocked=true;return false;}
   }else if(!Save->CivicFamilyChildren.IsEmpty()){bPersistentSaveWritesBlocked=true;return false;}
   if(Save->CivicGrowthVersion>=5){
    if(Save->CivicFamilyLineages.Num()!=CivicFamilyLimit){bPersistentSaveWritesBlocked=true;return false;}
    for(int Id=0;Id<CivicFamilyLimit;++Id)Families.Lineage[Id]=Save->CivicFamilyLineages[Id];
   }else if(!Save->CivicFamilyLineages.IsEmpty()){bPersistentSaveWritesBlocked=true;return false;}
   if(Save->CivicGrowthVersion==6){
    if(Save->CivicFamilyProperty.Num()!=CivicFamilyLimit){bPersistentSaveWritesBlocked=true;return false;}
    for(int Id=0;Id<CivicFamilyLimit;++Id)Families.Property[Id]=Save->CivicFamilyProperty[Id];
   }else if(!Save->CivicFamilyProperty.IsEmpty()){bPersistentSaveWritesBlocked=true;return false;}
   if(!ValidCivicFamilies(CivicNetwork,Families)){bPersistentSaveWritesBlocked=true;return false;}
  }else if(!Save->CivicFamilyHomes.IsEmpty()||!Save->CivicFamilyChildren.IsEmpty()||!Save->CivicFamilyLineages.IsEmpty()||!Save->CivicFamilyProperty.IsEmpty()){bPersistentSaveWritesBlocked=true;return false;}
 }
 MoonfallSkillMastery::State LoadedMastery{};
 AMoonfallUnrealGameMode* MasteryMode=nullptr;
 MoonfallSkillMastery::State LoadedCampaignMastery{};
 if(IsMasteryCheckpointPreview()){
  MasteryMode=MasteryPreviewMode(GetWorld());
  if(!MasteryMode||!MoonfallMasterySave::Read(*Save,LoadedMastery)){
   bPersistentSaveWritesBlocked=true;return false;
  }
 }else if(Save->SkillMasteryVersion!=0||!Save->SkillMasteryXP.IsEmpty()
           ||!Save->SkillMasteryOrbWords.IsEmpty()||!Save->ElementalMasteryXP.IsEmpty()){
  // Never overwrite a preview record accidentally copied into a campaign slot.
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(IsMasteryCheckpointPreview()){
  if(Save->CampaignElementalMasteryVersion!=0||!Save->CampaignElementalMasteryXP.IsEmpty()){
   bPersistentSaveWritesBlocked=true;return false;
  }
 }else if(!MoonfallMasterySave::ReadCampaign(*Save,LoadedCampaignMastery)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallFirstlightTutorial::SageDiscoveryValid(static_cast<unsigned>(Save->SageDiscoveryBits))
    ||!MoonfallFirstlightTutorial::SageEncounterValid(static_cast<std::uint64_t>(Save->SageEncounterBits))
    ||(IsMasteryCheckpointPreview()&&Save->SageEncounterBits!=0)
    ||(IsMasteryCheckpointPreview()&&Save->SageDiscoveryBits!=0)
    ||(IsMasteryCheckpointPreview()&&(Save->LeftSageTechnique!=0||Save->RightSageTechnique!=0))){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(Save->MerchantRestockUtc.Num()!=MoonfallMoney::StockGroups){bPersistentSaveWritesBlocked=true;return false;}
 for(const int64 Deadline:Save->MerchantRestockUtc){
  if(!MoonfallMoney::ValidRestock(Deadline)){bPersistentSaveWritesBlocked=true;return false;}
 }
 TMap<FName,MoonfallMoney::FBuybackHistory> LoadedBuyback;
 if(Save->MerchantBuybackRecords.Num()>MoonfallQuestJournal::ResidentCount){bPersistentSaveWritesBlocked=true;return false;}
 for(const auto& Pair:Save->MerchantBuybackRecords){
  if(!IsNamedMoonfallResident(Pair.Key)||Pair.Value.Entries.Num()<1||Pair.Value.Entries.Num()>MoonfallMoney::FBuybackHistory::Capacity){bPersistentSaveWritesBlocked=true;return false;}
  MoonfallMoney::FBuybackHistory History;
  for(int32 I=Pair.Value.Entries.Num()-1;I>=0;--I){
   const auto& Entry=Pair.Value.Entries[I];
   const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Entry.Code);
   if(!ValidMoonfallItemCode(Entry.Code)||!MoonfallMoney::ValidHistoricalSale(Entry.PriceVersion,Item.Tier,Item.Rarity,Item.Trait,Entry.Price)||!History.Push(Entry.Code,Entry.Price,Entry.PriceVersion)){
    bPersistentSaveWritesBlocked=true;return false;
   }
  }
  LoadedBuyback.Add(Pair.Key,History);
 }
 if(Save->Version>=16){
  const auto& Party=Save->CompanionParty;
  if(!MoonfallWorldPolicy::ValidCompanionParty(!Party.ResidentId.IsNone(),Party.Stance,Party.Health,Party.AbilityReadyUtc)
     ||(!Party.ResidentId.IsNone()&&!IsNamedMoonfallResident(Party.ResidentId))){
   bPersistentSaveWritesBlocked=true;return false;
  }
 }
 // V15 validates owned companion gear before loading character state.
 if(Save->Version>=15){
  if(Save->CompanionGear.Num()>MoonfallQuestJournal::ResidentCount){bPersistentSaveWritesBlocked=true;return false;}
  for(const auto& Entry:Save->CompanionGear){
   if(!IsNamedMoonfallResident(Entry.Key)){bPersistentSaveWritesBlocked=true;return false;}
   for(int32 Slot=0;Slot<3;++Slot){const int32 Code=Entry.Value.Get(Slot);
    if(Code!=0&&!MoonfallGearAdvisor::Valid(Code,Slot)){bPersistentSaveWritesBlocked=true;return false;}
   }
  }
 }
 // V14 companion profiles are validated before any gameplay mutation.
 if(Save->Version>=14){
  if(Save->CompanionProfiles.Num()>MoonfallQuestJournal::ResidentCount){bPersistentSaveWritesBlocked=true;return false;}
  for(const auto& Entry:Save->CompanionProfiles)
   if(!IsNamedMoonfallResident(Entry.Key)||Entry.Value<=0||
      !MoonfallWorldPolicy::ValidCompanionProfile(static_cast<uint32>(Entry.Value))){
    bPersistentSaveWritesBlocked=true;return false;
   }
 }
 // Validate the entire V13 ledger BEFORE any teleport or mutation. Old saves
 // intentionally start with zero unspent ranks and remain compatible.
 MoonfallTalents::Ranks LoadedTalentRanks{};
 MoonfallTalents::Snapshot LoadedTalentSnapshot;
 if (Save->Version >= 13) {
  if (Save->TalentRanks.Num() != MoonfallTalents::NodeCount) {
   bPersistentSaveWritesBlocked = true;
   UE_LOG(LogTemp, Warning, TEXT("Moonfall V13 talent ranks count invalid; original save protected."));
   return false;
  }
  for (int32 Index = 0; Index < MoonfallTalents::NodeCount; ++Index)
   LoadedTalentRanks[Index] = Save->TalentRanks[Index];
  if (MoonfallTalents::Evaluate(Save->Level, LoadedTalentRanks, LoadedTalentSnapshot)
      != MoonfallTalents::Result::Ok) {
   bPersistentSaveWritesBlocked = true;
   UE_LOG(LogTemp, Warning, TEXT("Moonfall talent allocation invalid; original save protected."));
   return false;
  }
 }
 // Fail closed on oversized legacy or V7 collections. Simply scanning the
 // first 10,000 inventory entries (or skipping a large quest-state map)
 // would silently discard the remainder on the next two-minute autosave.
 // Keep the original slot intact rather than saving truncated progress.
 if(!MoonfallMoney::ValidBagCapacity(Save->BagCapacity)||Save->VaultItemCodes.Num()>MoonfallMoney::VaultMax){bPersistentSaveWritesBlocked=true;return false;}
 for(const int32 Code:Save->VaultItemCodes)if(!ValidMoonfallItemCode(Code)){bPersistentSaveWritesBlocked=true;return false;}
 if (Save->InventoryItemCodes.Num() > 10000
     || (Save->Version >= 6 && Save->ResidentQuestStates.Num() > MoonfallQuestJournal::MaxStoredRecords)) {
  bPersistentSaveWritesBlocked = true;
  UE_LOG(LogTemp, Warning, TEXT("Moonfall saved inventory or resident quests exceed supported bounds; original save protected."));
  return false;
 }
 // Reputation and bond records must be valid before restoration; otherwise
 // the allowlist/clamping below would silently alter the next saved version.
 if (Save->Version >= 4) {
  static const FName AllowedFactionIds[] = {FName(TEXT("Wanderers")),
   FName(TEXT("VerdantCircle")), FName(TEXT("StoneHearth")),
   FName(TEXT("MoonCoven")), FName(TEXT("AshenClans"))};
  for (const auto& Entry : Save->FactionReputation) {
   bool bKnown = false;
   for (const FName Id : AllowedFactionIds) if (Entry.Key == Id) { bKnown = true; break; }
   if (!bKnown || Entry.Value < -100 || Entry.Value > 100) {
    bPersistentSaveWritesBlocked = true;
    UE_LOG(LogTemp, Warning, TEXT("Moonfall save contains invalid faction reputation; original save protected."));
    return false;
   }
  }
 }
 if (Save->Version >= 5) {
  for (const auto& Entry : Save->ResidentBonds) {
   if (!IsNamedMoonfallResident(Entry.Key) || Entry.Value < -100 || Entry.Value > 100) {
    bPersistentSaveWritesBlocked = true;
    UE_LOG(LogTemp, Warning, TEXT("Moonfall save contains invalid resident bond; original save protected."));
    return false;
   }
  }
 }
 // Protect all saved quest entries rather than filtering unsupported
 // residents or states and overwriting their original progress on autosave.
 if (Save->Version >= 6) {
  int ActiveQuestRecords=0;
  for (const auto& Entry : Save->ResidentQuestStates) {
   if (!IsNamedMoonfallResident(Entry.Key) || (Entry.Value != 1 && Entry.Value != 2)
       || (Entry.Value==1 && ++ActiveQuestRecords>MoonfallQuestJournal::MaxActive)) {
    bPersistentSaveWritesBlocked = true;
    UE_LOG(LogTemp, Warning, TEXT("Moonfall save contains invalid resident quest state; original save protected."));
    return false;
   }
  }
 }
 // Do not silently discard malformed saved gear then overwrite the original
 // slot during autosave. Leave the slot untouched for backup or repair.
 // Validate against both the saved schema and the current runtime layout.
 const auto ValidSavedItem=[Save](int32 Code){
  return MoonfallEquipmentLayout::ValidSavedInventoryItem(
      Code,Save->Version,MoonfallEquipmentLayout::ActiveSlotCount);
 };
 for (const int32 Code : Save->InventoryItemCodes) {
  if (!ValidSavedItem(Code)) {
   bPersistentSaveWritesBlocked = true;
   UE_LOG(LogTemp, Warning, TEXT("Moonfall save contains invalid equipment; original inventory protected."));
   return false;
  }
 }
 // Validate tagged identity data before mutating live inventory.
 if(Save->InventoryIdentityVersion==0){
  if(!Save->BagInstanceIds.IsEmpty()||!Save->VaultInstanceIds.IsEmpty()||Save->NextInventoryInstanceId!=1){
   bPersistentSaveWritesBlocked=true;return false;
  }
 }else if(Save->InventoryIdentityVersion!=1
     ||!ValidateInventoryInstances(Save->BagInstanceIds,Save->VaultInstanceIds,
        Save->InventoryItemCodes.Num(),Save->VaultItemCodes.Num(),Save->NextInventoryInstanceId)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 MoonfallRuneSockets::Ledger LoadedRunes;
 MoonfallRuneSockets::ForgeProgress LoadedJewelcrafting;
 if(Save->RuneLedgerVersion==0){
  if(!Save->RuneLedgerWords.IsEmpty()||Save->JewelcraftingCompleted!=0){bPersistentSaveWritesBlocked=true;return false;}
 }else{
  if(Save->RuneLedgerVersion!=1||Save->InventoryIdentityVersion!=1
     ||Save->RuneLedgerWords.Num()>static_cast<int32>(MoonfallRuneSockets::MaxSaveWords)){
   bPersistentSaveWritesBlocked=true;return false;
  }
  std::vector<uint64_t> Words;
  Words.reserve(Save->RuneLedgerWords.Num());
  for(int64 Word:Save->RuneLedgerWords){if(Word<0){bPersistentSaveWritesBlocked=true;return false;}Words.push_back(static_cast<uint64_t>(Word));}
  LoadedJewelcrafting.Crafts=Save->JewelcraftingCompleted;
  if(!LoadedJewelcrafting.Valid()||!MoonfallRuneSockets::DecodeLedger(Words,LoadedRunes)
    ||!ValidateRuneOwnership(LoadedRunes,Save->InventoryItemCodes,Save->BagInstanceIds,Save->VaultItemCodes,Save->VaultInstanceIds,Save->NextInventoryInstanceId)){
   bPersistentSaveWritesBlocked=true;return false;
  }
 }
 // Validate worn references before restoring anything. Otherwise RestoreGear
 // would clear an unowned or wrong-slot item and a later autosave would
 // permanently overwrite the original save with the missing equipment.
 const int32 SavedWornCodes[3] = {
  Save->EquippedWeaponCode, Save->EquippedArmorCode, Save->EquippedAccessoryCode
 };
 MoonfallEquipmentLayout::FFullLoadout CheckedSavedWorn{};
 // V17 mirrors must agree with legacy slots. Invalid gear is rejected
 // before any live state changes, so autosave cannot erase it.
 if (!MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(
     SavedWornCodes,UE_ARRAY_COUNT(SavedWornCodes),
     Save->EquippedSlotCodes.GetData(),Save->EquippedSlotCodes.Num(),
     Save->Version,Save->InventoryItemCodes,CheckedSavedWorn)
     || !MoonfallEquipmentLayout::IsFullLoadoutOwned(CheckedSavedWorn,MoonfallEquipmentLayout::ActiveSlotCount,Save->InventoryItemCodes)) {
  bPersistentSaveWritesBlocked = true;
  UE_LOG(LogTemp, Warning, TEXT("Moonfall save has inconsistent or inactive equipped gear; original save protected."));
  return false;
 }
 if(!Save->WornRuneInstanceIds.IsEmpty()){
  if(Save->InventoryIdentityVersion!=1||Save->WornRuneInstanceIds.Num()!=Save->EquippedSlotCodes.Num()
     ||Save->WornRuneInstanceIds.Num()>MoonfallEquipmentLayout::ActiveSlotCount){bPersistentSaveWritesBlocked=true;return false;}
  TSet<int64> SeenWorn;
  for(int32 Slot=0;Slot<Save->WornRuneInstanceIds.Num();++Slot){
   const int64 Id=Save->WornRuneInstanceIds[Slot];
   if(Id==0)continue;
   const int32 I=Save->BagInstanceIds.Find(Id);
   int Rarity=0;MoonfallRuneSockets::Target Gear=MoonfallRuneSockets::Target::Invalid;bool Perk=false;
   if(Id<0||SeenWorn.Contains(Id)||!Save->InventoryItemCodes.IsValidIndex(I)
      ||Save->InventoryItemCodes[I]!=CheckedSavedWorn[Slot]
      ||!RuneGearMetadata(CheckedSavedWorn[Slot],Rarity,Gear,Perk)){bPersistentSaveWritesBlocked=true;return false;}
   SeenWorn.Add(Id);
  }
 }
 // Validate the V7 discovered-shrine ledger before touching live progress.
 // Old V1-V6 saves retain their legacy checkpoint until a shrine is found.
 if (Save->Version >= 7) {
  TSet<FName> UniqueShrines;
  if (Save->DiscoveredShrineIds.Num() > 64) {
   bPersistentSaveWritesBlocked = true;
   return false;
  }
  for (const FName Id : Save->DiscoveredShrineIds) {
   if (Id.IsNone() || UniqueShrines.Contains(Id)) {
    bPersistentSaveWritesBlocked = true;
    return false;
   }
   UniqueShrines.Add(Id);
  }
  if ((!Save->ActiveShrineId.IsNone() && !UniqueShrines.Contains(Save->ActiveShrineId))
      || (Save->ActiveShrineId.IsNone() && !UniqueShrines.IsEmpty())) {
   bPersistentSaveWritesBlocked = true;
   return false;
  }
 }
 // Reject unsupported dungeon bits without modifying live state or overwriting the slot.
 if (Save->Version >= 8 &&
     (static_cast<uint32>(Save->DiscoveredDungeonMask) & ~((1u << 30) - 1u)) != 0u) {
  bPersistentSaveWritesBlocked = true;
  return false;
 }
 // V10: Reject invalid/unexplored boss bits rather than silently
 // overwriting the original save through the two-minute autosave.
 if (Save->Version >= 10 &&
     ((static_cast<uint32>(Save->DefeatedDungeonBossMask) & ~((1u << 30) - 1u)) != 0u
      || (static_cast<uint32>(Save->DefeatedDungeonBossMask)
          & ~static_cast<uint32>(Save->DiscoveredDungeonMask)) != 0u)) {
  bPersistentSaveWritesBlocked = true;
  return false;
 }
 // Reconcile only validated lifetime records before touching live state.
 if(!MoonfallJourneySave::ReconcileLifetime(LoadedJourney,
      Save->Version>=8?static_cast<uint32>(Save->DiscoveredDungeonMask):0u,
      Save->Version>=10?static_cast<uint32>(Save->DefeatedDungeonBossMask):0u,
      LoadedJewelcrafting.Crafts)||
    !MoonfallJourneySave::ReconcileShrines(LoadedJourney,
      Save->Version>=7?Save->DiscoveredShrineIds.Num():0)){
  bPersistentSaveWritesBlocked=true;return false;
 }
 if(!MoonfallChronicle::ValidEnding(Save->RecordedChronicleEnding,
      Save->Version>=8?static_cast<uint32>(Save->DiscoveredDungeonMask):0u,
      Save->Version>=10?static_cast<uint32>(Save->DefeatedDungeonBossMask):0u)){
  bPersistentSaveWritesBlocked=true;
  return false;
 }
 if(Save->RegionalTreasuryCopper.Num()!=MoonfallMoney::TreasuryRegions){bPersistentSaveWritesBlocked=true;return false;}
 for(const int64 Balance:Save->RegionalTreasuryCopper)
  if(!MoonfallMoney::ValidTreasury(Balance,Save->RecordedChronicleEnding)){bPersistentSaveWritesBlocked=true;return false;}
 if(Save->RegionalDevelopmentRanks.Num()!=MoonfallMoney::TreasuryRegions){bPersistentSaveWritesBlocked=true;return false;}
 for(const int32 Rank:Save->RegionalDevelopmentRanks)
  if(!MoonfallMoney::ValidDevelopment(Rank,Save->RecordedChronicleEnding)){bPersistentSaveWritesBlocked=true;return false;}
 if(!MoonfallLivingSimulation::ValidTreatyMask(Save->RegionalTreatyMask,Save->RecordedChronicleEnding)){bPersistentSaveWritesBlocked=true;return false;}
 if(Save->RegionalEscortRewardMask<0||Save->RegionalEscortRewardMask>63
    ||(Save->RegionalEscortRewardMask!=0&&Save->RecordedChronicleEnding==0)){bPersistentSaveWritesBlocked=true;return false;}
 // Validate pending/claimed rewards before applying loaded progress.
 if (Save->Version >= 9) {
  if (Save->DungeonTreasureStates.Num() > 420) {
   bPersistentSaveWritesBlocked = true;
   return false;
  }
  for (int32 Index = 0; Index < Save->DungeonTreasureStates.Num(); ++Index) {
   const int32 Code = Save->DungeonTreasureStates[Index];
   if ((Code != 0 && Code != -1 && !ValidSavedItem(Code))
       || (Code != 0 && (Index % 14 == 0 || Index % 14 == 13))) {
    bPersistentSaveWritesBlocked = true;
    return false;
   }
  }
 }
 // V11 rejects corrupted or duplicated drops before mutating live progress.
 if (Save->Version >= 11) {
  if (Save->PendingWorldLoot.Num() > 512) { bPersistentSaveWritesBlocked = true; return false; }
  TSet<FGuid> Seen;
  for (const FMoonfallWorldLootRecord& Record : Save->PendingWorldLoot) {
   if (!Record.DropId.IsValid() || Seen.Contains(Record.DropId)
       || !ValidSavedItem(Record.ItemCode) || Record.LevelId.IsNone()
       || Record.Location.ContainsNaN() || Record.Location.SizeSquared() >= 1.0e14f) {
    bPersistentSaveWritesBlocked = true;
    return false;
   }
   Seen.Add(Record.DropId);
  }
 }
 // V12: fail closed on missing/oversized or invalid geographic exploration masks.
 // V1-V11 saves legitimately have no fog history and start with unrevealed cells.
 if (Save->Version >= 12) {
  if (Save->ExploredZoneFogMasks.Num() != 6) {
   bPersistentSaveWritesBlocked = true;
   return false;
  }
  const uint64 AllowedFogBits = (1ULL << 56) - 1ULL;
  for (const int64 Mask : Save->ExploredZoneFogMasks) {
   if ((static_cast<uint64>(Mask) & ~AllowedFogBits) != 0ULL) {
    bPersistentSaveWritesBlocked = true;
    return false;
   }
  }
 }
 // Validate projected HP/mana/stamina caps before teleporting. Current live
 // caps may already contain an older allocation when a save is reloaded;
 // subtract it first so talents cannot stack with repeated loads.
 MoonfallTalents::Snapshot PreviousTalentSnapshot;
 if (MoonfallTalents::Evaluate(Level, TalentRanks, PreviousTalentSnapshot)
     != MoonfallTalents::Result::Ok) {
  bPersistentSaveWritesBlocked = true;
  return false;
 }
 if (Save->Version >= 13 && (!FMath::IsFinite(Save->MaxHealth)
     || Save->MaxHealth < 1.f || Save->MaxHealth > 100000.f)) {
  bPersistentSaveWritesBlocked = true;
  return false;
 }
 const double SavedBaseHealth = FMath::IsFinite(Save->MaxHealth)
     ? FMath::Clamp(static_cast<double>(Save->MaxHealth),1.0,100000.0) : 100.0;
 const double LoadedHealthCap = SavedBaseHealth
     + LoadedTalentSnapshot.Flat[static_cast<int>(MoonfallTalents::Stat::Health)];
 const double LoadedManaCap = static_cast<double>(MaxMana)
     - PreviousTalentSnapshot.Flat[static_cast<int>(MoonfallTalents::Stat::Mana)]
     + LoadedTalentSnapshot.Flat[static_cast<int>(MoonfallTalents::Stat::Mana)];
 const double LoadedStaminaCap = static_cast<double>(MaxStamina)
     - PreviousTalentSnapshot.Flat[static_cast<int>(MoonfallTalents::Stat::Stamina)]
     + LoadedTalentSnapshot.Flat[static_cast<int>(MoonfallTalents::Stat::Stamina)];
 if (!std::isfinite(LoadedHealthCap) || !std::isfinite(LoadedManaCap)
     || !std::isfinite(LoadedStaminaCap) || LoadedHealthCap < 1.0
     || LoadedManaCap <= 0.0 || LoadedStaminaCap <= 0.0
     || LoadedHealthCap > 100000.0 || LoadedManaCap > 100000.0
     || LoadedStaminaCap > 100000.0) {
  bPersistentSaveWritesBlocked = true;
  UE_LOG(LogTemp, Warning, TEXT("Moonfall talent resource caps are invalid; original save protected."));
  return false;
 }
 // Validate and resolve the checkpoint before touching saved progression.
 // An unchecked SetActorLocation can embed the pawn inside solid geometry.
 const FVector SavedCheckpoint = Save->CheckpointLocation;
 if (SavedCheckpoint.ContainsNaN() || SavedCheckpoint.SizeSquared() >= 1.0e14f) {
  bPersistentSaveWritesBlocked = true;
  UE_LOG(LogTemp, Warning, TEXT("Moonfall save checkpoint is invalid; preserving original save."));
  return false;
 }
 // Teleport can synchronously cause shrine overlap callbacks; do not let
 // those callbacks save stale loot, NPC state or the previous shrine ledger.
 TGuardValue<bool> RestoreGuard(bWorldProgressLoadInProgress,true);
 ++CombatLifecycleEpoch;
 bWorldProgressLoadInProgress = true;
 // A synchronous checkpoint restore must discard intent before teleport callbacks.
 SwordBuffer.Clear();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 FVector ResolvedCheckpoint = SavedCheckpoint;
 if (!TeleportTo(SavedCheckpoint, GetActorRotation(), false, false)) {
  // Saved position may be blocked by new dungeon geometry. Recover at an
  // authored PlayerStart instead of reviving inside a wall or at death site.
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return false;
  if (!RestoreSafeSpawnLocation()) {
   bPersistentSaveWritesBlocked = true;
   UE_LOG(LogTemp, Warning, TEXT("Moonfall checkpoint and PlayerStart are blocked; writes disabled."));
   bWorldProgressLoadInProgress = false;
   return false;
  }
  // The fallback teleport is collision-checked. Remember its actual location
  // instead of persisting the blocked shrine coordinates on the next autosave.
  // Retain the discovered-shrine ledger so existing progression is not lost.
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return false;
  ResolvedCheckpoint = GetActorLocation();
  UE_LOG(LogTemp, Warning, TEXT("Moonfall checkpoint blocked; using a safe PlayerStart."));
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return false;
 if(ResolvedCheckpoint.ContainsNaN()||ResolvedCheckpoint.SizeSquared()>=1.0e14f){
  bPersistentSaveWritesBlocked=true;
  return false;
 }
 bPersistentSaveWritesBlocked = false;
 JourneyProgress=LoadedJourney;
 LunarChampionWonMask=Save->LunarChampionWonMask;
 LunarChampionPaidMask=Save->LunarChampionPaidMask;
 LunarSanctuarySealMask=Save->LunarSanctuarySealMask;
 RespawnCheckpointLocation = ResolvedCheckpoint;
 bHasRespawnCheckpointLocation = true;
 ActiveShrineId = Save->Version >= 7 ? Save->ActiveShrineId : NAME_None;
 DiscoveredShrineIds = Save->Version >= 7 ? Save->DiscoveredShrineIds : TArray<FName>();
 ExploredZoneFogMasks = Save->Version >= 12 ? Save->ExploredZoneFogMasks : TArray<int64>();
 DiscoveredDungeonMask = Save->Version >= 8 ? Save->DiscoveredDungeonMask : 0;
 DefeatedDungeonBossMask = Save->Version >= 10 ? Save->DefeatedDungeonBossMask : 0;
 RecordedChronicleEnding=Save->RecordedChronicleEnding;
 RegionalTreasuryCopper=Save->RegionalTreasuryCopper;
 RegionalDevelopmentRanks=Save->RegionalDevelopmentRanks;
 RegionalTreatyMask=Save->RegionalTreatyMask;
 RegionalEscortRewardMask=Save->RegionalEscortRewardMask;
 DungeonTreasureStates = Save->Version >= 9
   ? Save->DungeonTreasureStates : TArray<int32>();
 PendingWorldLoot = Save->Version >= 11
   ? Save->PendingWorldLoot : TArray<FMoonfallWorldLootRecord>();
 // Refresh any shrines that began play before the save was loaded.
 // This also fixes stale ACTIVE labels when death reloads an earlier save.
 // A shrine spawned later refreshes itself in its own BeginPlay.
 if (GetWorld()) {
  for (TActorIterator<AMoonfallCheckpointShrine> It(GetWorld()); It; ++It)
   if (IsValid(*It)) It->RefreshShrineDisplay(this);
 }
 ResidentQuestStates.Reset();
 if (Save->Version >= 6) {
  // Ignore unknown, malformed and oversized quest entries from disk.
  if (Save->ResidentQuestStates.Num() <= MoonfallQuestJournal::MaxStoredRecords) {
   for (const auto& Entry : Save->ResidentQuestStates)
    if (IsNamedMoonfallResident(Entry.Key) && (Entry.Value == 1 || Entry.Value == 2))
     ResidentQuestStates.Add(Entry.Key, Entry.Value);
  }
 }
 // Reconcile transient quest tracking with restored progress before notifying UI.
 // Keep valid manual choices, but never revive stale selections from another snapshot.
 const auto RestoredActiveQuests=GetActiveQuestMask();
 ManualQuestMask=ManualQuestMask&RestoredActiveQuests;
 QuestLogSelection=FMath::Clamp(QuestLogSelection,0,FMath::Max(0,MoonfallQuestJournal::Count(RestoredActiveQuests)-1));
 // Old saves begin with no personal bonds. Only named settlement residents are restored.
 // Restore solo progression, never a legacy active follower.
 CompanionParty=FMoonfallCompanionPartyRecord{};
 CompanionGear.Reset();
 if(Save->Version>=15)CompanionGear=Save->CompanionGear;
 CompanionProfiles.Reset();
 if(Save->Version>=14)CompanionProfiles=Save->CompanionProfiles;
 // Optional topic metadata is restored only at initial character load.
 // Checkpoint restoration must not resurrect a forgotten topic in this pawn.
 if(!bWorldProgressInitialized){
  ResidentVoiceSavedTopics.Reset();
  if(!IsMasteryCheckpointPreview()&&Save->ResidentVoiceSavedTopics.Num()<=int32(MoonfallVoiceDialogue::RecallCapacity)){
   for(const auto& Pair:Save->ResidentVoiceSavedTopics)
    if(IsNamedMoonfallResident(Pair.Key)&&MoonfallVoiceDialogue::ValidRecallCode(Pair.Value))
     ResidentVoiceSavedTopics.Add(Pair.Key,Pair.Value);
  }
 }
 ResidentBonds.Reset();
 if (Save->Version >= 5) {
  for (FName Key : NamedMoonfallResidentIds()) {
   if (const int32* Value = Save->ResidentBonds.Find(Key))
    ResidentBonds.Add(Key, FMath::Clamp(*Value, -100, 100));
  }
 }
 // Do not trust malformed faction records or unknown save keys.
 MoralityAlignment=Save->MoralityAlignment;
 ResolvedMoralityChoices=Save->ResolvedMoralityChoices;
 FactionReputation.Reset();
 if (Save->Version >= 4) {
  static const FName Allowed[] = {FName(TEXT("Wanderers")),
   FName(TEXT("VerdantCircle")), FName(TEXT("StoneHearth")),
   FName(TEXT("MoonCoven")), FName(TEXT("AshenClans"))};
  for (const FName Key : Allowed) {
   if (const int32* Value = Save->FactionReputation.Find(Key))
    FactionReputation.Add(Key, FMath::Clamp(*Value, -100, 100));
  }
 }
 // Old save versions remain valid. Cooldowns cannot be cleared by reloading.
 const int64 NowUtc = FDateTime::UtcNow().ToUnixTimestamp();
 const int64 Remaining = Save->Version >= 3 && Save->RacePowerReadyUtc > NowUtc
     ? FMath::Min<int64>(Save->RacePowerReadyUtc - NowUtc, 45) : 0;
 RacePowerReadyAt = GetWorld() ? GetWorld()->GetTimeSeconds() + static_cast<float>(Remaining) : 0.f;
 RacePowerActiveUntil = 0.f;
 AscensionReadyAt=GetWorld()?GetWorld()->GetTimeSeconds()+static_cast<float>(MoonfallWorldPolicy::AscensionRemainingSeconds(Save->AscensionReadyUtc,NowUtc)):0.f;
 RaceId = Save->Version >= 2 ? FMath::Clamp(Save->RaceId, 0, 11) : 0;
 bRaceChosen = Save->Version >= 2 && Save->bRaceChosen;
 const float LegacyMuscle=MoonfallPhysique::Sanitize(Save->PlayerMuscle);
 PlayerUpperBody=MoonfallPhysique::Sanitize(Save->bPlayerRegionalPhysique?Save->PlayerUpperBody:LegacyMuscle);
 PlayerCore=MoonfallPhysique::Sanitize(Save->bPlayerRegionalPhysique?Save->PlayerCore:LegacyMuscle);
 PlayerLegs=MoonfallPhysique::Sanitize(Save->bPlayerRegionalPhysique?Save->PlayerLegs:LegacyMuscle);
 PlayerMuscle=MoonfallPhysique::WholeBody(PlayerUpperBody,PlayerCore,PlayerLegs);
 PlayerConditioning=MoonfallPhysique::Sanitize(Save->PlayerConditioning);
 CustomPlayerGivenName=Save->CustomPlayerGivenName;
 CustomPlayerSurname=Save->CustomPlayerSurname;
 CustomPlayerBackground=Save->CustomPlayerBackground;
 CustomAppearanceDraft=Save->CustomAppearanceDraft;
 CustomCommittedShape=Save->CustomCommittedShape;
 CustomCommittedColors=Save->CustomCommittedColors;
 CustomPhysiqueBaseline=Save->CustomPhysiqueBaseline;
 CustomHairChoices=Save->CustomHairChoices;
 CustomMarkings=Save->CustomMarkings;
 for(float& Seconds:PlayerMovementTrainingSeconds)Seconds=0.f;
 NextPhysiqueHitAt=0.f;
 NextPhysiqueArmorRefreshAt=0.f;
 bPhysiquePresentationInitialized=false;PhysiqueVisualSeconds=0.f;
 PhysiqueArmorCache.Reset();
 LastPhysiqueVisualStep=-1;
 LastPhysiqueBody.Reset();
 LastPhysiqueAsset.Reset();
 RefreshPlayerPhysique();
 Level = FMath::Clamp(Save->Level, 1, 100);
 TalentRanks = LoadedTalentRanks;
 Experience = FMath::Clamp(Save->Experience, 0, 1000000);
 ExperienceToNextLevel = 100 + (Level - 1) * 55;
 // Restore the same level-derived spell power used by earned level-ups.
 // Do not replay XP awards or add health already recorded in the save.
 SpellPowerMultiplier = MoonfallAttributes::LevelSpellPowerMultiplier(Level);
 WalletCopper=Save->WalletCopper;
 MerchantRestockUtc=Save->MerchantRestockUtc;
 MerchantBuybackRecords=MoveTemp(LoadedBuyback);MerchantBuybackIndex=0;
 ClearMerchantConfirmation();
 Salvage = FMath::Clamp(Save->Salvage, 0, 100000000);
 MaxHealth = static_cast<float>(LoadedHealthCap);AppliedRuneHealthCapacity=0.f;
 MaxMana = static_cast<float>(LoadedManaCap);
 MaxStamina = static_cast<float>(LoadedStaminaCap);
 VaultItemCodes=Save->VaultItemCodes;
 VaultSelection=0;bResidentVaultMenu=false;bVaultWithdraw=false;
 BagCapacity=Save->BagCapacity;
 InventoryItemCodes.Reset();
 // Cap the number of inspected entries, not just accepted items: an oversized
 // corrupted save with invalid codes must not cause an unbounded load loop.
 const int32 LoadScanCount = FMath::Min(Save->InventoryItemCodes.Num(), 10000);
 InventoryItemCodes.Reserve(LoadScanCount);
 for (int32 Index = 0; Index < LoadScanCount; ++Index) {
  const int32 Code = Save->InventoryItemCodes[Index];
  if (ValidMoonfallItemCode(Code)) InventoryItemCodes.Add(Code);
 }
 if(Save->InventoryIdentityVersion==1){
  BagInstanceIds=Save->BagInstanceIds;VaultInstanceIds=Save->VaultInstanceIds;
  NextInventoryInstanceId=Save->NextInventoryInstanceId;
 }else InitializeLegacyInventoryInstances();
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot)
  WornRuneInstanceIds[Slot]=Save->WornRuneInstanceIds.IsValidIndex(Slot)?Save->WornRuneInstanceIds[Slot]:0;
 RuneLedger=std::move(LoadedRunes);Jewelcrafting=LoadedJewelcrafting;
 RuneLedger.NextId=static_cast<uint64_t>(NextInventoryInstanceId);
 // Invalidate once after rebuilding, even when the restored bag is empty.
 MarkEquipmentInventoryDirty();
 const auto RestoreGear = [this](int32 Code, int32 Slot, int32& Equipped, int32& Tier, int32& Affix) {
  if (MoonfallGearAdvisor::Valid(Code,Slot) && InventoryItemCodes.Contains(Code)) {
   Equipped = Code;
   Tier = Code % 1000;
   Affix = Code / 100000;
  } else {
   Equipped = 0;
   Tier = 0;
   Affix = 0;
  }
 };
 RestoreGear(Save->EquippedWeaponCode, 0, EquippedWeaponCode, WeaponTier, WeaponAffix);
 RestoreGear(Save->EquippedArmorCode, 1, EquippedArmorCode, ArmorTier, ArmorAffix);
 RestoreGear(Save->EquippedAccessoryCode, 2, EquippedAccessoryCode, AccessoryTier, AccessoryAffix);
 // Use only the preflight-validated record, including zero-filled V1–V16
 // migrations. Do not retain extra gear from a previous character state.
 for (int32 Slot=MoonfallEquipmentLayout::LegacySlotCount;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot)
  ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount]=CheckedSavedWorn[Slot];
 // A defeated loadout may select only gear still owned after checkpoint restore.
 // Reconcile armor capacity against the saved armor tier exactly once.
 if (MoonfallGearAdvisor::Valid(DefeatedEquipmentSelection[0], 0)
     && InventoryItemCodes.Contains(DefeatedEquipmentSelection[0]))
  RestoreGear(DefeatedEquipmentSelection[0], 0, EquippedWeaponCode, WeaponTier, WeaponAffix);
 if (DefeatedEquipmentSelection[1] && MoonfallGearAdvisor::Valid(DefeatedEquipmentSelection[1], 1)
     && InventoryItemCodes.Contains(DefeatedEquipmentSelection[1])) {
  const float NewCap = FMath::Max(1.f, MaxHealth + MoonfallAttributes::ArmorHealthDelta(ArmorTier,DefeatedEquipmentSelection[1] % 1000));
  if (FMath::IsFinite(NewCap) && NewCap <= 100000.f) {
   RestoreGear(DefeatedEquipmentSelection[1], 1, EquippedArmorCode, ArmorTier, ArmorAffix);
   MaxHealth = NewCap;
  }
 }
 if (MoonfallGearAdvisor::Valid(DefeatedEquipmentSelection[2], 2)
     && InventoryItemCodes.Contains(DefeatedEquipmentSelection[2]))
  RestoreGear(DefeatedEquipmentSelection[2], 2, EquippedAccessoryCode, AccessoryTier, AccessoryAffix);
 // Restore only owned, active expanded gear selected while defeated.
 static_assert(UE_ARRAY_COUNT(DefeatedEquipmentSelection)==MoonfallEquipmentLayout::FullSlotCount,
     "Defeated selection must match the equipment layout");
 MoonfallEquipmentLayout::FFullLoadout RecoveryWorn{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
  RecoveryWorn[Slot]=GetRawEquipmentSlotCode(Slot);
 for (int32 Slot=MoonfallEquipmentLayout::LegacySlotCount;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot) {
  const int32 Code=DefeatedEquipmentSelection[Slot];
  // Flexible ring changes while defeated remain disabled. Do not replay stale
  // ring selections against a checkpoint with different physical copy counts.
  if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount
      &&MoonfallEquipmentLayout::IsRingSlot(Slot))continue;
  if (!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
      MoonfallEquipmentLayout::EInventoryOperation::Equip)
      || !MoonfallEquipmentLayout::ValidFullItem(Code,Slot))continue;
  auto Candidate=RecoveryWorn;
  Candidate[Slot]=Code;
  if(!MoonfallEquipmentLayout::IsFullLoadoutOwned(Candidate,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes))continue;
  RecoveryWorn=Candidate;
  ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount]=Code;
 }
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
  if(DefeatedEquipmentSelection[Slot]!=0||GetRawEquipmentSlotCode(Slot)!=CheckedSavedWorn[Slot])WornRuneInstanceIds[Slot]=0;
 // Reclaim companion-owned copies only after validating and restoring the
 // original worn loadout. New instance IDs cannot steal existing rune links.
 // Prefer ordinary bag space, then vault; an over-capacity legacy bag is
 // supported and prevents new loot until the player makes room.
 bool bRecoveredLegacyGear=false;
 for(const FName& Id:NamedMoonfallResidentIds()){
  auto* Record=CompanionGear.Find(Id);
  if(!Record)continue;
  for(int32 Slot=0;Slot<3;++Slot){
   const int32 Code=Record->Get(Slot);
   if(Code==0)continue;
   const bool bBagRoom=HasBagRoom();
   const bool bVaultRoom=MoonfallMoney::VaultHasRoom(VaultItemCodes.Num());
   const bool bUseVault=!bBagRoom&&bVaultRoom;
   // Preserve unclaimed copies in the old ledger if hard limits or ID
   // exhaustion prevent recovery. A later load can retry without duplication.
   if(!bUseVault&&InventoryItemCodes.Num()>=10000)continue;
   const int64 NewId=AllocateInventoryInstanceId();
   if(NewId<=0)continue;
   if(bUseVault){VaultItemCodes.Add(Code);VaultInstanceIds.Add(NewId);}
   else{InventoryItemCodes.Add(Code);BagInstanceIds.Add(NewId);}
   Record->Set(Slot,0);
   bRecoveredLegacyGear=true;
  }
  if(Record->Weapon==0&&Record->Armor==0&&Record->Accessory==0)CompanionGear.Remove(Id);
 }
 if(bRecoveredLegacyGear){
  RuneLedger.NextId=static_cast<uint64_t>(NextInventoryInstanceId);
  MarkEquipmentInventoryDirty();
 }
 CachedRuneRevision=0;
 RefreshEquipmentTier();
 LeftSpell = FMath::Clamp(Save->LeftSpell, 0, 100);
 // Six native spell schools; a stale or externally edited save must never
 // restore an unusable right-hand spell while magic is selected.
 RightSpell = FMath::Clamp(Save->RightSpell, 0, 5);
 RefreshRuneHealthCapacity();
 Health = MaxHealth;
 Mana = FMath::Max(0.f, MaxMana);
 Stamina = FMath::Max(0.f, MaxStamina);
 // Restore the clock once, only after successful initial load; death cannot rewind time.
 if(!bWorldProgressInitialized){
  CelestialSavedPhase=Save->CelestialClockSeconds>=0.0?Save->CelestialClockSeconds:0.0;
  CelestialSessionAnchor=GetWorld()->GetTimeSeconds();
 }
 // Publish mastery only after the ordinary load transaction succeeds.
 // Respawn must not replace newer in-memory progress with the disk snapshot.
 if(IsValid(MasteryMode)&&!MasteryMode->IsActorBeingDestroyed()&&!MasteryMode->bMasteryLedgerRestored){
  MasteryMode->MasterySessionLedger=LoadedMastery;
  MasteryMode->bMasteryLedgerRestored=true;
 }
 // Preserve unsaved mastery earned since the last checkpoint during respawn.
 if(!IsMasteryCheckpointPreview()){
  // Preserve discoveries made since the last autosave when respawning.
  if(!bWorldProgressInitialized)SageDiscoveryBits=static_cast<unsigned>(Save->SageDiscoveryBits);
  else SageDiscoveryBits|=static_cast<unsigned>(Save->SageDiscoveryBits);
  if(!bWorldProgressInitialized)SageEncounterBits=static_cast<std::uint64_t>(Save->SageEncounterBits);
  else SageEncounterBits|=static_cast<std::uint64_t>(Save->SageEncounterBits);
  if(!bWorldProgressInitialized)DivineDefeatHistory=Save->DivineDefeatHistory;
  else DivineDefeatHistory|=Save->DivineDefeatHistory;
  // Keep the newest in-memory family state on respawn, not a stale autosave.
  if(!bWorldProgressInitialized){DivineFamilyRecords=Save->DivineFamilyRecords;DivineFamilyMemories=Save->DivineFamilyMemories;DivineTestimonyMask=Save->DivineTestimonyMask;DivineCouncilCursor=Save->DivineCouncilCursor;}
  else DivineTestimonyMask|=Save->DivineTestimonyMask;
  if(!bWorldProgressInitialized)CampaignElementMastery=LoadedCampaignMastery;
  else for(int I=0;I<6;++I)
   CampaignElementMastery.ElementXP[I]=FMath::Max(CampaignElementMastery.ElementXP[I],LoadedCampaignMastery.ElementXP[I]);
 }
 // Validate against the published campaign ledger directly: the normal getter
 // deliberately rejects reads during the active load transaction.
 SageTechniques[0]=0;SageTechniques[1]=0;
 if(!IsMasteryCheckpointPreview()){
  const auto RestoreTechnique=[this](int Id,int School){
   const int Partner=MoonfallSpellBook::TechniquePartner(Id);
   return MoonfallSpellBook::RestorableSageTechnique(Id,School,
       MoonfallSkillMastery::ElementRank(CampaignElementMastery,School),
       MoonfallSkillMastery::ElementRank(CampaignElementMastery,Partner),
       GetTotalDefeatedDungeonBosses(),SageDiscoveryBits);
  };
  SageTechniques[0]=RestoreTechnique(Save->LeftSageTechnique,LeftSpell);
  SageTechniques[1]=RestoreTechnique(Save->RightSageTechnique,RightSpell);
 }
 // Location was already collision-checked before restoring inventory.
 OnHealthChanged(Health, MaxHealth);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return false;
 // Civic state is published only once, after successful initial restoration.
 // Death and manual checkpoint reload cannot replay offline growth.
 if(!bWorldProgressInitialized&&!IsMasteryCheckpointPreview()&&GetNetMode()==NM_Standalone
    &&UGameplayStatics::GetPlayerPawn(this,0)==this){
  if(auto* CivicMode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>();IsValid(CivicMode)){
   if(Save->CivicGrowthVersion!=0)
    CivicMode->RestoreCivicGrowth(Save->CivicGrowthRecords,Save->CivicFamilyHomes,Save->CivicFamilyChildren,Save->CivicFamilyLineages,Save->CivicFamilyProperty,Save->CivicGrowthVersion,Save->CivicGrowthSavedUtc,FDateTime::UtcNow().ToUnixTimestamp());
   else CivicMode->MarkCivicGrowthInitialized();
  }
 }
 bWorldProgressLoadInProgress = false;
 if(IsValid(this)&&!IsActorBeingDestroyed()&&GetWorld())ReconcileMasteryOrbOverlaps();
 return true;
}
void AMoonfallHeroPawn::RespawnAtCheckpoint() {
 if (!GetWorld() || IsActorBeingDestroyed() || bWorldProgressLoadInProgress
     || bWorldProgressSaveInProgress || bRespawnInProgress || bResolvingCombatAction
     || bEquipmentCraftInProgress || bTalentAllocationInProgress || bEquipBestInProgress
     || bMerchantSaleInProgress) return;
 if (!FMath::IsFinite(GetWorld()->GetTimeSeconds()) || GetActorRotation().ContainsNaN()) return;
 // Keep synchronous health, UI and shrine notifications from recursively respawning.
 TGuardValue<bool> RespawnGuard(bRespawnInProgress,true);
 ClearResidentVoiceRecall();
 ++CombatLifecycleEpoch;
 SwordBuffer.Clear();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 ReleaseBackpackPointer();
 DefeatElapsedSeconds = 0.f;
 // Presentation state is transient, including forced or failed respawns.
 LastEnemyImpactSoundAt=-100.f;
 LastImportantEnemyImpactSoundAt=-100.f;
 ClearActiveSpellFX();
 ImpactCameraOffset = 0.f;
 LastOffensiveImpactAt = -100.f;
 // Defensive recovery for older saves, forced respawns, and transient
 // controller states: no talent modal or pending respec survives a death.
 bTalentWebOpen = false;
 bTalentRespecArmed = false;
 if (bQuestLogOpen) {
  bAtlasOpen = false;
  bQuestLogOpen = false; bJourneyPageOpen=false; JourneyMenuSelection=0; JourneyMenuFeedback.Reset();
  QuestLogSelection = 0;
  if (APlayerController* PC=Cast<APlayerController>(Controller)) PC->bShowMouseCursor=false;
 }
 // A live character is authoritative after initialization; never rewind earned progress on death.
 // Disk restoration remains available only before initial progress has been established.
 if (bWorldProgressInitialized || !LoadWorldProgress()) {
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  if (!FMath::IsFinite(MaxHealth) || MaxHealth <= 0.f || !FMath::IsFinite(MaxMana)
      || MaxMana < 0.f || !FMath::IsFinite(MaxStamina) || MaxStamina < 0.f) return;
  // The memory-only restore must have the same write/interaction protection as
  // disk restoration, including synchronous teleport and health callbacks.
  TGuardValue<bool> FallbackRestoreGuard(bWorldProgressLoadInProgress,true);
  // Preserve live progression, including when a disk save is unavailable. Try the
  // last known in-memory shrine (if valid) before the authored level spawn.
  // All teleports use collision checks, never a forced placement.
  bool bFoundSafeRespawn = bHasRespawnCheckpointLocation
      && !RespawnCheckpointLocation.ContainsNaN()
      && RespawnCheckpointLocation.SizeSquared() < 1.0e14f
      && TeleportTo(RespawnCheckpointLocation, GetActorRotation(), false, false);
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
  if (!bFoundSafeRespawn) {
   bFoundSafeRespawn = RestoreSafeSpawnLocation();
   if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
   if (bFoundSafeRespawn) {
    const FVector FallbackLocation=GetActorLocation();
    if(FallbackLocation.ContainsNaN()||FallbackLocation.SizeSquared()>=1.0e14f)return;
    // A memory-only checkpoint can become blocked when world geometry changes.
    // Remember the collision-checked fallback, otherwise a subsequent autosave
    // could re-persist the blocked position despite a successful rescue.
    RespawnCheckpointLocation = FallbackLocation;
    bHasRespawnCheckpointLocation = true;
   }
  }
  if (!bFoundSafeRespawn) {
   // Do not resurrect at the lethal position when every spawn is blocked.
   // Keep the defeat state and retry through the normal 3-second timer.
   // An incompatible save remains write-protected.
   UE_LOG(LogTemp, Warning, TEXT("Moonfall has no collision-safe shrine, PlayerStart or initial spawn; staying defeated."));
   return;
  }
  const FVector RestoredLocation=GetActorLocation();
  if(RestoredLocation.ContainsNaN()||RestoredLocation.SizeSquared()>=1.0e14f
     || !FMath::IsFinite(MaxHealth)||MaxHealth<=0.f || !FMath::IsFinite(MaxMana)||MaxMana<0.f
     || !FMath::IsFinite(MaxStamina)||MaxStamina<0.f)return;
  Health = FMath::Max(1.f, MaxHealth);
  Mana = FMath::Max(0.f, MaxMana);
  Stamina = FMath::Max(0.f, MaxStamina);
  OnHealthChanged(Health, MaxHealth);
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 // Forced respawn can occur with any modal active, not just the defeated bag.
 // Clear transient UI directly: ToggleInventory may be blocked by another panel.
 CloseResidentContext();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||Health<=0.f)return;
 bInventoryOpen=false;bOptionsOpen=false;bAtlasOpen=false;
 CharacterExitArmedAt=-1.0;CharacterSaveStatus.Reset();
 bTalentWebOpen = false;bTalentRespecArmed=false;
 bCharacterStatsOpen=false;bCharacterRacePageOpen=false;bCharacterRepPageOpen=false;
 bCharacterProfessionsPageOpen=false;bSpellBookOpen=false;
 bQuestLogOpen = false; bJourneyPageOpen=false; JourneyMenuSelection=0; JourneyMenuFeedback.Reset();QuestLogSelection = 0;
 bCelestialWaitOpen=false;CelestialWaitStatus.Reset();
 bInventoryScrollbarDragging=false;
 ClearRingNavigationFocus();ClearRingPointerDrag();
 CloseInventorySearch();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 // Recovery ends held movement/defense and fishing input, including forced
 // checkpoint travel before the ordinary defeat cleanup has run.
 StopJumping();EndSprint();EndGuard();
 CancelFishingWithFeedback();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 if(APlayerController* PC=Cast<APlayerController>(Controller)){
  if(PC->GetPawn()==this){PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;}
 }
 ReconcileMasteryOrbOverlaps();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 const bool bReadyDefeatedWeapon = DefeatedEquipmentSelection[0] != 0
     && DefeatedEquipmentSelection[0] == EquippedWeaponCode;
 for (int32& Code : DefeatedEquipmentSelection) Code = 0;
 if (bReadyDefeatedWeapon) ReadyRightHandWeapon();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 if (!bPersistentSaveWritesBlocked) RestorePendingWorldEquipmentDrops();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;
 Oxygen = MoonfallWaterRules::MaxAir;
 WaterBreathExertion=1.f;
 WaterVerticalIntent = 0;
 DrowningExposureSeconds = 0.f;
 WaterTonicRemaining = 0.f;
 bWaterSwimming = false;
 bWaterSubmerged = false;
 WaterBreathingDepth=0.f;
 RefreshSwimPose();
 RefreshImmersionVisual(true);
 bInsideAirPocket = false;
 NearbyAirPocketCandidates.Reset();
 LastAirPocketQueryTime=-1.0;
 GuidedAirPocket.Reset();
 LastAirGuideTime=-1.0;
 // Respawn begins a fresh sword sequence; never inherit a pre-death swing,
 // combo target or cooldown from the defeated character.
 CancelExecutionPresentation();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return;
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 ParryCounterUntil = -1.f;
 PerfectDodgeWindowStartedAt = -1.f;
 PerfectDodgeWindowUntil = -1.f;
 DodgeExecutionTarget.Reset();
 DodgeExecutionUntil=-1.f;
 ParryWindowEndsAt = -1.f;
 SwordBuffer.Clear();
 MoonfallOmniattack::Reset(SwordFlow);
 LastSwingWeaponInstance=0;
 LastSwingWeaponCode=INDEX_NONE;
 LastSwingWeaponStyle=INDEX_NONE;
 CurrentSwordAngle = -1;
 SwordFlowStep = 0;
 NextMeleeAttackAt = 0.f;
 HitComboStage = 0;
 LastHitComboTarget.Reset();
 LastSuccessfulHitAt = -100.f;
 FinisherMomentumUntil = -1.f;
 RecentCompanionAssistTarget.Reset();RecentCompanionAssistHitAt=-100.f;
 if (GetCharacterMovement()) GetCharacterMovement()->StopMovementImmediately();
 if (GetWorld()) {
  const float Now = GetWorld()->GetTimeSeconds();
  if (!FMath::IsFinite(DamageImmunityUntil)) DamageImmunityUntil = Now;
  DamageImmunityUntil = FMath::Max(DamageImmunityUntil, Now + 3.f);
  NextSafeCheckpointAt = Now + 5.f;
  // Keep the elapsed autosave interval across death; the safety delay above still applies.
  // A collision-aware respawn can trigger shrine overlap while Health <= 0,
  // before the saved or fallback health restoration. That overlap is refused
  // and does not necessarily fire again once the hero is alive. Recheck once
  // after a successful respawn, never while stuck at an unsafe death site.
  for (TActorIterator<AMoonfallCheckpointShrine> It(GetWorld()); It; ++It)
   if (IsValid(*It)) It->CheckHeroAtSpawn(this);
 }
}

// One unified roster. Every ancestry shares the same world, quests and progression.
// Index order is stable across saves; never reorder IDs in a shipped build.
namespace {
struct FMoonfallRaceProfile {
 const TCHAR* Name;
 int32 Might;
 int32 Insight;
 int32 Resolve;
 float StaminaRegen;
 float ManaRegen;
};
constexpr FMoonfallRaceProfile MoonfallRaces[] = {
 {TEXT("Human"),      2, 2, 2, 0.02f, 0.02f},
 {TEXT("High Elf"),   0, 6, 0, 0.00f, 0.10f},
 {TEXT("Wood Elf"),   3, 3, 0, 0.10f, 0.02f},
 {TEXT("Dwarf"),      3, 0, 5, 0.06f, 0.00f},
 {TEXT("Halfling"),   1, 3, 2, 0.12f, 0.02f},
 {TEXT("Orc"),        6, 0, 2, 0.07f, 0.00f},
 {TEXT("Goblin"),     3, 3, 0, 0.12f, 0.02f},
 {TEXT("Troll"),      4, 0, 5, 0.03f, 0.00f},
 {TEXT("Entkin"),     1, 2, 6, 0.02f, 0.04f},
 {TEXT("Shadowborn"), 4, 4, 0, 0.05f, 0.05f},
 {TEXT("Moonborn"),   0, 5, 3, 0.00f, 0.12f},
 {TEXT("Draconid"),   5, 2, 2, 0.04f, 0.04f}
};
const FMoonfallRaceProfile& RaceProfile(int32 Id) {
 return MoonfallRaces[FMath::Clamp(Id, 0, 11)];
}
}
FString AMoonfallHeroPawn::GetSavedCharacterName(bool bFullName) const{
 // A finalized, restored custom identity is authoritative; never use actor
 // labels, account names, unsaved creator inputs or an invented stock name.
 if(!UsesCustomPlayerSaveSlot()||!bRaceChosen||CustomPlayerGivenName.IsEmpty()||
    !ValidCustomPlayerIdentity(CustomPlayerGivenName,CustomPlayerSurname,CustomPlayerBackground))return FString();
 return bFullName&&!CustomPlayerSurname.IsEmpty()?CustomPlayerGivenName+TEXT(" ")+CustomPlayerSurname:CustomPlayerGivenName;
}
bool AMoonfallHeroPawn::ValidCustomPlayerIdentity(const FString& Given,const FString& Surname,int32 Background){
 if(Background<0||Background>5)return false;
 if(Given.IsEmpty())return Surname.IsEmpty()&&Background==0;
 const auto ValidName=[](const FString& Name,bool Optional){
  if(Name.IsEmpty())return Optional;
  if(Name.Len()>32||!FChar::IsAlpha(Name[0])||!FChar::IsAlpha(Name[Name.Len()-1]))return false;
  bool PreviousSeparator=false;
  for(TCHAR Ch:Name){
   const bool Letter=FChar::IsAlpha(Ch);
   if(!Letter&&(PreviousSeparator||(Ch!=TEXT(' ')&&Ch!=TEXT('-')&&Ch!=TEXT('\''))))return false;
   PreviousSeparator=!Letter;
  }
  return true;
 };
 return ValidName(Given,false)&&ValidName(Surname,true);
}
bool AMoonfallHeroPawn::ValidCustomAppearanceDraft(const TArray<int32>& Draft){
 // Empty is the backward-compatible default. V1 has exactly 26 integers.
 if(Draft.IsEmpty())return true;
 if(Draft.Num()!=26||Draft[0]!=1||Draft[1]<0||Draft[1]>3||Draft[2]<0||Draft[2]>1)return false;
 for(int32 I=3;I<26;++I){
  const int32 Min=I>=13&&I<=17?-100:0;
  const int32 Max=I>=18&&I<=20?6:I>=24?2:100;
  if(Draft[I]<Min||Draft[I]>Max)return false;
 }
 return true;
}
namespace {
 const FName CustomShapeFace[]={FName(TEXT("MF_FaceJawWidth")),FName(TEXT("MF_FaceCheekbones")),
  FName(TEXT("MF_FaceNoseWidth")),FName(TEXT("MF_FaceEyeSize")),FName(TEXT("MF_FaceBrow")),FName(TEXT("MF_FaceLipFullness"))};
 const FName CustomShapePositive[]={FName(TEXT("MF_HeightTall")),FName(TEXT("MF_ShouldersWide")),FName(TEXT("MF_TorsoLong")),FName(TEXT("MF_LegsLong")),FName(TEXT("MF_ArmsLong"))};
 const FName CustomShapeNegative[]={FName(TEXT("MF_HeightShort")),FName(TEXT("MF_ShouldersNarrow")),FName(TEXT("MF_TorsoShort")),FName(TEXT("MF_LegsShort")),FName(TEXT("MF_ArmsShort"))};
}
FString AMoonfallHeroPawn::GetCustomCreatorAssetSummary(){
 if(!IsInGameThread()||!UsesCustomPlayerSaveSlot()||!HasCustomPlayerPhysique()||!IsLocallyControlled())
  return TEXT("Custom player body not available.");
 USkeletalMeshComponent* Body=GetMesh();
 const USkeletalMesh* Asset=Body->GetSkeletalMeshAsset();
 if(!IsValid(Asset))return TEXT("Custom player mesh not assigned.");
 int32 Face=0,Proportion=0,ColorMask=0,MarkMask=0;
 if(Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedShape")))){
  for(int32 I=0;I<6;++I)if(Asset->FindMorphTarget(CustomShapeFace[I]))++Face;
  for(int32 I=0;I<5;++I)if(Asset->FindMorphTarget(CustomShapePositive[I])&&Asset->FindMorphTarget(CustomShapeNegative[I]))++Proportion;
 }
 const bool bColors=Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedColors")));
 const bool bMarkings=Body->ComponentHasTag(FName(TEXT("Moonfall.CustomMarkings")));
 for(int32 Slot=0;Slot<Body->GetNumMaterials();++Slot){
  UMaterialInterface* Source=Body->GetMaterial(Slot);
  UMaterialInstanceDynamic* Own=CustomColorInstances.FindRef(Slot).Get();
  if(IsValid(Own)&&Source==Own)Source=CustomColorSources.FindRef(Slot).Get();
  if(!IsValid(Source)||Cast<UMaterialInstanceDynamic>(Source))continue;
  FLinearColor Default;
  if(bColors)for(int32 I=0;I<3;++I)if(Source->GetVectorParameterValue(FMaterialParameterInfo(MoonfallCreatorPalette::Parameters[I]),Default))ColorMask|=1<<I;
  if(bMarkings)MarkMask|=MoonfallCreatorMarkings::Mask(Source);
 }
 const bool bPhysique=HasPlayerPhysiqueVisuals()&&Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedPhysique")));
 using MoonfallCreatorReadiness::Count;
 return FString::Printf(TEXT("LIVE ASSET SUPPORT\nFace: %d/6 | Proportions: %d/5\nColor channels: %d/3 | Marking channels: %d/4\nHair styles: %d/8 | Facial hair styles: %d/8\nPhysique: %s"),
  Face,Proportion,Count(ColorMask,3),Count(MarkMask,4),Count(GetCustomHairMask(0)>>1,8),Count(GetCustomHairMask(1)>>1,8),
  bPhysique?TEXT("Available"):TEXT("Unavailable"));
}
bool AMoonfallHeroPawn::ValidCustomCommittedShape(const TArray<int32>& Shape){
 if(Shape.IsEmpty())return true;
 if(Shape.Num()!=11)return false;
 for(int32 I=0;I<11;++I)if(Shape[I]<(I<6?0:-100)||Shape[I]>100)return false;
 return true;
}
void AMoonfallHeroPawn::RefreshCustomPlayerShape(){
 if(!IsInGameThread()||!UsesCustomPlayerSaveSlot()||!HasCustomPlayerPhysique()||
    !IsLocallyControlled()||!ValidCustomCommittedShape(CustomCommittedShape)||CustomCommittedShape.IsEmpty())return;
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body)||!Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedShape"))))return;
 const USkeletalMesh* Asset=Body->GetSkeletalMeshAsset();
 if(!IsValid(Asset))return;
 for(int32 I=0;I<6;++I)if(Asset->FindMorphTarget(CustomShapeFace[I]))
  Body->SetMorphTarget(CustomShapeFace[I],CustomCommittedShape[I]/100.f);
 for(int32 I=0;I<5;++I)if(Asset->FindMorphTarget(CustomShapePositive[I])&&Asset->FindMorphTarget(CustomShapeNegative[I])){
  const float V=CustomCommittedShape[I+6]/100.f;
  Body->SetMorphTarget(CustomShapePositive[I],FMath::Max(0.f,V));
  Body->SetMorphTarget(CustomShapeNegative[I],FMath::Max(0.f,-V));
 }
}
bool AMoonfallHeroPawn::CommitCustomPlayerShape(const TArray<int32>& Draft){
 return StageCommitCustomPlayerShape(Draft,false);
}
bool AMoonfallHeroPawn::StageCommitCustomPlayerShape(const TArray<int32>& Draft,bool bStageOnly){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||bTalentAllocationInProgress||
    Draft.IsEmpty()||!ValidCustomAppearanceDraft(Draft))return false;
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body)||!Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedShape"))))return false;
 const USkeletalMesh* Asset=Body->GetSkeletalMeshAsset();
 if(!IsValid(Asset))return false;
 // All nonzero choices must have compatible authored targets; never silently
 // report a successful commit when a selected feature cannot be displayed.
 bool Supported=false;
 for(int32 I=0;I<6;++I){
  const bool Has=Asset->FindMorphTarget(CustomShapeFace[I])!=nullptr;
  if(Draft[7+I]!=0&&!Has)return false;
  Supported|=Has;
 }
 for(int32 I=0;I<5;++I){
  const bool Has=Asset->FindMorphTarget(CustomShapePositive[I])&&Asset->FindMorphTarget(CustomShapeNegative[I]);
  if(Draft[13+I]!=0&&!Has)return false;
  Supported|=Has;
 }
 if(!Supported)return false;
 const TArray<int32> Previous=CustomCommittedShape;
 CustomCommittedShape.Reset(11);
 for(int32 I=7;I<18;++I)CustomCommittedShape.Add(Draft[I]);
 if(bStageOnly)return true;
 if(!SaveWorldProgress()){CustomCommittedShape=Previous;return false;}
 RefreshCustomPlayerShape();RefreshCustomGarmentFit();return true;
}
namespace {
 bool EligibleCustomGarment(const USkeletalMeshComponent* Body,const USkeletalMeshComponent* Part){
  if(!IsValid(Body)||!IsValid(Part)||Part==Body||Part->GetOwner()!=Body->GetOwner()||
     !Part->ComponentHasTag(FName(TEXT("Moonfall.CustomGarmentFit")))||
     !Part->IsRegistered()||Part->GetAttachParent()!=Body||
     Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Part->GetGenerateOverlapEvents()||Part->IsSimulatingPhysics())return false;
  const USkeletalMesh* A=Body->GetSkeletalMeshAsset();const USkeletalMesh* B=Part->GetSkeletalMeshAsset();
  return IsValid(A)&&IsValid(B)&&IsValid(A->GetSkeleton())&&A->GetSkeleton()==B->GetSkeleton();
 }
 void CustomGarmentMasks(const USkeletalMeshComponent* Body,const USkeletalMeshComponent* Part,int32& Required,int32& Supported){
  Required=Supported=0;
  const USkeletalMesh* A=Body->GetSkeletalMeshAsset();const USkeletalMesh* B=Part->GetSkeletalMeshAsset();
  for(int32 I=0;I<MoonfallCreatorFit::Count;++I){
   if(!Part->ComponentHasTag(MoonfallCreatorFit::Tags[I]))continue;
   Required|=1<<I;
   if(A->FindMorphTarget(CustomShapePositive[I])&&A->FindMorphTarget(CustomShapeNegative[I])&&
      B->FindMorphTarget(CustomShapePositive[I])&&B->FindMorphTarget(CustomShapeNegative[I]))Supported|=1<<I;
  }
 }
}
void AMoonfallHeroPawn::RefreshCustomGarmentFit(){
 if(!IsInGameThread()||!UsesCustomPlayerSaveSlot()||!HasCustomPlayerPhysique()||!IsLocallyControlled()||
    !ValidCustomCommittedShape(CustomCommittedShape)||CustomCommittedShape.Num()!=11)return;
 USkeletalMeshComponent* Body=GetMesh();
 if(!Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedShape"))))return;
 TInlineComponentArray<USkeletalMeshComponent*> Parts;GetComponents(Parts);
 for(USkeletalMeshComponent* Part:Parts){
  if(!EligibleCustomGarment(Body,Part))continue;
  int32 Required=0,Supported=0;CustomGarmentMasks(Body,Part,Required,Supported);
  for(int32 I=0;I<MoonfallCreatorFit::Count;++I)if(Supported&(1<<I)){
   const FVector2D W=MoonfallCreatorFit::Weights(CustomCommittedShape[6+I]);
   Part->SetMorphTarget(CustomShapePositive[I],static_cast<float>(W.X));
   Part->SetMorphTarget(CustomShapeNegative[I],static_cast<float>(W.Y));
  }
 }
}
FString AMoonfallHeroPawn::GetCustomGarmentFitSummary() const{
 if(!IsInGameThread()||!UsesCustomPlayerSaveSlot()||!HasCustomPlayerPhysique()||!IsLocallyControlled())return FString();
 const USkeletalMeshComponent* Body=GetMesh();
 if(!Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedShape"))))return TEXT("Adaptive fit requires opted-in body.");
 int32 Ready=0,Incomplete=0;
 TInlineComponentArray<USkeletalMeshComponent*> Parts;GetComponents(Parts);
 for(const USkeletalMeshComponent* Part:Parts){
  if(!IsValid(Part)||!Part->ComponentHasTag(FName(TEXT("Moonfall.CustomGarmentFit"))))continue;
  if(!EligibleCustomGarment(Body,Part)){++Incomplete;continue;}
  int32 Required=0,Supported=0;CustomGarmentMasks(Body,Part,Required,Supported);
  if(Required&&!MoonfallCreatorFit::Missing(Required,Supported))++Ready;
  else ++Incomplete;
 }
 return FString::Printf(TEXT("Adaptive fit: %d compatible | %d incomplete"),Ready,Incomplete);
}
void AMoonfallHeroPawn::ReleaseCustomPlayerColors(){
 USkeletalMeshComponent* Body=GetMesh();
 if(IsValid(Body))for(const auto& Pair:CustomColorInstances){
  const int32 Slot=Pair.Key;
  if(Slot>=0&&Slot<Body->GetNumMaterials()&&IsValid(Pair.Value.Get())&&Body->GetMaterial(Slot)==Pair.Value.Get()){
   UMaterialInterface* Source=CustomColorSources.FindRef(Slot).Get();
   if(IsValid(Source))Body->SetMaterial(Slot,Source);
  }
 }
 CustomColorInstances.Reset();CustomColorSources.Reset();
}
void AMoonfallHeroPawn::RefreshCustomPlayerColors(){
 if(!IsInGameThread()||!UsesCustomPlayerSaveSlot()||!HasCustomPlayerPhysique()||
    !IsLocallyControlled()||!MoonfallCreatorPalette::Valid(CustomCommittedColors))return;
 USkeletalMeshComponent* Body=GetMesh();
 const bool bColors=IsValid(Body)&&Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedColors")))&&CustomCommittedColors.Num()==3;
 const bool bMarkings=IsValid(Body)&&Body->ComponentHasTag(FName(TEXT("Moonfall.CustomMarkings")))&&CustomMarkings.Num()==4&&MoonfallCreatorMarkings::Valid(CustomMarkings);
 if(!IsValid(Body)||!IsValid(Body->GetSkeletalMeshAsset())||(!bColors&&!bMarkings)){
  ReleaseCustomPlayerColors();return;
 }
 using namespace MoonfallCreatorPalette;
 for(int32 Slot=0;Slot<Body->GetNumMaterials();++Slot){
  UMaterialInterface* Current=Body->GetMaterial(Slot);
  if(!IsValid(Current))continue;
  UMaterialInterface* Source=CustomColorSources.FindRef(Slot).Get();
  UMaterialInstanceDynamic* Instance=CustomColorInstances.FindRef(Slot).Get();
  if(Current!=Instance||!IsValid(Source)){
   CustomColorSources.Remove(Slot);CustomColorInstances.Remove(Slot);
   Source=Current;Instance=nullptr;
   if(Cast<UMaterialInstanceDynamic>(Source))continue;
  }
  FLinearColor Defaults[3];int32 Mask=0;bool NeedsTint=false;
  if(bColors)for(int32 I=0;I<3;++I)if(Source->GetVectorParameterValue(FMaterialParameterInfo(Parameters[I]),Defaults[I])){
   Mask|=1<<I;NeedsTint|=CustomCommittedColors[I]!=0;
  }
  const int32 MarkMask=bMarkings?MoonfallCreatorMarkings::Mask(Source):0;
  // Explicit zero means none, even if the authored default has a marking.
  if(!NeedsTint&&!MarkMask){
   if(IsValid(Instance)&&Current==Instance)Body->SetMaterial(Slot,Source);
   CustomColorSources.Remove(Slot);CustomColorInstances.Remove(Slot);continue;
  }
  if(!Instance){
   Instance=UMaterialInstanceDynamic::Create(Source,this);
   if(!IsValid(Instance))continue;
   Body->SetMaterial(Slot,Instance);CustomColorSources.Add(Slot,Source);CustomColorInstances.Add(Slot,Instance);
  }
  for(int32 I=0;I<3;++I)if(Mask&(1<<I)){
   const int32 Choice=CustomCommittedColors[I];
   Instance->SetVectorParameterValue(Parameters[I],Choice?Colors[I][Choice-1]:Defaults[I]);
  }
  if(MarkMask)MoonfallCreatorMarkings::Apply(Instance,Source,CustomMarkings);
 }
}
bool AMoonfallHeroPawn::CommitCustomPlayerColors(const TArray<int32>& Draft){
 return StageCommitCustomPlayerColors(Draft,false);
}
bool AMoonfallHeroPawn::StageCommitCustomPlayerColors(const TArray<int32>& Draft,bool bStageOnly){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||bTalentAllocationInProgress||
    Draft.IsEmpty()||!ValidCustomAppearanceDraft(Draft))return false;
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body)||!Body->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedColors")))||
    !IsValid(Body->GetSkeletalMeshAsset()))return false;
 using namespace MoonfallCreatorPalette;
 int32 Mask=0;
 for(int32 Slot=0;Slot<Body->GetNumMaterials();++Slot){
  UMaterialInterface* Source=Body->GetMaterial(Slot);
  UMaterialInstanceDynamic* Own=CustomColorInstances.FindRef(Slot).Get();
  if(IsValid(Own)&&Source==Own)Source=CustomColorSources.FindRef(Slot).Get();
  if(!IsValid(Source)||Cast<UMaterialInstanceDynamic>(Source))continue;
  FLinearColor Default;
  for(int32 I=0;I<3;++I)if(Source->GetVectorParameterValue(FMaterialParameterInfo(Parameters[I]),Default))Mask|=1<<I;
 }
 if(!Mask)return false;
 for(int32 I=0;I<3;++I)if(Draft[18+I]!=0&&!(Mask&(1<<I)))return false;
 const TArray<int32> Previous=CustomCommittedColors;
 CustomCommittedColors={Draft[18],Draft[19],Draft[20]};
 if(bStageOnly)return true;
 if(!SaveWorldProgress()){CustomCommittedColors=Previous;return false;}
 RefreshCustomPlayerColors();return true;
}
bool AMoonfallHeroPawn::ValidCustomPhysiqueBaseline(const TArray<int32>& Values){
 if(Values.IsEmpty())return true;
 if(Values.Num()!=4)return false;
 for(int32 Value:Values)if(Value<0||Value>100)return false;
 return true;
}
bool AMoonfallHeroPawn::CommitCustomPhysiqueBaseline(const TArray<int32>& Draft){
 return StageCommitCustomPhysiqueBaseline(Draft,false);
}
bool AMoonfallHeroPawn::StageCommitCustomPhysiqueBaseline(const TArray<int32>& Draft,bool bStageOnly){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||bTalentAllocationInProgress||
    Draft.IsEmpty()||!ValidCustomAppearanceDraft(Draft)||!HasPlayerPhysiqueVisuals()||
    !GetMesh()->ComponentHasTag(FName(TEXT("Moonfall.CustomCommittedPhysique"))))return false;
 TArray<int32> Next;
 if(Draft[2])Next.Append(Draft.GetData()+3,4);
 else if(Draft[1]>0){
  const int32 Presets[3][4]={{15,15,15,35},{45,40,50,65},{80,65,75,55}};
  Next.Append(Presets[Draft[1]-1],4);
 }
 // Independent sculpting requires the complete authored regional rig.
 const USkeletalMesh* Asset=GetMesh()->GetSkeletalMeshAsset();
 if(Draft[2]&&(!Asset->FindMorphTarget(FName(TEXT("MF_PlayerUpperBody")))||
    !Asset->FindMorphTarget(FName(TEXT("MF_PlayerCore")))||
    !Asset->FindMorphTarget(FName(TEXT("MF_PlayerLegs")))))return false;
 if(!ValidCustomPhysiqueBaseline(Next))return false;
 const TArray<int32> Previous=CustomPhysiqueBaseline;
 CustomPhysiqueBaseline=MoveTemp(Next);
 if(bStageOnly)return true;
 if(!SaveWorldProgress()){CustomPhysiqueBaseline=Previous;return false;}
 RefreshPlayerPhysique();return true;
}
int32 AMoonfallHeroPawn::GetCustomHairMask(int32 Group){
 if(Group<0||Group>1||!UsesCustomPlayerSaveSlot()||!HasCustomPlayerPhysique()||!IsLocallyControlled()||
    !GetMesh()->ComponentHasTag(FName(TEXT("Moonfall.CustomHairStyles"))))return 0;
 TArray<MoonfallCreatorHair::FPart> Parts;int32 Masks[2];
 return MoonfallCreatorHair::Collect(this,GetMesh(),Parts,Masks)?Masks[Group]:0;
}
void AMoonfallHeroPawn::RefreshCustomHair(){
 if(!UsesCustomPlayerSaveSlot()||!HasCustomPlayerPhysique()||!IsLocallyControlled()||
    !GetMesh()->ComponentHasTag(FName(TEXT("Moonfall.CustomHairStyles"))))return;
 TArray<MoonfallCreatorHair::FPart> Parts;int32 Masks[2];
 if(MoonfallCreatorHair::Collect(this,GetMesh(),Parts,Masks)&&MoonfallCreatorHair::Supports(Masks,CustomHairChoices))
  MoonfallCreatorHair::Apply(Parts,CustomHairChoices);
}
bool AMoonfallHeroPawn::CommitCustomHair(int32 Hair,int32 FacialHair){
 return StageCommitCustomHair(Hair,FacialHair,false);
}
bool AMoonfallHeroPawn::StageCommitCustomHair(int32 Hair,int32 FacialHair,bool bStageOnly){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||bTalentAllocationInProgress||
    !GetMesh()->ComponentHasTag(FName(TEXT("Moonfall.CustomHairStyles"))))return false;
 const TArray<int32> Next={Hair,FacialHair};
 TArray<MoonfallCreatorHair::FPart> Parts;int32 Masks[2];
 if(!MoonfallCreatorHair::Collect(this,GetMesh(),Parts,Masks)||!MoonfallCreatorHair::Supports(Masks,Next))return false;
 const TArray<int32> Previous=CustomHairChoices;CustomHairChoices=Next;
 if(bStageOnly)return true;
 if(!SaveWorldProgress()){CustomHairChoices=Previous;return false;}
 RefreshCustomHair();return true;
}
bool AMoonfallHeroPawn::CommitCustomMarkings(const TArray<int32>& Choices){
 return StageCommitCustomMarkings(Choices,false);
}
bool AMoonfallHeroPawn::StageCommitCustomMarkings(const TArray<int32>& Choices,bool bStageOnly){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||bTalentAllocationInProgress)return false;
 USkeletalMeshComponent* Body=GetMesh();
 if(!IsValid(Body)||!Body->ComponentHasTag(FName(TEXT("Moonfall.CustomMarkings")))||!IsValid(Body->GetSkeletalMeshAsset()))return false;
 int32 Mask=0;
 for(int32 Slot=0;Slot<Body->GetNumMaterials();++Slot){
  UMaterialInterface* Source=Body->GetMaterial(Slot);
  UMaterialInstanceDynamic* Own=CustomColorInstances.FindRef(Slot).Get();
  if(IsValid(Own)&&Source==Own)Source=CustomColorSources.FindRef(Slot).Get();
  if(IsValid(Source)&&!Cast<UMaterialInstanceDynamic>(Source))Mask|=MoonfallCreatorMarkings::Mask(Source);
 }
 if(!MoonfallCreatorMarkings::Supports(Mask,Choices))return false;
 const TArray<int32> Previous=CustomMarkings;CustomMarkings=Choices;
 if(bStageOnly)return true;
 if(!SaveWorldProgress()){CustomMarkings=Previous;return false;}
 RefreshCustomPlayerColors();return true;
}
bool AMoonfallHeroPawn::SaveCustomAppearanceDraft(const TArray<int32>& Draft){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||bTalentAllocationInProgress||
    !ValidCustomAppearanceDraft(Draft))return false;
 const TArray<int32> Previous=CustomAppearanceDraft;
 CustomAppearanceDraft=Draft;
 if(!SaveWorldProgress()){CustomAppearanceDraft=Previous;return false;}
 return true;
}
bool AMoonfallHeroPawn::SaveCustomPlayerIdentity(const FString& Given,const FString& Surname,int32 Background){
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||bTalentAllocationInProgress)return false;
 const FString CleanGiven=Given.TrimStartAndEnd(),CleanSurname=Surname.TrimStartAndEnd();
 if(CleanGiven.IsEmpty()||!ValidCustomPlayerIdentity(CleanGiven,CleanSurname,Background))return false;
 const FString OldGiven=CustomPlayerGivenName,OldSurname=CustomPlayerSurname;
 const int32 OldBackground=CustomPlayerBackground;
 CustomPlayerGivenName=CleanGiven;CustomPlayerSurname=CleanSurname;CustomPlayerBackground=Background;
 if(!SaveWorldProgress()){
  CustomPlayerGivenName=OldGiven;CustomPlayerSurname=OldSurname;CustomPlayerBackground=OldBackground;return false;
 }
 return true;
}
bool AMoonfallHeroPawn::FinalizeCustomCharacter(int32 NewRaceId,const FString& Given,const FString& Surname,int32 Background,
 const TArray<int32>& Draft,const TArray<int32>& Hair,const TArray<int32>& Markings,FString& Error){
 Error=TEXT("Character cannot be finalized in the current game state.");
 if(!IsInGameThread()||!HasAuthority()||!IsLocallyControlled()||!UsesCustomPlayerSaveSlot()||
    !HasCustomPlayerPhysique()||!IsValid(GetMesh()->GetSkeletalMeshAsset())||!GetWorld()||GetNetMode()!=NM_Standalone||
    UGameplayStatics::GetPlayerPawn(this,0)!=this||IsActorBeingDestroyed()||
    !bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress||
    bPersistentSaveWritesBlocked||bMerchantSaleInProgress||bEquipmentCraftInProgress||
    bEquipBestInProgress||bTalentAllocationInProgress||bResolvingCombatAction||bRespawnInProgress||
    (bRaceChosen&&NewRaceId!=RaceId)||
    NewRaceId<0||NewRaceId>11||!FMath::IsFinite(Health)||Health<=0.f)return false;
 const FString CleanGiven=Given.TrimStartAndEnd(),CleanSurname=Surname.TrimStartAndEnd();
 Error=TEXT("Enter a valid first name and background.");
 if(CleanGiven.IsEmpty()||!ValidCustomPlayerIdentity(CleanGiven,CleanSurname,Background))return false;
 Error=TEXT("Invalid appearance selections.");
 if(Draft.IsEmpty()||!ValidCustomAppearanceDraft(Draft)||Hair.Num()!=2||!MoonfallCreatorHair::Valid(Hair)||
    Markings.Num()!=4||!MoonfallCreatorMarkings::Valid(Markings))return false;
 // Staging calls reuse the individual live-asset validation but perform no
 // saves or visual writes. Roll back every record on any failure.
 const int32 OldRace=RaceId,OldBackground=CustomPlayerBackground;
 const bool bOldRaceChosen=bRaceChosen;
 const FString OldGiven=CustomPlayerGivenName,OldSurname=CustomPlayerSurname;
 const TArray<int32> OldDraft=CustomAppearanceDraft,OldShape=CustomCommittedShape,
  OldColors=CustomCommittedColors,OldBaseline=CustomPhysiqueBaseline,OldHair=CustomHairChoices,OldMarkings=CustomMarkings;
 const auto Rollback=[&](){
  RaceId=OldRace;bRaceChosen=bOldRaceChosen;CustomPlayerBackground=OldBackground;
  CustomPlayerGivenName=OldGiven;CustomPlayerSurname=OldSurname;CustomAppearanceDraft=OldDraft;
  CustomCommittedShape=OldShape;CustomCommittedColors=OldColors;CustomPhysiqueBaseline=OldBaseline;
  CustomHairChoices=OldHair;CustomMarkings=OldMarkings;
 };
 const auto AnyNonzero=[](const TArray<int32>& V,int32 Start,int32 Count){
  for(int32 I=Start;I<Start+Count;++I)if(V[I])return true;
  return false;
 };
 // Skip absent default categories; a prior committed record must still
 // be validated when resetting or replacing it. Preset zero without sculpt
 // retains the currently displayed committed physique rather than erasing it.
 Error=TEXT("Face or body proportion assets are incompatible.");
 if((!OldShape.IsEmpty()||AnyNonzero(Draft,7,11))&&!StageCommitCustomPlayerShape(Draft,true)){Rollback();return false;}
 Error=TEXT("Selected color assets are incompatible.");
 if((!OldColors.IsEmpty()||AnyNonzero(Draft,18,3))&&!StageCommitCustomPlayerColors(Draft,true)){Rollback();return false;}
 Error=TEXT("Selected starting physique assets are incompatible.");
 if((Draft[1]||Draft[2])&&!StageCommitCustomPhysiqueBaseline(Draft,true)){Rollback();return false;}
 Error=TEXT("Selected hair assets are incompatible.");
 // A supported explicit none selection must also be saved on first creation.
 if(MoonfallCreatorReadiness::NeedsCommit(!OldHair.IsEmpty(),AnyNonzero(Hair,0,2),GetCustomHairMask(0)!=0||GetCustomHairMask(1)!=0)
    &&!StageCommitCustomHair(Hair[0],Hair[1],true)){Rollback();return false;}
 Error=TEXT("Selected marking assets are incompatible.");
 if((!OldMarkings.IsEmpty()||AnyNonzero(Markings,0,4))&&!StageCommitCustomMarkings(Markings,true)){Rollback();return false;}
 CustomPlayerGivenName=CleanGiven;CustomPlayerSurname=CleanSurname;CustomPlayerBackground=Background;
 CustomAppearanceDraft=Draft;RaceId=NewRaceId;bRaceChosen=true;
 Error=TEXT("Profile save failed. Previous character choices retained.");
 if(!SaveWorldProgress()){Rollback();return false;}
 RefreshPlayerPhysique();
 Error.Reset();return true;
}
bool AMoonfallHeroPawn::ChooseRace(int32 NewRaceId) {
 // Custom campaigns must use the unified transaction; no ancestry-only bypass.
 if(UsesCustomPlayerSaveSlot())return false;
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 // Character creation is a single deliberate choice, not an unlimited respec.
 if (bRaceChosen || NewRaceId < 0 || NewRaceId > 11 || Health <= 0.f) return false;
 const int32 OldId = RaceId;
 RaceId = NewRaceId;
 bRaceChosen = true;
 // Fail closed on save error: no unsaved race lock.
 if (!SaveWorldProgress()) {
  RaceId = OldId;
  bRaceChosen = false;
  return false;
 }
 return true;
}
FString AMoonfallHeroPawn::GetRaceName() const { return FString(RaceProfile(RaceId).Name); }
int32 AMoonfallHeroPawn::GetRaceMightBonus() const { return bRaceChosen ? RaceProfile(RaceId).Might : 0; }
int32 AMoonfallHeroPawn::GetRaceInsightBonus() const { return bRaceChosen ? RaceProfile(RaceId).Insight : 0; }
int32 AMoonfallHeroPawn::GetRaceResolveBonus() const { return bRaceChosen ? RaceProfile(RaceId).Resolve : 0; }
float AMoonfallHeroPawn::GetRaceStaminaRegenBonus() const { return bRaceChosen ? RaceProfile(RaceId).StaminaRegen : 0; }
float AMoonfallHeroPawn::GetRaceManaRegenBonus() const { return bRaceChosen ? RaceProfile(RaceId).ManaRegen : 0; }
// Racial passives are permanent once ChooseRace saves the selection. Keep the
// display bound to the same profile used by actual combat and regen formulas.
FString AMoonfallHeroPawn::GetRacePassiveSummary() const {
 if (!bRaceChosen) return TEXT("No ancestry selected. Racial bonuses are locked.");
 const auto& R=RaceProfile(RaceId);
 return FString::Printf(
     TEXT("+%d Might  |  +%d Insight  |  +%d Resolve\nStamina regen +%.0f%%  |  Mana regen +%.0f%%"),
     R.Might,R.Insight,R.Resolve,
     static_cast<double>(R.StaminaRegen)*100.0,
     static_cast<double>(R.ManaRegen)*100.0)
     + (MoonfallWaterRules::BreathMultiplier(bRaceChosen, RaceId)>1.f ? FString(TEXT("\nExtended breath: 6 minutes")) : FString());
}
FString AMoonfallHeroPawn::GetRacePowerDescription() const {
 if (!bRaceChosen) return TEXT("Choose an ancestry to unlock its racial power.");
 // Exactly the effects in ActivateRacePower; all twelve remain 45s cooldown.
 static const TCHAR* Descriptions[] = {
  TEXT("Recover 15% max mana and 15% max stamina."),
  TEXT("Recover 30% max mana; +15% offensive spell damage for 8s."),
  TEXT("Recover 35% max stamina; 12s active window."),
  TEXT("Recover 10% max stamina; 15% damage reduction for 10s."),
  TEXT("Recover 45% max stamina; 6s active window."),
  TEXT("Recover 8% max health and 20% max stamina."),
  TEXT("Recover 22% max mana and 22% max stamina."),
  TEXT("Recover 12% max health; 15% damage reduction for 8s."),
  TEXT("Recover 8% max health; 15% damage reduction for 14s."),
  TEXT("Recover 22% max stamina; +15% offensive spell damage for 8s."),
  TEXT("Recover 38% max mana; +15% offensive spell damage for 8s."),
  TEXT("Recover 7% max health and 18% max mana.")
 };
 return FString(Descriptions[FMath::Clamp(RaceId,0,11)]);
}



namespace {
const TCHAR* MoonfallRacePowerNames[] = {
 TEXT("Adventurer's Resolve"), TEXT("Starfire Focus"), TEXT("Forest Step"),
 TEXT("Stoneguard"), TEXT("Lucky Escape"), TEXT("War Cry"),
 TEXT("Quickcraft"), TEXT("Trollhide"), TEXT("Rootward"),
 TEXT("Night Veil"), TEXT("Moon Surge"), TEXT("Drakeheart")
};
}
FString AMoonfallHeroPawn::PreviewGameplayAncestry(int32 CandidateRaceId) {
 if (CandidateRaceId < 0 || CandidateRaceId >= 12)
  return TEXT("No compatible gameplay ancestry available.");
 const auto& R=RaceProfile(CandidateRaceId);
 return FString::Printf(
  TEXT("SAVED GAMEPLAY LINEAGE: %s\\nPermanent bonuses: Might +%d, Insight +%d, Resolve +%d\\nStamina regen +%.0f%%; Mana regen +%.0f%%\\nRacial power: %s (45s cooldown)"),
  R.Name,R.Might,R.Insight,R.Resolve,
  static_cast<double>(R.StaminaRegen)*100.0,
  static_cast<double>(R.ManaRegen)*100.0,
  MoonfallRacePowerNames[CandidateRaceId]);
}
FString AMoonfallHeroPawn::GetRacePowerName() const {
 return FString(MoonfallRacePowerNames[FMath::Clamp(RaceId, 0, 11)]);
}
float AMoonfallHeroPawn::GetRacePowerCooldownRemaining() const {
 if (!GetWorld()) return 0.f;
 return FMath::Max(0.f, RacePowerReadyAt - GetWorld()->GetTimeSeconds());
}
float AMoonfallHeroPawn::GetRacePowerDurationRemaining() const {
 if (!GetWorld()) return 0.f;
 return FMath::Max(0.f, RacePowerActiveUntil - GetWorld()->GetTimeSeconds());
}
void AMoonfallHeroPawn::ControllerMoralityPowerPressed(){
 ControllerMoralityPressedAt=-1.0;
 if(bOptionsOpen){if(!bCelestialWaitOpen)RequestCharacterSaveExit();return;}
 if(MoonfallMasterMenu::ValidPage(GetMasterMenuPage())){ToggleMasterMenuFocus();return;}
 if(IsActorBeingDestroyed()||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f)return;
 if(bOptionsOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen||FocusedResident.IsValid())return;
 if(bInventoryOpen){TriggerRacePower();return;}
 const double Now=FPlatformTime::Seconds();
 if(FMath::IsFinite(Now)&&Now>=0.0)ControllerMoralityPressedAt=Now;
}
void AMoonfallHeroPawn::ControllerMoralityPowerReleased(){
 const double Started=ControllerMoralityPressedAt;
 ControllerMoralityPressedAt=-1.0;
 if(Started<0.0||IsActorBeingDestroyed()||!IsLocallyControlled()||!FMath::IsFinite(Health)||Health<=0.f
    ||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen||FocusedResident.IsValid()
    ||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen||bCharacterProfessionsPageOpen
    ||bSpellBookOpen||bQuestLogOpen)return;
 const double Held=FPlatformTime::Seconds()-Started;
 if(!FMath::IsFinite(Held)||Held<0.0||Held>10.0)return;
 if(MoonfallWorldPolicy::IsAscensionHold(Held))ActivateMoralityAscension();
 else ActivateRacePower();
}
float AMoonfallHeroPawn::GetAscensionCooldownRemaining() const {
 if(!GetWorld()||!FMath::IsFinite(AscensionReadyAt))return MoonfallWorldPolicy::AscensionCooldown;
 const float Now=GetWorld()->GetTimeSeconds();
 return FMath::IsFinite(Now)?FMath::Clamp(AscensionReadyAt-Now,0.f,MoonfallWorldPolicy::AscensionCooldown):MoonfallWorldPolicy::AscensionCooldown;
}
bool AMoonfallHeroPawn::ActivateMoralityAscension(){
 using namespace MoonfallWorldPolicy;
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!IsCompanionPartyRestoreReady()
    ||bWorldProgressSaveInProgress||bResolvingCombatAction||bMerchantSaleInProgress
    ||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress
    ||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bCharacterStatsOpen
    ||bCharacterRacePageOpen||bCharacterRepPageOpen||bCharacterProfessionsPageOpen
    ||bSpellBookOpen||bQuestLogOpen||bResidentContextOpen||FocusedResident.IsValid()||bWaterSwimming
    ||!FMath::IsFinite(Health)||!FMath::IsFinite(MaxHealth)||Health<=0.f||Health>MaxHealth
    ||!FMath::IsFinite(Mana)||!FMath::IsFinite(MaxMana)||Mana<AscensionManaCost||Mana>MaxMana
    ||!FMath::IsFinite(Stamina)||!FMath::IsFinite(MaxStamina)||Stamina<0.f||Stamina>MaxStamina
    ||!FMath::IsFinite(SpellPowerMultiplier)||SpellPowerMultiplier<=0.f)return false;
 const auto Profile=AscensionFor(MoralityAlignment,Level);
 const float Now=GetWorld()->GetTimeSeconds();
 if(Profile.Path==AscensionPath::Locked||!FMath::IsFinite(Now)||!FMath::IsFinite(AscensionReadyAt)||Now<AscensionReadyAt||Now+AscensionCooldown<=Now)return false;
 TGuardValue<bool> CombatActionGuard(bResolvingCombatAction,true);
 const FVector Origin=GetActorLocation();
 if(Origin.ContainsNaN())return false;
 struct FContact {TWeakObjectPtr<AMoonfallEnemy> Enemy;double Distance;uint32 Id;};
 TArray<FContact,TInlineAllocator<5>> Contacts;
 TArray<FOverlapResult> Overlaps;
 FCollisionObjectQueryParams Objects;
 Objects.AddObjectTypesToQuery(ECC_Pawn);
 Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
 Objects.AddObjectTypesToQuery(ECC_WorldStatic);
 FCollisionQueryParams Query(SCENE_QUERY_STAT(MoonfallAscension),false,this);
 GetWorld()->OverlapMultiByObjectType(Overlaps,Origin,FQuat::Identity,Objects,FCollisionShape::MakeSphere(Profile.Radius),Query);
 const auto Before=[](const FContact& A,const FContact& B){return A.Distance<B.Distance||(A.Distance==B.Distance&&A.Id<B.Id);};
 for(const auto& Overlap:Overlaps){
  auto* Enemy=Cast<AMoonfallEnemy>(Overlap.GetActor());
  if(!IsValid(Enemy)||Enemy->IsActorBeingDestroyed()||!FMath::IsFinite(Enemy->Health)||Enemy->Health<=0.f
     ||Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))||Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))))continue;
  const FVector P=Enemy->GetActorLocation();
  const double D=FVector::DistSquared(Origin,P);
  if(P.ContainsNaN()||!FMath::IsFinite(D)||D>FMath::Square(Profile.Radius))continue;
  if(Contacts.ContainsByPredicate([Enemy](const FContact& Contact){return Contact.Enemy.Get()==Enemy;}))continue;
  FHitResult Block;
  if(GetWorld()->LineTraceSingleByChannel(Block,Origin,P,ECC_Visibility,Query)&&Block.GetActor()!=Enemy)continue;
  const FContact Contact{TWeakObjectPtr<AMoonfallEnemy>(Enemy),D,Enemy->GetUniqueID()};
  if(Contacts.Num()<Profile.Cap)Contacts.Add(Contact);
  else if(Before(Contact,Contacts.Last()))Contacts.Last()=Contact;
  else continue;
  Contacts.Sort(Before);
 }
 // No empty-area casts or free resource recovery outside an enemy encounter.
 if(Contacts.IsEmpty())return false;
 const float PreviousMana=Mana,PreviousHealth=Health,PreviousStamina=Stamina,PreviousReady=AscensionReadyAt;
 Mana-=AscensionManaCost;
 AscensionReadyAt=Now+AscensionCooldown;
 Health=FMath::Min(MaxHealth,Health+MaxHealth*Profile.HealFraction);
 Stamina=FMath::Min(MaxStamina,Stamina+MaxStamina*Profile.StaminaFraction);
 // Persist the cost and shared cooldown before any irreversible enemy damage.
 if(!SaveWorldProgress()){
  Mana=PreviousMana;Health=PreviousHealth;Stamina=PreviousStamina;AscensionReadyAt=PreviousReady;
  return false;
 }
 const float Damage=Profile.Damage*FMath::Clamp(SpellPowerMultiplier,0.5f,3.f);
 const int LunarRegion=MoonfallLivingSimulation::RegionFromWorldX(Origin.X);
 const int LunarPhase=MoonfallLivingSimulation::Phase(Now,360.f);
 const bool bLunarAscension=CanUseCampaignElementMastery()&&Origin.Y<=-1800.f
     &&!IsNearStartingSanctuary()&&MoonfallLunarCombat::AscensionLearned(JourneyProgress,
         static_cast<uint32>(DefeatedDungeonBossMask),Profile.School,GetElementMasteryRank(Profile.School));
 CombatRecoveryEndsAt=FMath::Max(FMath::IsFinite(CombatRecoveryEndsAt)?CombatRecoveryEndsAt:0.f,Now+5.f);
 SwordBuffer.Clear();DodgeBuffer.Clear();BufferedDodgeDirection=FVector::ZeroVector;
 for(const auto& Contact:Contacts){
  if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return true;
  if(bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen||bResidentContextOpen||FocusedResident.IsValid()
     ||bCharacterStatsOpen||bCharacterRacePageOpen||bCharacterRepPageOpen||bCharacterProfessionsPageOpen
     ||bSpellBookOpen||bQuestLogOpen||bWaterSwimming||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
     ||GetActorLocation().ContainsNaN()||!MoonfallOmniattack::ContactStillLocal(FVector::DistSquared(Origin,GetActorLocation())))break;
  auto* Enemy=Contact.Enemy.Get();
  if(!IsValid(Enemy)||Enemy->IsActorBeingDestroyed()||Enemy->GetWorld()!=GetWorld()||!FMath::IsFinite(Enemy->Health)||Enemy->Health<=0.f
     ||Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))||Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview"))))continue;
  const FVector P=Enemy->GetActorLocation();
  if(P.ContainsNaN()||FVector::DistSquared(Origin,P)>FMath::Square(Profile.Radius))continue;
  FHitResult Block;
  if(GetWorld()->LineTraceSingleByChannel(Block,Origin,P,ECC_Visibility,Query)&&Block.GetActor()!=Enemy)continue;
  const bool bLunarContact=bLunarAscension&&P.Y<=-1800.f
      &&!Enemy->ActorHasTag(FName(TEXT("MoonfallDungeonEncounter")));
  const float LunarBonus=MoonfallLunarCombat::AscensionMultiplier(LunarRegion,
      MoonfallLivingSimulation::RegionFromWorldX(P.X),LunarPhase,bLunarContact,bLunarAscension);
  const float Resolved=Damage*LunarBonus*MoonfallSpellBook::ResistanceMultiplier(Profile.School,Enemy->ElementalResistanceBps(Profile.School));
  if(FMath::IsFinite(Resolved)&&Resolved>0.f)Enemy->TakeSpellDamage(Resolved);
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
 if(Profile.HealFraction>0.f)OnHealthChanged(Health,MaxHealth);
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
 AscensionPresentationStartedAt=Now;
 AscensionPresentationPath=static_cast<int32>(Profile.Path);
 if(!bReduceMotion){
  const int32 Index=AscensionPresentationPath-1;
  if(AscensionImpactSystems.Num()!=3||!AscensionImpactSystems.IsValidIndex(Index)
      ||!TryPlayBoundedSpellFX(AscensionImpactSystems[Index].Get(),Origin,1.f))
   TryPlayAuthoredSpellImpact(Profile.School,Origin,1.f);
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld())return true;
 OnMoralityAscension(FName(Profile.Path==AscensionPath::Celestial?TEXT("Celestial"):Profile.Path==AscensionPath::Abyssal?TEXT("Abyssal"):TEXT("Twilight")));
 return true;
}
bool AMoonfallHeroPawn::ActivateRacePower() {
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (bTalentWebOpen) return false;
 if (!bRaceChosen || !GetWorld() || Health <= 0.f || bInventoryOpen || bOptionsOpen) return false;
 const float Now = GetWorld()->GetTimeSeconds();
 if (!FMath::IsFinite(Now) || !FMath::IsFinite(RacePowerReadyAt)
     || !FMath::IsFinite(RacePowerActiveUntil) || Now < RacePowerReadyAt
     || !FMath::IsFinite(Mana) || !FMath::IsFinite(Stamina)
     || !FMath::IsFinite(MaxMana) || !FMath::IsFinite(MaxStamina)
     || !FMath::IsFinite(MaxHealth) || MaxMana < 0.f || MaxStamina < 0.f || MaxHealth < 1.f) return false;
 // Preserve state so a failed disk save never consumes a one-time power.
 const float PreviousHealth = Health;
 const float PreviousMana = Mana;
 const float PreviousStamina = Stamina;
 const float PreviousReadyAt = RacePowerReadyAt;
 const float PreviousActiveUntil = RacePowerActiveUntil;
 // Unique racial power effects (bounded resources and temporary buffs).
 const float SafeMaxMana = FMath::IsFinite(MaxMana) ? FMath::Clamp(MaxMana, 0.f, 100000.f) : 0.f;
 const float SafeMaxStamina = FMath::IsFinite(MaxStamina) ? FMath::Clamp(MaxStamina, 0.f, 100000.f) : 0.f;
 const float SafeMaxHealth = FMath::IsFinite(MaxHealth) ? FMath::Clamp(MaxHealth, 1.f, 100000.f) : 100.f;
 float Duration = 8.f;
 switch (RaceId) {
 case 0: // Human: balanced recovery.
  Mana = FMath::Clamp(Mana + SafeMaxMana * 0.15f, 0.f, SafeMaxMana);
  Stamina = FMath::Clamp(Stamina + SafeMaxStamina * 0.15f, 0.f, SafeMaxStamina);
  break;
 case 1: // High Elf: arcane focus, increases spells while active.
  Mana = FMath::Clamp(Mana + SafeMaxMana * 0.30f, 0.f, SafeMaxMana);
  break;
 case 2: // Wood Elf: longer agility / stamina boon.
  Duration = 12.f;
  Stamina = FMath::Clamp(Stamina + SafeMaxStamina * 0.35f, 0.f, SafeMaxStamina);
  break;
 case 3: // Dwarf: short damage ward.
  Duration = 10.f;
  Stamina = FMath::Clamp(Stamina + SafeMaxStamina * 0.10f, 0.f, SafeMaxStamina);
  break;
 case 4: // Halfling: large stamina refill.
  Duration = 6.f;
  Stamina = FMath::Clamp(Stamina + SafeMaxStamina * 0.45f, 0.f, SafeMaxStamina);
  break;
 case 5: // Orc: battle stamina and a small restorative heal.
  Health = FMath::Clamp(Health + SafeMaxHealth * 0.08f, 0.f, SafeMaxHealth);
  Stamina = FMath::Clamp(Stamina + SafeMaxStamina * 0.20f, 0.f, SafeMaxStamina);
  break;
 case 6: // Goblin: rapid mana and stamina refill.
  Duration = 5.f;
  Mana = FMath::Clamp(Mana + SafeMaxMana * 0.22f, 0.f, SafeMaxMana);
  Stamina = FMath::Clamp(Stamina + SafeMaxStamina * 0.22f, 0.f, SafeMaxStamina);
  break;
 case 7: // Troll: regeneration and ward.
  Health = FMath::Clamp(Health + SafeMaxHealth * 0.12f, 0.f, SafeMaxHealth);
  break;
 case 8: // Entkin: strongest protective duration, small heal.
  Duration = 14.f;
  Health = FMath::Clamp(Health + SafeMaxHealth * 0.08f, 0.f, SafeMaxHealth);
  break;
 case 9: // Shadowborn: shadow-powered spells and stamina.
  Stamina = FMath::Clamp(Stamina + SafeMaxStamina * 0.22f, 0.f, SafeMaxStamina);
  break;
 case 10: // Moonborn: arcane surge.
  Mana = FMath::Clamp(Mana + SafeMaxMana * 0.38f, 0.f, SafeMaxMana);
  break;
 case 11: // Draconid: balanced magic and a burst of recovery.
  Health = FMath::Clamp(Health + SafeMaxHealth * 0.07f, 0.f, SafeMaxHealth);
  Mana = FMath::Clamp(Mana + SafeMaxMana * 0.18f, 0.f, SafeMaxMana);
  break;
 default: return false;
 }
 RacePowerActiveUntil = Now + Duration;
 RacePowerReadyAt = Now + 45.f;
 // Persist cooldown and refreshed resources together. On disk failure do not
 // grant free power, consume cooldown, or tell UI the ability succeeded.
 if (!SaveWorldProgress()) {
  Health = PreviousHealth;
  Mana = PreviousMana;
  Stamina = PreviousStamina;
  RacePowerReadyAt = PreviousReadyAt;
  RacePowerActiveUntil = PreviousActiveUntil;
  OnHealthChanged(Health, MaxHealth);
  return false;
 }
 OnHealthChanged(Health, MaxHealth);
 OnRacePowerActivated(FName(MoonfallRacePowerNames[RaceId]));
 return true;
}

AMoonfallWorldNPC* AMoonfallHeroPawn::GetNearestResidentNPC() const {
 if (!GetWorld() || Health <= 0.f || bOptionsOpen || bInventoryOpen) return nullptr;
 AMoonfallWorldNPC* Nearest = nullptr;
 float BestDistSq = FMath::Square(400.f);
 // This query runs only on an explicit controller/keyboard interaction.
 // Do not cap at the first 64 actors: the world can register 80 permanent
 // residents plus roadside travelers and designer-placed NPCs. The closest
 // visible, reachable NPC must remain selectable regardless of spawn order.
 // No per-frame scans, per-resident Tick or additional world timers.
 for (TActorIterator<AMoonfallWorldNPC> It(GetWorld()); It; ++It) {
  AMoonfallWorldNPC* Candidate = *It;
  if (!IsValid(Candidate)) continue;
  const float DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
  // Choose the closest *reachable* resident. A nearer NPC behind a wall
  // must not prevent talking to another visible NPC on controller.
  if (FMath::IsFinite(DistSq) && DistSq < BestDistSq &&
      Candidate->CanHeroInteract(this)) {
   BestDistSq = DistSq;
   Nearest = Candidate;
  }
 }
 return Nearest;
}
bool AMoonfallHeroPawn::CanUseResidentVoice() const {
#if PLATFORM_WINDOWS
 const auto* Resident=FocusedResident.Get();
 return IsLocallyControlled()&&IsPlayerControlled()&&GetWorld()&&GetNetMode()==NM_Standalone&&!GetWorld()->IsPaused()
     &&!IsActorBeingDestroyed()&&FMath::IsFinite(Health)&&Health>0.f
     &&FPlatformApplicationMisc::IsThisApplicationForeground()
     &&!bRespawnInProgress&&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress
     &&!bCharacterStatsOpen&&!bCharacterRacePageOpen&&!bCharacterRepPageOpen
     &&!bCharacterProfessionsPageOpen&&!bSpellBookOpen&&!bQuestLogOpen
     &&bResidentContextOpen&&!bResidentMoralMenu&&!bResidentMerchantMenu&&!bResidentVaultMenu
     &&!bResidentCompanionMenu&&!bResidentCompanionTalents&&!bResidentCompanionTraining&&!bResidentCompanionGear
     &&OceanRecipePage==-1&&!bOptionsOpen&&!bInventoryOpen&&!bAtlasOpen&&!bTalentWebOpen
     &&IsValid(Resident)&&!Resident->IsActorBeingDestroyed()
     &&(!Resident->ActorHasTag(FName(TEXT("MoonfallDivineCouncil")))
       ||(IsValid(Cast<AMoonfallDivineCouncil>(Resident->GetOwner()))
          &&Cast<AMoonfallDivineCouncil>(Resident->GetOwner())->GetVoiceGod(Resident,this)>0));
#else
 return false;
#endif
}
bool AMoonfallHeroPawn::CanPersistResidentVoice(const AMoonfallWorldNPC* Resident) const {
 return IsValid(Resident)&&!Resident->bAmbientVisitor&&Resident->GetWorld()==GetWorld()
     &&SupportsResidentContract(Resident->ResidentId)&&HasAuthority()&&GetNetMode()==NM_Standalone
     &&UGameplayStatics::GetPlayerPawn(this,0)==this&&bWorldProgressInitialized
     &&!IsMasteryCheckpointPreview()&&!bPersistentSaveWritesBlocked
     &&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress;
}
bool AMoonfallHeroPawn::UpdateSavedResidentVoiceTopic(AMoonfallWorldNPC* Resident,MoonfallVoiceDialogue::ETopic Topic,unsigned Topics){
 if(!CanPersistResidentVoice(Resident))return false;
 const FName Id=Resident->ResidentId;
 const int32 Previous=ResidentVoiceSavedTopics.FindRef(Id);
 const int32 Code=Topic==MoonfallVoiceDialogue::ETopic::Unknown?0:MoonfallVoiceDialogue::RecallCode(Topic,Topics|MoonfallVoiceDialogue::RecallMask(Previous)|MoonfallVoiceDialogue::TopicBit(Topic));
 if(Topic!=MoonfallVoiceDialogue::ETopic::Unknown&&Code==0)return false;
 if(Code==Previous)return true;
 if(Code!=0&&Previous==0&&ResidentVoiceSavedTopics.Num()>=int32(MoonfallVoiceDialogue::RecallCapacity))return false;
 if(Code==0)ResidentVoiceSavedTopics.Remove(Id);else ResidentVoiceSavedTopics.Add(Id,Code);
 if(SaveWorldProgress())return true;
 // Never acknowledge an unsuccessful durable write.
 if(Previous==0)ResidentVoiceSavedTopics.Remove(Id);else ResidentVoiceSavedTopics.Add(Id,Previous);
 return false;
}
MoonfallVoiceDialogue::FRecall AMoonfallHeroPawn::FindResidentVoiceRecall(const AMoonfallWorldNPC* Resident) const {
 if(!IsValid(Resident))return {};
 for(const auto& Entry:ResidentVoiceRecall)if(Entry.Resident.Get()==Resident)return Entry.Memory;
 if(!Resident->bAmbientVisitor&&SupportsResidentContract(Resident->ResidentId)&&!IsMasteryCheckpointPreview()){
  MoonfallVoiceDialogue::FRecall Saved;
  const int32 Code=ResidentVoiceSavedTopics.FindRef(Resident->ResidentId);
  Saved.Observe(MoonfallVoiceDialogue::RecallLast(Code));
  Saved.Topics=MoonfallVoiceDialogue::RecallMask(Code);
  return Saved;
 }
 return {};
}
void AMoonfallHeroPawn::ForgetResidentVoiceTopic(AMoonfallWorldNPC* Resident){
 ResidentVoiceRecall.RemoveAll([Resident](const FResidentVoiceRecall& Entry){
  return !Entry.Resident.IsValid()||Entry.Resident.Get()==Resident;
 });
}
void AMoonfallHeroPawn::ClearResidentVoiceRecall(){
 StopResidentVoice();
 ResidentVoiceRecall.Reset();
 ResidentLocalAIMemory.Reset();
}
void AMoonfallHeroPawn::RememberResidentVoiceTopic(AMoonfallWorldNPC* Resident,MoonfallVoiceDialogue::ETopic Topic){
 if(!IsValid(Resident)||!MoonfallVoiceDialogue::Rememberable(Topic))return;
 auto Memory=FindResidentVoiceRecall(Resident);
 Memory.Observe(Topic);
 ForgetResidentVoiceTopic(Resident);
 // Least recently updated entries are removed first; never retain raw speech.
 if(ResidentVoiceRecall.Num()>=int32(MoonfallVoiceDialogue::RecallCapacity))ResidentVoiceRecall.RemoveAt(0);
 FResidentVoiceRecall Entry;
 Entry.Resident=Resident;
 Entry.Memory=Memory;
 ResidentVoiceRecall.Add(MoveTemp(Entry));
}
void AMoonfallHeroPawn::ToggleResidentVoice(){
 if(ResidentVoice){StopResidentVoice();return;}
 if(!CanUseResidentVoice()||!FocusedResident->CanHeroInteract(this))return;
 ResidentVoiceCaption.Empty();
 ResidentVoiceConversation={};
 bResidentVoiceUnavailable=false;
 ResidentGeminiStatus=EMoonfallGeminiStatus::Ready;
 auto Session=MakeShared<FMoonfallLocalVoice>();
 const auto* Resident=FocusedResident.Get();
 // Council actors have no authored resident ID. Use their verified god ID
 // rather than assigning every council member the same installed voice.
 const auto* Council=Cast<AMoonfallDivineCouncil>(Resident->GetOwner());
 const int GodId=IsValid(Council)?Council->GetVoiceGod(Resident,this):0;
 const unsigned Identity=GodId>0?static_cast<unsigned>(GodId):
     GetTypeHash(Resident->ResidentId.IsNone()?Resident->DisplayName.ToString():Resident->ResidentId.ToString());
 const int Mood=static_cast<int>(Resident->GetEmotionalState(this));
 if(!Session->Start(Identity,MoonfallVoiceDialogue::VoiceRate(Identity,Mood))){
  bResidentVoiceUnavailable=true;return;
 }
 VoiceResident=FocusedResident;
 ResidentVoiceConversation.Last=FindResidentVoiceRecall(Resident).Last;
 RestoreResidentLocalAI(Resident);
 ResidentVoice=MoveTemp(Session);
 BeginResidentConversationTicker();
}
void AMoonfallHeroPawn::BeginResidentConversationTicker(){
 // Core ticker also runs when the world pauses, so capture cannot remain
 // enabled merely because the pawn's normal gameplay tick has stopped.
 const TWeakPtr<FMoonfallLocalVoice> SessionId=ResidentVoice;
 FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,SessionId](float){
  if(!SessionId.IsValid()||SessionId.Pin()!=ResidentVoice)return false;
  TickResidentVoice();
  return SessionId.IsValid()&&SessionId.Pin()==ResidentVoice;
 }),0.1f);
}
void AMoonfallHeroPawn::OpenResidentTextDialogue(){
 if(ResidentTextOverlay.IsValid()||!CanUseResidentVoice()||!FocusedResident->CanHeroInteract(this))return;
 auto* PC=Cast<APlayerController>(Controller);
 auto* Viewport=GetWorld()->GetGameViewport();
 if(!IsValid(PC)||!IsValid(Viewport))return;
 StopResidentVoice(); // Switching to text explicitly closes the microphone.
 ResidentVoice=MakeShared<FMoonfallLocalVoice>();
 ResidentVoice->StartTyped();
 VoiceResident=FocusedResident;
 ResidentVoiceConversation.Last=FindResidentVoiceRecall(FocusedResident.Get()).Last;
 RestoreResidentLocalAI(FocusedResident.Get());
 ResidentGeminiStatus=EMoonfallGeminiStatus::Ready;
 ResidentTextNotice=TEXT("Type a question. Microphone is off.");
 const TWeakObjectPtr<AMoonfallHeroPawn> WeakThis(this);
 const TSharedRef<SEditableTextBox> Editor=SNew(SEditableTextBox)
  .HintText(FText::FromString(TEXT("Ask this resident...")))
  .SelectAllTextWhenFocused(false)
  .OnTextCommitted_Lambda([WeakThis](const FText& Text,ETextCommit::Type Commit){
   if(auto* Hero=WeakThis.Get()){
    if(Commit==ETextCommit::OnEnter)Hero->SubmitResidentText(Text.ToString());
    else if(Commit==ETextCommit::OnCleared)Hero->StopResidentVoice();
   }
  });
 const TWeakPtr<SEditableTextBox> WeakEditor(Editor);
 ResidentTextOverlay=SNew(SOverlay)
  +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
  [
   SNew(SBox).WidthOverride(400.f)
   [
    SNew(SBorder).Padding(FMargin(16.f))
    [
     SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,0.f,0.f,8.f)
     [SNew(STextBlock).Text(FocusedResident->DisplayName)]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,0.f,0.f,8.f)
     [SNew(STextBlock).Text(FText::FromString(TEXT("Local AI dialogue | mic off | captions only"))).AutoWrapText(true)]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,0.f,0.f,10.f)
     [SNew(STextBlock).AutoWrapText(true).Text_Lambda([WeakThis](){
      if(auto* Hero=WeakThis.Get())return FText::FromString(Hero->ResidentVoiceCaption.IsEmpty()?TEXT("Ask about my home, work, news, or quests."):Hero->ResidentVoiceCaption);
      return FText::GetEmpty();
     })]
     +SVerticalBox::Slot().AutoHeight()
     [Editor]
     +SVerticalBox::Slot().AutoHeight().Padding(0.f,6.f)
     [SNew(STextBlock).AutoWrapText(true).Text_Lambda([WeakThis](){
      if(auto* Hero=WeakThis.Get()){
       if(Hero->ResidentVoiceAI)return FText::FromString(TEXT("Thinking..."));
       if(Hero->ResidentTextNotice!=TEXT("Ready | microphone off"))return FText::FromString(Hero->ResidentTextNotice);
       switch(Hero->ResidentGeminiStatus){
        case EMoonfallGeminiStatus::RuntimeOffline:return FText::FromString(TEXT("Local AI disconnected | start Ollama, then retry"));
        case EMoonfallGeminiStatus::ModelMissing:return FText::FromString(TEXT("Local model or endpoint unavailable | check LOCAL NPC AI in launcher"));
        case EMoonfallGeminiStatus::MissingKey:return FText::FromString(TEXT("Local AI | no key required"));
        case EMoonfallGeminiStatus::Auth:
        case EMoonfallGeminiStatus::Quota:return FText::FromString(TEXT("Local AI unavailable"));
        case EMoonfallGeminiStatus::Busy:
        case EMoonfallGeminiStatus::CoolingDown:return FText::FromString(TEXT("Local dialogue | AI cooling down"));
        case EMoonfallGeminiStatus::Unavailable:return FText::FromString(TEXT("Local AI unavailable | check launcher setup"));
        case EMoonfallGeminiStatus::Timeout:return FText::FromString(TEXT("Local AI timed out | retry after model loads"));
        case EMoonfallGeminiStatus::InvalidReply:
        case EMoonfallGeminiStatus::Rejected:return FText::FromString(TEXT("Local dialogue | AI unavailable"));
        default:return FText::FromString(Hero->ResidentTextNotice);
       }
      }
      return FText::GetEmpty();
     })]
     +SVerticalBox::Slot().AutoHeight()
     [
      SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)
      [SNew(SButton).Text(FText::FromString(TEXT("Send"))).ContentPadding(FMargin(8.f,12.f))
       .OnClicked_Lambda([WeakThis,WeakEditor](){
        if(auto* Hero=WeakThis.Get())if(auto Box=WeakEditor.Pin())Hero->SubmitResidentText(Box->GetText().ToString());
        return FReply::Handled();
       })]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)
      [SNew(SButton).Text(FText::FromString(TEXT("Clear"))).ContentPadding(FMargin(8.f,12.f))
       .OnClicked_Lambda([WeakEditor](){if(auto Box=WeakEditor.Pin())Box->SetText(FText::GetEmpty());return FReply::Handled();})]
      +SHorizontalBox::Slot().FillWidth(1.f).Padding(2.f)
      [SNew(SButton).Text(FText::FromString(TEXT("Close"))).ContentPadding(FMargin(8.f,12.f))
       .OnClicked_Lambda([WeakThis](){if(auto* Hero=WeakThis.Get())Hero->StopResidentVoice();return FReply::Handled();})]
     ]
    ]
   ]
  ];
 ResidentTextViewport=Viewport;ResidentTextController=PC;
 Viewport->AddViewportWidgetContent(ResidentTextOverlay.ToSharedRef(),100);
 FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Editor);
 PC->SetInputMode(Mode);PC->bShowMouseCursor=true;
 BeginResidentConversationTicker();
}
void AMoonfallHeroPawn::SubmitResidentText(const FString& Text){
 if(!ResidentTextOverlay.IsValid()||!ResidentVoice||!ResidentVoice->IsTyped())return;
 if(!CanUseResidentVoice()||VoiceResident.Get()!=FocusedResident.Get()||!FocusedResident->CanHeroInteract(this)){
  StopResidentVoice();return;
 }
 if(ResidentVoiceAI){ResidentTextNotice=TEXT("Please wait for the current reply.");return;}
 const FString Phrase=Text.TrimStartAndEnd();
 if(Phrase.IsEmpty()||Phrase.Len()>512){ResidentTextNotice=TEXT("Enter 1–512 characters.");return;}
 for(TCHAR Ch:Phrase)if(Ch<32){ResidentTextNotice=TEXT("Enter a single line.");return;}
 ResidentTextNotice=TEXT("Ready | microphone off");
 HandleResidentPhrase(Phrase);
}
void AMoonfallHeroPawn::CloseResidentTextOverlay(){
 if(!ResidentTextOverlay.IsValid())return;
 const auto Overlay=ResidentTextOverlay;ResidentTextOverlay.Reset();
 auto* Viewport=ResidentTextViewport.Get();auto* PC=ResidentTextController.Get();
 ResidentTextViewport.Reset();ResidentTextController.Reset();ResidentTextNotice.Empty();
 if(IsValid(Viewport))Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
 if(IsValid(PC)&&PC->GetPawn()==this){
  PC->SetInputMode(FInputModeGameOnly());
  PC->bShowMouseCursor=bResidentContextOpen||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen;
 }
}
// Generated text stays in pawn-local RAM and is never added to a save file.
void AMoonfallHeroPawn::ForgetResidentLocalAI(const AMoonfallWorldNPC* Resident){
 ResidentLocalAIMemory.RemoveAll([Resident](const FResidentLocalAIMemory& Entry){
  return !Entry.Resident.IsValid()||Entry.Resident.Get()==Resident;
 });
}
void AMoonfallHeroPawn::RestoreResidentLocalAI(const AMoonfallWorldNPC* Resident){
 if(!IsValid(Resident)||Resident->bAmbientVisitor||Resident->GetWorld()!=GetWorld())return;
 for(const auto& Entry:ResidentLocalAIMemory){
  if(Entry.Resident.Get()!=Resident||Entry.Turns.IsEmpty())continue;
  ResidentAIHistory=Entry.Turns;
  bResidentLastReplyGenerated=true;
  break;
 }
}
void AMoonfallHeroPawn::RememberResidentLocalAI(AMoonfallWorldNPC* Resident){
 if(!IsValid(Resident)||Resident->bAmbientVisitor||Resident->GetWorld()!=GetWorld()||ResidentAIHistory.IsEmpty())return;
 ForgetResidentLocalAI(Resident);
 constexpr int32 Capacity=32,Turns=6;
 if(ResidentLocalAIMemory.Num()>=Capacity)ResidentLocalAIMemory.RemoveAt(0);
 FResidentLocalAIMemory Entry;
 Entry.Resident=Resident;
 for(int32 I=FMath::Max(0,ResidentAIHistory.Num()-Turns);I<ResidentAIHistory.Num();++I){
  const auto& Turn=ResidentAIHistory[I];
  if(MoonfallVoiceDialogue::ValidAITextSize(Turn.Question.Len())&&MoonfallVoiceDialogue::ValidAITextSize(Turn.Reply.Len()))
   Entry.Turns.Add(Turn);
 }
 if(!Entry.Turns.IsEmpty())ResidentLocalAIMemory.Add(MoveTemp(Entry));
}
void AMoonfallHeroPawn::ClearResidentAIContext(){
 ResidentAIHistory.Reset();
 ResidentAIPendingQuestion.Empty();
 bResidentLastReplyGenerated=false;
 ResidentLastDivineQuestion={};
}
void AMoonfallHeroPawn::StopResidentVoice(){
 CloseResidentTextOverlay();
 if(ResidentVoiceAI)ResidentVoiceAI->Cancel();
 ResidentVoiceAI.Reset();
 ClearResidentAIContext();
 if(ResidentVoice)ResidentVoice->Stop();
 ResidentVoice.Reset();
 VoiceResident.Reset();
 ResidentVoiceCaption.Empty();
 ResidentVoiceConversation={};
 bResidentVoiceUnavailable=false;
}
FString AMoonfallHeroPawn::GetResidentVoiceStatus() const {
 if(!CanUseResidentVoice())return FString();
 if(ResidentVoice&&ResidentVoice->IsTyped())return ResidentVoiceAI?(ResidentVoiceAI->IsVisionRequest()?TEXT("CHAT | LOCAL VISION"):TEXT("CHAT | LOCAL AI")):TEXT("CHAT | MIC OFF");
 if(bResidentVoiceUnavailable)return TEXT("MIC UNAVAILABLE | retry");
 if(ResidentVoiceAI)return ResidentVoiceAI->IsVisionRequest()?TEXT("MIC PAUSED | LOCAL VISION"):TEXT("MIC PAUSED | LOCAL AI");
 if(ResidentVoice){
  if(ResidentVoice->IsSpeaking())return TEXT("MIC PAUSED | SPEAKING");
  switch(ResidentGeminiStatus){
   case EMoonfallGeminiStatus::RuntimeOffline:return TEXT("MIC ON | START OLLAMA");
   case EMoonfallGeminiStatus::ModelMissing:return TEXT("MIC ON | CHECK AI SETUP");
   case EMoonfallGeminiStatus::MissingKey:return TEXT("MIC ON | LOCAL AI");
   case EMoonfallGeminiStatus::Auth:
   case EMoonfallGeminiStatus::Quota:return TEXT("MIC ON | LOCAL REPLY");
   case EMoonfallGeminiStatus::Busy:
   case EMoonfallGeminiStatus::CoolingDown:return TEXT("MIC ON | AI WAIT");
   case EMoonfallGeminiStatus::Unavailable:return TEXT("MIC ON | CHECK AI SETUP");
   case EMoonfallGeminiStatus::Timeout:return TEXT("MIC ON | AI TIMEOUT");
   case EMoonfallGeminiStatus::Rejected:
   case EMoonfallGeminiStatus::InvalidReply:return TEXT("MIC ON | LOCAL REPLY");
   default:return TEXT("MIC ON | LOCAL AI");
  }
 }
 return TEXT("F12: NPC voice chat");
}
void AMoonfallHeroPawn::TickResidentVoice(){
 if(!ResidentVoice)return;
 if(!CanUseResidentVoice()||VoiceResident.Get()!=FocusedResident.Get()||!FocusedResident->CanHeroInteract(this)){
  StopResidentVoice();return;
 }
 if(ResidentVoiceAI){
  // Drain and discard queued recognition while the microphone is muted.
  FString Discarded;
  if(!ResidentVoice->Poll(Discarded)){
   StopResidentVoice();bResidentVoiceUnavailable=true;return;
  }
  FString Generated;
  if(!ResidentVoiceAI->Poll(Generated))return;
  if(!CanUseResidentVoice()||VoiceResident.Get()!=FocusedResident.Get()||!FocusedResident->CanHeroInteract(this)){
   StopResidentVoice();return;
  }
  ResidentGeminiStatus=ResidentVoiceAI->GetStatus();
  ResidentVoiceAI.Reset();
  const bool bGenerated=!Generated.IsEmpty();
  ResidentVoiceCaption=bGenerated?Generated:TEXT("I am not sure how to answer. Ask me about my work, news, or quests.");
  if(!ResidentVoice->Speak(ResidentVoiceCaption)){
   StopResidentVoice();bResidentVoiceUnavailable=true;return;
  }
  // Only a successful substantive reply replaces the current conversation
  // source. A failed inference must not resurrect an unrelated native topic.
  if(bGenerated){
   bResidentLastReplyGenerated=true;
   ResidentLastDivineQuestion={};
   ResidentVoiceConversation.Last=MoonfallVoiceDialogue::ETopic::Unknown;
  }
  if(bGenerated&&MoonfallVoiceDialogue::ValidAITextSize(ResidentAIPendingQuestion.Len())){
   const int32 Drop=int32(MoonfallVoiceDialogue::AIHistoryDrop(ResidentAIHistory.Num()));
   if(Drop>0)ResidentAIHistory.RemoveAt(0,Drop);
   FMoonfallLocalDialogueTurn Turn;
   Turn.Question=MoveTemp(ResidentAIPendingQuestion);
   Turn.Reply=Generated;
   ResidentAIHistory.Add(MoveTemp(Turn));
   RememberResidentLocalAI(VoiceResident.Get());
  }
  ResidentAIPendingQuestion.Empty();
  return;
 }
 FString Phrase;
 if(!ResidentVoice->Poll(Phrase)){
  StopResidentVoice();bResidentVoiceUnavailable=true;return;
 }
 if(Phrase.IsEmpty())return;
 HandleResidentPhrase(Phrase);
}
void AMoonfallHeroPawn::HandleResidentPhrase(const FString& Phrase){
 if(!ResidentVoice||ResidentVoiceAI||Phrase.IsEmpty()||Phrase.Len()>512||!CanUseResidentVoice()||VoiceResident.Get()!=FocusedResident.Get()||!FocusedResident->CanHeroInteract(this))return;
 auto* Resident=VoiceResident.Get();
 if(!IsValid(Resident)) {StopResidentVoice();return;}
 using namespace MoonfallVoiceDialogue;
 const FTCHARToUTF8 Utf8(*Phrase);
 const std::string_view Words(Utf8.Get(),Utf8.Length());
 const bool bSceneRequest=IsSceneRequest(Words);
 if(IsPlayerNameQuestion(Words)){
  const FString Name=GetSavedCharacterName(true);
  ResidentVoiceCaption=Name.IsEmpty()?TEXT("I do not know your name."):FString::Printf(TEXT("Your name is %s."),*Name);
  if(!ResidentVoice->Speak(ResidentVoiceCaption)){StopResidentVoice();bResidentVoiceUnavailable=true;}
  return; // Identity lookup does not modify quests, bonds or recall.
 }
 const auto Requested=Topic(Words);
 const auto Kind=ResidentVoiceConversation.Resolve(Requested);
 const bool bFollowUp=Requested==ETopic::FollowUp;
 const auto Mood=Resident->GetEmotionalState(this);
 const auto* DivineCouncil=Cast<AMoonfallDivineCouncil>(Resident->GetOwner());
 // Explicit microphone/save controls always win over lore parsing.
 if(IsValid(DivineCouncil)&&Control(std::string_view(Utf8.Get(),Utf8.Length()))==ETopic::Unknown
     &&Requested!=ETopic::Repeat&&Requested!=ETopic::Recall){
  auto Question=DivineQuestion(std::string_view(Utf8.Get(),Utf8.Length()));
  if(Requested==ETopic::FollowUp&&Question.Kind==EDivineQuestion::None&&!bResidentLastReplyGenerated)
   Question=ResidentLastDivineQuestion;
  if(Question.Kind!=EDivineQuestion::None){
   const FString Native=DivineCouncil->AnswerVoiceLore(Resident,this,Question,bFollowUp);
   if(!Native.IsEmpty()){
    ResidentVoiceCaption=Native;
    if(!ResidentVoice->Speak(ResidentVoiceCaption)){
     StopResidentVoice();bResidentVoiceUnavailable=true;return;
    }
    ResidentLastDivineQuestion=Question;
    ResidentVoiceConversation.Last=ETopic::Unknown;
    bResidentLastReplyGenerated=false;
    return;
   }
  }
 }
 // Only unmatched conversational questions reach the explicitly enabled
 // local model. Deterministic game facts and commands remain native.
 if((bSceneRequest||UseAI(Requested,Kind,bResidentLastReplyGenerated))&&FMoonfallLocalDialogueAI::Enabled()){
  const FString Role=Resident->SocialRole.ToString();
  const FTCHARToUTF8 RoleUtf8(*Role);
  FString Facts;
  if(const auto* Council=Cast<AMoonfallDivineCouncil>(Resident->GetOwner());IsValid(Council)){
   Facts=Council->GetVoiceLore(Resident,this);
   if(Facts.IsEmpty()){StopResidentVoice();return;}
  }else{
   using namespace MoonfallNpcDialogueContext;
   const FString StableId=Resident->bAmbientVisitor||Resident->ResidentId.IsNone()?FString():Resident->ResidentId.ToString();
   const FTCHARToUTF8 OutlookId(*StableId);
   const int32 DangerLevel=Resident->GetLocalRegionalDanger();
   const bool bKnownResident=!Resident->bAmbientVisitor&&SupportsResidentContract(Resident->ResidentId);
   const bool bDeedsKnown=bKnownResident&&IsCompanionPartyRestoreReady();
   const auto Deed=bDeedsKnown?MoonfallWorldPolicy::ResolveResidentMemory(GetResidentDialogueOutcome(Resident->ResidentId),HasResidentContractMemory(Resident->ResidentId)):MoonfallWorldPolicy::ResidentMemory::None;
   const int32 Region=MoonfallLivingSimulation::RegionFromWorldX(Resident->GetActorLocation().X);
   const float Now=GetWorld()->GetTimeSeconds();
   FString Weather=TEXT("unknown");
   if(DangerLevel>=0&&Region>=0&&FMath::IsFinite(Now)&&Now>=0.f)
    Weather=UTF8_TO_TCHAR(MoonfallLivingSimulation::WeatherName(MoonfallLivingSimulation::WeatherFor(Region,MoonfallLivingSimulation::Phase(Now,360.f))));
   // Qualitative facts only; avoid exposing internal IDs, numerical reputation,
   // private player data, hidden quests or unauthored world events.
   Facts=FString::Printf(TEXT("Name: %s. Role: %s. Style: %s. Personal outlook: %s. Mood: %s. Faction disposition: %s. Personal bond: %s. Known past deed: %s. Personal contract: %s. Local danger: %s. Regional weather: %s. Activity: %s. Home: %s."),
      *Resident->DisplayName.ToString().Left(64),*Role.Left(32),
      UTF8_TO_TCHAR(ResidentStyle(std::string_view(RoleUtf8.Get(),RoleUtf8.Length()))),
      UTF8_TO_TCHAR(Outlook(std::string_view(OutlookId.Get(),OutlookId.Length()))),
      UTF8_TO_TCHAR(MoodName(static_cast<int>(Mood))),*Resident->GetSocialDisposition(this).Left(32),
      UTF8_TO_TCHAR(Bond(bKnownResident?Resident->GetBondWithHero(this):101)),
      bDeedsKnown?UTF8_TO_TCHAR(Memory(Deed)):TEXT("unknown"),
      UTF8_TO_TCHAR(Contract(bDeedsKnown?GetResidentQuestState(Resident->ResidentId):-1)),
      UTF8_TO_TCHAR(Danger(DangerLevel)),*Weather,
      *Resident->GetCurrentActivity().Left(80),*Resident->SettlementId.ToString().Left(64));
  }
  const FString CharacterName=GetSavedCharacterName(true);
  if(!CharacterName.IsEmpty())Facts+=FString::Printf(TEXT(" The player character's in-world name is %s. Use that name naturally; do not invent personal history."),*CharacterName);
  auto LocalAI=MakeShared<FMoonfallLocalDialogueAI>();
  // Mute before rendering or scheduling local inference. The native fallback
  // uses Speak while waiting, so a rejected request never strands capture.
  if(!ResidentVoice->PauseForReply()){
   StopResidentVoice();bResidentVoiceUnavailable=true;return;
  }
  // Only an exact explicit scene request can render or send an image. Only the local route is available.
  TArray<uint8> SceneJpeg;
  if(bSceneRequest)SceneJpeg=CaptureMoonfallGeminiScene(Resident);
  if(!CanUseResidentVoice()||VoiceResident.Get()!=FocusedResident.Get()||!FocusedResident->CanHeroInteract(this)){
   StopResidentVoice();return;
  }
  const bool bStarted=(!bSceneRequest||!SceneJpeg.IsEmpty())&&LocalAI->Start(Facts,Phrase,ResidentAIHistory,SceneJpeg);
  if(!bSceneRequest||!SceneJpeg.IsEmpty())ResidentGeminiStatus=LocalAI->GetStatus();
  if(bStarted){
   ResidentAIPendingQuestion=Phrase;
   ResidentVoiceAI=MoveTemp(LocalAI);
   return;
  }
 }
 if(Kind==ETopic::Farewell){StopResidentVoice();return;}
 FString Reply;
 if(bSceneRequest){
  ResidentVoiceCaption=TEXT("I cannot share a view of the surroundings right now.");
  if(!ResidentVoice->Speak(ResidentVoiceCaption)){StopResidentVoice();bResidentVoiceUnavailable=true;}
  return;
 }
 switch(Kind){
  case ETopic::Help:
   Reply=IsValid(DivineCouncil)?TEXT("Ask about Z, Nyra, Morvella, Dom, my family or the council. Say tell me more, repeat, or goodbye."):
      TEXT("Ask about my name, home, feelings, work, news, trust, or quests. Say repeat, tell me more, remember this conversation, or goodbye.");break;
  case ETopic::SaveRecall:{
   // Durable recall only stores authored resident topic codes. Never claim
   // that a generated exchange or divine lore question was saved.
   if(bResidentLastReplyGenerated||ResidentLastDivineQuestion.Kind!=EDivineQuestion::None){
    Reply=TEXT("I can remember ordinary topics such as work or news, but I cannot save this conversation.");
    break;
   }
   const auto Memory=FindResidentVoiceRecall(Resident);
   Reply=!Rememberable(Memory.Last)?TEXT("We have not discussed a topic to remember yet."):
      UpdateSavedResidentVoiceTopic(Resident,Memory.Last,Memory.Topics)?TEXT("I will remember our ordinary conversation topics when you return."):
      TEXT("I cannot save this memory right now. We can still talk.");
   break;
  }
  case ETopic::Forget:{
   ClearResidentAIContext();
   ForgetResidentLocalAI(Resident);
   const bool bHadSaved=!Resident->bAmbientVisitor&&SupportsResidentContract(Resident->ResidentId)
       &&ResidentVoiceSavedTopics.Contains(Resident->ResidentId);
   const bool bForgot=!bHadSaved||UpdateSavedResidentVoiceTopic(Resident,ETopic::Unknown);
   ForgetResidentVoiceTopic(Resident);
   ResidentVoiceConversation={};
   ResidentVoiceCaption.Empty();
   Reply=bForgot?TEXT("I will leave our previous conversation behind."):
      TEXT("I cleared the current conversation, but the saved topic could not be removed. Please try again.");
   break;
  }
  case ETopic::Recall:{
   const auto Memory=FindResidentVoiceRecall(Resident);
   const unsigned Mask=Memory.Topics;
   if(Mask&&(Mask&(Mask-1u))){
    TArray<FString> Topics;
    const TCHAR* Labels[]={TEXT("local news"),TEXT("my work"),TEXT("trust"),TEXT("quests"),TEXT("my identity"),TEXT("my home"),TEXT("my feelings")};
    for(int32 I=0;I<7;++I)if(Mask&(1u<<I))Topics.Add(Labels[I]);
    Reply=TEXT("We have spoken about ")+FString::Join(Topics,TEXT(", "))+TEXT(".");
    break;
   }
   switch(Memory.Last){
    case ETopic::News:Reply=TEXT("We spoke about local news.");break;
    case ETopic::Work:Reply=TEXT("We spoke about my work.");break;
    case ETopic::Trust:Reply=TEXT("We spoke about trust.");break;
    case ETopic::Quest:Reply=TEXT("We spoke about quests.");break;
    case ETopic::Identity:Reply=TEXT("You asked about who I am.");break;
    case ETopic::Place:Reply=TEXT("We spoke about my home.");break;
    case ETopic::Mood:Reply=TEXT("You asked how I was feeling.");break;
    default:Reply=TEXT("I do not recall a previous topic.");break;
   }
   break;
  }
  case ETopic::Repeat:
   Reply=ResidentVoiceCaption.IsEmpty()?TEXT("I have not spoken yet."):ResidentVoiceCaption;
   break;
  case ETopic::Identity:
   Reply=FString::Printf(TEXT("I am %s, a %s."),*Resident->DisplayName.ToString(),*Resident->SocialRole.ToString());
   break;
  case ETopic::Place:
   Reply=Resident->SettlementId.IsNone()?TEXT("I am traveling at present."):FString::Printf(TEXT("My home is %s."),*Resident->SettlementId.ToString());
   break;
  case ETopic::Mood:
   switch(Mood){
    case EMoonfallNpcMood::Uneasy:Reply=TEXT("Something feels wrong today.");break;
    case EMoonfallNpcMood::Afraid:Reply=TEXT("I am frightened. I hope the danger passes soon.");break;
    case EMoonfallNpcMood::Vigilant:Reply=TEXT("I am keeping watch. We cannot afford carelessness.");break;
    case EMoonfallNpcMood::Wary:Reply=TEXT("I am keeping my guard up.");break;
    case EMoonfallNpcMood::Resentful:Reply=TEXT("I have not forgotten what has happened.");break;
    case EMoonfallNpcMood::Warm:Reply=TEXT("I am glad to see a familiar face.");break;
    case EMoonfallNpcMood::Loyal:Reply=TEXT("You have my trust, traveler.");break;
    default:Reply=TEXT("Things are calm for now.");break;
   }
   break;
  case ETopic::Thanks:
   Reply=Mood==EMoonfallNpcMood::Resentful?TEXT("Very well."):TEXT("You are welcome, traveler.");
   break;
  case ETopic::Greeting:
   Reply=Resident->LastSpokenLine.IsEmpty()?Resident->Greeting.ToString():Resident->LastSpokenLine.ToString();
   if(Reply.IsEmpty())Reply=TEXT("Greetings, traveler.");
   if(Mood==EMoonfallNpcMood::Resentful||Mood==EMoonfallNpcMood::Wary)Reply=TEXT("Speak carefully, traveler.");
   else if(Mood==EMoonfallNpcMood::Warm||Mood==EMoonfallNpcMood::Loyal){
    const FString Name=GetSavedCharacterName(false);
    Reply=Name.IsEmpty()?TEXT("It is good to see you again, friend."):FString::Printf(TEXT("It is good to see you again, %s."),*Name);
   }
   break;
  case ETopic::News:
   Reply=Resident->LastAmbientNewsLine.IsEmpty()?TEXT("I have no news to share right now."):Resident->LastAmbientNewsLine.ToString();
   if(bFollowUp&&!Resident->LastAmbientBanterLine.IsEmpty())Reply+=TEXT(" ")+Resident->LastAmbientBanterLine.ToString();
   break;
  case ETopic::Work:
   Reply=FString::Printf(TEXT("My role is %s. Currently: %s."),*Resident->SocialRole.ToString(),*Resident->GetCurrentActivity());
   break;
  case ETopic::Trust:
   Reply=FString::Printf(TEXT("My disposition is %s. Your trust with me is %d."),*Resident->GetSocialDisposition(this),Resident->GetBondWithHero(this));
   break;
  case ETopic::Quest:
   if(!SupportsResidentContract(Resident->ResidentId))Reply=TEXT("Ask through the quest menu for any available tasks.");
   else switch(GetResidentQuestState(Resident->ResidentId)){
    case 0:Reply=FString::Printf(TEXT("I need %d salvage. Use the menu to accept."),Resident->GetContractSalvageCost());break;
    case 1:Reply=FString::Printf(TEXT("You have %d of %d salvage. Use the menu to turn it in."),Salvage,Resident->GetContractSalvageCost());break;
    default:Reply=TEXT("Your contract is complete.");break;
   }
   break;
  default:Reply=bFollowUp?TEXT("I have nothing further to add right now. Ask me another question."):
      TEXT("Ask me about myself, my home, news, work, feelings, trust, or quests.");break;
 }
 // The microphone never dispatches a menu choice or modifies world state.
 // Leave all explicit quest, moral and transaction confirmations intact.
 ResidentVoiceCaption=Reply.Left(512);
 if(!ResidentVoice->Speak(ResidentVoiceCaption)){
  StopResidentVoice();bResidentVoiceUnavailable=true;
  return;
 }
 // Courtesy, help, recall, repeat and unrecognized speech preserve the
 // last substantive source; explicit forgetting clears all context above.
 if(Rememberable(Kind)){bResidentLastReplyGenerated=false;ResidentLastDivineQuestion={};}
 ResidentVoiceConversation.Record(Kind);
 RememberResidentVoiceTopic(Resident,Kind);
}
void AMoonfallHeroPawn::CloseResidentContext() {
 StopResidentVoice();
 // Never depend on actor lifetime for menu cleanup: streaming or destruction
 // can invalidate the NPC pointer without closing the active input modal.
 if (!bResidentContextOpen && !FocusedResident.IsValid()) return;
 OceanRecipePage = -1;
 bResidentMerchantMenu=false;bResidentVaultMenu=false;bVaultWithdraw=false;VaultSelection=0;
 MerchantSellIndex=0;MerchantSellCode=0;
 MerchantTradeMode=0;MerchantStockIndex=0;MerchantBuybackIndex=0;
 ClearMerchantConfirmation();
 bResidentContextOpen = false;
 bResidentMoralMenu=false;PendingResidentMoralChoice=INDEX_NONE;
 FocusedResident.Reset();
 SwordBuffer.Clear();
 // Return cursor ownership to whichever native modal is still active.
 // The Atlas must keep its cursor if streaming closes a dialogue.
 if (APlayerController* PC = Cast<APlayerController>(Controller))
  PC->bShowMouseCursor = bOptionsOpen || bInventoryOpen || bAtlasOpen;
 ResidentContextSelection = 0;
 bResidentCompanionMenu=false;bResidentCompanionTalents=false;bResidentCompanionTraining=false;bResidentCompanionGear=false;
 bResidentTurnInPending = false;
 ResidentTurnInConfirmUntil = 0.f;
 ResidentTurnInConfirmAfter = 0.f;
 ResidentFeedbackMessage.Empty();
 ResidentFeedbackUntil = 0.f;
 OnResidentContextClosed();
}
void AMoonfallHeroPawn::OpenFocusedResidentContext() {
 if(StepMasterMenuFocusVertical(-1))return;
 if (bTalentWebOpen) { TalentMove(0,-1); return; }
 // One controller D-pad Up mapping serves modal navigation and the NPC menu.
 // Never acquire an NPC target behind the open Atlas.
 if (bOptionsOpen || bInventoryOpen || bAtlasOpen) { OptionsUp(); return; }
 if (!GetWorld() || Health <= 0.f || !FMath::IsFinite(Health) || IsActorBeingDestroyed()) return;
 if (bResidentContextOpen) {
  // Do not select another resident behind a stale conversation.
  if (!FocusedResident.IsValid() || !FocusedResident->CanHeroInteract(this)) {
   CloseResidentContext();
   return;
  }
  ResidentContextSelection = (ResidentContextSelection + GetResidentContextRowCount() - 1) % GetResidentContextRowCount();
  bResidentTurnInPending = false;
  return;
 }
 AMoonfallWorldNPC* Resident = GetNearestResidentNPC();
 // D-pad Up is NPC interaction when no menu is active. It must not
 // unexpectedly open talents during travel or combat with no nearby NPC.
 if (!IsValid(Resident) || !Resident->CanHeroInteract(this)) {
  return;
 }
 // A conversation must cancel any queued swing before taking input.
 if(Fishing.Stage!=MoonfallFishing::EStage::Idle)CancelFishingWithFeedback();
 DodgeBuffer.Clear();
 BufferedDodgeDirection = FVector::ZeroVector;
 SwordBuffer.Clear();
 ReleaseBackpackPointer();
 FocusedResident = Resident;
 bResidentMoralMenu=false;PendingResidentMoralChoice=INDEX_NONE; bResidentContextOpen = true; NotifyGuardModalEntry(this);
    OceanRecipePage = -1;
 bResidentTurnInPending = false;
 if (APlayerController* PC = Cast<APlayerController>(Controller)) {
  PC->bShowMouseCursor = true;
 }
 ResidentContextSelection = 0;
 bResidentCompanionMenu=false;bResidentCompanionTalents=false;bResidentCompanionTraining=false;bResidentCompanionGear=false;
 OnResidentContextOpened(Resident, Resident->DisplayName,
     GetResidentQuestState(Resident->ResidentId), Resident->GetContractSalvageCost());
}
void AMoonfallHeroPawn::CastRightMouse() {
 if(GetMasterMenuFocusPage()!=INDEX_NONE)return;
 if(IsRunePanelOpen())return;
 if(BackpackPointerOwner.IsValid()&&CanUseBackpackPointer())return;
 ClearRingNavigationFocus();
 ClearRingPointerDrag();
 if (bTalentWebOpen) return;
 // The map owns right-clicks; never hit-test NPCs behind the Atlas.
 if (bAtlasOpen) return;
 if (bInventoryOpen) {
  if (!HasVisibleInventoryPointerSurface(Controller)) return;
  if (HandleSpellBookPointer() || bSpellBookOpen) return;
  if (HitTestInventorySortButton()) {CycleInventoryRarityFilter();return;}
  if (HitTestInventoryEquipButton()) return;
  const int32 RingIndex=HitTestInventoryRingStrip();
  if(RingIndex!=INDEX_NONE)return; // Worn-slot clicks never remove gear implicitly.
  const int32 HitIndex = HitTestInventoryRow();
  if (HitIndex != INDEX_NONE) {
   InventorySelection = HitIndex;
   EquipInventoryItem(HitIndex);
  }
  return;
 }
 if (bResidentContextOpen) { CloseResidentContext(); return; }
 if (Health <= 0.f || bOptionsOpen || bInventoryOpen || bAtlasOpen || !GetWorld()) return;
 if (!FMath::IsFinite(Health) || IsActorBeingDestroyed()) return;
 // WoW-style mouse pointer selection when a cursor is visible, or
 // AC-like central aim selection when using hidden-cursor mouse look.
 FHitResult Hit;
 bool bHit = false;
 if (APlayerController* PC = Cast<APlayerController>(Controller)) {
  if (PC->bShowMouseCursor) {
   bHit = PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit);
  } else {
   FVector Eye;
   FRotator ViewRotation;
   PC->GetPlayerViewPoint(Eye, ViewRotation);
   FCollisionQueryParams Params(SCENE_QUERY_STAT(MoonfallNPCContext), false);
   Params.AddIgnoredActor(this);
   bHit = GetWorld()->LineTraceSingleByChannel(
       Hit, Eye, Eye + ViewRotation.Vector() * 500.f, ECC_Visibility, Params);
  }
 }
 if (bHit) {
  if (AMoonfallWorldNPC* Resident = Cast<AMoonfallWorldNPC>(Hit.GetActor())) {
   // A click on a civilian is never converted to a spell, even when too far.
   if (Resident->CanHeroInteract(this)) {
    // Right-click dialogue must cancel queued sword attacks immediately,
    // just like the controller/D-pad dialogue entry path.
    if(Fishing.Stage!=MoonfallFishing::EStage::Idle)CancelFishingWithFeedback();
    DodgeBuffer.Clear();
    BufferedDodgeDirection = FVector::ZeroVector;
    SwordBuffer.Clear();
    ReleaseBackpackPointer();
    FocusedResident = Resident;
    bResidentMoralMenu=false;PendingResidentMoralChoice=INDEX_NONE; bResidentContextOpen = true;    NotifyGuardModalEntry(this);
    OceanRecipePage = -1;
    bResidentTurnInPending = false;
       if (APlayerController* PC = Cast<APlayerController>(Controller)) {
        PC->bShowMouseCursor = true;
    }
    ResidentContextSelection = 0;
 bResidentCompanionMenu=false;bResidentCompanionTalents=false;bResidentCompanionTraining=false;bResidentCompanionGear=false;
    OnResidentContextOpened(Resident, Resident->DisplayName,
        GetResidentQuestState(Resident->ResidentId), Resident->GetContractSalvageCost());
   } else {
    OnResidentQuestFeedback(FText::FromString(TEXT("Move closer to interact.")), false);
   }
   return;
  }
 }
 // Only an existing bobber target claims right-click fishing.
 if (TryMouseFishingAction()) return;
 // All other right clicks retain right-hand attack behavior.
 CastRight();
}
int32 AMoonfallHeroPawn::GetRingPointerDragCode() const
{
 if(RingDragCode<=0||!CanEditEquippedRings()||!HasVisibleInventoryPointerSurface(Controller)
     ||RingDragInventoryRevision!=EquipmentInventoryRevision
     ||RingDragLoadoutFingerprint!=GetEquipmentLoadoutFingerprint())return 0;
 return RingDragCode;
}

bool AMoonfallHeroPawn::CanDropDraggedRingOnFinger(int32 FingerIndex) const
{
 const int32 Code=GetRingPointerDragCode();
 if(Code<=0)return false;
 const int32 Target=MoonfallEquipmentLayout::RingSlot(FingerIndex);
 if(Target<0||Target>=MoonfallEquipmentLayout::ActiveSlotCount)return false;
 // The drag identity and both revisions are checked above on every call.
 // Zero means not evaluated, 1 allowed, -1 rejected. Release still revalidates.
 int8& Cached=RingDragTargetCache[FingerIndex];
 if(Cached!=0)return Cached>0;
 MoonfallEquipmentLayout::FFullLoadout Worn{},Next{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot)Worn[Slot]=GetRawEquipmentSlotCode(Slot);
 if(RingDragBagIndex!=INDEX_NONE){
  if(!InventoryItemCodes.IsValidIndex(RingDragBagIndex)||InventoryItemCodes[RingDragBagIndex]!=Code)return false;
  const bool Allowed=MoonfallEquipmentLayout::TryAssignFullRing(Code,Target,Worn,
      MoonfallEquipmentLayout::ActiveSlotCount,false,InventoryItemCodes,Next);
  Cached=Allowed?1:-1;
  return Allowed;
 }
 const int32 From=MoonfallEquipmentLayout::RingSlot(RingDragFingerIndex);
 if(From<0||Worn[From]!=Code)return false;
 const bool Allowed=MoonfallEquipmentLayout::TryMoveFullRing(From,Target,Worn,
     MoonfallEquipmentLayout::ActiveSlotCount,false,InventoryItemCodes,Next);
 Cached=Allowed?1:-1;
 return Allowed;
}

void AMoonfallHeroPawn::ClearRingPointerDrag()
{
 RingDragBagIndex=RingDragFingerIndex=INDEX_NONE;
 RingDragCode=0;
 RingDragInventoryRevision=0;
 RingDragLoadoutFingerprint=0;
 RingDragTargetCache.fill(0);
}

void AMoonfallHeroPawn::BeginRingPointerDrag(int32 BagIndex,int32 FingerIndex)
{
 ClearRingPointerDrag();
 if(!CanEditEquippedRings())return;
 const int32 Slot=MoonfallEquipmentLayout::RingSlot(FingerIndex);
 const int32 Code=InventoryItemCodes.IsValidIndex(BagIndex)?InventoryItemCodes[BagIndex]:
     Slot>=0?GetEquipmentSlotCode(Slot):0;
 if(!MoonfallEquipmentLayout::IsRingSlot(MoonfallEquipmentLayout::DecodeFullItem(Code).Slot)
     ||!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
         MoonfallEquipmentLayout::EInventoryOperation::Equip))return;
 RingDragBagIndex=BagIndex;
 RingDragFingerIndex=FingerIndex;
 RingDragCode=Code;
 RingDragInventoryRevision=EquipmentInventoryRevision;
 RingDragLoadoutFingerprint=GetEquipmentLoadoutFingerprint();
}

void AMoonfallHeroPawn::ReleaseInventoryPointer()
{
 bInventoryScrollbarDragging = false;
 const int32 BagIndex=RingDragBagIndex,FingerIndex=RingDragFingerIndex,Code=RingDragCode;
 const uint32 Revision=RingDragInventoryRevision;
 const uint64 Fingerprint=RingDragLoadoutFingerprint;
 ClearRingPointerDrag();
 if(Code<=0||!CanEditEquippedRings()||!HasVisibleInventoryPointerSurface(Controller)
     ||Revision!=EquipmentInventoryRevision||Fingerprint!=GetEquipmentLoadoutFingerprint())return;
 const int32 Target=HitTestInventoryRingStrip();
 if(BagIndex!=INDEX_NONE){
  if(Target!=INDEX_NONE&&InventoryItemCodes.IsValidIndex(BagIndex)&&InventoryItemCodes[BagIndex]==Code)
   EquipInventoryRing(BagIndex,Target);
 }else if(FingerIndex!=INDEX_NONE){
  if(GetEquipmentSlotCode(MoonfallEquipmentLayout::RingSlot(FingerIndex))!=Code)return;
  if(Target!=INDEX_NONE){
   if(Target!=FingerIndex)MoveEquippedRing(FingerIndex,Target);
  }else if(HitTestInventoryBagDropSurface()){
   UnequipRing(FingerIndex); // The existing bag retains the physical copy.
  }
 }
}

bool AMoonfallHeroPawn::CanTradeNewMerchantStock() const {
 const auto* Resident=FocusedResident.Get();
 const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
 return IsValid(Resident)&&(Resident->SocialRole==FName(TEXT("Merchant"))||(IsValid(Mode)&&Mode->IsCivicMarketBroker(Resident)));
}
bool AMoonfallHeroPawn::CanOpenCoinMerchant() const {
 const auto* Resident=FocusedResident.Get();
 const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
 return bResidentContextOpen&&IsValid(Resident)&&!Resident->bAmbientVisitor&&IsNamedMoonfallResident(Resident->ResidentId)
  &&(CanTradeNewMerchantStock()||(IsValid(Mode)&&Mode->IsCivicMarketBroker(Resident,false)&&GetMerchantBuybackHistory().Count>0))
  &&!Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
  &&HasAuthority()&&GetWorld()&&!GetWorld()->IsPaused()&&bWorldProgressInitialized
  &&!bPersistentSaveWritesBlocked&&!bWorldProgressLoadInProgress;
}
void AMoonfallHeroPawn::SelectMerchantSaleItem(int32 Direction) {
 const int32 Count=InventoryItemCodes.Num();
 if(Count<=0){MerchantSellIndex=0;MerchantSellCode=0;return;}
 MerchantSellIndex=FMath::Clamp(MerchantSellIndex,0,Count-1);
 MerchantSellIndex=(MerchantSellIndex+FMath::Clamp(Direction,-1,1)+Count)%Count;
 MerchantSellCode=InventoryItemCodes[MerchantSellIndex];
}
int64 AMoonfallHeroPawn::GetMerchantSaleQuote() const {
 if(!CanOpenCoinMerchant()||!CanTradeNewMerchantStock()||!bResidentMerchantMenu||!InventoryItemCodes.IsValidIndex(MerchantSellIndex)
    ||InventoryItemCodes[MerchantSellIndex]!=MerchantSellCode) return 0;
 MoonfallEquipmentLayout::FFullLoadout Worn{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot) Worn[Slot]=GetRawEquipmentSlotCode(Slot);
 if(!MoonfallEquipmentLayout::CanRemoveFullCopy(MerchantSellCode,Worn,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes)) return 0;
 const auto Item=MoonfallEquipmentLayout::DecodeFullItem(MerchantSellCode);
 return MoonfallMoney::GearSalePrice(Item.Tier,Item.Rarity,Item.Trait);
}
FString AMoonfallHeroPawn::GetMerchantSaleItemText() const {
 if(!InventoryItemCodes.IsValidIndex(MerchantSellIndex)||InventoryItemCodes[MerchantSellIndex]!=MerchantSellCode)return TEXT("No selected item; browse bag");
 return FString::Printf(TEXT("%d/%d %s"),MerchantSellIndex+1,InventoryItemCodes.Num(),*InventoryDisplay::Describe(MerchantSellCode));
}
bool AMoonfallHeroPawn::SellMerchantItem() {
 if(!HasAlignedInventoryInstances())return false;
 if(MerchantTradeMode!=0||!IsMerchantConfirmationCurrent()||FPlatformTime::Seconds()<MerchantConfirmAfter)return false;
 const auto* Resident=FocusedResident.Get();
 if(!CanOpenCoinMerchant()||!bResidentMerchantMenu||!IsValid(Resident)||!Resident->CanHeroInteract(this)
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI()
    ||bEquipmentCraftInProgress||bTalentAllocationInProgress||bEquipBestInProgress||bMerchantSaleInProgress||bWorldProgressSaveInProgress) return false;
 const int64 Price=GetMerchantSaleQuote();
 MoonfallMoney::FWallet Candidate{WalletCopper};
 if(!Candidate.Credit(Price))return false;
 TGuardValue<bool> SaleGuard(bMerchantSaleInProgress,true);
 const int64 PreviousWallet=WalletCopper;
 const int32 Index=MerchantSellIndex,Code=MerchantSellCode;
 if(HasSocketedBagItem(Index)||IsExplicitlyWornBagItem(Index))return false;
 const FName MerchantId=Resident->ResidentId;
 const auto PreviousHistory=GetMerchantBuybackHistory();
 auto NextHistory=PreviousHistory;
 if(!NextHistory.Push(Code,Price))return false;
 MerchantBuybackRecords.Add(MerchantId,NextHistory);
 const int64 RemovedInstanceId=BagInstanceIds[Index];
 BagInstanceIds.RemoveAt(Index);
 InventoryItemCodes.RemoveAt(Index);
 WalletCopper=Candidate.Copper;
 MarkEquipmentInventoryDirty();
 if(!SaveWorldProgress()){
  BagInstanceIds.Insert(RemovedInstanceId,Index);
  InventoryItemCodes.Insert(Code,Index);
  WalletCopper=PreviousWallet;
  if(PreviousHistory.Count)MerchantBuybackRecords.Add(MerchantId,PreviousHistory);else MerchantBuybackRecords.Remove(MerchantId);
  MarkEquipmentInventoryDirty();
  return false;
 }
 ReconcileRemovedInventorySelection(Index);
 MerchantBuybackIndex=0;
 SelectMerchantSaleItem(0);
 return true;
}
int32 AMoonfallHeroPawn::GetMerchantStockCount() const {
 return MoonfallEquipmentLayout::ActiveSlotCount+1+MoonfallOmniattack::MagicalVendorCount(MerchantStockLevel);
}
int32 AMoonfallHeroPawn::GetMerchantStockCode() const {
 const int32 Count=MoonfallEquipmentLayout::ActiveSlotCount;
 const int32 Tier=MoonfallMoney::VendorTier(MerchantStockLevel);
 if(MerchantStockIndex<0||MerchantStockIndex>=GetMerchantStockCount()||Tier<=0)return 0;
 if(MerchantStockIndex>Count){
  const int Rarity=MerchantStockIndex-Count;
  return MoonfallEquipmentLayout::EncodeFullItem(0,3,Rarity,Tier);
 }
 if(MerchantStockIndex<Count)return MoonfallEquipmentLayout::EncodeFullItem(MerchantStockIndex,0,0,Tier);
 const int32 Slot=MoonfallMoney::SpecialtySlot(MerchantStockFaction);
 const int32 Rarity=MoonfallMoney::SpecialtyRarity(MerchantStockLevel,MerchantStockStanding);
 return MoonfallEquipmentLayout::EncodeFullItem(Slot<Count?Slot:2,Rarity?MoonfallMoney::SpecialtyTrait(MerchantStockFaction):0,Rarity,Tier);
}
int32 AMoonfallHeroPawn::GetMerchantChronicleRegime() const {
 if(!CanOpenCoinMerchant())return 0;
 const auto* Resident=FocusedResident.Get();
 if(!IsValid(Resident)||Resident->SettlementId.IsNone()||Resident->AuthoredHomeLocation.ContainsNaN()
    ||MoonfallLivingSimulation::RegionFromWorldX(Resident->AuthoredHomeLocation.X)<0)return 0;
 return MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,
    static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask))
    ?RecordedChronicleEnding:0;
}
int32 AMoonfallHeroPawn::GetMerchantDiplomaticDiscount() const {
 if(GetMerchantChronicleRegime()==0)return 0;
 const auto* Resident=FocusedResident.Get();
 if(!IsValid(Resident))return 0;
 return MoonfallLivingSimulation::RegionalTradePrivilege(RegionalTreatyMask,
    MoonfallLivingSimulation::RegionFromWorldX(Resident->AuthoredHomeLocation.X));
}
int32 AMoonfallHeroPawn::GetMerchantSupplyPercent() const {
 const int32 Regime=GetMerchantChronicleRegime();
 const auto* Resident=FocusedResident.Get();
 const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
 // Regional shortage prices use the same authored-home scope as local
 // market dialogue; sanctuary and Crossroads shops are not road provinces.
 if(!CanOpenCoinMerchant()||!IsValid(Resident)||!IsValid(Mode)
    ||Resident->SettlementId.IsNone()||Resident->SettlementId==FName(TEXT("Firstlight"))
    ||Resident->AuthoredHomeLocation.ContainsNaN()||Resident->AuthoredHomeLocation.Y>-1800.f)return 100;
 const int32 Zone=MoonfallLivingSimulation::RegionFromWorldX(Resident->AuthoredHomeLocation.X);
 if(Zone<0||Zone>=MoonfallLivingSimulation::RegionCount)return 100;
 return MoonfallLivingSimulation::SupplyPricePercent(MoonfallLivingSimulation::MarketSupply(
   Zone,Regime,Mode->GetRegionalDanger(Zone),Regime?RegionalTreatyMask:0,Mode->GetRegionalTradeStrain(Zone)));
}
FString AMoonfallHeroPawn::GetMerchantStandingText() const {
 const int32 Percent=MoonfallMoney::ReputationPricePercent(MerchantStockStanding);
 const int32 Regime=GetMerchantChronicleRegime();
 const int32 Privilege=GetMerchantDiplomaticDiscount();
 const int32 Supply=GetMerchantSupplyPercent();
 if(Supply>100)return FString::Printf(TEXT("Supply +%d%% | Pact -%d%%"),Supply-100,Privilege);
 if(Privilege>0)return FString::Printf(TEXT("Faction %d%% | Pact -%d%% | %s"),
    Percent,Privilege,Regime==1?TEXT("Relief -10%"):Regime==2?TEXT("Levy +10%"):TEXT("Neutral"));
 // Show both modifiers in the existing status line; the exact rounded
 // copper quote remains authoritative in the confirmation.
 if(Regime==1||Regime==2)
  return FString::Printf(TEXT("Faction %d%% | %s"),Percent,
    Regime==1?TEXT("Relief -10%"):TEXT("Levy +10%"));
 return Percent<100?FString::Printf(TEXT("Faction discount %d%%"),100-Percent):
  Percent>100?FString::Printf(TEXT("Faction surcharge %d%%"),Percent-100):FString(TEXT("Standard prices"));
}
bool AMoonfallHeroPawn::IsMerchantSpecialtySelected() const {
 return MerchantTradeMode==1&&MerchantStockIndex==MoonfallEquipmentLayout::ActiveSlotCount;
}
int64 AMoonfallHeroPawn::GetMerchantSpecialtyWait() const {
 if(!MerchantRestockUtc.IsValidIndex(MerchantStockFaction))return -1;
 const int64 Deadline=MerchantRestockUtc[MerchantStockFaction];
 const int64 Now=FDateTime::UtcNow().ToUnixTimestamp();
 if(!MoonfallMoney::ValidRestock(Deadline)||Now<=0||Now>MoonfallMoney::MaxUtc-MoonfallMoney::RestockSeconds)return -1;
 return Deadline>Now?Deadline-Now:0;
}
const MoonfallMoney::FBuybackHistory& AMoonfallHeroPawn::GetMerchantBuybackHistory() const {
 static const MoonfallMoney::FBuybackHistory Empty{};
 const auto* Resident=FocusedResident.Get();
 const auto* History=IsValid(Resident)?MerchantBuybackRecords.Find(Resident->ResidentId):nullptr;
 return History?*History:Empty;
}
int32 AMoonfallHeroPawn::GetMerchantBuybackCode() const {
 return GetMerchantBuybackHistory().Get(MerchantBuybackIndex).Code;
}
MoonfallMoney::FMarketQuote AMoonfallHeroPawn::GetMerchantMarketQuote(int32 Code) const {
 if(!CanOpenCoinMerchant()||!CanTradeNewMerchantStock()||!bResidentMerchantMenu||MerchantTradeMode!=1)return {};
 if(IsMerchantSpecialtySelected()&&GetMerchantSpecialtyWait()!=0)return {};
 const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Code);
 if(!Item.IsValid())return {};
 return MoonfallMoney::MarketQuote(Item.Tier,Item.Rarity,Item.Trait,MerchantStockStanding,
    GetMerchantSupplyPercent(),GetMerchantDiplomaticDiscount(),GetMerchantChronicleRegime());
}
int64 AMoonfallHeroPawn::GetMerchantTradeQuote() const {
 if(!CanOpenCoinMerchant()||!bResidentMerchantMenu)return 0;
 if(MerchantTradeMode==0)return GetMerchantSaleQuote();
 if(MerchantTradeMode==2){
  const auto Entry=GetMerchantBuybackHistory().Get(MerchantBuybackIndex);
  return ValidMoonfallItemCode(Entry.Code)&&MoonfallMoney::Valid(Entry.Price)?Entry.Price:0;
 }
 if(MerchantTradeMode!=1)return 0;
 return GetMerchantMarketQuote(GetMerchantStockCode()).Price;
}
FString AMoonfallHeroPawn::GetMerchantTradeItemText() const {
 if(MerchantTradeMode==0)return GetMerchantSaleItemText();
 const int32 Code=MerchantTradeMode==1?GetMerchantStockCode():GetMerchantBuybackCode();
 if(!MoonfallEquipmentLayout::DecodeFullItem(Code).IsValid())return TEXT("No item available");
 const FString Prefix=MerchantTradeMode==2?FString::Printf(TEXT("%d/%d "),MerchantBuybackIndex+1,GetMerchantBuybackHistory().Count):
  (IsMerchantSpecialtySelected()?FString(TEXT("Special: ")):FString::Printf(TEXT("%d/%d "),MerchantStockIndex+1,GetMerchantStockCount()));
 const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Code);
 return Prefix+(Item.Slot==0?GetWeaponItemLabel(Code)+TEXT(" | "):FString())+InventoryDisplay::Describe(Code);
}
FString AMoonfallHeroPawn::GetMerchantTradeQuoteText() const {
 if(IsMerchantSpecialtySelected()){
  const int64 Wait=GetMerchantSpecialtyWait();
  if(Wait<0)return TEXT("Stock unavailable");
  if(Wait>0)return FString::Printf(TEXT("Restock in %lld min"),static_cast<long long>((Wait+59)/60));
 }
 const int64 Price=GetMerchantTradeQuote();
 if(Price<=0)return TEXT("Unavailable");
 const MoonfallMoney::FWallet Quote{Price};
 return FString::Printf(TEXT("%lldg %llds %lldc"),static_cast<long long>(Quote.Gold()),static_cast<long long>(Quote.Silver()),static_cast<long long>(Quote.LooseCopper()));
}
void AMoonfallHeroPawn::ClearMerchantConfirmation() {
 PendingBagUpgradeCapacity=0;BagUpgradeConfirmAfter=0.0;PendingBagUpgradeWallet=-1;
 PendingVaultCode=0;PendingVaultIndex=-1;PendingVaultRevision=0;PendingVaultLoadout=0;VaultConfirmAfter=0.0;bPendingVaultWithdraw=false;
 bMerchantConfirmPending=false;MerchantConfirmMode=-1;MerchantConfirmCode=0;
 MerchantConfirmIndex=-1;MerchantConfirmPrice=0;MerchantConfirmRevision=0;MerchantConfirmAfter=0.0;MerchantConfirmLoadout=0;
 MerchantConfirmWallet=-1;MerchantConfirmResident=NAME_None;
}
bool AMoonfallHeroPawn::IsMerchantConfirmationCurrent() const {
 const auto* Resident=FocusedResident.Get();
 if(bWorldProgressSaveInProgress||!bMerchantConfirmPending||!CanOpenCoinMerchant()||!bResidentMerchantMenu||bResidentVaultMenu
    ||!IsValid(Resident)||!Resident->CanHeroInteract(this)||MerchantConfirmResident!=Resident->ResidentId
    ||MerchantConfirmWallet!=WalletCopper||!FMath::IsFinite(Health)||Health<=0.f
    ||IsRecentlyInCombatForAmbientAI()||MerchantConfirmLoadout!=GetEquipmentLoadoutFingerprint())return false;
 const int32 Code=MerchantTradeMode==0?MerchantSellCode:MerchantTradeMode==1?GetMerchantStockCode():GetMerchantBuybackCode();
 const int32 Index=MerchantTradeMode==0?MerchantSellIndex:MerchantTradeMode==1?MerchantStockIndex:MerchantBuybackIndex;
 const MoonfallMoney::FTradeIntent Pending{MerchantConfirmMode,MerchantConfirmCode,MerchantConfirmIndex,MerchantConfirmPrice,MerchantConfirmRevision};
 const MoonfallMoney::FTradeIntent Current{MerchantTradeMode,Code,Index,GetMerchantTradeQuote(),EquipmentInventoryRevision};
 if(!Pending.Matches(Current))return false;
 MoonfallMoney::FWallet Candidate{WalletCopper};
 return MerchantTradeMode==0?Candidate.Credit(Current.Price):(HasBagRoom()&&Candidate.Debit(Current.Price));
}
FString AMoonfallHeroPawn::GetMerchantTradeStatusText() const {
 if(IsMerchantConfirmationCurrent())return TEXT("Review item and price; confirm or go back");
 if(IsRecentlyInCombatForAmbientAI())return TEXT("Trading unavailable in combat");
 if(!CanTradeNewMerchantStock()&&MerchantTradeMode!=2)return TEXT("Market closed; buyback only");
 const int64 Price=GetMerchantTradeQuote();
 if(Price<=0)return MerchantTradeMode==0?TEXT("No spare sellable copy selected"):TEXT("Item unavailable");
 MoonfallMoney::FWallet Candidate{WalletCopper};
 if(MerchantTradeMode==0){
  if(!Candidate.Credit(Price))return TEXT("Wallet full or invalid");
 }else{
  if(!HasBagRoom())return TEXT("Bag full");
  if(!Candidate.Debit(Price))return TEXT("Insufficient coins");
 }
 return MerchantTradeMode==1?GetMerchantStandingText():FString(TEXT("Ready to review trade"));
}
bool AMoonfallHeroPawn::BuyMerchantItem() {
 if(!HasAlignedInventoryInstances())return false;
 if(!IsMerchantConfirmationCurrent()||FPlatformTime::Seconds()<MerchantConfirmAfter)return false;
 const auto* Resident=FocusedResident.Get();
 if(!CanOpenCoinMerchant()||!bResidentMerchantMenu||!IsValid(Resident)||!Resident->CanHeroInteract(this)
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI()
    ||bEquipmentCraftInProgress||bTalentAllocationInProgress||bEquipBestInProgress||bMerchantSaleInProgress||bWorldProgressSaveInProgress
    ||!HasBagRoom()||(MerchantTradeMode!=1&&MerchantTradeMode!=2)) return false;
 const int32 Code=MerchantTradeMode==1?GetMerchantStockCode():GetMerchantBuybackCode();
 if(!ValidMoonfallItemCode(Code)||!MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,MoonfallEquipmentLayout::EInventoryOperation::Equip))return false;
 const auto Market=MerchantTradeMode==1?GetMerchantMarketQuote(Code):MoonfallMoney::FMarketQuote{};
 const int64 Price=MerchantTradeMode==1?Market.Price:GetMerchantTradeQuote();
 MoonfallMoney::FWallet Candidate{WalletCopper};
 if(Price!=MerchantConfirmPrice||!Candidate.Debit(Price))return false;
 // Only the extra amount in a confirmed new-stock purchase funds the
 // merchant's home province. Buyback never creates a levy.
 int32 TreasuryRegion=INDEX_NONE;
 int64 PreviousTreasury=0,CollectedLevy=0;
 int32 PreviousDevelopmentRank=0;
 if(MerchantTradeMode==1&&GetMerchantChronicleRegime()==2){
  TreasuryRegion=MoonfallLivingSimulation::RegionFromWorldX(Resident->AuthoredHomeLocation.X);
  if(!RegionalTreasuryCopper.IsValidIndex(TreasuryRegion)||!RegionalDevelopmentRanks.IsValidIndex(TreasuryRegion))return false;
  PreviousDevelopmentRank=RegionalDevelopmentRanks[TreasuryRegion];
  if(!MoonfallMoney::ValidDevelopment(PreviousDevelopmentRank,RecordedChronicleEnding))return false;
  PreviousTreasury=RegionalTreasuryCopper[TreasuryRegion];
  if(!MoonfallMoney::ValidTreasury(PreviousTreasury,RecordedChronicleEnding))return false;
  CollectedLevy=MoonfallMoney::TreasuryCredit(PreviousTreasury,Market.Levy);
 }
 TGuardValue<bool> SaleGuard(bMerchantSaleInProgress,true);
 const int64 PreviousWallet=WalletCopper;
 const bool bSpecialty=IsMerchantSpecialtySelected();
 const int32 StockGroup=MerchantStockFaction;
 int64 PreviousDeadline=0;
 if(bSpecialty){
  if(!MerchantRestockUtc.IsValidIndex(StockGroup))return false;
  PreviousDeadline=MerchantRestockUtc[StockGroup];
  const int64 Next=MoonfallMoney::NextRestock(FDateTime::UtcNow().ToUnixTimestamp(),PreviousDeadline);
  if(!Next)return false;
  MerchantRestockUtc[StockGroup]=Next;
 }
 const bool bBuyback=MerchantTradeMode==2;
 const FName MerchantId=Resident->ResidentId;
 const auto PreviousHistory=GetMerchantBuybackHistory();
 if(bBuyback){
  auto NextHistory=PreviousHistory;
  if(!NextHistory.Remove(MerchantBuybackIndex))return false;
  if(NextHistory.Count)MerchantBuybackRecords.Add(MerchantId,NextHistory);else MerchantBuybackRecords.Remove(MerchantId);
 }
 const int32 AddedIndex=InventoryItemCodes.Add(Code);
 BagInstanceIds.Add(AllocateInventoryInstanceId());
 WalletCopper=Candidate.Copper;
 if(TreasuryRegion!=INDEX_NONE){
  const auto Development=MoonfallMoney::InvestDevelopment(PreviousTreasury+CollectedLevy,PreviousDevelopmentRank);
  RegionalTreasuryCopper[TreasuryRegion]=Development.Reserve;
  RegionalDevelopmentRanks[TreasuryRegion]=Development.Rank;
 }
 MarkEquipmentInventoryDirty();
 if(!SaveWorldProgress()){
  if(TreasuryRegion!=INDEX_NONE){
   RegionalTreasuryCopper[TreasuryRegion]=PreviousTreasury;
   RegionalDevelopmentRanks[TreasuryRegion]=PreviousDevelopmentRank;
  }
  InventoryItemCodes.RemoveAt(AddedIndex);
  BagInstanceIds.RemoveAt(AddedIndex);
  WalletCopper=PreviousWallet;
  if(bSpecialty)MerchantRestockUtc[StockGroup]=PreviousDeadline;
  if(bBuyback)MerchantBuybackRecords.Add(MerchantId,PreviousHistory);
  MarkEquipmentInventoryDirty();
  return false;
 }
 if(bBuyback)MerchantBuybackIndex=FMath::Clamp(MerchantBuybackIndex,0,FMath::Max(0,GetMerchantBuybackHistory().Count-1));
 ReconcileCraftedInventorySelection();
 return true;
}
bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent() const {
 const auto* Resident=FocusedResident.Get();
 if(bWorldProgressSaveInProgress||PendingBagUpgradeCapacity!=BagCapacity||PendingBagUpgradeWallet!=WalletCopper
    ||!CanOpenCoinMerchant()||!bResidentMerchantMenu||bResidentVaultMenu
    ||!IsValid(Resident)||!Resident->CanHeroInteract(this)
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||IsRecentlyInCombatForAmbientAI())return false;
 MoonfallMoney::FWallet Candidate{WalletCopper};
 return Candidate.Debit(MoonfallMoney::BagUpgradePrice(BagCapacity));
}
FString AMoonfallHeroPawn::GetBagUpgradeText() const {
 const int64 Price=MoonfallMoney::BagUpgradePrice(BagCapacity);
 if(Price<=0)return TEXT("Bag capacity: MAX");
 MoonfallMoney::FWallet Candidate{WalletCopper};
 if(!Candidate.Debit(Price))return FString::Printf(TEXT("+50 slots | Need %lldc"),static_cast<long long>(Price));
 const MoonfallMoney::FWallet Quote{Price};
 return FString::Printf(TEXT("%s +50 slots | %lldg %llds %lldc"),
  IsBagUpgradeConfirmationCurrent()?TEXT("Confirm"):TEXT("Buy"),
  static_cast<long long>(Quote.Gold()),static_cast<long long>(Quote.Silver()),static_cast<long long>(Quote.LooseCopper()));
}
bool AMoonfallHeroPawn::ConfirmBagUpgrade() {
 const auto* Resident=FocusedResident.Get();
 if(!CanOpenCoinMerchant()||!bResidentMerchantMenu||bResidentVaultMenu||!IsValid(Resident)||!Resident->CanHeroInteract(this)
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI()
    ||bEquipmentCraftInProgress||bTalentAllocationInProgress||bEquipBestInProgress||bMerchantSaleInProgress||bWorldProgressSaveInProgress){
  ClearMerchantConfirmation();return false;
 }
 const int64 Price=MoonfallMoney::BagUpgradePrice(BagCapacity);
 MoonfallMoney::FWallet Candidate{WalletCopper};
 if(!Candidate.Debit(Price)){
  ClearMerchantConfirmation();ResidentFeedbackMessage=Price<=0?TEXT("Bag capacity is at maximum."):TEXT("Insufficient coins for bag upgrade.");
  ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;
 }
 if(!IsBagUpgradeConfirmationCurrent()){
  ClearMerchantConfirmation();PendingBagUpgradeCapacity=BagCapacity;PendingBagUpgradeWallet=WalletCopper;BagUpgradeConfirmAfter=FPlatformTime::Seconds()+0.35;
  ResidentFeedbackMessage=TEXT("Review bag upgrade; select again to confirm.");
  ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return true;
 }
 if(FPlatformTime::Seconds()<BagUpgradeConfirmAfter)return false;
 ClearMerchantConfirmation();
 TGuardValue<bool> SaleGuard(bMerchantSaleInProgress,true);
 const int32 PreviousCapacity=BagCapacity;const int64 PreviousWallet=WalletCopper;
 BagCapacity+=MoonfallMoney::BagStep;WalletCopper=Candidate.Copper;
 const bool bSaved=SaveWorldProgress();
 if(!bSaved){BagCapacity=PreviousCapacity;WalletCopper=PreviousWallet;}
 ResidentFeedbackMessage=bSaved?FString::Printf(TEXT("Bag expanded to %d slots."),BagCapacity):FString(TEXT("Bag upgrade save failed; coins restored."));
 ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return bSaved;
}
bool AMoonfallHeroPawn::CanTransferVaultItem() const {
 const auto* Resident=FocusedResident.Get();
 if(!bResidentVaultMenu||!bResidentMerchantMenu||!CanOpenCoinMerchant()||!IsValid(Resident)||!Resident->CanHeroInteract(this)
    ||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI()
    ||bEquipmentCraftInProgress||bTalentAllocationInProgress||bEquipBestInProgress||bMerchantSaleInProgress||bWorldProgressSaveInProgress)return false;
 const auto& Source=bVaultWithdraw?VaultItemCodes:InventoryItemCodes;
 if(!Source.IsValidIndex(VaultSelection)||!ValidMoonfallItemCode(Source[VaultSelection]))return false;
 if(bVaultWithdraw)return HasBagRoom();
 if(IsExplicitlyWornBagItem(VaultSelection))return false;
 if(!MoonfallMoney::VaultHasRoom(VaultItemCodes.Num()))return false;
 MoonfallEquipmentLayout::FFullLoadout Worn{};
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)Worn[Slot]=GetRawEquipmentSlotCode(Slot);
 return MoonfallEquipmentLayout::CanRemoveFullCopy(Source[VaultSelection],Worn,MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes);
}
bool AMoonfallHeroPawn::IsVaultConfirmationCurrent() const {
 const auto& Source=bVaultWithdraw?VaultItemCodes:InventoryItemCodes;
 return PendingVaultCode>0&&bPendingVaultWithdraw==bVaultWithdraw&&PendingVaultIndex==VaultSelection&&PendingVaultRevision==EquipmentInventoryRevision
    &&PendingVaultLoadout==GetEquipmentLoadoutFingerprint()&&Source.IsValidIndex(VaultSelection)
    &&Source[VaultSelection]==PendingVaultCode&&CanTransferVaultItem();
}
FString AMoonfallHeroPawn::GetVaultTransferStatusText() const {
 if(!CanOpenCoinMerchant()||!bResidentVaultMenu)return TEXT("Storage unavailable");
 if(!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI())return TEXT("Storage unavailable in combat");
 const auto& Source=bVaultWithdraw?VaultItemCodes:InventoryItemCodes;
 if(!Source.IsValidIndex(VaultSelection))return TEXT("No item selected");
 if(!ValidMoonfallItemCode(Source[VaultSelection]))return TEXT("Invalid item");
 if(bVaultWithdraw&&!HasBagRoom())return TEXT("Bag full");
 if(!bVaultWithdraw&&!MoonfallMoney::VaultHasRoom(VaultItemCodes.Num()))return TEXT("Vault full");
 if(!CanTransferVaultItem())return TEXT("Item protected or transfer unavailable");
 if(IsVaultConfirmationCurrent())return TEXT("Review item, then confirm transfer");
 return bVaultWithdraw?TEXT("Ready to withdraw"):TEXT("Ready to deposit");
}
FString AMoonfallHeroPawn::GetVaultSelectionText() const {
 const auto& Source=bVaultWithdraw?VaultItemCodes:InventoryItemCodes;
 if(!Source.IsValidIndex(VaultSelection))return TEXT("No items to transfer");
 return FString::Printf(TEXT("%d/%d %s"),VaultSelection+1,Source.Num(),*InventoryDisplay::Describe(Source[VaultSelection]));
}
bool AMoonfallHeroPawn::ChooseVaultAction(int32 Choice) {
 if(!HasAlignedInventoryInstances())return false;
 const auto* Resident=FocusedResident.Get();
 if(!CanOpenCoinMerchant()||!IsValid(Resident)||!Resident->CanHeroInteract(this)||!bResidentMerchantMenu||!bResidentVaultMenu){CloseResidentContext();return false;}
 if(Choice==4){ClearMerchantConfirmation();bResidentVaultMenu=false;ResidentContextSelection=0;return true;}
 if(Choice==3){ClearMerchantConfirmation();bVaultWithdraw=!bVaultWithdraw;VaultSelection=0;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;}
 auto& Source=bVaultWithdraw?VaultItemCodes:InventoryItemCodes;
 auto& Destination=bVaultWithdraw?InventoryItemCodes:VaultItemCodes;
 if(Choice==0||Choice==1){ClearMerchantConfirmation();ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;const int32 Count=Source.Num();VaultSelection=Count>0?(FMath::Clamp(VaultSelection,0,Count-1)+(Choice==0?-1:1)+Count)%Count:0;return true;}
 if(Choice==5||Choice==6){
  ClearMerchantConfirmation();
  ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;
  VaultSelection=MoonfallMoney::VaultPageSelection(VaultSelection,Source.Num(),Choice==5?-1:1);
  return true;
 }
 if(Choice!=2)return false;
 if(!CanTransferVaultItem()){ClearMerchantConfirmation();ResidentFeedbackMessage=GetVaultTransferStatusText();ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;}
 if(!IsVaultConfirmationCurrent()){ClearMerchantConfirmation();PendingVaultCode=Source[VaultSelection];bPendingVaultWithdraw=bVaultWithdraw;PendingVaultIndex=VaultSelection;PendingVaultRevision=EquipmentInventoryRevision;PendingVaultLoadout=GetEquipmentLoadoutFingerprint();VaultConfirmAfter=FPlatformTime::Seconds()+0.35;return true;}
 if(FPlatformTime::Seconds()<VaultConfirmAfter)return false;
 const int32 Index=VaultSelection,Code=Source[Index];
 ClearMerchantConfirmation();
 TGuardValue<bool> SaleGuard(bMerchantSaleInProgress,true);
 auto& SourceIds=bVaultWithdraw?VaultInstanceIds:BagInstanceIds;
 auto& DestinationIds=bVaultWithdraw?BagInstanceIds:VaultInstanceIds;
 const int64 MovedId=SourceIds[Index];
 const int32 Added=Destination.Add(Code);Source.RemoveAt(Index);
 DestinationIds.Add(MovedId);SourceIds.RemoveAt(Index);
 MarkEquipmentInventoryDirty();
 if(!SaveWorldProgress()){Destination.RemoveAt(Added);Source.Insert(Code,Index);DestinationIds.RemoveAt(Added);SourceIds.Insert(MovedId,Index);MarkEquipmentInventoryDirty();ResidentFeedbackMessage=TEXT("Storage save failed; item restored.");ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;}
 VaultSelection=FMath::Clamp(VaultSelection,0,FMath::Max(0,Source.Num()-1));
 ReconcileRemovedInventorySelection(bVaultWithdraw?INDEX_NONE:Index);
 ResidentFeedbackMessage=bVaultWithdraw?TEXT("Item withdrawn and saved."):TEXT("Item stored and saved.");
 ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
 return true;
}
int32 AMoonfallHeroPawn::GetDiplomaticDelegateZone() const {
 const auto* Resident=FocusedResident.Get();
 if(!bResidentContextOpen||bResidentMerchantMenu||bResidentVaultMenu||bResidentMoralMenu||bResidentCompanionMenu
    ||!IsValid(Resident)||Resident->bAmbientVisitor||Resident->bResidentDefeated
    ||Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
    ||!MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,
       static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask)))return INDEX_NONE;
 for(int32 Zone=0;Zone<MoonfallChronicle::ActCount;++Zone)
  if(Resident->ResidentId==FName(UTF8_TO_TCHAR(MoonfallChronicle::RegionalDelegates[Zone].Id)))return Zone;
 return INDEX_NONE;
}
int32 AMoonfallHeroPawn::GetDiplomaticChoiceBorder(int32 Choice) const {
 const int32 Zone=GetDiplomaticDelegateZone();
 if(Zone==INDEX_NONE)return INDEX_NONE;
 const int32 Base=(CanOpenCoinMerchant()||CanOfferResidentMoralChoice())?4:3;
 if(Zone>0&&Choice==Base)return Zone-1;
 if(Zone<MoonfallLivingSimulation::RegionCount-1&&Choice==Base+(Zone>0?1:0))return Zone;
 return INDEX_NONE;
}
FString AMoonfallHeroPawn::GetDiplomaticChoiceText(int32 Choice) const {
 const int32 Border=GetDiplomaticChoiceBorder(Choice),Zone=GetDiplomaticDelegateZone();
 if(Border==INDEX_NONE)return FString();
 const TCHAR* Direction=Border<Zone?TEXT("west"):TEXT("east");
 return FString::Printf(TEXT("%s %s pact"),MoonfallLivingSimulation::TreatySigned(RegionalTreatyMask,Zone,Border)
  ?TEXT("Signed"):TEXT("Endorse"),Direction);
}
bool AMoonfallHeroPawn::EndorseRegionalTreaty(int32 Border){
 const int32 Zone=GetDiplomaticDelegateZone();
 const int32 Signature=MoonfallLivingSimulation::TreatySignature(Zone,Border);
 auto* Resident=FocusedResident.Get();
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||IsActorBeingDestroyed()
    ||!bWorldProgressInitialized||bPersistentSaveWritesBlocked||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
    ||bMerchantSaleInProgress||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress
    ||!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI()
    ||!Signature||!IsValid(Resident)||!Resident->CanHeroInteract(this)
    ||GetFactionReputation(Resident->FactionId)<=-50
    ||!MoonfallLivingSimulation::ValidTreatyMask(RegionalTreatyMask,RecordedChronicleEnding))return false;
 if(RegionalTreatyMask&Signature)return false;
 const int32 Previous=RegionalTreatyMask;
 RegionalTreatyMask|=Signature;
 if(!SaveWorldProgress()){RegionalTreatyMask=Previous;return false;}
 return true;
}
int32 AMoonfallHeroPawn::GetResidentContextRowCount() const {
 if(bResidentMoralMenu&&PendingResidentMoralChoice!=INDEX_NONE)return 2;
 if(bResidentMoralMenu)return MoonfallWorldPolicy::ResidentMoralDecisionCount+1;
 if(bResidentVaultMenu)return 7;
 if(bResidentMerchantMenu)return MerchantTradeMode==0?9:7;
 const auto* Resident=FocusedResident.Get();
 if (IsValid(Resident) && bPersistentSaveWritesBlocked && GetWorld()
     && GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>()
     && Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
     && Resident->ResidentId==FName(TEXT("MoonwatchTrader"))) return OceanRecipePage>=0?MoonfallOceanCrafting::DetailRowCount(OceanRecipePage):
      OceanRecipePage==-2?MoonfallOceanCrafting::RecipeListRows:OceanRecipePage==-3?9:6;
 if(IsValid(Resident)&&Resident->bAmbientVisitor){
  const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
  if(IsValid(Mode)&&(Mode->CanOfferSupplyEscort(Resident)||Mode->IsSupplyEscortActive(Resident)))return 4;
 }
 const int32 DelegateZone=GetDiplomaticDelegateZone();
 if(DelegateZone!=INDEX_NONE)
  return ((CanOpenCoinMerchant()||CanOfferResidentMoralChoice())?4:3)
    +(DelegateZone>0?1:0)+(DelegateZone<MoonfallLivingSimulation::RegionCount-1?1:0);
 if(CanOpenCoinMerchant()||CanOfferResidentMoralChoice())return 4;
 return !bResidentCompanionMenu&&IsValid(Resident)&&!Resident->bAmbientVisitor
     &&Resident->SocialRole==FName(TEXT("Scout"))?4:3;
}
bool AMoonfallHeroPawn::NavigateResidentContextHorizontal(int32 Direction) {
 if(!bResidentContextOpen||bOptionsOpen||bInventoryOpen||bAtlasOpen||bTalentWebOpen)return false;
 if(!FocusedResident.IsValid()||!FocusedResident->CanHeroInteract(this)){
  CloseResidentContext();return false;
 }
 if(!bResidentMerchantMenu||bResidentVaultMenu||MerchantTradeMode!=0)return false;
 if(Direction==-1&&(ResidentContextSelection==1||ResidentContextSelection==8)){
  --ResidentContextSelection;
 }else if(Direction==1&&(ResidentContextSelection==0||ResidentContextSelection==7)){
  ++ResidentContextSelection;
 }else return false;
 bResidentTurnInPending=false;
 return true; // Focus movement only: never execute a trade.
}
int32 AMoonfallHeroPawn::GetResidentContextVisualRowCount() const {
 return bResidentMerchantMenu&&!bResidentVaultMenu&&MerchantTradeMode==0?7:GetResidentContextRowCount();
}
float AMoonfallHeroPawn::GetResidentContextPanelHeight(float ViewportHeight) const {
 return FMath::Min(345.f+53.f*(GetResidentContextVisualRowCount()-3),FMath::Max(270.f,ViewportHeight-24.f));
}
float AMoonfallHeroPawn::GetResidentContextRowPitch(float PanelHeight) const {
 return FMath::Min(53.f,(PanelHeight-134.f)/GetResidentContextVisualRowCount());
}
FBox2D AMoonfallHeroPawn::GetResidentContextActionBounds(int32 Row,float PanelWidth,float PanelHeight) const {
 const float Pitch=GetResidentContextRowPitch(PanelHeight);
 const bool bPaired=bResidentMerchantMenu&&!bResidentVaultMenu&&MerchantTradeMode==0;
 const bool bSplit=bPaired&&(Row<2||Row>=7);
 const int32 VisualRow=bPaired?(Row<2?0:Row>=7?6:Row-1):Row;
 const float HalfWidth=(PanelWidth-34.f)*0.5f;
 const float X=bSplit&&((Row==1)||(Row==8))?20.f+HalfWidth:14.f;
 const float Width=bSplit?HalfWidth:PanelWidth-28.f;
 const float Y=122.f+VisualRow*Pitch;
 return FBox2D(FVector2D(X,Y),FVector2D(X+Width,Y+Pitch-10.f));
}
bool AMoonfallHeroPawn::HasResidentContextPointerSurface(float ViewportWidth, float ViewportHeight) const {
 const auto ResidentViewport=MoonfallMenuScale::Viewport(ViewportWidth,ViewportHeight);
 ViewportWidth=ResidentViewport.Width;ViewportHeight=ResidentViewport.Height;
 return FMath::IsFinite(ViewportWidth) && FMath::IsFinite(ViewportHeight)
     && ViewportWidth >= 284.f && ViewportHeight >= 294.f
     && GetResidentContextRowPitch(GetResidentContextPanelHeight(ViewportHeight)) >= 32.f;
}
int32 AMoonfallHeroPawn::GetMasterMenuPage() const{
 if(!GetWorld()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
    ||bOptionsOpen||bResidentContextOpen||FocusedResident.IsValid()
    ||IsRunePanelOpen()||InventorySearchOverlay.IsValid())return INDEX_NONE;
 return MoonfallMasterMenu::Active(bTalentWebOpen,bAtlasOpen,bQuestLogOpen,
     bInventoryOpen,bSpellBookOpen,bCharacterStatsOpen);
}
bool AMoonfallHeroPawn::SelectMasterMenuPage(int32 Target){
 using namespace MoonfallMasterMenu;
 const int32 Current=GetMasterMenuPage();
 if(!ValidPage(Current)||!ValidPage(Target)||!HasAuthority()
    ||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
    ||bEquipmentCraftInProgress||bMerchantSaleInProgress||bEquipBestInProgress
    ||bTalentAllocationInProgress)return false;
 ClearMasterMenuFocus();
 if(Current==Target)return true;
 if(Current==Quests)MasterMenuQuestBookmark=MoonfallQuestJournal::EntryAt(GetActiveQuestMask(),QuestLogSelection);
 if(Current==Skills){
  MasterMenuTalentBookmark=TalentWebSelected;
  MasterMenuTalentFirstTier=FMath::Clamp(TalentWebFirstTier,1,MoonfallTalentWeb::MaxTier);
 }
 if(Current==Character){
  MasterMenuCharacterBookmark=bCharacterProfessionsPageOpen?3:bCharacterRepPageOpen?2:bCharacterRacePageOpen?1:0;
  MasterMenuProfessionScroll=ProfessionScroll;
 }
 if(Current==World){
  MasterMenuChronicleRegion=AtlasSelectedRegion;
  MasterMenuChronicleChapter=AtlasChronicleChapter;
  bMasterMenuChronicleFocused=bAtlasChronicleFocus;
 }
 ResetStrongholdTravelSelection();
 ClearRingPointerDrag();ClearRingNavigationFocus();bInventoryScrollbarDragging=false;
 if((Current==World||Current==Quests)&&(Target==World||Target==Quests)){
  ToggleQuestLog();
  if(GetMasterMenuPage()!=Target)return false;
  RestoreMasterMenuBookmark(Target);
  return true;
 }
 if((Current==Inventory||Current==Character||Current==Abilities)
    &&(Target==Inventory||Target==Character||Target==Abilities)){
  // The bag owns both subpages. Return to its root without reopening
  // inventory, re-notifying guards, or losing the selected item.
  if(Current==Abilities)ToggleSpellBook();
  bCharacterStatsOpen=false;
  bCharacterRacePageOpen=false;
  bCharacterRepPageOpen=false;
  bCharacterProfessionsPageOpen=false;
  if(Target==Character)ToggleCharacterStats();
  else if(Target==Abilities)ToggleSpellBook();
  if(GetMasterMenuPage()!=Target)return false;
  RestoreMasterMenuBookmark(Target);
  return true;
 }
 if(Current==Skills)ToggleTalentWeb();
 else if(Current==World||Current==Quests)ToggleAtlas();
 else ToggleInventory();
 if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()
    ||bOptionsOpen||bResidentContextOpen||FocusedResident.IsValid()
    ||bTalentWebOpen||bAtlasOpen||bInventoryOpen
    ||!FMath::IsFinite(Health)||Health<=0.f)return false;
 switch(Target){
  case Skills:ToggleTalentWeb();break;
  case World:ToggleAtlas();break;
  case Quests:ToggleQuestLog();break;
  case Inventory:ToggleInventory();break;
  case Character:ToggleCharacterStats();break;
  case Abilities:ToggleSpellBookShortcut();break;
  default:return false;
 }
 if(!IsValid(this)||IsActorBeingDestroyed()||GetMasterMenuPage()!=Target)return false;
 RestoreMasterMenuBookmark(Target);
 return true;
}
void AMoonfallHeroPawn::RestoreMasterMenuBookmark(int32 Target){
 using namespace MoonfallMasterMenu;
 if(GetMasterMenuPage()!=Target)return;
 if(Target==Character){
  const int Page=CharacterBookmark(MasterMenuCharacterBookmark,HasWaterProfessionsPage());
  SelectCharacterPage(Page);
  if(Page==3&&bCharacterProfessionsPageOpen){
   int32 W=0,H=0;
   if(const auto* PC=Cast<APlayerController>(Controller))PC->GetViewportSize(W,H);
   const auto V=MoonfallMenuScale::Viewport(float(W),float(H));
   const float PanelH=FMath::Min(860.f,FMath::Max(280.f,V.Height-24.f));
   ProfessionScroll=MoonfallProfessionUI::Start(MasterMenuProfessionScroll,MoonfallProfessionUI::Rows(PanelH));
  }
 }else if(Target==World){
  const bool bPolitics=MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,
      static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask))!=nullptr;
  AtlasChronicleChapter=ChronicleBookmark(MasterMenuChronicleRegion,AtlasSelectedRegion,
      MasterMenuChronicleChapter,MoonfallChronicleUI::Tabs+(bPolitics?1:0));
  bAtlasChronicleFocus=bMasterMenuChronicleFocused&&AtlasChronicleChapter!=INDEX_NONE;
 }else if(Target==Quests){
  const int Row=MoonfallQuestJournal::RowForEntry(GetActiveQuestMask(),MasterMenuQuestBookmark);
  QuestLogSelection=FMath::Max(0,Row);
 }else if(Target==Skills&&MasterMenuTalentBookmark!=INDEX_NONE){
  TalentWebSelected=MoonfallTalentWeb::RestoreSelection(TalentWebBranch,MasterMenuTalentBookmark);
  int32 W=0,H=0;
  if(const auto* PC=Cast<APlayerController>(Controller))PC->GetViewportSize(W,H);
  const auto Layout=MoonfallTalentWeb::ForViewport(W,H,MasterMenuTalentFirstTier);
  if(Layout.Valid)TalentWebFirstTier=MoonfallTalentWeb::FirstTierForSelection(
      TalentWebSelected,Layout.FirstTier,Layout.VisibleTiers);
 }
}
int32 AMoonfallHeroPawn::GetMasterMenuFocusPage() const{
 const int32 Current=GetMasterMenuPage();
 return MoonfallMasterMenu::ValidPage(Current)&&Current==MasterMenuFocusOwner&&
     MoonfallMasterMenu::ValidPage(MasterMenuFocusSelection)?MasterMenuFocusSelection:INDEX_NONE;
}
void AMoonfallHeroPawn::ClearMasterMenuFocus(){
 MasterMenuFocusOwner=INDEX_NONE;MasterMenuFocusSelection=INDEX_NONE;
}
void AMoonfallHeroPawn::ToggleMasterMenuFocus(){
 if(GetMasterMenuFocusPage()!=INDEX_NONE){ClearMasterMenuFocus();return;}
 ClearMasterMenuFocus();
 const int32 Current=GetMasterMenuPage();
 if(!MoonfallMasterMenu::ValidPage(Current)||!IsLocallyControlled())return;
 int32 W=0,H=0;
 if(const auto* PC=Cast<APlayerController>(Controller))PC->GetViewportSize(W,H);
 if(!MoonfallMasterMenu::FocusLayout(W,H).Valid)return;
 ClearRingPointerDrag();ClearRingNavigationFocus();bInventoryScrollbarDragging=false;
 bTalentRespecArmed=false;
 ResetStrongholdTravelSelection();
 // A pending L3 search press belongs to the old page, not the overlay.
 bRuneSearchPress=false;
 MasterMenuFocusOwner=Current;MasterMenuFocusSelection=Current;
}
bool AMoonfallHeroPawn::StepMasterMenuFocus(int32 Direction){
 const int32 Selected=GetMasterMenuFocusPage();
 if(Selected==INDEX_NONE)return false;
 const int32 Next=MoonfallMasterMenu::Step(Selected,Direction);
 if(Next!=INDEX_NONE)MasterMenuFocusSelection=Next;
 return true;
}
bool AMoonfallHeroPawn::StepMasterMenuFocusVertical(int32 Direction){
 const int32 Selected=GetMasterMenuFocusPage();
 if(Selected==INDEX_NONE)return false;
 int32 W=0,H=0;
 if(const auto* PC=Cast<APlayerController>(Controller))PC->GetViewportSize(W,H);
 const auto Layout=MoonfallMasterMenu::FocusLayout(W,H);
 const int32 Next=MoonfallMasterMenu::VerticalStep(Selected,Direction,Layout.Columns);
 if(Next!=INDEX_NONE)MasterMenuFocusSelection=Next;
 return true;
}
bool AMoonfallHeroPawn::ConfirmMasterMenuFocus(){
 const int32 Selected=GetMasterMenuFocusPage();
 if(Selected==INDEX_NONE)return false;
 // SelectMasterMenuPage clears focus only after its transaction guards pass.
 SelectMasterMenuPage(Selected);return true;
}
bool AMoonfallHeroPawn::HandleMasterMenuShortcut(int32 Target){
 if(GetMasterMenuFocusPage()==INDEX_NONE||!MoonfallMasterMenu::ValidPage(Target))return false;
 // A direct page key selects its own target, not the current focus cursor.
 // SelectMasterMenuPage clears focus before invoking normal modal handlers,
 // so its internal calls do not re-enter shortcut routing.
 MasterMenuFocusSelection=Target;
 SelectMasterMenuPage(Target);
 return true;
}
void AMoonfallHeroPawn::PreviousMasterMenuPage(){
 if(StepMasterMenuFocus(-1))return;
 const int32 Target=MoonfallMasterMenu::Step(GetMasterMenuPage(),-1);
 if(Target>=0)SelectMasterMenuPage(Target);
}
void AMoonfallHeroPawn::NextMasterMenuPage(){
 if(StepMasterMenuFocus(1))return;
 const int32 Target=MoonfallMasterMenu::Step(GetMasterMenuPage(),1);
 if(Target>=0)SelectMasterMenuPage(Target);
}
bool AMoonfallHeroPawn::HandleMasterMenuPointer(){
 const int32 Page=GetMasterMenuPage();
 if(!MoonfallMasterMenu::ValidPage(Page))return false;
 const auto* PC=Cast<APlayerController>(Controller);
 int32 W=0,H=0;float X=0,Y=0;
 const bool bFocused=GetMasterMenuFocusPage()!=INDEX_NONE;
 // A focused overlay owns the click even if the pointer is unavailable.
 if(!PC||!PC->bShowMouseCursor||!PC->GetMousePosition(X,Y))return bFocused;
 PC->GetViewportSize(W,H);
 const auto Layout=bFocused?MoonfallMasterMenu::FocusLayout(W,H):MoonfallMasterMenu::Resolve(W,H,Page);
 const int32 Target=Layout.Hit(X,Y);
 if(Target<0)return bFocused;
 if(bFocused)MasterMenuFocusSelection=Target;
 SelectMasterMenuPage(Target);
 return true;
}
void AMoonfallHeroPawn::ResidentContextMouseClick() {
 if(HandleMasterMenuPointer())return;
 if(HandleRunePanelPointer())return;
 ClearRingNavigationFocus();
 ClearRingPointerDrag();
 if (bTalentWebOpen) { TalentPointerClick(); return; }
 // Handle all Atlas pointer actions before gameplay/NPC input.
 if (bAtlasOpen) {
  if (APlayerController* PC = Cast<APlayerController>(Controller)) {
   int32 ViewW = 0, ViewH = 0;
   float MouseX = 0.f, MouseY = 0.f;
   PC->GetViewportSize(ViewW, ViewH);
   if (ViewW >= 300 && ViewH >= 240 && PC->bShowMouseCursor && PC->GetMousePosition(MouseX, MouseY)
       && FMath::IsFinite(MouseX) && FMath::IsFinite(MouseY)) {
    // Keep hit tests in sync with MoonfallCombatHUD's Atlas panel.
    const auto AtlasViewport=MoonfallMenuScale::Viewport(float(ViewW),float(ViewH));
    MouseX=AtlasViewport.ToLogical(MouseX);MouseY=AtlasViewport.ToLogical(MouseY);
    const float PanelW = FMath::Min(900.f, AtlasViewport.Width - 24.f);
    const float PanelH = FMath::Min(650.f, AtlasViewport.Height - 24.f);
    const float PanelL = (AtlasViewport.Width - PanelW) * 0.5f;
    const float PanelT = (AtlasViewport.Height - PanelH) * 0.5f;
    const float CloseX = PanelL + PanelW - 42.f;
    if (MouseX >= CloseX && MouseX <= CloseX + 28.f
        && MouseY >= PanelT + 12.f && MouseY <= PanelT + 40.f) {
     ToggleAtlas();
     return;
    }
    if(!bQuestLogOpen&&HasWaterProfessionsPage()) {
     const int32 Id=MoonfallRegionalAtlas::Hit(MouseX-PanelL,MouseY-PanelT,PanelW,PanelH);
     if(Id>=0) SelectRegionalWaypoint(Id==RegionalWaypoint?-1:Id);
     return;
    }
    if(bQuestLogOpen){
     const float X=MouseX-PanelL,Y=MouseY-PanelT;
     if(MoonfallJourneyUI::Toggle(PanelW,PanelH).Hit(X,Y)){ToggleJourneyPage();return;}
     if(bJourneyPageOpen){
      if(MoonfallJourneyUI::Claim(PanelW,PanelH).Hit(X,Y)){ConfirmJourneySelection();return;}
      const int32 Hit=MoonfallJourneyUI::Hit(PanelW,PanelH,X,Y);
      if(Hit>=0){JourneyMenuSelection=Hit;JourneyMenuFeedback.Reset();}
      return;
     }
    }
    const auto QuestButtons=MoonfallQuestJournal::HeaderButtons(PanelW);
    if (QuestButtons.HitMap(MouseX-PanelL,MouseY-PanelT)) {
     ToggleQuestLog(); return;
    }
    if(bQuestLogOpen) {
     if (QuestButtons.HitAuto(MouseX-PanelL,MouseY-PanelT)) { ResetQuestTracking(); return; }
     const int Rows=MoonfallQuestJournal::PageRows(AtlasViewport.Height);
     const int Count=MoonfallQuestJournal::Count(GetActiveQuestMask());
     const int Selected=FMath::Clamp(QuestLogSelection,0,FMath::Max(0,Count-1));
     const int Start=MoonfallQuestJournal::PageStart(Selected,Rows);
     const auto Pages=MoonfallQuestJournal::PageButtons(PanelW,PanelH);
     const int PageDirection=Pages.Hit(MouseX-PanelL,MouseY-PanelT);
     if(PageDirection!=0) {
      QuestLogSelection=MoonfallQuestJournal::SelectPage(Selected,Rows,Count,PageDirection);
      return;
     }
     if(MouseX>=PanelL+12.f&&MouseX<=PanelL+PanelW-12.f&&MouseY>=PanelT+88.f) {
      const int Row=MoonfallQuestJournal::HitRow(MouseY-PanelT-88.f,Rows);
      if(Row>=0&&Row<Rows&&Start+Row<Count) {
       QuestLogSelection=Start+Row;
       ToggleSelectedQuestTracking();
      }
     }
     return;
    }
    const float SidebarWidth = FMath::Clamp(PanelW * 0.27f, 132.f, 238.f);
    const float RowGap = FMath::Clamp((PanelH - 145.f) / 6.f, 24.f, 78.f);
    if(MoonfallStrongholdTravel::Button(PanelW,PanelH).Hit(MouseX-PanelL,MouseY-PanelT)){
     if(!bAtlasChronicleFocus&&IsStrongholdTravelUnlocked(AtlasSelectedRegion))RequestStrongholdTravel();
     return;
    }
    // Region selections are confined to the sidebar, never the painted map.
    if (MouseX >= PanelL + 13.f && MouseX <= PanelL + SidebarWidth - 9.f) {
     for (int32 Zone = 0; Zone < 6; ++Zone) {
      const float RowY = PanelT + 110.f + Zone * RowGap;
      if (MouseY >= RowY - 4.f && MouseY < RowY - 4.f + FMath::Max(20.f, RowGap - 4.f)) {
       if (AtlasSelectedRegion != Zone) {AtlasChronicleChapter = -1;ResetStrongholdTravelSelection();}
       AtlasSelectedRegion = Zone;
       return;
      }
     }
    }
    // Chronicle tab and focus hit tests use the exact same native-free
    // layout policy as DrawHUD. These clicks must never pan the world
    // chart, trigger a spell, or accidentally reveal locked story text.
    const float ChronicleMapL = PanelL + SidebarWidth + 19.f;
    const float ChronicleMapW = FMath::Max(40.f, PanelW - SidebarWidth - 36.f);
    const float ChronicleMapT = PanelT + 105.f;
    const float ChronicleMapH = FMath::Max(74.f, PanelH - 141.f);
    const auto ChronicleCard = MoonfallChronicleUI::Layout(
      ChronicleMapL, ChronicleMapT, ChronicleMapW, ChronicleMapH,
      bAtlasChronicleFocus,MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask))!=nullptr);
    if (MoonfallChronicleUI::HitToggle(ChronicleCard, MouseX, MouseY)) {
     ToggleAtlasChronicleFocus();
     return;
    }
    const int32 ClickedBeat = MoonfallChronicleUI::HitChapter(
      ChronicleCard, MouseX, MouseY);
    if (ClickedBeat >= 0) {
     ResetStrongholdTravelSelection();
     AtlasChronicleChapter = ClickedBeat;
     bAtlasChronicleFocus = true;
     return;
    }
    if (MoonfallChronicleUI::HitCard(ChronicleCard, MouseX, MouseY))
     return;
    // Clicking the parchment chart pans toward the chosen XY world coordinate.
    const float MapL = PanelL + SidebarWidth + 19.f;
    const float MapW = FMath::Max(40.f, PanelW - SidebarWidth - 36.f);
    const float MapT = PanelT + 105.f;
    const float MapH = FMath::Max(74.f, PanelH - 141.f);
    if (MouseX >= MapL && MouseX <= MapL + MapW
        && MouseY >= MapT && MouseY <= MapT + MapH) {
     const float Zoom = FMath::Clamp(FMath::IsFinite(AtlasZoom) ? AtlasZoom : 1.f, 0.8f, 1.8f);
     const float WorldCenterX = (float(AtlasSelectedRegion * 5 + 2) - 14.5f) * 1350.f;
     const float WorldX = WorldCenterX + ((MouseX - MapL) / MapW - 0.5f) * (42000.f / Zoom);
     const float SafeAtlasPanY = FMath::Clamp(FMath::IsFinite(AtlasPanY) ? AtlasPanY : -2500.f, -12000.f, 12000.f);
     const float WorldY = SafeAtlasPanY + (0.5f - (MouseY - MapT) / MapH) * (13000.f / Zoom);
     if (FMath::IsFinite(WorldX) && FMath::IsFinite(WorldY)) {
      const int32 Slot = FMath::Clamp(FMath::RoundToInt(WorldX / 1350.f + 14.5f), 0, 29);
      if (AtlasSelectedRegion != Slot / 5) {AtlasChronicleChapter = -1;ResetStrongholdTravelSelection();}
      AtlasSelectedRegion = Slot / 5;
      AtlasPanY = FMath::Clamp(WorldY, -12000.f, 12000.f);
     }
     return;
    }
   }
  }
  // Clicks outside Atlas controls must never cast or activate NPCs.
  return;
 }
 // All native modal panels own their mouse input before gameplay combat.
 if (bOptionsOpen) {
  if (APlayerController* PC = Cast<APlayerController>(Controller)) {
   int32 Width = 0, Height = 0;
   float MouseX = 0.f, MouseY = 0.f;
   PC->GetViewportSize(Width, Height);
   // The HUD renders no interactive rows below its minimum window size.
   if (Width >= 264 && Height >= 304 && PC->bShowMouseCursor
       && PC->GetMousePosition(MouseX, MouseY)
       && FMath::IsFinite(MouseX) && FMath::IsFinite(MouseY)) {
    const auto OptionsViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
    MouseX=OptionsViewport.ToLogical(MouseX);
    MouseY=OptionsViewport.ToLogical(MouseY);
    const float MenuWidth = FMath::Min(560.f, FMath::Max(240.f, OptionsViewport.Width - 24.f));
    const float MenuHeight = FMath::Min(550.f, FMath::Max(280.f, OptionsViewport.Height - 24.f));
    const float MenuLeft = (OptionsViewport.Width - MenuWidth) * 0.5f;
    const float MenuTop = (OptionsViewport.Height - MenuHeight) * 0.5f;
    const float CloseX = MenuLeft + MenuWidth - 42.f;
    if (MouseX >= CloseX && MouseX <= CloseX + 28.f
        && MouseY >= MenuTop + 12.f && MouseY <= MenuTop + 40.f) {
     OpenOptions();
    } else if(bCelestialWaitOpen){
     const float Center=MenuLeft+MenuWidth*0.5f;
     if(MouseY>=MenuTop+90.f&&MouseY<=MenuTop+134.f){
      if(MouseX>=Center-105.f&&MouseX<=Center-55.f)AdjustCelestialWait(-1);
      else if(MouseX>=Center+55.f&&MouseX<=Center+105.f)AdjustCelestialWait(1);
     }else if(MouseY>=MenuTop+170.f&&MouseY<=MenuTop+210.f){
      if(MouseX>=Center-105.f&&MouseX<=Center-5.f)ConfirmCelestialWait();
      else if(MouseX>=Center+5.f&&MouseX<=Center+105.f)OpenOptions();
     }
    } else if(MouseX>=MenuLeft+10.f&&MouseX<=MenuLeft+90.f
       &&MouseY>=MenuTop+42.f&&MouseY<=MenuTop+60.f){
     ConfirmCelestialWait();
    } else if (MouseX>=MenuLeft+MenuWidth-150.f && MouseX<=MenuLeft+MenuWidth-10.f
        && MouseY>=MenuTop+42.f && MouseY<=MenuTop+60.f) {
     ExportBugReport();
    } else if(MouseY>=MenuTop+MenuHeight-28.f&&MouseY<MenuTop+MenuHeight-6.f){
     const float Half=MenuWidth*0.5f;
     if(MouseX>=MenuLeft+10.f&&MouseX<MenuLeft+Half-3.f)RequestCharacterSave();
     else if(MouseX>=MenuLeft+Half+3.f&&MouseX<MenuLeft+MenuWidth-10.f)RequestCharacterSaveExit();
    } else {
     // Match all options rows and +/- button bounds to MoonfallCombatHUD.
     const auto OptionRows=MoonfallPerformance::OptionLayout(MenuWidth,MenuHeight,OptionsSelection);
     if(OptionRows.Paged&&MouseX>=MenuLeft+10.f&&MouseX<=MenuLeft+MenuWidth-10.f
        &&MouseY>=MenuTop+MenuHeight-88.f&&MouseY<=MenuTop+MenuHeight-62.f){
      OptionsSelection=MoonfallPerformance::OptionPage(OptionsSelection);
      return;
     }
     if(OptionRows.Count<=0||OptionRows.Gap<=0.f)return;
     const float RowGap=OptionRows.Gap;
     const float RowHeight=OptionRows.Height;
     const float FirstRowY = MenuTop + 63.f;
     const int32 ClickedRow = FMath::FloorToInt((MouseY - FirstRowY) / RowGap);
     const float RowY = FirstRowY + ClickedRow * RowGap;
     if (MouseX >= MenuLeft + 10.f && MouseX <= MenuLeft + MenuWidth - 10.f
         && ClickedRow >= 0 && ClickedRow < OptionRows.Count
         && MouseY >= RowY && MouseY <= RowY + RowHeight) {
      OptionsSelection = OptionRows.First+ClickedRow;
      const float MinusX = MenuLeft + MenuWidth - 145.f;
      const float PlusX = MenuLeft + MenuWidth - 37.f;
      const float ButtonHeight = FMath::Min(26.f, RowHeight);
      if (MouseY <= RowY + ButtonHeight) {
       if (MouseX >= MinusX && MouseX <= MinusX + 25.f) AdjustOption(-1);
       else if (MouseX >= PlusX && MouseX <= PlusX + 25.f) AdjustOption(1);
      }
     }
    }
   }
  }
  return;
 }
 if (bInventoryOpen) {
  if (!HasVisibleInventoryPointerSurface(Controller)) return;
  // Book pointer and backdrop always take priority. The bag's hidden X must
  // not close or mutate the inventory through the full-width grimoire.
  if (HandleSpellBookPointer() || bSpellBookOpen) return;
  if (HitTestInventoryCloseButton()) {
   // The X and Esc must back out of character details the same way.
   OpenOptions();
   return;
  }
  if (bCharacterStatsOpen) {
   // Hit-test the same right header tab painted in MoonfallCombatHUD.
   // The rest of the character sheet is read-only and absorbs mouse clicks.
   if (APlayerController* PC=Cast<APlayerController>(Controller)) {
    int32 ViewW=0,ViewH=0;
    float MouseX=0.f,MouseY=0.f;
    PC->GetViewportSize(ViewW,ViewH);
    if (ViewW>0 && ViewH>0 && PC->bShowMouseCursor
        && PC->GetMousePosition(MouseX,MouseY)
        && FMath::IsFinite(MouseX) && FMath::IsFinite(MouseY)) {
     if(auto* HUD=Cast<AMoonfallCombatHUD>(PC->GetHUD()))
      if(HUD->HandleCharacterPreviewPointer(this,MouseX,MouseY,ViewW,ViewH))return;
     const auto CharacterViewport=MoonfallMenuScale::Viewport(float(ViewW),float(ViewH));
     MouseX=CharacterViewport.ToLogical(MouseX);MouseY=CharacterViewport.ToLogical(MouseY);
     const float PanelW=FMath::Min(720.f,FMath::Max(280.f,
        FMath::Min(CharacterViewport.Width-24.f,CharacterViewport.Width*0.48f)));
     const float PanelH=FMath::Min(860.f,FMath::Max(280.f,CharacterViewport.Height-24.f));
     const float PanelL=CharacterViewport.Width-PanelW-12.f;
     const float PanelT=(CharacterViewport.Height-PanelH)*0.5f;
     FBox2D WardrobeBounds(ForceInit);
     if(CanUseWardrobeFooter()&&GetWardrobeFooterButton(PanelL,PanelT,PanelW,PanelH,WardrobeBounds)
        &&WardrobeBounds.IsInside(FVector2D(MouseX,MouseY))&&StepCustomPlayerCoverage())return;
     // Only the visible Stats & Gear header may toggle authored appearance.
     if (!bCharacterRacePageOpen && !bCharacterRepPageOpen && !bCharacterProfessionsPageOpen) {
      for (const int32 Slot : {3, 10}) {
       FBox2D Bounds(ForceInit);
       if (!GetAppearanceHeaderButton(PanelL,PanelT,PanelW,Slot,Bounds)) continue;
       if (!Bounds.IsInside(FVector2D(MouseX,MouseY))) continue;
       using State=EMoonfallEquipmentAppearanceState;
       const auto Appearance=GetEquipmentSlotAppearanceState(Slot);
       if (Appearance!=State::Unavailable)
        SetEquipmentSlotAppearanceEnabled(Slot,Appearance!=State::Enabled);
       return;
      }
     }
     // Match all three HUD tabs. Clicks cannot equip, salvage or change standing.
     const int32 TabCount=HasWaterProfessionsPage()?4:3;
     const float TabW=TabCount==3?(PanelW-60.f)/3.f:(PanelW-68.f)/4.f;
     const float TabL=PanelL+18.f;
     const float TabY=PanelT+77.f;
     if (MouseY>=TabY && MouseY<=TabY+32.f) {
      for (int32 Tab=0;Tab<TabCount;++Tab) {
       const float X=TabL+Tab*(TabW+8.f);
       if (MouseX>=X && MouseX<=X+TabW) {
        SelectCharacterPage(Tab);
        break;
       }
      }
     }
     if(bCharacterProfessionsPageOpen){
      const int Direction=MoonfallProfessionUI::NavDirection(MouseX,MouseY,PanelL,PanelT,PanelW,PanelH);
      if(Direction){StepProfessionScroll(Direction);return;}
     }
     // Read-only reputation rows share the HUD's responsive panel geometry.
     // Tab clicks above have priority; row hits never mutate gameplay reputation.
     if (bCharacterRepPageOpen) {
      const float RowTop=PanelT+123.f;
      const float DetailsReserve=PanelH>=620.f?158.f:0.f;
      const float RowsBottom=PanelT+PanelH-65.f-DetailsReserve;
      const float RowHeight=FMath::Clamp((RowsBottom-RowTop)/5.f,18.f,74.f);
      if (MouseX>=PanelL+15.f && MouseX<=PanelL+PanelW-15.f) {
       for (int32 Row=0;Row<5;++Row) {
        const float RowY=RowTop+Row*RowHeight;
        if (RowY+RowHeight>RowsBottom) break;
        if (MouseY>=RowY && MouseY<RowY+RowHeight-3.f) {
         SelectCharacterReputation(Row);
         break;
        }
       }
      }
     }
    }
   }
   return;
  }
  if (HitTestInventorySearchButton()) {OpenInventorySearch();return;}
  if (HitTestInventorySortButton()) {
   InventorySortMode = (InventorySortMode + 1) % 3;
   ReconcileCraftedInventorySelection();
   return;
  }
  if (HitTestInventoryEquipButton()) {
   EquipSelectedInventoryItem();
   return;
  }
  const int32 RingIndex=HitTestInventoryRingStrip();
  if(RingIndex!=INDEX_NONE){
   BeginRingPointerDrag(INDEX_NONE,RingIndex);
   return;
  }
  const int32 Favorite = HitTestRightHandFavorite();
  if (Favorite != INDEX_NONE) {
   EquipRightHandFavorite(Favorite);
   return;
  }
  if (ScrollInventoryToMouseTrack()) return;
  const int32 HitIndex = HitTestInventoryRow();
  if (HitIndex != INDEX_NONE) InventorySelection = HitIndex;
  if(HitIndex!=INDEX_NONE)BeginRingPointerDrag(HitIndex,INDEX_NONE);
  return;
 }
 if (!bResidentContextOpen) {
  // Hidden-cursor mouse look still attacks normally. A visible pointer
  // may activate only the same backpack rectangle that the HUD draws.
  if(IsLocallyControlled()&&GetWorld()&&!GetWorld()->IsPaused()
     &&!IsActorBeingDestroyed()&&FMath::IsFinite(Health)&&Health>0.f
     &&!bWorldProgressLoadInProgress&&!bWorldProgressSaveInProgress
     &&!bCharacterStatsOpen&&!bSpellBookOpen&&!bQuestLogOpen&&!FocusedResident.IsValid()){
   if(auto* PC=Cast<APlayerController>(Controller)){
    int32 W=0,H=0;
    float X=0.f,Y=0.f;
    PC->GetViewportSize(W,H);
    if(PC->bShowMouseCursor&&PC->GetMousePosition(X,Y)
       &&Fishing.Stage==MoonfallFishing::EStage::Idle&&!FishingPointerOwner.IsValid()
       &&MoonfallCurrencyLayout::ResolveBagButton(W,H).Hit(X,Y)){
     ToggleInventory();
     return;
    }
   }
  }
  if(BackpackPointerOwner.IsValid())return;
  RightHandAction();
  return;
 }
 if (!FocusedResident.IsValid()) { CloseResidentContext(); return; }
 if (!GetWorld() || bOptionsOpen || bInventoryOpen) { CloseResidentContext(); return; }
 APlayerController* PC = Cast<APlayerController>(Controller);
 if (!PC) return;
 int32 Width = 0, Height = 0;
 float MouseX = 0.f, MouseY = 0.f;
 PC->GetViewportSize(Width, Height);
 if (!HasResidentContextPointerSurface(Width,Height) || !PC->bShowMouseCursor
     || !PC->GetMousePosition(MouseX, MouseY)
     || !FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY)) return;
 const auto ResidentViewport=MoonfallMenuScale::Viewport(float(Width),float(Height));
 MouseX=ResidentViewport.ToLogical(MouseX);MouseY=ResidentViewport.ToLogical(MouseY);
 const float PanelW = FMath::Min(490.f, FMath::Max(260.f, ResidentViewport.Width - 24.f));
 const float PanelH = GetResidentContextPanelHeight(ResidentViewport.Height);
 const float Left = (ResidentViewport.Width - PanelW) * 0.5f, Top = (ResidentViewport.Height - PanelH) * 0.5f;
 const float NpcCloseX = Left + PanelW - 42.f;
 if (MouseX >= NpcCloseX && MouseX <= NpcCloseX + 28.f
     && MouseY >= Top + 12.f && MouseY <= Top + 40.f) {
  CloseResidentContext();
  return;
 }
 if (MouseX < Left || MouseX > Left + PanelW || MouseY < Top || MouseY > Top + PanelH) {
  CloseResidentContext();
  return;
 }
 if(CanUseResidentVoice()&&MoonfallVoiceDialogue::HitTextButton(MouseX-Left,MouseY-Top)){
  OpenResidentTextDialogue();return;
 }
 if(CanUseResidentVoice()&&MoonfallVoiceDialogue::HitButton(MouseX-Left,MouseY-Top)){
  ToggleResidentVoice();return;
 }
 // Shared exact row bounds with the Canvas HUD renderer.
 for (int32 Row = 0; Row < GetResidentContextRowCount(); ++Row) {
  const FBox2D Bounds=GetResidentContextActionBounds(Row,PanelW,PanelH);
  if (Bounds.IsInsideOrOn(FVector2D(MouseX-Left,MouseY-Top))) {
   if (ResidentContextSelection != Row) bResidentTurnInPending = false;
   ResidentContextSelection = Row;
   ChooseResidentContextAction(Row);
   return;
  }
 }
}
void AMoonfallHeroPawn::TalkToNearestNPC() {
 if (AMoonfallWorldNPC* Resident = GetNearestResidentNPC()) {
  if (Resident->CanHeroInteract(this) && Resident->TryTalk(this)
      && Resident->ResidentId == FName(TEXT("CrossroadsGuide")))
   RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SpeakToGuide);
 }
}
void AMoonfallHeroPawn::InteractWithNearestResidentQuest() {
 // Existing Blueprint/API compatibility. Never auto-spend salvage.
 OpenFocusedResidentContext();
}
bool AMoonfallHeroPawn::CanOfferResidentMoralChoice() const {
 const auto* Resident=FocusedResident.Get();
 if(!bResidentContextOpen||!IsValid(Resident)||Resident->bAmbientVisitor
    ||Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
    ||!SupportsResidentContract(Resident->ResidentId))return false;
 // Authored settlements use scholars, elders and scouts instead of generic
 // citizens. Service providers and guards remain excluded from moral choices.
 const FName Role=Resident->SocialRole;
 if(Role!=FName(TEXT("Citizen"))&&Role!=FName(TEXT("Scholar"))
    &&Role!=FName(TEXT("Elder"))&&Role!=FName(TEXT("Scout")))return false;
 const FString Id=Resident->ResidentId.ToString();
 if(Resident->ResidentId.IsNone()||Id.Len()>87||Resident->bResidentDefeated||!IsMoonfallFaction(Resident->FactionId))return false;
 const FName DecisionId(*FString::Printf(TEXT("Dialogue.%s"),*Id));
 return !bPersistentSaveWritesBlocked&&!ResolvedMoralityChoices.Contains(DecisionId)&&ResolvedMoralityChoices.Num()<1024;
}
bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(int32 Choice) {
 if(!HasAuthority()||!GetWorld()||IsActorBeingDestroyed()||!bResidentMoralMenu
    ||!bWorldProgressInitialized||bWorldProgressLoadInProgress||bWorldProgressSaveInProgress
    ||bMerchantSaleInProgress||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress
    ||!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI()
    ||!CanOfferResidentMoralChoice()||PendingResidentMoralChoice!=Choice||!MoonfallWorldPolicy::ValidResidentMoralDecision(Choice))return false;
 auto* Resident=FocusedResident.Get();
 if(!IsValid(Resident)||!Resident->CanHeroInteract(this))return false;
 const auto Decision=MoonfallWorldPolicy::ResidentMoralDecisionFor(Choice);
 if(Salvage<Decision.Cost)return false;
 const FName Id=Resident->ResidentId;
 const FName DecisionId(*FString::Printf(TEXT("Dialogue.%s"),*Id.ToString()));
 const int32 Before=MoralityAlignment,BeforeSalvage=Salvage;
 const int32* StoredBond=ResidentBonds.Find(Id);
 const bool bHadBond=StoredBond!=nullptr;
 const int32 BeforeBond=bHadBond?*StoredBond:0;
 if(BeforeBond<-100||BeforeBond>100)return false;
 const int32 NextBond=MoonfallWorldPolicy::ResidentMoralBondAfter(BeforeBond,Choice);
 const FName Faction=Resident->FactionId;
 const int32* StoredRep=FactionReputation.Find(Faction);
 const bool bHadRep=StoredRep!=nullptr;
 const int32 BeforeRep=bHadRep?*StoredRep:0;
 if(BeforeRep<-100||BeforeRep>100)return false;
 const int32 NextRep=MoonfallWorldPolicy::ResidentMoralFactionAfter(BeforeRep,Choice);
 Salvage-=Decision.Cost;
 if(NextRep!=BeforeRep)FactionReputation.Add(Faction,NextRep);
 if(NextBond!=BeforeBond)ResidentBonds.Add(Id,NextBond);
 ResolvedMoralityChoices.Add(DecisionId,static_cast<int32>(Decision.Outcome));
 MoralityAlignment=MoonfallWorldPolicy::AlignmentAfterChoice(Before,Decision.Outcome,true,false);
 if(!SaveWorldProgress()){
  MoralityAlignment=Before;Salvage=BeforeSalvage;ResolvedMoralityChoices.Remove(DecisionId);
  if(bHadBond)ResidentBonds.Add(Id,BeforeBond);else ResidentBonds.Remove(Id);
  if(bHadRep)FactionReputation.Add(Faction,BeforeRep);else FactionReputation.Remove(Faction);
  return false;
 }
 // Publish only after the durable transaction succeeds. A declined choice
 // is private; no rumors can modify morality, player bonds or faction standing.
 if(IsValid(Resident)&&!Resident->IsActorBeingDestroyed()&&Resident->GetWorld()==GetWorld()&&GetWorld()){
  const int Weight=MoonfallWorldPolicy::ChoiceAlignmentWeight(Decision.Outcome);
  if(Weight!=0){
   if(auto* Society=GetWorld()->GetSubsystem<UMoonfallLivingWorldSubsystem>()){
    const FName NewsId(*FString::Printf(TEXT("%s%s"),Weight>0?TEXT("MoralAid_"):TEXT("MoralThreat_"),*Id.ToString()));
    Society->PublishObservation(Id,NewsId,Resident->GetActorLocation(),false,600.f);
   }
  }
 }
 bResidentMoralMenu=false;PendingResidentMoralChoice=INDEX_NONE;ResidentContextSelection=0;
 const int32 AppliedDelta=MoralityAlignment-MoonfallWorldPolicy::ClampAlignment(Before);
 static const TCHAR* OutcomeText[]={TEXT("You gave supplies."),TEXT("You chose not to intervene."),TEXT("You threatened the resident."),TEXT("You contributed emergency aid."),TEXT("You funded community relief.")};
 ResidentFeedbackMessage=FString::Printf(TEXT("%s Morality %+d | Bond %+d | Faction %+d."),OutcomeText[Choice],AppliedDelta,NextBond-BeforeBond,NextRep-BeforeRep);
 ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+8.f;
 return true;
}
bool AMoonfallHeroPawn::ChooseResidentContextAction(int32 Choice) {
 StopResidentVoice();
 AMoonfallWorldNPC* Resident = FocusedResident.Get();
 if (!bResidentContextOpen || !IsValid(Resident) || !Resident->CanHeroInteract(this)) {
  CloseResidentContext();
  return false;
 }
 if(bResidentMoralMenu){
  using namespace MoonfallWorldPolicy;
  if(PendingResidentMoralChoice!=INDEX_NONE){
   if(Choice==1){
    ResidentContextSelection=PendingResidentMoralChoice;
    PendingResidentMoralChoice=INDEX_NONE;
    ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;
    return true;
   }
   if(Choice!=0)return false;
   const bool bDone=ChooseResidentMoralOutcome(PendingResidentMoralChoice);
   if(!bDone){
    ResidentContextSelection=1; // Explicitly reselect commit after a failed attempt.
    ResidentFeedbackMessage=TEXT("Decision not saved. Retry or return.");
    ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
   }
   return bDone;
  }
  if(Choice==ResidentMoralDecisionCount){bResidentMoralMenu=false;PendingResidentMoralChoice=INDEX_NONE;ResidentContextSelection=0;return true;}
  if(!ValidResidentMoralDecision(Choice)||!CanOfferResidentMoralChoice())return false;
  if(Salvage<ResidentMoralDecisionFor(Choice).Cost){
   ResidentFeedbackMessage=TEXT("Not enough salvage.");ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;
  }
  // Review is non-mutating, with cancel selected and no timed input requirement.
  PendingResidentMoralChoice=Choice;ResidentContextSelection=1;
  ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;
  return true;
 }
 if(bResidentVaultMenu)return ChooseVaultAction(Choice);
 if(bResidentMerchantMenu){
  if((Choice==5||Choice==6)&&!CanTradeNewMerchantStock())return false;
  if(Choice==6){if(!CanOpenCoinMerchant())return false;ClearMerchantConfirmation();bResidentVaultMenu=true;bVaultWithdraw=false;VaultSelection=0;ResidentContextSelection=0;return true;}
  if(Choice==5)return ConfirmBagUpgrade();
  if(PendingBagUpgradeCapacity!=0)ClearMerchantConfirmation();
  if(Choice==4){ClearMerchantConfirmation();bResidentMerchantMenu=false;ResidentContextSelection=0;return true;}
  if(!CanOpenCoinMerchant()){CloseResidentContext();return false;}
  if(Choice==3){ClearMerchantConfirmation();MerchantTradeMode=CanTradeNewMerchantStock()?MoonfallMoney::TradeMode(MerchantTradeMode):2;ResidentContextSelection=0;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;}
  if(Choice==7||Choice==8){
   if(MerchantTradeMode!=0)return false;
   ClearMerchantConfirmation();ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;
   MerchantSellIndex=MoonfallMoney::VaultPageSelection(MerchantSellIndex,InventoryItemCodes.Num(),Choice==7?-1:1);
   SelectMerchantSaleItem(0);
   return true;
  }
  if(Choice==0||Choice==1){
   ClearMerchantConfirmation();ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;
   if(MerchantTradeMode==0)SelectMerchantSaleItem(Choice==0?-1:1);
   else if(MerchantTradeMode==1){
    const int32 Count=GetMerchantStockCount();
    MerchantStockIndex=(FMath::Clamp(MerchantStockIndex,0,Count-1)+(Choice==0?-1:1)+Count)%Count;
   }else if(MerchantTradeMode==2){
    MerchantBuybackIndex=GetMerchantBuybackHistory().Browse(MerchantBuybackIndex,Choice==0?-1:1);
   }
   return true;
  }
  if(Choice!=2)return false;
  const bool bSelling=MerchantTradeMode==0;
  if(!IsMerchantConfirmationCurrent()){
   ClearMerchantConfirmation();
   const int64 Price=GetMerchantTradeQuote();
   MoonfallMoney::FWallet Candidate{WalletCopper};
   if(!FMath::IsFinite(Health)||Health<=0.f||IsRecentlyInCombatForAmbientAI()
      ||(bSelling?!Candidate.Credit(Price):(!HasBagRoom()||!Candidate.Debit(Price)))){
    ResidentFeedbackMessage=GetMerchantTradeStatusText();ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;
   }
   MerchantConfirmMode=MerchantTradeMode;
   MerchantConfirmCode=bSelling?MerchantSellCode:MerchantTradeMode==1?GetMerchantStockCode():GetMerchantBuybackCode();
   MerchantConfirmIndex=bSelling?MerchantSellIndex:MerchantTradeMode==1?MerchantStockIndex:MerchantBuybackIndex;
   MerchantConfirmPrice=Price;MerchantConfirmRevision=EquipmentInventoryRevision;
   MerchantConfirmWallet=WalletCopper;MerchantConfirmResident=Resident->ResidentId;
   MerchantConfirmLoadout=GetEquipmentLoadoutFingerprint();
   MerchantConfirmAfter=FPlatformTime::Seconds()+0.35;
   bMerchantConfirmPending=true;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;
   return true;
  }
  // No expiry: accessibility users may review indefinitely. Ignore repeated early input.
  if(FPlatformTime::Seconds()<MerchantConfirmAfter)return false;
  const bool bTraded=bSelling?SellMerchantItem():BuyMerchantItem();
  ClearMerchantConfirmation();
  ResidentFeedbackMessage=bTraded?(bSelling?TEXT("Item sold; coins saved."):TEXT("Purchased; item saved in bag.")):
    TEXT("Trade unavailable: item, funds, combat, capacity or save.");
  ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
  return bTraded;
 }
 if (Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
     && Resident->ResidentId==FName(TEXT("MoonwatchTrader"))) {
  auto* Preview=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>():nullptr;
  if(!IsValid(Preview)||!bPersistentSaveWritesBlocked||bWaterSwimming||!HasAuthority()) {
   CloseResidentContext();return false;
  }
  if(OceanRecipePage==-3){
   using namespace MoonfallOceanCrafting;
   const auto Learned=[Preview](int Id){return Preview->IsOceanRecipeLearned(Id);};
   const int32 LearnedRank=MoonfallProfessionProgress::RecipeRankLimit(Preview->GetDiscoveredProfessionRecipes());
   const unsigned DiscoveryMask=Preview->GetFormulaDiscoveryMask();
   if(Choice==0){
    if(!Learned(OceanGeneratedRecipe))return false;
    OceanRecipePage=OceanGeneratedRecipe;
    const auto Quote=Preview->GetOceanRecipeQuote(OceanRecipePage);
    const int32 Quantity=Preview->GetOceanRecommendedQuantity(OceanRecipePage,Quote);
    // Focus only; the next explicit activation is required to craft.
    const int32 Row=CraftRowForQuantity(OceanRecipePage,Quantity);
    ResidentContextSelection=!IsRecentlyInCombatForAmbientAI()&&Row>=0?Row:0;
   }
   else if(Choice==1||Choice==2){
    const unsigned Mask=Choice==1?Preview->GetRecentLearnedTreasureMask(FormulaFamily(OceanGeneratedRecipe)):
     LearnedTreasureMask(FormulaFamily(OceanGeneratedRecipe),LearnedRank,DiscoveryMask);
    const int32 Recovered=BrowseRecoveredTreasure(OceanGeneratedRecipe,Mask);
    if(Recovered<0){
     ResidentFeedbackMessage=Choice==1?TEXT("No newly learned treasure recipes for this profession."):TEXT("No learned treasure recipes for this profession.");
     ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;
    }
    OceanGeneratedRecipe=Recovered;
   }
   else if(Choice==3||Choice==4){
    const int32 Next=BrowseLearnedRank(OceanGeneratedRecipe,Choice==3?-1:1,LearnedRank,DiscoveryMask);
    if(Next>=0)OceanGeneratedRecipe=Next;
   }
   else if(Choice==5){
    int32 Quantity=0;
    const int32 Suggested=Preview->RecommendOceanFormula(OceanGeneratedRecipe,&Quantity);
    if(Suggested<0){
     ResidentFeedbackMessage=TEXT("No craftable or supply-ready formula for this profession.");
     ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;
    }
    OceanGeneratedRecipe=Suggested;
    const auto SuggestedQuote=Preview->GetOceanRecipeQuote(Suggested);
    if(!SuggestedQuote.Ready()&&Quantity>0){
     OceanRecipePage=Suggested;
     const int32 Row=CraftRowForQuantity(Suggested,Quantity);
     ResidentContextSelection=Row>=0?Row:0;
     ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;
    }
   }
   else if(Choice==6){
    const int32 Next=BrowseTierPosition(OceanGeneratedRecipe,LearnedRank,DiscoveryMask);
    if(Next<0){
     ResidentFeedbackMessage=TEXT("No other learned recipe rank for this profession.");
     ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;return false;
    }
    OceanGeneratedRecipe=Next;
   }
   else if(Choice==7){
    const int32 Next=BrowseLearnedProfession(OceanGeneratedRecipe,LearnedRank,DiscoveryMask);
    if(Next<0||!Learned(Next))return false;
    OceanGeneratedRecipe=Next;
   }
   else if(Choice==8)OceanRecipePage=-1;
   else return false;
   if(OceanRecipePage==-1)ResidentContextSelection=0;
   ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;
  }
  if(OceanRecipePage==-2) {
   using namespace MoonfallOceanCrafting;
   if(Choice==RecipesPerPage+2) OceanRecipePage=-1;
   else if(Choice==RecipesPerPage&&OceanRecipeListPage>0)--OceanRecipeListPage;
   else if(Choice==RecipesPerPage+1&&OceanRecipeListPage+1<Preview->LearnedOceanPageCount())++OceanRecipeListPage;
   else {const int32 Recipe=Choice>=0&&Choice<RecipesPerPage?Preview->LearnedOceanRecipeAt(OceanRecipeListPage*RecipesPerPage+Choice):-1;if(Recipe<0)return false;OceanRecipePage=Recipe;}
   ResidentContextSelection=0;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;
  }
  if(OceanRecipePage>=0) {
   if(Choice==2){CloseResidentContext();return true;}
   if(Choice==1){if(MoonfallOceanCrafting::Generated(OceanRecipePage)){OceanGeneratedRecipe=OceanRecipePage;OceanRecipePage=-3;ResidentContextSelection=0;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;}
    const int32 Index=FMath::Max(0,Preview->LearnedOceanRecipeIndex(OceanRecipePage));OceanRecipeListPage=Index/MoonfallOceanCrafting::RecipesPerPage;const int32 RecipeRow=Index%MoonfallOceanCrafting::RecipesPerPage;OceanRecipePage=-2;ResidentContextSelection=RecipeRow;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;}
   if(MoonfallOceanCrafting::MealYield(OceanRecipePage)>0&&Choice==3) {
    using namespace MoonfallOceanCrafting;
    const auto Readiness=CanEatProvision(Preview->GetProvisions(),Health,MaxHealth,IsRecentlyInCombatForAmbientAI());
    const bool bAte=Readiness==ProvisionReadiness::Ready&&Preview->ConsumeProvision();
    ResidentFeedbackMessage=bAte?TEXT("Provision eaten; health restored."):
      Readiness==ProvisionReadiness::Combat?TEXT("Cannot eat in combat."):
      Readiness==ProvisionReadiness::Empty?TEXT("No provisions available."):
      Readiness==ProvisionReadiness::FullHealth?TEXT("Health is full."):TEXT("Provision unavailable.");
    ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
    if(bAte) {
     Health=FMath::Min(MaxHealth,Health+MaxHealth*(float(Preview->GetProvisionHealPercent())/100.f));
     OnHealthChanged(Health,MaxHealth);
    }
    return bAte;
   }
   const int32 BatchQuantity=MoonfallOceanCrafting::BatchQuantityForRow(OceanRecipePage,Choice);
   if(BatchQuantity>0) {
    const int32 Count=BatchQuantity;
    const int32 Before=Preview->GetProfessionActions(MoonfallOceanCrafting::ProfessionTrack(OceanRecipePage));
    const bool bCrafted=!IsRecentlyInCombatForAmbientAI()&&Preview->CraftOceanRecipeBatch(OceanRecipePage,Count);
    ResidentFeedbackMessage=bCrafted?FString::Printf(TEXT("Completed %d crafts."),Count)+Preview->GetOceanTrainingFeedback(OceanRecipePage,Before):
      IsRecentlyInCombatForAmbientAI()?FString(TEXT("Cannot craft in combat")):Preview->GetOceanBatchBlocker(OceanRecipePage,Count);
    ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
    return bCrafted;
   }
   if(Choice!=0||!MoonfallOceanCrafting::ValidRecipe(OceanRecipePage))return false;
   const int32 Before=Preview->GetProfessionActions(MoonfallOceanCrafting::ProfessionTrack(OceanRecipePage));
   const bool bCrafted=!IsRecentlyInCombatForAmbientAI() && Preview->CraftOceanRecipe(OceanRecipePage);
   ResidentFeedbackMessage=bCrafted?FString(TEXT("Recipe crafted."))+Preview->GetOceanTrainingFeedback(OceanRecipePage,Before):IsRecentlyInCombatForAmbientAI()?FString(TEXT("Cannot craft in combat")):Preview->GetOceanRecipeBlocker(OceanRecipePage);
   if(ResidentFeedbackMessage.IsEmpty())ResidentFeedbackMessage=TEXT("Craft unavailable");
   ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
   return bCrafted;
  }
  if(Choice==5){if(!Preview->IsOceanRecipeLearned(OceanGeneratedRecipe))OceanGeneratedRecipe=MoonfallOceanCrafting::RecipeCount;OceanRecipePage=-3;ResidentContextSelection=0;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;}
  if(Choice==3){OceanRecipeListPage=0;OceanRecipePage=-2;ResidentContextSelection=0;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;}
  if(Choice==4) {
   const int32 Id=Preview->NextRegionalContract();
   const bool bDelivered=!IsRecentlyInCombatForAmbientAI()&&Preview->DeliverRegionalContract(Id);
   ResidentFeedbackMessage=bDelivered?FString::Printf(TEXT("Delivered to %s: +1 breath tonic."),UTF8_TO_TCHAR(MoonfallNorth::Zones[Id].Name)):
     IsRecentlyInCombatForAmbientAI()?FString(TEXT("Cannot deliver in combat")):Preview->GetRegionalDeliveryGuidance();
   ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
   return bDelivered;
  }
 }
 if(Choice==3&&Resident->bAmbientVisitor){
  auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
  if(!IsValid(Mode)||!Mode->AcceptSupplyEscort(this,Resident))return false;
  CloseResidentContext();return true;
 }
 const int32 TreatyBorder=GetDiplomaticChoiceBorder(Choice);
 if(TreatyBorder!=INDEX_NONE){
  bResidentTurnInPending=false;
  const bool bSigned=EndorseRegionalTreaty(TreatyBorder);
  ResidentFeedbackMessage=bSigned
    ?(MoonfallLivingSimulation::TreatyComplete(RegionalTreatyMask,TreatyBorder)?TEXT("Both delegates signed. Border accord active."):TEXT("Signed. Visit the neighboring delegate."))
    :TEXT("Already signed or endorsement unavailable.");
  ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+5.f;
  return bSigned;
 }
 if(Choice==3&&CanOpenCoinMerchant()){
  bResidentTurnInPending=false;bResidentMerchantMenu=true;bResidentVaultMenu=false;MerchantSellIndex=0;
  ClearMerchantConfirmation();
  MerchantTradeMode=CanTradeNewMerchantStock()?0:2;MerchantStockIndex=0;MerchantStockLevel=Level;MerchantBuybackIndex=0;
  MerchantStockStanding=GetFactionReputation(Resident->FactionId);
  MerchantStockFaction=Resident->FactionId==FName(TEXT("AshenClans"))?1:
    Resident->FactionId==FName(TEXT("StoneHearth"))?2:Resident->FactionId==FName(TEXT("Wanderers"))?3:0;
  SelectMerchantSaleItem(0);ResidentContextSelection=0;return true;
 }
 if(Choice==3&&CanOfferResidentMoralChoice()){
  bResidentTurnInPending=false;bResidentMoralMenu=true;PendingResidentMoralChoice=INDEX_NONE;ResidentContextSelection=0;ResidentFeedbackMessage.Empty();ResidentFeedbackUntil=0.f;return true;
 }
 if(Choice==3&&!Resident->bAmbientVisitor&&Resident->SocialRole==FName(TEXT("Scout"))&&GetResidentContextRowCount()==4){
  const bool bReported=ReportScoutDeeds(Resident);
  ResidentFeedbackMessage=bReported?FString::Printf(TEXT("Trust earned: %d"),GetResidentBond(Resident->ResidentId)):TEXT("Complete contract + 1/3/5 dungeons; no combat.");
  ResidentFeedbackUntil=GetWorld()->GetTimeSeconds()+4.f;
  return bReported;
 }
 if (Choice == 2) { CloseResidentContext(); return true; }
 if (Choice == 0) {
  bResidentTurnInPending = false;
  if (!Resident->TryTalk(this)) return false;
  // Opening or immediately closing a menu is not a completed conversation.
  if (Resident->ResidentId == FName(TEXT("CrossroadsGuide")))
   RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SpeakToGuide);
  ResidentFeedbackMessage = Resident->LastSpokenLine.ToString();
  ResidentFeedbackUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 8.f : 0.f;
  return true;
 }
 if (Choice != 1) return false;
 if (Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
     && Resident->ResidentId==FName(TEXT("MoonwatchTrader"))) {
  auto* Preview=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>():nullptr;
  const bool bBought=IsValid(Preview) && bPersistentSaveWritesBlocked && !bWaterSwimming
      && Preview->BuyIslandTonic();
  ResidentFeedbackMessage=bBought?TEXT("Breath tonic purchased."):
      TEXT("Need credits and room for a tonic.");
  ResidentFeedbackUntil=GetWorld()?GetWorld()->GetTimeSeconds()+4.f:0.f;
  return bBought;
 }
 if (Resident->bAmbientVisitor) {
  // Ambient encounters never offer an unfinishable persistent contract.
  const FText Notice=FText::FromString(
      TEXT("This traveler has no contract. Select Talk to hear their story."));
  ResidentFeedbackMessage=Notice.ToString();
  ResidentFeedbackUntil=GetWorld()?GetWorld()->GetTimeSeconds()+4.f:0.f;
  OnResidentQuestFeedback(Notice,false);
  return false;
 }
 // Unsupported resident IDs are story-only: the persistent save system
 // must not silently reject a quest offered by its UI.
 if (!SupportsResidentContract(Resident->ResidentId)) {
  const FText Notice=FText::FromString(
      TEXT("This resident has no contract. Select Talk to hear their story."));
  ResidentFeedbackMessage=Notice.ToString();
  ResidentFeedbackUntil=GetWorld()?GetWorld()->GetTimeSeconds()+4.f:0.f;
  OnResidentQuestFeedback(Notice,false);
  return false;
 }
 const int32 State = GetResidentQuestState(Resident->ResidentId);
 bool bSucceeded = false;
 FText Message;
 if (State == 0) {
  bSucceeded = Resident->OfferResidentQuest(this);
  Message = bSucceeded ? FText::FromString(TEXT("Contract accepted."))
    : FText::FromString(TEXT("Contract unavailable."));
 } else if (State == 1) {
  if (Salvage < Resident->GetContractSalvageCost()) {
   bResidentTurnInPending = false;
   Message = FText::FromString(TEXT("Not enough salvage to complete this contract."));
  } else if (!bResidentTurnInPending || !GetWorld()
      || GetWorld()->GetTimeSeconds() > ResidentTurnInConfirmUntil) {
   bResidentTurnInPending = true;
   ResidentTurnInConfirmUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 6.f : 0.f;
   ResidentTurnInConfirmAfter = GetWorld() ? GetWorld()->GetTimeSeconds() + 0.35f : 0.f;
   const int32 Cost=Resident->GetContractSalvageCost();
   const int32 RewardXP=MoonfallQuestXP::Reward(Cost,Level);
   const int64 Coins=MoonfallMoney::ContractCredit(Cost,Level,WalletCopper);
   Message = FText::FromString(FString::Printf(
     TEXT("Confirm spending %d salvage | +%d XP"),Cost,RewardXP)
     +FString::Printf(TEXT(" | +%lldc"),static_cast<long long>(Coins)));
  } else if (GetWorld()->GetTimeSeconds() < ResidentTurnInConfirmAfter) {
   Message = FText::FromString(TEXT("Confirm once more after a short moment."));
  } else {
   bResidentTurnInPending = false;
   const auto Reward=MoonfallQuestXP::Preview(Resident->GetContractSalvageCost(),
      Level,Experience,ExperienceToNextLevel);
   const int64 Coins=MoonfallMoney::ContractCredit(Resident->GetContractSalvageCost(),Level,WalletCopper);
   bSucceeded = Resident->TurnInResidentQuest(this);
   Message = bSucceeded ? FText::FromString(Reward.LevelsGained>0
      ? FString::Printf(TEXT("Complete! +%d XP | Level %d"),Reward.RewardXP,Reward.FinalLevel)
      : FString::Printf(TEXT("Contract complete | +%d XP"),Reward.RewardXP))
     : FText::FromString(TEXT("Contract could not be completed."));
   if(bSucceeded)Message=FText::FromString(Message.ToString()+FString::Printf(TEXT(" | +%lldc"),static_cast<long long>(Coins)));
  }
 } else {
  Message = FText::FromString(TEXT("This contract is already complete."));
 }
 ResidentFeedbackMessage = Message.ToString();
 ResidentFeedbackUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 4.f : 0.f;
 OnResidentQuestFeedback(Message, bSucceeded);
 // Keep menu available after accepting. Update quest state for UI.
 if (bSucceeded) OnResidentContextOpened(Resident, Resident->DisplayName,
      GetResidentQuestState(Resident->ResidentId), Resident->GetContractSalvageCost());
 return bSucceeded;
}

// Bounded, persistent faction relationship API. No free reputation on repeated talk.
namespace {
bool IsMoonfallFaction(FName Faction) {
 return Faction == FName(TEXT("Wanderers"))
    || Faction == FName(TEXT("VerdantCircle"))
    || Faction == FName(TEXT("StoneHearth"))
    || Faction == FName(TEXT("MoonCoven"))
    || Faction == FName(TEXT("AshenClans"));
}
}
int32 AMoonfallHeroPawn::GetFactionReputation(FName Faction) const {
 if (const int32* Value = FactionReputation.Find(Faction)) return FMath::Clamp(*Value, -100, 100);
 return 0;
}
bool AMoonfallHeroPawn::ChangeFactionReputation(FName Faction, int32 Delta) {
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (!IsMoonfallFaction(Faction) || Delta == 0 || Health <= 0.f) return false;
 const int32* StoredReputation=FactionReputation.Find(Faction);
 const bool bHadReputation=StoredReputation!=nullptr;
 const int32 OldValue=bHadReputation?*StoredReputation:0;
 if(OldValue<-100||OldValue>100)return false;
 const int32 NewValue = static_cast<int32>(FMath::Clamp(
    static_cast<int64>(OldValue) + static_cast<int64>(Delta),
    static_cast<int64>(-100), static_cast<int64>(100)));
 if (OldValue == NewValue) return false;
 FactionReputation.Add(Faction, NewValue);
 if (!SaveWorldProgress()) {
  if (!bHadReputation) FactionReputation.Remove(Faction);
  else FactionReputation.Add(Faction, OldValue);
  return false;
 }
 return true;
}

namespace {
const TArray<FName>& NamedMoonfallResidentIds() {
 static const TArray<FName> Keys=[] {
  TArray<FName> Result;
  Result.Reserve(MoonfallQuestJournal::ResidentCount);
  for (const auto& Entry : MoonfallQuestJournal::Residents)
   Result.Add(FName(UTF8_TO_TCHAR(Entry.Id)));
  return Result;
 }();
 return Keys;
}
bool IsNamedMoonfallResident(FName Id) {
 return NamedMoonfallResidentIds().Contains(Id);
}
}
bool AMoonfallHeroPawn::SupportsResidentContract(FName ResidentId) const {
 return IsNamedMoonfallResident(ResidentId);
}
int32 AMoonfallHeroPawn::GetSettlementWelfareScore(FName ResidentId) const {
 if(!IsCompanionPartyRestoreReady()||ResidentId.IsNone())return 0;
 const char* Location=nullptr;
 for(const auto& Entry:MoonfallQuestJournal::Residents){
  if(FName(UTF8_TO_TCHAR(Entry.Id),FNAME_Find)==ResidentId){Location=Entry.Location;break;}
 }
 if(!Location)return 0;
 int32 Score=0;
 // The authored catalogue is bounded; only conversation or explicit queries
 // evaluate welfare. No actor scans, new ledger entries or repeated rewards.
 for(const auto& Entry:MoonfallQuestJournal::Residents){
  if(FCStringAnsi::Strcmp(Location,Entry.Location)!=0)continue;
  const FName Id(UTF8_TO_TCHAR(Entry.Id),FNAME_Find);
  if(Id.IsNone())continue;
  Score+=MoonfallWorldPolicy::SettlementDeedWeight(GetResidentDialogueOutcome(Id),HasResidentContractMemory(Id));
 }
 return Score;
}
int32 AMoonfallHeroPawn::GetRegionalPoliticalWelfare(int32 Zone) const {
 if(!IsCompanionPartyRestoreReady()||Zone<0||Zone>=MoonfallLivingSimulation::RegionCount
    ||!MoonfallChronicle::RecordedEnding(RecordedChronicleEnding,
      static_cast<uint32>(DiscoveredDungeonMask),static_cast<uint32>(DefeatedDungeonBossMask)))return 0;
 const int32 Development=RegionalDevelopmentRanks.IsValidIndex(Zone)?RegionalDevelopmentRanks[Zone]:0;
 return MoonfallLivingSimulation::PoliticalWelfare(RecordedChronicleEnding,Zone,RegionalTreatyMask,
     RegionalEscortRewardMask,MoonfallMoney::DevelopmentWelfare(Development,RecordedChronicleEnding));
}
int32 AMoonfallHeroPawn::GetResidentBond(FName ResidentId) const {
 if (!IsNamedMoonfallResident(ResidentId)) return 0;
 if (const int32* Value = ResidentBonds.Find(ResidentId))
  return FMath::Clamp(*Value, -100, 100);
 return 0;
}
bool AMoonfallHeroPawn::ReportScoutDeeds(AMoonfallWorldNPC* Resident){
 if(!HasAuthority()||!IsValid(Resident)||Resident->IsActorBeingDestroyed()
    ||Resident->GetWorld()!=GetWorld()||Resident->bAmbientVisitor
    ||Resident->SocialRole!=FName(TEXT("Scout"))||!Resident->CanHeroInteract(this)
    ||IsRecentlyInCombatForAmbientAI()||!IsNamedMoonfallResident(Resident->ResidentId))return false;
 const int Current=GetResidentBond(Resident->ResidentId);
 const int Target=MoonfallWorldPolicy::ScoutDeedTrust(Current,GetTotalDefeatedDungeonBosses(),
      GetResidentQuestState(Resident->ResidentId)==2,GetFactionReputation(Resident->FactionId));
 return Target>Current&&ChangeResidentBond(Resident->ResidentId,Target-Current);
}
int32 AMoonfallHeroPawn::GetCompanionGearCode(FName ResidentId,int32 Slot) const{
 if(!IsNamedMoonfallResident(ResidentId)||Slot<0||Slot>2)return 0;
 const auto* Gear=CompanionGear.Find(ResidentId);
 const int32 Code=Gear?Gear->Get(Slot):0;
 return MoonfallGearAdvisor::Valid(Code,Slot)?Code:0;
}
int32 AMoonfallHeroPawn::GetCompanionGearTier(FName ResidentId,int32 Slot) const{
 return GetCompanionGearCode(ResidentId,Slot)%1000;
}
bool AMoonfallHeroPawn::TradeCompanionGear(AMoonfallWorldNPC* Resident,int32 Slot,bool bReturn){
 if(!HasAlignedInventoryInstances())return false;
 // Do not stage a companion trade during another inventory/save transaction.
 if(!GetWorld()||IsActorBeingDestroyed()||!HasAuthority()
    ||!FMath::IsFinite(Health)||Health<=0.f||!bWorldProgressInitialized
    ||bWorldProgressLoadInProgress||bPersistentSaveWritesBlocked
    ||bEquipmentCraftInProgress||bEquipBestInProgress||bTalentAllocationInProgress||bMerchantSaleInProgress)return false;
 if(!IsValid(Resident)||Resident->GetWorld()!=GetWorld()
    ||!Resident->CanHeroInteract(this)||IsRecentlyInCombatForAmbientAI()
    ||Slot<0||Slot>2||!IsNamedMoonfallResident(Resident->ResidentId))return false;
 const auto* Mode=GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>();
 if(!Mode||Mode->GetLocalCompanion()!=Resident)return false;
 const FName Id=Resident->ResidentId;
 const auto* Prior=CompanionGear.Find(Id);
 const FMoonfallCompanionGearRecord Previous=Prior?*Prior:FMoonfallCompanionGearRecord{};
 const int32 Old=Previous.Get(Slot);
 if(Old!=0&&!MoonfallGearAdvisor::Valid(Old,Slot))return false;
 // Reserve every raw equipped reference, but allow genuinely spare copies.
 // Evaluate ownership only once per distinct worn candidate, never per bag row.
 int32 Index=INDEX_NONE,BestScore=GetItemPower(Old);
 if(!bReturn){
  MoonfallEquipmentLayout::FFullLoadout Worn{};
  for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I)
   Worn[I]=GetRawEquipmentSlotCode(I);
  TSet<int32> ProtectedCodes,CheckedCodes;
  for(int32 I=0;I<MoonfallEquipmentLayout::ActiveSlotCount;++I){
   const int32 Code=Worn[I];
   if(!MoonfallGearAdvisor::Valid(Code,Slot)||CheckedCodes.Contains(Code))continue;
   CheckedCodes.Add(Code);
   if(!MoonfallEquipmentLayout::CanRemoveFullCopy(Code,Worn,
       MoonfallEquipmentLayout::ActiveSlotCount,InventoryItemCodes))
    ProtectedCodes.Add(Code);
  }
  // Automatic exchange must never downgrade or repeatedly swap equal-value gear.
  for(int32 I=0;I<InventoryItemCodes.Num();++I){
   const int32 Code=InventoryItemCodes[I];
   if(!MoonfallGearAdvisor::Valid(Code,Slot)||ProtectedCodes.Contains(Code))continue;
   const int32 Score=GetItemPower(Code);
   if(Score>BestScore){Index=I;BestScore=Score;}
  }
  if(Index==INDEX_NONE)return false;
 }else if(Old==0||!HasBagRoom())return false;
 TGuardValue<bool> TransactionGuard(bMerchantSaleInProgress,true);
 if(Index!=INDEX_NONE&&(HasSocketedBagItem(Index)||IsExplicitlyWornBagItem(Index)))return false;
 const TArray<int32> PreviousBag=InventoryItemCodes;
 const TArray<int64> PreviousBagIds=BagInstanceIds;
 FMoonfallCompanionGearRecord Next=Previous;
 const int32 NewCode=bReturn?0:InventoryItemCodes[Index];
 // Companion-owned gear is not yet instance-aware. Returned equipment
 // receives a new ID; rune attachment must remain disabled until integrated.
 if(Index!=INDEX_NONE){InventoryItemCodes.RemoveAt(Index);BagInstanceIds.RemoveAt(Index);}
 if(Old!=0){InventoryItemCodes.Add(Old);BagInstanceIds.Add(AllocateInventoryInstanceId());}
 MarkEquipmentInventoryDirty();
 Next.Set(Slot,NewCode);
 if(Next.Weapon==0&&Next.Armor==0&&Next.Accessory==0)CompanionGear.Remove(Id);
 else CompanionGear.Add(Id,Next);
 if(!SaveWorldProgress()){
  InventoryItemCodes=PreviousBag;
  BagInstanceIds=PreviousBagIds;
  MarkEquipmentInventoryDirty();
  if(Previous.Weapon==0&&Previous.Armor==0&&Previous.Accessory==0)CompanionGear.Remove(Id);
  else CompanionGear.Add(Id,Previous);
  return false;
 }
 ReconcileRemovedInventorySelection(Index);
 return true;
}
bool AMoonfallHeroPawn::CommitCompanionParty(const FMoonfallCompanionPartyRecord& Next){
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 // Explicit party changes require a live hero; vitals synchronization is separate.
 if(!HasAuthority()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f
     ||!MoonfallWorldPolicy::ValidCompanionParty(!Next.ResidentId.IsNone(),Next.Stance,Next.Health,Next.AbilityReadyUtc)
     ||(!Next.ResidentId.IsNone()&&!IsNamedMoonfallResident(Next.ResidentId)))return false;
 const auto Previous=CompanionParty;
 CompanionParty=Next;
 if(!SaveWorldProgress()){CompanionParty=Previous;return false;}
 return true;
}
void AMoonfallHeroPawn::UpdateCompanionVitals(FName ResidentId,float NewHealth,int64 AbilityReadyUtc){
 if(!HasAuthority()||ResidentId.IsNone()||CompanionParty.ResidentId!=ResidentId
    ||!MoonfallWorldPolicy::ValidCompanionParty(true,CompanionParty.Stance,NewHealth,AbilityReadyUtc))return;
 CompanionParty.Health=NewHealth;
 CompanionParty.AbilityReadyUtc=AbilityReadyUtc;
}
uint32 AMoonfallHeroPawn::GetCompanionProfile(FName ResidentId) const {
 if(!IsNamedMoonfallResident(ResidentId))return 0;
 const int32* Profile=CompanionProfiles.Find(ResidentId);
 return Profile&&*Profile>0&&MoonfallWorldPolicy::ValidCompanionProfile(static_cast<uint32>(*Profile))
     ?static_cast<uint32>(*Profile):0u;
}
bool AMoonfallHeroPawn::CommitCompanionProfile(FName ResidentId,uint32 Profile){
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if(!HasAuthority()||IsActorBeingDestroyed()||!FMath::IsFinite(Health)||Health<=0.f||!IsNamedMoonfallResident(ResidentId)
     ||!MoonfallWorldPolicy::ValidCompanionProfile(Profile))return false;
 const int32* StoredProfile=CompanionProfiles.Find(ResidentId);
 if(StoredProfile&&(*StoredProfile<=0||!MoonfallWorldPolicy::ValidCompanionProfile(static_cast<uint32>(*StoredProfile))))return false;
 const uint32 Previous=StoredProfile?static_cast<uint32>(*StoredProfile):0u;
 if(Previous==Profile)return true;
 if(Profile==0)CompanionProfiles.Remove(ResidentId);
 else CompanionProfiles.Add(ResidentId,static_cast<int32>(Profile));
 if(!SaveWorldProgress()){
  if(Previous==0)CompanionProfiles.Remove(ResidentId);
  else CompanionProfiles.Add(ResidentId,static_cast<int32>(Previous));
  return false;
 }
 return true;
}
bool AMoonfallHeroPawn::ChangeResidentBond(FName ResidentId, int32 Delta) {
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (!IsNamedMoonfallResident(ResidentId) || Delta == 0 || Health <= 0.f) return false;
 const int32* StoredBond=ResidentBonds.Find(ResidentId);
 const bool bHadBond=StoredBond!=nullptr;
 const int32 Previous=bHadBond?*StoredBond:0;
 if(Previous<-100||Previous>100)return false;
 const int32 Next = static_cast<int32>(FMath::Clamp(
     static_cast<int64>(Previous) + static_cast<int64>(Delta),
     static_cast<int64>(-100), static_cast<int64>(100)));
 if (Next == Previous) return false;
 ResidentBonds.Add(ResidentId, Next);
 // Failed disk writes must not grant a relationship or destroy the old one.
 if (!SaveWorldProgress()) {
  if (!bHadBond) ResidentBonds.Remove(ResidentId);
  else ResidentBonds.Add(ResidentId, Previous);
  return false;
 }
 return true;
}

int32 AMoonfallHeroPawn::GetResidentQuestState(FName ResidentId) const {
 if (!IsNamedMoonfallResident(ResidentId)) return 0;
 if (const int32* Value = ResidentQuestStates.Find(ResidentId))
  return (*Value == 1 || *Value == 2) ? *Value : 0;
 return 0;
}
bool AMoonfallHeroPawn::AcceptResidentQuest(FName ResidentId) {
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (!IsNamedMoonfallResident(ResidentId) || Health <= 0.f
     || bOptionsOpen || bInventoryOpen || bAtlasOpen || bTalentWebOpen || GetResidentQuestState(ResidentId) != 0) return false;
 int ActiveContracts=0;
 for(const auto& Entry:ResidentQuestStates) if(Entry.Value==1) ++ActiveContracts;
 if(!MoonfallQuestJournal::CanAccept(ActiveContracts)) return false;
 const int32* ExistingState = ResidentQuestStates.Find(ResidentId);
 if (ExistingState && *ExistingState != 0) return false;
 const bool bHadZeroState = ExistingState != nullptr;
 ResidentQuestStates.Add(ResidentId, 1);
 if (!SaveWorldProgress()) {
  if (bHadZeroState) ResidentQuestStates.Add(ResidentId, 0);
  else ResidentQuestStates.Remove(ResidentId);
  return false;
 }
 return true;
}
bool AMoonfallHeroPawn::CompleteResidentQuest(AMoonfallWorldNPC* Resident) {
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !FMath::IsFinite(Health)
     || !bWorldProgressInitialized || bWorldProgressLoadInProgress || bWorldProgressSaveInProgress
     || bPersistentSaveWritesBlocked || bMerchantSaleInProgress || bEquipmentCraftInProgress
     || bEquipBestInProgress || bTalentAllocationInProgress) return false;
 if (!HasAuthority() || !GetWorld() || IsActorBeingDestroyed() || !bWorldProgressInitialized
     || bWorldProgressLoadInProgress || bPersistentSaveWritesBlocked) return false;
 if (!FMath::IsFinite(Health) || Health <= 0.f || !FMath::IsFinite(MaxHealth)
     || MaxHealth < Health || !FMath::IsFinite(Mana) || !FMath::IsFinite(MaxMana)
     || MaxMana < 0.f || Mana < 0.f || Mana > MaxMana || Level < 1 || Level > 100
     || Experience < 0 || Experience > 1000000 || ExperienceToNextLevel <= 0
     || !FMath::IsFinite(SpellPowerMultiplier)) return false;
 if (ExperienceToNextLevel != 100 + (Level - 1) * 55 || Salvage < 0 || Salvage > 100000000) return false;
 if (!IsValid(Resident) || Resident->GetWorld() != GetWorld() || Resident->IsActorBeingDestroyed()) return false;
 if (!IsValid(Resident) || Resident->bAmbientVisitor || !Resident->CanHeroInteract(this)
     || GetFactionReputation(Resident->FactionId) <= -50
     || !IsNamedMoonfallResident(Resident->ResidentId)
     || GetResidentQuestState(Resident->ResidentId) != 1) return false;
 const int32 Cost = Resident->GetContractSalvageCost();
 if (Cost < 1 || Cost > 30 || Salvage < Cost) return false;
 const FName Id = Resident->ResidentId;
 const FName Faction = Resident->FactionId;
 // One stable decision per authored contract, independent of spawn instance.
 const FName DecisionId(*FString::Printf(TEXT("Contract.%s"),*Id.ToString()));
 if(ResolvedMoralityChoices.Contains(DecisionId)||ResolvedMoralityChoices.Num()>=1024)return false;
 if (!IsMoonfallFaction(Faction)) return false;
 // Commit XP, level progression, contract, bond and reputation in one save.
 // No Blueprint health notification until persistence succeeds.
 const auto Reward = MoonfallQuestXP::Preview(Cost, Level, Experience, ExperienceToNextLevel);
 const int32 PreviousLevel = Level, PreviousXP = Experience, PreviousNextXP = ExperienceToNextLevel;
 const float PreviousMaxHealth = MaxHealth, PreviousHealth = Health, PreviousMana = Mana;
 const float PreviousSpellPower = SpellPowerMultiplier;
 const int32 PreviousSalvage = Salvage;
 const int32 PreviousAlignment=MoralityAlignment;
 const int64 PreviousWallet=WalletCopper;
 if(!MoonfallMoney::Valid(PreviousWallet))return false;
 const int64 Coins=MoonfallMoney::ContractCredit(Cost,Level,PreviousWallet);
 // Preserve exact map presence on a failed save, including explicit zero entries.
 const int32* StoredBond=ResidentBonds.Find(Id);
 const int32* StoredRep=FactionReputation.Find(Faction);
 const bool bHadBond=StoredBond!=nullptr,bHadRep=StoredRep!=nullptr;
 const int32 PreviousBond=bHadBond?*StoredBond:0;
 const int32 PreviousRep=bHadRep?*StoredRep:0;
 if(PreviousBond<-100||PreviousBond>100||PreviousRep<-100||PreviousRep>100)return false;
 Salvage -= Cost;
 WalletCopper=PreviousWallet+Coins;
 ResidentQuestStates.Add(Id, 2);
 ResolvedMoralityChoices.Add(DecisionId,static_cast<int32>(MoonfallWorldPolicy::MoralityChoice::HelpResident));
 MoralityAlignment=MoonfallWorldPolicy::AlignmentAfterChoice(PreviousAlignment,MoonfallWorldPolicy::MoralityChoice::HelpResident,true,false);
 ResidentBonds.Add(Id, FMath::Clamp(PreviousBond + 6, -100, 100));
 FactionReputation.Add(Faction, FMath::Clamp(PreviousRep + 3, -100, 100));
 if (Reward.RewardXP > 0) {
  Experience = Reward.RemainingXP;
  Level = Reward.FinalLevel;
  // Match AwardExperience, including its nonzero threshold at max level.
  ExperienceToNextLevel = Level >= 100 ? 100 + (Level - 1) * 55 : Reward.NextLevelXP;
  if (Reward.LevelsGained > 0) {
   MaxHealth += MoonfallAttributes::LevelHealthGain(Reward.LevelsGained);
   Health = FMath::Min(MaxHealth, Health + 12.f * Reward.LevelsGained);
   Mana = FMath::Min(MaxMana, Mana + 10.f * Reward.LevelsGained);
   SpellPowerMultiplier = MoonfallAttributes::LevelSpellPowerMultiplier(Level);
  }
 }
 if (!SaveWorldProgress()) {
  Level = PreviousLevel; Experience = PreviousXP; ExperienceToNextLevel = PreviousNextXP;
  MaxHealth = PreviousMaxHealth; Health = PreviousHealth; Mana = PreviousMana;
  SpellPowerMultiplier = PreviousSpellPower;
  Salvage = PreviousSalvage;
  WalletCopper=PreviousWallet;
  ResidentQuestStates.Add(Id, 1);
  MoralityAlignment=PreviousAlignment;
  ResolvedMoralityChoices.Remove(DecisionId);
  if (!bHadBond) ResidentBonds.Remove(Id);
  else ResidentBonds.Add(Id, PreviousBond);
  if (!bHadRep) FactionReputation.Remove(Faction);
  else FactionReputation.Add(Faction, PreviousRep);
  return false;
 }
 if (Reward.LevelsGained > 0) OnHealthChanged(Health, MaxHealth);
 return true;
}
