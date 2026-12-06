#pragma once
#include <cmath>
#include <cstdint>
#include <string_view>
namespace MoonfallWorldPolicy {
inline int Clamp(int x,int lo,int hi){return x<lo?lo:(x>hi?hi:x);}
inline int Relationship(int current,int delta){return Clamp(Clamp(current,-100,100)+Clamp(delta,-100,100),-100,100);}
// Semantic facial/posture inputs only; never modify relationships or assets.
struct ExpressionSignal { const char* Face; const char* Body; float Weight; };
constexpr ExpressionSignal ResidentExpression(std::string_view reaction,std::string_view mood,bool alert){
 if(alert||mood=="Afraid"||mood=="Vigilant")return {"Concern","Alert",.85f};
 if(mood=="Hateful"||mood=="Resentful")return {"Frown","Guarded",.8f};
 if(reaction=="Jealous")return {"Frown","Withdrawn",.65f};
 if(reaction=="Annoyed")return {"Frown","Guarded",.7f};
 if(reaction=="Tense"||mood=="Uneasy"||mood=="Wary")return {"Tension","Guarded",.6f};
 if(reaction=="Concerned")return {"Concern","Attentive",.7f};
 if(reaction=="Disappointed")return {"Sadness","Withdrawn",.65f};
 if(reaction=="Reassured"||reaction=="Hopeful")return {"SoftSmile","Relaxed",.55f};
 if(reaction=="Pleased"||mood=="Loyal")return {"Smile","Open",.7f};
 if(reaction=="Comfortable"||mood=="Warm")return {"SoftSmile","Open",.45f};
 return {"","",0.f};
}
inline float ExpressionFade(double remaining){
 if(!std::isfinite(remaining)||remaining<=0.0)return 0.f;
 return static_cast<float>(remaining>=2.0?1.0:remaining/2.0);
}
static_assert(std::string_view(ResidentExpression("Pleased","Loyal",true).Body)=="Alert");
static_assert(std::string_view(ResidentExpression("Pleased","Hateful",false).Face)=="Frown");
static_assert(ResidentExpression("","Calm",false).Weight==0.f);
// Remember only a successfully shared, allowlisted activity; never infer events from trust.
constexpr bool IsRememberableSharedContext(std::string_view context){
 return context=="SharedMeal"||context=="Workplace"||context=="InnGathering"||context=="CommunityGathering"||context=="SharedInterest";
}
constexpr int SharedContextBit(std::string_view context){
 return context=="SharedMeal"?1:context=="Workplace"?2:context=="InnGathering"?4:context=="CommunityGathering"?8:context=="SharedInterest"?16:0;
}
constexpr int SharedContextCount(int mask){
 int count=0;for(int bit=1;bit<=16;bit*=2)if(mask&bit)++count;return count;
}
constexpr bool ValidSharedHistory(int count,int mask,int lastBit){
 if(count<0||count>255||mask<0||mask>31)return false;
 if(count==0)return mask==0&&lastBit==0;
 return lastBit>0&&(lastBit&(lastBit-1))==0&&(mask&lastBit)!=0&&SharedContextCount(mask)<=count;
}
constexpr int AdvanceSharedHistory(int count){return count<255?count+1:255;}
constexpr const char* RecallSharedHistory(int count,int mask,int mutual,bool ordinary,bool smallTalk,unsigned roll){
 if(!ordinary||!smallTalk||mutual<60||roll%8u!=0u||count<5||count>255||mask<=0||mask>31||SharedContextCount(mask)>count)return "";
 if(count>=8&&SharedContextCount(mask)>=3)return "Memory.LongHistory";
 if(SharedContextCount(mask)==1){
  if(mask==1)return "Memory.MealTradition";
  if(mask==2)return "Memory.WorkTradition";
  if(mask==4||mask==8)return "Memory.GatheringTradition";
  if(mask==16)return "Memory.InterestTradition";
 }
 return "";
}
constexpr const char* RecallSharedContext(std::string_view previous,int mutual,bool ordinary,bool smallTalk,unsigned roll){
 if(!ordinary||!smallTalk||mutual<25||roll%4u!=0u)return "";
 if(previous=="SharedMeal")return "Memory.Meal";
 if(previous=="Workplace")return "Memory.Work";
 if(previous=="InnGathering"||previous=="CommunityGathering")return "Memory.Gathering";
 if(previous=="SharedInterest")return "Memory.Interest";
 return "";
}
// Presentation only: dialogue follows an already resolved social context.
constexpr const char* PeerDialogueLine(std::string_view tone,std::string_view context,unsigned variant){
 const bool alt=variant%2u!=0u;
 if(context=="Memory.LongHistory")return alt?"We've shared quite a few moments, haven't we?":"Funny how many things we've ended up doing together.";
 if(context=="Memory.MealTradition")return alt?"Another meal together someday?":"We seem to have made a habit of sharing meals.";
 if(context=="Memory.WorkTradition")return alt?"The work seems to keep bringing us together.":"Back to our old routine, then?";
 if(context=="Memory.GatheringTradition")return alt?"We keep finding ourselves at the same gatherings.":"Another gathering would suit me.";
 if(context=="Memory.InterestTradition")return alt?"We never quite run out of things to discuss.":"Our familiar subject again, is it?";
 if(context=="Memory.Meal")return alt?"Remember when we shared a meal?":"We ought to share another meal sometime.";
 if(context=="Memory.Work")return alt?"We've worked together before, haven't we?":"Good to have someone around who knows the work.";
 if(context=="Memory.Gathering")return alt?"I enjoyed our last gathering.":"We should get together again sometime.";
 if(context=="Memory.Interest")return alt?"I remember talking about that interest of ours.":"We should pick up where we left off sometime.";
 if(context=="Warning")return alt?"Keep your eyes open. This is no idle rumor.":"Listen closely. This could matter.";
 if(context=="News"){
  if(tone=="Friend"||tone=="LoyalFriend")return alt?"Between friends, I wanted you to hear this first.":"I'd rather you heard it from me.";
  if(tone=="Reserved")return alt?"Make of it what you will.":"I thought you ought to know. Nothing more.";
  return alt?"Have a moment? There's news.":"Word has been going around.";
 }
 if(context=="Truce")return alt?"We could start again, slowly.":"Let's leave yesterday where it belongs.";
 if(context=="Avoidance")return alt?"I'll keep to my side of the road.":"Best we leave each other be.";
 if(context=="Disagreement"||context=="Rivalry")return alt?"That is not how I see it.":"We needn't agree on everything.";
 if(context=="FriendlyConflict")return alt?"You're a stubborn one, even for a friend.":"Fine, we'll argue over supper.";
 if(context=="Reconciliation")return alt?"Perhaps I judged too quickly.":"I'm willing to put that behind us.";
 if(context=="Disappointment")return alt?"I had hoped for more.":"Give me a little time.";
 if(context=="FriendlySupport"||context=="Solidarity")return alt?"You don't have to face it alone.":"I'll be here when you need me.";
 if(tone=="Romantic"&&context=="Love.SharedHistory")return alt?"All those moments together mean more to me than you know.":"I'm grateful for the life we're sharing.";
 if(tone=="Romantic"&&context=="Love.Tradition")return alt?"Even our little routines make me happy.":"I love the time we keep finding for each other.";
 if(tone=="Romantic"&&context=="Love")return alt?"Whatever tomorrow brings, I'm glad we're together.":"The best part of my day is finding you.";
 if(tone=="Romantic"&&context=="Flirt")return alt?"Is that smile meant for me?":"You're making it rather hard to concentrate.";
 if(context=="SharedMeal")return alt?"Pass the bread, would you?":"Good food makes the road feel shorter.";
 if(context=="Workplace")return alt?"You call that a long day? Mine started yesterday.":"Save me a seat when the work is done.";
 if(context=="CommunityGathering"||context=="InnGathering")return alt?"One more story before we turn in?":"The hearth's better with good company.";
 if(context=="SharedInterest")return alt?"Show me that again sometime.":"There's always more to learn.";
 if(tone=="Friend"||tone=="LoyalFriend")return alt?"The day's better with you around.":"Come by later. I'll put the kettle on.";
 if(tone=="Familiar")return alt?"You always did have a good tale.":"What trouble have you found today?";
 if(tone=="Reserved")return alt?"A quiet day would suit us both.":"I won't keep you long.";
 return alt?"Seems there's always another chore.":"Here's hoping the weather holds.";
}
static_assert(std::string_view(PeerDialogueLine("Romantic","Flirt",0))!=PeerDialogueLine("Polite","Flirt",0),"Romantic context requires romantic tone");
static_assert(std::string_view(PeerDialogueLine("Friend","Warning",0))==PeerDialogueLine("Reserved","Warning",0),"Urgency precedes relationship");
static_assert(std::string_view(PeerDialogueLine("Friend","Workplace",0))!=PeerDialogueLine("Friend","SharedMeal",0),"Context changes dialogue");
// Paired lines are presentation of the same verified exchange, not new AI turns.
// Keep the opening's variant aligned with both subsequent lines.
struct PeerReply { const char* Listener; const char* Closing; };
constexpr PeerReply PeerConversationReply(std::string_view tone,std::string_view context,unsigned variant){
 const bool alt=variant%2u!=0u;
 if(tone=="Romantic"||tone=="Hateful"||tone=="Rival")return {"",""};
 if(context=="SharedMeal")return alt?PeerReply{"Here you go. Still warm, too.","Much obliged."}:PeerReply{"And a full belly makes the next hill easier.","I'll drink to that."};
 if(context=="Workplace")return alt?PeerReply{"Then you're overdue for a rest.","Tell that to the work."}:PeerReply{"Only if you leave some room by the fire.","You've got a deal."};
 if(context=="CommunityGathering"||context=="InnGathering")return alt?PeerReply{"One more, but make it a good one.","You haven't heard the half of it."}:PeerReply{"Better than sitting out in the cold.","Stay a little longer, then."};
 if(context=="SharedInterest")return alt?PeerReply{"Of course. We'll find some time.","I'd like that."}:PeerReply{"Even the old hands find something new.","That's what keeps me at it."};
 if(context=="Memory.LongHistory")return alt?PeerReply{"More than I'd have expected.","Here's to the next one."}:PeerReply{"I'm glad we've had the chance.","So am I."};
 if(context=="Memory.MealTradition")return alt?PeerReply{"Save me a place.","Of course."}:PeerReply{"A fine habit, if you ask me.","One worth keeping."};
 if(context=="Memory.WorkTradition")return alt?PeerReply{"At least we know the routine.","That we do."}:PeerReply{"Seems so. We know how this goes.","Together, then."};
 if(context=="Memory.GatheringTradition")return alt?PeerReply{"Good company tends to find good company.","I'll see you at the next."}:PeerReply{"Me too.","We'll find another occasion."};
 if(context=="Memory.InterestTradition")return alt?PeerReply{"There's always something else to learn.","That's the spirit."}:PeerReply{"You know me well enough by now.","And I'm still curious."};
 if(context=="Memory.Meal")return alt?PeerReply{"I do. Good to sit down together.","We'll make time again."}:PeerReply{"I'd like that.","Then we'll find a table."};
 if(context=="Memory.Work")return alt?PeerReply{"We have, more than once perhaps.","Good to see you again."}:PeerReply{"It helps to know the company.","Agreed."};
 if(context=="Memory.Gathering")return alt?PeerReply{"So did I.","Here's to another."}:PeerReply{"When we have a quiet evening.","I'll look forward to it."};
 if(context=="Memory.Interest")return alt?PeerReply{"Yes, it was worth talking about.","Let's do it again."}:PeerReply{"I'd be glad to.","Another day, then."};
 if(context!="SmallTalk")return {"",""};
 if(tone=="Friend"||tone=="LoyalFriend")return alt?PeerReply{"Good to see you too, old friend.","Don't be a stranger."}:PeerReply{"I'll bring something to go with it.","Then I'll make enough for two."};
 if(tone=="Familiar")return alt?PeerReply{"Only the sort worth telling.","I'm listening."}:PeerReply{"A little less than yesterday, thankfully.","That's progress."};
 if(tone=="Reserved")return alt?PeerReply{"For once, we agree.","Then I'll leave you to it."}:PeerReply{"Fair enough.","Until another day."};
 return alt?PeerReply{"And never quite enough daylight.","We'll manage somehow."}:PeerReply{"The clouds look kind enough.","Let's hope they stay that way."};
}
static_assert(std::string_view(PeerConversationReply("Friend","News",0).Listener).empty());
static_assert(std::string_view(PeerConversationReply("Romantic","Love",1).Closing).empty());
static_assert(!std::string_view(PeerConversationReply("Friend","SmallTalk",0).Listener).empty());
// Ambient news earns modest familiarity, not forgiveness or automatic loyalty.
inline int AmbientTrustDelta(int score,int confidence,double elapsed){
 if(score<0||score>=30||confidence<56||confidence>100||!std::isfinite(elapsed)||elapsed<60.0)return 0;
 return 1;
}
// Shared activities can build stronger friendships than incidental small talk.
constexpr int CasualTrustDelta(int score,bool sharedActivity){
 const int cap=sharedActivity?65:25;
 return score<=-20||score>=cap?0:(sharedActivity&&score<cap-1?2:1);
}
static_assert(CasualTrustDelta(24,false)==1&&CasualTrustDelta(25,false)==0,"Small talk cap");
static_assert(CasualTrustDelta(63,true)==2&&CasualTrustDelta(64,true)==1&&CasualTrustDelta(65,true)==0,"Shared activity cap");
static_assert(CasualTrustDelta(-20,true)==0&&CasualTrustDelta(100,true)==0,"Hostility and existing loyalty protected");
// Stable ID-derived personality, independent of runtime FName table order.
constexpr std::uint32_t ResidentPersonalitySeed(std::string_view id){
 std::uint32_t hash=2166136261u;
 for(unsigned char ch:id){
  if(ch>='A'&&ch<='Z')ch=static_cast<unsigned char>(ch-'A'+'a');
  hash=(hash^ch)*16777619u;
 }
 return hash;
}
enum class Temperament { Balanced, Warm, Reserved, Patient, Proud, Dutiful };
struct Personality { Temperament Kind; float Courage; float Sociability; float Diligence; unsigned FrictionPeriod; int RepairStep; };
constexpr Personality PersonalityFor(std::uint32_t seed){
 switch(seed%6u){
  case 1:return {Temperament::Warm,.40f,.80f,.65f,24u,4};
  case 2:return {Temperament::Reserved,.30f,.35f,.75f,16u,2};
  case 3:return {Temperament::Patient,.45f,.65f,.70f,32u,4};
  case 4:return {Temperament::Proud,.55f,.50f,.70f,8u,1};
  case 5:return {Temperament::Dutiful,.50f,.45f,.90f,20u,3};
  default:return {Temperament::Balanced,.40f,.55f,.65f,16u,3};
 }
}
constexpr const char* TemperamentName(Temperament kind){
 switch(kind){
  case Temperament::Warm:return "Warm";
  case Temperament::Reserved:return "Reserved";
  case Temperament::Patient:return "Patient";
  case Temperament::Proud:return "Proud";
  case Temperament::Dutiful:return "Dutiful";
  default:return "Balanced";
 }
}
static_assert(ResidentPersonalitySeed("PipHearthfoot")==ResidentPersonalitySeed("piphearthfoot"),"Stable ASCII identity casing");
static_assert(PersonalityFor(4).RepairStep==1&&PersonalityFor(3).RepairStep==4,"Different reconciliation pace");
static_assert(PersonalityFor(1).Sociability>PersonalityFor(2).Sociability,"Social preferences differ");
static_assert(PersonalityFor(5).Diligence>PersonalityFor(0).Diligence,"Work preferences differ");
// Stable leisure interests use a separate hash dimension from temperament.
enum class Interest { Reading, Music, Gardening, Handcraft, Storytelling, Stargazing, Walking, Sketching };
struct InterestProfile { Interest Kind; const char* Name; const char* Activity; const char* Aspiration; bool Social; };
constexpr InterestProfile InterestFor(std::uint32_t seed){
 switch((seed/6u)%8u){
  case 1:return {Interest::Music,"Music","Practicing Music","I would like to learn enough songs to share them with others.",true};
  case 2:return {Interest::Gardening,"Gardening","Tending Plants","I hope to grow something beautiful in even the smallest patch of earth.",false};
  case 3:return {Interest::Handcraft,"Handcraft","Practicing Handcraft","I would like to make something with my own hands that lasts.",false};
  case 4:return {Interest::Storytelling,"Storytelling","Sharing Stories","I hope to remember the stories that would otherwise be forgotten.",true};
  case 5:return {Interest::Stargazing,"Stargazing","Watching the Sky","I want to learn the patterns in the night sky.",false};
  case 6:return {Interest::Walking,"Walking","Taking a Leisure Break","I hope to discover more of the world beyond familiar roads.",false};
  case 7:return {Interest::Sketching,"Sketching","Sketching","I would like to fill a notebook with places worth remembering.",false};
  default:return {Interest::Reading,"Reading","Reading for Pleasure","I hope to read more of the books I have heard about.",false};
 }
}
constexpr bool LeisureWindow(float hour,unsigned seed,bool safe,bool ordinaryRole,bool idle){
 return safe&&ordinaryRole&&idle&&hour>=19.f&&hour<22.f&&
     (static_cast<unsigned>((hour-19.f)*2.f)+seed%3u)%3u!=0u;
}
// Stable daily choice, independent of actor tick frequency or spawn order.
constexpr unsigned PersonalChoiceRoll(std::uint32_t seed,unsigned day,unsigned purpose){
 std::uint32_t value=seed^(day*0x9e3779b9u)^(purpose*0x85ebca6bu);
 value^=value>>16;value*=0x7feb352du;value^=value>>15;value*=0x846ca68bu;value^=value>>16;
 return value%100u;
}
enum class LeisureChoice { Preferred, Alternate, Quiet };
constexpr LeisureChoice ChooseLeisure(Personality profile,unsigned roll){
 const unsigned choice=roll%100u;
 const unsigned quiet=profile.Kind==Temperament::Reserved?30u:15u;
 return choice<quiet?LeisureChoice::Quiet:choice<quiet+20u?LeisureChoice::Alternate:LeisureChoice::Preferred;
}
constexpr InterestProfile DailyInterest(std::uint32_t seed,unsigned day){
 return ChooseLeisure(PersonalityFor(seed),PersonalChoiceRoll(seed,day,1u))==LeisureChoice::Alternate
     ?InterestFor(seed+6u):InterestFor(seed);
}
// A stable personal ambition influences discretionary choices without
// pretending that an intention alone completes an objective.
enum class Ambition { MasterCraft, BuildCommunity, Explore, Learn, SeekPeace, EarnRespect };
struct AmbitionProfile { Ambition Kind; const char* Name; const char* Dialogue; };
constexpr AmbitionProfile AmbitionFor(std::uint32_t seed){
 switch((seed/48u)%6u){
 case 1:return {Ambition::BuildCommunity,"Build Community","I want to build a circle of people who can depend on each other."};
 case 2:return {Ambition::Explore,"Explore","I hope to see more of the world when the roads are safe."};
 case 3:return {Ambition::Learn,"Learn","I want to understand more than I did yesterday."};
 case 4:return {Ambition::SeekPeace,"Seek Peace","I would like a peaceful life with time to think."};
 case 5:return {Ambition::EarnRespect,"Earn Respect","I hope my work will earn the respect of those around me."};
 default:return {Ambition::MasterCraft,"Master Craft","I want to become truly skilled at something of my own."};
 }
}
constexpr LeisureChoice AmbitionLeisure(std::uint32_t seed,unsigned day){
 const unsigned roll=PersonalChoiceRoll(seed,day,4u);
 const auto goal=AmbitionFor(seed).Kind;
 if(goal==Ambition::SeekPeace&&roll<35u)return LeisureChoice::Quiet;
 if((goal==Ambition::MasterCraft||goal==Ambition::EarnRespect)&&roll<30u)return LeisureChoice::Preferred;
 if((goal==Ambition::Explore||goal==Ambition::Learn)&&roll<30u)return LeisureChoice::Alternate;
 return ChooseLeisure(PersonalityFor(seed),PersonalChoiceRoll(seed,day,1u));
}
constexpr InterestProfile AmbitionDailyInterest(std::uint32_t seed,unsigned day){
 return AmbitionLeisure(seed,day)==LeisureChoice::Alternate?InterestFor(seed+6u):InterestFor(seed);
}
static_assert(AmbitionFor(0).Kind==Ambition::MasterCraft&&AmbitionFor(48).Kind==Ambition::BuildCommunity,"Independent stable ambition dimension");
static_assert(AmbitionFor(288).Kind==Ambition::MasterCraft,"Bounded ambition catalog");
static_assert(AmbitionFor(192).Kind==Ambition::SeekPeace,"Quiet life ambition");
constexpr bool WantsEveningInn(Personality profile,unsigned roll){
 const unsigned chance=static_cast<unsigned>(25.f+profile.Sociability*65.f);
 return roll%100u<chance;
}
constexpr bool WantsEveningDrink(Personality profile,unsigned roll){
 const unsigned chance=profile.Kind==Temperament::Dutiful?25u:profile.Kind==Temperament::Warm?55u:40u;
 return roll%100u<chance;
}
// Resolve the same daily evening choice in the station allocator and the NPC
// routine so a reluctant resident is never nominated as an event performer.
enum class EveningChoice { StayHome, Socialize, Drink };
constexpr EveningChoice DailyEveningChoice(std::uint32_t seed,unsigned day,bool scheduledDrink){
 const auto profile=PersonalityFor(seed);
 const auto goal=AmbitionFor(seed).Kind;
 const unsigned roll=PersonalChoiceRoll(seed,day,2u);
 // Personal goals shift the odds without making attendance compulsory.
 const unsigned adjusted=goal==Ambition::BuildCommunity?(roll>15u?roll-15u:0u):
     goal==Ambition::SeekPeace?(roll<85u?roll+15u:99u):roll;
 if(!WantsEveningInn(profile,adjusted))return EveningChoice::StayHome;
 if(scheduledDrink&&WantsEveningDrink(profile,PersonalChoiceRoll(seed,day,3u)))return EveningChoice::Drink;
 return EveningChoice::Socialize;
}
constexpr bool EveningPerformerEligible(std::uint32_t seed,unsigned day,bool scheduledDrink){
 return DailyEveningChoice(seed,day,scheduledDrink)==EveningChoice::Socialize;
}
static_assert(DailyEveningChoice(42,3,false)!=EveningChoice::Drink,"Sober schedules never become drinking");
static_assert(EveningPerformerEligible(42,3,true)==(DailyEveningChoice(42,3,true)==EveningChoice::Socialize),"Nomination matches autonomous routine");
static_assert(ChooseLeisure(PersonalityFor(2),25)==LeisureChoice::Quiet,"Reserved resident may prefer solitude");
static_assert(ChooseLeisure(PersonalityFor(1),25)==LeisureChoice::Alternate,"Other interests remain possible");
static_assert(ChooseLeisure(PersonalityFor(1),99)==LeisureChoice::Preferred,"Preferred hobby remains common");
static_assert(WantsEveningInn(PersonalityFor(1),65)&&!WantsEveningInn(PersonalityFor(2),65),"Personality affects optional outings");
static_assert(!WantsEveningDrink(PersonalityFor(5),30)&&WantsEveningDrink(PersonalityFor(1),30),"Residents can decline drinks");
static_assert(PersonalChoiceRoll(42,1,2)<100u,"Bounded daily choice");
constexpr bool IsSocialInterest(Interest kind){return kind==Interest::Music||kind==Interest::Storytelling;}
static_assert(InterestFor(0).Kind==Interest::Reading&&InterestFor(6).Kind==Interest::Music,"Separate temperament and interest dimensions");
static_assert(InterestFor(48).Kind==Interest::Reading,"Bounded interest catalog");
static_assert(LeisureWindow(19.5f,0,true,true,true),"Safe evening leisure");
static_assert(!LeisureWindow(19.5f,0,false,true,true)&&!LeisureWindow(19.5f,0,true,false,true),"Danger and specialist roles win");
static_assert(!LeisureWindow(19.5f,0,true,true,false)&&!LeisureWindow(12.f,0,true,true,true),"Never replace work or meals");
// Occasional workplace friction is mild, deterministic, and never creates hostility.
enum class SocialOutcome { Ordinary, Disagreement, Reconciliation, Rivalry, Solidarity, FriendlyConflict, Disappointment };
constexpr bool IsRivalPair(int first,int second){return first<=-20||second<=-20;}
constexpr bool IsHatefulPair(int first,int second){return first<=-80||second<=-80;}
constexpr bool CanShowRivalry(bool sameSettlement,bool safe,bool nearby,int first,int second){
 return sameSettlement&&safe&&nearby&&IsRivalPair(first,second);
}
// Moderate rivals can voluntarily make peace, but deep hatred requires
// a separate meaningful intervention. Both sides must be receptive.
constexpr bool MayOfferTruce(int first,int second,Personality a,Personality b,unsigned roll){
 if(!IsRivalPair(first,second)||first<-45||second<-45)return false;
 const unsigned chance=static_cast<unsigned>(a.RepairStep+b.RepairStep);
 return roll%100u<chance;
}
constexpr int TruceDelta(int score,Personality profile){
 if(score>=0||score<-45)return 0;
 const int step=profile.RepairStep<1?1:profile.RepairStep>4?4:profile.RepairStep;
 return score<-step?step:-score;
}
static_assert(MayOfferTruce(-20,0,PersonalityFor(3),PersonalityFor(1),0),"Moderate rivals may reconcile");
static_assert(!MayOfferTruce(-80,0,PersonalityFor(3),PersonalityFor(1),0),"Deep hatred requires intervention");
static_assert(!MayOfferTruce(-20,0,PersonalityFor(4),PersonalityFor(4),5),"Proud rivals rarely reconcile");
static_assert(TruceDelta(-1,PersonalityFor(1))==1&&TruceDelta(20,PersonalityFor(1))==0,"Repair only existing distrust");
constexpr const char* RivalryTone(int first,int second){
 return IsHatefulPair(first,second)?"Hateful":IsRivalPair(first,second)?"Rival":"Reserved";
}
static_assert(CanShowRivalry(true,true,true,-20,0)&&!CanShowRivalry(true,true,true,-19,0),"Established rivals");
static_assert(!CanShowRivalry(false,true,true,-100,-100)&&!CanShowRivalry(true,false,true,-100,-100),"Local safe presentation only");
constexpr SocialOutcome ResolveSocialOutcome(int speakerTrust,int listenerTrust,bool sharedActivity,bool workplace,unsigned roll,Personality personality=PersonalityFor(0)){
 if(speakerTrust<=-20||listenerTrust<=-20)return SocialOutcome::Ordinary;
 // A rare recurring workplace conflict can deepen an existing grudge.
 if(workplace&&sharedActivity&&listenerTrust<0&&listenerTrust>-20&&speakerTrust<15
     &&personality.FrictionPeriod>0&&roll%(personality.FrictionPeriod*2u)==1u)return SocialOutcome::Rivalry;
 // Even friends may disagree during shared work. This is not betrayal.
 if(workplace&&sharedActivity&&speakerTrust>=60&&listenerTrust>60
     &&roll%(personality.Kind==Temperament::Proud?32u:64u)==3u)
  return SocialOutcome::FriendlyConflict;
 // Unequal expectations may cause disappointment, but never punish
 // someone for declining conversation or affection.
 if(sharedActivity&&listenerTrust>=60&&speakerTrust>=15&&speakerTrust<40
     &&roll%32u==5u)return SocialOutcome::Disappointment;
 // Established mutual friends can deepen loyalty through rare shared moments.
 if(sharedActivity&&speakerTrust>=60&&listenerTrust>=60&&listenerTrust<85
     &&roll%(personality.Kind==Temperament::Dutiful?8u:personality.Kind==Temperament::Warm?10u:16u)==0u)
  return SocialOutcome::Solidarity;
 if(sharedActivity&&listenerTrust<0)return SocialOutcome::Reconciliation;
 if(workplace&&sharedActivity&&speakerTrust>=0&&speakerTrust<15&&listenerTrust>=0&&listenerTrust<15&&personality.FrictionPeriod>0&&roll%personality.FrictionPeriod==0)
  return SocialOutcome::Disagreement;
 return SocialOutcome::Ordinary;
}
constexpr int SocialExchangeDelta(int score,bool sharedActivity,SocialOutcome outcome,Personality personality=PersonalityFor(0)){
 if(score<=-20||score>100)return 0;
 if(outcome==SocialOutcome::FriendlyConflict)return sharedActivity&&score>60?-1:0;
 if(outcome==SocialOutcome::Disappointment)return 0;
 if(outcome==SocialOutcome::Solidarity)return sharedActivity&&score>=60&&score<85?1:0;
 if(outcome==SocialOutcome::Rivalry&&sharedActivity&&score<0)return score<=-16?-20-score:-4;
 if(outcome==SocialOutcome::Disagreement&&sharedActivity&&score>=0&&score<15)return -3;
 if(outcome==SocialOutcome::Reconciliation&&sharedActivity&&score<0){
  const int step=personality.RepairStep<1?1:personality.RepairStep>4?4:personality.RepairStep;
  return score<-step?step:-score;
 }
 return CasualTrustDelta(score,sharedActivity);
}
static_assert(ResolveSocialOutcome(0,0,true,true,16)==SocialOutcome::Disagreement,"Rare workplace friction");
static_assert(ResolveSocialOutcome(0,0,true,true,17)==SocialOutcome::Ordinary,"Most exchanges are friendly");
static_assert(ResolveSocialOutcome(15,0,true,true,0)==SocialOutcome::Ordinary,"Established familiarity protected");
static_assert(ResolveSocialOutcome(0,-3,true,true,0)==SocialOutcome::Reconciliation,"Repair mild distrust");
static_assert(ResolveSocialOutcome(-20,0,true,true,0)==SocialOutcome::Ordinary,"Hostility cannot be repaired by casual talk");
static_assert(SocialExchangeDelta(0,true,SocialOutcome::Disagreement)==-3,"Mild disagreement");
static_assert(SocialExchangeDelta(-1,true,SocialOutcome::Reconciliation)==1,"No reconciliation overshoot");
static_assert(SocialExchangeDelta(-19,true,SocialOutcome::Reconciliation)==3,"Slow repair");
static_assert(ResolveSocialOutcome(0,-10,true,true,1)==SocialOutcome::Rivalry,"Recurring workplace tension");
static_assert(SocialExchangeDelta(-19,true,SocialOutcome::Rivalry)==-1,"Rivalry stops at hostility boundary");
static_assert(SocialExchangeDelta(-20,true,SocialOutcome::Reconciliation)==0,"Hostile relationship protected");
static_assert(ResolveSocialOutcome(0,0,true,true,8,PersonalityFor(4))==SocialOutcome::Disagreement,"Proud resident reacts more readily");
static_assert(ResolveSocialOutcome(0,0,true,true,8,PersonalityFor(3))==SocialOutcome::Ordinary,"Patient resident tolerates friction");
static_assert(SocialExchangeDelta(-10,true,SocialOutcome::Reconciliation,PersonalityFor(4))==1,"Proud resident holds on to distrust");
static_assert(SocialExchangeDelta(-10,true,SocialOutcome::Reconciliation,PersonalityFor(1))==4,"Warm resident repairs quickly");
static_assert(SocialExchangeDelta(-1,true,SocialOutcome::Reconciliation,PersonalityFor(1))==1,"Temperament never overshoots neutrality");
static_assert(ResolveSocialOutcome(60,60,true,false,16)==SocialOutcome::Solidarity,"Mutual friends deepen loyalty");
static_assert(ResolveSocialOutcome(59,60,true,false,16)==SocialOutcome::Ordinary,"One-sided friendship cannot confer solidarity");
static_assert(ResolveSocialOutcome(60,60,false,false,16)==SocialOutcome::Ordinary,"Shared experience required");
static_assert(SocialExchangeDelta(84,true,SocialOutcome::Solidarity)==1&&SocialExchangeDelta(85,true,SocialOutcome::Solidarity)==0,"Loyalty cap");
static_assert(SocialExchangeDelta(-20,true,SocialOutcome::Solidarity)==0,"No hostility bypass");
static_assert(ResolveSocialOutcome(70,70,true,true,3)==SocialOutcome::FriendlyConflict,"Friends may disagree over work");
static_assert(ResolveSocialOutcome(70,70,true,false,3)==SocialOutcome::Ordinary,"No conflict without workplace context");
static_assert(ResolveSocialOutcome(25,70,true,false,5)==SocialOutcome::Disappointment,"Unequal friendship expectations");
static_assert(SocialExchangeDelta(61,true,SocialOutcome::FriendlyConflict)==-1&&SocialExchangeDelta(60,true,SocialOutcome::FriendlyConflict)==0,"Incidental conflict cannot erase friendship");
static_assert(SocialExchangeDelta(70,true,SocialOutcome::Disappointment)==0,"Disappointment is not punishment");
// Social jealousy needs an actual witnessed friendly encounter, a strong
// existing attachment and unequal familiarity. It never changes trust.
constexpr bool MayFeelSocialJealousy(int attachment,int reverseAttachment,int otherTrust,int pairTrust,Personality observer,unsigned roll){
 if(attachment<60||reverseAttachment<15||otherTrust<0||otherTrust>=15||pairTrust<15)return false;
 const unsigned chance=observer.Kind==Temperament::Proud?25u:observer.Kind==Temperament::Reserved?15u:observer.Kind==Temperament::Patient?5u:10u;
 return roll%100u<chance;
}
static_assert(MayFeelSocialJealousy(70,30,0,20,PersonalityFor(4),15),"Proud friend may feel left out");
static_assert(!MayFeelSocialJealousy(70,30,0,20,PersonalityFor(3),15),"Patient friend is less reactive");
static_assert(!MayFeelSocialJealousy(20,30,0,20,PersonalityFor(4),0),"Established attachment required");
static_assert(!MayFeelSocialJealousy(70,30,20,20,PersonalityFor(4),0),"Familiar third party reduces insecurity");
constexpr bool LoyalPair(int first,int second){return first>=80&&second>=80;}
static_assert(LoyalPair(80,80)&&!LoyalPair(80,79),"Mutual loyalty only");
// Rank equally eligible casual partners by mutual trust, without overriding
// the physical interaction radius, danger news, or shared-activity priority.
constexpr double SocialPartnerWeight(int mutual,Temperament temperament){
 if(mutual<=-20)return 1.0;
 if(mutual<0)return 1.20;
 if(mutual>=60)return temperament==Temperament::Reserved?.55:.70;
 if(mutual>=15)return temperament==Temperament::Reserved?.75:.85;
 return temperament==Temperament::Warm?.90:1.0;
}
// Residents independently decide whether to socialize. A stable roll for each
// time window avoids constantly changing their mind while the pulse rotates.
// News and emergency behavior are deliberately outside this casual-choice gate.
constexpr unsigned SocialWillingness(Personality profile,int trust,bool sharedActivity){
 if(trust<=-20)return 0u;
 const int base=static_cast<int>(profile.Sociability*100.f);
 const int affinity=trust>=60?25:trust>=15?15:trust<0?-20:0;
 const int chance=base+affinity+(sharedActivity?20:0);
 return static_cast<unsigned>(chance<5?5:chance>95?95:chance);
}
constexpr bool ChoosesSocialContact(Personality profile,int trust,bool sharedActivity,unsigned roll){
 return roll%100u<SocialWillingness(profile,trust,sharedActivity);
}
static_assert(!ChoosesSocialContact(PersonalityFor(1),-20,true,0),"Hostility vetoes casual contact");
static_assert(SocialWillingness(PersonalityFor(1),0,false)>SocialWillingness(PersonalityFor(2),0,false),"Warm residents are more outgoing");
static_assert(SocialWillingness(PersonalityFor(2),60,true)>SocialWillingness(PersonalityFor(2),0,false),"Friends and shared interests encourage contact");
static_assert(!ChoosesSocialContact(PersonalityFor(1),100,true,99),"Even friends sometimes decline");
static_assert(ChoosesSocialContact(PersonalityFor(2),0,false,0)&&!ChoosesSocialContact(PersonalityFor(2),0,false,99),"Reserved residents have independent choices");
// A third resident may listen to a public group conversation, never private
// romance, warnings or disputes. All four directed relationships must permit it.
constexpr bool MayJoinPublicConversation(bool publicContext,bool ordinary,bool safe,int a,int reverseA,int b,int reverseB,Personality profile,unsigned roll){
 if(!publicContext||!ordinary||!safe||a<0||reverseA<0||b<0||reverseB<0)return false;
 if(a<15&&b<15&&reverseA<15&&reverseB<15)return false;
 const int weakest=a<b?a:b;
 return ChoosesSocialContact(profile,weakest,true,roll);
}
constexpr const char* GroupListenerLine(std::string_view context,unsigned roll){
 if(context=="SharedInterest")return roll%2u?"I'd like to hear how that turned out.":"Tell us a little more.";
 if(context=="CommunityGathering")return roll%2u?"There is always room for another story.":"I'll stay for the next tale.";
 return roll%2u?"Mind if I listen a while?":"Sounds like good company.";
}
enum class SocialReaction { Neutral, Pleased, Reassured, Annoyed, Comfortable, Tense, Disappointed };
// Hostility is directed: resentment belongs to the resident who holds it.
 // A neutral recipient is wary, not automatically angry at the other resident.
constexpr SocialReaction RivalEncounterReaction(int ownTrust,int otherTrust){
 return ownTrust<=-20?SocialReaction::Annoyed:
        otherTrust<=-20?SocialReaction::Tense:SocialReaction::Neutral;
}
static_assert(RivalEncounterReaction(-80,40)==SocialReaction::Annoyed,"Hostile resident expresses resentment");
static_assert(RivalEncounterReaction(40,-80)==SocialReaction::Tense,"Recipient is wary, not hostile");
static_assert(RivalEncounterReaction(-40,-30)==SocialReaction::Annoyed,"Mutual rivalry");
static_assert(RivalEncounterReaction(0,0)==SocialReaction::Neutral,"No fabricated hostility");
constexpr SocialReaction ResolveSocialReaction(int mutual,SocialOutcome outcome){
 if(outcome==SocialOutcome::FriendlyConflict)return SocialReaction::Annoyed;
 if(outcome==SocialOutcome::Disappointment)return SocialReaction::Disappointed;
 if(outcome==SocialOutcome::Solidarity)return SocialReaction::Pleased;
 if(outcome==SocialOutcome::Rivalry)return SocialReaction::Tense;
 if(outcome==SocialOutcome::Disagreement)return SocialReaction::Annoyed;
 if(outcome==SocialOutcome::Reconciliation)return SocialReaction::Reassured;
 if(mutual>=60)return SocialReaction::Pleased;
 if(mutual>=15)return SocialReaction::Comfortable;
 return SocialReaction::Neutral;
}
// The listener is the resident whose directed attachment drives the outcome.
 // A mismatch in expectations does not imply both residents feel disappointed.
constexpr SocialReaction SpeakerSocialReaction(int mutual,SocialOutcome outcome){
 return outcome==SocialOutcome::Disappointment?ResolveSocialReaction(mutual,SocialOutcome::Ordinary):
     ResolveSocialReaction(mutual,outcome);
}
static_assert(SpeakerSocialReaction(25,SocialOutcome::Disappointment)==SocialReaction::Comfortable,"Unequal attachment affects the invested resident only");
static_assert(SpeakerSocialReaction(0,SocialOutcome::Disagreement)==SocialReaction::Annoyed,"Shared conflict remains mutual");
constexpr bool MayFeelEitherSocialJealousy(int attachmentA,int reverseA,int attachmentB,int reverseB,int pairTrust,Personality observer,unsigned roll){
 return MayFeelSocialJealousy(attachmentA,reverseA,attachmentB,pairTrust,observer,roll)||
        MayFeelSocialJealousy(attachmentB,reverseB,attachmentA,pairTrust,observer,roll);
}
static_assert(MayFeelEitherSocialJealousy(0,0,70,30,20,PersonalityFor(4),0),"Attachment to either participant qualifies");
static_assert(!MayFeelEitherSocialJealousy(70,30,70,30,20,PersonalityFor(4),0),"Two familiar friends are not strangers");
// Witnessed friction or reconciliation can elicit empathy from genuine
// friends. A bystander must not be hostile toward either participant.
enum class WitnessEmpathy { None, Concerned, Hopeful };
constexpr WitnessEmpathy ResolveWitnessEmpathy(SocialOutcome outcome,int a,int reverseA,int b,int reverseB,Personality profile,unsigned roll){
 if(a<0||reverseA<0||b<0||reverseB<0)return WitnessEmpathy::None;
 if(!((a>=60&&reverseA>=60)||(b>=60&&reverseB>=60)))return WitnessEmpathy::None;
 const unsigned chance=profile.Kind==Temperament::Warm?50u:profile.Kind==Temperament::Patient?40u:profile.Kind==Temperament::Dutiful?35u:20u;
 if(roll%100u>=chance)return WitnessEmpathy::None;
 if(outcome==SocialOutcome::Disagreement||outcome==SocialOutcome::FriendlyConflict||outcome==SocialOutcome::Rivalry)
  return WitnessEmpathy::Concerned;
 if(outcome==SocialOutcome::Reconciliation)return WitnessEmpathy::Hopeful;
 return WitnessEmpathy::None;
}
constexpr const char* WitnessEmpathyName(WitnessEmpathy reaction){
 return reaction==WitnessEmpathy::Concerned?"Concerned":reaction==WitnessEmpathy::Hopeful?"Hopeful":nullptr;
}
static_assert(ResolveWitnessEmpathy(SocialOutcome::Disagreement,60,60,0,0,PersonalityFor(1),0)==WitnessEmpathy::Concerned,"Friends notice conflict");
static_assert(ResolveWitnessEmpathy(SocialOutcome::Reconciliation,0,0,60,60,PersonalityFor(1),0)==WitnessEmpathy::Hopeful,"Friends welcome reconciliation");
static_assert(ResolveWitnessEmpathy(SocialOutcome::Disagreement,60,59,0,0,PersonalityFor(1),0)==WitnessEmpathy::None,"Mutual friendship required");
static_assert(ResolveWitnessEmpathy(SocialOutcome::Disagreement,60,60,0,-20,PersonalityFor(1),0)==WitnessEmpathy::None,"Hostile bystander excluded");
static_assert(ResolveWitnessEmpathy(SocialOutcome::Ordinary,80,80,80,80,PersonalityFor(1),0)==WitnessEmpathy::None,"No imagined conflict");
static_assert(ResolveWitnessEmpathy(SocialOutcome::Disagreement,80,80,0,0,PersonalityFor(1),99)==WitnessEmpathy::None,"Residents need not always react");
// A friend's emotional state is distinct from their trust toward the hero.
// Support is voluntary, short-lived and creates no relationship score.
constexpr bool NeedsFriendlySupport(std::string_view reaction){
 return reaction=="Concerned"||reaction=="Disappointed"||reaction=="Tense";
}
constexpr bool OffersFriendlySupport(int mutual,bool leisure,bool ready,std::string_view listener,std::string_view speaker,Personality profile,unsigned roll){
 if(mutual<60||!leisure||!ready||!NeedsFriendlySupport(listener)||NeedsFriendlySupport(speaker)||speaker=="Annoyed"||speaker=="Jealous")return false;
 const unsigned chance=profile.Kind==Temperament::Warm?70u:profile.Kind==Temperament::Patient?60u:profile.Kind==Temperament::Dutiful?50u:30u;
 return roll%100u<chance;
}
constexpr int AmbientReactionPriority(std::string_view reaction){
 if(reaction=="Tense"||reaction=="Annoyed"||reaction=="Disappointed"||reaction=="Concerned"||reaction=="Jealous")return 2;
 if(reaction=="Reassured"||reaction=="Hopeful")return 2;
 if(reaction=="Pleased"||reaction=="Comfortable")return 1;
 return 0;
}
constexpr const char* AmbientFeelingLine(std::string_view reaction){
 if(reaction=="Concerned")return "I am worried about a friend.";
 if(reaction=="Hopeful")return "I hope things are getting better between people here.";
 if(reaction=="Tense")return "I need a little time to settle my nerves.";
 if(reaction=="Annoyed")return "Something has been bothering me.";
 if(reaction=="Disappointed")return "I had hoped things would go differently.";
 if(reaction=="Jealous")return "I felt a little left out earlier.";
 if(reaction=="Reassured")return "I feel a little more at ease now.";
 if(reaction=="Pleased")return "I have enjoyed the company today.";
 return nullptr;
}
static_assert(OffersFriendlySupport(60,true,true,"Concerned","",PersonalityFor(1),0),"Close friends offer support");
static_assert(!OffersFriendlySupport(59,true,true,"Concerned","",PersonalityFor(1),0),"No unsolicited familiarity");
static_assert(!OffersFriendlySupport(80,false,true,"Tense","",PersonalityFor(1),0),"Respect work and rest");
static_assert(!OffersFriendlySupport(80,true,true,"Tense","Annoyed",PersonalityFor(1),0),"Do not force support from distressed friends");
static_assert(AmbientReactionPriority("Concerned")>AmbientReactionPriority("Comfortable"),"Small talk must not erase concern");
static_assert(AmbientFeelingLine("Neutral")==nullptr,"No invented emotional dialogue");
constexpr const char* SocialReactionName(SocialReaction reaction){
 switch(reaction){
  case SocialReaction::Pleased:return "Pleased";
  case SocialReaction::Reassured:return "Reassured";
  case SocialReaction::Annoyed:return "Annoyed";
  case SocialReaction::Tense:return "Tense";
  case SocialReaction::Disappointed:return "Disappointed";
  case SocialReaction::Comfortable:return "Comfortable";
  default:return "Neutral";
 }
}
constexpr double SocialReactionDuration(SocialReaction reaction,Temperament temperament){
 if(reaction==SocialReaction::Disappointed)return temperament==Temperament::Proud?20.0:12.0;
 if(reaction==SocialReaction::Tense)return 16.0;
 if(reaction==SocialReaction::Annoyed)return temperament==Temperament::Proud?24.0:12.0;
 if(reaction==SocialReaction::Reassured)return temperament==Temperament::Patient?20.0:12.0;
 return reaction==SocialReaction::Neutral?0.0:12.0;
}
static_assert(SocialPartnerWeight(60,Temperament::Reserved)<SocialPartnerWeight(0,Temperament::Reserved),"Reserved residents prefer friends");
static_assert(SocialPartnerWeight(0,Temperament::Warm)<SocialPartnerWeight(0,Temperament::Reserved),"Warm residents welcome new company");
static_assert(ResolveSocialReaction(60,SocialOutcome::Disagreement)==SocialReaction::Annoyed,"Immediate outcome first");
static_assert(ResolveSocialReaction(0,SocialOutcome::Reconciliation)==SocialReaction::Reassured,"Reconciliation reaction");
static_assert(SocialReactionDuration(SocialReaction::Annoyed,Temperament::Proud)>SocialReactionDuration(SocialReaction::Annoyed,Temperament::Patient),"Temperament controls reaction duration");
// Affection is a voluntary presentation interaction, not relationship XP.
enum class AffectionGesture { None, Wave, Handclasp, Hug, Kiss, HoldHands, CheekKiss, HighFive, Cuddle };
constexpr bool CanAcceptAffection(AffectionGesture gesture,int trust,bool friendlyConsent,bool romanticConsent,bool safe){
 if(!safe)return false;
 switch(gesture){
  case AffectionGesture::Wave:return trust>=0;
  case AffectionGesture::Handclasp:return friendlyConsent&&trust>=15;
  case AffectionGesture::Hug:return friendlyConsent&&trust>=60;
  case AffectionGesture::Kiss:return romanticConsent&&trust>=80;
  case AffectionGesture::HoldHands:return romanticConsent&&trust>=70;
  case AffectionGesture::CheekKiss:return romanticConsent&&trust>=75;
  case AffectionGesture::HighFive:return friendlyConsent&&trust>=20;
  case AffectionGesture::Cuddle:return romanticConsent&&trust>=85;
  default:return false;
 }
}
// Authored partners have an established romantic baseline, but any
// actual negative relationship overrides it. Never modify saved trust.
constexpr int AffectionTrust(int mutual,bool authoredPartners){
 return authoredPartners&&mutual>=0&&mutual<80?80:mutual;
}
static_assert(AffectionTrust(0,true)==80&&AffectionTrust(-1,true)==-1&&AffectionTrust(65,false)==65,"Authored romance does not erase distrust");
// The authored relationship permits romantic offers, not automatic acceptance.
constexpr unsigned AffectionWillingness(Personality profile,int trust,bool romantic){
 if(trust<0)return 0;
 const int base=static_cast<int>(profile.Sociability*70.f)+20;
 const int affinity=trust>=80?15:trust>=60?10:0;
 const int chance=base+affinity+(romantic?5:0);
 return static_cast<unsigned>(chance>95?95:chance);
}
constexpr bool ChoosesAffection(Personality profile,int trust,bool romantic,unsigned roll){
 return roll%100u<AffectionWillingness(profile,trust,romantic);
}
static_assert(!ChoosesAffection(PersonalityFor(1),-1,true,0),"Distrust blocks voluntary touch");
static_assert(!ChoosesAffection(PersonalityFor(1),100,true,99),"Even close partners may decline");
static_assert(AffectionWillingness(PersonalityFor(1),80,true)>AffectionWillingness(PersonalityFor(2),80,true),"Temperament affects willingness");
constexpr AffectionGesture AmbientAffection(int mutual,bool friendlyConsent,bool romanticConsent,bool safe,unsigned roll){
 if(!safe)return AffectionGesture::None;
 if(CanAcceptAffection(AffectionGesture::Kiss,mutual,friendlyConsent,romanticConsent,safe)&&roll%8u==0u)return AffectionGesture::Kiss;
 if(CanAcceptAffection(AffectionGesture::Cuddle,mutual,friendlyConsent,romanticConsent,safe)&&roll%13u==0u)return AffectionGesture::Cuddle;
 if(CanAcceptAffection(AffectionGesture::CheekKiss,mutual,friendlyConsent,romanticConsent,safe)&&roll%11u==0u)return AffectionGesture::CheekKiss;
 if(CanAcceptAffection(AffectionGesture::HoldHands,mutual,friendlyConsent,romanticConsent,safe)&&roll%7u==0u)return AffectionGesture::HoldHands;
 if(CanAcceptAffection(AffectionGesture::Hug,mutual,friendlyConsent,false,safe)&&roll%5u==0u)return AffectionGesture::Hug;
 if(CanAcceptAffection(AffectionGesture::HighFive,mutual,friendlyConsent,false,safe)&&roll%9u==0u)return AffectionGesture::HighFive;
 if(CanAcceptAffection(AffectionGesture::Handclasp,mutual,friendlyConsent,false,safe)&&roll%4u==0u)return AffectionGesture::Handclasp;
 return mutual>=0&&roll%3u==0u?AffectionGesture::Wave:AffectionGesture::None;
}
constexpr const char* AffectionName(AffectionGesture gesture){
 switch(gesture){
 case AffectionGesture::Wave:return "Wave";
 case AffectionGesture::Handclasp:return "Handclasp";
 case AffectionGesture::Hug:return "Hug";
 case AffectionGesture::Kiss:return "Kiss";
 case AffectionGesture::HoldHands:return "HoldHands";
 case AffectionGesture::CheekKiss:return "CheekKiss";
 case AffectionGesture::HighFive:return "HighFive";
 case AffectionGesture::Cuddle:return "Cuddle";
 default:return nullptr;
 }
}
static_assert(!CanAcceptAffection(AffectionGesture::Kiss,100,true,false,true),"Trust cannot imply romantic consent");
static_assert(!CanAcceptAffection(AffectionGesture::Hug,100,true,true,false),"Danger blocks touch");
static_assert(AmbientAffection(100,true,true,true,0)==AffectionGesture::Kiss,"Mutually eligible partners");
static_assert(AmbientAffection(65,true,false,true,0)==AffectionGesture::Hug,"Friends may hug, never infer romance");
static_assert(AmbientAffection(85,true,true,true,13)==AffectionGesture::Cuddle,"Established partners may cuddle");
static_assert(AmbientAffection(85,true,false,true,13)!=AffectionGesture::Cuddle,"No romantic touch without permission");
static_assert(AmbientAffection(100,false,false,true,1)==AffectionGesture::None,"No forced touch");
constexpr int AffectionChoiceCount=8;
constexpr AffectionGesture AffectionForChoice(int choice){
 switch(choice){
 case 0:return AffectionGesture::Hug;
 case 1:return AffectionGesture::Kiss;
 case 2:return AffectionGesture::HoldHands;
 case 3:return AffectionGesture::CheekKiss;
 case 4:return AffectionGesture::HighFive;
 case 5:return AffectionGesture::Handclasp;
 case 6:return AffectionGesture::Wave;
 case 7:return AffectionGesture::Cuddle;
 default:return AffectionGesture::None;
 }
}
constexpr const char* AffectionChoiceLabel(int choice){
 switch(choice){
 case 0:return "Ask for a hug";
 case 1:return "Ask for a kiss";
 case 2:return "Ask to hold hands";
 case 3:return "Ask for a cheek kiss";
 case 4:return "Offer a high five";
 case 5:return "Offer a handclasp";
 case 6:return "Wave";
 case 7:return "Ask to cuddle";
 default:return nullptr;
 }
}
static_assert(!CanAcceptAffection(AffectionGesture::HoldHands,100,true,false,true),"No inferred romance");
static_assert(!CanAcceptAffection(AffectionGesture::CheekKiss,100,true,false,true),"No inferred romance");
static_assert(AffectionForChoice(8)==AffectionGesture::None&&AffectionChoiceLabel(-1)==nullptr,"Invalid choice");
static_assert(AffectionForChoice(6)==AffectionGesture::Wave,"All seven choices");
// Separate romance record: no quest, currency, or friendship XP rewards.
enum class CourtshipStage { None, Interested, Courting, Partners };
enum class CourtshipAction { Flirt, ShareStory, ShareMeal, WatchStars, Commit, End, PlayfulFlirt, ExpressLove };
constexpr int CourtshipActionCount=8;
constexpr bool ValidCourtship(bool hasPartner,int stage,int dates){
 return stage>=0&&stage<=3&&dates>=0&&dates<=7&&
     (hasPartner==(stage!=0))&&(stage>=2||dates==0)&&(stage!=3||dates==3||dates==5||dates==6||dates==7);
}
constexpr int DateBit(int choice){return choice>=1&&choice<=3?1<<(choice-1):0;}
constexpr int DateCount(int mask){return (mask&1?1:0)+(mask&2?1:0)+(mask&4?1:0);}
constexpr int CourtshipTrust(int stage,int bond){
 if(bond<0)return bond;
 const int minimum=stage==3?85:stage==2?70:stage==1?30:0;
 return bond>minimum?bond:minimum;
}
constexpr const char* CourtshipLabel(int choice){
 switch(choice){
 case 0:return "Express romantic interest";
 case 1:return "Share a personal story";
 case 2:return "Invite them to share a meal";
 case 3:return "Talk about the night sky";
 case 4:return "Ask to become partners";
 case 5:return "End the relationship";
 case 6:return "Flirt and compliment them";
 case 7:return "Tell them you love them";
 default:return nullptr;
 }
}
// Repeatable romantic conversation never grants quest, bond or date credit.
constexpr bool RomanticWordsAllowed(int choice,int stage,bool mutual,bool safe){
 return mutual&&safe&&((choice==6&&stage>=1&&stage<=3)||(choice==7&&stage==3));
}
// Conversation is less intimate than physical touch. Established partners
// can be verbally affectionate more often without implying consent to touch.
constexpr unsigned RomanticConversationWillingness(Personality profile,int trust,int stage){
 if(trust<0||stage<0||stage>3)return 0;
 const unsigned base=AffectionWillingness(profile,trust,true);
 const unsigned chance=base+(stage==3?15u:stage==2?10u:5u);
 return chance>95u?95u:chance;
}
constexpr bool ChoosesRomanticConversation(Personality profile,int trust,int stage,unsigned roll){
 return roll%100u<RomanticConversationWillingness(profile,trust,stage);
}
constexpr const char* RomanticReply(int choice,unsigned seed,Temperament kind){
 const bool alternate=seed%2u!=0u;
 if(choice==7){
  switch(kind){
   case Temperament::Warm:return alternate?"I love you too. Come tell me about your day.":"My favorite part of the day is seeing you.";
   case Temperament::Reserved:return alternate?"I do not say it often, but I love you.":"With you, even silence feels like home.";
   case Temperament::Patient:return alternate?"I love you. There is no hurry when we are together.":"Whatever the road brings, I am glad we share it.";
   case Temperament::Proud:return alternate?"You have my heart, and I am proud to say it.":"I would choose you again.";
   case Temperament::Dutiful:return alternate?"You are not a duty. You are the person I choose.":"I love you. Let us take care of each other.";
   default:return alternate?"I love you too. I am glad we found each other.":"You mean so much to me. I love you.";
  }
 }
 switch(kind){
  case Temperament::Warm:return alternate?"There is that smile I was hoping to see.":"You always know how to brighten my day.";
  case Temperament::Reserved:return alternate?"You make it surprisingly easy to forget my words.":"I was hoping you would come by.";
  case Temperament::Patient:return alternate?"I could listen to you for hours.":"Stay a little longer, if you like.";
  case Temperament::Proud:return alternate?"Flattery? You are getting rather good at that.":"Not everyone can make me blush, you know.";
  case Temperament::Dutiful:return alternate?"I might make time for another conversation with you.":"You make even a busy day feel lighter.";
  default:return alternate?"Careful, I might start looking forward to your compliments.":"I enjoy the way you make me feel.";
 }
}
static_assert(!ChoosesRomanticConversation(PersonalityFor(1),-1,3,0));
static_assert(RomanticConversationWillingness(PersonalityFor(2),80,3)>AffectionWillingness(PersonalityFor(2),80,true));
static_assert(RomanticConversationWillingness(PersonalityFor(1),100,3)<=95u);
static_assert(std::string_view(RomanticReply(7,0,Temperament::Reserved))!=RomanticReply(7,0,Temperament::Warm));
// Dates may be repeated for companionship, but only first experiences
// contribute to the existing saved milestone mask.
constexpr const char* SharedMomentReply(int choice,bool remembered,Temperament kind){
 if(choice==1){
  if(remembered)return kind==Temperament::Reserved?"I feel safe telling you things I rarely share.":"I love hearing more about your life. Tell me another story.";
  return kind==Temperament::Proud?"There is more to me than my reputation. Let me tell you a story.":"Let us share a story from before we met.";
 }
 if(choice==2){
  if(remembered)return kind==Temperament::Dutiful?"A quiet meal together makes the day's work worthwhile.":"Another evening together? I would love that.";
  return "A meal and good conversation sound wonderful.";
 }
 if(choice==3){
  if(remembered)return kind==Temperament::Patient?"We have all the time in the world to count the stars.":"The stars look beautiful tonight. I am glad you are here.";
  return "Let us talk about the stars and the places we dream of seeing.";
 }
 return "";
}
// Existing unique shared moments are the evidence; never infer a date or anniversary.
constexpr const char* PartnerMilestoneReply(int stage,int dates,int choice,unsigned roll){
 if(stage!=3||!ValidCourtship(true,stage,dates)||choice!=7||roll%4u!=0u)return "";
 const bool alt=(roll/4u)%2u!=0u;
 if(dates==7)return alt?"Our stories, meals and talks about the stars are precious to me. I love you.":"I love all the little moments we've shared. I hope there are many more.";
 if(dates==3)return alt?"I treasure the stories and meals we've shared. I love you.":"Getting to know you over a meal has meant so much to me.";
 if(dates==5)return alt?"Our stories and dreams of the night sky stay with me.":"I love sharing my thoughts and dreams with you.";
 if(dates==6)return alt?"I cherish our meals and conversations about the stars.":"I love the quiet moments we make time for.";
 return "";
}
constexpr const char* PartnerHistoryContext(bool partners,int mutual,bool love,int count,int mask){
 if(!partners||!love||mutual<60||count<5||count>255||mask<=0||mask>31||SharedContextCount(mask)>count)return "Love";
 if(count>=8&&SharedContextCount(mask)>=3)return "Love.SharedHistory";
 if(SharedContextCount(mask)==1)return "Love.Tradition";
 return "Love";
}
// Track only actual active game time since a newly committed partnership.
// One simulated day uses the existing 720-second resident clock.
constexpr double PartnershipDaySeconds=720.0;
constexpr double PartnershipAgeCap=PartnershipDaySeconds*360.0*100.0;
inline bool ValidPartnershipAge(int stage,double age){
 return std::isfinite(age)&&(age==-1.0||(stage==3&&age>=0.0&&age<=PartnershipAgeCap));
}
inline double AdvancePartnershipAge(int stage,double age,double dt){
 if(stage!=3||!ValidPartnershipAge(stage,age)||age<0.0||!std::isfinite(dt)||dt<=0.0)return age;
 const double next=age+(dt>0.25?0.25:dt);
 return next>PartnershipAgeCap?PartnershipAgeCap:next;
}
inline int PartnershipDays(int stage,double age){
 return stage==3&&ValidPartnershipAge(stage,age)&&age>=0.0?static_cast<int>(age/PartnershipDaySeconds):-1;
}
inline const char* PartnerAnniversaryReply(int stage,double age,int choice){
 const int day=PartnershipDays(stage,age);
 if(choice!=7||day<=0||day%30!=0)return "";
 if(day%360==0)return "Another year of our life together. I love you, and I'm glad we chose each other.";
 return "Another thirty days together. I'm grateful for the time we share. I love you.";
}
// A celebration is a voluntary shared moment, not a source of bond or loot.
inline bool ValidCelebratedDay(int stage,double age,int celebrated){
 if(celebrated==0)return true;
 const int day=PartnershipDays(stage,age);
 return celebrated>0&&celebrated%30==0&&celebrated<=day;
}
inline bool CanCelebratePartnership(int stage,double age,int celebrated,int dates,int choice){
 const int day=PartnershipDays(stage,age);
 const int bit=DateBit(choice);
 return ValidCelebratedDay(stage,age,celebrated)&&day>0&&day%30==0&&day>celebrated
     &&ValidCourtship(true,stage,dates)&&bit!=0&&(dates&bit)!=0;
}
constexpr const char* AnniversaryCelebrationLine(int choice,bool annual,Temperament kind){
 if(choice==1)return annual?"A year of stories together. Let us make another memory.":kind==Temperament::Reserved?"A quiet story together would mean a great deal.":"Let's celebrate by sharing another story.";
 if(choice==2)return annual?"A year together deserves a meal and a little time for us.":kind==Temperament::Dutiful?"Let us put the work aside and share a meal.":"I'd love to celebrate over a meal together.";
 if(choice==3)return annual?"Another year beneath the same stars. I'm glad you're here.":kind==Temperament::Patient?"Let's take our time and look at the stars together.":"A little time under the stars sounds lovely.";
 return "";
}
constexpr bool CanEndCourtship(bool hasRelationship,bool withCurrentPartner){
 return hasRelationship&&withCurrentPartner;
}
static_assert(!CanEndCourtship(true,false)&&CanEndCourtship(true,true));
static_assert(std::string_view(SharedMomentReply(1,true,Temperament::Reserved))!=SharedMomentReply(1,false,Temperament::Reserved));
enum class RomanticExchange { None, Flirt, Love };
constexpr RomanticExchange PartnerWords(bool partners,int mutual,bool safe,bool willing,unsigned roll){
 if(!partners||mutual<0||!safe||!willing)return RomanticExchange::None;
 return roll%7u==0u?RomanticExchange::Love:roll%3u==0u?RomanticExchange::Flirt:RomanticExchange::None;
}
static_assert(RomanticWordsAllowed(6,1,true,true)&&!RomanticWordsAllowed(7,2,true,true));
static_assert(RomanticWordsAllowed(7,3,true,true)&&!RomanticWordsAllowed(7,3,false,true));
static_assert(PartnerWords(true,0,true,true,7)==RomanticExchange::Love);
static_assert(PartnerWords(true,0,true,true,3)==RomanticExchange::Flirt);
static_assert(PartnerWords(false,100,true,true,0)==RomanticExchange::None);
static_assert(PartnerWords(true,-1,true,true,0)==RomanticExchange::None);
constexpr bool CourtshipEligibleId(std::string_view id){
 return id=="inn_ashen_ember_guest_1"||id=="inn_ashen_ember_guest_2"||
        id=="inn_moonveil_leaf_guest_2"||id=="inn_moonveil_leaf_guest_3";
}
static_assert(ValidCourtship(false,0,0)&&ValidCourtship(true,3,3),"Valid relationship records");
static_assert(!ValidCourtship(true,3,1)&&!ValidCourtship(false,2,3),"Reject inconsistent records");
static_assert(CourtshipTrust(3,-5)==-5&&CourtshipTrust(3,0)==85,"Romance never erases distrust");
static_assert(DateCount(7)==3&&DateBit(4)==0,"Unique dates only");
// Grievances are personal, independent of faction and quest progression.
enum class PersonalFeeling { Neutral, Hurt, Resentful, Hateful };
constexpr PersonalFeeling FeelingFor(int grievance,int bond,int reputation){
 return grievance>=75||bond<=-80||reputation<=-80?PersonalFeeling::Hateful:
        grievance>=40||bond<=-50||reputation<=-50?PersonalFeeling::Resentful:
        grievance>0||bond<0||reputation<0?PersonalFeeling::Hurt:PersonalFeeling::Neutral;
}
constexpr int GrievanceAfter(int before,bool apology){
 if(before<0||before>100)return before;
 return apology?(before>15?before-15:0):(before<75?before+25:100);
}
// A verified completed promise can ease resentment, but never erase the
// historical deed or completely resolve the remaining personal grievance.
constexpr int GrievanceAfterKeptPromise(int before,bool betrayed,bool completed){
 if(!betrayed||!completed||before<=1||before>100)return before;
 return before>10?before-10:1;
}
static_assert(GrievanceAfterKeptPromise(40,true,true)==30,"Actions help repair broken trust");
static_assert(GrievanceAfterKeptPromise(5,true,true)==1,"Still requires personal reconciliation");
static_assert(GrievanceAfterKeptPromise(40,false,true)==40&&GrievanceAfterKeptPromise(40,true,false)==40,"Only completed broken promises qualify");
constexpr bool ValidGrievance(int score){return score>0&&score<=100;}
constexpr int EffectiveAffectionTrust(int trust,int grievance){
 return grievance>=25?-grievance:trust;
}
static_assert(FeelingFor(75,0,0)==PersonalFeeling::Hateful,"Repeated cruelty can create hatred");
static_assert(FeelingFor(0,-80,0)==PersonalFeeling::Hateful,"Existing severe personal distrust");
static_assert(GrievanceAfter(100,true)==85&&GrievanceAfter(5,true)==0,"Gradual reconciliation");
static_assert(EffectiveAffectionTrust(85,25)==-25,"Affection is suspended during unresolved conflict");
// Cross-settlement communication requires an established faction link and
// mutual non-hostility; unfamiliar or neutral same-settlement residents
// retain ordinary local communication.
constexpr bool CanExchangeSettlementNews(bool sameSettlement,bool sameFaction,
                                         int speakerTrust,int listenerTrust){
 return speakerTrust>-20&&listenerTrust>-20&&
     (sameSettlement||(sameFaction&&speakerTrust>=0&&listenerTrust>=0));
}
static_assert(CanExchangeSettlementNews(true,false,0,0),"local news");
static_assert(CanExchangeSettlementNews(false,true,0,0),"faction contact");
static_assert(!CanExchangeSettlementNews(false,false,100,100),"no unrelated remote exchange");
static_assert(!CanExchangeSettlementNews(false,true,-1,0),"cross-settlement distrust");
static_assert(!CanExchangeSettlementNews(true,true,0,-20),"mutual hostility veto");
inline int RelayConfidence(int confidence){return Clamp(confidence,0,100)*3/4;}
inline bool CanRelay(int confidence,int hops){return hops>=0&&hops<3&&RelayConfidence(confidence)>=20;}
// Prefer actionable fresh danger news, but never give weak or stale
// gossip the same priority as a credible warning.
inline int NewsPriority(int confidence,bool localDanger,double remaining){
 if(confidence<20||confidence>100||!std::isfinite(remaining)||remaining<=0.0)return 0;
 return confidence+(localDanger&&confidence>=56&&remaining>=30.0?100:0);
}
// Protection is independent of contract completion, reputation or ancestry.
constexpr bool ProtectedResident(bool merchant,bool catalogQuest,bool authoredQuest,
                                 bool blacksmith=false,bool innkeeper=false){
 return merchant||catalogQuest||authoredQuest||blacksmith||innkeeper;
}
// Player melee damage against residents is separate from enemy rewards and
// companion downing. Reject malformed damage and protected/dead targets.
inline float ResidentHealthAfterStrike(float health,float damage,bool protectedResident){
 if(!std::isfinite(health)||health<=0.f||health>100.f||!std::isfinite(damage)
    ||damage<=0.f||protectedResident)return health;
 return damage>=health?0.f:health-damage;
}
// Signed alignment is reversible. Only verified deeds can move it.
constexpr int ClampAlignment(int score){return score<-1000?-1000:score>1000?1000:score;}
constexpr int AlignmentAfterDeed(int score,int delta,bool verified){
 const int current=ClampAlignment(score);
 if(!verified)return current;
 // Saturate against remaining headroom before adding, even for extreme int deltas.
 if(delta>1000-current)return 1000;
 if(delta<-1000-current)return -1000;
 return current+delta;
}
constexpr int AlignmentAfterResidentKill(int score,bool confirmed,bool protectedResident,bool hostile,int penalty){
 return AlignmentAfterDeed(score,penalty>0?-ClampAlignment(penalty):0,
     confirmed&&!protectedResident&&!hostile);
}
// Only resolved story outcomes count; previews, cancellations and repeated
// resolutions never award alignment. Weights are explicit, not caller-supplied.
enum class MoralityChoice { Neutral, HelpResident, Mercy, Generosity, ProtectSettlement,
 KeepPromise, Theft, Cruelty, Betrayal, TerrorizeSettlement };
constexpr int ChoiceAlignmentWeight(MoralityChoice choice){
 switch(choice){
  case MoralityChoice::HelpResident:return 10;
  case MoralityChoice::Mercy:return 20;
  case MoralityChoice::Generosity:return 10;
  case MoralityChoice::ProtectSettlement:return 35;
  case MoralityChoice::KeepPromise:return 15;
  case MoralityChoice::Theft:return -10;
  case MoralityChoice::Cruelty:return -25;
  case MoralityChoice::Betrayal:return -30;
  case MoralityChoice::TerrorizeSettlement:return -40;
  default:return 0;
 }
}
constexpr int AlignmentAfterChoice(int score,MoralityChoice choice,bool committed,bool alreadyResolved){
 return AlignmentAfterDeed(score,ChoiceAlignmentWeight(choice),committed&&!alreadyResolved);
}
static_assert(AlignmentAfterChoice(0,MoralityChoice::Mercy,true,false)==20,"Mercy outcome");
static_assert(AlignmentAfterChoice(0,MoralityChoice::Betrayal,true,false)==-30,"Betrayal outcome");
static_assert(AlignmentAfterChoice(50,MoralityChoice::Neutral,true,false)==50,"Neutral outcome");
static_assert(AlignmentAfterChoice(50,MoralityChoice::Mercy,false,false)==50,"Preview is not a deed");
static_assert(AlignmentAfterChoice(50,MoralityChoice::Mercy,true,true)==50,"No repeat reward");
static_assert(AlignmentAfterChoice(990,MoralityChoice::ProtectSettlement,true,false)==1000,"Good cap");
static_assert(AlignmentAfterChoice(-990,MoralityChoice::TerrorizeSettlement,true,false)==-1000,"Evil cap");
// Resident dialogue rows share one portable policy for UI and transactions.
struct ResidentMoralDecision { MoralityChoice Outcome; int Cost; int BondDelta; int FactionDelta; };
constexpr int ResidentMoralDecisionCount=6;
constexpr bool RequiresActivePromise(int row){return row==5;}
constexpr bool ValidResidentMoralDecision(int row){return row>=0&&row<ResidentMoralDecisionCount;}
constexpr ResidentMoralDecision ResidentMoralDecisionFor(int row){
 switch(row){
  case 0:return {MoralityChoice::Generosity,5,3,1};
  case 1:return {MoralityChoice::Neutral,0,0,0};
  case 2:return {MoralityChoice::Cruelty,0,-10,-3};
  case 3:return {MoralityChoice::Mercy,15,6,3};
  case 4:return {MoralityChoice::ProtectSettlement,30,10,6};
  case 5:return {MoralityChoice::Betrayal,0,-15,-5};
  default:return {MoralityChoice::Neutral,0,0,0};
 }
}
// Deliberate threats are remembered personally, separately from public
// reputation. Neutral choices and relief do not buy automatic forgiveness.
constexpr int GrievanceAfterMoralDeed(int before,MoralityChoice deed){
 if(before<0||before>100)return before;
 const int delta=deed==MoralityChoice::Betrayal?40:
     deed==MoralityChoice::Cruelty?35:0;
 return before>100-delta?100:before+delta;
}
static_assert(GrievanceAfterMoralDeed(0,MoralityChoice::Cruelty)==35,"Threats leave personal grievances");
static_assert(GrievanceAfterMoralDeed(80,MoralityChoice::Betrayal)==100,"Bounded betrayal memory");
static_assert(GrievanceAfterMoralDeed(40,MoralityChoice::Generosity)==40,"Aid cannot buy forgiveness");
static_assert(GrievanceAfterMoralDeed(40,MoralityChoice::Neutral)==40,"Neutral decisions do not punish");
constexpr int ResidentMoralBondAfter(int current,int row){
 const int bounded=current<-100?-100:current>100?100:current;
 const int next=bounded+ResidentMoralDecisionFor(row).BondDelta;
 return next<-100?-100:next>100?100:next;
}
constexpr int ResidentMoralFactionAfter(int current,int row){
 const int bounded=current<-100?-100:current>100?100:current;
 const int next=bounded+ResidentMoralDecisionFor(row).FactionDelta;
 return next<-100?-100:next>100?100:next;
}
static_assert(ResidentMoralFactionAfter(98,4)==100&&ResidentMoralFactionAfter(-99,2)==-100,"Faction bounds");
static_assert(ResidentMoralDecisionFor(0).Cost==5&&ResidentMoralDecisionFor(3).Cost==15&&ResidentMoralDecisionFor(4).Cost==30,"Relief costs");
static_assert(!ValidResidentMoralDecision(-1)&&!ValidResidentMoralDecision(ResidentMoralDecisionCount),"Invalid rows");
static_assert(ResidentMoralBondAfter(98,0)==100&&ResidentMoralBondAfter(-98,2)==-100,"Bond bounds");
enum class AlignmentTier { Demonic, Corrupted, Neutral, Virtuous, Divine };
constexpr AlignmentTier MoralityTier(int score){
 return score<=-750?AlignmentTier::Demonic:score<=-250?AlignmentTier::Corrupted:
        score>=750?AlignmentTier::Divine:score>=250?AlignmentTier::Virtuous:AlignmentTier::Neutral;
}
// Ten named progression ranks. The transitional Awakening rank is shared
// by both paths, so good and evil retain mirrored thresholds. Broad behavior
// tiers remain unchanged for existing dialogue and visual integrations.
enum class MoralityRank { Demonic, Fallen, Corrupted, Awakening, Neutral, Virtuous, Ascendant, Divine, Abyssal, Celestial };
constexpr MoralityRank RankForAlignment(int score){
 const int s=ClampAlignment(score);
 return s<=-900?MoralityRank::Abyssal:s<=-750?MoralityRank::Demonic:s<=-500?MoralityRank::Fallen:
        s<=-250?MoralityRank::Corrupted:s<=-100?MoralityRank::Awakening:
        s<100?MoralityRank::Neutral:s<250?MoralityRank::Awakening:
        s<500?MoralityRank::Virtuous:s<750?MoralityRank::Ascendant:s<900?MoralityRank::Divine:MoralityRank::Celestial;
}
static_assert(RankForAlignment(-900)==MoralityRank::Abyssal&&RankForAlignment(900)==MoralityRank::Celestial,"Ultimate ranks");
static_assert(RankForAlignment(-899)==MoralityRank::Demonic&&RankForAlignment(899)==MoralityRank::Divine,"Ultimate threshold neighbors");
static_assert(RankForAlignment(-750)==MoralityRank::Demonic&&RankForAlignment(750)==MoralityRank::Divine,"Extreme ranks");
static_assert(RankForAlignment(-500)==MoralityRank::Fallen&&RankForAlignment(500)==MoralityRank::Ascendant,"Advanced ranks");
static_assert(RankForAlignment(-250)==MoralityRank::Corrupted&&RankForAlignment(250)==MoralityRank::Virtuous,"Existing ranks");
static_assert(RankForAlignment(-100)==MoralityRank::Awakening&&RankForAlignment(100)==MoralityRank::Awakening,"Shared transition");
static_assert(RankForAlignment(-99)==MoralityRank::Neutral&&RankForAlignment(99)==MoralityRank::Neutral,"Neutral interval");
// The next milestone follows the current path; neutral defaults to the good
// direction. No new score cap, reward, or save field is introduced.
constexpr int NextAlignmentMilestone(int score){
 const int s=ClampAlignment(score), magnitude=s<0?-s:s;
 const int next=magnitude<100?100:magnitude<250?250:magnitude<500?500:
     magnitude<750?750:magnitude<900?900:1000;
 return s<0?-next:next;
}
static_assert(NextAlignmentMilestone(0)==100&&NextAlignmentMilestone(-100)==-250,"Path milestones");
static_assert(NextAlignmentMilestone(749)==750&&NextAlignmentMilestone(750)==900,"Wing and crown milestones");
static_assert(NextAlignmentMilestone(-900)==-1000&&NextAlignmentMilestone(2000)==1000,"Bounded endpoints");
// Reversible, continuous additive overlays. Each rank gradually builds
// intensity; only existing authored hero material controls receive values.
constexpr float AlignmentOverlayStrength(int score){
 const int s=ClampAlignment(score);
 const int magnitude=s<0?-s:s;
 if(magnitude<100)return 0.f;
 if(magnitude<250)return 0.15f*(magnitude-99)/151.f;
 if(magnitude<500)return 0.15f+0.30f*(magnitude-250)/250.f;
 if(magnitude<750)return 0.45f+0.30f*(magnitude-500)/250.f;
 return 0.75f+0.25f*(magnitude-750)/250.f;
}
// Cosmetic only: signed stage selects radiant or abyssal adornments.
constexpr int AlignmentAdornmentStage(int score){
 const int s=ClampAlignment(score);
 return s<=-900?-2:s<=-750?-1:s>=900?2:s>=750?1:0;
}
static_assert(AlignmentAdornmentStage(749)==0&&AlignmentAdornmentStage(-749)==0,"No premature wings");
static_assert(AlignmentAdornmentStage(750)==1&&AlignmentAdornmentStage(-750)==-1,"Wings threshold");
static_assert(AlignmentAdornmentStage(900)==2&&AlignmentAdornmentStage(-900)==-2,"Crown threshold");
// A rank crossing can gain or lose multiple independent adornments at once.
// These flags are derived from the verified score, never persisted separately.
struct AlignmentTransition {bool RankChanged;bool WingsGained;bool WingsLost;bool CrownGained;bool CrownLost;};
constexpr AlignmentTransition PreviewAlignmentTransition(int before,int after){
 const int a=AlignmentAdornmentStage(before), b=AlignmentAdornmentStage(after);
 const bool samePath=(a>0&&b>0)||(a<0&&b<0);
 const bool oldWings=a!=0,newWings=b!=0,oldCrown=a==2||a==-2,newCrown=b==2||b==-2;
 return {RankForAlignment(before)!=RankForAlignment(after),
         newWings&&(!oldWings||!samePath),oldWings&&(!newWings||!samePath),
         newCrown&&(!oldCrown||!samePath),oldCrown&&(!newCrown||!samePath)};
}
static_assert(PreviewAlignmentTransition(749,750).WingsGained,"Divine wings preview");
static_assert(PreviewAlignmentTransition(899,900).CrownGained,"Celestial crown preview");
static_assert(PreviewAlignmentTransition(900,899).CrownLost,"Crown regression preview");
static_assert(PreviewAlignmentTransition(1000,-1000).WingsGained&&PreviewAlignmentTransition(1000,-1000).WingsLost,"Opposite path replacement");
static_assert(!PreviewAlignmentTransition(900,1000).RankChanged&&!PreviewAlignmentTransition(900,1000).CrownGained,"No duplicate unlock");
// Smooth action-driven expansion over the existing finisher lifetime.
// NaN, negative ages and expired cues produce zero without a runtime timer.
constexpr float SeraphFinisherEnvelope(float age,bool reduceMotion){
 if(reduceMotion||!(age>=0.f&&age<0.78f))return 0.f;
 const float t=age/0.78f;
 return 4.f*t*(1.f-t);
}
static_assert(SeraphFinisherEnvelope(0.f,false)==0.f&&SeraphFinisherEnvelope(0.78f,false)==0.f,"Flourish endpoints");
static_assert(SeraphFinisherEnvelope(0.39f,false)==1.f&&SeraphFinisherEnvelope(0.39f,true)==0.f,"Flourish peak and accessibility");
// One shared cooldown prevents switching alignment to chain ascensions.
// Three bounded profiles: restoration, destructive focus, and wider balance.
enum class AscensionPath { Locked, Celestial, Abyssal, Twilight };
struct AscensionProfile {AscensionPath Path;int School;float Radius;float Damage;int Cap;float HealFraction;float StaminaFraction;};
constexpr AscensionProfile AscensionFor(int score,int level){
 if(level<10||level>100)return {AscensionPath::Locked,0,0.f,0.f,0,0.f,0.f};
 if(score>=750)return {AscensionPath::Celestial,2,550.f,52.f,4,0.12f,0.f};
 if(score<=-750)return {AscensionPath::Abyssal,0,500.f,68.f,4,0.f,0.f};
 if(score>-100&&score<100)return {AscensionPath::Twilight,4,650.f,48.f,5,0.f,0.20f};
 return {AscensionPath::Locked,0,0.f,0.f,0,0.f,0.f};
}
inline constexpr float AscensionManaCost=35.f;
inline constexpr float AscensionCooldown=60.f;
inline constexpr float AscensionPresentationSeconds=1.2f;
inline constexpr double AscensionHoldSeconds=0.65;
constexpr bool IsAscensionHold(double seconds){return seconds>=AscensionHoldSeconds&&seconds<=10.0;}
constexpr float AscensionEnvelope(float age,bool reduceMotion){
 if(reduceMotion||!(age>=0.f&&age<AscensionPresentationSeconds))return 0.f;
 const float t=age/AscensionPresentationSeconds;
 return 4.f*t*(1.f-t);
}
static_assert(!IsAscensionHold(0.64)&&IsAscensionHold(0.65)&&!IsAscensionHold(11.0),"Hold bounds");
static_assert(AscensionEnvelope(0.6f,false)==1.f&&AscensionEnvelope(0.6f,true)==0.f,"Presentation peak");
// Clamp future timestamps before subtraction; malformed or distant deadlines
// cannot overflow or lock a character out indefinitely.
constexpr long long AscensionRemainingSeconds(long long deadline,long long now){
 if(now<0||deadline<=now)return 0;
 return deadline-now>60?60:deadline-now;
}
static_assert(AscensionRemainingSeconds(100,90)==10&&AscensionRemainingSeconds(1000,90)==60&&AscensionRemainingSeconds(90,100)==0,"Cooldown restoration bounds");
static_assert(AscensionFor(749,10).Path==AscensionPath::Locked&&AscensionFor(750,10).Path==AscensionPath::Celestial,"Celestial gate");
static_assert(AscensionFor(-750,10).Path==AscensionPath::Abyssal&&AscensionFor(-749,10).Path==AscensionPath::Locked,"Abyssal gate");
static_assert(AscensionFor(0,9).Path==AscensionPath::Locked&&AscensionFor(99,10).Path==AscensionPath::Twilight,"Twilight gate");
// Good-alignment presentation only. No combat, movement or save effects.
struct SeraphPresentation {float WingSpread;float CrownIntensity;float Radiance;};
constexpr SeraphPresentation SeraphVisuals(int score,bool combat,bool finisher,bool reduceMotion){
 const int s=ClampAlignment(score);
 if(s<750)return {0.f,0.f,0.f};
 const float progress=(s-750)/250.f;
 const float crown=s>=900?(s-900)/100.f:0.f;
 const float flourish=finisher&&!reduceMotion?0.20f:0.f;
 return {1.f+0.30f*progress+flourish,
         s>=900?350.f+300.f*crown+(combat&&!reduceMotion?100.f:0.f):0.f,
         0.40f+0.60f*progress};
}
static_assert(SeraphVisuals(749,true,true,false).WingSpread==0.f,"No early seraph");
static_assert(SeraphVisuals(-1000,true,true,false).CrownIntensity==0.f,"Evil unaffected");
static_assert(SeraphVisuals(750,false,false,false).WingSpread==1.f,"Divine threshold");
static_assert(SeraphVisuals(899,false,false,false).CrownIntensity==0.f,"No early crown");
static_assert(SeraphVisuals(900,false,false,false).CrownIntensity==350.f,"Celestial threshold");
static_assert(SeraphVisuals(1000,true,true,false).CrownIntensity==750.f,"Bounded combat glow");
static_assert(SeraphVisuals(1000,true,true,true).CrownIntensity==650.f,"Reduced-motion glow");
static_assert(SeraphVisuals(1000,true,true,true).WingSpread==SeraphVisuals(1000,false,false,false).WingSpread,"No motion flourish when reduced");
static_assert(SeraphVisuals(2000,false,false,false).Radiance==1.f,"Clamped radiant strength");
struct MoralityVisuals {float Radiance;float Corruption;float Angelic;float Demonic;};
constexpr MoralityVisuals AlignmentVisuals(int score){
 const int s=ClampAlignment(score);
 const float strength=AlignmentOverlayStrength(s);
 return {s>0?strength:0.f,s<0?strength:0.f,
         s>=750?(s-749)/251.f:0.f,s<=-750?(-s-749)/251.f:0.f};
}
static_assert(ProtectedResident(true,false,false)&&ProtectedResident(false,true,false)&&ProtectedResident(false,false,true),"Essential roles");
static_assert(!ProtectedResident(false,false,false),"Ordinary resident");
static_assert(ProtectedResident(false,false,false,true,false),"Blacksmith protection");
static_assert(ProtectedResident(false,false,false,false,true),"Innkeeper protection");
static_assert(AlignmentAfterResidentKill(-990,true,false,false,25)==-1000,"Evil cap");
static_assert(AlignmentAfterResidentKill(0,true,true,false,25)==0,"Protected");
static_assert(AlignmentAfterResidentKill(0,false,false,false,25)==0,"Confirmed death only");
static_assert(AlignmentAfterResidentKill(0,true,false,true,25)==0,"Hostile enemy exclusion");
static_assert(AlignmentAfterDeed(-800,900,true)==100,"Redemption");
static_assert(AlignmentAfterDeed(800,-900,true)==-100,"Corruption");
static_assert(AlignmentAfterDeed(999,25,true)==1000,"Good cap");
static_assert(AlignmentAfterDeed(0,500,false)==0,"Unverified deed");
static_assert(AlignmentAfterDeed(-1000,2000,true)==1000,"Full redemption saturation");
static_assert(AlignmentAfterDeed(1000,-2000,true)==-1000,"Full corruption saturation");
static_assert(AlignmentAfterDeed(-1000,1500,true)==500,"Cross-neutral positive deed");
static_assert(AlignmentAfterDeed(1000,-1500,true)==-500,"Cross-neutral negative deed");
static_assert(AlignmentVisuals(1000).Angelic==1.f&&AlignmentVisuals(-1000).Demonic==1.f,"Extreme visuals");
static_assert(AlignmentVisuals(99).Radiance==0.f&&AlignmentVisuals(-99).Corruption==0.f,"Neutral visuals");
static_assert(AlignmentVisuals(100).Radiance>0.f&&AlignmentVisuals(-100).Corruption>0.f,"Awakening overlays");
static_assert(AlignmentOverlayStrength(250)==0.15f&&AlignmentOverlayStrength(-250)==0.15f,"First morality milestone");
static_assert(AlignmentOverlayStrength(500)==0.45f&&AlignmentOverlayStrength(-500)==0.45f,"Advanced morality milestone");
static_assert(AlignmentOverlayStrength(750)==0.75f&&AlignmentOverlayStrength(1000)==1.f,"Extreme morality milestones");
static_assert(AlignmentVisuals(749).Angelic==0.f&&AlignmentVisuals(-749).Demonic==0.f,"Extreme controls remain gated");
static_assert(MoralityTier(-750)==AlignmentTier::Demonic&&MoralityTier(750)==AlignmentTier::Divine,"Extreme tiers");
// Only actionable warnings get recipient-role preference; ordinary
// exchanges still select the closest eligible listener.
constexpr int WarningRecipientTier(int priority,bool guard){
 return priority>100?(guard?2:1):0;
}
static_assert(WarningRecipientTier(156,true)>WarningRecipientTier(156,false),"Guard warning priority");
static_assert(WarningRecipientTier(75,true)==WarningRecipientTier(75,false),"Ordinary news remains neutral");
// Presentation mood only; never authorizes hostile actions or modifies quest state.
enum class Mood { Calm, Uneasy, Afraid, Vigilant, Wary, Resentful, Warm, Loyal };
inline Mood ResolveMood(int bond,int reputation,bool danger,bool credibleReport,bool guard){
 bond=Clamp(bond,-100,100);reputation=Clamp(reputation,-100,100);
 if(danger)return guard?Mood::Vigilant:Mood::Afraid;
 if(reputation<=-50||bond<=-60)return Mood::Resentful;
 if(credibleReport)return guard?Mood::Vigilant:Mood::Uneasy;
 if(reputation<=-15||bond<=-15)return Mood::Wary;
 if(bond>=60)return Mood::Loyal;
 if(bond>=15||reputation>=15)return Mood::Warm;
 return Mood::Calm;
}
// Local welfare is derived from committed deeds, not global alignment.
// Count each authored resident at most once for dialogue and once for contracts.
constexpr int SettlementDeedWeight(int dialogueOutcome,bool completedContract){
 int weight=0;
 switch(dialogueOutcome){
  case static_cast<int>(MoralityChoice::Generosity):weight=1;break;
  case static_cast<int>(MoralityChoice::Mercy):weight=2;break;
  case static_cast<int>(MoralityChoice::ProtectSettlement):weight=3;break;
  case static_cast<int>(MoralityChoice::Cruelty):weight=-3;break;
  case static_cast<int>(MoralityChoice::Betrayal):weight=-2;break;
  default:break;
 }
 return weight+(completedContract?1:0);
}
enum class SettlementWelfare { Distressed, Strained, Stable, Recovering, Thriving };
constexpr SettlementWelfare WelfareForDeeds(int score){
 return score<=-5?SettlementWelfare::Distressed:score<=-2?SettlementWelfare::Strained:
        score>=5?SettlementWelfare::Thriving:score>=2?SettlementWelfare::Recovering:SettlementWelfare::Stable;
}
static_assert(SettlementDeedWeight(-1,false)==0,"No invented deeds");
static_assert(SettlementDeedWeight(static_cast<int>(MoralityChoice::Betrayal),false)==-2,"Broken promises strain local welfare");
static_assert(SettlementDeedWeight(static_cast<int>(MoralityChoice::Betrayal),true)==-1,"Later service partially repairs welfare");
static_assert(SettlementDeedWeight(static_cast<int>(MoralityChoice::Cruelty),true)==-2,"Aid does not erase cruelty");
static_assert(SettlementDeedWeight(static_cast<int>(MoralityChoice::ProtectSettlement),true)==4,"Relief and contract counted once");
static_assert(WelfareForDeeds(-5)==SettlementWelfare::Distressed&&WelfareForDeeds(5)==SettlementWelfare::Thriving,"Welfare endpoints");
// Reversible presentation only: all original pillar bases and road clearances stay fixed.
constexpr float WelfarePillarScale(SettlementWelfare tier){
 switch(tier){
  case SettlementWelfare::Distressed:return 0.55f;
  case SettlementWelfare::Strained:return 0.80f;
  case SettlementWelfare::Recovering:return 1.15f;
  case SettlementWelfare::Thriving:return 1.30f;
  default:return 1.f;
 }
}
static_assert(WelfarePillarScale(SettlementWelfare::Distressed)<WelfarePillarScale(SettlementWelfare::Stable),"Deterioration");
static_assert(WelfarePillarScale(SettlementWelfare::Thriving)>WelfarePillarScale(SettlementWelfare::Stable),"Restoration");
// Personal memory derives only from existing committed dialogue and contract records.
enum class ResidentMemory { None, Declined, Supplies, EmergencyAid, CommunityRelief, Threatened, ContractHelp, ThreatenedButHelped, Betrayed, BetrayedButHelped };
constexpr ResidentMemory ResolveResidentMemory(int dialogueOutcome,bool contractHelp){
 switch(dialogueOutcome){
  case static_cast<int>(MoralityChoice::Cruelty):return contractHelp?ResidentMemory::ThreatenedButHelped:ResidentMemory::Threatened;
  case static_cast<int>(MoralityChoice::Betrayal):return contractHelp?ResidentMemory::BetrayedButHelped:ResidentMemory::Betrayed;
  case static_cast<int>(MoralityChoice::Generosity):return ResidentMemory::Supplies;
  case static_cast<int>(MoralityChoice::Mercy):return ResidentMemory::EmergencyAid;
  case static_cast<int>(MoralityChoice::ProtectSettlement):return ResidentMemory::CommunityRelief;
  case static_cast<int>(MoralityChoice::Neutral):return contractHelp?ResidentMemory::ContractHelp:ResidentMemory::Declined;
  default:return contractHelp?ResidentMemory::ContractHelp:ResidentMemory::None;
 }
}
constexpr Mood ApplyResidentMemoryMood(Mood existing,ResidentMemory memory){
 if(existing!=Mood::Calm)return existing;
 switch(memory){
  case ResidentMemory::Threatened:
  case ResidentMemory::ThreatenedButHelped:
  case ResidentMemory::Betrayed:
  case ResidentMemory::BetrayedButHelped:return Mood::Wary;
  case ResidentMemory::Supplies:
  case ResidentMemory::EmergencyAid:
  case ResidentMemory::CommunityRelief:
  case ResidentMemory::ContractHelp:return Mood::Warm;
  default:return existing;
 }
}
static_assert(RequiresActivePromise(5)&&!RequiresActivePromise(4),"Only betrayal requires a promise");
static_assert(ResolveResidentMemory(static_cast<int>(MoralityChoice::Betrayal),true)==ResidentMemory::BetrayedButHelped,"A later completed contract does not erase betrayal");
static_assert(ResolveResidentMemory(-1,false)==ResidentMemory::None,"Unknown memory");
static_assert(ResolveResidentMemory(0,false)==ResidentMemory::Declined,"Neutral choice remembered");
static_assert(ResolveResidentMemory(static_cast<int>(MoralityChoice::Cruelty),true)==ResidentMemory::ThreatenedButHelped,"Mixed personal history");
static_assert(ApplyResidentMemoryMood(Mood::Afraid,ResidentMemory::Supplies)==Mood::Afraid,"Immediate danger wins");
static_assert(ApplyResidentMemoryMood(Mood::Calm,ResidentMemory::ThreatenedButHelped)==Mood::Wary,"Help does not erase threats");
// Morality influences ordinary social reactions, never combat or quest access.
// Immediate danger, reports and established relationships take precedence.
constexpr Mood ApplyMoralityMood(Mood existing,int alignment,bool guard){
 if(existing!=Mood::Calm)return existing;
 switch(MoralityTier(alignment)){
  case AlignmentTier::Demonic:return guard?Mood::Vigilant:Mood::Afraid;
  case AlignmentTier::Corrupted:return Mood::Wary;
  case AlignmentTier::Virtuous:
  case AlignmentTier::Divine:return Mood::Warm;
  default:return Mood::Calm;
 }
}
static_assert(ApplyMoralityMood(Mood::Calm,-750,false)==Mood::Afraid,"Demonic civilian reaction");
static_assert(ApplyMoralityMood(Mood::Calm,-750,true)==Mood::Vigilant,"Demonic guard reaction");
static_assert(ApplyMoralityMood(Mood::Calm,-250,false)==Mood::Wary,"Corruption");
static_assert(ApplyMoralityMood(Mood::Calm,250,false)==Mood::Warm,"Virtue");
static_assert(ApplyMoralityMood(Mood::Calm,0,false)==Mood::Calm,"Neutral redemption");
static_assert(ApplyMoralityMood(Mood::Loyal,-1000,false)==Mood::Loyal,"Preserve earned bond");
static_assert(ApplyMoralityMood(Mood::Afraid,1000,false)==Mood::Afraid,"Preserve immediate danger");
// Local scout assistance is not recruitment, combat assistance or long-range following.
inline bool CanLocalGuide(int bond,int reputation,double homeDistanceSquared,double heroDistanceSquared,
                          bool safe,bool enabled){
 return enabled&&safe&&bond>=60&&reputation>=0&&std::isfinite(homeDistanceSquared)
  &&std::isfinite(heroDistanceSquared)&&homeDistanceSquared>=0&&homeDistanceSquared<=450.0*450.0
  &&heroDistanceSquared>240.0*240.0&&heroDistanceSquared<=600.0*600.0;
}
// Progression is derived from earned resident bond; no separate XP or save schema.
// Verified contract completion and distinct dungeon victories unlock non-repeatable trust milestones.
inline int ScoutDeedTrust(int current,int victories,bool contractComplete,int reputation){
 if(current<0||!contractComplete||reputation<0||victories<1||victories>30)return current;
 const int target=victories>=5?100:victories>=3?80:60;
 return current<target?target:current;
}
inline int CompanionRank(int bond){return bond>=100?3:bond>=80?2:bond>=60?1:0;}
inline int EffectiveCompanionRole(int rank,int role){return rank>=2&&rank<=3&&role>=1&&role<=2?role:0;}
// Nine two-rank nodes, three branches. Budget is shared across all paths.
constexpr int CompanionNodeCount=9;
inline int CompanionPointBudget(int rank){return rank>=1&&rank<=3?rank*2:0;}
inline int CompanionNodeRank(unsigned mask,int node){return node>=0&&node<CompanionNodeCount?int((mask>>(2*node))&3u):0;}
inline int CompanionPointsSpent(unsigned mask){
 int spent=0;for(int node=0;node<CompanionNodeCount;++node)spent+=CompanionNodeRank(mask,node);return spent;
}
inline bool ValidCompanionTraining(unsigned mask){
 if(mask>>18)return false;
 for(int node=0;node<CompanionNodeCount;++node){
  const int level=CompanionNodeRank(mask,node);
  if(level>2||(level>0&&node%3!=0&&CompanionNodeRank(mask,node-1)==0))return false;
 }
 return CompanionPointsSpent(mask)<=6;
}
constexpr unsigned CompanionTrainingMask=(1u<<18)-1u;
inline bool ValidCompanionProfile(unsigned profile){
 return (profile>>18)<=2u&&ValidCompanionTraining(profile&CompanionTrainingMask);
}
inline unsigned PackCompanionProfile(unsigned training,int role){
 return ValidCompanionTraining(training)&&role>=0&&role<=2?training|(unsigned(role)<<18):0u;
}
inline bool CanTrainCompanion(unsigned mask,int rank,int role,int node){
 if(!ValidCompanionTraining(mask)||rank<1||rank>3||role<0||role>2||node<0||node>=CompanionNodeCount
     ||node/3!=role||(role>0&&rank<2)||CompanionPointsSpent(mask)>=CompanionPointBudget(rank)
     ||CompanionNodeRank(mask,node)>=2||rank<1+node%3)return false;
 return node%3==0||CompanionNodeRank(mask,node-1)>0;
}
inline unsigned TrainCompanion(unsigned mask,int rank,int role,int node){
 return CanTrainCompanion(mask,rank,role,node)?mask+(1u<<(2*node)):mask;
}
inline int ActiveCompanionTraining(unsigned mask,int rank,int role,int node){
 if(!ValidCompanionTraining(mask)||CompanionPointsSpent(mask)>CompanionPointBudget(rank)
     ||rank<1||rank>3||role<0||role>2||node<0||node>=CompanionNodeCount
     ||node/3!=role||(role>0&&rank<2)||rank<1+node%3)return 0;
 return CompanionNodeRank(mask,node);
}
// Earned veteran perks are derived, not spendable points or persistent flags.
enum class CompanionPerk { None, Fieldcraft, ShieldExpert, Precision };
inline CompanionPerk VeteranPerk(int rank,int role){
 if(rank!=3)return CompanionPerk::None;
 const int Effective=EffectiveCompanionRole(rank,role);
 return Effective==1?CompanionPerk::ShieldExpert:Effective==2?CompanionPerk::Precision:CompanionPerk::Fieldcraft;
}
inline double CompanionCoverCooldown(int rank,int role){return VeteranPerk(rank,role)==CompanionPerk::ShieldExpert?8.0:12.0;}
inline double CompanionCoverRange(int rank,int role){return VeteranPerk(rank,role)==CompanionPerk::Fieldcraft?350.0:300.0;}
inline double CompanionStrikeRange(int rank,int role){return VeteranPerk(rank,role)==CompanionPerk::Fieldcraft?220.0:180.0;}
inline float CompanionExtraPosture(int rank,int role){return VeteranPerk(rank,role)==CompanionPerk::Precision?4.f:0.f;}
inline float CompanionStrikeDamage(int rank,int role=0){
 const float Base=rank==3?10.f:rank==2?8.f:rank==1?6.f:0.f;
 const int Effective=EffectiveCompanionRole(rank,role);
 return Effective==1?Base-2.f:Effective==2?std::fmin(Base+2.f,10.f):Base;
}
// A local companion can mitigate one ordinary directional hit per cooldown.
inline float CompanionCover(float damage,double elapsed,double distanceSquared,bool eligible,int rank=1,int role=0,unsigned training=0){
 const auto Active=[&](int node){return ActiveCompanionTraining(training,rank,role,node);};
 const double Range=CompanionCoverRange(rank,role)+10.0*Active(0)+10.0*Active(2);
 const double TrainingRecovery=Active(3)+Active(5);
 if(!eligible||rank<1||rank>3||!std::isfinite(damage)||damage<=0.f||!std::isfinite(elapsed)||elapsed+TrainingRecovery<CompanionCoverCooldown(rank,role)
    ||!std::isfinite(distanceSquared)||distanceSquared<0.0||distanceSquared>Range*Range)return 0.f;
 const float Fraction=rank==3?0.20f:rank==2?0.18f:0.15f;
 const float Cap=rank==3?16.f:rank==2?14.f:12.f;
 const int Effective=EffectiveCompanionRole(rank,role);
 const float Shift=Effective==1?0.04f:Effective==2?-0.04f:0.f;
 const float CapShift=Effective==1?2.f:Effective==2?-2.f:0.f;
 return std::fmin(damage*(Fraction+Shift+0.01f*Active(4)),Cap+CapShift+Active(1)+Active(5));
}
// Threat notifications are bounded to genuine nearby enemy attack commitments.
inline bool CanReportCompanionThreat(double now,double heroTargetDistanceSquared,double scoutHeroDistanceSquared){
 return std::isfinite(now)&&now>=0&&std::isfinite(heroTargetDistanceSquared)
    &&heroTargetDistanceSquared>=0&&heroTargetDistanceSquared<=350.0*350.0
    &&std::isfinite(scoutHeroDistanceSquared)&&scoutHeroDistanceSquared>=0
    &&scoutHeroDistanceSquared<=500.0*500.0;
}
// Counter attacks are committed to a nearby follower, never retargeted mid-swing.
inline bool CanCompanionCounter(double distanceSquared,double range,double heroDistanceSquared,bool eligible){
 return eligible&&std::isfinite(distanceSquared)&&distanceSquared>=0&&std::isfinite(range)
    &&range>0&&range<=600.0&&distanceSquared<=range*range
    &&std::isfinite(heroDistanceSquared)&&heroDistanceSquared>=0&&heroDistanceSquared<=500.0*500.0;
}
inline float FollowerIncomingDamage(float damage,int armorTier,bool braced){
 if(!std::isfinite(damage)||damage<=0.f)return 0.f;
 const float Armor=1.f-0.01f*Clamp(armorTier,0,25);
 return std::fmin(damage,100.f)*Armor*(braced?0.5f:1.f);
}
// Keep offensive support and tactical withdrawal on the same health boundary.
// Movement budget per existing follower pulse, not a new timer. Brake near
// the destination and discard momentum after a pause or blocked move.
inline double FollowerStepBudget(double remaining,double previousStep,double elapsed,double maxStep=60.0){
 if(!std::isfinite(remaining)||remaining<=0||!std::isfinite(maxStep)||maxStep<=0||maxStep>100.0)return 0.0;
 const double previous=std::isfinite(previousStep)&&previousStep>=0&&
     std::isfinite(elapsed)&&elapsed>=0&&elapsed<=0.4?std::fmin(previousStep,maxStep):0.0;
 const double braking=std::fmin(maxStep,std::fmax(12.0,remaining*0.5));
 return std::fmin(remaining,std::fmin(braking,previous+24.0));
}
// Hysteresis keeps formation stable around the walk/idle threshold.
inline bool CompanionTravelFormation(double speedSquared,double verticalSpeed,bool wasTraveling,bool inCombat){
 if(inCombat||!std::isfinite(speedSquared)||speedSquared<0.0||!std::isfinite(verticalSpeed)||std::fabs(verticalSpeed)>=100.0)return false;
 const double threshold=wasTraveling?80.0:120.0;
 return speedSquared>threshold*threshold;
}
inline float CompanionTravelStepCap(double heroSpeed,double separationSquared){
 if(!std::isfinite(heroSpeed)||heroSpeed<0.0||!std::isfinite(separationSquared)||separationSquared<0.0)return 60.f;
 // Extra walking catch-up remains under the existing 100-unit safety ceiling.
 if(separationSquared>=900.0*900.0)return 100.f;
 if(separationSquared>=500.0*500.0)return 90.f;
 return heroSpeed>=550.0?80.f:heroSpeed>=300.0?70.f:60.f;
}
inline bool CanCompanionSupportOffensively(float health){
 return std::isfinite(health)&&health>25.f&&health<=100.f;
}
inline bool FreshCompanionThreat(double now,double observedAt,float health,double heroDistanceSquared){
 return std::isfinite(now)&&std::isfinite(observedAt)&&now>=0&&observedAt>=0
     &&now>=observedAt&&now-observedAt<=2.0&&std::isfinite(health)&&health>0.f
     &&std::isfinite(heroDistanceSquared)&&heroDistanceSquared>=0&&heroDistanceSquared<=350.0*350.0;
}
enum class CompanionTactic { Follow, Intercept, Flank, Withdraw };
inline CompanionTactic SelectCompanionTactic(float health,int rank,int role,bool threat){
 if(!threat||!std::isfinite(health)||health<=0.f||health>100.f||rank<1)return CompanionTactic::Follow;
 if(!CanCompanionSupportOffensively(health))return CompanionTactic::Withdraw;
 const int Effective=EffectiveCompanionRole(rank,role);
 return Effective==1?CompanionTactic::Intercept:Effective==2?CompanionTactic::Flank:CompanionTactic::Follow;
}
// Catch-up is only for healthy followers outside combat after sustained separation.
inline bool CanRecoverFollower(double distanceSquared,double separatedSeconds,bool eligible){
 return eligible&&std::isfinite(distanceSquared)&&distanceSquared>=1800.0*1800.0
    &&std::isfinite(separatedSeconds)&&separatedSeconds>=8.0;
}
inline bool ValidCompanionParty(bool recruited,int stance,float health,long long readyUtc){
 return stance>=0&&stance<=2&&std::isfinite(health)&&health>=0.f&&health<=100.f
     &&readyUtc>=0&&readyUtc<=253402300799LL&&(recruited||(stance==2&&health==100.f));
}
inline double CompanionAbilityCooldown(int accessoryTier){return 30.0-0.2*Clamp(accessoryTier,0,25);}
inline bool CanActivateCompanionAbility(int rank,int role,float health,double now,double ready,bool eligible){
 return eligible&&rank>=2&&rank<=3&&role>=0&&role<=2&&std::isfinite(health)
    &&health>0.f&&health<=100.f&&(role!=0||health<100.f)&&std::isfinite(now)
    &&now>=0&&std::isfinite(ready)&&now>=ready;
}
// Session-only pressure memory: count separate verified attack commitments,
// not repeated polling of a single live threat. No additional combat actions.
struct CompanionThreatMemory {
 double LastAt=-1.0;
 int Count=0;
 void Observe(double now){
  if(!std::isfinite(now)||now<0.0)return;
  if(Count>0&&now>=LastAt&&now-LastAt<1.0)return;
  Count=(Count>0&&now>=LastAt&&now-LastAt<=8.0)?(Count<3?Count+1:3):1;
  LastAt=now;
 }
 bool PreferDefense(double now,int role)const{
  return (role==0||role==1)&&Count>=2&&std::isfinite(now)&&now>=LastAt&&now-LastAt<=8.0;
 }
};
// Only a recent player hit or verified enemy attack commitment qualifies for assistance.
inline bool CanCompanionStrike(double age,double cooldown,double scoutDistanceSquared,
                               double heroDistanceSquared,bool eligible,int rank=1,int role=0,unsigned training=0){
 const auto Active=[&](int node){return ActiveCompanionTraining(training,rank,role,node);};
 const double RequiredCooldown=(EffectiveCompanionRole(rank,role)==2?6.0:8.0)-0.5*Active(8);
 const double Range=CompanionStrikeRange(rank,role)+10.0*Active(2)+10.0*Active(6);
 return eligible&&std::isfinite(age)&&age>=0&&age<=5.0&&std::isfinite(cooldown)&&cooldown>=RequiredCooldown
  &&std::isfinite(scoutDistanceSquared)&&scoutDistanceSquared>=0&&scoutDistanceSquared<=Range*Range
  &&std::isfinite(heroDistanceSquared)&&heroDistanceSquared>=0&&heroDistanceSquared<=350.0*350.0;
}
// Select only existing authored watch points. Reports never authorize pursuit.
enum class WatchPoint { Unchanged, West, East, North, South };
inline WatchPoint GuardWatchPoint(double dx,double dy,int confidence,bool available){
 if(!available||confidence<56||confidence>100||!std::isfinite(dx)||!std::isfinite(dy))return WatchPoint::Unchanged;
 if(std::fabs(dx)<=10.0&&std::fabs(dy)<=10.0)return WatchPoint::Unchanged;
 if(std::fabs(dx)>=std::fabs(dy))return dx<0?WatchPoint::West:WatchPoint::East;
 return dy<0?WatchPoint::South:WatchPoint::North;
}
// Stable watch sectors distribute guards without a new coordinator or
// per-guard state. A credible local report takes precedence over the sector.
constexpr WatchPoint RegionalWatchSector(unsigned residentHash){
 return residentHash%4u==0u?WatchPoint::West:residentHash%4u==1u?WatchPoint::East:
        residentHash%4u==2u?WatchPoint::North:WatchPoint::South;
}
static_assert(RegionalWatchSector(0u)==WatchPoint::West&&RegionalWatchSector(1u)==WatchPoint::East,"distributed horizontal watch");
static_assert(RegionalWatchSector(2u)==WatchPoint::North&&RegionalWatchSector(3u)==WatchPoint::South,"distributed vertical watch");
static_assert(RegionalWatchSector(4u)==RegionalWatchSector(0u),"stable bounded sector");
// 0 unknown, 1 available, 2 active, 3 completed. Only explicit host approval advances state.
inline bool CanTransition(int from,int to,bool repeatable,bool cooldownElapsed){
 return (from==0&&to==1)||(from==1&&to==2)||(from==2&&(to==1||to==3))||(from==3&&to==1&&repeatable&&cooldownElapsed);
}
}
