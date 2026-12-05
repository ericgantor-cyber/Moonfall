#pragma once
#include "MoonfallDamnationDistrictQuest.h"
namespace MoonfallDamnationPolitics {
enum class Allegiance { Undecided, Loyalists, Exiles, Accord };
constexpr bool Valid(int choice,int evidence){
 return choice>=0&&choice<=3&&MoonfallDamnationDistrictQuest::Valid(evidence)&&
 (choice==0||MoonfallDamnationDistrictQuest::Completed(evidence)==3);
}
constexpr int Choose(int current,int choice,int evidence){
 return current==0&&choice>=1&&choice<=3&&Valid(choice,evidence)?choice:-1;
}
struct Faction {const char* Name;const char* Pledge;const char* Consequence;};
inline constexpr Faction Factions[]={
 {"Ember Crown","Back the Ember Crown","The loyalists guard the old crown. The exiles reject your pledge."},
 {"Free Exiles","Back the Free Exiles","The exiles protect the broken oath. The loyalists reject your pledge."},
 {"Ashen Accord","Broker the Ashen Accord","The three districts agree to preserve the oath without pledging to the throne."}
};
constexpr int Standing(int choice,int faction){
 if(choice<1||choice>3||faction<0||faction>2)return 0;
 if(choice==3)return faction==2?2:1;
 return choice-1==faction?2:(faction==2?0:-2);
}
constexpr const char* Reaction(int choice,int district){
 if(district<0||district>2||choice<1||choice>3)return "";
 return choice==3?"The Ashen Accord stands. No crown owns the oath.":
 district==0?(choice==1?"The Ember Crown recognizes your pledge.":"The Ember Crown rejects your allegiance."):
 district==2?(choice==2?"The Free Exiles recognize your pledge.":"The Free Exiles reject your allegiance."):
 "The archive records your choice without altering the evidence.";
}
}
