#include "MoonfallVoiceDialoguePolicy.h"
#include "MoonfallNpcDialogueContext.h"
#include "../MoonfallUnreal/Plugins/MoonfallGemini/Source/MoonfallGemini/Public/MoonfallGeminiStatus.h"
#include "../MoonfallUnreal/Plugins/MoonfallGemini/Source/MoonfallGemini/Public/MoonfallGeminiIntelligence.h"
#include "../MoonfallUnreal/Plugins/MoonfallGemini/Source/MoonfallGemini/Public/MoonfallGeminiMedia.h"
#include <cassert>
#include <limits>
#include <string>
#include <cstdio>
int main(){
 using namespace MoonfallVoiceDialogue;
 assert(HitTextButton(220,40)&&!HitButton(220,40));
 assert(HitButton(30,40)&&!HitTextButton(30,40));
 assert(!HitTextButton(203,40)&&!HitTextButton(220,53));
 assert(IsSceneRequest("Look around!"));
 assert(IsSceneRequest("What do you see?"));
 assert(!IsSceneRequest("Do not look around"));
 assert(!IsSceneRequest("I said look around yesterday"));
 assert(!IsSceneRequest("look around 2"));
 using namespace MoonfallGeminiMedia;
 std::uint8_t Wav[WavHeaderBytes]{};
 assert(Header(Wav,3200));
 assert(Wav[0]=='R'&&Wav[8]=='W'&&Wav[36]=='d');
 assert(Wav[40]==128&&Wav[41]==12);
 assert(!Header(Wav,3199)&&!Header(Wav,MaxPcmBytes+2));
 assert(!ValidPcm(44100,1,16,3200));
 assert(!ValidPcm(16000,2,16,3200));
 assert(Topic("Goodbye!")==ETopic::Farewell);
 assert(Topic("Stop listening")==ETopic::Farewell);
 assert(Topic("Mute microphone")==ETopic::Farewell);
 assert(Topic("I heard goodbye")!=ETopic::Farewell);
 assert(Topic("Forget our conversation")==ETopic::Forget);
 assert(Topic("Do not forget our quest")==ETopic::Quest);
 assert(Topic("Do you remember me?")==ETopic::Recall);
 assert(Topic("Remember this conversation")==ETopic::SaveRecall);
 assert(Topic("Don't remember this conversation")!=ETopic::SaveRecall);
 for(int Code=1;Code<=7;++Code){
  assert(Rememberable(LoadTopic(Code)));
  assert(SavedTopic(LoadTopic(Code))==Code);
 }
 assert(LoadTopic(-1)==ETopic::Unknown&&LoadTopic(8)==ETopic::Unknown);
 assert(SavedTopic(ETopic::SaveRecall)==0&&SavedTopic(ETopic::Help)==0);
 assert(Topic("What can I ask?")==ETopic::Help);
 assert(Topic("Tell me more")==ETopic::FollowUp);
 assert(Topic("repeat")==ETopic::Repeat);
 assert(Topic("HELLO, any rumors?")==ETopic::News);
 // Conversational aliases must work without a model and precede keyword
 // routing (e.g. "doing" would otherwise incorrectly choose Work).
 assert(Topic("Good evening!")==ETopic::Greeting);
 assert(Topic("How have you been?")==ETopic::Mood);
 assert(Topic("What is new?")==ETopic::News);
 assert(Topic("Any jobs for me?")==ETopic::Quest);
 assert(Topic("Please continue")==ETopic::FollowUp);
 assert(Topic("I didn't hear you")==ETopic::Repeat);
 assert(Topic("Much appreciated")==ETopic::Thanks);
 assert(Topic("Turn off the microphone")==ETopic::Farewell);
 assert(Control("Stop listening 2")==ETopic::Unknown);
 assert(Control("2 forget our conversation")==ETopic::Unknown);
 assert(Control("remember this conversation +")==ETopic::Unknown);
 assert(Control("stop listening @")==ETopic::Unknown);
 assert(Control("\"goodbye\"")==ETopic::Unknown);
 assert(Control("stop\tlistening!")==ETopic::Farewell);
 assert(Control(std::string("goodbye\0",8))==ETopic::Unknown);
 assert(Control(std::string(512,'a'))==ETopic::Unknown);
 assert(Control(std::string(513,'a'))==ETopic::Unknown);
 FConversation Context;
 Context.Record(ETopic::Quest);
 for(auto T:{ETopic::Greeting,ETopic::Thanks,ETopic::Help,ETopic::Recall,ETopic::SaveRecall,ETopic::Repeat,ETopic::Unknown}){
  Context.Record(T);
  assert(Context.Resolve(ETopic::FollowUp)==ETopic::Quest);
 }
 Context.Record(ETopic::Mood);
 assert(Context.Resolve(ETopic::FollowUp)==ETopic::Mood);
 Context.Last=ETopic::Unknown;
 assert(Context.Resolve(ETopic::FollowUp)==ETopic::Unknown);
 assert(UseAI(ETopic::FollowUp,Context.Resolve(ETopic::FollowUp),true));
 assert(Topic("Who are you?")==ETopic::Identity);
 for(auto Q:{"What are your pronouns?","Which pronouns do you use?","How should I address you?"})assert(Topic(Q)==ETopic::Pronouns);
 for(auto Q:{"What is your gender?","Are you gay?","Are you transgender?","Are you nonbinary?","Are you asexual?"})assert(Topic(Q)==ETopic::PersonalIdentity);
 for(auto Q:{"Are you married?","Who is your partner?","Do you have a husband?"})assert(Topic(Q)==ETopic::Relationship);
 for(auto T:{ETopic::Pronouns,ETopic::PersonalIdentity,ETopic::Relationship}){
  assert(!Rememberable(T)&&SavedTopic(T)==0&&!UseAI(T,T,false));
 }
 using MoonfallNpcDialogueContext::PublicIdentity;
 using namespace MoonfallNpcDialogueContext;
 assert(ValidCourtship("",0)&&!ValidCourtship("",1));
 for(int Packed=0;Packed<4096;++Packed)for(int Agreement=0;Agreement<16;++Agreement){
  int Count=0;unsigned Active=0;bool StagesValid=true;
  for(int I=0;I<4;++I){const int S=(Packed>>(I*3))&7;StagesValid&=S<=4;if(S){++Count;Active|=1u<<I;}}
  const bool Valid=StagesValid&&(Count<=1||(Active&unsigned(Agreement))==Active);
  assert(ValidPolyLedger(Packed,Agreement)==Valid);
  for(int I=0;I<4;++I){
   const unsigned Required=Active|(1u<<I);
   assert(CanStartPartner(Packed,Agreement,I)==(Valid&&!(Active&(1u<<I))&&(Count==0||(Required&unsigned(Agreement))==Required)));
   assert(CanWithdrawAgreement(Packed,Agreement,I)==(Valid&&(Agreement&(1<<I))&&!(Count>1&&(Active&(1u<<I)))));
  }
 }
 assert(!ValidPolyLedger(-1,0)&&!ValidPolyLedger(0,16));
 for(int Slot=0;Slot<4;++Slot)for(int Stage=0;Stage<=4;++Stage)for(int Mask=0;Mask<8;++Mask){
  const int Stages=SetPartnerStage(0,Slot,Stage),Moments=Mask<<(3*Slot);
  assert(ValidMoments(Stages,Moments)==(Stage>=2||Mask==0));
  for(int M=0;M<3;++M){
   assert(CanShareMoment(Stages,Moments,Slot,M,30,true)==(Stage>=2&&!(Mask&(1<<M))));
   assert(!CanShareMoment(Stages,Moments,Slot,M,29,true)&&!CanShareMoment(Stages,Moments,Slot,M,30,false));
   assert(SharedMoments(RecordMoment(Moments,Slot,M),Slot)==(Mask|(1<<M)));
   assert(SharedMoments(ClearMoments(Moments,Slot),Slot)==0);
   assert(std::string_view(MomentReply(Slot,M)).size()>0);
  }
 }
 assert(!ValidMoments(0,-1)&&!ValidMoments(0,4096));
 for(int M=0;M<3;++M){
  assert(MomentDuration(M)>0&&std::string_view(MomentCue(M)).size()>0);
  assert(LiveMomentState(M,100,100,true)==ELiveMoment::Wait);
  assert(LiveMomentState(M,100,100+MomentDuration(M)-0.01,true)==ELiveMoment::Wait);
  assert(LiveMomentState(M,100,100+MomentDuration(M),true)==ELiveMoment::Complete);
  assert(LiveMomentState(M,100,200,false)==ELiveMoment::Cancel);
  assert(LiveMomentState(M,100,99,true)==ELiveMoment::Cancel);
 }
 for(int Slot=0;Slot<4;++Slot)for(int Stage=0;Stage<=4;++Stage)for(int M=3;M<=6;++M)for(int Trust=-1;Trust<=101;++Trust){
  const int NeedStage=M==3?1:M==4?2:M==5?(Slot==3?3:2):3;
  const int NeedTrust=M==3?20:M==4?30:M==5?45:60;
  const bool Expected=Stage>=NeedStage&&Trust>=NeedTrust&&Trust<=100;
  assert(CanRequestAffection(Slot,Stage,M,Trust,true,180.0*180.0)==Expected);
  assert(!CanRequestAffection(Slot,Stage,M,Trust,false,0));
  assert(!CanRequestAffection(Slot,Stage,M,Trust,true,180.0*180.0+1));
  assert(std::string_view(AffectionReply(Slot,M)).size()>0);
 }
 // Specific refusal reasons must preserve the same eligibility result.
 assert(AffectionBoundary(-1,4,3,100,true,0)==EAffectionBoundary::Unavailable);
 assert(AffectionBoundary(0,4,3,100,false,0)==EAffectionBoundary::Unsafe);
 assert(AffectionBoundary(0,4,3,100,true,32401)==EAffectionBoundary::TooFar);
 assert(AffectionBoundary(3,2,5,100,true,0)==EAffectionBoundary::NotReady);
 assert(AffectionBoundary(0,2,5,44,true,0)==EAffectionBoundary::LowTrust);
 assert(AffectionBoundary(0,2,5,45,true,0)==EAffectionBoundary::Welcome);
 assert(std::string_view(AffectionBoundaryReply(EAffectionBoundary::NotReady,3,5))!=
        std::string_view(AffectionBoundaryReply(EAffectionBoundary::NotReady,0,5)));
 assert(CourtshipPaceReady(-1,0));
 assert(!CourtshipPaceReady(100,100));
 assert(!CourtshipPaceReady(100,109.999));
 assert(CourtshipPaceReady(100,110));
 assert(!CourtshipPaceReady(100,99));
 assert(!CourtshipPaceReady(-2,100));
 assert(!CourtshipPaceReady(-1,std::numeric_limits<double>::infinity()));
 assert(!CourtshipPaceReady(std::numeric_limits<double>::quiet_NaN(),100));
 assert(!CanRequestAffection(-1,4,3,100,true,0));
 assert(!CanRequestAffection(0,4,7,100,true,0));
 assert(!CanRequestAffection(0,4,3,100,true,std::numeric_limits<double>::quiet_NaN()));
 assert(LiveMomentState(-1,100,200,true)==ELiveMoment::Cancel);
 assert(LiveMomentState(0,100,std::numeric_limits<double>::quiet_NaN(),true)==ELiveMoment::Cancel);
 assert(CourtshipSlot("Alden")==-1&&CourtshipSlot("Geargrin")==0);
 assert(SetPartnerStage(SetPartnerStage(0,0,4),1,2)==20);
 assert(ValidPolyLedger(20,3)&&!ValidPolyLedger(20,1));
 for(auto Id:{"Geargrin","Silverwatch","Mossfang","Birchroot"})for(int S=1;S<=4;++S)assert(ValidCourtship(Id,S));
 for(auto Id:{"Alden","Anvilkeeper","Starweaver","Duskveil","Leafwhisper",""})assert(!ValidCourtship(Id,1));
 for(int S=0;S<=4;++S)for(int B=-101;B<=101;++B){
  const int Need=S==0?15:S==1?30:S==2?60:80;
  assert(AdvanceCourtship(S,B,true,true)==(S<4&&B>=Need&&B<=100?S+1:S));
  assert(AdvanceCourtship(S,B,false,true)==S&&AdvanceCourtship(S,B,true,false)==S);
 }
 assert(std::string_view(PublicIdentity("Crossroads","Geargrin").Pronouns)=="I use they and them.");
 assert(std::string_view(PublicIdentity("Crossroads","Duskveil").Identity)=="I am a transgender woman and a lesbian.");
 assert(std::string_view(PublicIdentity("Crossroads","Starweaver").Identity)=="I am a lesbian.");
 assert(std::string_view(PublicIdentity("Crossroads","Silverwatch").Identity)=="I am bisexual.");
 assert(std::string_view(PublicIdentity("Crossroads","Leafwhisper").Identity)=="I am asexual.");
 assert(std::string_view(PublicIdentity("Crossroads","Alden").Relationship)=="Anvilkeeper is my husband.");
 assert(std::string_view(PublicIdentity("Crossroads","Anvilkeeper").Relationship)=="Alden is my husband.");
 assert(std::string_view(PublicIdentity("Other","Alden").Identity)==PublicIdentity("","").Identity);
 assert(std::string_view(PublicIdentity("Crossroads","Starweaver").Relationship)=="Duskveil is my wife.");
 assert(std::string_view(PublicIdentity("Crossroads","Duskveil").Relationship)=="Starweaver is my wife.");
 for(auto Q:{"Tell me about your life","Tell me about your partner","Tell me your story"})assert(Topic(Q)==ETopic::PersonalStory);
 using MoonfallNpcDialogueContext::PersonalStory;
 for(auto Id:{"Alden","Anvilkeeper","Starweaver","Duskveil","Geargrin","Silverwatch","Leafwhisper"})
  assert(std::string_view(PersonalStory("Crossroads",Id))!=PersonalStory("Other",Id));
 FConversation PersonalContext;
 FRecall PersonalRecall;
 for(auto T:{ETopic::Pronouns,ETopic::PersonalIdentity,ETopic::Relationship,ETopic::PersonalStory}){
  PersonalContext.Record(T);PersonalRecall.Observe(T);
  assert(PersonalContext.Resolve(ETopic::FollowUp)==T&&PersonalRecall.Last==ETopic::Unknown&&PersonalRecall.Topics==0&&SavedTopic(T)==0);
 }
 assert(Topic("HOW are you doing?!")==ETopic::Mood);
 assert(Topic("Are you all right?")==ETopic::Mood);
 assert(Topic("Where do you live?")==ETopic::Place);
 assert(Topic("What's happening?")==ETopic::News);
 assert(Topic("What are you up to?")==ETopic::Work);
 assert(Topic("What do you think of me?")==ETopic::Trust);
 for(auto Q:{"What do you think about the town?","What is your opinion on quests?","How do you feel about your work?","Do you believe the news?","Do you agree with your friend?","Would you rather live in another village?"}){
  assert(OpinionQuestion(Q));
  assert(Topic(Q)==ETopic::Unknown);
  assert(UseAI(Topic(Q),Topic(Q),false));
 }
 assert(!OpinionQuestion("I said what do you think about the town"));
 assert(!OpinionQuestion("What do you think about"));
 assert(Topic("Forget our conversation")==ETopic::Forget);
 assert(Topic("What is new?")==ETopic::News);
 assert(Topic("Anything I can do for you?")==ETopic::Quest);
 assert(Topic("Go on")==ETopic::FollowUp);
 assert(Topic("What else?")==ETopic::FollowUp);
 assert(Topic("What did you say?")==ETopic::Repeat);
 assert(Topic("Have we met before?")==ETopic::Recall);
 assert(Topic("Stop listening")==ETopic::Farewell);
 assert(Topic("Can I buy a sword?")==ETopic::Unknown);
 assert(NaturalQuestion("Do not tell me who you are")==ETopic::Unknown);
 assert(NaturalQuestion("Who are you and why are we here?")==ETopic::Unknown);
 assert(NaturalQuestion(std::string(512,'x'))==ETopic::Unknown);
 assert(NaturalQuestion(std::string(513,'x'))==ETopic::Unknown);
 assert(NaturalQuestion("  ")==ETopic::Unknown);
 assert(!UseAI(Topic("Who are you?"),ETopic::Identity,false));
 assert(!UseAI(Topic("Do you need help?"),ETopic::Quest,false));

 assert(Topic(std::string(513,'x'))==ETopic::Unknown);
 assert(Topic(std::string(512,'x'))==ETopic::Unknown);
 assert(Topic(std::string(512,' '))==ETopic::Unknown);
 for(int Code=1;Code<=7;++Code){
  assert(ValidRecallCode(Code)&&RecallLast(Code)==LoadTopic(Code));
  assert(RecallMask(Code)==TopicBit(LoadTopic(Code)));
 }
 for(unsigned Mask=1;Mask<=127;++Mask)for(int Last=1;Last<=7;++Last){
  const int Packed=RecallCode(LoadTopic(Last),Mask);
  if(Mask&TopicBit(LoadTopic(Last))){
   assert(ValidRecallCode(Packed)&&RecallMask(Packed)==Mask&&RecallLast(Packed)==LoadTopic(Last));
  }else assert(Packed==0);
 }
 assert(!ValidRecallCode(-1)&&!ValidRecallCode(0)&&!ValidRecallCode(8)&&!ValidRecallCode(1024)&&!ValidRecallCode(2048));
 assert(RecallCode(ETopic::News,128u)==0);
 assert(RecallMask(1025)==0&&RecallLast(1025)==ETopic::Unknown);
 FRecall A,B;
 A.Observe(ETopic::Quest);
 assert(B.Last==ETopic::Unknown&&A.Last==ETopic::Quest);
 for(int i=0;i<1200;++i)A.Observe(ETopic::News);
 assert(A.Visits==1000&&A.Last==ETopic::News);
 A.Observe(ETopic::Help);assert(A.Last==ETopic::News);
 FConversation C;C.Last=A.Last;
 assert(C.Resolve(ETopic::FollowUp)==ETopic::News);
 C.Record(ETopic::Help);assert(C.Last==ETopic::News);
 C={};assert(C.Resolve(ETopic::FollowUp)==ETopic::Unknown);
 assert(std::string_view(ResidentStyle("Guard"))!=ResidentStyle("Merchant"));
 assert(std::string_view(ResidentStyle("Innkeeper"))!=ResidentStyle("Scholar"));
 assert(std::string_view(MoodName(7))=="Loyal");
 assert(std::string_view(MoodName(-1))=="Unknown");
 for(int God=1;God<=4;++God){
  assert(std::string_view(DivineStyle(God)).size()>0);
  for(int Other=God+1;Other<=4;++Other)
   assert(std::string_view(DivineStyle(God))!=DivineStyle(Other));
 }
 assert(std::string_view(DivineStyle(0)).empty());
 assert(DivineQuestion("Tell me about Nyra").Kind==EDivineQuestion::Relative);
 assert(DivineQuestion("How is Dom?").Relative==4);
 assert(DivineQuestion("Do you know Zee?").Relative==1);
 assert(DivineQuestion("What about Morvella?").Relative==3);
 assert(DivineQuestion("Tell me about your family").Kind==EDivineQuestion::Family);
 assert(DivineQuestion("Who has fallen?").Kind==EDivineQuestion::Loss);
 assert(DivineQuestion("What is the council?").Kind==EDivineQuestion::Council);
 assert(DivineQuestion("Tell me about yourself").Kind==EDivineQuestion::Identity);
 assert(DivineQuestion("Who are you?").Kind==EDivineQuestion::Identity);
 assert(DivineQuestion("Introduce yourself").Kind==EDivineQuestion::Identity);
 assert(DivineQuestion("Tell me about Z and Nyra").Kind==EDivineQuestion::Family);
 assert(DivineQuestion("What is freedom?").Kind==EDivineQuestion::None);
 assert(DivineQuestion("Nyra").Kind==EDivineQuestion::None);
 assert(DivineQuestion(std::string(513,'a')).Kind==EDivineQuestion::None);
 assert(UseAI(ETopic::Unknown,ETopic::Unknown,false));
 assert(UseAI(ETopic::FollowUp,ETopic::News,true));
 assert(!UseAI(ETopic::FollowUp,ETopic::News,false));
 for(auto T:{ETopic::Quest,ETopic::Forget,ETopic::SaveRecall,ETopic::Farewell,ETopic::Repeat,ETopic::Help,ETopic::Trust})
  assert(!UseAI(T,T,true));
 assert(AIHistoryDrop(0)==0&&AIHistoryDrop(2)==0);
 assert(AIHistoryDrop(7)==0&&AIHistoryDrop(8)==1&&AIHistoryDrop(10)==3);
 using namespace MoonfallGeminiIntelligence;
 static_assert(AIHistoryTurns==HistoryTurns);
 assert(SelectModel(10,0,false,false,false)==EModel::Fast);
 assert(SelectModel(120,0,false,false,false)==EModel::Advanced);
 assert(SelectModel(10,3,false,false,false)==EModel::Advanced);
 assert(SelectModel(10,0,true,false,false)==EModel::Advanced);
 assert(SelectModel(10,0,false,true,false)==EModel::Advanced);
 assert(SelectModel(10,0,false,false,true)==EModel::Advanced);
 assert(OutputBudget(EModel::Advanced)==1024&&OutputBudget(EModel::Fast)==256);
 assert(FailureCount(3)==3&&SpeechCooldown(1)==15&&SpeechCooldown(2)==30&&SpeechCooldown(3)==60);
 assert(!SpeechReady(9.99,10)&&SpeechReady(10,10));
 assert(ModelCooldown(404)==300&&ModelCooldown(503)==60);
 assert(ModelCooldown(429)==0&&ModelCooldown(403)==0&&ModelCooldown(200)==0);
 assert(AvailableModel(EModel::Advanced,false)==EModel::Fast);
 assert(AvailableModel(EModel::Advanced,true)==EModel::Advanced);
 assert(!ValidAITextSize(0)&&ValidAITextSize(512)&&!ValidAITextSize(513));
 assert(!AIRequestExpired(34.9,10));
 assert(AIRequestExpired(35,10));
 assert(AIRequestExpired(9,10));
 assert(AIRequestExpired(std::numeric_limits<double>::quiet_NaN(),10));
 using S=EMoonfallGeminiStatus;
 assert(MoonfallGeminiPolicy::LocalHttpStatus(404)==S::ModelMissing);
 assert(MoonfallGeminiPolicy::LocalHttpStatus(429)==S::Busy);
 assert(MoonfallGeminiPolicy::LocalHttpStatus(503)==S::Busy);
 assert(MoonfallGeminiPolicy::LocalHttpStatus(408)==S::Timeout);
 assert(MoonfallGeminiPolicy::LocalHttpStatus(504)==S::Timeout);
 assert(MoonfallGeminiPolicy::LocalHttpStatus(500)==S::Unavailable);
 assert(MoonfallGeminiPolicy::Cooldown(S::RuntimeOffline)==10.0);
 assert(MoonfallGeminiPolicy::Cooldown(S::ModelMissing)==10.0);
 assert(!PlaybackExpired(69.9,10));
 assert(PlaybackExpired(70,10));
 assert(PlaybackExpired(9,10));
 assert(PlaybackExpired(std::numeric_limits<double>::quiet_NaN(),10));
 assert(!CanRearm(10.24,10,true));
 assert(!CanRearm(11,10,false));
 assert(CanRearm(10.25,10,true));
 assert(!CanRearm(9,10,true));
 assert(!CanRearm(10,std::numeric_limits<double>::infinity(),true));
 for(unsigned i=0;i<100;++i){
  for(unsigned n=1;n<32;++n)assert(VoiceSlot(i,n)<n);
  for(int m=0;m<8;++m)assert(VoiceRate(i,m)>=-2&&VoiceRate(i,m)<=2);
 }
 std::puts("Moonfall voice dialogue portable policy passed (not native microphone testing).");
}
