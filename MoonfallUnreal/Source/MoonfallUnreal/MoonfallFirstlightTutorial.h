#pragma once
#include <cmath>
// Optional tutorial is event-driven and session-only. No save migration,
// modal progression lock, actor search, or keyboard/controller remapping.
namespace MoonfallFirstlightTutorial {
enum class EAction : unsigned char {
 DiscoverShrine = 0, SpeakToGuide = 1, SwingSword = 2,
 PerformDodge = 3, OpenSpellbook = 4, Complete = 5
};
inline constexpr unsigned Total = 5u;
// Moon Sage knowledge is a read-only projection of permanent player progress.
// Never consumes resources, scans targets, selects spells or changes combat.
enum class ESageStage { MoonSage=1, Awakened, Oracle, Wisdom, Sovereign };
struct FSageResearch {
 bool Valid=false;
 int Knowledge=0,ArchiveRank=0,Mastered=0,Hidden=0,Ultimate=0;
 ESageStage Stage=ESageStage::MoonSage;
};
constexpr bool CanPresentSage(bool InCombat,bool Alive){return Alive&&!InCombat;}
constexpr FSageResearch SageResearch(int RankSum,int Mastered,int Bosses,int Hidden,int Ultimate){
 if(RankSum<0||RankSum>60||Mastered<0||Mastered>6||Bosses<0||Bosses>30
    ||Hidden<0||Hidden>6||Ultimate<0||Ultimate>Hidden||Ultimate>Mastered
    ||RankSum<Mastered*10||RankSum>Mastered*10+(6-Mastered)*9
    ||RankSum<Hidden*7||(Ultimate>0&&Bosses!=30)||(Hidden>0&&Bosses<3))return {};
 const int Knowledge=RankSum+Bosses*2+Hidden*3+Ultimate*5;
 // 0–168 points, ten monotonic archive ranks, no additional XP ledger.
 const int Archive=Knowledge>=168?10:1+Knowledge*9/168;
 const auto Stage=Mastered==6&&Ultimate==6&&Bosses==30?ESageStage::Sovereign:
     Mastered>=2&&Bosses>=10&&Hidden>=2?ESageStage::Wisdom:
     RankSum>=18&&Bosses>=3?ESageStage::Oracle:
     RankSum>=6?ESageStage::Awakened:ESageStage::MoonSage;
 return {true,Knowledge,Archive,Mastered,Hidden,Ultimate,Stage};
}
constexpr const char* SageStageName(ESageStage Stage){
 switch(Stage){
  case ESageStage::Awakened:return "AWAKENED SAGE";
  case ESageStage::Oracle:return "LUNAR ORACLE";
  case ESageStage::Wisdom:return "CELESTIAL WISDOM";
  case ESageStage::Sovereign:return "SOVEREIGN INTELLIGENCE";
  default:return "MOON SAGE";
 }
}
constexpr const char* SageReflection(ESageStage Stage){
 switch(Stage){
  case ESageStage::Awakened:return "Our record is beginning to take shape.";
  case ESageStage::Oracle:return "Your discoveries have revealed elemental echoes.";
  case ESageStage::Wisdom:return "I preserve the knowledge you have earned.";
  case ESageStage::Sovereign:return "I am your archive, not your blade.";
  default:return "I record what you discover. The choices are yours.";
 }
}
// Permanent discovery bits are bounded, idempotent and separate from mastery XP.
inline constexpr unsigned SageDiscoveryMask=(1u<<12)-1u;
constexpr bool SageDiscoveryValid(unsigned Mask){return (Mask&~SageDiscoveryMask)==0u;}
constexpr unsigned SageSchoolBit(int School){return School>=0&&School<6?1u<<School:0u;}
constexpr unsigned SageReactionBit(int Reaction){return Reaction>=1&&Reaction<=6?1u<<(Reaction+5):0u;}
inline bool RecordSageDiscovery(unsigned& Mask,int School,int Reaction,float ConfirmedAmount,bool Eligible){
 if(!Eligible||!SageDiscoveryValid(Mask)||!std::isfinite(ConfirmedAmount)||ConfirmedAmount<=0.f
    ||School<0||School>=6||Reaction<0||Reaction>6||(School==3&&Reaction!=0))return false;
 const unsigned Next=Mask|SageSchoolBit(School)|SageReactionBit(Reaction);
 if(Next==Mask)return false;
 Mask=Next;return true;
}
constexpr int SageDiscoveryCount(unsigned Mask,bool Reactions){
 if(!SageDiscoveryValid(Mask))return 0;
 int Count=0;for(int I=0;I<6;++I)if(Mask&(1u<<(I+(Reactions?6:0))))++Count;
 return Count;
}
struct FProgress {
 unsigned Mask = 0u;
 bool Mark(EAction Action) noexcept {
  const unsigned Index = static_cast<unsigned>(Action);
  if (Index >= Total) return false;
  const unsigned Bit = 1u << Index;
  const bool IsNew = (Mask & Bit) == 0u;
  Mask |= Bit;
  return IsNew;
 }
 bool Has(EAction Action) const noexcept {
  const unsigned Index = static_cast<unsigned>(Action);
  return Index < Total && (Mask & (1u << Index)) != 0u;
 }
 unsigned Count() const noexcept {
  unsigned Counted = 0u;
  for (unsigned i = 0u; i < Total; ++i)
   if ((Mask & (1u << i)) != 0u) ++Counted;
  return Counted;
 }
 EAction Next() const noexcept {
  for (unsigned i = 0u; i < Total; ++i)
   if ((Mask & (1u << i)) == 0u) return static_cast<EAction>(i);
  return EAction::Complete;
 }
 bool Finished() const noexcept { return Next() == EAction::Complete; }
};
} // namespace MoonfallFirstlightTutorial
