#pragma once
#include <cmath>

namespace MoonfallSocialContact
{
 // Ordinary rotation and priority cadence are independent. An urgent
 // messenger never consumes the ordinary resident's reserved turn.
 constexpr int SpeakerIndex(int Cursor,int Count){
  return Count>0?(Cursor>=0?Cursor%Count:0):0;
 }
 constexpr int NextSpeaker(int Selected,int Count){
  return Count>0?(SpeakerIndex(Selected,Count)+1)%Count:0;
 }
 constexpr bool PriorityPulse(unsigned Phase){return Phase%4u==0u;}
 constexpr unsigned NextPulse(unsigned Phase){return (Phase%4u+1u)%4u;}
 constexpr double ObstructedRetrySeconds=120.0;
 constexpr int ObstructionSlots=4;
 // Refresh an existing pair first, then prefer an expired/empty slot.
 // If all entries are active, evict the oldest, with stable slot order.
 inline int ObstructionSlot(const double (&FailedAt)[ObstructionSlots],
       const bool (&SameListener)[ObstructionSlots],double Now){
  if(!std::isfinite(Now)||Now<0.0)return -1;
  for(int I=0;I<ObstructionSlots;++I)if(SameListener[I])return I;
  int Oldest=0;
  for(int I=0;I<ObstructionSlots;++I){
   const double At=FailedAt[I];
   if(!std::isfinite(At)||At<0.0||At>Now||Now-At>=ObstructedRetrySeconds)return I;
   if(At<FailedAt[Oldest])Oldest=I;
  }
  return Oldest;
 }
 // Priority turns occur every 16 seconds. Skip one normal priority cycle
 // after finding no eligible recipient, but never block ordinary sharing.
 constexpr double UnroutableWarningRetrySeconds=20.0;
 inline bool DeferPriorityWarning(double Now,double FailedAt){
  return std::isfinite(Now)&&std::isfinite(FailedAt)&&FailedAt>=0.0
      &&Now>=FailedAt&&Now-FailedAt<UnroutableWarningRetrySeconds;
 }
 inline bool BlockedRecently(bool SameListener,double Now,double FailedAt,bool SpeakerStillNear,bool ListenerStillNear)
 {
  return SameListener&&SpeakerStillNear&&ListenerStillNear&&std::isfinite(Now)&&std::isfinite(FailedAt)
      &&FailedAt>=0.0&&Now>=FailedAt&&Now-FailedAt<ObstructedRetrySeconds;
 }
}
