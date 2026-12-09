#pragma once
#include <array>
#include <cstdint>
namespace MoonfallJourney {
enum class ETrack : unsigned { Hunts, Exploration, Crafting, Count };
struct FProgress {
 std::array<unsigned,3> Counts{};
 std::uint8_t Claimed=0;
};
constexpr std::array<unsigned,3> Thresholds{{3,7,12}};
constexpr bool Valid(const FProgress& P) {
 if(P.Claimed & ~7u)return false;
 for(unsigned I=0;I<3;++I)if(P.Counts[I]>Thresholds[2])return false;
 return true;
}
// Caller must deduplicate authoritative activity completion IDs before recording.
// No wall clock or weekly reset: progression is available at the player's pace.
constexpr bool Record(FProgress& P,ETrack Track) {
 const unsigned I=static_cast<unsigned>(Track);
 if(!Valid(P)||I>=3||P.Counts[I]>=Thresholds[2])return false;
 ++P.Counts[I];return true;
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
