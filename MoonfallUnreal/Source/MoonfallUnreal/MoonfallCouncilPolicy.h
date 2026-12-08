#pragma once
#include "MoonfallDivineAbilities.h"
namespace MoonfallCouncil {
using namespace MoonfallDivineAbilities;
struct Pair { God A,B; };
inline constexpr Pair Pairs[]={{God::Z,God::Nyra},{God::Z,God::Morvella},{God::Z,God::Dom},{God::Nyra,God::Morvella},{God::Nyra,God::Dom},{God::Morvella,God::Dom}};
inline constexpr int PairIndex(God A,God B){for(int I=0;I<6;++I)if((Pairs[I].A==A&&Pairs[I].B==B)||(Pairs[I].B==A&&Pairs[I].A==B))return I;return -1;}
inline constexpr const char* Name(God G){return G==God::Z?"Z":G==God::Nyra?"Nyra":G==God::Morvella?"Morvella":G==God::Dom?"Dom":"";}
enum class Topic { Accord, Dispute, Remembrance, MortalWorld };
inline constexpr Topic Agenda(int Round,int Index,int History,int Morality){
 if(Round<0||Index<0||Index>=6||!ValidDefeatHistory(History))return Topic::Accord;
 if(History&&Round%3==2)return Topic::Remembrance;
 if(Morality>=50||Morality<=-50)return Round%2==0?Topic::MortalWorld:Topic::Dispute;
 const auto T=static_cast<Topic>((Round%4+Index)%4);
 return T==Topic::Remembrance&&!History?Topic::Accord:T;
}
inline constexpr bool Available(Pair P,int History){return ValidDefeatHistory(History)&&KnowsGod(P.A,P.B)&&!HasDefeat(History,P.A)&&!HasDefeat(History,P.B);}
inline constexpr int UpdateStanding(int Previous,Topic T){
 const int V=Previous<-100?-100:Previous>100?100:Previous;
 const int D=T==Topic::Accord?5:T==Topic::Dispute?-5:T==Topic::Remembrance?2:0;
 return V+D<-100?-100:V+D>100?100:V+D;
}
inline constexpr const char* Standing(int V){return V<=-40?"Hostile":V<=-10?"Strained":V>=40?"Close":V>=10?"Respectful":"Neutral";}
inline constexpr const char* Opening(God G,Topic T){
 if(!IsKnownGod(G)||static_cast<int>(T)<0||static_cast<int>(T)>3)return "";
 constexpr const char* L[4][4]={
 {"We can share the silence.","I will not surrender the void.","The absent leave echoes.","Mortals choose their shadows."},
 {"The moon lights a common path.","The eclipse answers to no throne.","I remember the absent.","Mortals watch our choices."},
 {"Even death honors agreements.","No promise outruns consequences.","Remember the fallen by name.","Mortal choices outlive them."},
 {"I will hear your terms.","My power is not yours to command.","Even kings remember the fallen.","Mortals answer for their deeds."}};
 return L[static_cast<int>(G)-1][static_cast<int>(T)];
}
inline constexpr const char* Reply(God G,Topic T){
 if(!IsKnownGod(G)||static_cast<int>(T)<0||static_cast<int>(T)>3)return "";
 constexpr const char* L[4][4]={
 {"Then speak your terms.","Your will does not bind mine.","Their echoes remain.","The choice remains theirs."},
 {"Then let us begin.","I will not be ruled by fear.","Their memory belongs here.","Let their deeds speak."},
 {"An agreement must have meaning.","Words do not change fate.","We owe them remembrance.","Every deed has a consequence."},
 {"A hearing is not surrender.","Then we disagree.","I have not forgotten.","Let them prove themselves."}};
 return L[static_cast<int>(G)-1][static_cast<int>(T)];
}
}
