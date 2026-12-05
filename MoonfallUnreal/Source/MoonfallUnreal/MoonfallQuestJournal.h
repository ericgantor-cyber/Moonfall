#pragma once
#include <cstdint>
#include <string_view>
#include "MoonfallWorldQuest.h"
// Stable UI-only resident catalog and bounded quest selection rules.
// Does not spawn NPCs, change rewards, or alter persistent save formats.
// Match names/races to the existing native sanctuary and Crossroads authoring.
namespace MoonfallQuestJournal {
struct FResident {
 const char* Id;
 const char* Name;
 const char* QuestTitle;
 const char* Location;
 int Race;
};
inline constexpr FResident Residents[] = {
 {"CrossroadsGuide", "Wandering Guide", "Firstlight Provisions", "Shattered Sanctuary", 2},
 {"Alden", "Alden", "Watchtower Stockpile", "Crossroads", 0},
 {"Starweaver", "Starweaver", "Starlit Offerings", "Crossroads", 1},
 {"Leafwhisper", "Leafwhisper", "Grove Supply Run", "Crossroads", 2},
 {"Anvilkeeper", "Anvilkeeper", "Forge Reserves", "Crossroads", 3},
 {"PipHearthfoot", "Pip Hearthfoot", "Hearthfoot Supplies", "Crossroads", 4},
 {"EmberScout", "Ember Scout", "Ember Patrol Supplies", "Crossroads", 5},
 {"Geargrin", "Geargrin", "Tinker's Cache", "Crossroads", 6},
 {"Mossfang", "Mossfang", "Clansguard Provision", "Crossroads", 7},
 {"Birchroot", "Birchroot", "Rootwarden Stores", "Crossroads", 8},
 {"Duskveil", "Duskveil", "Duskbound Reagents", "Crossroads", 9},
 {"Silverwatch", "Silverwatch", "Moonwatch Supplies", "Crossroads", 10},
 {"Ashscale", "Ashscale", "Ashen Elder's Stock", "Crossroads", 11},
 {"FirstlightArchivist", "Archivist Veyra", "Archive Supplies", "Firstlight", 1},
 {"FirstlightWatchkeeper", "Warden Cael", "Watchkeeper Supplies", "Firstlight", 0},
 {"waystation_ashen_scout", "Cinder Runner", "Ashen Trail Supplies", "Emberwatch Camp", 5},
 {"waystation_ashen_artisan", "Ashforge Keeper", "Ashforge Stockpile", "Emberwatch Camp", 3},
 {"waystation_moonveil_scout", "Mira Fernstep", "Forest Trail Supplies", "Silverleaf Refuge", 2},
 {"waystation_moonveil_scholar", "Selune Whisper", "Moon-rune Research", "Silverleaf Refuge", 1},
 {"waystation_hollows_scout", "Nox Tunnelwatch", "Tunnel Lantern Supplies", "Deepstone Haven", 3},
 {"waystation_hollows_tinker", "Dara Flint", "Workshop Salvage", "Deepstone Haven", 6},
 {"waystation_foundry_scout", "Kora Spark", "Foundry Patrol Stock", "Sparkfall Relay", 6},
 {"waystation_foundry_tinker", "Mek Ironhand", "Ironworks Salvage", "Sparkfall Relay", 3},
 {"waystation_frost_scout", "Eira Froststep", "Frozen Trail Supplies", "Winterglass Lodge", 10},
 {"waystation_frost_scholar", "Orin Snowbind", "Frozen Archive", "Winterglass Lodge", 1},
 {"waystation_eclipse_scout", "Sable Nightroad", "Frontier Supplies", "Duskwatch Refuge", 9},
 {"waystation_eclipse_elder", "Vesper Rune", "Eclipse Remnants", "Duskwatch Refuge", 11},
 // Hospitality contracts: append only; preserve all original resident keys and positions.
 {"PipHearthfoot_cook", "Elsie Hearth", "Tools for Elsie's Kitchen", "Crossroads", 4},
 {"PipHearthfoot_maid_1", "Ada Hearth", "A Welcome Room", "Crossroads", 4},
 {"inn_ashen_ember", "Bram Ashford", "Hearth Repairs", "Ember Hearth", 0},
 {"inn_ashen_ember_cook", "Tessa Coal", "Iron for the Kitchen", "Ember Hearth", 0},
 {"inn_ashen_ember_maid_1", "Alba Coal", "Fresh Guest Linens", "Ember Hearth", 0},
 {"inn_ashen_cinder", "Mara Cinder", "Roadside Relief", "Cinder Cup", 5},
 {"inn_ashen_cinder_cook", "Oric Pepper", "A Sturdy Cookpot", "Cinder Cup", 5},
 {"inn_ashen_cinder_maid_1", "Della Ember", "Mending the Rooms", "Cinder Cup", 5},
 {"inn_moonveil_leaf", "Liora Fern", "Shelter for Wanderers", "Silver Leaf", 2},
 {"inn_moonveil_leaf_cook", "Nessa Thyme", "Forest Kitchen Tools", "Silver Leaf", 2},
 {"inn_moonveil_leaf_maid_1", "Faye Fern", "A Clean Refuge", "Silver Leaf", 2},
 {"inn_moonveil_stag", "Rowan Greenbough", "The Stag's Repairs", "Wandering Stag", 0},
 {"inn_moonveil_stag_cook", "Galen Moss", "Tools for the Feast", "Wandering Stag", 0},
 {"inn_moonveil_stag_maid_1", "Iris Brook", "Traveler's Comfort", "Wandering Stag", 0},
 {"inn_hollows_stone", "Dorian Flint", "Keep the Lantern Lit", "Deep Lantern", 3},
 {"inn_hollows_stone_cook", "Bera Flint", "Stone Hearth Repairs", "Deep Lantern", 3},
 {"inn_hollows_stone_maid_1", "Kira Stone", "Rooms Below the Mountain", "Deep Lantern", 3},
 {"inn_foundry_anvil", "Hilda Copper", "The Copper Hearth", "Copper Anvil", 3},
 {"inn_foundry_anvil_cook", "Merrin Brass", "Kitchen Forge Supplies", "Copper Anvil", 3},
 {"inn_foundry_anvil_maid_1", "Nora Brass", "Polish and Repair", "Copper Anvil", 3},
 {"inn_foundry_spark", "Ronan Forge", "A Roof against the Ash", "Soot and Spark", 0},
 {"inn_foundry_spark_cook", "Jory Soot", "A Better Cooking Rack", "Soot and Spark", 0},
 {"inn_foundry_spark_maid_1", "Rina Soot", "Clear the Soot", "Soot and Spark", 0},
 {"inn_frost_glass", "Freya Snow", "Shelter from the Cold", "Winter Hearth", 10},
 {"inn_frost_glass_cook", "Astrid Snow", "Winter Kitchen Stock", "Winter Hearth", 10},
 {"inn_frost_glass_maid_1", "Talia Snow", "Warm Beds", "Winter Hearth", 10},
 {"inn_frost_wolf", "Torin Frost", "A Safe Winter Stop", "White Wolf", 0},
 {"inn_frost_wolf_cook", "Borin Frost", "Repair the Stewpot", "White Wolf", 0},
 {"inn_frost_wolf_maid_1", "Willa Frost", "Mend the Blankets", "White Wolf", 0},
 {"inn_eclipse_moon", "Selene Dusk", "A Light in the Eclipse", "Last Moon", 9},
 {"inn_eclipse_moon_cook", "Vela Dusk", "The Midnight Kitchen", "Last Moon", 9},
 {"inn_eclipse_moon_maid_1", "Zella Moon", "Nightfall Guest Rooms", "Last Moon", 9},
 {"inn_eclipse_raven", "Lucan Night", "The Raven's Refuge", "Black Raven", 0},
 {"inn_eclipse_raven_cook", "Corvin Ash", "Repair the Oven", "Black Raven", 0},
 {"inn_eclipse_raven_maid_1", "Cora Raven", "Rooms for the Road", "Black Raven", 0},
};
inline constexpr int ResidentCount = static_cast<int>(sizeof(Residents) / sizeof(Residents[0]));
inline constexpr int OriginalResidentCount=27;
inline constexpr int HospitalityContractCount=35;
static_assert(ResidentCount == OriginalResidentCount+HospitalityContractCount, "Match resident save whitelist");

// Match AMoonfallWorldNPC::GetContractSalvageCost, including the Guide exception.
constexpr int Cost(int Index) {
 return Index < 0 || Index >= ResidentCount ? 0
   : Index == 0 ? 10 : 10 + (Residents[Index].Race % 4) * 5;
}
// Existing artisan contracts gain a combat prerequisite without changing
// their stable IDs or invalidating already completed contracts.
struct FForgeContract { int Zone=-1; int Victories=0; };
constexpr FForgeContract ForgeContract(std::string_view id){
 return id=="waystation_ashen_artisan"?FForgeContract{0,1}:
        id=="waystation_moonveil_scholar"?FForgeContract{1,2}:
        id=="waystation_hollows_tinker"?FForgeContract{2,2}:
        id=="waystation_foundry_tinker"?FForgeContract{3,3}:
        id=="waystation_frost_scholar"?FForgeContract{4,3}:
        id=="waystation_eclipse_elder"?FForgeContract{5,4}:FForgeContract{};
}
static_assert(ForgeContract("waystation_ashen_artisan").Victories==1);
static_assert(ForgeContract("waystation_foundry_tinker").Zone==3&&ForgeContract("waystation_foundry_tinker").Victories==3);
static_assert(ForgeContract("Anvilkeeper").Victories==0);
// World tracker supports up to seven quests at once. Compact windows may
// display a smaller subset, but never discard the remaining tracked quests.
// Completed quests remain recorded in existing saves, not displayed as active.
inline constexpr int MaxTracked = 7;
struct FSummary {
 int Active = 0;
 int Completed = 0;
 int Ready = 0;
 int TrackedIndex = -1; // First visible row, for existing callers.
 int TrackedIndices[MaxTracked] = {-1, -1, -1, -1, -1, -1, -1};
 int TrackedCount = 0;
};
// State 1 is accepted, 2 completed. Fill up to seven slots, ready-to-turn-in
// first, then quests needing salvage. Within each group, catalog order is
// deterministic and independent of saved TMap iteration or game RNG.
constexpr FSummary Summarize(const int* States, int StateCount, int Salvage,const bool* CombatReady=nullptr) {
 FSummary Result{};
 if (!States || StateCount != ResidentCount || Salvage < 0) return Result;
 for (int I = 0; I < ResidentCount; ++I) {
  if (States[I] == 2) { ++Result.Completed; continue; }
  if (States[I] == 1) {
   ++Result.Active;
   if (Salvage >= Cost(I)&&(!CombatReady||CombatReady[I])) ++Result.Ready;
  }
 }
 for (int Priority = 0; Priority < 2 && Result.TrackedCount < MaxTracked; ++Priority) {
  const bool bWantReady = Priority == 0;
  for (int I = 0; I < ResidentCount && Result.TrackedCount < MaxTracked; ++I) {
   if (States[I] != 1 || (Salvage >= Cost(I)&&(!CombatReady||CombatReady[I])) != bWantReady) continue;
   Result.TrackedIndices[Result.TrackedCount++] = I;
  }
 }
 if (Result.TrackedCount > 0) Result.TrackedIndex = Result.TrackedIndices[0];
 return Result;
}
// 100 accepted contracts, plus automatic regional goals. Completed contracts
// remain stored separately from the active limit. Keep capacity independent of content.
inline constexpr int MaxActive=100;
inline constexpr int MaxStoredRecords=256;
// Append optional path objectives after existing stable quest IDs.
inline constexpr int PathStart=ResidentCount+MoonfallWorldQuest::GoalCount;
inline constexpr int PathCount=3;
// Append five diplomatic objectives; old quest IDs and mask width stay stable.
inline constexpr int DiplomacyStart=PathStart+PathCount;
inline constexpr int DiplomacyCount=5;
inline constexpr int EntryCount=DiplomacyStart+DiplomacyCount;
inline constexpr const char* DiplomacyTitles[DiplomacyCount]={
 "Emberleaf Accord","Deepwood Covenant","Ironstone Pact","Winterforge Treaty","Eclipse Compact"
};
constexpr int DiplomacyProgress(int mask,int border){
 if(mask<0||mask>1023||border<0||border>=DiplomacyCount)return -1;
 const int bits=(mask>>(border*2))&3;
 return (bits&1)+((bits>>1)&1);
}
constexpr int NextDiplomaticQuest(int mask){
 if(mask<0||mask>1023)return -1;
 for(int b=0;b<DiplomacyCount;++b)if(DiplomacyProgress(mask,b)<2)return b;
 return -1;
}
static_assert(DiplomacyProgress(1,0)==1&&DiplomacyProgress(3,0)==2);
static_assert(NextDiplomaticQuest(0)==0&&NextDiplomaticQuest(3)==1&&NextDiplomaticQuest(1023)==-1);
static_assert(NextDiplomaticQuest(15)==2&&NextDiplomaticQuest(1024)==-1);
inline constexpr const char* PathTitles[PathCount]={"Hands of Mercy","Shadow of Dread","Common Ground"};
inline constexpr const char* PathObjectives[PathCount]={"AID DECISIONS","HARMFUL DECISIONS","RESIDENT CONTRACTS"};
constexpr int PathTarget(int path){return path==2?3:path>=0&&path<2?6:0;}
constexpr int PathForAlignment(int score){return score>=100?0:score<=-100?1:2;}
constexpr bool PathActive(int path,int score,int progress){
 return path>=0&&path<PathCount&&PathForAlignment(score)==path&&progress>=0&&progress<PathTarget(path);
}
static_assert(PathForAlignment(100)==0&&PathForAlignment(-100)==1&&PathForAlignment(99)==2);
static_assert(PathActive(0,100,5)&&!PathActive(0,100,6)&&!PathActive(0,-100,0));
inline constexpr int MaskCapacity=MaxStoredRecords+64;
static_assert(EntryCount<=MaskCapacity);
struct FMask {
 std::uint64_t Words[MaskCapacity/64]{};
 constexpr bool Has(int Id) const {
  return Id>=0&&Id<MaskCapacity&&(Words[Id/64]&(std::uint64_t(1)<<(Id%64)))!=0;
 }
 constexpr void Add(int Id) {
  if(Id>=0&&Id<MaskCapacity) Words[Id/64]|=std::uint64_t(1)<<(Id%64);
 }
 constexpr void Remove(int Id) {
  if(Id>=0&&Id<MaskCapacity) Words[Id/64]&=~(std::uint64_t(1)<<(Id%64));
 }
 constexpr bool operator==(const FMask& Other) const {
  for(int I=0;I<MaskCapacity/64;++I) if(Words[I]!=Other.Words[I])return false;
  return true;
 }
 constexpr bool operator!=(const FMask& Other) const {return !(*this==Other);}
 constexpr FMask operator&(const FMask& Other) const {
  FMask Out{};
  for(int I=0;I<MaskCapacity/64;++I)Out.Words[I]=Words[I]&Other.Words[I];
  return Out;
 }
};
constexpr int Count(FMask Mask) {
 int N=0;
 for(auto Word:Mask.Words) while(Word){Word&=Word-1;++N;}
 return N;
}
constexpr bool CanAccept(int Active) {return Active>=0&&Active<MaxActive;}
constexpr FMask Toggle(FMask Mask,FMask Active,int Id) {
 Mask=Mask&Active;
 if(!Active.Has(Id))return Mask;
 if(Mask.Has(Id))Mask.Remove(Id);
 else if(Count(Mask)<MaxTracked)Mask.Add(Id);
 return Mask;
}
constexpr int EntryAt(FMask Mask,int Row) {
 for(int I=0;I<MaskCapacity;++I)
  if(Mask.Has(I)&&Row--==0)return I;
 return -1;
}
constexpr int CountContracts(FMask Mask) {
 int N=0;
 for(int I=0;I<ResidentCount;++I) if(Mask.Has(I))++N;
 return N;
}
// Shared quest header geometry for drawing and pointer routing.
// Keep both buttons available at the existing 300px minimum viewport.
struct FHeaderButtons {
 float AutoX=0.f, MapX=0.f, Width=0.f;
 constexpr bool HitAuto(float X,float Y) const {
  return Width>0.f&&X>=AutoX&&X<AutoX+Width&&Y>=46.f&&Y<66.f;
 }
 constexpr bool HitMap(float X,float Y) const {
  return Width>0.f&&X>=MapX&&X<MapX+Width&&Y>=46.f&&Y<66.f;
 }
};
constexpr FHeaderButtons HeaderButtons(float Width) {
 if(!(Width>=276.f&&Width<=900.f)) return {};
 const float ButtonWidth=Width>=480.f?96.f:60.f;
 return {Width-22.f-2.f*ButtonWidth,Width-14.f-ButtonWidth,ButtonWidth};
}
constexpr int PageRows(float Height) {
 // Clamp before converting to int; never convert infinity or NaN.
 if(!(Height>=240.f))return 0;
 const float PanelHeight=Height>=674.f?650.f:Height-24.f;
 return static_cast<int>((PanelHeight-118.f)/30.f);
}
constexpr int HitRow(float LocalY,int Rows) {
 if(!(LocalY>=0.f&&LocalY<Rows*30.f))return -1;
 const int Row=static_cast<int>(LocalY/30.f);
 return LocalY-Row*30.f<28.f?Row:-1;
}
constexpr int PageStart(int Selected,int Rows) {
 return Rows>0 && Selected>=0?(Selected/Rows)*Rows:0;
}
// Footer is reserved below the last painted row even at minimum window size.
struct FPageButtons {
 float PrevX=0.f, NextX=0.f, Y=0.f, Width=0.f;
 constexpr int Hit(float X,float LocalY) const {
  if(!(Width>0.f&&LocalY>=Y&&LocalY<Y+22.f)) return 0;
  if(X>=PrevX&&X<PrevX+Width) return -1;
  if(X>=NextX&&X<NextX+Width) return 1;
  return 0;
 }
};
constexpr FPageButtons PageButtons(float Width,float Height) {
 if(!(Width>=276.f&&Width<=900.f&&Height>=216.f&&Height<=650.f))return {};
 return {12.f,Width-92.f,Height-28.f,80.f};
}
constexpr int SelectPage(int Selected,int Rows,int Count,int Direction) {
 if(Count<=0)return 0;
 const int Safe=Selected<0?0:Selected>=Count?Count-1:Selected;
 if(Rows<=0)return Safe;
 const int Start=PageStart(Safe,Rows);
 if(Direction==-1&&Start>=Rows)return Start-Rows;
 if(Direction==1&&Rows<Count-Start)return Start+Rows;
 return Safe;
}
} // namespace MoonfallQuestJournal
