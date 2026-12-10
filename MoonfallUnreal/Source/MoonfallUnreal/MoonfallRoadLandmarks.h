#pragma once
#include "MoonfallLunarRuntimePolicy.h"
// C++17 road-landmark placement. Keep decorative silhouettes in the
// 450-unit open gaps between 900-unit-wide dungeon chamber footprints,
// never overlapping the 30 contiguous dungeons or walkable public road.
namespace MoonfallRoadLandmarks {
struct FPlacement { float X; float Y; float Height; };
inline constexpr FPlacement Placements[8] = {
 {-3375.f,-4900.f,1.f}, {-2025.f,-5100.f,1.2f},
 {-675.f,-4750.f,.7f}, {675.f,-4800.f,.85f},
 {2025.f,-5200.f,1.1f}, {3375.f,-4900.f,1.f},
 {-2025.f,-6400.f,.75f}, {2025.f,-6500.f,.9f}
};
// Six distinct silhouettes, using the same fixed cube mesh and gap positions.
// Scale values stay within the widest existing 270-unit landmark footprint.
struct FArtProfile { float CrownWidth; float CrownHeight; float CrownYaw; float TipWidth; float TipHeight; };
inline constexpr FArtProfile ArtProfiles[6] = {
 {.70f,.55f,0.f,.40f,.75f},   // Ashen Wilds: fractured watchtower
 {1.40f,.75f,45.f,.65f,1.2f}, // Moonveil Forest: tiered spire
 {2.60f,.45f,0.f,1.25f,.35f}, // Hollow Depths: massive lintel
 {1.75f,.35f,0.f,.85f,.65f}, // Iron Foundry: industrial stack
 {1.15f,.85f,45.f,.48f,1.0f}, // Frostbound Reach: crystal-like peak
 {.85f,.50f,45.f,.38f,.90f}   // Eclipse Wastes: broken obelisk
};
constexpr bool ArtProfilesSafe() {
 for (const FArtProfile& p:ArtProfiles) {
  if (p.CrownWidth<=0.f || p.TipWidth<=0.f || p.CrownHeight<=0.f
      || p.TipHeight<=0.f || p.CrownHeight>1.2f || p.TipHeight>1.2f) return false;
  // Rotated cubes occupy at most sqrt(2) times their unrotated footprint.
  if (p.CrownWidth*(p.CrownYaw==0.f?1.f:1.415f)>2.7f || p.TipWidth>2.7f) return false;
 }
 return true;
}
static_assert(ArtProfilesSafe(), "Regional skyline art must stay in existing landmark gaps.");
constexpr float Abs(float x) { return x < 0.f ? -x : x; }
constexpr bool ClearDungeonFootprint(float offsetX) {
 // Five lanes per region. A 2.7x scaled cube has 135 units half width,
 // while 900-unit chambers have a 450-unit half width. Keep 15 extra.
 for (int i=0; i<5; ++i) {
  const float center=(static_cast<float>(i)-2.f)*1350.f;
  if (Abs(offsetX-center)<600.f) return false;
 }
 return true;
}
constexpr bool AllLandmarksSafe() {
 for (const FPlacement& p:Placements) {
  if (!ClearDungeonFootprint(p.X) || p.Y > -4000.f || p.Y < -7000.f
      || p.Height <= 0.f) return false;
 }
 return true;
}
static_assert(AllLandmarksSafe(),
 "World landmarks must stay in the clear spaces between dungeon chambers.");
// Corruption formations stay alongside the existing landmark gaps, not on
// the road or in dungeon chambers. Only stage transitions rebuild the batch.
constexpr int LunarShardCount(int Stage){return Stage>=1&&Stage<=3?Stage:0;}
constexpr float LunarShardX(int Index){return Index==0?0.f:Index==1?-38.f:38.f;}
constexpr float LunarShardHeight(int Index){return Index==0?1.45f:Index==1?.85f:1.1f;}
constexpr bool LunarFormationsSafe(){
 for(const FPlacement& P:Placements){
  // Max rotated shard half extent < 40; 38 offset + 40 fits within
  // existing 135-unit landmark half-width.
  if(!ClearDungeonFootprint(P.X)||P.Y+350.f>-4000.f||P.Y+350.f<-7000.f)return false;
 }
 return true;
}
static_assert(LunarFormationsSafe(),"Keep lunar growths in existing landmark gaps.");
static_assert(LunarShardCount(0)==0&&LunarShardCount(1)==1&&LunarShardCount(2)==2&&LunarShardCount(3)==3);
static_assert(LunarShardCount(-1)==0&&LunarShardCount(4)==0);
static_assert(6*8*LunarShardCount(3)==144);
// Sparse silhouettes in alternating landmark gaps: one trunk and one
// branch at stage two; a second branch at stage three. No physical trees.
constexpr int LunarGroveParts(int Stage,int Site){
 return Site>=0&&Site<8&&Site%2==0&&Stage>=2&&Stage<=3?Stage:0;
}
constexpr bool LunarGrovesSafe(){
 for(int I=0;I<8;I+=2){
  const auto& P=Placements[I];
  if(!ClearDungeonFootprint(P.X)||P.Y+500.f>-4100.f||P.Y+500.f<-6900.f)return false;
 }
 return true;
}
// Short, irregular fragments along the road shoulders, away from the
// central travel lane. They indicate historical corruption, not a live enemy.
constexpr int LunarTrailParts(int Stage){return Stage>=1&&Stage<=3?Stage+1:0;}
struct FTrailMark {float X,Y,Yaw,Length;};
constexpr FTrailMark LunarTrailMark(int Site,int Part){
 if(Site<0||Site>=2||Part<0||Part>=4)return {};
 const float X=(Site==0?-1900.f:1900.f)+Part*44.f;
 const float Y=-2500.f+(Site==0?-1.f:1.f)*(320.f+(Part%2)*25.f);
 return {X,Y,(Part%2==0?25.f:-18.f),Part==0?.24f:.13f};
}
constexpr bool LunarTrailSafe(){
 for(int S=0;S<2;++S)for(int I=0;I<4;++I){
  const auto P=LunarTrailMark(S,I);
  // At most 20 units half extent: remain on the 450-unit road half-width,
  // outside the central 260-unit encounter strip.
  if(Abs(P.Y+2500.f)<280.f||Abs(P.Y+2500.f)>430.f||
     Abs(P.X)>3000.f||P.Length<=0.f||P.Length>.24f)return false;
 }
 return true;
}
inline constexpr int LunarTrailBudget=6*2*4;
inline constexpr int LunarSceneryBudget=6*8*3+6*4*3+LunarTrailBudget;
static_assert(LunarTrailSafe());
static_assert(LunarTrailParts(0)==0&&LunarTrailParts(1)==2&&LunarTrailParts(2)==3&&LunarTrailParts(3)==4);
static_assert(LunarTrailParts(-1)==0&&LunarTrailParts(4)==0);
static_assert(LunarTrailMark(-1,0).Length==0.f&&LunarTrailMark(0,4).Length==0.f);

static_assert(LunarGrovesSafe());
static_assert(LunarGroveParts(1,0)==0&&LunarGroveParts(2,0)==2&&LunarGroveParts(3,0)==3);
static_assert(LunarGroveParts(3,1)==0&&LunarGroveParts(3,-1)==0&&LunarGroveParts(3,8)==0);
static_assert(LunarGroveParts(4,0)==0&&LunarSceneryBudget==264);
constexpr int ActualLunarSceneryStageCount(int Stage){
 int Count=8*LunarShardCount(Stage)+2*LunarTrailParts(Stage);
 for(int Site=0;Site<8;++Site)Count+=LunarGroveParts(Stage,Site);
 return Count;
}
static_assert(ActualLunarSceneryStageCount(0)==MoonfallLunarRuntime::SceneryStageCount(0));
static_assert(ActualLunarSceneryStageCount(1)==MoonfallLunarRuntime::SceneryStageCount(1));
static_assert(ActualLunarSceneryStageCount(2)==MoonfallLunarRuntime::SceneryStageCount(2));
static_assert(ActualLunarSceneryStageCount(3)==MoonfallLunarRuntime::SceneryStageCount(3));
static_assert(LunarSceneryBudget==MoonfallLunarRuntime::SceneryBudget);
} // namespace MoonfallRoadLandmarks
