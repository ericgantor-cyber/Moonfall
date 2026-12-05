#pragma once
// Read-only conversation branches, shared by Canvas labels and runtime.
namespace MoonfallConversationFollowup {
constexpr int TopicCount=6;
constexpr int AnswerCount=2;
struct Branch { const char* Question[AnswerCount]; const char* Reply[AnswerCount]; };
inline constexpr Branch Branches[]={
 {{"What keeps you busy?","Do you enjoy your work?"},{"There is always something that needs doing around a settlement.","Some days are better than others, but honest work has its rewards."}},
 {{"What should I watch for?","How certain is the news?"},{"Conditions change quickly. Keep your eyes open beyond the settlement.","I can only speak for what I know; stories travel faster than facts."}},
 {{"What matters to you?","Can your opinion change?"},{"I pay more attention to deeds than promises.","Of course. What people do next matters as much as what they did before."}},
 {{"What do you hope for?","What do you value most?"},{"I would like to have a little more time for the things I enjoy.","Good company and a place where I feel welcome."}},
 {{"Where did the stories come from?","Are the legends true?"},{"People pass stories down around hearths and on long journeys.","Some are exaggerated. I would not mistake an old tale for proof."}},
 {{"What will you remember?","Can the past be put right?"},{"The choices people make when others need them are hard to forget.","The past cannot be undone, but the next choice is still yours."}}
};
constexpr bool ValidTopic(int topic){return topic>=0&&topic<TopicCount;}
constexpr bool ValidChoice(int choice){return choice>=0&&choice<AnswerCount;}
constexpr const char* Question(int topic,int choice){return ValidTopic(topic)&&ValidChoice(choice)?Branches[topic].Question[choice]:nullptr;}
constexpr const char* Reply(int topic,int choice){return ValidTopic(topic)&&ValidChoice(choice)?Branches[topic].Reply[choice]:nullptr;}
static_assert(sizeof(Branches)/sizeof(Branches[0])==TopicCount,"Every topic has follow-up choices");
static_assert(Question(0,0)!=nullptr&&Reply(5,1)!=nullptr,"Valid endpoints");
static_assert(Question(-1,0)==nullptr&&Reply(6,0)==nullptr&&Reply(0,2)==nullptr,"Reject invalid choices");
}
