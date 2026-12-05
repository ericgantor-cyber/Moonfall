#pragma once
#include <string_view>
// Read-only conversation branches, shared by Canvas labels and runtime.
namespace MoonfallConversationFollowup {
constexpr int TopicCount=8;
constexpr int RomanceTopic=7;
constexpr int AffectionTopic=6;
constexpr int AnswerCount=2;
struct Branch { const char* Question[AnswerCount]; const char* Reply[AnswerCount]; };
inline constexpr Branch Branches[]={
 {{"What keeps you busy?","Do you enjoy your work?"},{"There is always something that needs doing around a settlement.","Some days are better than others, but honest work has its rewards."}},
 {{"What should I watch for?","How certain is the news?"},{"Conditions change quickly. Keep your eyes open beyond the settlement.","I can only speak for what I know; stories travel faster than facts."}},
 {{"What matters to you?","Can your opinion change?"},{"I pay more attention to deeds than promises.","Of course. What people do next matters as much as what they did before."}},
 {{"What do you hope for?","What do you value most?"},{"I would like to have a little more time for the things I enjoy.","Good company and a place where I feel welcome."}},
 {{"Where did the stories come from?","Are the legends true?"},{"People pass stories down around hearths and on long journeys.","Some are exaggerated. I would not mistake an old tale for proof."}},
 {{"What will you remember?","Can the past be put right?"},{"The choices people make when others need them are hard to forget.","The past cannot be undone, but the next choice is still yours."}},
 {{"Ask for a hug","Ask for a kiss"},{"May I hug you?","May I kiss you?"}},
 {{"Express romantic interest","Ask about our relationship"},{"I would like to know you better.","Let us talk about what we want."}}
};
constexpr bool ValidTopic(int topic){return topic>=0&&topic<TopicCount;}
constexpr bool ValidChoice(int choice){return choice>=0&&choice<AnswerCount;}
constexpr const char* Question(int topic,int choice){return ValidTopic(topic)&&ValidChoice(choice)?Branches[topic].Question[choice]:nullptr;}
constexpr const char* Reply(int topic,int choice){return ValidTopic(topic)&&ValidChoice(choice)?Branches[topic].Reply[choice]:nullptr;}
static_assert(sizeof(Branches)/sizeof(Branches[0])==TopicCount,"Every topic has follow-up choices");
static_assert(Question(0,0)!=nullptr&&Reply(5,1)!=nullptr,"Valid endpoints");
static_assert(Question(-1,0)==nullptr&&Reply(8,0)==nullptr&&Reply(0,2)==nullptr,"Reject invalid choices");
// Blacksmith advice is derived from actual campaign progress, not quest rewards.
constexpr const char* ForgeProgressReply(int victories,int danger){
 if(victories<0||victories>5||danger<0||danger>100)return nullptr;
 if(danger>=65)return "The supply roads are too dangerous. Keep your equipment in good repair before venturing out.";
 if(danger>=35)return "We are short of materials. Clearing the dungeons and letting the roads settle will help the forge.";
 if(victories<3)return "Clear three local dungeon bosses and the recovered supplies can reduce reforge and ascension costs.";
 if(victories<5)return "The recovered supplies help our work. Clear the last local bosses to improve our crafting efficiency further.";
 return "The local dungeon bosses have fallen. Reforging and rarity ascension here now use fewer materials.";
}
static_assert(ForgeProgressReply(-1,0)==nullptr&&ForgeProgressReply(5,101)==nullptr,"Invalid region progress");
static_assert(std::string_view(ForgeProgressReply(5,65)).find("dangerous")!=std::string_view::npos,"Safety first");
static_assert(std::string_view(ForgeProgressReply(2,34)).find("three")!=std::string_view::npos,"Next milestone");
static_assert(std::string_view(ForgeProgressReply(5,34)).find("fewer materials")!=std::string_view::npos,"Confirmed benefit");
enum class Perspective { Work, Values, Hopes };
struct RolePerspective { const char* Role; const char* Work; const char* Values; const char* Hopes; };
inline constexpr RolePerspective Perspectives[]={
 {"Innkeeper","I enjoy seeing weary travelers finally relax.","A guest should feel safe under my roof.","I hope to leave this inn in good hands one day."},
 {"Cook","I enjoy turning simple ingredients into something memorable.","A full plate and a fair share matter to me.","I would like to learn recipes from every province."},
 {"Maid","I take pride in leaving a room better than I found it.","A little respect for the people who do the quiet work goes a long way.","I hope to have more time for my own plans."},
 {"Guest","I enjoy discovering how different settlements live.","A trustworthy traveling companion is worth a great deal.","I hope the next road leads somewhere I have never seen."},
 {"Guard","I enjoy a shift that ends without anyone getting hurt.","Keeping people safe matters more than looking formidable.","I hope to see the next generation grow up in peace."},
 {"Scout","I enjoy finding a route that others overlooked.","Knowing when to turn back matters as much as courage.","I hope to chart a path that makes travel easier for others."},
 {"Merchant","I enjoy finding something a customer has searched for.","A fair deal matters more than a quick profit.","I hope to build a trade that survives the next hard winter."},
 {"Blacksmith","I enjoy hearing that a tool I made has lasted for years.","Careful workmanship matters more than an impressive display.","I hope to pass on what I have learned at the forge."},
 {"Scholar","I enjoy finding a better question than the one I started with.","An honest uncertainty is better than an invented answer.","I hope to preserve stories that might otherwise disappear."},
 {"Tinker","I enjoy making something broken useful again.","A repair should be understandable to the next person.","I hope to invent something ordinary people can rely on."},
 {"Elder","I enjoy having time to listen to the younger folk.","Kindness and keeping one's word matter to me.","I hope the people here remember to look after one another."},
 {"Citizen","I enjoy the small routines that make this place home.","Good neighbors matter more than grand promises.","I hope to make a little more time for the people I love."}
};
constexpr const char* PersonalReply(std::string_view role,Perspective perspective){
 for(const auto& entry:Perspectives)if(role==entry.Role){
  switch(perspective){
   case Perspective::Work:return entry.Work;
   case Perspective::Values:return entry.Values;
   case Perspective::Hopes:return entry.Hopes;
  }
 }
 return nullptr;
}
constexpr bool PerspectiveCoverage(){
 for(unsigned i=0;i<sizeof(Perspectives)/sizeof(Perspectives[0]);++i){
  const auto& entry=Perspectives[i];
  if(!*entry.Role||!*entry.Work||!*entry.Values||!*entry.Hopes)return false;
  for(unsigned j=i+1;j<sizeof(Perspectives)/sizeof(Perspectives[0]);++j)
   if(std::string_view(entry.Role)==Perspectives[j].Role)return false;
 }
 return true;
}
static_assert(sizeof(Perspectives)/sizeof(Perspectives[0])==12,"All professions");
static_assert(PerspectiveCoverage(),"Unique roles with complete perspectives");
static_assert(PersonalReply("unknown",Perspective::Work)==nullptr,"Unknown role uses generic fallback");
static_assert(PersonalReply("Cook",static_cast<Perspective>(99))==nullptr,"Invalid perspective");
enum class TemperamentTopic { Company, Trust, Reconciliation };
struct TemperamentPerspective { const char* Name; const char* Company; const char* Trust; const char* Reconciliation; };
inline constexpr TemperamentPerspective TemperamentPerspectives[]={
 {"Balanced","I like a little company and a little quiet.","I prefer to judge people by what they do.","A disagreement need not become a feud."},
 {"Warm","A friendly face makes the day feel shorter.","I try to look for the good in people.","I would rather talk things through than carry a quarrel home."},
 {"Reserved","I enjoy company best in small doses.","Trust is something I give slowly.","I need time to think before I can put a disagreement behind me."},
 {"Patient","I enjoy listening without rushing anyone.","People deserve time to show what they mean.","A little patience can mend a surprising amount."},
 {"Proud","I like doing things well enough to stand by them.","Respect matters to me more than praise.","An apology means little until the behavior changes."},
 {"Dutiful","I am happiest when the day's work is done properly.","Keeping promises matters more than making them.","I prefer to settle differences and get back to the work."}
};
constexpr const char* TemperamentReply(std::string_view name,TemperamentTopic topic){
 for(const auto& entry:TemperamentPerspectives)if(name==entry.Name){
  switch(topic){
   case TemperamentTopic::Company:return entry.Company;
   case TemperamentTopic::Trust:return entry.Trust;
   case TemperamentTopic::Reconciliation:return entry.Reconciliation;
  }
 }
 return nullptr;
}
constexpr bool TemperamentCoverage(){
 for(unsigned i=0;i<sizeof(TemperamentPerspectives)/sizeof(TemperamentPerspectives[0]);++i){
  const auto& e=TemperamentPerspectives[i];
  if(!*e.Name||!*e.Company||!*e.Trust||!*e.Reconciliation)return false;
  for(unsigned j=i+1;j<sizeof(TemperamentPerspectives)/sizeof(TemperamentPerspectives[0]);++j)
   if(std::string_view(e.Name)==TemperamentPerspectives[j].Name)return false;
 }
 return true;
}
static_assert(sizeof(TemperamentPerspectives)/sizeof(TemperamentPerspectives[0])==6,"Six temperaments");
static_assert(TemperamentCoverage(),"Complete distinct profiles");
static_assert(TemperamentReply("unknown",TemperamentTopic::Trust)==nullptr,"Unknown temperament fallback");
static_assert(TemperamentReply("Warm",static_cast<TemperamentTopic>(99))==nullptr,"Reject invalid topic");
}
