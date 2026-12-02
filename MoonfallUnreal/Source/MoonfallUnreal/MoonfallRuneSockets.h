#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <utility>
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

// Bounded item-instance ledger. The game must supply stable instance IDs
// and validated rarity/gear metadata; never infer identity from a bag row.
struct ItemRecord {
 Loadout Item{};
 int Rarity=0;
 Target Gear=Target::Invalid;
 bool PerkEligible=false;
 bool Valid()const{return Item.Valid(Rarity,Gear,PerkEligible);}
};
struct Ledger {
 // Covers the current 500-item bag plus 1,000-item vault.
 static constexpr int Capacity=1500;
 Inventory Bag{};
 std::vector<ItemRecord> Items;
 uint64_t NextId=1;
 bool Valid()const{
  if(!Bag.Valid()||NextId==0||Items.size()>Capacity)return false;
  uint64_t Previous=0;
  for(const auto& Record:Items){
   if(!Record.Valid()||Record.Item.Instance<=Previous||Record.Item.Instance>=NextId)return false;
   Previous=Record.Item.Instance;
  }
  return true;
 }
 ItemRecord* Find(uint64_t Id){
  for(auto& R:Items)if(R.Item.Instance==Id)return &R;
  return nullptr;
 }
 uint64_t Add(int Rarity,Target T,bool PerkEligible){
  if(!Valid()||Items.size()>=Capacity||NextId==UINT64_MAX||Rarity<0||Rarity>5||!ValidTarget(T))return 0;
  ItemRecord R{}; R.Item.Instance=NextId;R.Rarity=Rarity;R.Gear=T;R.PerkEligible=PerkEligible;
  Items.push_back(R);return NextId++;
 }
 bool InsertRune(uint64_t Id,int Index,Rune R){
  if(!Valid())return false;
  auto* P=Find(Id);return P&&Socket(Bag,P->Item,P->Rarity,P->Gear,P->PerkEligible,Index,R);
 }
 bool RemoveRune(uint64_t Id,int Index){
  if(!Valid())return false;
  auto* P=Find(Id);return P&&Unsocket(Bag,P->Item,P->Rarity,P->Gear,P->PerkEligible,Index);
 }
 // Upgrade metadata only if every installed rune remains compatible.
 bool UpdateQuality(uint64_t Id,int Rarity,bool PerkEligible){
  if(!Valid())return false;
  auto* P=Find(Id);if(!P)return false;
  ItemRecord Candidate=*P;Candidate.Rarity=Rarity;Candidate.PerkEligible=PerkEligible;
  if(!Candidate.Valid())return false;
  *P=Candidate;return true;
 }
 // Sale/salvage returns all installed runes or fails without mutation.
 bool RemoveItem(uint64_t Id){
  if(!Valid())return false;
  for(auto It=Items.begin();It!=Items.end();++It){
   if(It->Item.Instance!=Id)continue;
   Inventory Returned=Bag;
   for(Rune R:It->Item.Sockets)if(R!=Rune::Empty&&!Returned.Grant(R))return false;
   Items.erase(It);Bag=Returned;return true;
  }
  return false;
 }
 // Validate an entire decoded snapshot before replacing live state.
 bool Restore(const Ledger& Snapshot){
  if(!Snapshot.Valid())return false;
  *this=Snapshot;return true;
 }
};


// Versioned, portable ledger record. IDs are stored as unsigned 64-bit words;
// a platform save adapter must preserve their full width. No actor pointers,
// inventory indices or compiler-dependent struct layouts enter this format.
inline constexpr uint64_t SaveVersion=1;
inline constexpr std::size_t SaveHeaderWords=3+RuneCount;
inline constexpr std::size_t SaveItemWords=7;
inline constexpr std::size_t MaxSaveWords=SaveHeaderWords+Ledger::Capacity*SaveItemWords;
inline bool EncodeLedger(const Ledger& Source,std::vector<uint64_t>& Out){
 if(!Source.Valid())return false;
 std::vector<uint64_t> Words;
 Words.reserve(SaveHeaderWords+Source.Items.size()*SaveItemWords);
 Words.push_back(SaveVersion);Words.push_back(Source.NextId);Words.push_back(Source.Items.size());
 for(int Count:Source.Bag.Counts)Words.push_back(static_cast<uint64_t>(Count));
 for(const auto& R:Source.Items){
  Words.push_back(R.Item.Instance);Words.push_back(static_cast<uint64_t>(R.Rarity));
  Words.push_back(static_cast<uint64_t>(R.Gear));Words.push_back(R.PerkEligible?1u:0u);
  for(Rune Id:R.Item.Sockets)Words.push_back(static_cast<uint64_t>(Id));
 }
 Out.swap(Words);return true;
}
inline bool DecodeLedger(const std::vector<uint64_t>& Words,Ledger& Out){
 if(Words.size()<SaveHeaderWords||Words.size()>MaxSaveWords||Words[0]!=SaveVersion
    ||Words[2]>Ledger::Capacity)return false;
 const auto Count=static_cast<std::size_t>(Words[2]);
 if(Words.size()!=SaveHeaderWords+Count*SaveItemWords)return false;
 Ledger Candidate;
 Candidate.NextId=Words[1];
 std::size_t P=3;
 for(auto& Owned:Candidate.Bag.Counts){
  if(Words[P]>MaxOwned)return false;
  Owned=static_cast<int>(Words[P++]);
 }
 Candidate.Items.reserve(Count);
 for(std::size_t I=0;I<Count;++I){
  ItemRecord R{};
  R.Item.Instance=Words[P++];
  if(Words[P]>5)return false;
  R.Rarity=static_cast<int>(Words[P++]);
  if(Words[P]>static_cast<uint64_t>(Target::Armor))return false;
  R.Gear=static_cast<Target>(Words[P++]);
  if(Words[P]>1)return false;
  R.PerkEligible=Words[P++]!=0;
  for(auto& Slot:R.Item.Sockets){
   if(Words[P]>=RuneCount)return false;
   Slot=static_cast<Rune>(Words[P++]);
  }
  Candidate.Items.push_back(R);
 }
 if(!Candidate.Valid())return false;
 Out=std::move(Candidate);return true;
}

}
