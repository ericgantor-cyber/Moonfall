#pragma once
#include "MoonfallRuneSockets.h"
// Regional lunar residues yield existing socket-compatible runes. No new
// inventory IDs, recipe rank unlocks or independent reward ledger.
namespace MoonfallLunarRune {
using MoonfallRuneSockets::Rune;
inline constexpr Rune Rewards[6]={Rune::Ember,Rune::Jade,Rune::Amethyst,
 Rune::Precision,Rune::FrostPerk,Rune::PrismaticArmor};
constexpr Rune ForRegion(int Region){return Region>=0&&Region<6?Rewards[Region]:Rune::Empty;}
constexpr bool ValidRewards(){
 for(int I=0;I<6;++I){
  if(!MoonfallRuneSockets::ValidRune(Rewards[I])||MoonfallRuneSockets::RuneQuality(Rewards[I])!=1)return false;
  for(int J=0;J<I;++J)if(Rewards[I]==Rewards[J])return false;
 }
 return ForRegion(-1)==Rune::Empty&&ForRegion(6)==Rune::Empty;
}
static_assert(ValidRewards(),"Six distinct valid baseline lunar runes");
static_assert(ForRegion(0)==Rune::Ember&&ForRegion(4)==Rune::FrostPerk);
}
