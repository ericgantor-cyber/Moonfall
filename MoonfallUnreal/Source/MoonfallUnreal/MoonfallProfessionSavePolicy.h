#pragma once
#include "MoonfallProfessionLedger.h"
#include <cstdint>
#include <limits>

namespace MoonfallProfessionSavePolicy
{
 constexpr int CurrentVersion=5;
 constexpr bool FutureVersion(int Version) { return Version>CurrentVersion; }
 constexpr int WordCount(int Version) {
  return Version==1?MoonfallProfessionLedger::LegacyCount:
    Version==2?MoonfallProfessionLedger::RegionalCount:
    Version==3?MoonfallProfessionLedger::CraftCount:
    Version==4?MoonfallProfessionLedger::GuardianCount:
    Version==CurrentVersion?MoonfallProfessionLedger::Count:0;
 }
 constexpr bool CanAdvance(std::int64_t Sequence) {
  return Sequence>=0&&Sequence<std::numeric_limits<std::int64_t>::max();
 }
 constexpr bool ValidEnvelope(int Version,std::int64_t Sequence,int Slot,int Words) {
  return WordCount(Version)>0&&Words==WordCount(Version)&&Sequence>0
    &&(Slot==0||Slot==1)&&Sequence%2==Slot;
 }
 inline bool SameLedger(const int* Expected,int ExpectedCount,const int* Actual,int ActualCount) {
  if(!Expected||!Actual||ExpectedCount!=MoonfallProfessionLedger::Count||ActualCount!=ExpectedCount) return false;
  for(int I=0;I<ExpectedCount;++I) if(Expected[I]!=Actual[I]) return false;
  return true;
 }
}
