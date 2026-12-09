#include "MoonfallJourneyRewardPolicy.h"
namespace {
using namespace MoonfallJourney;
constexpr bool VerifyJourney(){
 FProgress P{}, Next{};
 if(Available(P)||PrepareClaim(P,0,Next))return false;
 if(Record(P,ETrack::Count,1))return false;
 for(int I=0;I<3;++I)if(!Record(P,ETrack::Hunts,static_cast<unsigned>(I)+1))return false;
 if(Record(P,ETrack::Hunts,1)||Record(P,ETrack::Hunts,0))return false;
 FProgress Bad=P;Bad.Claimed=4;
 if(Valid(Bad))return false;
 Bad=P;Bad.CompletionIds[0][1]=1;
 if(Valid(Bad))return false;
 if(Available(P)!=1||!PrepareClaim(P,0,Next)||P.Claimed||Available(Next))return false;
 P=Next;
 for(int I=3;I<12;++I)if(!Record(P,ETrack::Hunts,static_cast<unsigned>(I)+1))return false;
 if(Record(P,ETrack::Hunts,13)||Available(P)!=6||PrepareClaim(P,0,Next))return false;
 if(!PrepareClaim(P,2,Next)||Available(Next)!=2)return false;
 P.Counts[1]=99;
 return !Valid(P)&&!Available(P)&&!Record(P,ETrack::Crafting,1);
}
static_assert(VerifyJourney(),"Journey rewards must be bounded and single-claim");
}
