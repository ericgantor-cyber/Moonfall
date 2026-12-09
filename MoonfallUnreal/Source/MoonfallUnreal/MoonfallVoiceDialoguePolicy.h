#pragma once
#include <string_view>
namespace MoonfallVoiceDialogue
{
 // Shared logical-pixel bounds for the microphone toggle in the NPC header.
 constexpr float ButtonWidth=190.f,ButtonHeight=16.f,ButtonLeft=12.f,ButtonTop=36.f;
 constexpr bool HitButton(float X,float Y){
  return X>=ButtonLeft&&X<=ButtonLeft+ButtonWidth&&Y>=ButtonTop&&Y<=ButtonTop+ButtonHeight;
 }
 enum class ETopic { Unknown, Greeting, News, Work, Trust, Quest, Farewell, Identity, Place, Mood, Thanks, Repeat, FollowUp, Recall, Forget };
 constexpr int VoiceRate(unsigned Identity,int Mood){
  // Stable variation, with softer pacing for wary/afraid residents.
  const int Base=int(Identity%3u)-1;
  const int Offset=(Mood==1||Mood==2||Mood==4||Mood==5)?-1:(Mood==6||Mood==7)?1:0;
  return Base+Offset;
 }
 constexpr unsigned VoiceSlot(unsigned Identity,unsigned Count){return Count?Identity%Count:0u;}
 constexpr unsigned RecallCapacity=64;
 constexpr bool Rememberable(ETopic T){
  return T==ETopic::News||T==ETopic::Work||T==ETopic::Trust||T==ETopic::Quest
      ||T==ETopic::Identity||T==ETopic::Place||T==ETopic::Mood;
 }
 struct FRecall {
  ETopic Last=ETopic::Unknown;
  unsigned Visits=0;
  void Observe(ETopic T){
   if(!Rememberable(T))return;
   Last=T;
   if(Visits<1000u)++Visits;
  }
 };
 struct FConversation {
  ETopic Last=ETopic::Unknown;
  unsigned Turns=0;
  ETopic Resolve(ETopic Requested) const {
   return Requested==ETopic::FollowUp?Last:Requested;
  }
  void Record(ETopic T){
   if(T!=ETopic::Unknown&&T!=ETopic::Repeat&&T!=ETopic::Farewell&&T!=ETopic::FollowUp&&T!=ETopic::Thanks&&T!=ETopic::Recall&&T!=ETopic::Forget)Last=T;
   if(Turns<1000u)++Turns;
  }
 };
 // Explicit tokens only: speech is never a gameplay command, trade,
 // purchase, quest acceptance, reputation change or arbitrary execution.
 inline ETopic Topic(std::string_view Text){
  if(Text.empty()||Text.size()>512)return ETopic::Unknown;
  char Word[32]{};
  unsigned Len=0;
  bool TooLong=false;
  unsigned Mask=0;
  const auto Finish=[&](){
   if(!TooLong&&Len){
    const std::string_view W(Word,Len);
    if(W=="goodbye"||W=="farewell")Mask|=1u;
    if(W=="quest"||W=="contract"||W=="quests")Mask|=2u;
    if(W=="rumor"||W=="rumors"||W=="news"||W=="rumour"||W=="rumours")Mask|=4u;
    if(W=="work"||W=="job"||W=="doing"||W=="role"||W=="activity")Mask|=8u;
    if(W=="trust"||W=="reputation"||W=="friend")Mask|=16u;
    if(W=="hello"||W=="hi"||W=="greetings"||W=="hey")Mask|=32u;
    if(W=="name"||W=="identity"||W=="yourself")Mask|=64u;
    if(W=="town"||W=="settlement"||W=="village"||W=="where")Mask|=128u;
    if(W=="feel"||W=="feeling"||W=="mood")Mask|=256u;
    if(W=="thanks"||W=="thank")Mask|=512u;
    if(W=="repeat"||W=="again")Mask|=1024u;
    if(W=="more"||W=="elaborate")Mask|=2048u;
    if(W=="remember"||W=="recall")Mask|=4096u;
    if(W=="forget")Mask|=8192u;
   }
   Len=0;TooLong=false;
  };
  for(char C:Text){
   if(C>='A'&&C<='Z')C=char(C-'A'+'a');
   if(C>='a'&&C<='z'){
    if(Len<sizeof(Word))Word[Len++]=C;else TooLong=true;
   }else Finish();
  }
  Finish();
  if(Mask&1u)return ETopic::Farewell;
  if(Mask&8192u)return ETopic::Forget;
  if(Mask&4096u)return ETopic::Recall;
  if(Mask&2u)return ETopic::Quest;
  if(Mask&4u)return ETopic::News;
  if(Mask&8u)return ETopic::Work;
  if(Mask&16u)return ETopic::Trust;
  if(Mask&64u)return ETopic::Identity;
  if(Mask&128u)return ETopic::Place;
  if(Mask&256u)return ETopic::Mood;
  if(Mask&1024u)return ETopic::Repeat;
  if(Mask&2048u)return ETopic::FollowUp;
  if(Mask&512u)return ETopic::Thanks;
  if(Mask&32u)return ETopic::Greeting;
  return ETopic::Unknown;
 }
}
