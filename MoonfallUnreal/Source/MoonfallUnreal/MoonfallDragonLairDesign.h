#pragma once
#include "MoonfallDragonProfiles.h"
namespace MoonfallDragonLairs {
struct FDesign {
 const char* Clue; const char* Lore;
 int Red,Green,Blue;
 int Pillars,Height,Radius;
};
inline constexpr FDesign Designs[]={
 {"Bloodstained altar","A broken covenant has stained these stones for generations.",145,28,55,6,360,1150},
 {"Fallen star","A star shattered here when the heavens broke.",245,210,120,8,520,1200},
 {"Fractured voidstone","The old city's foundations bend toward the hollow.",78,55,160,5,600,1300},
 {"Ancient ossuary","The restless bones guard a name erased from history.",190,183,150,7,310,1150},
 {"Darkened sun dial","The sun's shadow never leaves the meridian.",90,45,125,8,560,1350},
 {"Hellforge seal","Dom's seal marks the dragon's forge.",215,62,24,6,480,1200},
 {"Lunar monolith","The crater echoes with the first moon's light.",120,185,230,5,490,1250},
 {"Broken hourglass","The last hour left its mark on these ruins.",180,140,85,9,430,1300},
 {"Briar relic","Roots have swallowed the old cathedral.",60,140,70,7,420,1250},
 {"Prism shard","The vault refracts a light older than its ruins.",140,220,230,8,480,1200},
 {"Withered seed","The last living seed waits beneath the blight.",110,135,45,5,300,1150},
 {"Dream mirror","The sleeping spire remembers forgotten dreams.",155,100,195,8,550,1300},
 {"Iron scale","The bastion was built around a single unbroken scale.",130,140,150,6,600,1200},
 {"Storm tablet","A promise to the roaring sea was carved here.",80,150,235,7,400,1150},
 {"Silent bell","The bell fell silent when its last keeper vanished.",170,205,215,9,570,1350},
 {"Ashen crown","Dom's old crown lies beneath the crucible ashes.",155,78,48,6,480,1250},
 {"Salt lantern","The keeper's light still shines beneath the tide.",35,145,165,6,420,1150},
 {"Amber cocoon","The grove holds a memory trapped in golden resin.",218,157,45,7,370,1200},
 {"Frozen arch","An old winter has never released these stones.",170,215,240,8,500,1300},
 {"Rune tablet","The stones preserve words no living scholar remembers.",110,80,175,8,550,1250},
 {"Dust-covered lens","The observatory charts a vanished sky.",198,160,96,7,430,1200},
 {"Elder seed","A living shrine has grown around an ancient promise.",65,160,75,6,450,1250},
 {"Black furnace shard","Dom's furnace has never softened this stone.",85,70,95,7,600,1300},
 {"Soul lantern","The flame burns for those who never found their rest.",225,100,75,9,560,1350},
 {"Veiled stone","The glade remembers a path lost in the mist.",125,170,165,5,320,1150},
 {"Crypt lantern","A lonely ember burns for the forgotten dead.",150,70,48,7,440,1250},
 {"Polar prism","The northern lights once gathered in this crown.",100,210,195,8,530,1300},
 {"Sunken monolith","The stone bears the weight of a forgotten sea.",65,85,100,6,600,1250},
 {"Fallen comet","A burning star came to rest among these ruins.",245,145,70,8,520,1300},
 {"Dread crest","The citadel's final banner never fell.",80,55,110,9,580,1350},
 {"Pearl altar","A gift from the ocean lies upon this altar.",205,223,215,6,340,1150},
 {"Duskwood arch","The last evening wind passes through the arch.",110,95,145,7,450,1250},
 {"White keep seal","The keep has stood silent through endless winters.",205,230,245,8,500,1300},
 {"Carrion crown","A forgotten ruler left this crown in the ruins.",115,80,60,7,450,1250},
 {"Jade idol","The canopy guards an ancient emerald promise.",40,160,110,6,420,1200},
 {"Sun temple disc","The last rays gather upon the sun temple disc.",235,180,65,8,550,1350},
 {"Deep crown","An old crown marks the edge of the abyss.",35,75,115,9,600,1350},
 {"Black mirror","The mirror reflects a sky without stars.",80,85,125,8,580,1300},
 {"Coral throne","A lost king's throne is slowly becoming a reef.",215,105,95,6,340,1150},
 {"Emberwood seed","A seed has survived the burning grove.",225,75,32,7,430,1250},
 {"Quartz heart","The gallery grew around a single living crystal.",195,215,230,8,500,1300},
 {"Hollow tomb seal","A forgotten name remains carved in the stone.",95,80,70,7,450,1250},
 {"Bramble idol","The thorned path guards its last living idol.",80,115,50,6,420,1200},
 {"Storm anvil","The forge once shaped the lightning itself.",105,135,185,8,550,1350},
 {"Astral flower","A garden blooms beneath an impossible sky.",165,120,230,8,530,1300},
 {"Venom crown","A poison older than Dom's crown stains this palace.",35,135,90,9,570,1350}
};
constexpr const FDesign* Design(int Id){return MoonfallDragons::Profile(Id)?&Designs[Id]:nullptr;}
constexpr bool Valid() {
 for(int I=0;I<MoonfallDragons::Count;++I){
  const auto& D=Designs[I];
  if(!*D.Clue||!*D.Lore||D.Pillars<5||D.Pillars>9||D.Height<250||D.Height>650||D.Radius<1100||D.Radius>1400)return false;
  if(D.Red<0||D.Red>255||D.Green<0||D.Green>255||D.Blue<0||D.Blue>255)return false;
 }
 return true;
}
static_assert(sizeof(Designs)/sizeof(Designs[0])==MoonfallDragons::Count&&Valid(),"Bounded unique lair designs");
}
