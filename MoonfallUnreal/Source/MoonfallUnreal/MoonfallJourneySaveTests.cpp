#include "MoonfallJourneySavePolicy.h"
namespace {
constexpr bool VerifyJourneySave(){
 using namespace MoonfallJourney;
 FProgress P{},Restored{};
 for(unsigned I=1;I<=3;++I)if(!Record(P,ETrack::Exploration,I))return false;
 FProgress Claimed{};
 if(!PrepareClaim(P,0,Claimed))return false;
 MoonfallJourneySave::FWords Words{};
 if(!MoonfallJourneySave::Encode(Claimed,Words))return false;
 if(!MoonfallJourneySave::Decode(1,Words.data(),40,Restored))return false;
 if(Restored.Claimed!=1||Restored.Counts[1]!=3||Record(Restored,ETrack::Exploration,1))return false;
 if(MoonfallJourneySave::Decode(2,Words.data(),40,Restored))return false;
 if(MoonfallJourneySave::Decode(1,Words.data(),39,Restored))return false;
 Words[17]=1;
 if(MoonfallJourneySave::Decode(1,Words.data(),40,Restored)||Restored.Claimed!=1)return false;
 return MoonfallJourneySave::Decode(0,nullptr,0,Restored)&&Restored.Claimed==0&&Restored.Counts[1]==0;
}
static_assert(VerifyJourneySave(),"Journey saves must round-trip and reject corrupt records");
}
