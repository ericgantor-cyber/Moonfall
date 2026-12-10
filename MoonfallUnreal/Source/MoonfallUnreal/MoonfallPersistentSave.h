#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MoonfallPersistentSave.generated.h"

USTRUCT()
struct FMoonfallWorldLootRecord {
 GENERATED_BODY()
 UPROPERTY() FGuid DropId;
 UPROPERTY() int32 ItemCode = 0;
 UPROPERTY() FVector Location = FVector::ZeroVector;
 UPROPERTY() FName LevelId = NAME_None;
};
// One persistent character, not a disposable match/run. Version before changing layout.
USTRUCT()
struct FMoonfallCompanionGearRecord {
 GENERATED_BODY()
 UPROPERTY() int32 Weapon=0;
 UPROPERTY() int32 Armor=0;
 UPROPERTY() int32 Accessory=0;
 int32 Get(int32 Slot) const {return Slot==0?Weapon:Slot==1?Armor:Slot==2?Accessory:0;}
 void Set(int32 Slot,int32 Code){if(Slot==0)Weapon=Code;else if(Slot==1)Armor=Code;else if(Slot==2)Accessory=Code;}
};
USTRUCT()
struct FMoonfallCompanionPartyRecord {
 GENERATED_BODY()
 UPROPERTY() FName ResidentId=NAME_None;
 UPROPERTY() int32 Stance=2;
 UPROPERTY() float Health=100.f;
 // Global cooldown remains even when the follower is dismissed.
 UPROPERTY() int64 AbilityReadyUtc=0;
};
USTRUCT()
struct FMoonfallBuybackEntry {
 GENERATED_BODY()
 UPROPERTY() int32 Code=0;
 UPROPERTY() int64 Price=0;
 // Missing in early tagged records defaults to the original sale formula.
 UPROPERTY() int32 PriceVersion=1;
};
USTRUCT()
struct FMoonfallBuybackRecord {
 GENERATED_BODY()
 UPROPERTY() TArray<FMoonfallBuybackEntry> Entries;
};
UCLASS()
class MOONFALLUNREAL_API UMoonfallPersistentSave : public USaveGame {
 GENERATED_BODY()
public:
 // V13: persistent classless talent ranks. Older V1-V12 saves load with zero ranks.
 // V14: companion profiles keyed by stable resident ID; old saves default to none.
 // V15 adds companion equipment owned separately from the hero's bag.
 // V16 restores the recruited follower by stable resident ID, never by actor pointer.
 // V17 stores all nine equipment IDs with legacy mirrors for slots 0–2.
 UPROPERTY() int32 Version = 17;
 // Optional tagged journey envelope; version zero means absent legacy data.
 UPROPERTY() int32 JourneyRewardVersion=0;
 UPROPERTY() TArray<int64> JourneyRewardWords;
 // Optional six-region champion history and delivered rewards. Older saves default to zero.
 UPROPERTY() int32 LunarChampionWonMask=0;
 UPROPERTY() int32 LunarChampionPaidMask=0;
 UPROPERTY() int32 LunarSanctuarySealMask=0;
 // Optional clock record; absent legacy checkpoints start at noon.
 UPROPERTY() double CelestialClockSeconds = -1.0;
 // Optional campaign-only civic ledger; legacy checkpoints have no record.
 UPROPERTY() int32 CivicGrowthVersion=0;
 UPROPERTY() TArray<int32> CivicGrowthRecords;
 UPROPERTY() TArray<int32> CivicFamilyHomes;
 UPROPERTY() TArray<int32> CivicFamilyChildren;
 UPROPERTY() TArray<int32> CivicFamilyLineages;
 UPROPERTY() TArray<int32> CivicFamilyProperty;
 UPROPERTY() int64 CivicGrowthSavedUtc=0;
 // Optional independent mastery record; absent in existing V17 checkpoints.
 UPROPERTY() int32 SkillMasteryVersion = 0;
 UPROPERTY() TArray<int32> SkillMasteryXP;
 // Optional tagged preview extension; absent older checkpoints start at zero.
 UPROPERTY() TArray<int32> ElementalMasteryXP;
 // Campaign-specific tagged record, independent of preview saves.
 UPROPERTY() int32 CampaignElementalMasteryVersion=0;
 UPROPERTY() TArray<int32> CampaignElementalMasteryXP;
 // Optional campaign-only discovery bitset; old tagged checkpoints default to empty.
 UPROPERTY() int32 SageDiscoveryBits=0;
 // Optional campaign-only historical encounter bits; legacy saves are empty.
 UPROPERTY() int64 SageEncounterBits=0;
 // Optional tagged historical victories; old saves have no divine defeats.
 UPROPERTY() int32 DivineDefeatHistory=0;
 // Six packed family trust/standing records, absent in older saves.
 UPROPERTY() TArray<int32> DivineFamilyRecords;
 // Optional six-pair oath, grudge and event history; older saves have none.
 UPROPERTY() TArray<int32> DivineFamilyMemories;
 // Optional discovery mask for the four sealed chronicle accounts.
 UPROPERTY() int32 DivineTestimonyMask=0;
 // Optional packed next pair, round and acknowledged defeat history.
 UPROPERTY() int32 DivineCouncilCursor=0;
 // Optional tagged variants; zero restores the original spell school unchanged.
 UPROPERTY() int32 LeftSageTechnique=0;
 UPROPERTY() int32 RightSageTechnique=0;
 UPROPERTY() TArray<int64> SkillMasteryOrbWords;
 UPROPERTY() FMoonfallCompanionPartyRecord CompanionParty;
 UPROPERTY() TMap<FName,FMoonfallCompanionGearRecord> CompanionGear;
 UPROPERTY() TMap<FName,int32> CompanionProfiles;
 // Exactly 141 ranks; validated against level, budgets and prerequisites before load.
 UPROPERTY() TArray<int32> TalentRanks;
 // 6 zones x 8 columns x 7 rows, one safe 56-bit mask per zone.
 UPROPERTY() TArray<int64> ExploredZoneFogMasks;
 // V11 stores uncollected enemy loot in the same world-save transaction.
 UPROPERTY() TArray<FMoonfallWorldLootRecord> PendingWorldLoot;
 // One permanent defeat bit per dungeon; older saves default to no victories.
 UPROPERTY() int32 DefeatedDungeonBossMask = 0;
 // 30 dungeons * 14 rooms. 0: ungenerated, positive: pending, -1: collected.
 UPROPERTY() TArray<int32> DungeonTreasureStates;
 UPROPERTY() int32 DiscoveredDungeonMask = 0;
 UPROPERTY() TMap<FName, int32> ResidentQuestStates;
 UPROPERTY() TMap<FName, int32> ResidentBonds;
 // Optional tagged field: explicit player-saved NPC topic codes or packed topic sets, no speech or audio.
 UPROPERTY() TMap<FName,int32> ResidentVoiceSavedTopics;
 // Additive tagged property: legacy saves default to neutral.
 UPROPERTY() int32 MoralityAlignment=0;
 // Additive tagged field: zero means no historically recorded ending.
 UPROPERTY() int32 RecordedChronicleEnding=0;
 // Tagged additive provincial levy ledger; legacy saves initialize to zero.
 UPROPERTY() TArray<int64> RegionalTreasuryCopper={0,0,0,0,0,0};
 UPROPERTY() TArray<int32> RegionalDevelopmentRanks={0,0,0,0,0,0};
 UPROPERTY() int32 RegionalTreatyMask=0;
 UPROPERTY() int32 RegionalEscortRewardMask=0;
 // Stable authored decision ID -> resolved outcome code. Missing legacy field is empty.
 UPROPERTY() TMap<FName,int32> ResolvedMoralityChoices;
 UPROPERTY() TMap<FName, int32> FactionReputation;
 // UTC expiration retains cooldown across quit/relaunch; no wall-clock-dependent buff duration.
 UPROPERTY() int64 RacePowerReadyUtc = 0;
 // Additive tagged field; older saves default to no ascension cooldown.
 UPROPERTY() int64 AscensionReadyUtc=0;
 UPROPERTY() int32 RaceId = 0;
 UPROPERTY() bool bRaceChosen = false;
 // Additive tagged fields: older saves retain the original physique.
 UPROPERTY() float PlayerMuscle=0.f;
 UPROPERTY() float PlayerConditioning=0.f;
 // A false marker migrates the initial whole-body muscle value, not a new character.
 UPROPERTY() bool bPlayerRegionalPhysique=false;
 UPROPERTY() float PlayerUpperBody=0.f;
 UPROPERTY() float PlayerCore=0.f;
 UPROPERTY() float PlayerLegs=0.f;
 // Optional tagged identity fields. Legacy saves have no custom identity.
 UPROPERTY() FString CustomPlayerGivenName;
 UPROPERTY() FString CustomPlayerSurname;
 UPROPERTY() int32 CustomPlayerBackground=0;
 // Versioned creator draft, independent of earned physique and gameplay stats.
 UPROPERTY() TArray<int32> CustomAppearanceDraft;
 // Committed cosmetic face/proportions, separate from editable draft.
 UPROPERTY() TArray<int32> CustomCommittedShape;
 UPROPERTY() TArray<int32> CustomCommittedColors;
 UPROPERTY() TArray<int32> CustomPhysiqueBaseline;
 UPROPERTY() TArray<int32> CustomHairChoices;
 UPROPERTY() TArray<int32> CustomMarkings;
 // For V7 this location changes on shrine discovery, not during autosave.
 // V1-V6 retain their last saved location as a legacy checkpoint.
 UPROPERTY() FVector CheckpointLocation = FVector::ZeroVector;
 UPROPERTY() FName ActiveShrineId = NAME_None;
 UPROPERTY() TArray<FName> DiscoveredShrineIds;
 UPROPERTY() int32 Level = 1;
 UPROPERTY() int32 Experience = 0;
 UPROPERTY() int32 Salvage = 0;
 // Additive, tagged economy field; missing in older saves defaults to zero.
 UPROPERTY() int64 WalletCopper = 0;
 // Shared faction specialty cooldowns; old tagged saves default to ready.
 UPROPERTY() TArray<int64> MerchantRestockUtc={0,0,0,0};
 UPROPERTY() TMap<FName,FMoonfallBuybackRecord> MerchantBuybackRecords;
 UPROPERTY() float MaxHealth = 100.f;
 UPROPERTY() TArray<int32> InventoryItemCodes;
 UPROPERTY() int32 BagCapacity=100;
 UPROPERTY() TArray<int32> VaultItemCodes;
 // Optional tagged identity extension. Version zero is a legacy save.
 UPROPERTY() int32 InventoryIdentityVersion=0;
 UPROPERTY() int64 NextInventoryInstanceId=1;
 UPROPERTY() TArray<int64> BagInstanceIds;
 UPROPERTY() TArray<int64> VaultInstanceIds;
 // Sparse exact fixed-slot bindings; zero keeps legacy code-only resolution.
 UPROPERTY() TArray<int64> WornRuneInstanceIds;
 // Tagged sparse rune ledger. Zero denotes a legacy checkpoint.
 UPROPERTY() int32 RuneLedgerVersion=0;
 UPROPERTY() TArray<int64> RuneLedgerWords;
 UPROPERTY() int32 JewelcraftingCompleted=0;
 UPROPERTY() int32 EquippedWeaponCode = 0;
 UPROPERTY() int32 EquippedArmorCode = 0;
 UPROPERTY() int32 EquippedAccessoryCode = 0;
 UPROPERTY() TArray<int32> EquippedSlotCodes = {0,0,0,0,0,0,0,0,0};
 UPROPERTY() int32 LeftSpell = 0;
 UPROPERTY() int32 RightSpell = 1;
};
