#pragma once
#include <cstdint>
// Engine-independent socket policy. A socket loadout belongs to one unique
// item instance, never to a shared item code or a mutable bag row.
namespace MoonfallRuneSockets {
enum class Shape : uint8_t { Locked, Round, Diamond };
enum class Target : uint8_t { Weapon, Armor, Invalid };
enum class Rune : uint8_t {
 Empty, Might, Precision, Spellpower, Vitality, Protection, Haste,
 FlamePerk, FrostPerk, RestorationPerk, GuardianPerk, Count
};
inline constexpr int RuneCount=static_cast<int>(Rune::Count);
inline constexpr int MaxOwned=999;
struct Definition { Shape Form; Target Gear; const char* Name; };
inline constexpr Definition Catalog[RuneCount]={
 {Shape::Locked,Target::Invalid,"Empty"},
 {Shape::Round,Target::Weapon,"Might"},
 {Shape::Round,Target::Weapon,"Precision"},
 {Shape::Round,Target::Weapon,"Spellpower"},
 {Shape::Round,Target::Armor,"Vitality"},
 {Shape::Round,Target::Armor,"Protection"},
 {Shape::Round,Target::Armor,"Haste"},
 {Shape::Diamond,Target::Weapon,"Flame"},
 {Shape::Diamond,Target::Weapon,"Frost"},
 {Shape::Diamond,Target::Weapon,"Restoration"},
 {Shape::Diamond,Target::Armor,"Guardian"}
};
inline constexpr bool ValidRune(Rune R){return int(R)>0&&int(R)<RuneCount;}
inline constexpr bool ValidTarget(Target T){return T==Target::Weapon||T==Target::Armor;}
inline constexpr Shape SocketShape(int Rarity,int Index,Target T,bool PerkEligible){
 if(!ValidTarget(T)||Rarity<1||Rarity>5||Index<0||Index>2)return Shape::Locked;
 if(Index==0)return Shape::Round;
 if(Index==1)return Rarity>=2?Shape::Round:Shape::Locked;
 return Rarity>=4?(PerkEligible?Shape::Diamond:Shape::Round):Shape::Locked;
}
inline constexpr bool Fits(int Rarity,int Index,Target T,bool PerkEligible,Rune R){
 return ValidRune(R)&&SocketShape(Rarity,Index,T,PerkEligible)==Catalog[int(R)].Form
     &&T==Catalog[int(R)].Gear;
}
struct Inventory {
 int Counts[RuneCount]{};
 bool Valid() const {
  if(Counts[0]!=0)return false;
  for(int I=1;I<RuneCount;++I)if(Counts[I]<0||Counts[I]>MaxOwned)return false;
  return true;
 }
 bool Grant(Rune R){
  if(!Valid()||!ValidRune(R)||Counts[int(R)]>=MaxOwned)return false;
  ++Counts[int(R)];return true;
 }
};
struct Loadout {
 uint64_t Instance=0;
 Rune Sockets[3]{};
 bool Valid(int Rarity,Target T,bool PerkEligible)const{
  if(!Instance||Rarity<0||Rarity>5||!ValidTarget(T))return false;
  for(int I=0;I<3;++I)if(Sockets[I]!=Rune::Empty&&!Fits(Rarity,I,T,PerkEligible,Sockets[I]))return false;
  return true;
 }
};
inline bool Socket(Inventory& Bag,Loadout& Item,int Rarity,Target T,bool PerkEligible,int Index,Rune R){
 if(!Bag.Valid()||!Item.Valid(Rarity,T,PerkEligible)||!Fits(Rarity,Index,T,PerkEligible,R)
     ||Bag.Counts[int(R)]<=0)return false;
 const Rune Old=Item.Sockets[Index];
 if(Old==R||(Old!=Rune::Empty&&Bag.Counts[int(Old)]>=MaxOwned))return false;
 --Bag.Counts[int(R)];
 if(Old!=Rune::Empty)++Bag.Counts[int(Old)];
 Item.Sockets[Index]=R;
 return true;
}
inline bool Unsocket(Inventory& Bag,Loadout& Item,int Rarity,Target T,bool PerkEligible,int Index){
 if(!Bag.Valid()||!Item.Valid(Rarity,T,PerkEligible)||Index<0||Index>2)return false;
 const Rune Old=Item.Sockets[Index];
 if(!ValidRune(Old)||Bag.Counts[int(Old)]>=MaxOwned)return false;
 ++Bag.Counts[int(Old)];Item.Sockets[Index]=Rune::Empty;
 return true;
}
}
