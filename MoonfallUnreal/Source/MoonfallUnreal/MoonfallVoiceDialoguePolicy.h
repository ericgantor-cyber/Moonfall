#pragma once
#include <string_view>
#include <initializer_list>
#include <cmath>
namespace MoonfallVoiceDialogue
{
 // Shared logical-pixel bounds for the microphone toggle in the NPC header.
 constexpr float ButtonWidth=190.f,ButtonHeight=16.f,ButtonLeft=12.f,ButtonTop=36.f;
 constexpr float TextButtonLeft=204.f,TextButtonWidth=44.f;
 constexpr bool HitTextButton(float X,float Y){return X>=TextButtonLeft&&X<=TextButtonLeft+TextButtonWidth&&Y>=ButtonTop&&Y<=ButtonTop+ButtonHeight;}
 constexpr bool HitButton(float X,float Y){
  return X>=ButtonLeft&&X<=ButtonLeft+ButtonWidth&&Y>=ButtonTop&&Y<=ButtonTop+ButtonHeight;
 }
 enum class ETopic { Unknown, Greeting, News, Work, Trust, Quest, Farewell, Identity, Place, Mood, Thanks, Repeat, FollowUp, Recall, Forget, Help, SaveRecall, Pronouns, PersonalIdentity, Relationship, PersonalStory };
 // Styles guide fictional speech only; never grant authority or change stats.
 constexpr const char* ResidentStyle(std::string_view Role){
  if(Role=="Guard")return "Direct, vigilant, restrained; prioritize safety.";
  if(Role=="Scout")return "Observant, practical, concise; distinguish rumor from fact.";
  if(Role=="Scholar")return "Curious, precise, thoughtful; admit gaps in knowledge.";
  if(Role=="Elder")return "Reflective, patient, measured.";
  if(Role=="Merchant"||Role=="Trader")return "Practical and conversational; never invent prices.";
  if(Role=="Innkeeper"||Role=="Cook")return "Hospitable, grounded, informal.";
  if(Role=="Blacksmith"||Role=="Tinker")return "Craft-focused, pragmatic, straightforward.";
  return "Grounded, conversational, consistent with current mood.";
 }
 constexpr const char* DivineStyle(int God){
  return God==1?"Z: solemn, enigmatic, measured; imagery of the void.":
      God==2?"Nyra: composed, dignified, perceptive; imagery of moon and eclipse.":
      God==3?"Morvella: grave, reflective, compassionate about loss; imagery of death.":
      God==4?"Dom: regal, commanding, proud; accepts disagreement without inventing threats.":"";
 }
 constexpr const char* MoodName(int Mood){
  switch(Mood){case 0:return "Calm";case 1:return "Uneasy";case 2:return "Afraid";
   case 3:return "Vigilant";case 4:return "Wary";case 5:return "Resentful";
   case 6:return "Warm";case 7:return "Loyal";default:return "Unknown";}
 }
 // Shared normalization for exact aliases. Reject digits, symbols and
 // non-ASCII bytes instead of silently dropping them into a control phrase.
 inline std::string_view NormalizePhrase(std::string_view Text,char (&Buffer)[512]){
  if(Text.empty()||Text.size()>sizeof(Buffer))return {};
  unsigned N=0;bool Gap=false;
  for(char C:Text){
   if(C>='A'&&C<='Z')C=char(C-'A'+'a');
   if(C>='a'&&C<='z'){
    if(Gap&&N)Buffer[N++]=' ';
    Buffer[N++]=C;Gap=false;
   }else if(C==' '||C=='\t'||C=='\r'||C=='\n'||C=='.'||C==','||C=='?'||C=='!'||C=='\''||C=='-')Gap=true;
   else return {};
  }
  return std::string_view(Buffer,N);
 }
 // Recognize common complete spoken questions even without a local model.
 // Only exact normalized phrases are aliases; action/control words are
 // deliberately excluded. Unknown questions retain the existing AI fallback.
 inline bool IsSceneRequest(std::string_view Text){
  char Buffer[512]{};
  const auto S=NormalizePhrase(Text,Buffer);
  return S=="look around"||S=="what do you see"||S=="describe what you see"||S=="show me what you see";
 }
 inline ETopic NaturalQuestion(std::string_view Text){
  char Buffer[512]{};
  const auto S=NormalizePhrase(Text,Buffer);
  if(S.empty())return ETopic::Unknown;
  if(S=="what are your pronouns"||S=="which pronouns do you use"||S=="how should i address you")return ETopic::Pronouns;
  if(S=="what is your gender"||S=="what is your sexual orientation"||S=="how do you identify"||S=="are you gay"||S=="are you transgender"||S=="are you queer"||S=="are you bisexual"||S=="are you nonbinary"||S=="are you asexual"||S=="are you a lesbian")return ETopic::PersonalIdentity;
  if(S=="are you married"||S=="do you have a partner"||S=="who is your partner"||S=="do you have a husband"||S=="do you have a wife"||S=="are you in a relationship")return ETopic::Relationship;
  if(S=="tell me about your life"||S=="tell me your story"||S=="what is your personal story"||S=="tell me about your partner"||S=="tell me about your marriage")return ETopic::PersonalStory;
  if(S=="who are you"||S=="who am i talking to"||S=="introduce yourself"||S=="what should i call you"||S=="may i know your name"||S=="what is your name")return ETopic::Identity;
  if(S=="how are you"||S=="how are you doing"||S=="are you okay"||S=="are you all right"||S=="how do you feel today"||S=="how have you been"||S=="how is your day")return ETopic::Mood;
  if(S=="where do you live"||S=="where are you from"||S=="where is your home"||S=="where do you call home")return ETopic::Place;
  if(S=="what s happening"||S=="what is happening"||S=="what have you heard"||S=="anything happening"||S=="what is new"||S=="what s new"||S=="heard anything lately"||S=="any trouble lately")return ETopic::News;
  if(S=="what do you do"||S=="what are you up to"||S=="what do you do here"||S=="what keeps you busy"||S=="what is your profession")return ETopic::Work;
  if(S=="do you like me"||S=="how do you see me"||S=="what do you think of me"||S=="are we friends"||S=="can you trust me")return ETopic::Trust;
  if(S=="need any help"||S=="do you need help"||S=="can i help you"||S=="anything i can do for you"||S=="any jobs for me"||S=="do you have a task for me"||S=="is there anything you need")return ETopic::Quest;
  if(S=="could you elaborate"||S=="go on"||S=="what else"||S=="keep talking"||S=="please continue"||S=="and then"||S=="tell me about that")return ETopic::FollowUp;
  if(S=="say that again"||S=="what did you say"||S=="could you say that again"||S=="i didn t hear you"||S=="can you repeat that")return ETopic::Repeat;
  if(S=="have we met before"||S=="do you know me"||S=="have you seen me before"||S=="do you remember our last talk")return ETopic::Recall;
  if(S=="good morning"||S=="good evening"||S=="good afternoon"||S=="nice to meet you")return ETopic::Greeting;
  if(S=="much appreciated"||S=="i appreciate it"||S=="thank you very much")return ETopic::Thanks;
  return ETopic::Unknown;
 }
 enum class EDivineQuestion { None, Identity, Family, Relative, Loss, Council };
 struct FDivineQuestion { EDivineQuestion Kind=EDivineQuestion::None; int Relative=0; };
 // Bounded word parsing, not name substrings. Multiple named gods are
 // handled by the family overview rather than attributing a claim to one.
 inline FDivineQuestion DivineQuestion(std::string_view Text){
  if(Text.empty()||Text.size()>512)return {};
  if(NaturalQuestion(Text)==ETopic::Identity)return {EDivineQuestion::Identity,0};
  unsigned Names=0;bool Ask=false,Family=false,Loss=false,Council=false,Self=false;
  char Word[32]{};unsigned Len=0;bool Long=false;
  const auto Finish=[&](){
   if(!Long&&Len){
    const std::string_view W(Word,Len);
    if(W=="z"||W=="zee"||W=="zed")Names|=1;
    if(W=="nyra")Names|=2;
    if(W=="morvella")Names|=4;
    if(W=="dom")Names|=8;
    if(W=="who"||W=="what"||W=="how"||W=="tell"||W=="know"||W=="about"||W=="relationship"||W=="feel"||W=="is"||W=="are")Ask=true;
    if(W=="family"||W=="kin"||W=="relatives"||W=="relationship"||W=="relationships")Family=true;
    if(W=="fallen"||W=="fell"||W=="defeated"||W=="loss"||W=="mourning"||W=="died")Loss=true;
    if(W=="council")Council=true;
    if(W=="yourself"||W=="identity"||W=="name")Self=true;
   }
   Len=0;Long=false;
  };
  for(char C:Text){
   if(C>='A'&&C<='Z')C=char(C-'A'+'a');
   if(C>='a'&&C<='z'){
    if(Len<sizeof(Word))Word[Len++]=C;else Long=true;
   }else Finish();
  }
  Finish();
  if(!Ask)return {};
  if(Names&&(Names&(Names-1))==0){
   int Id=1;while((Names>>=1)!=0)++Id;
   return {EDivineQuestion::Relative,Id};
  }
  if(Loss)return {EDivineQuestion::Loss,0};
  if(Family||Names)return {EDivineQuestion::Family,0};
  if(Council)return {EDivineQuestion::Council,0};
  if(Self)return {EDivineQuestion::Identity,0};
  return {};
 }
 constexpr unsigned AIHistoryTurns=8;
 constexpr unsigned AITextLimit=512;
 constexpr bool ValidAITextSize(unsigned Length){return Length>0&&Length<=AITextLimit;}
 constexpr unsigned AIHistoryDrop(unsigned Existing){return Existing>=AIHistoryTurns?Existing-AIHistoryTurns+1:0;}
 // Exact native commands and authoritative topics never go to the model.
 constexpr bool UseAI(ETopic Requested,ETopic Resolved,bool LastGenerated){
  return (Requested==ETopic::Unknown&&Resolved==ETopic::Unknown)
      ||(Requested==ETopic::FollowUp&&LastGenerated);
 }
 constexpr double AIRequestSeconds=25.0;
 inline bool AIRequestExpired(double Now,double Started){
  return !std::isfinite(Now)||!std::isfinite(Started)||Started<0.0||Now<Started||Now-Started>=AIRequestSeconds;
 }
 constexpr double MaxPlaybackSeconds=60.0;
 constexpr double PlaybackTailSeconds=0.25;
 inline bool PlaybackExpired(double Now,double Started){
  return !std::isfinite(Now)||!std::isfinite(Started)||Started<0.0||Now<Started||Now-Started>=MaxPlaybackSeconds;
 }
 inline bool CanRearm(double Now,double Completed,bool QueueEmpty){
  return QueueEmpty&&std::isfinite(Now)&&std::isfinite(Completed)&&Completed>=0.0
      &&Now>=Completed&&Now-Completed>=PlaybackTailSeconds;
 }
 // Lifecycle-changing controls must match a full, normalized phrase.
 // A question about forgetting or a quoted farewell must not stop or clear.
 inline ETopic Control(std::string_view Text){
  char Buffer[512]{};
  const auto S=NormalizePhrase(Text,Buffer);
  if(S.empty())return ETopic::Unknown;
  if(S=="goodbye"||S=="farewell"||S=="stop listening"||S=="stop microphone"||S=="mute microphone"||S=="good bye"||S=="please stop listening"||S=="turn off the microphone"||S=="end conversation")return ETopic::Farewell;
  if(S=="forget our conversation"||S=="forget our quest conversation"||S=="forget our previous conversation"||S=="forget what we talked about"||S=="forget our last conversation")return ETopic::Forget;
  if(S=="remember this conversation"||S=="save our conversation"||S=="remember our conversation")return ETopic::SaveRecall;
  if(S=="help"||S=="what can i ask"||S=="what can i say")return ETopic::Help;
  return ETopic::Unknown;
 }
 constexpr int VoiceRate(unsigned Identity,int Mood){
  // Stable variation, with softer pacing for wary/afraid residents.
  const int Base=int(Identity%3u)-1;
  const int Offset=(Mood==1||Mood==2||Mood==4||Mood==5)?-1:(Mood==6||Mood==7)?1:0;
  return Base+Offset;
 }
 constexpr unsigned VoiceSlot(unsigned Identity,unsigned Count){return Count?Identity%Count:0u;}
 constexpr unsigned RecallCapacity=64;
 constexpr bool PersonalTopic(ETopic T){return T==ETopic::Pronouns||T==ETopic::PersonalIdentity||T==ETopic::Relationship||T==ETopic::PersonalStory;}
 constexpr bool Rememberable(ETopic T){
  return T==ETopic::News||T==ETopic::Work||T==ETopic::Trust||T==ETopic::Quest
      ||T==ETopic::Identity||T==ETopic::Place||T==ETopic::Mood;
 }
 // Explicit stable save codes; do not serialize enum ordinals.
 constexpr int SavedTopic(ETopic T){
  switch(T){
   case ETopic::News:return 1;case ETopic::Work:return 2;
   case ETopic::Trust:return 3;case ETopic::Quest:return 4;
   case ETopic::Identity:return 5;case ETopic::Place:return 6;
   case ETopic::Mood:return 7;default:return 0;
  }
 }
 constexpr ETopic LoadTopic(int Code){
  switch(Code){
   case 1:return ETopic::News;case 2:return ETopic::Work;
   case 3:return ETopic::Trust;case 4:return ETopic::Quest;
   case 5:return ETopic::Identity;case 6:return ETopic::Place;
   case 7:return ETopic::Mood;default:return ETopic::Unknown;
  }
 }
 // Legacy codes 1..7 remain readable. Packed records use bit 10 as a
 // marker, bits 3..9 for the seven authored topics, bits 0..2 for last.
 constexpr unsigned TopicBit(ETopic T){const int Code=SavedTopic(T);return Code>0?1u<<(Code-1):0u;}
 constexpr bool ValidRecallCode(int Code){
  if(Code>=1&&Code<=7)return true;
  if(Code<1024||Code>2047)return false;
  const unsigned Last=unsigned(Code)&7u,Mask=(unsigned(Code)>>3)&127u;
  return Last>0&&(Mask&(1u<<(Last-1)))!=0;
 }
 constexpr int RecallCode(ETopic Last,unsigned Mask){
  const unsigned Bit=TopicBit(Last);
  return Bit&&Mask<=127u&&(Mask&Bit)?int(1024u|(Mask<<3)|unsigned(SavedTopic(Last))):0;
 }
 constexpr unsigned RecallMask(int Code){
  return !ValidRecallCode(Code)?0u:Code<=7?TopicBit(LoadTopic(Code)):(unsigned(Code)>>3)&127u;
 }
 constexpr ETopic RecallLast(int Code){return ValidRecallCode(Code)?LoadTopic(Code&7):ETopic::Unknown;}
 struct FRecall {
  ETopic Last=ETopic::Unknown;
  unsigned Visits=0;
  unsigned Topics=0;
  void Observe(ETopic T){
   if(!Rememberable(T))return;
   Last=T;
   Topics|=TopicBit(T);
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
   if(Rememberable(T)||PersonalTopic(T))Last=T;
   if(Turns<1000u)++Turns;
  }
 };
 // Explicit opinion requests take precedence over loose keyword matching.
 // Exact native questions and controls are still resolved first.
 inline bool OpinionQuestion(std::string_view Text){
  char Buffer[512]{};
  const auto S=NormalizePhrase(Text,Buffer);
  for(const auto Prefix:{std::string_view("what do you think about "),std::string_view("what do you think of "),std::string_view("what is your opinion on "),std::string_view("what is your opinion of "),std::string_view("how do you feel about "),std::string_view("do you believe "),std::string_view("do you agree with "),std::string_view("would you rather ")}){
   if(S.size()>Prefix.size()&&S.substr(0,Prefix.size())==Prefix)return true;
  }
  return false;
 }
 // Explicit tokens only: speech is never a gameplay command, trade,
 // purchase, quest acceptance, reputation change or arbitrary execution.
 inline ETopic Topic(std::string_view Text){
  if(Text.empty()||Text.size()>512)return ETopic::Unknown;
  const auto Cmd=Control(Text);
  if(Cmd!=ETopic::Unknown)return Cmd;
  const auto Natural=NaturalQuestion(Text);
  if(Natural!=ETopic::Unknown)return Natural;
  if(OpinionQuestion(Text))return ETopic::Unknown;
  char Word[32]{};
  unsigned Len=0;
  bool TooLong=false;
  unsigned Mask=0;
  const auto Finish=[&](){
   if(!TooLong&&Len){
    const std::string_view W(Word,Len);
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
