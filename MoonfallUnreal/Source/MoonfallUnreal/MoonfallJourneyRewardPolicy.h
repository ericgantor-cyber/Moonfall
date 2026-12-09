#pragma once
#include <array>
#include <cstdint>
#include <limits>
namespace MoonfallJourney {
enum class ETrack : unsigned { Hunts, Exploration, Crafting, Count };
struct FProgress {
 std::array<unsigned,3> Counts{};
 std::array<std::array<std::uint64_t,12>,3> CompletionIds{};
 std::uint8_t Claimed=0;
};
constexpr std::array<unsigned,3> Thresholds{{3,7,12}};
constexpr bool Valid(const FProgress& P) {
 if(P.Claimed & ~7u)return false;
 unsigned Eligible=0;
 for(unsigned I=0;I<3;++I){
  if(P.Counts[I]>Thresholds[2])return false;
  for(unsigned J=0;J<12;++J){
   const auto Id=P.CompletionIds[I][J];
   if((J<P.Counts[I])!=(Id!=0)||Id>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))return false;
   if(Id)for(unsigned K=0;K<J;++K)if(P.CompletionIds[I][K]==Id)return false;
  }
  for(unsigned M=0;M<3;++M)if(P.Counts[I]>=Thresholds[M])Eligible|=1u<<M;
 }
 if(P.Claimed&~Eligible)return false;
 return true;
}
// IDs must identify authoritative completions, stable across saves, scoped to the track.
// No wall clock or weekly reset: progression is available at the player's pace.
constexpr bool Record(FProgress& P,ETrack Track,std::uint64_t CompletionId) {
 const unsigned I=static_cast<unsigned>(Track);
 if(!Valid(P)||I>=3||!CompletionId||CompletionId>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())||P.Counts[I]>=Thresholds[2])return false;
 for(unsigned J=0;J<P.Counts[I];++J)if(P.CompletionIds[I][J]==CompletionId)return false;
 P.CompletionIds[I][P.Counts[I]++]=CompletionId;return true;
}
constexpr unsigned Unlocked(const FProgress& P) {
 if(!Valid(P))return 0;
 unsigned Mask=0;
 for(unsigned I=0;I<3;++I)
  for(unsigned Count:P.Counts)if(Count>=Thresholds[I]){Mask|=1u<<I;break;}
 return Mask;
}
constexpr unsigned Available(const FProgress& P) {
 return Unlocked(P)&~static_cast<unsigned>(P.Claimed);
}
// Prepare a candidate state; caller commits reward grant and save together.
// Never mutate the original state or issue inventory rewards here.
constexpr bool PrepareClaim(const FProgress& P,unsigned Milestone,FProgress& Out) {
 if(Milestone>=3||!(Available(P)&(1u<<Milestone)))return false;
 FProgress Next=P;
 Next.Claimed=static_cast<std::uint8_t>(Next.Claimed|(1u<<Milestone));
 Out=Next;return true;
}
}
