#include "MoonfallJourneyGearRewards.h"
namespace {
using namespace MoonfallJourney;
constexpr bool VerifyGearRewards(){
 FProgress P{};
 for(unsigned I=1;I<=3;++I)if(!Record(P,ETrack::Hunts,I))return false;
 FOffer Offer{0,12,BuildChoices(0,12,9)};
 FClaim Claim{};
 if(!ValidOffer(Offer,9)||ValidOffer(Offer,2))return false;
 if(PrepareReward(P,Offer,3,9,true,Claim)||PrepareReward(P,Offer,0,9,false,Claim))return false;
 FOffer Corrupt=Offer;Corrupt.Choices[1]=0;
 if(PrepareReward(P,Corrupt,0,9,true,Claim))return false;
 if(!PrepareReward(P,Offer,1,9,true,Claim)||Claim.ItemCode!=Offer.Choices[1]||P.Claimed!=0)return false;
 if(PrepareReward(Claim.Progress,Offer,0,9,true,Claim))return false;
 FOffer Locked{1,12,BuildChoices(1,12,9)};
 return !PrepareReward(P,Locked,0,9,true,Claim)&&Claim.ItemCode==Offer.Choices[1];
}
static_assert(VerifyGearRewards(),"Journey rewards must validate offers and preserve failed transactions");
}
