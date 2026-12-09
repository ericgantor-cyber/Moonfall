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
