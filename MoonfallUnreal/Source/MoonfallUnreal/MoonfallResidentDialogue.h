#pragma once
// Engine-independent, read-only dialogue catalog. No quest, reward or save effects.
namespace MoonfallResidentDialogue {
enum class Role { Innkeeper, Cook, Maid, Guest, Guard, Scout, Merchant, Blacksmith, Scholar, Tinker, Elder, Citizen };
constexpr unsigned LineCount=5;
constexpr const char* Line(Role role,unsigned seed,unsigned conversation){
 if(conversation<2u)return nullptr;
 const unsigned slot=(seed%LineCount+(conversation-2u)%LineCount)%LineCount;
 switch(role){
 case Role::Innkeeper: {
  constexpr const char* Lines[]={"A good inn is built on clean beds and honest prices.","Some travelers come for the ale, others just need someone to listen.","The kitchen smells better than any road I know.","Every empty chair has a story waiting to fill it.","A warm hearth is worth more than a grand castle on a cold night."};
  return Lines[slot];
 }
 case Role::Cook: {
  constexpr const char* Lines[]={"A little patience makes the difference between stew and burnt water.","The best broth starts before the sun rises.","Travelers always underestimate how hungry the road makes them.","I would rather sharpen a kitchen knife than carry a sword.","The pantry never stays full for long around here."};
  return Lines[slot];
 }
 case Role::Maid: {
  constexpr const char* Lines[]={"Fresh linens make a long journey feel a little shorter.","I can tell how busy the evening was by the tables.","There is always another room to prepare.","Some guests leave stories behind, others leave muddy boots.","A little courtesy makes the work easier for everyone."};
  return Lines[slot];
 }
 case Role::Guest: {
  constexpr const char* Lines[]={"I find the quiet moments between journeys are the ones I remember.","Every road looks shorter when you are sitting by a fire.","I wonder what lies beyond the next ridge.","I have heard plenty of tales, but not all of them can be true.","It is good to put down my pack for a while."};
  return Lines[slot];
 }
 case Role::Guard: {
  constexpr const char* Lines[]={"A peaceful watch is a good watch.","A sharp eye is worth more than a polished blade.","Not every stranger is trouble. That is why we ask questions.","The hardest part of a watch is staying attentive when nothing happens.","I prefer seeing travelers return safely to hearing stories of their bravery."};
  return Lines[slot];
 }
 case Role::Scout: {
  constexpr const char* Lines[]={"A familiar path can look different after a storm.","I watch the ground as much as the horizon.","Knowing when to turn back is part of surviving the road.","A good map begins with careful observation.","There is no shame in taking the longer, safer trail."};
  return Lines[slot];
 }
 case Role::Merchant: {
  constexpr const char* Lines[]={"A fair bargain brings a customer back.","The road determines what makes it to my stall.","Even ordinary supplies become precious on a long journey.","I hear as many stories as I sell goods.","Good trade depends on trust more than luck."};
  return Lines[slot];
 }
 case Role::Blacksmith: {
  constexpr const char* Lines[]={"Good steel rewards patience.","A blade is only as useful as the hand that carries it.","The forge never cares how important its customer is.","A small flaw today becomes a broken tool tomorrow.","I take pride in the things that survive their owners."};
  return Lines[slot];
 }
 case Role::Scholar: {
  constexpr const char* Lines[]={"A question can open more doors than a sword.","Old stories disagree more often than people admit.","The moon has inspired more theories than answers.","I prefer a difficult truth to an easy explanation.","There is always something worth learning from a traveler."};
  return Lines[slot];
 }
 case Role::Tinker: {
  constexpr const char* Lines[]={"Every broken mechanism teaches me something.","A little ingenuity can save a great deal of effort.","The finest tools are often the simplest ones.","I have lost count of the things I have taken apart.","If it rattles, there is usually a reason."};
  return Lines[slot];
 }
 case Role::Elder: {
  constexpr const char* Lines[]={"The world changes, but people still need a place to belong.","The young are always in a hurry to reach tomorrow.","A kind word often lasts longer than a costly gift.","I have seen enough winters to appreciate a quiet evening.","Listen carefully. Even ordinary people carry extraordinary memories."};
  return Lines[slot];
 }
 case Role::Citizen: {
  constexpr const char* Lines[]={"I hope the next market day brings good weather.","The little things keep a settlement together.","I like to hear what life is like beyond our roads.","A quiet day is something to be thankful for.","Everyone here has work to do, and dreams besides."};
  return Lines[slot];
 }
 }
 return nullptr;
}
// Regional reflections are deliberately not quest hints or factual reports.
constexpr const char* RegionLine(int region,unsigned seed,unsigned visit){
 if(visit<2u||region<0||region>=6)return nullptr;
 const unsigned slot=(seed%5u+((visit-2u)/2u)%5u)%5u;
 switch(region){
 case 0: { // Ashen Wilds
  constexpr const char* Reflections[]={"Ash gets into everything here, even the bread.","I judge the wind before setting out across the Wilds.","The red horizon is beautiful from a safe distance.","We learn to keep our belongings covered when the ash comes down.","A traveler once told me the Wilds looked like a sea of embers."};
  return Reflections[slot];
 }
 case 1: { // Moonveil Forest
  constexpr const char* Reflections[]={"The forest is never quite as quiet as it seems.","Moonlight through the branches makes even a familiar road look strange.","I prefer the smell of wet leaves to the dust of the open road.","Some old stories say the forest remembers every footstep.","There is comfort in a place where the trees still outnumber the houses."};
  return Reflections[slot];
 }
 case 2: { // Hollow Depths
  constexpr const char* Reflections[]={"The silence of the depths can be more unsettling than noise.","A steady lantern is a welcome sight down here.","People tell different stories about the oldest tunnels.","I always appreciate the open sky after a journey through the hollows.","Even the smallest sound seems important in the dark."};
  return Reflections[slot];
 }
 case 3: { // Iron Foundry
  constexpr const char* Reflections[]={"The sound of working metal reminds me of home.","A little soot is a small price for a well-made tool.","I wonder how many blades have passed through these lands.","Metalwork takes a kind of patience not everyone understands.","The glow of the forge is a welcome thing on a cold evening."};
  return Reflections[slot];
 }
 case 4: { // Frostbound Reach
  constexpr const char* Reflections[]={"A cold wind makes me appreciate the hearth.","Snow can make the whole world look new.","I never tire of watching the light on the frost.","Winter teaches people to value a good neighbor.","It takes a certain stubbornness to call the Reach home."};
  return Reflections[slot];
 }
 case 5: { // Eclipse Wastes
  constexpr const char* Reflections[]={"The sky over the Wastes puts strange thoughts in my head.","There is beauty in these lands, though not everyone sees it.","I have heard more stories about the eclipse than I could ever remember.","The horizon seems impossibly far away out here.","A familiar face means a great deal in a lonely landscape."};
  return Reflections[slot];
 }
 }
 return nullptr;
}
// Alternate professions and region stories; cycle through both without
// skipping every other professional line.
constexpr const char* Conversation(Role role,int region,unsigned seed,unsigned visit){
 if(visit<2u)return nullptr;
 if((visit%2u)==1u){
  if(const char* Local=RegionLine(region,seed,visit))return Local;
 }
 return Line(role,seed,2u+(visit-2u)/2u);
}
static_assert(Conversation(Role::Guard,0,0,1)==nullptr,"Keep first greeting");
static_assert(Conversation(Role::Guard,0,0,2)==Line(Role::Guard,0,2),"Professional story");
static_assert(Conversation(Role::Guard,0,0,3)==RegionLine(0,0,3),"Regional story");
static_assert(RegionLine(-1,0,3)==nullptr&&RegionLine(6,0,3)==nullptr,"Unknown regions");
static_assert(Line(Role::Guest,0,1)==nullptr,"Preserve first greeting");
static_assert(Line(Role::Guest,0,2)!=nullptr,"Repeat dialogue");
static_assert(Line(Role::Guest,0,2)==Line(Role::Guest,0,7),"Bounded rotation");
}
