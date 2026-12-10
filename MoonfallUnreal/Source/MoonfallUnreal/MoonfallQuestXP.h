#pragma once
// C++17-only reward schedule for completed NPC salvage contracts.
// Keep independent of Unreal types and gameplay RNG so every case can be
// tested without native engine compilation.
namespace MoonfallQuestXP {
// Keep the existing early reward curve, then continue at a gentler slope
// rather than freezing enemy XP at level 41. Encounter level, not hero level.
constexpr int EnemyReward(int Level,bool Elite,bool Boss) {
 if(Level<1||Level>100)return 0;
 const int Earned=Level-1;
 const int Early=Earned<40?Earned:40;
 const int Late=Earned>40?Earned-40:0;
 const int Scale=1000+18*Early+10*Late;
 return ((Boss?125:Elite?50:25)*Scale+500)/1000;
}
// Named road horrors receive a modest XP premium, without boss or elite loot.
constexpr int LunarEnemyReward(int Level,bool Elite,bool Boss,bool NamedLunar){
 const int Base=EnemyReward(Level,Elite,Boss);
 return NamedLunar&&!Elite&&!Boss?Base+(Base+2)/4:Base;
}
static_assert(LunarEnemyReward(1,false,false,true)==31);
static_assert(LunarEnemyReward(1,false,false,false)==25);
static_assert(LunarEnemyReward(1,true,false,true)==50&&LunarEnemyReward(1,false,true,true)==125);
static_assert(LunarEnemyReward(0,false,false,true)==0&&LunarEnemyReward(101,false,false,true)==0);
constexpr int Reward(int SalvageCost, int PlayerLevel) {
 // Only validated contracts and living, levelable characters may earn XP.
 if (SalvageCost < 1 || SalvageCost > 30
     || PlayerLevel < 1 || PlayerLevel >= 100) return 0;
 // Cost measures contract difficulty. Player level offsets increasing XP
 // thresholds so NPC quests stay worth completing while progressing.
 const int LateLevels = PlayerLevel > 40 ? PlayerLevel - 40 : 0;
 const int RewardXP = 20 + SalvageCost * 2 + PlayerLevel * 2 + LateLevels * 2;
 return RewardXP > 400 ? 400 : RewardXP;
}
// Player-facing contract rank is derived from the existing validated
// salvage price, never an additional random roll or persisted quest field.
constexpr const char* RankName(int SalvageCost) {
 if (SalvageCost < 1 || SalvageCost > 30) return "INVALID";
 if (SalvageCost <= 10) return "APPRENTICE";
 if (SalvageCost <= 15) return "ADVENTURER";
 if (SalvageCost <= 20) return "VETERAN";
 return "MASTER";
}
struct FProjection {
 int RewardXP;
 int FinalLevel;
 int LevelsGained;
 int RemainingXP;
 int NextLevelXP;
};
// Mirror the current AwardExperience rollover, including the level-100 cap.
// Read-only: HUD can forecast a level-up before a player confirms salvage.
constexpr FProjection PreviewGain(int Gain, int PlayerLevel,
                                  int CurrentXP, int CurrentNextLevelXP) {
 // Match the live progression ledger checks and reward clamp before
 // projecting any advancement. A corrupted save must not promise rewards.
 if (PlayerLevel < 1 || PlayerLevel >= 100 || CurrentXP < 0
     || CurrentXP > 1000000 || CurrentNextLevelXP != 100 + (PlayerLevel - 1) * 55
     || Gain <= 0)
  return {0, PlayerLevel, 0, CurrentXP, CurrentNextLevelXP};
 const int Granted = Gain > 100000 ? 100000 : Gain;
 int LevelAfter = PlayerLevel;
 int XPAfter = CurrentXP >= 1000000 - Granted ? 1000000 : CurrentXP + Granted;
 int Threshold = CurrentNextLevelXP;
 while (XPAfter >= Threshold && LevelAfter < 100) {
  XPAfter -= Threshold;
  ++LevelAfter;
  Threshold = 100 + (LevelAfter - 1) * 55;
 }
 if (LevelAfter >= 100) XPAfter = 0;
 return {Granted, LevelAfter, LevelAfter - PlayerLevel,
   XPAfter, LevelAfter >= 100 ? 0 : Threshold};
}
constexpr FProjection Preview(int SalvageCost, int PlayerLevel,
                              int CurrentXP, int CurrentNextLevelXP) {
 return PreviewGain(Reward(SalvageCost, PlayerLevel), PlayerLevel, CurrentXP, CurrentNextLevelXP);
}
constexpr int DiscoveryReward(int Level) {
 return Level<1||Level>=100?0:100+2*(Level>20?Level-20:0);
}
constexpr FProjection PreviewDungeonDiscovery(int PlayerLevel, int CurrentXP, int CurrentNextLevelXP) {
 return PreviewGain(DiscoveryReward(PlayerLevel), PlayerLevel, CurrentXP, CurrentNextLevelXP);
}
} // namespace MoonfallQuestXP
