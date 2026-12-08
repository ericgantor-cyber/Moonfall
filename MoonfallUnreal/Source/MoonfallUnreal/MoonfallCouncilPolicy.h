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
// The four gods are family by canon, regardless of their current standing.
// No configurable unrelated/romantic state exists for these six pairs.
enum class FamilyBond { Estranged, Strained, Kin, Close, Devoted, Mourning };
struct FamilyState { int Standing=0; int Trust=35; };
inline constexpr int ClampFamily(int V,int Min,int Max){return V<Min?Min:V>Max?Max:V;}
inline constexpr bool ValidFamilyRecord(int V){return V>=0&&V<=20300;}
inline constexpr int PackFamily(FamilyState S){
 return ClampFamily(S.Trust,0,100)*201+ClampFamily(S.Standing,-100,100)+100;
}
inline constexpr int DefaultFamilyRecord=PackFamily({});
inline constexpr FamilyState UnpackFamily(int V){
 return ValidFamilyRecord(V)?FamilyState{V%201-100,V/201}:FamilyState{};
}
inline constexpr FamilyState AdvanceFamily(FamilyState Old,Topic T){
 const int Score=UpdateStanding(Old.Standing,T);
 const int Delta=T==Topic::Accord?8:T==Topic::Dispute?-12:T==Topic::Remembrance?4:1;
 return {Score,ClampFamily(ClampFamily(Old.Trust,0,100)+Delta,0,100)};
}
inline constexpr FamilyBond BondFor(FamilyState S,bool Mourning){
 if(Mourning)return FamilyBond::Mourning;
 if(S.Standing<=-40||S.Trust<=5)return FamilyBond::Estranged;
 if(S.Standing<=-10||S.Trust<20)return FamilyBond::Strained;
 if(S.Standing>=45&&S.Trust>=75)return FamilyBond::Devoted;
 if(S.Standing>=15&&S.Trust>=50)return FamilyBond::Close;
 return FamilyBond::Kin;
}
// Political accord and personal loyalty can diverge. Events require a
// fitting agenda and pre-existing trust, rather than inventing a feud.
enum class FamilyEvent { Ordinary, Rivalry, Betrayal, Reconciliation, Solidarity, Grief };
inline constexpr FamilyEvent SelectFamilyEvent(FamilyState S,Topic T,int Round,int PairId,bool NewLoss){
 if(Round<0||PairId<0||PairId>=6)return FamilyEvent::Ordinary;
 if(NewLoss||T==Topic::Remembrance)return FamilyEvent::Grief;
 const int Slot=(Round%6+PairId)%6;
 if(T==Topic::Dispute){
  if(S.Trust>=60&&S.Standing>=15&&Slot==0)return FamilyEvent::Betrayal;
  if(S.Standing<=-10||S.Trust<20)return FamilyEvent::Rivalry;
 }
 if(T==Topic::Accord){
  if((S.Standing<0||S.Trust<35)&&Slot%2==0)return FamilyEvent::Reconciliation;
  if(S.Trust>=65&&S.Standing>=25)return FamilyEvent::Solidarity;
 }
 return FamilyEvent::Ordinary;
}
inline constexpr FamilyState ResolveFamilyEvent(FamilyState Old,Topic T,FamilyEvent E){
 const auto S=AdvanceFamily(Old,T);
 int StandingDelta=0,TrustDelta=0;
 switch(E){
 case FamilyEvent::Betrayal: StandingDelta=-20;TrustDelta=-30;break;
 case FamilyEvent::Rivalry: StandingDelta=-3;break;
 case FamilyEvent::Reconciliation: StandingDelta=8;TrustDelta=10;break;
 case FamilyEvent::Solidarity: TrustDelta=4;break;
 case FamilyEvent::Grief: return AdvanceFamily(Old,Topic::Remembrance);
 default:break;
 }
 return {ClampFamily(S.Standing+StandingDelta,-100,100),ClampFamily(S.Trust+TrustDelta,0,100)};
}
// Historical state is separate from current trust: forgiveness does not erase history.
struct FamilyMemory { int Betrayals=0, Repairs=0, Grudge=0; bool Oath=false; };
inline constexpr int MaxFamilyMemory=2019999;
inline constexpr bool ValidFamilyMemory(int V){return V>=0&&V<=MaxFamilyMemory;}
inline constexpr int PackMemory(FamilyMemory M){
 return (M.Oath?1010000:0)+ClampFamily(M.Grudge,0,100)*10000+
  ClampFamily(M.Repairs,0,99)*100+ClampFamily(M.Betrayals,0,99);
}
inline constexpr FamilyMemory UnpackMemory(int V){
 if(!ValidFamilyMemory(V))return {};
 return {V%100,(V/100)%100,(V%1010000)/10000,V>=1010000};
}
inline constexpr FamilyEvent RememberedEvent(FamilyState S,FamilyMemory M,Topic T,int Round,int PairId,bool NewLoss){
 auto E=SelectFamilyEvent(S,T,Round,PairId,NewLoss);
 // A promise must actually have been made before it can be broken.
 if(E==FamilyEvent::Betrayal&&!M.Oath)E=FamilyEvent::Ordinary;
 if(NewLoss||T==Topic::Remembrance)return E;
 if(T==Topic::Accord&&M.Grudge>=20&&Round>=0&&PairId>=0&&PairId<6)return FamilyEvent::Reconciliation;
 if(T==Topic::Dispute&&M.Grudge>=35&&E==FamilyEvent::Ordinary)return FamilyEvent::Rivalry;
 return E;
}
inline constexpr FamilyMemory RememberEvent(FamilyMemory M,FamilyEvent E){
 if(E==FamilyEvent::Solidarity&&M.Grudge<20)M.Oath=true;
 if(E==FamilyEvent::Betrayal&&M.Oath){
  M.Oath=false;M.Betrayals=ClampFamily(M.Betrayals+1,0,99);M.Grudge=ClampFamily(M.Grudge+45,0,100);
 }
 if(E==FamilyEvent::Rivalry)M.Grudge=ClampFamily(M.Grudge+5,0,100);
 if(E==FamilyEvent::Reconciliation){
  if(M.Grudge>0)M.Repairs=ClampFamily(M.Repairs+1,0,99);
  M.Grudge=ClampFamily(M.Grudge-25,0,100);
 }
 return M;
}
inline constexpr const char* MemorySummary(FamilyMemory M){
 return M.Grudge>=35?"Unresolved grudge":M.Grudge>0?"Healing old wounds":M.Oath?"Family oath":
 M.Betrayals>0?"Past betrayal remembered":"";
}
// Combat lore is a read-only view of persistent family state. Death outranks
// grudges, and forgiveness does not erase a remembered betrayal.
enum class CombatFamilyTone { Recognition, Mourning, Grudge, Healing, Oath, Remembered, Loyalty, Estrangement };
inline constexpr CombatFamilyTone CombatTone(God Speaker,God Other,int History,FamilyState S,FamilyMemory M){
 if(!KnowsGod(Speaker,Other)||!ValidDefeatHistory(History))return CombatFamilyTone::Recognition;
 if(HasDefeat(History,Other))return CombatFamilyTone::Mourning;
 if(M.Grudge>=35)return CombatFamilyTone::Grudge;
 if(M.Grudge>0)return CombatFamilyTone::Healing;
 if(M.Oath&&S.Trust>=35&&S.Standing>=0)return CombatFamilyTone::Oath;
 if(M.Betrayals>0)return CombatFamilyTone::Remembered;
 const auto Bond=BondFor(S,false);
 if(Bond==FamilyBond::Devoted||Bond==FamilyBond::Close)return CombatFamilyTone::Loyalty;
 if(Bond==FamilyBond::Estranged||Bond==FamilyBond::Strained)return CombatFamilyTone::Estrangement;
 return CombatFamilyTone::Recognition;
}
inline constexpr const char* CombatFamilyLine(God Speaker,CombatFamilyTone T){
 if(!IsKnownGod(Speaker))return "";
 const int ToneIndex=static_cast<int>(T);
 if(ToneIndex<2||ToneIndex>7)return "";
 const int I=ToneIndex-2;
 constexpr const char* Lines[4][6]={
  {"The void remembers the wound.","The wound is closing.","My oath stands.","The void remembers that betrayal.","My kin will not stand alone.","Our paths have divided."},
  {"The eclipse bears that scar.","Even scars can heal.","By the moon, my oath stands.","I remember the broken promise.","My kin have my light.","Our family is divided."},
  {"Death does not absolve betrayal.","Old wounds may yet heal.","I honor the oath.","I remember what was broken.","My kin have my loyalty.","Our duties divide us."},
  {"I have not forgotten the insult.","The wound is not yet healed.","My word still stands.","I remember that broken oath.","My kin have my protection.","My throne stands apart."}
 };
 return Lines[static_cast<int>(Speaker)-1][I];
}
// A third relative can affect a negotiation through a real, existing
// political oath. No relationship or secret is fabricated from jealousy.
enum class PoliticalPressure { None, Favoritism, DividedLoyalty, SharedAlliance };
struct PoliticalContext { God Third=God::None; PoliticalPressure Pressure=PoliticalPressure::None; int Strength=0; bool Reverse=false; };
inline constexpr PoliticalContext AssessPoliticalPressure(Pair P,God Third,int History,
 FamilyState A,FamilyMemory AM,FamilyState B,FamilyMemory BM,Topic T,FamilyEvent E){
 if(!Available(P,History)||!KnowsGod(P.A,Third)||!KnowsGod(P.B,Third)||HasDefeat(History,Third)
    ||E==FamilyEvent::Grief||E==FamilyEvent::Betrayal||E==FamilyEvent::Reconciliation||T==Topic::Remembrance)return {};
 const bool AO=AM.Oath&&AM.Grudge<20&&A.Trust>=50&&A.Standing>=15;
 const bool BO=BM.Oath&&BM.Grudge<20&&B.Trust>=50&&B.Standing>=15;
 if(T==Topic::Accord&&AO&&BO)return {Third,PoliticalPressure::SharedAlliance,20,false};
 if(T!=Topic::Dispute||AO==BO)return {};
 const int Gap=ClampFamily(A.Trust,0,100)-ClampFamily(B.Trust,0,100);
 const int Strength=Gap<0?-Gap:Gap;
 if(Strength<25||(AO&&Gap<0)||(BO&&Gap>0))return {};
 const auto Weak=AO?B:A;
 const auto WeakMemory=AO?BM:AM;
 return {Third,Weak.Standing<0||WeakMemory.Grudge>=35?PoliticalPressure::DividedLoyalty:PoliticalPressure::Favoritism,Strength,BO};
}
inline constexpr PoliticalContext StrongerPressure(PoliticalContext A,PoliticalContext B){
 if(B.Pressure==PoliticalPressure::None)return A;
 if(A.Pressure==PoliticalPressure::None||B.Strength>A.Strength)return B;
 return A;
}
inline constexpr FamilyState ApplyPoliticalPressure(FamilyState S,PoliticalPressure P){
 const int D=P==PoliticalPressure::SharedAlliance?3:P==PoliticalPressure::DividedLoyalty?-6:P==PoliticalPressure::Favoritism?-3:0;
 return {ClampFamily(ClampFamily(S.Standing,-100,100)+D,-100,100),
         ClampFamily(ClampFamily(S.Trust,0,100)+D,0,100)};
}
inline constexpr FamilyMemory ApplyPoliticalMemory(FamilyMemory M,PoliticalPressure P){
 const int D=P==PoliticalPressure::DividedLoyalty?8:P==PoliticalPressure::Favoritism?4:0;
 M.Grudge=ClampFamily(ClampFamily(M.Grudge,0,100)+D,0,100);return M;
}
inline constexpr const char* PressureName(PoliticalPressure P){
 return P==PoliticalPressure::Favoritism?"Resentment over favoritism":P==PoliticalPressure::DividedLoyalty?"Divided loyalties":P==PoliticalPressure::SharedAlliance?"Shared political alliance":"";
}
inline constexpr const char* PressureOpening(PoliticalPressure P){
 return P==PoliticalPressure::Favoritism?"You favor their counsel over mine.":P==PoliticalPressure::DividedLoyalty?"Your allegiance to them divides this family.":P==PoliticalPressure::SharedAlliance?"We both honor our pledge to them.":"";
}
inline constexpr const char* PressureReply(PoliticalPressure P){
 return P==PoliticalPressure::Favoritism?"My oath does not diminish your place.":P==PoliticalPressure::DividedLoyalty?"I will not abandon my oath.":P==PoliticalPressure::SharedAlliance?"Then let our alliance hold.":"";
}
// The Sealed Chronicle records a historical family scandal, not a
// sexual encounter or a claim about any particular living pair of gods.
inline constexpr bool ValidTestimonyMask(int Mask){return Mask>=0&&Mask<=15;}
inline constexpr int HearTestimony(int Mask,God Speaker,int History){
 if(!ValidTestimonyMask(Mask)||!ValidDefeatHistory(History)||!IsKnownGod(Speaker)||HasDefeat(History,Speaker))return Mask;
 return Mask|GodBit(Speaker);
}
inline constexpr int TestimonyCount(int Mask){
 if(!ValidTestimonyMask(Mask))return 0;
 int Count=0;for(int I=0;I<4;++I)if(Mask&(1<<I))++Count;return Count;
}
inline constexpr const char* SealedTestimony(God Speaker){
 switch(Speaker){
 case God::Z:return "The sealed chronicle records an incestuous union in our divine family. The names were removed.";
 case God::Nyra:return "The scandal divided our court. Some defended the old order; others demanded accountability.";
 case God::Morvella:return "The record survived, but much testimony was lost. Do not mistake an accusation for proof of a particular person's conduct.";
 case God::Dom:return "The court concealed the scandal to preserve its authority. I will not name people the surviving record cannot identify.";
 default:return "";
 }
}
inline constexpr const char* TestimonySummary(int Mask,int History){
 if(!ValidTestimonyMask(Mask)||!ValidDefeatHistory(History)||Mask==0)return "";
 if(Mask==15)return "Four accounts heard. The chronicle describes the scandal; the identities remain unresolved.";
 if((Mask|History)==15)return "All surviving accounts heard. Missing testimony leaves the identities unresolved.";
 return "The sealed chronicle: accounts disagree. Seek the other living gods.";
}
// A single persistent cursor advances only after a successful relationship
// transaction. Skipping unavailable pairs never advances a round twice.
struct CouncilCursor {int Next=0,Round=0,Acknowledged=0;};
inline constexpr bool ValidCouncilCursor(int V){return V>=0&&V<1152;}
inline constexpr int PackCursor(CouncilCursor C){return C.Acknowledged*72+C.Round*6+C.Next;}
inline constexpr CouncilCursor UnpackCursor(int V){
 return ValidCouncilCursor(V)?CouncilCursor{V%6,(V/6)%12,V/72}:CouncilCursor{};
}
struct CouncilTurn {int PairId=-1,Round=0;CouncilCursor Next{};};
inline constexpr CouncilTurn SelectCouncilTurn(CouncilCursor C,int AvailableMask,int History){
 if(C.Next<0||C.Next>=6||C.Round<0||C.Round>=12||!ValidDefeatHistory(C.Acknowledged)
    ||!ValidDefeatHistory(History)||AvailableMask<0||AvailableMask>63)return {};
 for(int Offset=0;Offset<6;++Offset){
  const int Position=C.Next+Offset,Index=Position%6;
  if(!(AvailableMask&(1<<Index))||!Available(Pairs[Index],History))continue;
  const int Round=(C.Round+Position/6)%12;
  return {Index,Round,{(Index+1)%6,(Round+(Index==5?1:0))%12,History}};
 }
 return {};
}
inline constexpr bool HasNewCouncilLoss(CouncilCursor C,int History){
 return ValidDefeatHistory(History)&&ValidDefeatHistory(C.Acknowledged)&&(History&~C.Acknowledged)!=0;
}
inline constexpr const char* EventName(FamilyEvent E){
 return E==FamilyEvent::Rivalry?"Family rivalry":E==FamilyEvent::Betrayal?"Broken promise":
 E==FamilyEvent::Reconciliation?"Reconciliation":E==FamilyEvent::Solidarity?"Family solidarity":
 E==FamilyEvent::Grief?"Remembrance":"";
}
inline constexpr const char* EventOpening(God G,FamilyEvent E){
 if(!IsKnownGod(G))return "";
 switch(E){
 case FamilyEvent::Betrayal:return G==God::Dom?"I will not honor our pact at this cost.":G==God::Z?"I withdraw the protection I promised.":G==God::Nyra?"I cannot keep the promise I made you.":"The oath we made can no longer stand.";
 case FamilyEvent::Rivalry:return G==God::Dom?"I will not yield my throne to family.":G==God::Z?"The void is not yours to govern.":G==God::Nyra?"Do not challenge my claim to the eclipse.":"You cannot dictate the laws of death.";
 case FamilyEvent::Reconciliation:return G==God::Dom?"I will hear your grievances.":G==God::Z?"We have been divided long enough.":G==God::Nyra?"Can we repair the harm between us?":"Even old wounds deserve a chance to heal.";
 case FamilyEvent::Solidarity:return G==God::Dom?"My kingdom will stand with our family.":G==God::Z?"Our kin will not face the darkness alone.":G==God::Nyra?"I will stand beside our family.":"I will keep faith with our kin.";
 default:return "";
 }
}
inline constexpr const char* EventReply(God G,FamilyEvent E){
 if(!IsKnownGod(G))return "";
 switch(E){
 case FamilyEvent::Betrayal:return G==God::Dom?"I will remember this broken oath.":G==God::Z?"Trust will not return easily.":G==God::Nyra?"You have wounded our family.":"Promises have consequences.";
 case FamilyEvent::Rivalry:return G==God::Dom?"Then defend your claim.":G==God::Z?"I answer to no throne.":G==God::Nyra?"Our blood does not grant you authority.":"I will not surrender my duty.";
 case FamilyEvent::Reconciliation:return G==God::Dom?"Words first. Then deeds.":G==God::Z?"Let us begin with the truth.":G==God::Nyra?"We can try, if we both mean it.":"Trust must be earned again.";
 case FamilyEvent::Solidarity:return G==God::Dom?"Our family has my word.":G==God::Z?"And mine.":G==God::Nyra?"We will face it together.":"I honor that commitment.";
 default:return "";
 }
}
inline constexpr const char* FamilyName(FamilyBond B){
 return B==FamilyBond::Estranged?"Estranged family":B==FamilyBond::Strained?"Strained family":
 B==FamilyBond::Close?"Close family":B==FamilyBond::Devoted?"Devoted family":B==FamilyBond::Mourning?"Family in mourning":"Family";
}
inline constexpr const char* FamilyOpening(FamilyBond Before,FamilyBond After){
 if(Before==After)return "";
 return After==FamilyBond::Estranged?"We are family, but I cannot trust you.":
 After==FamilyBond::Strained?"You have hurt our family.":
 After==FamilyBond::Close?"I am glad we are finding our way back.":
 After==FamilyBond::Devoted?"Whatever comes, I will stand by our family.":
 After==FamilyBond::Kin?"We are still family. Can we begin again?":"";
}
inline constexpr const char* FamilyReply(FamilyBond Before,FamilyBond After){
 if(Before==After)return "";
 return After==FamilyBond::Estranged?"I will give you space.":
 After==FamilyBond::Strained?"I hear you. We need to talk.":
 After==FamilyBond::Close?"So am I. Let us protect what remains.":
 After==FamilyBond::Devoted?"And I will stand with you.":
 After==FamilyBond::Kin?"We can try. One step at a time.":"";
}
inline constexpr const char* Opening(God G,Topic T){
 if(!IsKnownGod(G)||static_cast<int>(T)<0||static_cast<int>(T)>3)return "";
 constexpr const char* L[4][4]={
 {"Our family can share the silence.","Kinship gives you no claim on the void.","I remember our fallen kin.","Mortals choose their shadows."},
 {"The moon lights our family home.","Family cannot command the eclipse.","I remember the family we have lost.","Mortals watch our choices."},
 {"Even death honors family promises.","Kinship does not erase consequences.","Remember our fallen family by name.","Mortal choices outlive them."},
 {"I will hear my family before I answer.","My power is not yours to command.","Even kings mourn their kin.","Mortals answer for their deeds."}};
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
