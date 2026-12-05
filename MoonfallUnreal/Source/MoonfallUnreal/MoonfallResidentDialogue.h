#pragma once
#include <string_view>
// Engine-independent, read-only dialogue catalog. No quest, reward or save effects.
namespace MoonfallResidentDialogue {
enum class Role { Innkeeper, Cook, Maid, Guest, Guard, Scout, Merchant, Blacksmith, Scholar, Tinker, Elder, Citizen };
constexpr unsigned LineCount=10;
constexpr const char* Line(Role role,unsigned seed,unsigned conversation){
 if(conversation<2u)return nullptr;
 const unsigned slot=(seed%LineCount+(conversation-2u)%LineCount)%LineCount;
 switch(role){
 case Role::Innkeeper: {
  constexpr const char* Lines[]={"A good inn is built on clean beds and honest prices.","Some travelers come for the ale, others just need someone to listen.","The kitchen smells better than any road I know.","Every empty chair has a story waiting to fill it.","A warm hearth is worth more than a grand castle on a cold night.","I keep a spare candle near the door for late arrivals.","A stranger who comes in cold should leave warmer.","I wish everyone would settle their arguments before supper.","The quiet after closing is when I count my blessings.","A clean cup is a small promise to a guest."};
  return Lines[slot];
 }
 case Role::Cook: {
  constexpr const char* Lines[]={"A little patience makes the difference between stew and burnt water.","The best broth starts before the sun rises.","Travelers always underestimate how hungry the road makes them.","I would rather sharpen a kitchen knife than carry a sword.","The pantry never stays full for long around here.","I save the finest herbs until the pot comes off the fire.","A hungry customer can smell bread before I open the oven.","I would trade a fancy recipe for a dependable knife.","I keep the broth simmering while the bread rests.","There is a knack to cooking for a room full of different tastes."};
  return Lines[slot];
 }
 case Role::Maid: {
  constexpr const char* Lines[]={"Fresh linens make a long journey feel a little shorter.","I can tell how busy the evening was by the tables.","There is always another room to prepare.","Some guests leave stories behind, others leave muddy boots.","A little courtesy makes the work easier for everyone.","I start with the rooms that need the most work.","A loose stair tread is worth reporting before someone trips.","The hardest stains are the ones nobody mentions.","I prefer a guest who asks politely to one who shouts.","I keep a few spare blankets for unexpected arrivals."};
  return Lines[slot];
 }
 case Role::Guest: {
  constexpr const char* Lines[]={"I find the quiet moments between journeys are the ones I remember.","Every road looks shorter when you are sitting by a fire.","I wonder what lies beyond the next ridge.","I have heard plenty of tales, but not all of them can be true.","It is good to put down my pack for a while.","I try to learn one local custom wherever I stop.","Some journeys are worth taking without a destination in mind.","I never pack more than I can carry uphill.","The best company sometimes arrives unannounced.","I like to hear how the people here spend their winters."};
  return Lines[slot];
 }
 case Role::Guard: {
  constexpr const char* Lines[]={"A peaceful watch is a good watch.","A sharp eye is worth more than a polished blade.","Not every stranger is trouble. That is why we ask questions.","The hardest part of a watch is staying attentive when nothing happens.","I prefer seeing travelers return safely to hearing stories of their bravery.","I check the straps on my gear before every watch.","I would rather prevent a quarrel than break one up.","The people who sweep the streets see more than most guards.","Rain makes a long watch feel twice as long.","A steady voice can calm a crowd better than a drawn blade."};
  return Lines[slot];
 }
 case Role::Scout: {
  constexpr const char* Lines[]={"A familiar path can look different after a storm.","I watch the ground as much as the horizon.","Knowing when to turn back is part of surviving the road.","A good map begins with careful observation.","There is no shame in taking the longer, safer trail.","I look for landmarks that will still be there after sunset.","I pack extra water even on a familiar route.","A good scout knows when silence is worth more than speed.","I mark my own routes rather than trusting every old map.","I take a moment to listen before crossing an open stretch."};
  return Lines[slot];
 }
 case Role::Merchant: {
  constexpr const char* Lines[]={"A fair bargain brings a customer back.","The road determines what makes it to my stall.","Even ordinary supplies become precious on a long journey.","I hear as many stories as I sell goods.","Good trade depends on trust more than luck.","I inspect the stitching before buying a new pack.","A reputation takes longer to earn than a coin.","I like customers who know what they actually need.","I never trust a scale that sticks.","A damaged crate can teach a trader an expensive lesson."};
  return Lines[slot];
 }
 case Role::Blacksmith: {
  constexpr const char* Lines[]={"Good steel rewards patience.","A blade is only as useful as the hand that carries it.","The forge never cares how important its customer is.","A small flaw today becomes a broken tool tomorrow.","I take pride in the things that survive their owners.","I let a finished tool cool before judging its shape.","A good handle deserves as much care as the blade.","The sound of the hammer tells me plenty about the metal.","I keep scrap pieces for practicing unfamiliar techniques.","No amount of polish can hide poor workmanship forever."};
  return Lines[slot];
 }
 case Role::Scholar: {
  constexpr const char* Lines[]={"A question can open more doors than a sword.","Old stories disagree more often than people admit.","The moon has inspired more theories than answers.","I prefer a difficult truth to an easy explanation.","There is always something worth learning from a traveler.","I keep different accounts of the same tale side by side.","A neat handwriting habit has saved me many hours.","I would rather admit ignorance than invent an answer.","The margin of an old book can hold an unexpected question.","I wonder which of our customs future scholars will find strange."};
  return Lines[slot];
 }
 case Role::Tinker: {
  constexpr const char* Lines[]={"Every broken mechanism teaches me something.","A little ingenuity can save a great deal of effort.","The finest tools are often the simplest ones.","I have lost count of the things I have taken apart.","If it rattles, there is usually a reason.","I keep the smallest screws in a separate pouch.","A stubborn hinge rarely needs more force.","I like designs that are easy to repair on the road.","A clever mechanism should still be understandable.","I test a new tool on scrap before trusting it with good material."};
  return Lines[slot];
 }
 case Role::Elder: {
  constexpr const char* Lines[]={"The world changes, but people still need a place to belong.","The young are always in a hurry to reach tomorrow.","A kind word often lasts longer than a costly gift.","I have seen enough winters to appreciate a quiet evening.","Listen carefully. Even ordinary people carry extraordinary memories.","I miss the songs people used to sing during harvest.","A familiar meal can bring back an entire afternoon.","I have changed my mind about more things than I expected.","There is always time to learn another person's name.","I try to leave a little kindness wherever I sit."};
  return Lines[slot];
 }
 case Role::Citizen: {
  constexpr const char* Lines[]={"I hope the next market day brings good weather.","The little things keep a settlement together.","I like to hear what life is like beyond our roads.","A quiet day is something to be thankful for.","Everyone here has work to do, and dreams besides.","I like to finish my chores before the evening chill.","The market sounds different when the weather turns.","I enjoy the smell of fresh bread drifting down the street.","I try to make time for my neighbors even on busy days.","Sometimes a walk around the settlement is all I need."};
  return Lines[slot];
 }
 }
 return nullptr;
}
// Regional reflections are deliberately not quest hints or factual reports.
constexpr const char* RegionLine(int region,unsigned seed,unsigned visit){
 if(visit<2u||region<0||region>=6)return nullptr;
 const unsigned slot=(seed%LineCount+((visit-2u)/2u)%LineCount)%LineCount;
 switch(region){
 case 0: { // Ashen Wilds
  constexpr const char* Reflections[]={"Ash gets into everything here, even the bread.","I judge the wind before setting out across the Wilds.","The red horizon is beautiful from a safe distance.","We learn to keep our belongings covered when the ash comes down.","A traveler once told me the Wilds looked like a sea of embers.","I keep my water covered whenever the ash drifts near.","The air tastes different after a passing shower.","I admire the colors that appear in the rock at dusk.","A sturdy pair of boots is a treasure in the Wilds.","The quiet after an ash gust always surprises me."};
  return Reflections[slot];
 }
 case 1: { // Moonveil Forest
  constexpr const char* Reflections[]={"The forest is never quite as quiet as it seems.","Moonlight through the branches makes even a familiar road look strange.","I prefer the smell of wet leaves to the dust of the open road.","Some old stories say the forest remembers every footstep.","There is comfort in a place where the trees still outnumber the houses.","The shade beneath the old branches is wonderfully cool.","A fallen leaf can hide the shape of a path.","I enjoy the changing colors of the canopy.","I like listening to the forest while the rain eases.","The smell of moss reminds me of quiet mornings."};
  return Reflections[slot];
 }
 case 2: { // Hollow Depths
  constexpr const char* Reflections[]={"The silence of the depths can be more unsettling than noise.","A steady lantern is a welcome sight down here.","People tell different stories about the oldest tunnels.","I always appreciate the open sky after a journey through the hollows.","Even the smallest sound seems important in the dark.","A familiar echo can make a tunnel feel less lonely.","I always appreciate dry gloves in the depths.","The texture of old stone fascinates me.","I find a small lamp more reassuring than a distant glow.","I like the contrast between deep shadow and lantern light."};
  return Reflections[slot];
 }
 case 3: { // Iron Foundry
  constexpr const char* Reflections[]={"The sound of working metal reminds me of home.","A little soot is a small price for a well-made tool.","I wonder how many blades have passed through these lands.","Metalwork takes a kind of patience not everyone understands.","The glow of the forge is a welcome thing on a cold evening.","A warm workshop makes winter easier to bear.","The color of cooled metal can be unexpectedly beautiful.","I enjoy the rhythm of a busy forge from a distance.","The smell of oil and leather reminds me of useful things.","I respect anyone willing to practice a craft for years."};
  return Reflections[slot];
 }
 case 4: { // Frostbound Reach
  constexpr const char* Reflections[]={"A cold wind makes me appreciate the hearth.","Snow can make the whole world look new.","I never tire of watching the light on the frost.","Winter teaches people to value a good neighbor.","It takes a certain stubbornness to call the Reach home.","I enjoy watching my footprints disappear under fresh snow.","The first warm drink of a cold morning is a pleasure.","I keep my scarf close whenever the wind changes.","The quiet of a snowy evening is hard to describe.","I admire the soft blue light on the hills before nightfall."};
  return Reflections[slot];
 }
 case 5: { // Eclipse Wastes
  constexpr const char* Reflections[]={"The sky over the Wastes puts strange thoughts in my head.","There is beauty in these lands, though not everyone sees it.","I have heard more stories about the eclipse than I could ever remember.","The horizon seems impossibly far away out here.","A familiar face means a great deal in a lonely landscape.","The changing sky makes me lose track of the hour.","I like how the shadows lengthen across the Wastes.","A small light feels especially welcoming out here.","I never tire of looking at the distant horizon.","I enjoy hearing how visitors describe our unusual skies."};
  return Reflections[slot];
 }
 }
 return nullptr;
}
// Alternate professions and region stories; cycle through both without
// skipping every other professional line.
constexpr const char* Conversation(Role role,int region,unsigned seed,unsigned visit){
 if(visit<2u)return nullptr;
 if(region<0||region>=6)return Line(role,seed,visit);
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
static_assert(Line(Role::Guest,0,2)==Line(Role::Guest,0,12),"Bounded rotation");
constexpr bool CatalogCoverage(){
 for(unsigned r=0;r<12;++r){
  for(unsigned a=0;a<LineCount;++a){
   const char* first=Line(static_cast<Role>(r),0,a+2);
   if(!first||!*first)return false;
   for(unsigned b=a+1;b<LineCount;++b)
    if(std::string_view(first)==Line(static_cast<Role>(r),0,b+2))return false;
  }
 }
 for(int r=0;r<6;++r){
  for(unsigned a=0;a<LineCount;++a){
   const char* first=RegionLine(r,0,3+2*a);
   if(!first||!*first)return false;
   for(unsigned b=a+1;b<LineCount;++b)
    if(std::string_view(first)==RegionLine(r,0,3+2*b))return false;
  }
 }
 return true;
}
static_assert(CatalogCoverage(),"All professions and regions have distinct nonempty rotation entries");
static_assert(std::string_view(Conversation(Role::Cook,-1,0,2))!=Conversation(Role::Cook,-1,0,3),"Unknown region advances every visit");
static_assert(std::string_view(Conversation(Role::Guard,0,0,2))==Conversation(Role::Guard,0,0,22),"Twenty-visit rotation");
}
