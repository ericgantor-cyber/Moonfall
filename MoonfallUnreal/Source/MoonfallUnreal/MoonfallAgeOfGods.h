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
 {"heaven_to_hell", "The Shattered Halo", "Unassigned sanctuary",
  {"Investigate the fallen sanctuary","Recover the fractured halo","Protect the surviving pilgrim","Choose the fate of the celestial seal","Resolve the divine confrontation"},
  {"Preserve the seal","Destroy the seal","Reforge the seal"},"Fallen Dawn","The sealed celestial undercroft"}
}};
constexpr bool Valid(God g) { return static_cast<unsigned>(g)<Quests.size(); }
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
} // namespace MoonfallAgeOfGods
