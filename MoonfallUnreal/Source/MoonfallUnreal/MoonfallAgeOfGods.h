#pragma once
// Portable main-campaign rules; no actor spawning, save writes or asset changes.
#include <array>
#include <cstdint>
namespace MoonfallAgeOfGods {
enum class God : unsigned char { Z, Nyra, Morvella, HeavenToHell };
enum class Choice : unsigned char { None, Support, Defy, Mediate };
enum class Event : unsigned char { Discover, Evidence, Witness, Decide, Resolve };
enum class Phase : unsigned char { Hidden, Investigation, Witness, Decision, Confrontation, Resolved };
enum class Outcome : unsigned char { None, Pact, Overthrow, Accord };
struct Quest {
 const char* Key; const char* Name; const char* Domain;
 std::array<const char*,5> Objectives;
 std::array<const char*,3> Decisions;
 const char* Relic; const char* Secret;
};
inline constexpr std::array<Quest,4> Quests{{
 {"z", "The Weight of the Void", "Z's northern dominion",
  {"Find the missing void emissary","Recover the broken chain ledger","Escort the surviving witness","Choose the fate of the void covenant","Resolve the covenant with Z"},
  {"Honor the covenant","Break the covenant","Negotiate a new covenant"},"Oathbreaker","The buried chainworks"},
 {"nyra", "Crown of the Eclipse", "Nightspire Dominion",
  {"Locate the eclipsed envoy","Recover the altered prophecy","Protect the royal archivist","Choose the future of the eclipse court","Resolve the dispute with Nyra"},
  {"Recognize her court","Overthrow the court","Reconcile the divided court"},"Eclipseglass","The drowned observatory"},
 {"morvella", "The Last Names", "Gravewind Barrens",
  {"Find the missing funerary procession","Recover the ledger of unclaimed souls","Protect the keeper of names","Choose the terms of the death oath","Resolve the oath with Morvella"},
  {"Uphold the oath","Break the oath","Negotiate a humane passage"},"Gravewhisper","The crypt of forgotten names"},
 {"heaven_to_hell", "The Shattered Halo", "Dom the Hell King | Gate of Damnation",
  {"Investigate the fallen sanctuary","Recover the fractured halo","Protect the surviving pilgrim","Choose the fate of the celestial seal","Resolve the confrontation with Dom the Hell King"},
  {"Preserve the seal","Destroy the seal","Reforge the seal"},"Fallen Dawn","The sealed celestial undercroft"}
}};
constexpr bool Valid(God g) { return static_cast<unsigned>(g)<Quests.size(); }
// Canonical encounter IDs shared by the campaign, divine ability and Dom
// branches. Saved campaign keys and enum ordinals remain unchanged.
inline constexpr std::array<const char*,4> EncounterIds{{
 "z_void_reaper","nyra_eclipse_queen","death_goddess_crimson_reaper","heaven_hell_ascendant"
}};
constexpr bool SameEncounterId(const char* a,const char* b){
 if(!a||!b)return false;
 while(*a&&*a==*b){++a;++b;}
 return *a==*b;
}
constexpr int EncounterIndex(const char* id){
 for(unsigned i=0;i<EncounterIds.size();++i)
  if(SameEncounterId(id,EncounterIds[i]))return static_cast<int>(i);
 return -1;
}
// Only the two currently connected encounter paths can publish victory.
// Enable the remaining paths only when their real defeat transactions join.
constexpr bool VictoryIntegrated(int index){return index==0||index==1;}
static_assert(EncounterIds.size()==Quests.size());
static_assert(EncounterIndex("heaven_hell_ascendant")==3);
constexpr bool Valid(Choice c) { return c==Choice::Support||c==Choice::Defy||c==Choice::Mediate; }
struct Record { Phase Stage=Phase::Hidden; Choice Decision=Choice::None; Outcome Result=Outcome::None; };
constexpr Outcome ResultFor(Choice c) {
 return c==Choice::Support?Outcome::Pact:c==Choice::Defy?Outcome::Overthrow:c==Choice::Mediate?Outcome::Accord:Outcome::None;
}
constexpr bool Valid(const Record& r) {
 switch(r.Stage) {
 case Phase::Hidden: case Phase::Investigation: case Phase::Witness: case Phase::Decision:
  return r.Decision==Choice::None&&r.Result==Outcome::None;
 case Phase::Confrontation: return Valid(r.Decision)&&r.Result==Outcome::None;
 case Phase::Resolved: return Valid(r.Decision)&&r.Result==ResultFor(r.Decision);
 default: return false;
 }
}
struct Evidence {
 bool Verified=false; // caller must prove the corresponding world transaction
 bool EncounterDefeated=false;
 bool AgreementAccepted=false;
 bool ProtectedWitness=false;
};
constexpr bool Advance(Record& r, Event e, Evidence proof, Choice c=Choice::None) {
 if(!Valid(r)||!proof.Verified) return false;
 switch(e) {
 case Event::Discover:
  if(r.Stage!=Phase::Hidden||c!=Choice::None) return false;
  r.Stage=Phase::Investigation; return true;
 case Event::Evidence:
  if(r.Stage!=Phase::Investigation||c!=Choice::None) return false;
  r.Stage=Phase::Witness; return true;
 case Event::Witness:
  if(r.Stage!=Phase::Witness||!proof.ProtectedWitness||c!=Choice::None) return false;
  r.Stage=Phase::Decision; return true;
 case Event::Decide:
  if(r.Stage!=Phase::Decision||!Valid(c)) return false;
  r.Decision=c; r.Stage=Phase::Confrontation; return true;
 case Event::Resolve:
  if(r.Stage!=Phase::Confrontation||c!=Choice::None) return false;
  if(r.Decision==Choice::Defy ? !proof.EncounterDefeated : !proof.AgreementAccepted) return false;
  r.Result=ResultFor(r.Decision); r.Stage=Phase::Resolved; return true;
 default: return false;
 }
}
// No moral judgment is inferred solely from divine allegiance. Deeds belong
// to the existing verified morality system. This is a read-only consequence.
struct Consequence { int FactionDelta; bool CourtHostile; bool RelicEligible; bool SecretEligible; const char* SettlementState; };
constexpr Consequence Effects(const Record& r) {
 if(!Valid(r)||r.Stage!=Phase::Resolved) return {0,false,false,false,"Unresolved"};
 switch(r.Result) {
 case Outcome::Pact:return {20,false,true,true,"Covenant restored"};
 case Outcome::Overthrow:return {-20,true,true,true,"Authority contested"};
 case Outcome::Accord:return {10,false,true,true,"Negotiated truce"};
 default:return {0,false,false,false,"Unresolved"};
 }
}
// Rewards must additionally use an atomic existing inventory transaction.
// The claim bit belongs to a future persisted ledger, not to transient UI.
constexpr bool CanClaimRelic(const Record& r,bool alreadyClaimed,bool inventoryCanAccept) {
 return Effects(r).RelicEligible&&!alreadyClaimed&&inventoryCanAccept;
}
// Boss reads only verified, completed attacks from the current encounter.
// Small bounded selection bias; never modifies damage or telegraph duration.
enum class Tactic : unsigned char { Neutral, AntiMelee, AntiRanged };
constexpr Tactic Adapt(int melee,int ranged) {
 if(melee<0||ranged<0||melee>12||ranged>12||melee+ranged<6||melee+ranged>12) return Tactic::Neutral;
 return melee>=ranged+4?Tactic::AntiMelee:ranged>=melee+4?Tactic::AntiRanged:Tactic::Neutral;
}

// Compact validated record: stage (3 bits), choice (2), result (2).
// Zero is the legacy/default hidden record; other unused bits are invalid.
constexpr int Encode(const Record& r) {
 return Valid(r)?static_cast<int>(r.Stage)|(static_cast<int>(r.Decision)<<3)|(static_cast<int>(r.Result)<<5):-1;
}
constexpr bool Decode(int code,Record& out) {
 if(code<0||code>127)return false;
 const Record candidate{static_cast<Phase>(code&7),static_cast<Choice>((code>>3)&3),static_cast<Outcome>((code>>5)&3)};
 if(!Valid(candidate))return false;
 out=candidate;return true;
}
constexpr const char* Objective(const Record& r,God g){
 if(!Valid(r)||!Valid(g)||r.Stage==Phase::Hidden||r.Stage==Phase::Resolved)return "";
 if(r.Stage==Phase::Confrontation){
  if(r.Decision==Choice::Defy)return "Defeat the divine ruler in its sanctum";
  if(r.Decision==Choice::Support)return "Conclude the covenant with the divine ruler";
  if(r.Decision==Choice::Mediate)return "Secure the negotiated accord";
 }
 return Quests[static_cast<unsigned>(g)].Objectives[static_cast<unsigned>(r.Stage)];
}
enum class WarState : unsigned char { Unsettled, Mobilizing, Contested, Truce, Covenant };
struct WarSummary { int Resolved; int Pacts; int Overthrows; int Accords; WarState State; };
constexpr WarSummary Summarize(const std::array<Record,4>& records){
 WarSummary s{0,0,0,0,WarState::Unsettled};
 bool active=false;
 for(const auto& r:records){
  if(!Valid(r))return {0,0,0,0,WarState::Unsettled};
  active=active||r.Stage!=Phase::Hidden;
  if(r.Stage!=Phase::Resolved)continue;
  ++s.Resolved;
  if(r.Result==Outcome::Pact)++s.Pacts;
  else if(r.Result==Outcome::Overthrow)++s.Overthrows;
  else if(r.Result==Outcome::Accord)++s.Accords;
 }
 s.State=s.Overthrows>0?WarState::Contested:s.Accords>=2?WarState::Truce:
  s.Pacts>=2?WarState::Covenant:active?WarState::Mobilizing:WarState::Unsettled;
 return s;
}
// Read-only regional consequences: no protected services are shut down.
struct RegionResponse { int PatrolPressure; int SupplyPressure; bool Diplomats; const char* News; };
constexpr RegionResponse Response(const Record& r){
 if(!Valid(r)||r.Stage!=Phase::Resolved)return {0,0,false,"The covenant remains unsettled."};
 switch(r.Result){
 case Outcome::Pact:return {1,-1,true,"The court has renewed its covenant."};
 case Outcome::Overthrow:return {2,2,false,"The court has fallen; rival claimants mobilize."};
 case Outcome::Accord:return {-1,-1,true,"Envoys have negotiated a truce."};
 default:return {0,0,false,"The covenant remains unsettled."};
 }
}
// Each bit represents a completed, permanently claimed divine reward.
constexpr bool ValidClaims(int mask,const std::array<Record,4>& records){
 if(mask<0||mask>15)return false;
 for(unsigned i=0;i<records.size();++i)
  if(!Valid(records[i])||((mask&(1<<i))&&!Effects(records[i]).RelicEligible))return false;
 return true;
}
constexpr bool Claimed(int mask,God god){
 return mask>=0&&mask<=15&&Valid(god)&&(mask&(1<<static_cast<unsigned>(god)))!=0;
}
constexpr int Claim(int mask,God god,const std::array<Record,4>& records,bool inventoryRoom){
 if(!Valid(god)||!ValidClaims(mask,records)||!CanClaimRelic(records[static_cast<unsigned>(god)],Claimed(mask,god),inventoryRoom))return -1;
 return mask|(1<<static_cast<unsigned>(god));
}
constexpr int RewardTrait(God god){
 return god==God::Z?1:god==God::Nyra?2:god==God::Morvella?3:god==God::HeavenToHell?0:-1;
}
constexpr bool ValidRelicIds(int claims,const std::array<std::int64_t,4>& ids,std::int64_t next){
 if(claims<0||claims>15||next<=0)return false;
 for(unsigned i=0;i<ids.size();++i){
  if(ids[i]==0)continue;
  if(ids[i]<0||ids[i]>=next||!(claims&(1<<i)))return false;
  for(unsigned j=0;j<i;++j)if(ids[j]==ids[i])return false;
 }
 return true;
}
} // namespace MoonfallAgeOfGods
