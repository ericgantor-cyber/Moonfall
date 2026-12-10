#pragma once
#include "MoonfallJourneyRewardPolicy.h"
#include "MoonfallGearAdvisorPolicy.h"
namespace MoonfallJourney {
using FChoices=std::array<int,3>;
// Freeze the offer at unlock in the future save integration. Previewing or
// reopening the menu must never reroll a reward.
constexpr FChoices BuildChoices(unsigned Milestone,int Tier,int ActiveSlots) {
 using namespace MoonfallEquipmentLayout;
 if(Milestone>=3||Tier<1||Tier>25||!ValidFullActiveCount(ActiveSlots))return {};
 const int Quality=static_cast<int>(Milestone)+2;
 return {{EncodeFullItem(0,1,Quality,Tier),
          EncodeFullItem(1,2,Quality,Tier),
          EncodeFullItem(2,3,Quality,Tier)}};
}
struct FOffer {
 unsigned Milestone=3;
 int Tier=0;
 FChoices Choices{};
};
constexpr bool ValidOffer(const FOffer& Offer,int ActiveSlots) {
 const auto Expected=BuildChoices(Offer.Milestone,Offer.Tier,ActiveSlots);
 if(!Expected[0])return false;
 for(unsigned I=0;I<3;++I)
  if(Offer.Choices[I]!=Expected[I]||
    !MoonfallEquipmentLayout::CanOperateFull(Offer.Choices[I],ActiveSlots,
     MoonfallEquipmentLayout::EInventoryOperation::Equip))return false;
 return true;
}
struct FClaim {
 FProgress Progress{};
 int ItemCode=0;
};
// A successful preparation is not a grant. Publish only after inventory
// insertion and durable save succeed together; reject stale live progress.
constexpr bool PrepareReward(const FProgress& P,const FOffer& Offer,
 unsigned Choice,int ActiveSlots,bool HasBagSpace,FClaim& Out) {
 if(!HasBagSpace||Choice>=3||!ValidOffer(Offer,ActiveSlots))return false;
 FClaim Candidate{};
 if(!PrepareClaim(P,Offer.Milestone,Candidate.Progress))return false;
 Candidate.ItemCode=Offer.Choices[Choice];
 Out=Candidate;
 return true;
}
}
