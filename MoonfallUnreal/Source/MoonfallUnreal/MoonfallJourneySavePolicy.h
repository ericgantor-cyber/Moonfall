#pragma once
#include "MoonfallJourneyRewardPolicy.h"
#include <limits>
namespace MoonfallJourneySave {
constexpr int Version=1;
constexpr int WordCount=40;
using FWords=std::array<std::int64_t,WordCount>;
// Shrine IDs are stored in a validated append-only discovery ledger.
// Reserve 31..94 for one-based shrine ordinals, apart from dungeon IDs 1..30.
constexpr bool ReconcileShrines(MoonfallJourney::FProgress& Out,int Count){
 using namespace MoonfallJourney;
 if(!Valid(Out)||Count<0||Count>64)return false;
 FProgress P=Out;
 for(int I=1;I<=Count&&P.Counts[1]<Thresholds[2];++I)
  Record(P,ETrack::Exploration,static_cast<std::uint64_t>(30+I));
 Out=P;return true;
}
// Reserve IDs 95..100 for first witnessed lunar surges in each mainland region.
// Stable per region, not per storm or session; no save version changes.
constexpr bool RecordLunarDiscovery(MoonfallJourney::FProgress& P,int Region){
 return Region>=0&&Region<6&&MoonfallJourney::Record(P,MoonfallJourney::ETrack::Exploration,
    static_cast<std::uint64_t>(95+Region));
}
constexpr bool LunarDiscoveryContract(){
 MoonfallJourney::FProgress P{};
 if(!ReconcileShrines(P,2)||!RecordLunarDiscovery(P,0)||RecordLunarDiscovery(P,0)||
    RecordLunarDiscovery(P,-1)||RecordLunarDiscovery(P,6)||!RecordLunarDiscovery(P,5))return false;
 return P.Counts[1]==4&&P.CompletionIds[1][2]==95&&P.CompletionIds[1][3]==100;
}
static_assert(LunarDiscoveryContract(),"Lunar discoveries are unique and separate from shrine IDs");
// Recover authoritative lifetime progress for old or partially tracked saves.
// Preserve existing IDs and claimed milestones; never grant items during load.
constexpr bool ReconcileLifetime(MoonfallJourney::FProgress& Out,
 std::uint32_t Discovered,std::uint32_t Defeated,std::int64_t Crafts) {
 using namespace MoonfallJourney;
 constexpr std::uint32_t Mask=(1u<<30)-1u;
 if(!Valid(Out)||(Discovered&~Mask)||(Defeated&~Discovered)||Crafts<0)return false;
 FProgress P=Out;
 for(unsigned I=0;I<30;++I){
  if(Discovered&(1u<<I))Record(P,ETrack::Exploration,I+1);
  if(Defeated&(1u<<I))Record(P,ETrack::Hunts,I+1);
 }
 for(unsigned I=1;I<=Thresholds[2]&&static_cast<std::int64_t>(I)<=Crafts;++I)
  Record(P,ETrack::Crafting,I);
 Out=P;return true;
}
constexpr bool Encode(const MoonfallJourney::FProgress& P,FWords& Out) {
 if(!MoonfallJourney::Valid(P))return false;
 FWords W{};
 W[0]=P.Claimed;
 for(unsigned I=0;I<3;++I){
  W[1+I]=P.Counts[I];
  for(unsigned J=0;J<12;++J){
   const auto Id=P.CompletionIds[I][J];
   if(Id>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))return false;
   W[4+I*12+J]=static_cast<std::int64_t>(Id);
  }
 }
 Out=W;return true;
}
constexpr bool Decode(int V,const std::int64_t* W,int Count,MoonfallJourney::FProgress& Out) {
 if(V==0&&Count==0){Out={};return true;}
 if(V!=Version||Count!=WordCount||!W||W[0]<0||W[0]>7)return false;
 MoonfallJourney::FProgress P{};
 P.Claimed=static_cast<std::uint8_t>(W[0]);
 for(unsigned I=0;I<3;++I){
  if(W[1+I]<0||W[1+I]>12)return false;
  P.Counts[I]=static_cast<unsigned>(W[1+I]);
  for(unsigned J=0;J<12;++J){
   const auto Id=W[4+I*12+J];
   if(Id<0)return false;
   P.CompletionIds[I][J]=static_cast<std::uint64_t>(Id);
  }
 }
 if(!MoonfallJourney::Valid(P))return false;
 Out=P;return true;
}
}
