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
 "Survey the Ashen Road", "Break the Ember Wardens",
 "Chart the Silver Groves", "Silence the Briar Lords",
 "Map the Hollow Tunnels", "Defeat the Deep Sentinels",
 "Trace the Iron Route", "Crush the Foundry Cores",
 "Find the Frostbound Paths", "Face the Icebound Keepers",
 "Chart the Eclipse Wastes", "Scatter the Night Wardens"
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
 // Current region first. Then prioritize regions with a known undefeated
 // boss, followed by regions where exploration is already underway.
 // Within each group, favor progress toward the next completion.
 // A stable six-entry insertion sort keeps equal priorities in atlas order.
 int Order[ZoneCount]={0,1,2,3,4,5};
 int Scores[ZoneCount]{};
 for(int Z=0;Z<ZoneCount;++Z){
  const int Seen=Discovered[Z], Wins=Defeated[Z];
  Scores[Z]=Z==PreferredZone?100:
    Seen>Wins?20+Wins:
    Seen>0&&Seen<5?10+Seen:0;
 }
 for(int I=1;I<ZoneCount;++I){
  const int Z=Order[I];
  int J=I;
  while(J>0&&Scores[Z]>Scores[Order[J-1]]){
   Order[J]=Order[J-1];
   --J;
  }
  Order[J]=Z;
 }
 for(int I=0;I<ZoneCount&&Out.Count<RequestedSlots;++I){
  const int Z=Order[I];
  const bool Touched=Discovered[Z]>0;
  for(int Stage=0;Stage<GoalsPerZone&&Out.Count<RequestedSlots;++Stage){
   const int Goal=2*Z+Stage;
   const int Progress=Stage==0?Discovered[Z]:Defeated[Z];
   if(Progress==5||(Stage==1&&!Touched))continue;
   Out.Indices[Out.Count++]=Goal;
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
// Read-only next action for the existing tracked objective. A known boss
// means a discovered dungeon without a recorded boss victory, not a live spawn.
struct FActionHint { bool Valid=false; int Progress=0; int Remaining=0; int KnownBosses=0; };
constexpr FActionHint ActionHint(int Goal,const int* Discovered,const int* Defeated){
 if(!Discovered||!Defeated||Goal<0||Goal>=GoalCount)return {};
 const int Zone=Goal/2, Seen=Discovered[Zone], Wins=Defeated[Zone];
 if(Seen<0||Seen>5||Wins<0||Wins>Seen)return {};
 const bool BossGoal=Goal%2!=0;
 if(BossGoal&&Seen==0)return {};
 const int Done=BossGoal?Wins:Seen;
 return {true,Done,5-Done,Seen-Wins};
}
// One bounded dungeon ledger supplies the primary objective and regional list.
// Invalid victory-without-discovery data never creates a target.
struct FLedger {
 int Seen[ZoneCount]{}, Defeated[ZoneCount]{};
 bool KnownBoss[ZoneCount*5]{};
 bool Valid=true;
 constexpr void Record(int Slot,bool Found,bool Won){
  if(Slot<0||Slot>=ZoneCount*5||(!Found&&Won)){Valid=false;return;}
  Seen[Slot/5]+=Found?1:0;
  Defeated[Slot/5]+=Won?1:0;
  KnownBoss[Slot]=Found&&!Won;
 }
};
struct FFocus {int BossSlot=-1; int ExploreZone=-1; bool PrioritizeBoss=false;};
constexpr FFocus Focus(const FLedger& Ledger,int PreferredZone,double HeroX){
 FFocus Out{};
 if(!Ledger.Valid)return Out;
 for(int Z=0;Z<ZoneCount;++Z)
  if(Ledger.Seen[Z]<0||Ledger.Seen[Z]>5||Ledger.Defeated[Z]<0||
     Ledger.Defeated[Z]>Ledger.Seen[Z])return Out;
 int BossRank=-1, ExploreRank=-1;
 double BestDistance=1.0e30;
 const bool PositionValid=HeroX>=-1.0e20&&HeroX<=1.0e20;
 for(int Z=0;Z<ZoneCount;++Z){
  const int Rank=Z==PreferredZone?100:Ledger.Defeated[Z];
  const int SurveyRank=Z==PreferredZone?100:Ledger.Seen[Z];
  if(Ledger.Seen[Z]<5&&SurveyRank>ExploreRank){
   Out.ExploreZone=Z;ExploreRank=SurveyRank;
  }
  for(int D=0;D<5;++D){
   const int Slot=Z*5+D;
   if(!Ledger.KnownBoss[Slot])continue;
   const double X=(static_cast<double>(Slot)-14.5)*1350.0;
   const double Difference=PositionValid?HeroX-X:0.0;
   const double Distance=Difference<0.0?-Difference:Difference;
   if(Rank>BossRank||(Rank==BossRank&&Distance<BestDistance)){
    Out.BossSlot=Slot;BossRank=Rank;BestDistance=Distance;
   }
  }
 }
 Out.PrioritizeBoss=Out.BossSlot>=0&&
  (Out.BossSlot/5==PreferredZone||Out.ExploreZone<0||Out.ExploreZone!=PreferredZone);
 return Out;
}
// Atlas markers are presentation only. Tracked objectives never reveal a
// hidden dungeon or change a cleared dungeon's completed appearance.
enum class EAtlasBossMark { Hidden, Completed, Known, Tracked, Nearest, NearestTracked };
constexpr EAtlasBossMark AtlasBossMark(bool Found,bool Won,bool Tracked,bool Nearest){
 if(Won)return EAtlasBossMark::Completed;
 if(!Found)return EAtlasBossMark::Hidden;
 if(Nearest)return Tracked?EAtlasBossMark::NearestTracked:EAtlasBossMark::Nearest;
 return Tracked?EAtlasBossMark::Tracked:EAtlasBossMark::Known;
}
constexpr bool HasTrackedAccent(EAtlasBossMark Mark){
 return Mark==EAtlasBossMark::Tracked||Mark==EAtlasBossMark::NearestTracked;
}
constexpr bool MarkerFits(double X,double Y,double Left,double Top,double Width,double Height,double Radius){
 return Radius>=0.0&&Width>=2.0*Radius&&Height>=2.0*Radius&&
    X>=Left+Radius&&X<=Left+Width-Radius&&Y>=Top+Radius&&Y<=Top+Height-Radius;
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
