#pragma once
// One distinct authored reflection for each remaining named hospitality resident.
#include <string_view>
namespace MoonfallInnPersonalDialogue {
struct Entry { const char* Id; const char* Name; const char* Line; };
inline constexpr Entry Entries[]={
 {"PipHearthfoot_cook","Elsie Hearth","I like to finish a pot of stew with herbs rather than more salt."},
 {"PipHearthfoot_maid_1","Ada Hearth","I fold the blankets twice so they fit neatly at the foot of a bed."},
 {"PipHearthfoot_maid_2","Bess Willow","I find a little music makes the washing go faster."},
 {"PipHearthfoot_maid_3","Clara Reed","I am saving for a room of my own someday."},
 {"inn_ashen_ember_cook","Tessa Coal","Cooking over embers taught me to judge heat by scent."},
 {"inn_ashen_ember_maid_1","Alba Coal","I keep an extra cloth handy for the ash that blows indoors."},
 {"inn_ashen_ember_maid_2","Brina Ash","I like a quiet breakfast shift before the travelers arrive."},
 {"inn_ashen_ember_maid_3","Celia Flint","I would love to see a forest where the leaves are green all year."},
 {"inn_ashen_ember_guest_1","Rafe Ember","I have learned to pack a spare scarf for dusty roads."},
 {"inn_ashen_ember_guest_2","Lina Flint","I sketch the shapes of the hills when the sky clears."},
 {"inn_ashen_ember_guest_3","Oren Ash","I prefer old stone ruins to crowded marketplaces."},
 {"inn_ashen_cinder_cook","Oric Pepper","I experiment with spices whenever the pantry has enough to spare."},
 {"inn_ashen_cinder_maid_1","Della Ember","I count clean cups before the evening rush."},
 {"inn_ashen_cinder_maid_2","Etta Cinder","I collect little pebbles with unusual colors."},
 {"inn_ashen_cinder_guest_1","Milo Cinder","I am trying to learn which roads suit a slow traveler."},
 {"inn_ashen_cinder_guest_2","Vessa Road","I like meeting people who have chosen a different life than mine."},
 {"inn_moonveil_leaf_cook","Nessa Thyme","I love the scent of herbs after rain."},
 {"inn_moonveil_leaf_maid_1","Faye Fern","I prefer opening the shutters to hear the birds."},
 {"inn_moonveil_leaf_maid_2","Gwen Leaf","I mend torn linens whenever there is a quiet moment."},
 {"inn_moonveil_leaf_maid_3","Hana Moss","I like the peaceful sound of rain while I work."},
 {"inn_moonveil_leaf_guest_1","Eryn Leaf","I am drawn to the quiet paths beneath the trees."},
 {"inn_moonveil_leaf_guest_2","Fenn Grove","I hope to write down my travels before I forget the details."},
 {"inn_moonveil_leaf_guest_3","Lyra Fern","I find moonlit woodland more comforting than a busy street."},
 {"inn_moonveil_stag_cook","Galen Moss","I like making simple dishes that remind people of home."},
 {"inn_moonveil_stag_maid_1","Iris Brook","I enjoy hearing travelers describe distant rivers."},
 {"inn_moonveil_stag_maid_2","Jessa Vale","I have a knack for finding misplaced belongings."},
 {"inn_moonveil_stag_guest_1","Tarin Brook","I judge a good journey by the people I meet."},
 {"inn_moonveil_stag_guest_2","Carys Vale","I always bring a little notebook when I travel."},
 {"inn_hollows_stone_cook","Bera Flint","A steady flame matters more to me than an expensive pan."},
 {"inn_hollows_stone_maid_1","Kira Stone","I check the lamps before the rooms grow dark."},
 {"inn_hollows_stone_maid_2","Lena Quartz","I admire the patterns in polished stone."},
 {"inn_hollows_stone_maid_3","Mina Deep","I am happiest when the guest rooms are quiet and orderly."},
 {"inn_hollows_stone_guest_1","Dain Stone","I enjoy finding out how old buildings were put together."},
 {"inn_hollows_stone_guest_2","Mira Quartz","I collect memories of beautiful places rather than souvenirs."},
 {"inn_hollows_stone_guest_3","Hale Deep","I prefer a dependable lantern to a pocket full of coins."},
 {"inn_foundry_anvil_cook","Merrin Brass","I like feeding people who have worked hard at the forge."},
 {"inn_foundry_anvil_maid_1","Nora Brass","I polish the handles until they catch the light."},
 {"inn_foundry_anvil_maid_2","Orla Steel","I have always admired a well-made piece of furniture."},
 {"inn_foundry_anvil_maid_3","Pella Copper","I enjoy listening to the smiths argue about their craft."},
 {"inn_foundry_anvil_guest_1","Bram Brass","I am fascinated by tools made by different craftspeople."},
 {"inn_foundry_anvil_guest_2","Sina Steel","I hope to learn a craft that will keep me traveling."},
 {"inn_foundry_anvil_guest_3","Kell Copper","I like watching sparks dance above a forge."},
 {"inn_foundry_spark_cook","Jory Soot","I prefer a lively kitchen to a silent one."},
 {"inn_foundry_spark_maid_1","Rina Soot","I keep my sleeves rolled up when the work gets messy."},
 {"inn_foundry_spark_maid_2","Sera Spark","I like hearing a good joke during the evening shift."},
 {"inn_foundry_spark_guest_1","Jax Soot","I am happiest when I have somewhere new to go."},
 {"inn_foundry_spark_guest_2","Nia Spark","I admire people who can make useful things from scraps."},
 {"inn_frost_glass_cook","Astrid Snow","A hot broth is my favorite answer to a cold morning."},
 {"inn_frost_glass_maid_1","Talia Snow","I put the thickest blankets where guests can find them."},
 {"inn_frost_glass_maid_2","Una Ice","I enjoy the stillness outside before dawn."},
 {"inn_frost_glass_maid_3","Vera Glass","I would like to see the sea when the weather is warm."},
 {"inn_frost_glass_guest_1","Alrik Snow","I have a fondness for the quiet of snowy roads."},
 {"inn_frost_glass_guest_2","Sari Ice","I like keeping a record of the weather on my travels."},
 {"inn_frost_glass_guest_3","Fen Glass","I have never grown tired of the way frost catches sunlight."},
 {"inn_frost_wolf_cook","Borin Frost","I like hearty bread with a crisp crust."},
 {"inn_frost_wolf_maid_1","Willa Frost","I prefer fresh bedding to any fancy decoration."},
 {"inn_frost_wolf_maid_2","Yara Pine","I enjoy the scent of pine on my way to work."},
 {"inn_frost_wolf_guest_1","Rurik Frost","I value a reliable traveling companion above a fast horse."},
 {"inn_frost_wolf_guest_2","Mara Pine","I hope my travels lead me somewhere with tall trees."},
 {"inn_eclipse_moon_cook","Vela Dusk","I enjoy preparing meals while the sky darkens."},
 {"inn_eclipse_moon_maid_1","Zella Moon","I like the quiet hour when the last guest retires."},
 {"inn_eclipse_moon_maid_2","Anya Dusk","I often wonder what the sky looks like far from here."},
 {"inn_eclipse_moon_maid_3","Bryn Night","I enjoy arranging the tables before the candles are lit."},
 {"inn_eclipse_moon_guest_1","Iven Moon","I am curious about the different stories people tell about the moon."},
 {"inn_eclipse_moon_guest_2","Luna Dusk","I prefer traveling at dawn when the sky is changing."},
 {"inn_eclipse_moon_guest_3","Cai Night","I enjoy a mystery that does not need an answer."},
 {"inn_eclipse_raven_cook","Corvin Ash","I find making bread gives me time to think."},
 {"inn_eclipse_raven_maid_1","Cora Raven","I prefer listening to guests rather than telling my own stories."},
 {"inn_eclipse_raven_maid_2","Dina Shade","I like small rooms with comfortable chairs."},
 {"inn_eclipse_raven_guest_1","Daren Raven","I tend to remember the names of inns more than the roads between them."},
 {"inn_eclipse_raven_guest_2","Esme Shade","I like to watch the stars before going to sleep."},
 {"inn_shiverwake_anchor","Garrick Salt","I would rather welcome sailors ashore than weather a storm at sea."},
 {"inn_shiverwake_moon","Isolde Tide","I love watching the moon rise over the harbor."},
 {"inn_shiverwake_anchor_cook","Maren Salt","I enjoy cooking for people who have spent days at sea."},
 {"inn_shiverwake_moon_cook","Eamon Tide","I like the challenge of making a meal from whatever the tide brings."},
 {"inn_shiverwake_anchor_maid_1","Lysa Salt","I keep the clean linens away from the salty air."},
 {"inn_shiverwake_anchor_maid_2","Mira Bay","I like the sound of the harbor in the morning."},
 {"inn_shiverwake_anchor_maid_3","Nell Harbor","I enjoy hearing tales from people who have crossed the sea."},
 {"inn_shiverwake_moon_maid_1","Oona Tide","I prefer the stillness of the inn after sunset."},
 {"inn_shiverwake_moon_maid_2","Petra Sail","I hope to learn more about the ships that pass our shore."},
 {"inn_shiverwake_moon_maid_3","Rhea Moon","I like to keep the windows clear enough to see the water."},
 {"inn_shiverwake_anchor_guest_1","Soren Gull","I would love to visit every harbor I can find."},
 {"inn_shiverwake_anchor_guest_2","Mara Harbor","I collect stories from sailors whenever I get the chance."},
 {"inn_shiverwake_anchor_guest_3","Finn Salt","I enjoy the way a good sea breeze clears my thoughts."},
 {"inn_shiverwake_moon_guest_1","Iona Sail","I find the rhythm of the waves comforting."},
 {"inn_shiverwake_moon_guest_2","Drew Tide","I like learning how people live on different shores."},
 {"inn_shiverwake_moon_guest_3","Bryn Coast","I hope my next voyage brings me somewhere unfamiliar."}
};
constexpr unsigned Count=sizeof(Entries)/sizeof(Entries[0]);
constexpr const char* Find(std::string_view id){
 for(const auto& item:Entries)if(id==item.Id)return item.Line;
 return nullptr;
}
constexpr bool Unique(){
 for(unsigned i=0;i<Count;++i)for(unsigned j=i+1;j<Count;++j)
  if(std::string_view(Entries[i].Id)==Entries[j].Id)return false;
 return true;
}
static_assert(Count==87,"All additional named hospitality residents");
static_assert(Unique(),"Stable identities must be unique");
static_assert(Find("PipHearthfoot_cook")!=nullptr,"Crossroads cook");
static_assert(Find("missing")==nullptr,"No fabricated story for unknown ID");
}
