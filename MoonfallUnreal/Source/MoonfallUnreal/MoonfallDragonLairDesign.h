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
 {"Broken hourglass","The last hour left its mark on these ruins.",180,140,85,9,430,1300}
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
