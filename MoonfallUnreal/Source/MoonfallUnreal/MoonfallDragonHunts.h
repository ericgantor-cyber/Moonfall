#pragma once
#include "MoonfallDragonProfiles.h"
#include "MoonfallDragonRewards.h"
#include <cstdint>
namespace MoonfallDragonHunts {
using FMask=std::uint64_t;
static_assert(MoonfallDragons::Count>0&&MoonfallDragons::Count<=62,"Hunt receipts must fit positive signed 64-bit save fields");
constexpr FMask AllBits=(FMask{1}<<MoonfallDragons::Count)-1;
constexpr FMask Bit(int Id){return Id>=0&&Id<MoonfallDragons::Count?FMask{1}<<Id:0;}
struct FLedger {
 FMask Discovered=0,Defeated=0,Accepted=0,Reported=0,Investigated=0,Crafted=0;
 int Equipped=-1;
 constexpr bool Valid() const {
  return !(Discovered&~AllBits)&&!(Defeated&~Discovered)&&!(Accepted&~AllBits)&&!(Reported&~(Accepted&Defeated))&&!(Investigated&~AllBits)&&!(Crafted&~Defeated)&&(Equipped==-1||(Bit(Equipped)&&(Crafted&Bit(Equipped))));
 }
 constexpr bool Discover(int Id) {
  const FMask B=Bit(Id);
  if(!Valid()||!B||(Discovered&B))return false;
  Discovered|=B;return true;
 }
 constexpr bool Defeat(int Id) {
  const FMask B=Bit(Id);
  if(!Valid()||!B||!(Discovered&B)||(Defeated&B))return false;
  Defeated|=B;return true;
 }
 // 0 available, 1 hunt, 2 return, 3 reported. Exploration before
 // accepting a contract remains valid; reporting never repeats a trophy.
 constexpr int QuestState(int Id) const {
  const FMask B=Bit(Id);
  if(!Valid()||!B)return -1;
  return Reported&B?3:!(Accepted&B)?0:Defeated&B?2:1;
 }
 // Objective kinds match the bounded runtime actor registry:
 // 0 warden, 1 clue, 2 dragon. No missing actor is treated as a waypoint.
 constexpr int Objective(int Id,bool Warden,bool Clue,bool Dragon) const {
  const int State=QuestState(Id);
  if(State==2)return Warden?0:-1;
  if(State!=1)return -1;
  if(!HasClue(Id)&&!HasDiscovery(Id)&&Clue)return 1;
  return Dragon?2:-1;
 }
 constexpr bool Accept(int Id) {
  if(QuestState(Id)!=0)return false;
  Accepted|=Bit(Id);return true;
 }
 constexpr bool Report(int Id) {
  if(QuestState(Id)!=2)return false;
  Reported|=Bit(Id);return true;
 }
 constexpr bool Investigate(int Id) {
  const FMask B=Bit(Id);
  if(!Valid()||!B||(Investigated&B))return false;
  Investigated|=B;return true;
 }
 constexpr bool ToggleEquip(int Id) {
  if(!HasCraft(Id))return false;
  Equipped=Equipped==Id?-1:Id;return true;
 }
 constexpr MoonfallDragonRewards::FBonuses EquippedBonus() const {
  return Valid()?MoonfallDragonRewards::Bonus(Equipped):MoonfallDragonRewards::FBonuses{};
 }
 constexpr bool HasCraft(int Id) const {return Valid()&&(Crafted&Bit(Id));}
 constexpr int Materials(int Id) const {
  const auto* R=MoonfallDragonRewards::Get(Id);
  if(!R||!HasDefeat(Id))return 0;
  return R->KillQuantity+((Reported&Bit(Id))?R->ReportQuantity:0)-(HasCraft(Id)?R->Cost:0);
 }
 constexpr bool Craft(int Id) {
  const auto* R=MoonfallDragonRewards::Get(Id);
  if(!R||!HasDefeat(Id)||HasCraft(Id)||Materials(Id)<R->Cost)return false;
  Crafted|=Bit(Id);return true;
 }
 constexpr bool HasClue(int Id) const {return Valid()&&(Investigated&Bit(Id));}
 constexpr int Clues() const {return Valid()?Count(Investigated):0;}
 constexpr bool HasDefeat(int Id) const {return Valid()&&(Defeated&Bit(Id));}
 constexpr bool HasDiscovery(int Id) const {return Valid()&&(Discovered&Bit(Id));}
 // Each first victory entitles exactly one unique trophy, derived from the
 // same receipt. This is a preview collection, not campaign equipment.
 constexpr const char* Trophy(int Id) const {
  return HasDefeat(Id)?MoonfallDragons::Profiles[Id].Relic:nullptr;
 }
 constexpr int Count(FMask Mask) const {
  int N=0;for(int I=0;I<MoonfallDragons::Count;++I)if(Mask&Bit(I))++N;return N;
 }
 constexpr int Victories() const {return Valid()?Count(Defeated):0;}
 constexpr int Sightings() const {return Valid()?Count(Discovered):0;}
};
// Merge old independent preview ledgers once. Receipts are sets, never additive
// quantities; conflicting equipped selections favor the designated primary ledger.
constexpr bool MergeLegacy(FLedger& Primary,const FLedger& Other) {
 if(!Primary.Valid()||!Other.Valid())return false;
 FLedger Joined{Primary.Discovered|Other.Discovered,Primary.Defeated|Other.Defeated,
  Primary.Accepted|Other.Accepted,Primary.Reported|Other.Reported,
  Primary.Investigated|Other.Investigated,Primary.Crafted|Other.Crafted,
  Primary.Equipped!=-1?Primary.Equipped:Other.Equipped};
 if(!Joined.Valid())return false;
 Primary=Joined;return true;
}
constexpr bool Verify() {
 FLedger L;
 return !L.Defeat(0)&&!L.Discover(-1)&&L.Discover(0)&&!L.Discover(0)
 &&L.Defeat(0)&&!L.Defeat(0)&&L.Victories()==1&&L.Sightings()==1&&L.Trophy(0)
 &&!L.Trophy(1)&&L.Valid();
}
static_assert(Verify(),"Hunt receipts must be ordered and unique");
}
