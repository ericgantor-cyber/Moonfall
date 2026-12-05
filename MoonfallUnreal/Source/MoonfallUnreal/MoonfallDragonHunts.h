#pragma once
#include "MoonfallDragonProfiles.h"
namespace MoonfallDragonHunts {
constexpr unsigned AllBits=(1u<<MoonfallDragons::Count)-1u;
constexpr unsigned Bit(int Id){return Id>=0&&Id<MoonfallDragons::Count?1u<<Id:0u;}
struct FLedger {
 unsigned Discovered=0,Defeated=0;
 constexpr bool Valid() const {
  return !(Discovered&~AllBits)&&!(Defeated&~Discovered);
 }
 constexpr bool Discover(int Id) {
  const unsigned B=Bit(Id);
  if(!Valid()||!B||(Discovered&B))return false;
  Discovered|=B;return true;
 }
 constexpr bool Defeat(int Id) {
  const unsigned B=Bit(Id);
  if(!Valid()||!B||!(Discovered&B)||(Defeated&B))return false;
  Defeated|=B;return true;
 }
 constexpr bool HasDefeat(int Id) const {return Valid()&&(Defeated&Bit(Id));}
 constexpr bool HasDiscovery(int Id) const {return Valid()&&(Discovered&Bit(Id));}
 // Each first victory entitles exactly one unique trophy, derived from the
 // same receipt. This is a preview collection, not campaign equipment.
 constexpr const char* Trophy(int Id) const {
  return HasDefeat(Id)?MoonfallDragons::Profiles[Id].Relic:nullptr;
 }
 constexpr int Count(unsigned Mask) const {
  int N=0;for(int I=0;I<MoonfallDragons::Count;++I)if(Mask&Bit(I))++N;return N;
 }
 constexpr int Victories() const {return Valid()?Count(Defeated):0;}
 constexpr int Sightings() const {return Valid()?Count(Discovered):0;}
};
constexpr bool Verify() {
 FLedger L;
 return !L.Defeat(0)&&!L.Discover(-1)&&L.Discover(0)&&!L.Discover(0)
 &&L.Defeat(0)&&!L.Defeat(0)&&L.Victories()==1&&L.Sightings()==1&&L.Trophy(0)
 &&!L.Trophy(1)&&L.Valid();
}
static_assert(Verify(),"Hunt receipts must be ordered and unique");
}
