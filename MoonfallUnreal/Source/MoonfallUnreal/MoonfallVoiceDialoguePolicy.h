#pragma once
#include <string_view>
namespace MoonfallVoiceDialogue
{
 // Shared logical-pixel bounds for the microphone toggle in the NPC header.
 constexpr float ButtonWidth=190.f,ButtonHeight=16.f,ButtonLeft=12.f,ButtonTop=36.f;
 constexpr bool HitButton(float X,float Y){
  return X>=ButtonLeft&&X<=ButtonLeft+ButtonWidth&&Y>=ButtonTop&&Y<=ButtonTop+ButtonHeight;
 }
 enum class ETopic { Unknown, Greeting, News, Work, Trust, Quest, Farewell };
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
  if(Mask&2u)return ETopic::Quest;
  if(Mask&4u)return ETopic::News;
  if(Mask&8u)return ETopic::Work;
  if(Mask&16u)return ETopic::Trust;
  if(Mask&32u)return ETopic::Greeting;
  return ETopic::Unknown;
 }
}
