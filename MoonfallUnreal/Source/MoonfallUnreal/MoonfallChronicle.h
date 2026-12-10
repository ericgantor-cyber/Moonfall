#pragma once
// Original Moonfall storyline. Six acts x seven narrative beats = 42.
// Z and Nyra remain gods with their original artwork, never player avatars.
// This is data and read-only progression, not new boss spawns or rewards.
// No Unreal SDK, actor scans, heap allocations, or additional save fields.
#include <cstdint>

namespace MoonfallChronicle {
inline constexpr int ActCount = 6;
inline constexpr int BeatsPerAct = 7;
inline constexpr int TotalBeats = ActCount * BeatsPerAct;
inline constexpr int DungeonsPerAct = 5;
inline constexpr std::uint32_t ValidDungeonBits = (1u << 30) - 1u;
enum class EBeatState : int { Hidden = 0, Uncovered = 1, Cleared = 2 };
struct FBeat { const char* Id; const char* Title; const char* Lore; };
struct FProgress {
 bool Valid;
 int Revealed;
 int BossesDefeated;
 int FeaturedBeat;
 bool Complete;
};
inline constexpr const char* ActNames[ActCount] = {
 "The Broken Hearth",
 "The Covenant of Roots",
 "The Choir Below",
 "The Clockwork Schism",
 "The Silent Winter",
 "The Unwritten Dawn"
};
inline constexpr const char* RegionNames[ActCount] = {
 "Ashen Wilds",
 "Moonveil Forest",
 "Hollow Depths",
 "Iron Foundry",
 "Frostbound Reach",
 "Eclipse Wastes"
};
inline constexpr FBeat Acts[ActCount][BeatsPerAct] = {
  { // Act 1: Ashen Wilds
   {"act1_ch1", "Ash Oath", "The Shattered Sanctuary shelters survivors of the Moonfall, the night the moon broke and its fragments struck the world. Their maps mark six roads, each scarred by the catastrophe. No one agrees who struck the sky; the Moon Sage teaches that the broken oath is the first clue."},
   {"act1_ch2", "Emberfall Crypt", "Below the embers, burial tablets name the first guardians who refused to abandon their people. The oldest tablet is cracked exactly where a witness should have signed."},
   {"act1_ch3", "Cinderwatch Bastion", "Cinderwatch once kept warning fires across the wilds. Its abandoned signal mirrors still point toward a night when every watchtower saw a different moon."},
   {"act1_ch4", "Ashen Reliquary", "The reliquary's empty cradle suggests someone removed the flame-seal before the catastrophe. Ash-stained notes ask whether protecting a secret can become a betrayal."},
   {"act1_ch5", "Pyreborn Hollow", "Survivors of Pyreborn recorded an impossible heat beneath cold rock. Their testimony speaks of two distant divine presences, never of mortal rulers."},
   {"act1_ch6", "Sable Furnace", "The furnace forged chains meant to bind something larger than a kingdom. Its final ledger shows that the chains were divided between six regions."},
   {"act1_ch7", "Ember Testament", "With the five wardens silenced, the Ashen Wilds offers its fragment of the broken oath. It is evidence, not absolution: the other roads must be heard."}
  },
  { // Act 2: Moonveil Forest
   {"act2_ch1", "The Whispering Bough", "Moonveil elders say fallen lunar fragments awakened the forest when the Moonfall burned the royal archives. Every root remembers a name, but the living must learn to listen without forcing an answer."},
   {"act2_ch2", "Briarshade Grotto", "Briarshade's underground pools reflect branches that are no longer there. One reflection follows the same crack that crossed the moon on the final peaceful night."},
   {"act2_ch3", "Moonpetal Ruins", "A garden of stone petals marks where envoys once exchanged safe passage. The missing sixth inscription suggests the pact was already fraying before the sky fell."},
   {"act2_ch4", "Weepingroot Sanctum", "Weepingroot preserved witnesses in woven bark rather than paper. Their accounts disagree about the culprit but agree that the warning was ignored."},
   {"act2_ch5", "Veilwood Depths", "In the old veilwood, moonlight bends around an empty clearing. A trail of faded offerings points toward an oath given to gods, not to kings."},
   {"act2_ch6", "Thornbound Chapel", "The chapel's thorn gates protected a seed chest through generations of darkness. What lies inside could heal the forest, or recall the debt that wounded it."},
   {"act2_ch7", "The Living Covenant", "When Moonveil's guardians fall, the forest releases a living memory of the covenant. Its truth can travel with the wanderer, but cannot yet settle the dispute."}
  },
  { // Act 3: Hollow Depths
   {"act3_ch1", "The Buried Chorus", "The Hollows were not always a prison. The Moonfall opened fractures that carried lunar resonance into the deep roads. Miners built a city beneath the roots, then sealed its doors when strange echoes began answering questions no one had asked."},
   {"act3_ch2", "Blackwater Ossuary", "Names scratched onto blackwater stones belong to people who vanished from every surface census. Their disappearances connect the sky's fracture to the deep roads."},
   {"act3_ch3", "Echoing Chasm", "Voices cross the chasm in patterns that sound like a warning repeated too late. The echoes are real, but they do not claim to know who made the first breach."},
   {"act3_ch4", "Buried Choir", "In the Buried Choir, seven silent chambers surround an eighth without a door. The missing room implies someone deliberately removed the final note."},
   {"act3_ch5", "Gloamstone Vault", "Gloamstone tablets show the six regional seals arranged around an empty center. The map can guide the investigation without revealing what waits beneath that center."},
   {"act3_ch6", "Abyssal Watch", "The Abyssal Watch guarded a passage below the deepest known floor. Its last sentries left a single instruction: do not confuse a voice with its owner."},
   {"act3_ch7", "The Eighth Note", "With the Hollows cleared, the underground choir falls quiet long enough to hear a new pattern. Five notes answer five regions; a sixth remains incomplete."}
  },
  { // Act 4: Iron Foundry
   {"act4_ch1", "The Foundry's Debt", "Iron Foundry engineers promised that their machines would keep every city supplied. After the Moonfall, lunar fragments powered the same machines, which began repairing weapons no one had ordered."},
   {"act4_ch2", "Rustglass Foundry", "Rustglass vats hold metal that reflects memories instead of faces. A worker's etched warning identifies a command that survived its original creator."},
   {"act4_ch3", "Brassfang Works", "Brassfang's gears still turn around an absent master key. The design was copied from a seal brought from the ashlands before anyone understood its purpose."},
   {"act4_ch4", "Broken Crucible", "The crucible shattered while forging a crown-shaped circuit. Its shards bear six symbols, but the diagram leaves no place for a seventh hand."},
   {"act4_ch5", "Furnaceheart Keep", "Deep within Furnaceheart, repair drones obey the last impossible instruction they received: prepare for a visitor who has not yet arrived."},
   {"act4_ch6", "Ironwake Vault", "The Ironwake plans reveal that machines once moved messages between shrine networks. A forged message could have carried the false summons that divided the regions."},
   {"act4_ch7", "The Unmade Key", "With the Foundry cores quiet, an unfinished key can finally be understood. It may open a path to the truth, but the wanderer must decide which witness to trust."}
  },
  { // Act 5: Frostbound Reach
   {"act5_ch1", "A Promise in Ice", "Frostbound elders kept the last clear pre-Moonfall star charts beneath glacial stone. Ancient dragons remember the sky those charts describe. Their descendants guard them from anyone who promises a quick answer to the moon's ruin."},
   {"act5_ch2", "Shiverpeak Cairn", "A mountain cairn holds the instruments of a cartographer who mapped light as though it were a road. His final route ends in an unmarked sky."},
   {"act5_ch3", "Winterglass Tomb", "Winterglass preserves a treaty signed by travelers from every region. Frost crept across the ink on the day the signatories ceased speaking."},
   {"act5_ch4", "Frostmourn Hollows", "The hollows' ice remembers a battle never recorded in the histories. Its echoes warn that victory over a guardian is not the same as saving a land."},
   {"act5_ch5", "Glacierwatch Ruins", "From Glacierwatch, the fractured moon appears whole for a heartbeat each winter. The phenomenon hints at a missing piece rather than a destroyed world."},
   {"act5_ch6", "Coldstar Bastion", "Coldstar's gates were closed to keep something inside, not to keep invaders out. The last captain recorded a plea for patience rather than a call to arms."},
   {"act5_ch7", "The Last Clear Night", "When the frost wardens are defeated, the old star chart becomes readable. Its final coordinate points beyond the six roads toward an eclipse no one can yet prevent."}
  },
  { // Act 6: Eclipse Wastes
   {"act6_ch1", "At the Dark Horizon", "The Eclipse Wastes hold the deepest scars of the Moonfall and the most contradictory accounts of the divine conflict that preceded it. Here the sky refuses a single shape, and every prophecy has an author."},
   {"act6_ch2", "Umbral Scar", "The scar marks the place where ground and shadow stopped obeying the same horizon. A surviving inscription asks who benefits when the world fears the dark."},
   {"act6_ch3", "Nightfall Reliquary", "In Nightfall's vaults, histories have been rewritten and sealed again. The corrections suggest that more than one faction attempted to claim the moon's fall."},
   {"act6_ch4", "Duskspire Ruins", "Duskspire's ruined observatory follows two divine trajectories through the fractured sky. The names Z and Nyra appear as gods in old warnings, not mortal companions. A separate testimony names Dom the Hell King as a keeper of secrets, not proof of guilt."},
   {"act6_ch5", "Black Sun Sanctuary", "The Black Sun sanctuary guarded the final witness to an ancient bargain. What remains is testimony, not permission to rewrite any of the gods' identities."},
   {"act6_ch6", "Eclipse Throne", "At the Eclipse Throne, the six threads of evidence converge on a chamber still waiting for its true scene and encounter. Clearing its guardian opens the last written record."},
   {"act6_ch7", "The Unwritten Dawn", "With the six roads explored, the recovered seals reveal a warning: another Moonfall may follow the first. The gods remain themselves, and the people must decide how to face the uncertain sky. The next confrontation remains unwritten."}
  }
};
constexpr int PopCount5(std::uint32_t Bits) {
 int Count = 0;
 for (int Bit = 0; Bit < DungeonsPerAct; ++Bit)
  Count += (Bits & (1u << Bit)) != 0u ? 1 : 0;
 return Count;
}
constexpr bool ValidProgress(std::uint32_t Discovered, std::uint32_t Defeated) {
 return (Discovered & ~ValidDungeonBits) == 0u
  && (Defeated & ~ValidDungeonBits) == 0u
  && (Defeated & ~Discovered) == 0u;
}
constexpr std::uint32_t ZoneBits(std::uint32_t Mask, int Zone) {
 return Zone >= 0 && Zone < ActCount
   ? (Mask >> (Zone * DungeonsPerAct)) & 31u : 0u;
}
constexpr EBeatState BeatState(int Zone, int Beat,
 std::uint32_t Discovered, std::uint32_t Defeated) {
 if (Zone < 0 || Zone >= ActCount || Beat < 0 || Beat >= BeatsPerAct
     || !ValidProgress(Discovered, Defeated))
  return EBeatState::Hidden;
 if (Beat == 0) return EBeatState::Uncovered; // regional prelude
 const std::uint32_t Found = ZoneBits(Discovered, Zone);
 const std::uint32_t Won = ZoneBits(Defeated, Zone);
 if (Beat == 6)
  return Won == 31u ? EBeatState::Uncovered : EBeatState::Hidden;
 const std::uint32_t Bit = 1u << (Beat - 1);
 return (Won & Bit) != 0u ? EBeatState::Cleared
  : (Found & Bit) != 0u ? EBeatState::Uncovered : EBeatState::Hidden;
}
constexpr FProgress Summarize(int Zone, std::uint32_t Discovered,
 std::uint32_t Defeated) {
 if (Zone < 0 || Zone >= ActCount || !ValidProgress(Discovered, Defeated))
  return {false, 0, 0, 0, false};
 const std::uint32_t Found = ZoneBits(Discovered, Zone);
 const std::uint32_t Won = ZoneBits(Defeated, Zone);
 const int Bosses = PopCount5(Won);
 const int Revealed = 1 + PopCount5(Found) + (Bosses == 5 ? 1 : 0);
 // Nonlinear dungeon order is supported. Feature a discovered, unbeaten
 // chapter first, then the epilogue or the regional prelude.
 int Featured = Bosses == 5 ? 6 : 0;
 if (Bosses < 5) {
  for (int D = 0; D < DungeonsPerAct; ++D)
   if ((Found & (1u << D)) != 0u && (Won & (1u << D)) == 0u) {
    Featured = D + 1;
    break;
   }
 }
 return {true, Revealed, Bosses, Featured, Bosses == 5};
}
// Read-only overview for future world-map/quest-journal progress displays.
// Invalid masks fail closed and report no fabricated progress or rewards.
struct FWorldProgress {
 bool Valid;
 int DungeonsDiscovered;
 int BossesDefeated;
 int ActsCompleted;
 int ChaptersRevealed;
 bool ChronicleComplete;
};
constexpr FWorldProgress SummarizeWorld(std::uint32_t Discovered,
 std::uint32_t Defeated) {
 if (!ValidProgress(Discovered, Defeated))
  return {false, 0, 0, 0, 0, false};
 int Dungeons = 0, Bosses = 0, Completed = 0, Chapters = 0;
 for (int Zone = 0; Zone < ActCount; ++Zone) {
  const FProgress Progress = Summarize(Zone, Discovered, Defeated);
  Dungeons += PopCount5(ZoneBits(Discovered, Zone));
  Bosses += Progress.BossesDefeated;
  Completed += Progress.Complete ? 1 : 0;
  Chapters += Progress.Revealed;
 }
 return {true, Dungeons, Bosses, Completed, Chapters,
  Completed == ActCount};
}
// A completed campaign records its outcome once, rather than re-evaluating
// historical events from the player's later alignment.
enum class Ending : int { Unrecorded=0, Dawn=1, Dominion=2, Concord=3 };
constexpr Ending EndingForAlignment(int score){
 return score>=250?Ending::Dawn:score<=-250?Ending::Dominion:Ending::Concord;
}
constexpr bool ValidEnding(int ending,std::uint32_t discovered,std::uint32_t defeated){
 return ending==0||(ending>=1&&ending<=3&&discovered==ValidDungeonBits&&defeated==ValidDungeonBits);
}
inline constexpr FBeat EndingBeats[]={
 {"ending_dawn","Dawn of Mercy","The six roads remember your mercy. Their envoys choose to share the recovered seals and rebuild together. The gods remain themselves; the people choose their own future."},
 {"ending_dominion","Crown of Dread","The six roads remember your cruelty. Envoys yield the recovered seals beneath a shadow of fear. The gods remain themselves; mortal allegiance is won through dread, not trust."},
 {"ending_concord","The Free Covenant","The six roads remember your divided allegiances. Their envoys keep the recovered seals in common trust, choosing an uncertain freedom over a single ruler. The gods remain themselves."}
};
constexpr const FBeat* RecordedEnding(int ending,std::uint32_t discovered,std::uint32_t defeated){
 return ending>=1&&ending<=3&&ValidEnding(ending,discovered,defeated)?&EndingBeats[ending-1]:nullptr;
}
static_assert(EndingForAlignment(250)==Ending::Dawn&&EndingForAlignment(-250)==Ending::Dominion&&EndingForAlignment(249)==Ending::Concord);
static_assert(RecordedEnding(1,31u,31u)==nullptr&&RecordedEnding(2,ValidDungeonBits,ValidDungeonBits)==&EndingBeats[1]);
static_assert(ValidEnding(0,0u,0u)&&!ValidEnding(4,ValidDungeonBits,ValidDungeonBits));
// Historical regional settlements derive only from the recorded campaign ending.
// Five local epilogues complement the sixth act's existing global epilogue.
// No additional saves, ticking actors, rewards or mutable reputation state.
inline constexpr FBeat RegionalAftermath[3][5] = {
 {
  {"dawn_ash","Hearths Rebuilt","Ashen Wilds delegates form a mutual-aid council. Recovered seals protect shared shelters and rebuilding stores."},
  {"dawn_moon","Roots of Trust","Moonveil elders restore the forest covenant and invite settlements to share its seed reserves."},
  {"dawn_hollow","Open Deep Roads","Hollow Depths miners elect their own stewards and reopen common passage under a public charter."},
  {"dawn_iron","Forge of Renewal","Iron Foundry workers direct repaired machinery toward bridges, homes and shared supplies."},
  {"dawn_frost","The Thaw Accord","Frostbound elders establish a joint rescue council and share winter stores with neighboring settlements."}
 },
 {
  {"dread_ash","The Ash Tribute","Ashen Wilds delegates yield to appointed overseers who claim a share of every rebuilt storehouse."},
  {"dread_moon","The Thorn Edict","Moonveil elders retain their groves under threat; appointed wardens control access to the recovered seals."},
  {"dread_hollow","The Iron Tithe","Hollow Depths passage falls under fearful overseers who demand tribute from the mining settlements."},
  {"dread_iron","The Crown's Forge","Iron Foundry directors answer to a central command that prioritizes its own armories over local needs."},
  {"dread_frost","The Frozen Oath","Frostbound leaders swear compulsory allegiance while their communities guard scarce winter supplies."}
 },
 {
  {"free_ash","The Hearth Assembly","Ashen Wilds settlements elect independent delegates and negotiate a common shelter compact."},
  {"free_moon","The Free Groves","Moonveil communities keep separate councils and agree on voluntary stewardship of their recovered seal."},
  {"free_hollow","The Deep Charter","Hollow Depths mining settlements divide authority among autonomous stewards and negotiate road access."},
  {"free_iron","The Guild Accord","Iron Foundry guilds retain local authority while bargaining over shared repair and trade obligations."},
  {"free_frost","The Winter Compact","Frostbound villages retain their own leaders and sign a limited mutual-rescue agreement."}
 }
};
constexpr const FBeat* RecordedRegionalAftermath(int zone,int ending,
 std::uint32_t discovered,std::uint32_t defeated){
 if(zone<0||zone>=ActCount||!RecordedEnding(ending,discovered,defeated))
  return nullptr;
 return zone==ActCount-1?RecordedEnding(ending,discovered,defeated)
  :&RegionalAftermath[ending-1][zone];
}
constexpr bool AllRegionalAftermathPresent(){
 for(int ending=1;ending<=3;++ending)
  for(int zone=0;zone<ActCount;++zone)
   if(!RecordedRegionalAftermath(zone,ending,ValidDungeonBits,ValidDungeonBits))
    return false;
 return true;
}
static_assert(AllRegionalAftermathPresent());
static_assert(!RecordedRegionalAftermath(-1,1,ValidDungeonBits,ValidDungeonBits));
static_assert(!RecordedRegionalAftermath(6,1,ValidDungeonBits,ValidDungeonBits));
static_assert(!RecordedRegionalAftermath(0,0,ValidDungeonBits,ValidDungeonBits));
static_assert(!RecordedRegionalAftermath(0,4,ValidDungeonBits,ValidDungeonBits));
static_assert(!RecordedRegionalAftermath(0,1,ValidDungeonBits,31u));
static_assert(RecordedRegionalAftermath(0,1,ValidDungeonBits,ValidDungeonBits)==&RegionalAftermath[0][0]);
static_assert(RecordedRegionalAftermath(4,2,ValidDungeonBits,ValidDungeonBits)==&RegionalAftermath[1][4]);
static_assert(RecordedRegionalAftermath(4,3,ValidDungeonBits,ValidDungeonBits)==&RegionalAftermath[2][4]);
static_assert(RecordedRegionalAftermath(5,3,ValidDungeonBits,ValidDungeonBits)==&EndingBeats[2]);
// Role-specific public reactions to the permanent six-road settlement.
// These describe the recorded political outcome, not current player allegiance.
enum class ResidentAftermathRole : int { Citizen=0, Guard=1, Service=2, Scout=3 };
inline constexpr const char* ResidentAftermathLines[3][4]={
 {"The councils are rebuilding our homes together.","Our orders now come from the shared councils.","The rebuilding councils share supplies between settlements.","The councils ask us to keep the six roads open."},
 {"The new overseers demand tribute. People speak carefully.","The new overseers issue our orders. We must answer to them.","The new rulers claim tribute from our stores.","The overseers demand reports on movement along the six roads."},
 {"Our settlement chooses its own delegates now.","We answer to our local council under the free covenant.","Our guilds negotiate trade with independent settlements.","Each council negotiates its own road agreements."}
};
constexpr const char* ResidentAftermathLine(int ending,ResidentAftermathRole role,
 std::uint32_t discovered,std::uint32_t defeated){
 const int index=static_cast<int>(role);
 return index>=0&&index<4&&RecordedEnding(ending,discovered,defeated)
  ?ResidentAftermathLines[ending-1][index]:nullptr;
}
static_assert(ResidentAftermathLine(1,ResidentAftermathRole::Guard,ValidDungeonBits,ValidDungeonBits)!=nullptr);
static_assert(!ResidentAftermathLine(0,ResidentAftermathRole::Citizen,ValidDungeonBits,ValidDungeonBits));
static_assert(!ResidentAftermathLine(2,ResidentAftermathRole::Service,ValidDungeonBits,31u));
static_assert(!ResidentAftermathLine(3,static_cast<ResidentAftermathRole>(4),ValidDungeonBits,ValidDungeonBits));
// Political offices use existing protected waystation contract residents.
struct FRegionalDelegate { const char* Id; const char* Name; };
inline constexpr FRegionalDelegate RegionalDelegates[ActCount]={
 {"waystation_ashen_artisan","Ashforge Keeper"},
 {"waystation_moonveil_scholar","Selune Whisper"},
 {"waystation_hollows_tinker","Dara Flint"},
 {"waystation_foundry_tinker","Mek Ironhand"},
 {"waystation_frost_scholar","Orin Snowbind"},
 {"waystation_eclipse_elder","Vesper Rune"}
};
struct FGovernment { const char* Office; const char* Authority; const char* Address; };
inline constexpr FGovernment Governments[3]={
 {"Council steward","Shared council","I represent our shared council. Our settlements rebuild by agreement."},
 {"Provincial overseer","Central dominion","I administer this province under the Crown of Dread. Its levy supports our public works."},
 {"Local delegate","Free covenant","I speak for our independent council. We negotiate with the other provinces."}
};
constexpr const FGovernment* RegionalGovernment(int zone,int ending,std::uint32_t discovered,std::uint32_t defeated){
 return zone>=0&&zone<ActCount&&RecordedEnding(ending,discovered,defeated)?&Governments[ending-1]:nullptr;
}
static_assert(RegionalGovernment(0,1,ValidDungeonBits,ValidDungeonBits)==&Governments[0]);
static_assert(RegionalGovernment(5,2,ValidDungeonBits,ValidDungeonBits)==&Governments[1]);
static_assert(RegionalGovernment(5,3,ValidDungeonBits,ValidDungeonBits)==&Governments[2]);
static_assert(!RegionalGovernment(-1,1,ValidDungeonBits,ValidDungeonBits));
static_assert(!RegionalGovernment(6,1,ValidDungeonBits,ValidDungeonBits));
static_assert(!RegionalGovernment(0,0,ValidDungeonBits,ValidDungeonBits));
static_assert(!RegionalGovernment(0,2,ValidDungeonBits,31u));
constexpr const FBeat* RevealedBeat(int Zone, int Beat,
 std::uint32_t Discovered, std::uint32_t Defeated) {
 return BeatState(Zone, Beat, Discovered, Defeated) == EBeatState::Hidden
     ? nullptr : &Acts[Zone][Beat];
}
static_assert(TotalBeats == 42, "Six seven-chapter acts required");
static_assert(ValidProgress(0u, 0u), "Fresh save must be valid");
static_assert(!ValidProgress(0u, 1u), "Boss kills require discovered dungeons");
static_assert(Summarize(0, 0u, 0u).Revealed == 1,
 "Never reveal undiscovered dungeon lore on a fresh save");
static_assert(Summarize(0, 31u, 31u).Revealed == 7,
 "Clear a region to reveal its epilogue");
static_assert(Summarize(0, 31u, 31u).Complete, "Completed act should finish");
static_assert(RevealedBeat(0, 1, 0u, 0u) == nullptr,
 "Locked dungeon lore must remain hidden");
static_assert(SummarizeWorld(0u, 0u).ChaptersRevealed == 6,
 "Fresh world reveals only six regional preludes");
static_assert(SummarizeWorld(ValidDungeonBits, ValidDungeonBits).ChaptersRevealed == 42,
 "Clearing all 30 dungeons reveals the full chronicle");
static_assert(SummarizeWorld(ValidDungeonBits, ValidDungeonBits).ChronicleComplete,
 "All six completed acts complete the chronicle");
static_assert(SummarizeWorld(31u, 31u).ActsCompleted == 1,
 "One cleared region must not complete other acts");
static_assert(!SummarizeWorld(0u, 1u).Valid,
 "Invalid progress must fail closed in world overview");
} // namespace MoonfallChronicle
