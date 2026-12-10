#include "MoonfallSanctuarySeal.h"
#include "MoonfallLunarCombat.h"
#include "MoonfallLunarChampion.h"
#include "MoonfallLunarEquipment.h"
#include "MoonfallJourneySavePolicy.h"
#include <cassert>
#include <limits>
int main(){
 using namespace MoonfallSanctuarySeal;
 for(int R=0;R<6;++R){
  const int B=MoonfallChampionLegacy::Bit(R);
  assert(Solve(R,MoonfallChampionLegacy::RelicSchool(R),0,B,B));
  assert(!Solve(R,MoonfallChampionLegacy::RelicSchool(R),B,B,B));
  assert(BeaconOnline(R,B,B));
  assert(!BeaconOnline(R,B,0));
  int Opportunities=0;
  for(int P=R*12+12;P<=R*12+16;++P){
   auto W=MoonfallLivingSimulation::WeatherFor(R,P);
   if(IncursionEligible(R,P,-1,B,B,0,40,W,MoonfallLivingSimulation::EEvent::Patrol)){
    ++Opportunities;
    assert(!IncursionEligible(R,P,IncursionCycle(R,P),B,B,0,40,W,MoonfallLivingSimulation::EEvent::Patrol));
    assert(!IncursionEligible(R,P,-1,B,B,B,40,W,MoonfallLivingSimulation::EEvent::Patrol));
   }
  }
  assert(Opportunities>0);
 }
 // Test both ends of every warning window, including a full cycle wrap.
 for(int Cycle=0;Cycle<2;++Cycle)for(int R=0;R<6;++R){
  const float Start=static_cast<float>((Cycle*72+R*12+10)*360);
  assert(SurgeWarningSeconds(R,Start-1.f)==-1);
  assert(SurgeWarningSeconds(R,Start)==360);
  assert(SurgeWarningSeconds(R,Start+120.f)==240);
  assert(SurgeWarningSeconds(R,Start+359.5f)==1);
  assert(SurgeWarningSeconds(R,Start+360.f)==-1);
  assert(SurgeWarningSeconds((R+1)%6,Start)==-1);
 }
 assert(SurgeWarningSeconds(0,std::numeric_limits<float>::infinity())==-1);
 assert(SurgeWarningSeconds(0,std::numeric_limits<float>::quiet_NaN())==-1);
 assert(SurgeWarningSeconds(0,-1.f)==-1);
 assert(SurgeWarningSeconds(-1,3600.f)==-1);
 assert(SurgeWarningSeconds(6,3600.f)==-1);
 assert(MysteryComplete(63,63));
 assert(!MysteryComplete(62,63));
 // Exhaust every six-region saved mask combination, including impossible ownership.
 for(int Won=-1;Won<=64;++Won)for(int Paid=-1;Paid<=64;++Paid)for(int Seals=-1;Seals<=64;++Seals){
  const bool Good=Won>=0&&Won<=63&&Paid>=0&&Paid<=63&&Seals>=0&&Seals<=63
   &&(Paid&~Won)==0&&(Seals&~Paid)==0;
  for(int R=0;R<6;++R){
   const int B=MoonfallChampionLegacy::Bit(R);
   assert(Solve(R,MoonfallChampionLegacy::RelicSchool(R),Seals,Won,Paid)
    ==(Good&&(Paid&B)!=0&&(Seals&B)==0));
  }
 }
 using namespace MoonfallLivingSimulation;
 for(int R=0;R<6;++R){
  const int B=MoonfallChampionLegacy::Bit(R);
  const int P=R*12+12;
  assert(IncursionEligible(R,P,-1,B,B,0,40,EWeather::Clear,EEvent::Patrol));
  assert(!IncursionEligible(R,P,-2,B,B,0,40,EWeather::Clear,EEvent::Patrol));
  assert(!IncursionEligible(R,P,-1,B,B,0,40,static_cast<EWeather>(99),EEvent::Patrol));
  assert(!IncursionEligible(R,P,-1,B,B,0,40,EWeather::Storm,EEvent::Patrol));
  assert(!IncursionEligible(R,P,-1,B,B,0,101,EWeather::Clear,EEvent::Patrol));
  assert(!IncursionEligible(R,P,-1,B,B,0,-1,EWeather::Clear,EEvent::Patrol));
  assert(IncursionCycle(R,P+72)==IncursionCycle(R,P)+1);
  const int Extreme=std::numeric_limits<int>::max();
  assert(IncomingSurge(R,Extreme)==IncomingSurge(R,Extreme%LunarSurgeCycle));
  assert(NetworkPressure(Extreme,R,Extreme,B,B,false)==59);
  assert(NetworkPressure(std::numeric_limits<int>::min(),R,Extreme,B,B,false)==0);
 }
 assert(IncursionCycle(-1,12)==-1&&IncursionCycle(6,12)==-1);
 assert(IncursionCycle(0,-1)==-1);
 for(int R=0;R<6;++R){
  const int P=R*12+12;
  assert(MoonfallChampionLegacy::HuntOpportunity(10,2,0,R,P,EWeather::Clear));
  assert(!MoonfallChampionLegacy::HuntOpportunity(10,2,0,R,P,static_cast<EWeather>(99)));
  assert(!MoonfallChampionLegacy::HuntOpportunity(10,2,0,R,P,EWeather::Snow));
  assert(!MoonfallChampionLegacy::HuntOpportunity(9,2,0,R,P,EWeather::Clear));
  assert(!MoonfallChampionLegacy::HuntOpportunity(10,1,0,R,P,EWeather::Clear));
  assert(!MoonfallChampionLegacy::HuntOpportunity(10,2,MoonfallChampionLegacy::Bit(R),R,P,EWeather::Clear));
 }
 // A failed decode must never overwrite a live journey profile.
 MoonfallJourney::FProgress Live{};
 assert(MoonfallJourneySave::RecordLunarDiscovery(Live,0));
 MoonfallJourneySave::FWords Good{};
 assert(MoonfallJourneySave::Encode(Live,Good));
 for(int I=0;I<MoonfallJourneySave::WordCount;++I){
  auto Bad=Good;Bad[I]=-1;
  assert(!MoonfallJourneySave::Decode(MoonfallJourneySave::Version,Bad.data(),MoonfallJourneySave::WordCount,Live));
  MoonfallJourneySave::FWords After{};
  assert(MoonfallJourneySave::Encode(Live,After)&&After==Good);
 }
 assert(!MoonfallJourneySave::Decode(MoonfallJourneySave::Version,nullptr,MoonfallJourneySave::WordCount,Live));
 assert(!MoonfallJourneySave::Decode(99,Good.data(),MoonfallJourneySave::WordCount,Live));
 MoonfallJourneySave::FWords After{};
 assert(MoonfallJourneySave::Encode(Live,After)&&After==Good);
 // Reward preparation is transactional, and repeated completions cannot mint rewards.
 using namespace MoonfallJourney;
 FProgress Ledger{};
 FProgress Candidate=Live;
 assert(!PrepareClaim(Ledger,0,Candidate));
 MoonfallJourneySave::FWords CandidateWords{};
 assert(MoonfallJourneySave::Encode(Candidate,CandidateWords)&&CandidateWords==Good);
 assert(!Record(Ledger,static_cast<ETrack>(99),1));
 assert(!Record(Ledger,ETrack::Hunts,0));
 assert(!Record(Ledger,ETrack::Hunts,std::numeric_limits<std::uint64_t>::max()));
 for(unsigned I=1;I<=12;++I){
  assert(Record(Ledger,ETrack::Hunts,I));
  assert(!Record(Ledger,ETrack::Hunts,I));
  assert(Ledger.Counts[0]==I);
  const unsigned Expected=I>=12?7u:I>=7?3u:I>=3?1u:0u;
  assert(Unlocked(Ledger)==Expected);
 }
 assert(!Record(Ledger,ETrack::Hunts,13));
 assert(!PrepareClaim(Ledger,99,Candidate));
 for(unsigned M=0;M<3;++M){
  assert(PrepareClaim(Ledger,M,Candidate));
  assert((Ledger.Claimed&(1u<<M))==0);
  Ledger=Candidate;
  assert(!PrepareClaim(Ledger,M,Candidate));
 }
 assert(Available(Ledger)==0);
 MoonfallJourneySave::FWords ClaimedWords{};
 assert(MoonfallJourneySave::Encode(Ledger,ClaimedWords));
 FProgress Reloaded{};
 assert(MoonfallJourneySave::Decode(MoonfallJourneySave::Version,ClaimedWords.data(),MoonfallJourneySave::WordCount,Reloaded));
 assert(Available(Reloaded)==0&&Reloaded.Claimed==7);
 for(unsigned M=0;M<3;++M)assert(!PrepareClaim(Reloaded,M,Candidate));
}
