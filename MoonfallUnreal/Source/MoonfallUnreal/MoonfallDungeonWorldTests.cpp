// These tests run inside a real UE5.4 Editor build, not GitHub source CI.
// Command: UnrealEditor-Cmd.exe MoonfallUnreal.uproject -unattended -NullRHI
//          -ExecCmds="Automation RunTests Moonfall.Dungeons; Quit" -log
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallDungeonLayout.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallPersistentSave.h"
#include "MoonfallRuneSockets.h"
#include "MoonfallMasterySave.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallMoney.h"
#include "MoonfallGearAdvisorPolicy.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallDungeonPlacementTest,
  "Moonfall.Dungeons.All30EntranceLocations",
  EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallDungeonPlacementTest::RunTest(const FString& Parameters)
{
 const AMoonfallUnrealGameMode* Mode = GetDefault<AMoonfallUnrealGameMode>();
 if (!TestNotNull(TEXT("Dungeon game mode default"), Mode)) return false;
 TArray<FVector> Locations;
 for (int32 Zone = 0; Zone < 6; ++Zone) {
  for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon) {
   FTransform Transform;
   if (!TestTrue(TEXT("Valid dungeon must have entrance transform"),
     Mode->GetDungeonEntranceTransform(Zone, Dungeon, Transform))) continue;
   const FVector Position = Transform.GetLocation();
   const int32 Slot = Zone * 5 + Dungeon;
   const float ExpectedX = (static_cast<float>(Slot) - 14.5f) * 1350.f;
   TestTrue(TEXT("Dungeon X follows continuous public road"),
     FMath::IsNearlyEqual(Position.X, ExpectedX, 0.1f));
   TestTrue(TEXT("Dungeon entry shares road Y and world height"),
     FMath::IsNearlyEqual(Position.Y, -3100.f, 0.1f)
       && FMath::IsNearlyZero(Position.Z, 0.1f));
   TestTrue(TEXT("Dungeon orientation faces south"),
     Transform.GetRotation().Equals(FRotator(0.f, -90.f, 0.f).Quaternion(), 0.0001f));
   for (const FVector& Other : Locations)
    TestTrue(TEXT("Adjacent dungeon lanes never overlap"),
      FMath::Abs(Other.X - Position.X) >= 1300.f);
   Locations.Add(Position);
  }
 }
 TestEqual(TEXT("All thirty dungeon positions are distinct"), Locations.Num(), 30);
 FTransform Invalid;
 TestFalse(TEXT("Zone -1 rejected"), Mode->GetDungeonEntranceTransform(-1, 0, Invalid));
 TestFalse(TEXT("Zone 6 rejected"), Mode->GetDungeonEntranceTransform(6, 0, Invalid));
 TestFalse(TEXT("Dungeon -1 rejected"), Mode->GetDungeonEntranceTransform(0, -1, Invalid));
 TestFalse(TEXT("Dungeon 5 rejected"), Mode->GetDungeonEntranceTransform(0, 5, Invalid));
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallDungeonRoomSeedTest,
  "Moonfall.Dungeons.SeededRoomArchetypes",
  EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallDungeonRoomSeedTest::RunTest(const FString& Parameters)
{
 const AMoonfallDungeonLayout* Layout = GetDefault<AMoonfallDungeonLayout>();
 if (!TestNotNull(TEXT("Dungeon layout default"), Layout)) return false;
 TestEqual(TEXT("Entrance chamber"), Layout->GetChamberType(0), 0);
 TestEqual(TEXT("Final boss chamber"), Layout->GetChamberType(13), 6);
 TestEqual(TEXT("Negative chamber invalid"), Layout->GetChamberType(-1), INDEX_NONE);
 TestEqual(TEXT("Chamber fourteen invalid"), Layout->GetChamberType(14), INDEX_NONE);
 int32 Hazards = 0;
 for (int32 Chamber = 1; Chamber < 13; ++Chamber) {
  const int32 Kind = Layout->GetChamberType(Chamber);
  TestTrue(TEXT("All interior archetypes in valid range"), Kind >= 1 && Kind <= 5);
  TestEqual(TEXT("A fixed layout seed returns stable chamber type"),
    Kind, Layout->GetChamberType(Chamber));
  if (Kind == 5) ++Hazards;
 }
 TestEqual(TEXT("Exactly three unique hazardous chambers"), Hazards, 3);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallDungeonBossVictoryLedgerTest,
  "Moonfall.Dungeons.BossVictoryLedgerDefaults",
  EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallDungeonBossVictoryLedgerTest::RunTest(const FString& Parameters)
{
 // Native test of the current persistent schema and all 30 victory-index
 // boundaries. Combat, disk save round-trips and spawn AI need separate
 // in-world smoke verification.
 const UMoonfallPersistentSave* Save = GetDefault<UMoonfallPersistentSave>();
 const AMoonfallHeroPawn* Hero = GetDefault<AMoonfallHeroPawn>();
 if (!TestNotNull(TEXT("Persistent save default"), Save)
     || !TestNotNull(TEXT("Hero default"), Hero)) return false;
 TestEqual(TEXT("Current save schema is V17"), Save->Version, 17);
 TestEqual(TEXT("Fresh save has no boss victories"),
   Save->DefeatedDungeonBossMask, 0);
 TestEqual(TEXT("Fresh hero has no boss victories"),
   Hero->DefeatedDungeonBossMask, 0);
 for (int32 Zone = 0; Zone < 6; ++Zone) {
  TestEqual(TEXT("Fresh zone victory count is zero"),
    Hero->GetDefeatedDungeonBossCount(Zone), 0);
  for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon)
   TestFalse(TEXT("Unbeaten dungeon has no saved boss victory"),
     Hero->HasDefeatedDungeonBoss(Zone, Dungeon));
 }
 TestEqual(TEXT("Fresh campaign victory count"),
   Hero->GetTotalDefeatedDungeonBosses(), 0);
 TestEqual(TEXT("Fresh cleared-zone count"),
   Hero->GetClearedDungeonZoneCount(), 0);
 TestFalse(TEXT("Negative zone rejected"), Hero->HasDefeatedDungeonBoss(-1, 0));
 TestFalse(TEXT("Zone beyond six rejected"), Hero->HasDefeatedDungeonBoss(6, 0));
 TestFalse(TEXT("Negative dungeon rejected"), Hero->HasDefeatedDungeonBoss(0, -1));
 TestFalse(TEXT("Dungeon beyond five rejected"), Hero->HasDefeatedDungeonBoss(0, 5));
 TestEqual(TEXT("Invalid zone cannot yield victories"),
   Hero->GetDefeatedDungeonBossCount(6), 0);
 return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallDungeonBossSaveRoundTripTest,
  "Moonfall.Dungeons.BossVictorySaveRoundTrip",
  EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallDungeonBossSaveRoundTripTest::RunTest(const FString& Parameters)
{
 // Serialize to memory only. Never touch the player's on-disk world slot.
 UMoonfallPersistentSave* Original = Cast<UMoonfallPersistentSave>(
   UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if (!TestNotNull(TEXT("Create current save object"), Original)) return false;
 constexpr uint32 FirstDungeon = 1u;
 constexpr uint32 LastDungeon = 1u << 29;
 constexpr uint32 MidDungeon = 1u << 14;
 Original->DiscoveredDungeonMask = static_cast<int32>(
   FirstDungeon | MidDungeon | LastDungeon);
 Original->DefeatedDungeonBossMask = static_cast<int32>(
   FirstDungeon | LastDungeon);
 Original->EquippedWeaponCode = 101005;
 Original->EquippedArmorCode = 111005;
 Original->EquippedAccessoryCode = 121005;
 Original->InventoryItemCodes = {101005,111005,121005};
 Original->EquippedSlotCodes = {101005,111005,121005,0,0,0,0,0,0};
 Original->Salvage = 4321;
 Original->Level = 17;
 TArray<uint8> Bytes;
 if (!TestTrue(TEXT("Serialize boss ledger in memory"),
       UGameplayStatics::SaveGameToMemory(Original, Bytes))) return false;
 if (!TestTrue(TEXT("Serialized bytes are present"), Bytes.Num() > 0))
  return false;
 UMoonfallPersistentSave* Restored = Cast<UMoonfallPersistentSave>(
   UGameplayStatics::LoadGameFromMemory(Bytes));
 if (!TestNotNull(TEXT("Restore current save from bytes"), Restored)) return false;
 TestEqual(TEXT("Current save format survives"), Restored->Version, 17);
 TestTrue(TEXT("Nine equipment slot IDs survive memory serialization"), Restored->EquippedSlotCodes == Original->EquippedSlotCodes);
 TestEqual(TEXT("Legacy weapon mirror survives"), Restored->EquippedWeaponCode, Original->EquippedWeaponCode);
 TestEqual(TEXT("Discovered first, middle and final dungeons survive"),
   Restored->DiscoveredDungeonMask, Original->DiscoveredDungeonMask);
 TestEqual(TEXT("First and 30th dungeon victories survive"),
   Restored->DefeatedDungeonBossMask, Original->DefeatedDungeonBossMask);
 TestTrue(TEXT("Final victory uses bit 29"),
   (static_cast<uint32>(Restored->DefeatedDungeonBossMask) & LastDungeon) != 0u);
 TestFalse(TEXT("Undefeated middle dungeon stays unbeaten"),
   (static_cast<uint32>(Restored->DefeatedDungeonBossMask) & MidDungeon) != 0u);
 TestEqual(TEXT("Reward balance survives"), Restored->Salvage, 4321);
 TestEqual(TEXT("Character level survives"), Restored->Level, 17);

 // Check every dungeon ledger position separately. One-hot round trips
 // detect dropped bits and accidental cross-zone victories, not just endpoints.
 for (int32 Slot = 0; Slot < 30; ++Slot) {
  const uint32 VictoryBit = 1u << Slot;
  Original->DiscoveredDungeonMask = static_cast<int32>(VictoryBit);
  Original->DefeatedDungeonBossMask = static_cast<int32>(VictoryBit);
  Bytes.Reset();
  const FString Label = FString::Printf(TEXT("Dungeon boss slot %d"), Slot);
  if (!TestTrue(*(Label + TEXT(" saves to memory")),
        UGameplayStatics::SaveGameToMemory(Original, Bytes))) return false;
  UMoonfallPersistentSave* OneVictory = Cast<UMoonfallPersistentSave>(
    UGameplayStatics::LoadGameFromMemory(Bytes));
  if (!TestNotNull(*FString::Printf(TEXT("%s restores"), *Label), OneVictory))
   return false;
  TestEqual(*(Label + TEXT(" discovery remains isolated")),
    OneVictory->DiscoveredDungeonMask, static_cast<int32>(VictoryBit));
  TestEqual(*(Label + TEXT(" victory remains isolated")),
    OneVictory->DefeatedDungeonBossMask, static_cast<int32>(VictoryBit));
 }

 // Sparse, alternating and fully cleared campaigns catch errors which
 // one-hot tests cannot detect when several bits are set simultaneously.
 const uint32 AllDungeons = (1u << 30) - 1u;
 const uint32 Scenarios[] = {0u, 0x15555555u, 0x2AAAAAAAu, AllDungeons};
 for (const uint32 VictoryMask : Scenarios) {
  Original->DiscoveredDungeonMask = static_cast<int32>(AllDungeons);
  Original->DefeatedDungeonBossMask = static_cast<int32>(VictoryMask);
  Bytes.Reset();
  const FString Label = FString::Printf(TEXT("Victory pattern 0x%08x"), VictoryMask);
  if (!TestTrue(*(Label + TEXT(" serializes")),
        UGameplayStatics::SaveGameToMemory(Original, Bytes))) return false;
  UMoonfallPersistentSave* Pattern = Cast<UMoonfallPersistentSave>(
    UGameplayStatics::LoadGameFromMemory(Bytes));
  if (!TestNotNull(*(Label + TEXT(" restores")), Pattern)) return false;
  TestEqual(*(Label + TEXT(" keeps all discovered entrances")),
    Pattern->DiscoveredDungeonMask, static_cast<int32>(AllDungeons));
  TestEqual(*(Label + TEXT(" keeps exact victories")),
    Pattern->DefeatedDungeonBossMask, static_cast<int32>(VictoryMask));
 }

 // Emulate serialized V9 data and check it retains existing progress with
 // zero new boss victories. This does not substitute for loading a genuine
 // historical on-disk V9 fixture through LoadWorldProgress.
 Original->Version = 9;
 Original->DiscoveredDungeonMask = static_cast<int32>(FirstDungeon | MidDungeon);
 Original->DefeatedDungeonBossMask = 0;
 Original->Salvage = 9876;
 Original->Level = 23;
 Bytes.Reset();
 if (!TestTrue(TEXT("V9-compatible save serializes"),
       UGameplayStatics::SaveGameToMemory(Original, Bytes))) return false;
 UMoonfallPersistentSave* Legacy = Cast<UMoonfallPersistentSave>(
   UGameplayStatics::LoadGameFromMemory(Bytes));
 if (!TestNotNull(TEXT("V9-compatible save restores"), Legacy)) return false;
 TestEqual(TEXT("Legacy version remains V9 before game migration"), Legacy->Version, 9);
 TestEqual(TEXT("Legacy discovered entrances retained"),
   Legacy->DiscoveredDungeonMask, static_cast<int32>(FirstDungeon | MidDungeon));
 TestEqual(TEXT("Legacy has no invented boss victories"),
   Legacy->DefeatedDungeonBossMask, 0);
 TestEqual(TEXT("Legacy currency retained"), Legacy->Salvage, 9876);
 TestEqual(TEXT("Legacy level retained"), Legacy->Level, 23);
 return !HasAnyErrors();
}


// Real native in-memory serialization, with no access to user save slots.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallShieldSaveMigrationTest,
 "Moonfall.Equipment.ShieldSaveMigration",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallShieldSaveMigrationTest::RunTest(const FString& Parameters)
{
 namespace L=MoonfallEquipmentLayout;
 constexpr int32 Offhand=static_cast<int32>(L::EFullSlot::OffHand);
 const int32 Sword=L::EncodeFullItem(0,0,1,5);
 const int32 Shield=L::EncodeFullItem(Offhand,0,2,10);
 const int32 Legacy[]={Sword,0,0};
 UMoonfallPersistentSave* Save=Cast<UMoonfallPersistentSave>(
    UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if(!TestNotNull(TEXT("Create shield migration fixture"),Save))return false;
 Save->EquippedWeaponCode=Sword;
 Save->EquippedArmorCode=0;
 Save->EquippedAccessoryCode=0;
 L::FFullLoadout Result{};
 for(int32 Version=17;Version<=19;++Version){
  Save->Version=Version;
  const int32 Count=Version==17?L::SlotCount:Version==18?L::SixteenSlotCount:L::FullSlotCount;
  Save->EquippedSlotCodes.Init(0,Count);
  Save->EquippedSlotCodes[0]=Sword;
  Save->InventoryItemCodes={Sword};
  if(Version>=18){
   Save->EquippedSlotCodes[Offhand]=Shield;
   Save->InventoryItemCodes.Add(Shield);
  }
  TArray<uint8> Bytes;
  if(!TestTrue(TEXT("Serialize shield fixture"),UGameplayStatics::SaveGameToMemory(Save,Bytes)))return false;
  auto* Loaded=Cast<UMoonfallPersistentSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(!TestNotNull(TEXT("Restore shield fixture"),Loaded))return false;
  TestEqual(TEXT("Schema preserved"),Loaded->Version,Version);
  TestTrue(TEXT("Exact inventory preserved"),Loaded->InventoryItemCodes==Save->InventoryItemCodes);
  TestTrue(TEXT("Exact slot record preserved"),Loaded->EquippedSlotCodes==Save->EquippedSlotCodes);
  const int32 Mirrors[]={Loaded->EquippedWeaponCode,Loaded->EquippedArmorCode,Loaded->EquippedAccessoryCode};
  if(!TestTrue(TEXT("Restore validated loadout"),L::TryRestoreFlexibleFullLoadout(Mirrors,3,
      Loaded->EquippedSlotCodes.GetData(),Loaded->EquippedSlotCodes.Num(),Loaded->Version,Loaded->InventoryItemCodes,Result)))return false;
  TestEqual(TEXT("Shield preserved or zero-filled"),Result[Offhand],Version>=18?Shield:0);
  TestEqual(TEXT("Main hand preserved"),Result[0],Sword);
  if(Version>=18){
   const auto Before=Result;
   TArray<int32> Missing{Sword};
   TestFalse(TEXT("Missing shield ownership rejects migration"),L::TryRestoreFlexibleFullLoadout(Legacy,3,
      Loaded->EquippedSlotCodes.GetData(),Count,Version,Missing,Result));
   TestTrue(TEXT("Failed migration leaves output unchanged"),Result==Before);
  }
 }
 TestFalse(TEXT("V17 schema cannot carry offhand"),L::ValidSavedInventoryItem(Shield,17,L::FullSlotCount));
 TestFalse(TEXT("Production nine-slot layout cannot carry offhand"),L::ValidSavedInventoryItem(Shield,19,L::SlotCount));
 TestTrue(TEXT("V19 preview can carry offhand"),L::ValidSavedInventoryItem(Shield,19,L::FullSlotCount));
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallEquipmentSaveRoundTripTest,
  "Moonfall.Dungeons.EquipmentSaveRoundTrip",
  EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallEquipmentSaveRoundTripTest::RunTest(const FString& Parameters)
{
 // Exercise the complete V17 serialized layout, not live equipping. No disk
 // slot is read or written; the fifteen inactive gameplay slots remain disabled.
 UMoonfallPersistentSave* Original = Cast<UMoonfallPersistentSave>(
   UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if (!TestNotNull(TEXT("Create equipment save"), Original)) return false;
 TestEqual(TEXT("Fresh equipment save has nine slots"), Original->EquippedSlotCodes.Num(), 9);
 TestEqual(TEXT("Fresh merchant stock has four faction groups"),Original->MerchantRestockUtc.Num(),4);
 for(const int64 Deadline:Original->MerchantRestockUtc)TestEqual(TEXT("Fresh specialty is ready"),Deadline,int64(0));
 TestEqual(TEXT("Default bag capacity"),Original->BagCapacity,100);
 TestEqual(TEXT("Legacy identity version"),Original->InventoryIdentityVersion,0);
 TestEqual(TEXT("Legacy rune ledger version"),Original->RuneLedgerVersion,0);
 TestTrue(TEXT("Legacy rune state empty"),Original->RuneLedgerWords.IsEmpty()&&Original->JewelcraftingCompleted==0);
 TestEqual(TEXT("Legacy next identity"),Original->NextInventoryInstanceId,int64(1));
 TestTrue(TEXT("Legacy identity arrays empty"),Original->BagInstanceIds.IsEmpty()&&Original->VaultInstanceIds.IsEmpty());
 Original->BagCapacity=350;
 Original->WalletCopper=123456;
 Original->MerchantRestockUtc={0,1800000000LL,1800001800LL,0};
 TestEqual(TEXT("Fresh buyback history is empty"),Original->MerchantBuybackRecords.Num(),0);
 FMoonfallBuybackEntry Sold;Sold.Code=1;Sold.Price=40;
 Original->MerchantBuybackRecords.FindOrAdd(FName(TEXT("Anvilkeeper"))).Entries.Add(Sold);
 for (const int32 Code : Original->EquippedSlotCodes)
  TestEqual(TEXT("Fresh equipment slot is empty"), Code, 0);
 const TArray<int32> AllCodes = {101005,111006,121007,131008,141009,151010,161011,171012,181013};
 auto RoundTrip = [this, Original](const TArray<int32>& Codes, int32 Version, bool bValidateMigration=false) -> bool {
  Original->Version = Version;
  Original->EquippedSlotCodes = Codes;
  Original->InventoryIdentityVersion=1;
  Original->BagInstanceIds.Reset();Original->VaultInstanceIds.Reset();
  int64 NextId=4294967296LL;
  for(int32 I=0;I<Original->InventoryItemCodes.Num();++I)Original->BagInstanceIds.Add(NextId++);
  for(int32 I=0;I<Original->VaultItemCodes.Num();++I)Original->VaultInstanceIds.Add(NextId++);
  Original->NextInventoryInstanceId=NextId;
  Original->WornRuneInstanceIds.Init(0,Codes.Num());
  for(int32 Slot=0;Slot<Codes.Num();++Slot){
   if(Codes[Slot]<=0||!(Slot==0||Slot==1||Slot==3||Slot==4||Slot==5||Slot==6||Slot==7||Slot==10||Slot==11||Slot==12))continue;
   const int32 I=Original->InventoryItemCodes.Find(Codes[Slot]);
   if(Original->BagInstanceIds.IsValidIndex(I))Original->WornRuneInstanceIds[Slot]=Original->BagInstanceIds[I];
  }
  MoonfallRuneSockets::Ledger Runes;
  Runes.NextId=static_cast<uint64_t>(NextId);
  Runes.Bag.Grant(MoonfallRuneSockets::Rune::GreaterMight);
  std::vector<uint64_t> Words;
  if(!TestTrue(TEXT("Encode rune ledger"),MoonfallRuneSockets::EncodeLedger(Runes,Words)))return false;
  Original->RuneLedgerVersion=1;
  Original->JewelcraftingCompleted=17;
  Original->RuneLedgerWords.Reset();
  for(auto Word:Words)Original->RuneLedgerWords.Add(static_cast<int64>(Word));
  TArray<uint8> Bytes;
  if (!TestTrue(TEXT("Serialize equipment record to memory"),
        UGameplayStatics::SaveGameToMemory(Original, Bytes))) return false;
  UMoonfallPersistentSave* Restored = Cast<UMoonfallPersistentSave>(
    UGameplayStatics::LoadGameFromMemory(Bytes));
  if (!TestNotNull(TEXT("Deserialize equipment record from memory"), Restored)) return false;
  TestEqual(TEXT("Schema version preserved"), Restored->Version, Version);
  TestEqual(TEXT("Identity extension version preserved"),Restored->InventoryIdentityVersion,1);
  TestEqual(TEXT("Rune extension version preserved"),Restored->RuneLedgerVersion,1);
  TestEqual(TEXT("Jewelcrafting progress preserved"),Restored->JewelcraftingCompleted,17);
  TestTrue(TEXT("Rune words preserved"),Restored->RuneLedgerWords==Original->RuneLedgerWords);
  TestEqual(TEXT("64-bit next identity preserved"),Restored->NextInventoryInstanceId,Original->NextInventoryInstanceId);
  TestTrue(TEXT("Bag identity order preserved"),Restored->BagInstanceIds==Original->BagInstanceIds);
  TestTrue(TEXT("Exact worn identities preserved"),Restored->WornRuneInstanceIds==Original->WornRuneInstanceIds);
  TestTrue(TEXT("Vault identity order preserved"),Restored->VaultInstanceIds==Original->VaultInstanceIds);
  TestEqual(TEXT("Wallet copper round trips"),Restored->WalletCopper,Original->WalletCopper);
  TestEqual(TEXT("Bag capacity round trips"),Restored->BagCapacity,Original->BagCapacity);
  TestTrue(TEXT("Faction restock timestamps round trip"),Restored->MerchantRestockUtc==Original->MerchantRestockUtc);
  const auto* Buyback=Restored->MerchantBuybackRecords.Find(FName(TEXT("Anvilkeeper")));
  if(!TestTrue(TEXT("Named merchant history round trips"),Buyback&&Buyback->Entries.Num()==1))return false;
  TestEqual(TEXT("Sold code preserved"),Buyback->Entries[0].Code,1);
  TestEqual(TEXT("Sale quote preserved"),Buyback->Entries[0].Price,int64(40));
  TestEqual(TEXT("Historical sale formula preserved"),Buyback->Entries[0].PriceVersion,1);
  TestTrue(TEXT("Exact slot record preserved without normalization"),
    Restored->EquippedSlotCodes == Codes);
  TestTrue(TEXT("Inventory ownership record preserved"),
    Restored->InventoryItemCodes == Original->InventoryItemCodes);
  TestEqual(TEXT("Weapon mirror preserved"), Restored->EquippedWeaponCode, Original->EquippedWeaponCode);
  TestEqual(TEXT("Chest mirror preserved"), Restored->EquippedArmorCode, Original->EquippedArmorCode);
  TestEqual(TEXT("Trinket mirror preserved"), Restored->EquippedAccessoryCode, Original->EquippedAccessoryCode);
  if(bValidateMigration){
   const int32 Legacy[]={Restored->EquippedWeaponCode,Restored->EquippedArmorCode,Restored->EquippedAccessoryCode};
   MoonfallEquipmentLayout::FFullLoadout Migrated{};
   if(!TestTrue(TEXT("Deserialized equipment passes migration validation"),
       MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Legacy,3,
       Restored->EquippedSlotCodes.GetData(),Restored->EquippedSlotCodes.Num(),
       Restored->Version,Restored->InventoryItemCodes,Migrated)))return false;
   for(int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot){
    const int32 Expected=Version<17?(Slot<3?Legacy[Slot]:0):
        (Codes.IsValidIndex(Slot)?Codes[Slot]:0);
    TestEqual(TEXT("Deserialized migration preserves exact slot or zero"),Migrated[Slot],Expected);
   }
  }
  return true;
 };
 Original->InventoryItemCodes = AllCodes;
 Original->EquippedWeaponCode = AllCodes[0];
 Original->EquippedArmorCode = AllCodes[1];
 Original->EquippedAccessoryCode = AllCodes[2];
 if (!RoundTrip(AllCodes, 17,true)) return false;
 // One-hot records catch a swapped slot or an omitted serialized element.
 for (int32 Slot = 0; Slot < AllCodes.Num(); ++Slot) {
  TArray<int32> Single;
  Single.Init(0, 9);
  Single[Slot] = AllCodes[Slot];
  Original->EquippedWeaponCode = Single[0];
  Original->EquippedArmorCode = Single[1];
  Original->EquippedAccessoryCode = Single[2];
  if (!RoundTrip(Single, 17,true)) return false;
 }
 // Malformed records must remain detectable by the separate gameplay loader.
 // Serialization itself must not silently pad, truncate or repair these.
 TArray<int32> Short = AllCodes;
 Short.Pop();
 if (!RoundTrip(Short, 17)) return false;
 TArray<int32> Long = AllCodes;
 Long.Add(0);
 if (!RoundTrip(Long, 17)) return false;
 // Synthetic V16 fixture: verifies serialization of the legacy mirrors only,
 // not loading a real historical save or upgrading a live character.
 Original->InventoryItemCodes = {AllCodes[0],AllCodes[1],AllCodes[2]};
 Original->EquippedWeaponCode = AllCodes[0];
 Original->EquippedArmorCode = AllCodes[1];
 Original->EquippedAccessoryCode = AllCodes[2];
 if (!RoundTrip(TArray<int32>{}, 16,true)) return false;
 // Serialize the intermediate V18 layout before exercising future V19.
 TArray<int32> Middle;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::SixteenSlotCount;++Slot)
  Middle.Add(MoonfallEquipmentLayout::EncodeFullItem(Slot,1,2,5));
 Original->InventoryItemCodes=Middle;
 Original->EquippedWeaponCode=Middle[0];
 Original->EquippedArmorCode=Middle[1];
 Original->EquippedAccessoryCode=Middle[2];
 if(!RoundTrip(Middle,18,true))return false;
 // Exercise an actual schema upgrade chain using only memory fixtures.
 // Keep all existing item IDs and leave newly introduced positions empty.
 const auto CheckUpgrade = [&](const TArray<int32>& OldSlots,int32 OldVersion)->bool {
  Original->InventoryItemCodes=OldSlots;
  Original->EquippedWeaponCode=OldSlots[0];
  Original->EquippedArmorCode=OldSlots[1];
  Original->EquippedAccessoryCode=OldSlots[2];
  if(!RoundTrip(OldSlots,OldVersion,true))return false;
  const int32 OldMirrors[]={OldSlots[0],OldSlots[1],OldSlots[2]};
  MoonfallEquipmentLayout::FFullLoadout Expanded{};
  if(!TestTrue(TEXT("Older schema migrates to expanded layout"),
    MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(OldMirrors,3,
     OldSlots.GetData(),OldSlots.Num(),OldVersion,Original->InventoryItemCodes,Expanded)))return false;
  TArray<int32> NewSlots;
  for(int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot){
   const int32 Expected=OldSlots.IsValidIndex(Slot)?OldSlots[Slot]:0;
   TestEqual(TEXT("Upgrade preserves old IDs and empty new slots"),Expanded[Slot],Expected);
   NewSlots.Add(Expanded[Slot]);
  }
  if(!TestTrue(TEXT("Migrated loadout remains fully owned in V19"),
    MoonfallEquipmentLayout::IsFullLoadoutOwned(Expanded,MoonfallEquipmentLayout::FullSlotCount,Original->InventoryItemCodes)))return false;
  if(!RoundTrip(NewSlots,19,true))return false;
  return true;
 };
 if(!CheckUpgrade(AllCodes,17)||!CheckUpgrade(Middle,18))return false;
 // Synthetic future V19 fixture: prove 24 entries and repeated ring codes
 // survive native memory serialization. The live V17 loader stays gated.
 TArray<int32> Future;
 Future.Init(0,MoonfallEquipmentLayout::FullSlotCount);
 for(int32 Slot=0;Slot<Future.Num();++Slot)
  Future[Slot]=MoonfallEquipmentLayout::EncodeFullItem(Slot,1,2,5);
 Future[23]=Future[8];
 Original->InventoryItemCodes=Future;
 Original->EquippedWeaponCode=Future[0];
 Original->EquippedArmorCode=Future[1];
 Original->EquippedAccessoryCode=Future[2];
 if (!RoundTrip(Future,19,true)) return false;
 const int32 Mirrors[] = {Future[0],Future[1],Future[2]};
 MoonfallEquipmentLayout::FFullLoadout Migrated{};
 TestTrue(TEXT("V19 accepts all 24 owned slots including duplicate rings"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   Future.GetData(),Future.Num(),19,Original->InventoryItemCodes,Migrated));
 for(int32 Slot=0;Slot<Future.Num();++Slot)
  TestEqual(TEXT("V19 migration retains exact equipment position"),Migrated[Slot],Future[Slot]);
 TArray<int32> MissingCopy=Original->InventoryItemCodes;
 MissingCopy.RemoveAt(23);
 // A strict V18 checkpoint has sixteen slots and no cross-finger aliases.
 MoonfallEquipmentLayout::FFullLoadout MiddleRestored{};
 TestTrue(TEXT("V18 migration retains sixteen strict equipment positions"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   Middle.GetData(),Middle.Num(),18,Middle,MiddleRestored));
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::FullSlotCount;++Slot)
  TestEqual(TEXT("V18 migration zero-fills new positions"),MiddleRestored[Slot],
   Middle.IsValidIndex(Slot)?Middle[Slot]:0);
 const auto BeforeRejected=Migrated;
 const int32 AlternateSlotZero=MoonfallEquipmentLayout::EncodeFullItem(0,2,2,5);
 TArray<int32> V19Inventory=Original->InventoryItemCodes;
 V19Inventory.Add(AlternateSlotZero);
 TArray<int32> V19Record=Future;
 V19Record[0]=AlternateSlotZero;
 TestFalse(TEXT("V19 rejects a valid owned slot-zero record that differs from its legacy mirror"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   V19Record.GetData(),V19Record.Num(),19,V19Inventory,Migrated));
 TestTrue(TEXT("Rejected V19 mirror mismatch leaves output unchanged"),Migrated==BeforeRejected);
 TArray<int32> V17Inventory=Original->InventoryItemCodes;
 V17Inventory.Add(AlternateSlotZero);
 TArray<int32> V17Record;
 for(int32 Slot=0;Slot<MoonfallEquipmentLayout::SlotCount;++Slot)V17Record.Add(Future[Slot]);
 V17Record[0]=AlternateSlotZero;
 TestFalse(TEXT("V17 rejects valid owned slot-zero record that differs from legacy mirror"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   V17Record.GetData(),V17Record.Num(),17,V17Inventory,Migrated));
 TestTrue(TEXT("Rejected V17 mirror mismatch leaves output unchanged"),Migrated==BeforeRejected);
 TArray<int32> V18Inventory=Middle;
 V18Inventory.Add(AlternateSlotZero);
 TArray<int32> V18Record=Middle;
 V18Record[0]=AlternateSlotZero;
 TestFalse(TEXT("V18 rejects valid owned slot-zero record that differs from legacy mirror"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   V18Record.GetData(),V18Record.Num(),18,V18Inventory,Migrated));
 TestTrue(TEXT("Rejected V18 mirror mismatch leaves output unchanged"),Migrated==BeforeRejected);
 TestFalse(TEXT("V17 rejects truncated nine-slot records"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   Future.GetData(),MoonfallEquipmentLayout::SlotCount-1,17,Original->InventoryItemCodes,Migrated));
 TestTrue(TEXT("Rejected V17 truncation leaves output unchanged"),Migrated==BeforeRejected);
 TestFalse(TEXT("V18 rejects truncated sixteen-slot records"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   Middle.GetData(),Middle.Num()-1,18,Original->InventoryItemCodes,Migrated));
 TestTrue(TEXT("Rejected V18 truncation leaves output unchanged"),Migrated==BeforeRejected);
 TestFalse(TEXT("Unsupported V20 equipment schema is rejected"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   Future.GetData(),Future.Num(),20,Original->InventoryItemCodes,Migrated));
 TestTrue(TEXT("Rejected V20 schema leaves output unchanged"),Migrated==BeforeRejected);
 TArray<int32> WrongV18Slot=Middle;
 // Swap two non-ring positions, preserving all physical ownership counts.
 Swap(WrongV18Slot[9],WrongV18Slot[10]);
 TestFalse(TEXT("V18 rejects an item encoded for a different slot"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   WrongV18Slot.GetData(),WrongV18Slot.Num(),18,Middle,Migrated));
 TestTrue(TEXT("Rejected V18 slot mismatch leaves output unchanged"),Migrated==BeforeRejected);
 TArray<int32> WrongV19Slot=Future;
 Swap(WrongV19Slot[9],WrongV19Slot[10]);
 TestFalse(TEXT("V19 rejects an item encoded for a different slot"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   WrongV19Slot.GetData(),WrongV19Slot.Num(),19,Original->InventoryItemCodes,Migrated));
 TestTrue(TEXT("Rejected V19 slot mismatch leaves output unchanged"),Migrated==BeforeRejected);
 TestFalse(TEXT("V19 rejects a missing physical ring copy"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   Future.GetData(),Future.Num(),19,MissingCopy,Migrated));
 TestTrue(TEXT("Rejected migration leaves output unchanged"),Migrated==BeforeRejected);
 TestFalse(TEXT("V19 rejects truncated slot records"),
  MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(Mirrors,3,
   Future.GetData(),Future.Num()-1,19,Original->InventoryItemCodes,Migrated));
 TestTrue(TEXT("Rejected V19 truncation leaves output unchanged"),Migrated==BeforeRejected);
 // Also exercise rejection AFTER the real Unreal serializer has reconstructed
 // the malformed record. A memory-only fixture cannot overwrite player saves.
 const auto RejectSerialized=[this,Original,&BeforeRejected](const TCHAR* Label,
     int32 Version,const TArray<int32>& Record,const TArray<int32>& Bag)->bool {
  Original->Version=Version;
  Original->EquippedSlotCodes=Record;
  Original->InventoryItemCodes=Bag;
  TArray<uint8> Bytes;
  if(!TestTrue(TEXT("Serialize malformed equipment fixture"),
       UGameplayStatics::SaveGameToMemory(Original,Bytes)))return false;
  UMoonfallPersistentSave* Restored=Cast<UMoonfallPersistentSave>(
      UGameplayStatics::LoadGameFromMemory(Bytes));
  if(!TestNotNull(TEXT("Deserialize malformed equipment fixture"),Restored))return false;
  TestEqual(TEXT("Malformed fixture version preserved"),Restored->Version,Version);
  TestTrue(TEXT("Malformed slot record preserved"),Restored->EquippedSlotCodes==Record);
  TestTrue(TEXT("Malformed inventory record preserved"),Restored->InventoryItemCodes==Bag);
  const int32 Legacy[]={Restored->EquippedWeaponCode,Restored->EquippedArmorCode,Restored->EquippedAccessoryCode};
  auto Output=BeforeRejected;
  TestFalse(Label,MoonfallEquipmentLayout::TryRestoreFlexibleFullLoadout(
      Legacy,3,Restored->EquippedSlotCodes.GetData(),Restored->EquippedSlotCodes.Num(),
      Restored->Version,Restored->InventoryItemCodes,Output));
  TestTrue(TEXT("Serialized rejection leaves previous output unchanged"),Output==BeforeRejected);
  return true;
 };
 TArray<int32> ShortV19=Future;
 ShortV19.Pop();
 TArray<int32> LongV19=Future;
 LongV19.Add(0);
 if(!RejectSerialized(TEXT("Serialized V19 missing ring copy rejected"),19,Future,MissingCopy))return false;
 if(!RejectSerialized(TEXT("Serialized V19 wrong slot rejected"),19,WrongV19Slot,Future))return false;
 if(!RejectSerialized(TEXT("Serialized V19 mirror mismatch rejected"),19,V19Record,V19Inventory))return false;
 if(!RejectSerialized(TEXT("Serialized V19 truncated record rejected"),19,ShortV19,Future))return false;
 if(!RejectSerialized(TEXT("Serialized V19 oversized record rejected"),19,LongV19,Future))return false;
 if(!RejectSerialized(TEXT("Serialized V20 future schema rejected"),20,Future,Future))return false;
 // All ten fingers may reference identical codes only when ten physical
 // copies exist. Validate the complete serialized loadout before activation.
 TArray<int32> TenRings=Future;
 const int32 SharedRing=Future[8];
 for(const int32 Slot:MoonfallEquipmentLayout::RingSlots)TenRings[Slot]=SharedRing;
 Original->InventoryItemCodes=TenRings;
 if(!RoundTrip(TenRings,19,true))return false;
 TArray<int32> NineCopies=TenRings;
 NineCopies.RemoveAt(MoonfallEquipmentLayout::RingSlots.back());
 if(!RejectSerialized(TEXT("Serialized ten-ring loadout with nine copies rejected"),19,TenRings,NineCopies))return false;
 // Exercise mastery via the actual Unreal memory serializer, without
 // modifying the active equipment schema or a player's disk checkpoint.
 namespace Mastery=MoonfallSkillMastery;
 auto* MasteryRecord=Cast<UMoonfallPersistentSave>(
   UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if(!TestNotNull(TEXT("Create mastery save fixture"),MasteryRecord))return false;
 Mastery::State Earned{},Decoded{};
 if(!TestTrue(TEXT("Legacy absent mastery loads zero state"),MoonfallMasterySave::Read(*MasteryRecord,Decoded)))return false;
 for(int32 Region=0;Region<Mastery::RegionCount;++Region){
  if(!Mastery::TryCollect(Earned,Region,63,Mastery::Orb::Hidden,true,Earned))return false;
  if(!Mastery::TryCollect(Earned,Region,0,Mastery::Orb::Agility,true,Earned))return false;
 }
 // Cover all ten ranks and the maximum XP boundary in the native record.
 for(int32 Skill=0;Skill<Mastery::SkillCount;++Skill)
  Earned.XP[Skill]=Mastery::RankThresholds[Mastery::MaxRank-Skill];
 if(!TestTrue(TEXT("Write mastery record"),MoonfallMasterySave::Write(Earned,*MasteryRecord)))return false;
 TArray<uint8> MasteryBytes;
 if(!TestTrue(TEXT("Serialize mastery record"),UGameplayStatics::SaveGameToMemory(MasteryRecord,MasteryBytes)))return false;
 auto* MasteryReload=Cast<UMoonfallPersistentSave>(UGameplayStatics::LoadGameFromMemory(MasteryBytes));
 if(!TestNotNull(TEXT("Deserialize mastery record"),MasteryReload))return false;
 if(!TestTrue(TEXT("Read mastery record"),MoonfallMasterySave::Read(*MasteryReload,Decoded)))return false;
 TestTrue(TEXT("Mastery XP and all orb bits survive serialization"),Decoded.XP==Earned.XP&&Decoded.Collected==Earned.Collected);
 TestEqual(TEXT("Rank ten survives serialization"),Mastery::RankFor(Decoded,Mastery::Skill::Swordsmanship),Mastery::MaxRank);
 TestFalse(TEXT("Restored collected orb cannot grant XP again"),Mastery::TryCollect(Decoded,0,63,Mastery::Orb::Hidden,true,Decoded));
 MasteryReload->SkillMasteryOrbWords[1]=-1;
 TestFalse(TEXT("Reject negative orb word"),MoonfallMasterySave::Read(*MasteryReload,Decoded));
 TestTrue(TEXT("Rejected mastery preserves output"),Decoded.XP==Earned.XP&&Decoded.Collected==Earned.Collected);
 MasteryReload->SkillMasteryOrbWords[1]=0x100000000LL;
 TestFalse(TEXT("Reject oversized orb word"),MoonfallMasterySave::Read(*MasteryReload,Decoded));
 MasteryReload->SkillMasteryVersion=99;
 TestFalse(TEXT("Reject future mastery record"),MoonfallMasterySave::Read(*MasteryReload,Decoded));
 auto InvalidMastery=Earned;InvalidMastery.XP[0]=-1;
 TestFalse(TEXT("Invalid mastery cannot overwrite record"),MoonfallMasterySave::Write(InvalidMastery,*MasteryRecord));
 TestEqual(TEXT("Mastery version retained"),MasteryRecord->SkillMasteryVersion,Mastery::RecordVersion);
 TestEqual(TEXT("Mastery does not change equipment schema"),MasteryRecord->Version,17);
 Mastery::State AfterRejectedWrite{};
 if(!TestTrue(TEXT("Rejected mastery write preserves record"),MoonfallMasterySave::Read(*MasteryRecord,AfterRejectedWrite)))return false;
 TestTrue(TEXT("Mastery record content retained"),AfterRejectedWrite.XP==Earned.XP&&AfterRejectedWrite.Collected==Earned.Collected);
 auto* Campaign=Cast<UMoonfallPersistentSave>(
   UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if(!TestNotNull(TEXT("Create campaign mastery fixture"),Campaign))return false;
 Mastery::State CampaignEarned{},CampaignDecoded{};
 if(!TestTrue(TEXT("Absent campaign record is legacy zero"),MoonfallMasterySave::ReadCampaign(*Campaign,CampaignDecoded)))return false;
 CampaignEarned.ElementXP={100,300,650,1100,4800,8000};
 if(!TestTrue(TEXT("Write campaign mastery"),MoonfallMasterySave::WriteCampaign(CampaignEarned,*Campaign)))return false;
 TArray<uint8> CampaignBytes;
 if(!TestTrue(TEXT("Serialize campaign mastery"),UGameplayStatics::SaveGameToMemory(Campaign,CampaignBytes)))return false;
 auto* CampaignReload=Cast<UMoonfallPersistentSave>(UGameplayStatics::LoadGameFromMemory(CampaignBytes));
 if(!TestNotNull(TEXT("Deserialize campaign mastery"),CampaignReload))return false;
 if(!TestTrue(TEXT("Read campaign mastery"),MoonfallMasterySave::ReadCampaign(*CampaignReload,CampaignDecoded)))return false;
 TestTrue(TEXT("All school XP retained"),CampaignDecoded.ElementXP==CampaignEarned.ElementXP);
 TestTrue(TEXT("Preview remains absent"),CampaignReload->SkillMasteryVersion==0&&CampaignReload->ElementalMasteryXP.IsEmpty());
 CampaignReload->CampaignElementalMasteryXP[3]=Mastery::MaxXP+1;
 TestFalse(TEXT("Invalid restoration XP rejected"),MoonfallMasterySave::ReadCampaign(*CampaignReload,CampaignDecoded));
 TestTrue(TEXT("Rejected read does not change output"),CampaignDecoded.ElementXP==CampaignEarned.ElementXP);
 CampaignReload->CampaignElementalMasteryXP[3]=1100;
 CampaignReload->CampaignElementalMasteryVersion=2;
 TestFalse(TEXT("Future campaign record rejected"),MoonfallMasterySave::ReadCampaign(*CampaignReload,CampaignDecoded));
 CampaignReload->CampaignElementalMasteryVersion=1;
 CampaignReload->CampaignElementalMasteryXP.Pop();
 TestFalse(TEXT("Truncated campaign record rejected"),MoonfallMasterySave::ReadCampaign(*CampaignReload,CampaignDecoded));



 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallInventoryStorageSaveTest,
  "Moonfall.Dungeons.InventoryStorageSaveRoundTrip",
  EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMoonfallInventoryStorageSaveTest::RunTest(const FString& Parameters)
{
 // Memory-only: exercise actual Unreal tagged property serialization without
 // touching a player's save slot or normalizing malformed records.
 UMoonfallPersistentSave* Original=Cast<UMoonfallPersistentSave>(
  UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if(!TestNotNull(TEXT("Create inventory storage fixture"),Original))return false;
 TestEqual(TEXT("Default bag size"),Original->BagCapacity,MoonfallMoney::BagStart);
 TestEqual(TEXT("Default vault empty"),Original->VaultItemCodes.Num(),0);
 const auto RoundTrip=[this,Original]()->bool{
  TArray<uint8> Bytes;
  if(!TestTrue(TEXT("Serialize storage to memory"),UGameplayStatics::SaveGameToMemory(Original,Bytes)))return false;
  const auto* Restored=Cast<UMoonfallPersistentSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(!TestNotNull(TEXT("Restore storage fixture"),Restored))return false;
  TestEqual(TEXT("Bag capacity preserved"),Restored->BagCapacity,Original->BagCapacity);
  TestEqual(TEXT("Wallet preserved"),Restored->WalletCopper,Original->WalletCopper);
  TestTrue(TEXT("Exact bag order and duplicates preserved"),Restored->InventoryItemCodes==Original->InventoryItemCodes);
  TestTrue(TEXT("Exact vault order and duplicates preserved"),Restored->VaultItemCodes==Original->VaultItemCodes);
  TestTrue(TEXT("Equipped references preserved"),Restored->EquippedSlotCodes==Original->EquippedSlotCodes);
  return true;
 };
 if(!RoundTrip())return false;
 Original->BagCapacity=MoonfallMoney::BagMax;
 Original->WalletCopper=1234567;
 const int32 Ring=MoonfallEquipmentLayout::EncodeFullItem(8,1,2,5);
 const int32 Weapon=MoonfallEquipmentLayout::EncodeFullItem(0,1,2,5);
 TestTrue(TEXT("Valid fixture equipment"),Ring>0&&Weapon>0);
 Original->EquippedSlotCodes[0]=Weapon;
 Original->EquippedWeaponCode=Weapon;
 for(int32 I=0;I<MoonfallMoney::BagMax;++I)
  Original->InventoryItemCodes.Add(I%3==0?Weapon:Ring);
 for(int32 I=0;I<MoonfallMoney::VaultMax;++I)
  Original->VaultItemCodes.Add(I%3==0?Ring:Weapon);
 if(!RoundTrip())return false;
 // Older oversized bags must retain all existing copies on serialization.
 Original->BagCapacity=MoonfallMoney::BagStart;
 if(!RoundTrip())return false;
 // Serialization must not silently repair malformed input; the loader
 // owns validation, so test exact preservation at the boundary.
 Original->VaultItemCodes.Add(0);
 Original->BagCapacity=101;
 if(!RoundTrip())return false;
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCelestialSaveRoundTripTest,
 "Moonfall.World.CelestialSaveRoundTrip",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallCelestialSaveRoundTripTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallLivingSimulation;
 auto* Original=Cast<UMoonfallPersistentSave>(
  UGameplayStatics::CreateSaveGameObject(UMoonfallPersistentSave::StaticClass()));
 if(!TestNotNull(TEXT("New celestial save"),Original))return false;
 TestEqual(TEXT("Legacy default is absent clock"),Original->CelestialClockSeconds,-1.0);
 for(const int32 Version:{17,19}){
  Original->Version=Version;
  for(const double Phase:{-1.0,0.0,1234.5,3599.5,3600.0,7199.75,7200.0,-2.0}){
   Original->CelestialClockSeconds=Phase;
   TArray<uint8> Bytes;
   if(!TestTrue(TEXT("Serialize clock without disk slot"),UGameplayStatics::SaveGameToMemory(Original,Bytes)))return false;
   const auto* Restored=Cast<UMoonfallPersistentSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
   if(!TestNotNull(TEXT("Restore celestial save from memory"),Restored))return false;
   TestEqual(TEXT("Schema preserved"),Restored->Version,Version);
   TestEqual(TEXT("Exact phase retained"),Restored->CelestialClockSeconds,Phase);
   TestEqual(TEXT("Loaded clock validity"),ValidCelestialSave(Restored->CelestialClockSeconds),Phase==-1.0||(Phase>=0.0&&Phase<7200.0));
   if(ValidCelestialSave(Phase)&&Phase>=0.0){
    TestEqual(TEXT("Restored time of day"),CelestialMinute(Restored->CelestialClockSeconds),CelestialMinute(Phase));
    TestEqual(TEXT("Clock advances from saved phase"),AdvanceCelestialClock(Restored->CelestialClockSeconds,10.0,11.0),std::fmod(Phase+1.0,CelestialDaySeconds));
   }
  }
 }
 return !HasAnyErrors();
}

#endif
