#pragma once
// Twelve original regional quest objectives from the already-persisted
// six-by-five dungeon discovery and boss-victory counts. No save changes,
// duplicate XP, hidden world actors, or per-frame world searches.
namespace MoonfallWorldQuest {
inline constexpr int ZoneCount = 6;
inline constexpr int GoalsPerZone = 2;
inline constexpr int GoalCount = ZoneCount * GoalsPerZone;
inline constexpr int MaxVisible = 7;
inline constexpr const char* RegionNames[ZoneCount] = {
 "Ashen Wilds", "Moonveil Forest", "Hollow Depths",
 "Iron Foundry", "Frostbound Reach", "Eclipse Wastes"
};
inline constexpr const char* GoalTitles[GoalCount] = {
 "Survey the Moonfall Scars", "Break the Ember Wardens",
 "Chart the Fallen Moon Groves", "Silence the Briar Lords",
 "Trace the Buried Moonshards", "Defeat the Deep Sentinels",
 "Find the Lunar Iron Route", "Crush the Foundry Cores",
 "Chart the Frozen Moonfall", "Face the Icebound Keepers",
 "Trace the Eclipse Impact", "Scatter the Night Wardens"
};
struct FSelection {
 int Indices[MaxVisible] = {-1, -1, -1, -1, -1, -1, -1};
 int Count = 0;
 int Unfinished = 0;
 int Completed = 0;
 bool Valid = false;
};
// A touched zone's incomplete quests appear before an unvisited zone's.
// Explore/defeat stages are independent, so defeating an early boss doesn't
// erase discovery progress. Completed quests never take visible slots.
constexpr FSelection Select(const int* Discovered, const int* Defeated, int RequestedSlots, int PreferredZone = -1) {
 FSelection Out{};
 if (!Discovered || !Defeated || RequestedSlots < 0 || RequestedSlots > MaxVisible)
  return Out;
 for (int Z = 0; Z < ZoneCount; ++Z) {
  if (Discovered[Z] < 0 || Discovered[Z] > 5 || Defeated[Z] < 0 ||
      Defeated[Z] > Discovered[Z]) return Out;
 }
 Out.Valid = true;
 for (int Z = 0; Z < ZoneCount; ++Z) {
  if (Discovered[Z] == 5) ++Out.Completed;
  else ++Out.Unfinished;
  if (Defeated[Z] == 5) ++Out.Completed;
  else ++Out.Unfinished;
 }
 // Current region takes precedence, followed by started and untouched regions.
 for (int Priority = 0; Priority < 3 && Out.Count < RequestedSlots; ++Priority) {
  for (int Z = 0; Z < ZoneCount && Out.Count < RequestedSlots; ++Z) {
   const bool Touched = Discovered[Z] > 0;
   const int Rank = Z == PreferredZone ? 0 : Touched ? 1 : 2;
   if (Rank != Priority) continue;
   for (int Stage = 0; Stage < GoalsPerZone && Out.Count < RequestedSlots; ++Stage) {
    const int Goal = 2 * Z + Stage;
    const int Progress = Stage == 0 ? Discovered[Z] : Defeated[Z];
    if (Progress == 5 || (Stage == 1 && !Touched)) continue;
    Out.Indices[Out.Count++] = Goal;
   }
  }
 }
 return Out;
}
// Match the journal's active ledger: boss objectives unlock on first discovery.
// Unlike Select().Unfinished, this excludes not-yet-unlocked boss goals.
constexpr int ActiveCount(const int* Discovered, const int* Defeated) {
 if (!Discovered || !Defeated) return 0;
 int Count=0;
 for (int Z=0; Z<ZoneCount; ++Z) {
  if (Discovered[Z]<0 || Discovered[Z]>5 || Defeated[Z]<0 ||
      Defeated[Z]>Discovered[Z]) return 0;
  if (Discovered[Z]<5) ++Count;
  if (Discovered[Z]>0 && Defeated[Z]<5) ++Count;
 }
 return Count;
}
constexpr int Progress(int Goal, const int* Discovered, const int* Defeated) {
 return !Discovered || !Defeated || Goal < 0 || Goal >= GoalCount ? 0
    : Goal % 2 == 0 ? Discovered[Goal/2] : Defeated[Goal/2];
}
constexpr const char* Type(int Goal) {
 return Goal < 0 || Goal >= GoalCount ? "INVALID"
  : Goal % 2 == 0 ? "ENTRANCES" : "BOSSES";
}
// Only previously revealed treasure records count; zero means unknown,
// not a prediction about an undiscovered room. No reward generation here.
struct FTreasureSummary { int Unclaimed=0; int Claimed=0; };
constexpr FTreasureSummary KnownTreasure(const int* states,int count){
 FTreasureSummary result{};
 if(!states||count!=12)return result;
 for(int i=0;i<count;++i){
  if(states[i]>0)++result.Unclaimed;
  else if(states[i]==-1)++result.Claimed;
 }
 return result;
}
constexpr int ExampleTreasure[12]={0,-1,123,0,456,-1,0,0,0,0,0,0};
static_assert(KnownTreasure(ExampleTreasure,12).Unclaimed==2);
static_assert(KnownTreasure(ExampleTreasure,12).Claimed==2);
static_assert(KnownTreasure(ExampleTreasure,11).Unclaimed==0);
static_assert(KnownTreasure(nullptr,12).Claimed==0);
inline constexpr int RowHeight = 25;
inline constexpr int HeaderHeight = 23;
constexpr int VisibleRows(float AvailableHeight, int Tracked) {
 if (!(AvailableHeight >= HeaderHeight + RowHeight) || Tracked <= 0) return 0;
 int Rows = 0;
 while (Rows < Tracked && Rows < MaxVisible &&
        HeaderHeight + (Rows + 1) * RowHeight <= AvailableHeight) ++Rows;
 return Rows;
}
static_assert(VisibleRows(198.f,7)==7);
static_assert(VisibleRows(47.f,7)==0);
static_assert(VisibleRows(48.f,7)==1);
static_assert(VisibleRows(73.f,7)==2);
static_assert(GoalCount == 12, "Six regions need two unique quests each");
} // namespace MoonfallWorldQuest
