#pragma once
#include "MoonfallLivingWorldPolicy.h"
#include <string_view>
#include <cstdint>
namespace MoonfallNpcDialogueContext {
 // Stable fictional personality tendencies, independent of save state and
 // actor allocation order. They are not facts about relationships or lore.
 constexpr std::uint32_t IdentityHash(std::string_view Id){
  std::uint32_t H=2166136261u;
  for(unsigned char C:Id){H^=C;H*=16777619u;}
  return H;
 }
 constexpr const char* Outlook(std::string_view Id){
  if(Id.empty())return "consider different viewpoints";
  switch(IdentityHash(Id)%6u){
   case 0:return "values tradition and continuity";
   case 1:return "values curiosity and change";
   case 2:return "values compassion and cooperation";
   case 3:return "values independence and practical results";
   case 4:return "values fairness and responsibility";
   default:return "values caution and careful evidence";
  }
 }
 // Authored public self-descriptions of fictional adult Crossroads residents.
 // Never derive gender, attraction or partnerships from race, model or hash.
 struct FPublicIdentity {const char* Pronouns;const char* Identity;const char* Relationship;};
 constexpr FPublicIdentity PublicIdentity(std::string_view Settlement,std::string_view Id){
  if(Settlement=="Crossroads"){
   if(Id=="Alden")return {"I use he and him.","I am a gay man.","Anvilkeeper is my husband."};
   if(Id=="Anvilkeeper")return {"I use he and him.","I am a gay man.","Alden is my husband."};
   if(Id=="Starweaver")return {"I use she and her.","I am a lesbian.","Duskveil is my wife."};
   if(Id=="Duskveil")return {"I use she and her.","I am a transgender woman and a lesbian.","Starweaver is my wife."};
   if(Id=="Geargrin")return {"I use they and them.","I am nonbinary and pansexual.","I am open to getting to know someone."};
   if(Id=="Silverwatch")return {"I use she and her.","I am bisexual.","I am open to getting to know someone."};
   if(Id=="Mossfang")return {"I use he and him.","I am bisexual.","I am open to getting to know someone."};
   if(Id=="Birchroot")return {"I use they and them.","I am pansexual.","I am open to getting to know someone."};
   if(Id=="Leafwhisper")return {"I use they and them.","I am asexual.","I prefer to keep my love life private."};
  }
  return {"I have not shared my pronouns.","I prefer not to discuss my identity in those terms.","I prefer to keep my love life private."};
 }
 static_assert(std::string_view(PublicIdentity("Crossroads","Alden").Relationship)=="Anvilkeeper is my husband.");
 static_assert(std::string_view(PublicIdentity("Crossroads","Anvilkeeper").Relationship)=="Alden is my husband.");
 static_assert(std::string_view(PublicIdentity("Other","Alden").Identity)!="I am a gay man.");
 // Authored stories stay about the resident's own experience, not inferred
 // history or new quests. No relationship or reputation mutation.
 constexpr const char* PersonalStory(std::string_view Settlement,std::string_view Id){
  if(Settlement=="Crossroads"){
   if(Id=="Alden")return "After a long watch, I look forward to sharing a quiet supper with Anvilkeeper. His company makes this place home.";
   if(Id=="Anvilkeeper")return "Alden and I have different duties, but we make time for one another. I like hearing about his day while the forge cools.";
   if(Id=="Starweaver")return "Duskveil and I enjoy debating old manuscripts. We disagree often, but that is part of the joy of being together.";
   if(Id=="Duskveil")return "Starweaver knows how to make me laugh even when a difficult translation has kept me up all night. I treasure our quiet evenings.";
   if(Id=="Geargrin")return "I like repairing things that others have given up on. My work and my identity are both parts of who I am.";
   if(Id=="Silverwatch")return "I take pride in my duty and value people who are honest with me. Being bisexual is simply one part of my life.";
   if(Id=="Leafwhisper")return "I am asexual, and I value companionship and friendship. I find peace walking beneath the trees.";
  }
  return "I would rather keep my personal story to myself for now.";
 }
 static_assert(std::string_view(PublicIdentity("Crossroads","Starweaver").Relationship)=="Duskveil is my wife.");
 static_assert(std::string_view(PublicIdentity("Crossroads","Duskveil").Relationship)=="Starweaver is my wife.");
 // Explicit adult candidates welcome any hero gender; existing spouses are excluded.
 constexpr bool CourtshipCandidate(std::string_view Id){
  return Id=="Geargrin"||Id=="Silverwatch"||Id=="Mossfang"||Id=="Birchroot";
 }
 constexpr bool ValidCourtship(std::string_view Id,int Stage){
  return (Id.empty()&&Stage==0)||(CourtshipCandidate(Id)&&Stage>=1&&Stage<=4);
 }
 // Stable slot order is part of the save format. Relationship structure
 // is independent of sexual orientation and gender.
 constexpr int CourtshipSlots=4;
 constexpr const char* CourtshipId(int Slot){
  return Slot==0?"Geargrin":Slot==1?"Silverwatch":Slot==2?"Mossfang":Slot==3?"Birchroot":"";
 }
 constexpr int CourtshipSlot(std::string_view Id){
  for(int I=0;I<CourtshipSlots;++I)if(Id==CourtshipId(I))return I;
  return -1;
 }
 constexpr bool PolyWilling(int Slot){return Slot>=0&&Slot<CourtshipSlots;}
 constexpr int PartnerStage(int Packed,int Slot){return Slot>=0&&Slot<CourtshipSlots?(Packed>>(3*Slot))&7:0;}
 constexpr int SetPartnerStage(int Packed,int Slot,int Stage){
  return Slot>=0&&Slot<CourtshipSlots&&Stage>=0&&Stage<=4?(Packed&~(7<<(3*Slot)))|(Stage<<(3*Slot)):Packed;
 }
 constexpr unsigned ActivePartners(int Packed){
  unsigned Mask=0;for(int I=0;I<CourtshipSlots;++I)if(PartnerStage(Packed,I)>0)Mask|=1u<<I;return Mask;
 }
 constexpr int PartnerCount(int Packed){
  int Count=0;for(int I=0;I<CourtshipSlots;++I)if(PartnerStage(Packed,I)>0)++Count;return Count;
 }
 constexpr bool ValidPolyLedger(int Packed,int Agreement){
  if(Packed<0||Packed>4095||Agreement<0||Agreement>15)return false;
  for(int I=0;I<CourtshipSlots;++I)if(PartnerStage(Packed,I)>4||((Agreement&(1<<I))&&!PolyWilling(I)))return false;
  const unsigned Active=ActivePartners(Packed);
  return PartnerCount(Packed)<=1||(Active&unsigned(Agreement))==Active;
 }
 constexpr bool CanStartPartner(int Packed,int Agreement,int Slot){
  if(!ValidPolyLedger(Packed,Agreement)||Slot<0||Slot>=CourtshipSlots||PartnerStage(Packed,Slot)!=0)return false;
  const unsigned Required=ActivePartners(Packed)|(1u<<Slot);
  return PartnerCount(Packed)==0||(Required&unsigned(Agreement))==Required;
 }
 constexpr bool CanWithdrawAgreement(int Packed,int Agreement,int Slot){
  return ValidPolyLedger(Packed,Agreement)&&Slot>=0&&Slot<CourtshipSlots
      &&(Agreement&(1<<Slot))&&ValidPolyLedger(Packed,Agreement&~(1<<Slot));
 }
 // Three distinct shared conversations per candidate, separate from trust.
 constexpr int SharedMoments(int Packed,int Slot){return Slot>=0&&Slot<CourtshipSlots?(Packed>>(3*Slot))&7:0;}
 constexpr int MomentCount(int Mask){return (Mask&1)+((Mask>>1)&1)+((Mask>>2)&1);}
 constexpr int ClearMoments(int Packed,int Slot){return Slot>=0&&Slot<CourtshipSlots?Packed&~(7<<(3*Slot)):Packed;}
 constexpr bool ValidMoments(int Stages,int Moments){
  if(Moments<0||Moments>4095)return false;
  for(int I=0;I<CourtshipSlots;++I)if(PartnerStage(Stages,I)<2&&SharedMoments(Moments,I)!=0)return false;
  return true;
 }
 constexpr bool CanShareMoment(int Stages,int Moments,int Slot,int Moment,int Trust,bool Safe){
  return ValidMoments(Stages,Moments)&&Slot>=0&&Slot<CourtshipSlots&&Moment>=0&&Moment<3&&
    PartnerStage(Stages,Slot)>=2&&Trust>=30&&Trust<=100&&Safe&&!(SharedMoments(Moments,Slot)&(1<<Moment));
 }
 constexpr int RecordMoment(int Packed,int Slot,int Moment){
  return Slot>=0&&Slot<CourtshipSlots&&Moment>=0&&Moment<3?Packed|(1<<(3*Slot+Moment)):Packed;
 }
 // Live encounter duration is independent of frame rate; no timed button press.
 // Affection is a repeatable encounter, not a progression reward. Each
 // request must meet its own authored comfort and proximity conditions.
 constexpr bool IsAffection(int Moment){return Moment>=3&&Moment<=6;}
 enum class EAffectionBoundary { Unavailable, Unsafe, TooFar, NotReady, LowTrust, Welcome };
 constexpr EAffectionBoundary AffectionBoundary(int Slot,int Stage,int Moment,int Trust,bool Safe,double DistanceSquared){
  if(!PolyWilling(Slot)||!IsAffection(Moment)||Trust<0||Trust>100||Stage<0||Stage>4)
   return EAffectionBoundary::Unavailable;
  if(!Safe)return EAffectionBoundary::Unsafe;
  if(!(DistanceSquared>=0.0)||DistanceSquared>180.0*180.0)return EAffectionBoundary::TooFar;
  const int NeedStage=Moment==3?1:Moment==4?2:Moment==5?(Slot==3?3:2):3;
  const int NeedTrust=Moment==3?20:Moment==4?30:Moment==5?45:60;
  if(Stage<NeedStage)return EAffectionBoundary::NotReady;
  if(Trust<NeedTrust)return EAffectionBoundary::LowTrust;
  return EAffectionBoundary::Welcome;
 }
 constexpr bool CanRequestAffection(int Slot,int Stage,int Moment,int Trust,bool Safe,double DistanceSquared){
  return AffectionBoundary(Slot,Stage,Moment,Trust,Safe,DistanceSquared)==EAffectionBoundary::Welcome;
 }
 constexpr const char* AffectionBoundaryReply(EAffectionBoundary Boundary,int Slot,int Moment){
  switch(Boundary){
   case EAffectionBoundary::Unsafe:return "I need some space right now.";
   case EAffectionBoundary::TooFar:return "Let us talk a little closer first.";
   case EAffectionBoundary::NotReady:
    return Slot==3&&Moment==5?"I prefer to wait until we are committed before kissing.":"I am not ready for that kind of closeness.";
   case EAffectionBoundary::LowTrust:return "I would rather get to know you better first.";
   default:return "Not right now.";
  }
 }
 // Session pacing begins with the accepted request, even if it is cancelled.
 // Invalid or backwards clocks fail closed; -1 is the only unused sentinel.
 constexpr bool CourtshipPaceReady(double Last,double Now){
  return Now>=0.0&&Now<=1.0e12&&(Last==-1.0||(Last>=0.0&&Last<=Now&&Now-Last>=10.0));
 }
 static_assert(AffectionBoundary(3,2,5,100,true,0)==EAffectionBoundary::NotReady);
 static_assert(AffectionBoundary(0,2,5,44,true,0)==EAffectionBoundary::LowTrust);
 static_assert(AffectionBoundary(0,2,5,45,true,0)==EAffectionBoundary::Welcome);
 static_assert(CourtshipPaceReady(-1.0,0.0)&&!CourtshipPaceReady(5.0,14.99)&&CourtshipPaceReady(5.0,15.0));
 constexpr double MomentDuration(int Moment){return Moment==0?8.0:Moment==1?10.0:Moment==2?6.0:Moment==3?4.0:Moment==4?4.0:Moment==5?3.0:Moment==6?6.0:0.0;}
 enum class ELiveMoment { Cancel, Wait, Complete };
 constexpr ELiveMoment LiveMomentState(int Moment,double Started,double Now,bool Safe){
  const double Duration=MomentDuration(Moment);
  if(!Safe||Duration<=0.0||!(Started>=0.0)||!(Now>=Started)||Started>1.0e12||Now>1.0e12)return ELiveMoment::Cancel;
  return Now-Started>=Duration?ELiveMoment::Complete:ELiveMoment::Wait;
 }
 constexpr const char* MomentCue(int Moment){
  return Moment==0?"Relationship.Meal":Moment==1?"Relationship.Stargaze":Moment==2?"Relationship.Conversation":Moment==3?"Relationship.HoldHands":Moment==4?"Relationship.Hug":Moment==5?"Relationship.Kiss":Moment==6?"Relationship.Cuddle":"";
 }
 constexpr const char* MomentLabel(int Moment){
  return Moment==0?"Share a quiet meal":Moment==1?"Talk beneath the stars":Moment==2?"Share hopes for the future":Moment==3?"Hold hands":Moment==4?"Hug":Moment==5?"Kiss":Moment==6?"Cuddle":"";
 }
 constexpr const char* AffectionReply(int Slot,int Moment){
  constexpr const char* Lines[4][4]={
   {"Your hand feels comforting in mine.","I needed a warm hug today.","That was lovely.","I could stay here with you a little longer."},
   {"It is nice to be close to you.","Thank you for that hug.","I am glad we have this time together.","For once, I can relax with someone I trust."},
   {"I like holding your hand.","Come here, my dear.","You make me smile.","It is good to have a peaceful moment with you."},
   {"Let us enjoy this quiet moment together.","A hug can say so much.","I treasure the closeness we have built.","I feel at ease here beside you."}
  };
  return Slot>=0&&Slot<4&&IsAffection(Moment)?Lines[Slot][Moment-3]:"";
 }
 constexpr const char* MomentReply(int Slot,int Moment){
  constexpr const char* Lines[4][3]={
   {"A quiet meal is a welcome break from my workshop. I am glad you came.","Look at those stars. I wonder what marvelous mechanisms might explain their movements.","I hope to build something that lasts, with room in my life for the people I love."},
   {"Thank you for sharing this meal. It is good to be off duty for a moment.","The night sky is beautiful when I am not watching for danger.","I hope for a peaceful home and honest conversations with those I care for."},
   {"Good food and good company. I could get used to this.","The stars make our troubles feel a little smaller, do they not?","I want a future where I can protect my friends and still have time to enjoy life."},
   {"A shared meal reminds me to appreciate the simple things.","I have watched these stars for many evenings. Tonight feels special.","I hope our lives have room for growth, kindness and the freedom to choose our own paths."}
  };
  return Slot>=0&&Slot<4&&Moment>=0&&Moment<3?Lines[Slot][Moment]:"";
 }
 constexpr int AdvanceCourtship(int Stage,int Trust,bool Safe,bool Willing){
  if(!Safe||!Willing||Stage<0||Stage>=4||Trust<-100||Trust>100)return Stage;
  return Trust>=(Stage==0?15:Stage==1?30:Stage==2?60:80)?Stage+1:Stage;
 }
 constexpr const char* CourtshipLabel(int Stage){
  return Stage==1?"Mutual interest":Stage==2?"Dating":Stage==3?"Partners":Stage==4?"Married":"Single";
 }
 constexpr const char* CourtshipActionLabel(int Stage){
  return Stage==0?"Express romantic interest":Stage==1?"Share a personal moment":Stage==2?"Ask to become partners":Stage==3?"Propose marriage":"Share time together";
 }
 constexpr const char* Bond(int value){
  return value < -100 || value > 100 ? "unknown" : value<=-50?"deep distrust":value<=-15?"guarded":value>=50?"strong trust":value>=15?"friendly":"neutral";
 }
 constexpr const char* Danger(int value){
  return value<0||value>100?"unknown":value>=65?"high":value>=35?"elevated":"low";
 }
 constexpr const char* Contract(int value){
  return value==0?"not accepted":value==1?"active":value==2?"completed":"unknown";
 }
 constexpr const char* Memory(MoonfallWorldPolicy::ResidentMemory value){
  using M=MoonfallWorldPolicy::ResidentMemory;
  switch(value){
   case M::Declined:return "declined an earlier request";
   case M::Supplies:return "provided supplies";
   case M::EmergencyAid:return "provided emergency aid";
   case M::CommunityRelief:return "supported the settlement";
   case M::Threatened:return "threatened this resident";
   case M::ContractHelp:return "completed a favor";
   case M::ThreatenedButHelped:return "threatened this resident but also completed a favor";
   default:return "no recorded personal deed";
  }
 }
 static_assert(Bond(50)[0]=='s' && Bond(-50)[0]=='d' && Bond(101)[0]=='u');
 static_assert(Danger(65)[0]=='h' && Danger(35)[0]=='e' && Danger(-1)[0]=='u');
 static_assert(Contract(2)[0]=='c' && Contract(3)[0]=='u');
}
