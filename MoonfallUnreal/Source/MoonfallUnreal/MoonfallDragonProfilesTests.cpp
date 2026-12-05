#include "MoonfallDragonProfiles.h"
#include "MoonfallDragonHunts.h"
#include "MoonfallDragonTactics.h"
#include "MoonfallDragonBreath.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallDragonExpansionTest,"Moonfall.Combat.DragonExpansion",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallDragonExpansionTest::RunTest(const FString& Parameters) {
 using namespace MoonfallDragons;
 for(int Id=0;Id<Count;++Id) {
  const auto* P=Profile(Id);
  TestEqual(TEXT("Stable ID lookup"),Find(P->Id),Id);
  TestTrue(TEXT("Three distinct moves"),!Equal(P->Breath.Id,P->Flight.Id)&&!Equal(P->Breath.Id,P->Signature.Id)&&!Equal(P->Flight.Id,P->Signature.Id));
  TSet<FString> Moves;
  for(unsigned I=0;I<7;++I) {
   const auto* M=BehaviorMove(Id,EFlightMode::Grounded,I);
   TestTrue(TEXT("Valid grounded attack"),M&&ValidMove(*M));
   if(M)Moves.Add(FString(UTF8_TO_TCHAR(M->Id)));
  }
  TestTrue(TEXT("Diverse grounded attacks"),Moves.Num()>=6);
  for(unsigned I=0;I<2;++I) {
   const auto* M=BehaviorMove(Id,EFlightMode::Hovering,I);
   TestTrue(TEXT("Valid air attack"),M&&ValidMove(*M));
  }
 }
 TestTrue(TEXT("Invalid profile"),Profile(-1)==nullptr);
 TestTrue(TEXT("Invalid attack profile"),BehaviorMove(-1,EFlightMode::Grounded,0)==nullptr);
 TestFalse(TEXT("Healthy dragon can fly"),Wounded(.26f));
 TestTrue(TEXT("Wounded threshold"),Wounded(.25f));
 TestFalse(TEXT("Invalid ratio"),Wounded(std::numeric_limits<float>::quiet_NaN()));
 TestTrue(TEXT("Wounded dragon stays grounded"),NextMode(EFlightMode::Grounded,true)==EFlightMode::Grounded);
 TestTrue(TEXT("Healthy dragon repeats flight"),NextMode(EFlightMode::Grounded,false)==EFlightMode::TakingOff);
 TestTrue(TEXT("Landing cannot attack"),BehaviorMove(0,EFlightMode::Landing,0)==nullptr);
 TestTrue(TEXT("Grounded bite"),BehaviorMove(0,EFlightMode::Grounded,0)==&Bite);
 TestTrue(TEXT("Airborne breath"),BehaviorMove(0,EFlightMode::Hovering,0)==&Profiles[0].Breath);
 for(int Id=0;Id<Count;++Id) {
  const auto* T=MoonfallDragonTactics::Get(Id);
  TestTrue(TEXT("Species tactical profile"),T!=nullptr);
  for(float Range:{100.f,300.f,450.f}) {
   const int Slot=MoonfallDragonTactics::Pick(Id,EFlightMode::Grounded,Range,0,-1);
   const auto* Move=Slot>=0?BehaviorMove(Id,EFlightMode::Grounded,unsigned(Slot)):nullptr;
   TestTrue(TEXT("Reachable attack selected"),Move&&Range<=Move->Reach-20.f);
   const int Alternative=MoonfallDragonTactics::Pick(Id,EFlightMode::Grounded,Range,0,Slot);
   TestTrue(TEXT("Avoid repeating attack"),Alternative>=0&&Alternative!=Slot);
  }
  TestEqual(TEXT("No distant attack"),MoonfallDragonTactics::Pick(Id,EFlightMode::Hovering,10000.f,0,-1),-1);
  TestEqual(TEXT("No attack during takeoff"),MoonfallDragonTactics::Pick(Id,EFlightMode::TakingOff,100.f,0,-1),-1);
 }
 TestTrue(TEXT("Bone spends longer on ground than celestial"),MoonfallDragonTactics::Get(3)->GroundSeconds>MoonfallDragonTactics::Get(1)->GroundSeconds);
 TestTrue(TEXT("Blood prefers close combat"),MoonfallDragonTactics::Get(0)->PreferredRange<MoonfallDragonTactics::Get(6)->PreferredRange);
 for(int Id=0;Id<Count;++Id) {
  const auto* B=MoonfallDragonBreath::Get(Id);
  const auto* P=Profile(Id);
  TestTrue(TEXT("Breath profile valid"),B&&P);
  if(!B||!P)continue;
  TestTrue(TEXT("Pulse budget bounded"),B->Pulses>=3&&B->Pulses<=6);
  TestTrue(TEXT("Total damage budget"),FMath::IsNearlyEqual(MoonfallDragonBreath::PulseScale(*B)*B->Pulses,B->TotalScale));
  TestTrue(TEXT("Target in breath cone"),MoonfallDragonBreath::Inside(*B,100.f,P->Breath.Reach,1.f));
  TestFalse(TEXT("Exit cone"),MoonfallDragonBreath::Inside(*B,100.f,P->Breath.Reach,0.f));
  TestFalse(TEXT("Out of range"),MoonfallDragonBreath::Inside(*B,P->Breath.Reach+1.f,P->Breath.Reach,1.f));
  TestFalse(TEXT("Nonfinite distance"),MoonfallDragonBreath::Inside(*B,std::numeric_limits<float>::quiet_NaN(),P->Breath.Reach,1.f));
 }
 TestTrue(TEXT("Infernal has extended breath"),MoonfallDragonBreath::Get(5)->Pulses>MoonfallDragonBreath::Get(3)->Pulses);
 MoonfallDragonHunts::FLedger Hunts;
 for(int Id=0;Id<Count;++Id) {
  TestFalse(TEXT("No victory before discovery"),Hunts.Defeat(Id));
  TestTrue(TEXT("First sighting recorded"),Hunts.Discover(Id));
  TestFalse(TEXT("Duplicate sighting rejected"),Hunts.Discover(Id));
  TestTrue(TEXT("First victory recorded"),Hunts.Defeat(Id));
  TestFalse(TEXT("Duplicate trophy rejected"),Hunts.Defeat(Id));
  TestTrue(TEXT("Unique trophy available"),Hunts.Trophy(Id)!=nullptr);
 }
 TestEqual(TEXT("All hunt receipts"),Hunts.Victories(),Count);
 MoonfallDragonHunts::FLedger Contracts;
 TestTrue(TEXT("Accept hunt"),Contracts.Accept(0));
 TestEqual(TEXT("Unvisited lair directs to clue"),Contracts.Objective(0,true,true,true),1);
 TestEqual(TEXT("Missing clue still permits dragon hunt"),Contracts.Objective(0,true,false,true),2);
 TestEqual(TEXT("Missing hunt actors do not fabricate destination"),Contracts.Objective(0,true,false,false),-1);
 TestFalse(TEXT("No duplicate acceptance"),Contracts.Accept(0));
 TestFalse(TEXT("No early report"),Contracts.Report(0));
 TestTrue(TEXT("Discover"),Contracts.Discover(0));
 TestEqual(TEXT("Sighted dragon becomes objective"),Contracts.Objective(0,true,true,true),2);
 TestTrue(TEXT("Defeat"),Contracts.Defeat(0));
 TestEqual(TEXT("Return to warden"),Contracts.QuestState(0),2);
 TestEqual(TEXT("Defeat redirects to live warden"),Contracts.Objective(0,true,true,false),0);
 TestEqual(TEXT("Missing warden no marker"),Contracts.Objective(0,false,true,false),-1);
 TestTrue(TEXT("Report victory"),Contracts.Report(0));
 TestFalse(TEXT("No duplicate report"),Contracts.Report(0));
 TestEqual(TEXT("Completed"),Contracts.QuestState(0),3);
 const auto* Reward=MoonfallDragonRewards::Get(0);
 TestEqual(TEXT("Victory and turn-in materials"),Contracts.Materials(0),Reward->KillQuantity+Reward->ReportQuantity);
 TestTrue(TEXT("Craft unique relic"),Contracts.Craft(0));
 TestEqual(TEXT("Exact material consumption"),Contracts.Materials(0),Reward->KillQuantity+Reward->ReportQuantity-Reward->Cost);
 TestFalse(TEXT("Cannot duplicate crafted relic"),Contracts.Craft(0));
 TestFalse(TEXT("Cannot craft before victory"),Contracts.Craft(2));
 const MoonfallDragonHunts::FLedger CraftReload{Contracts.Discovered,Contracts.Defeated,Contracts.Accepted,Contracts.Reported,Contracts.Investigated,Contracts.Crafted};
 TestTrue(TEXT("Craft survives reload"),CraftReload.Valid()&&CraftReload.HasCraft(0)&&CraftReload.Materials(0)==Contracts.Materials(0));
 const MoonfallDragonHunts::FLedger InvalidCraft{0u,0u,0u,0u,0u,1u};
 TestFalse(TEXT("Reject craft without victory"),InvalidCraft.Valid());
 TestFalse(TEXT("Unowned relic cannot equip"),Contracts.ToggleEquip(2));
 TestTrue(TEXT("Equip owned relic"),Contracts.ToggleEquip(0));
 TestEqual(TEXT("Blood relic critical rating"),Contracts.EquippedBonus().Crit,350);
 TestTrue(TEXT("Discovery before acceptance"),Contracts.Discover(1)&&Contracts.Defeat(1)&&Contracts.Accept(1)&&Contracts.Report(1));
 TestTrue(TEXT("Craft another owned relic"),Contracts.Craft(1));
 TestTrue(TEXT("Switch relic"),Contracts.ToggleEquip(1));
 TestEqual(TEXT("No stacked crit"),Contracts.EquippedBonus().Crit,200);
 TestEqual(TEXT("Celestial mastery rating"),Contracts.EquippedBonus().Mastery,350);
 const MoonfallDragonHunts::FLedger EquippedReload{Contracts.Discovered,Contracts.Defeated,Contracts.Accepted,Contracts.Reported,Contracts.Investigated,Contracts.Crafted,Contracts.Equipped};
 TestTrue(TEXT("Equipped relic persists"),EquippedReload.Valid()&&EquippedReload.Equipped==1);
 TestTrue(TEXT("Unequip active relic"),Contracts.ToggleEquip(1));
 TestEqual(TEXT("Unequipped stats zero"),Contracts.EquippedBonus().Crit,0);
 const MoonfallDragonHunts::FLedger InvalidEquip{0u,0u,0u,0u,0u,0u,7};
 TestFalse(TEXT("Reject unowned equipped relic in save"),InvalidEquip.Valid());
 TestEqual(TEXT("Invalid ledger grants no bonuses"),InvalidEquip.EquippedBonus().Haste,0);
 TestEqual(TEXT("Completed quest no objective"),Contracts.Objective(0,true,true,true),-1);
 const MoonfallDragonHunts::FLedger RestoredContracts{Contracts.Discovered,Contracts.Defeated,Contracts.Accepted,Contracts.Reported};
 TestTrue(TEXT("Persist completed contracts"),RestoredContracts.Valid()&&RestoredContracts.QuestState(0)==3);
 const MoonfallDragonHunts::FLedger InvalidReport{1u,0u,1u,1u};
 TestFalse(TEXT("Reject report without victory"),InvalidReport.Valid());
 MoonfallDragonHunts::FLedger Lore;
 TestTrue(TEXT("Clue before accepting hunt"),Lore.Investigate(0));
 TestFalse(TEXT("Duplicate clue rejected"),Lore.Investigate(0));
 TestFalse(TEXT("Invalid clue rejected"),Lore.Investigate(Count));
 TestTrue(TEXT("Clue does not imply dragon sighting"),!Lore.HasDiscovery(0)&&Lore.HasClue(0));
 TestTrue(TEXT("Defeat without investigating remains allowed"),Lore.Discover(1)&&Lore.Defeat(1));
 const MoonfallDragonHunts::FLedger RestoredLore{Lore.Discovered,Lore.Defeated,Lore.Accepted,Lore.Reported,Lore.Investigated};
 TestTrue(TEXT("Clues survive snapshot"),RestoredLore.Valid()&&RestoredLore.HasClue(0)&&RestoredLore.Clues()==1);
 const MoonfallDragonHunts::FLedger InvalidLore{0u,0u,0u,0u,MoonfallDragonHunts::FMask{1}<<Count};
 TestFalse(TEXT("Reject corrupt clue mask"),InvalidLore.Valid());
 const MoonfallDragonHunts::FLedger Reloaded{Hunts.Discovered,Hunts.Defeated};
 TestTrue(TEXT("Reloaded hunt snapshot valid"),Reloaded.Valid());
 for(int Id=0;Id<Count;++Id)
  TestTrue(TEXT("Reloaded defeat and trophy preserved"),Reloaded.HasDefeat(Id)&&Reloaded.Trophy(Id)!=nullptr);
 const MoonfallDragonHunts::FLedger InvalidMask{MoonfallDragonHunts::FMask{1}<<Count,0u};
 const MoonfallDragonHunts::FLedger UnseenVictory{0u,1u};
 TestFalse(TEXT("Out-of-range discovery rejected"),InvalidMask.Valid());
 TestFalse(TEXT("Defeat without discovery rejected"),UnseenVictory.Valid());

 TestFalse(TEXT("Invalid hunt rejected"),Hunts.Discover(Count));
 auto Stage=EQuestStage::Discover;
 for(int I=0;I<5;++I) {
  TestFalse(TEXT("Premature reward"),CanGrantQuestReward(Stage,false));
  Stage=Advance(Stage,Stage);
 }
 TestTrue(TEXT("Completed quest reward"),CanGrantQuestReward(Stage,false));
 TestFalse(TEXT("Already granted"),CanGrantQuestReward(Stage,true));
 TestTrue(TEXT("Complete is terminal"),Advance(Stage,Stage)==EQuestStage::Complete);
 return true;
}
#endif
