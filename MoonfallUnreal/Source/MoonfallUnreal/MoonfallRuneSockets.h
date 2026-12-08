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
 FlamePerk, FrostPerk, RestorationPerk, GuardianPerk,
 Ember, Amethyst, Jade, AmberGuard, VioletGuard, VerdantGuard,
 PrismaticWeapon, PrismaticArmor,
 GreaterMight,
 GreaterPrecision,
 GreaterSpellpower,
 GreaterVitality,
 GreaterProtection,
 GreaterHaste,
 GreaterFlamePerk,
 GreaterFrostPerk,
 GreaterRestorationPerk,
 GreaterGuardianPerk,
 GreaterEmber,
 GreaterAmethyst,
 GreaterJade,
 GreaterAmberGuard,
 GreaterVioletGuard,
 GreaterVerdantGuard,
 GreaterPrismaticWeapon,
 GreaterPrismaticArmor,
 MasterworkMight,
 MasterworkPrecision,
 MasterworkSpellpower,
 MasterworkVitality,
 MasterworkProtection,
 MasterworkHaste,
 MasterworkFlamePerk,
 MasterworkFrostPerk,
 MasterworkRestorationPerk,
 MasterworkGuardianPerk,
 MasterworkEmber,
 MasterworkAmethyst,
 MasterworkJade,
 MasterworkAmberGuard,
 MasterworkVioletGuard,
 MasterworkVerdantGuard,
 MasterworkPrismaticWeapon,
 MasterworkPrismaticArmor, Count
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
 {Shape::Diamond,Target::Armor,"Guardian"},
 {Shape::Round,Target::Weapon,"Ember"},
 {Shape::Round,Target::Weapon,"Amethyst"},
 {Shape::Round,Target::Weapon,"Jade"},
 {Shape::Round,Target::Armor,"Amber Guard"},
 {Shape::Round,Target::Armor,"Violet Guard"},
 {Shape::Round,Target::Armor,"Verdant Guard"},
 {Shape::Round,Target::Weapon,"Prismatic Weapon"},
 {Shape::Round,Target::Armor,"Prismatic Armor"},
 {Shape::Round,Target::Weapon,"Greater Might"},
 {Shape::Round,Target::Weapon,"Greater Precision"},
 {Shape::Round,Target::Weapon,"Greater Spellpower"},
 {Shape::Round,Target::Armor,"Greater Vitality"},
 {Shape::Round,Target::Armor,"Greater Protection"},
 {Shape::Round,Target::Armor,"Greater Haste"},
 {Shape::Diamond,Target::Weapon,"Greater Flame"},
 {Shape::Diamond,Target::Weapon,"Greater Frost"},
 {Shape::Diamond,Target::Weapon,"Greater Restoration"},
 {Shape::Diamond,Target::Armor,"Greater Guardian"},
 {Shape::Round,Target::Weapon,"Greater Ember"},
 {Shape::Round,Target::Weapon,"Greater Amethyst"},
 {Shape::Round,Target::Weapon,"Greater Jade"},
 {Shape::Round,Target::Armor,"Greater Amber Guard"},
 {Shape::Round,Target::Armor,"Greater Violet Guard"},
 {Shape::Round,Target::Armor,"Greater Verdant Guard"},
 {Shape::Round,Target::Weapon,"Greater Prismatic Weapon"},
 {Shape::Round,Target::Armor,"Greater Prismatic Armor"},
 {Shape::Round,Target::Weapon,"Masterwork Might"},
 {Shape::Round,Target::Weapon,"Masterwork Precision"},
 {Shape::Round,Target::Weapon,"Masterwork Spellpower"},
 {Shape::Round,Target::Armor,"Masterwork Vitality"},
 {Shape::Round,Target::Armor,"Masterwork Protection"},
 {Shape::Round,Target::Armor,"Masterwork Haste"},
 {Shape::Diamond,Target::Weapon,"Masterwork Flame"},
 {Shape::Diamond,Target::Weapon,"Masterwork Frost"},
 {Shape::Diamond,Target::Weapon,"Masterwork Restoration"},
 {Shape::Diamond,Target::Armor,"Masterwork Guardian"},
 {Shape::Round,Target::Weapon,"Masterwork Ember"},
 {Shape::Round,Target::Weapon,"Masterwork Amethyst"},
 {Shape::Round,Target::Weapon,"Masterwork Jade"},
 {Shape::Round,Target::Armor,"Masterwork Amber Guard"},
 {Shape::Round,Target::Armor,"Masterwork Violet Guard"},
 {Shape::Round,Target::Armor,"Masterwork Verdant Guard"},
 {Shape::Round,Target::Weapon,"Masterwork Prismatic Weapon"},
 {Shape::Round,Target::Armor,"Masterwork Prismatic Armor"}
};
inline constexpr bool ValidRune(Rune R){return int(R)>0&&int(R)<RuneCount;}
inline constexpr int RuneFamilies=18;
inline constexpr int QualityCount=3;
inline constexpr int RuneQuality(Rune R){return ValidRune(R)?1+(int(R)-1)/RuneFamilies:0;}
inline constexpr Rune BaseRune(Rune R){return ValidRune(R)?static_cast<Rune>(1+(int(R)-1)%RuneFamilies):Rune::Empty;}
inline constexpr Rune AtQuality(Rune R,int Quality){
 return ValidRune(R)&&Quality>=1&&Quality<=QualityCount
     ?static_cast<Rune>(int(BaseRune(R))+(Quality-1)*RuneFamilies):Rune::Empty;
}
inline constexpr float QualityMultiplier(Rune R){return RuneQuality(R)==3?1.5f:RuneQuality(R)==2?1.25f:RuneQuality(R)==1?1.f:0.f;}
static_assert(RuneCount==1+RuneFamilies*QualityCount,"Rune quality banks must preserve IDs");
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
// Color is independent of shape compatibility: a mismatched round rune
// remains usable, but does not satisfy the socket bonus.
enum class Color : uint8_t { None=0,Red=1,Yellow=2,Orange=3,Blue=4,Purple=5,Green=6,Prismatic=7,Meta=8 };
inline constexpr Color RuneColor(Rune R){
 switch(BaseRune(R)){
  case Rune::Might:case Rune::Spellpower:return Color::Red;
  case Rune::Precision:case Rune::Haste:return Color::Yellow;
  case Rune::Vitality:case Rune::Protection:return Color::Blue;
  case Rune::Ember:case Rune::AmberGuard:return Color::Orange;
  case Rune::Amethyst:case Rune::VioletGuard:return Color::Purple;
  case Rune::Jade:case Rune::VerdantGuard:return Color::Green;
  case Rune::PrismaticWeapon:case Rune::PrismaticArmor:return Color::Prismatic;
  case Rune::FlamePerk:case Rune::FrostPerk:case Rune::RestorationPerk:case Rune::GuardianPerk:return Color::Meta;
  default:return Color::None;
 }
}
inline constexpr bool MatchesColor(Color Socket,Color Inserted){
 const int S=int(Socket),R=int(Inserted);
 if(Socket==Color::Meta)return Inserted==Color::Meta;
 return (S==1||S==2||S==4)&&R>=1&&R<=7&&(S&R)!=0;
}
inline constexpr Color DefaultSocketColor(int Rarity,int Index,Target T,bool PerkEligible){
 const auto S=SocketShape(Rarity,Index,T,PerkEligible);
 if(S==Shape::Locked)return Color::None;
 if(S==Shape::Diamond)return Color::Meta;
 return Index==1?Color::Yellow:Index==0?(T==Target::Weapon?Color::Red:Color::Blue)
     :(T==Target::Weapon?Color::Blue:Color::Red);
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
// Optional authored primary-color pattern, with all open sockets filled.
inline bool HasSocketBonus(const Loadout& Item,int Rarity,Target T,bool PerkEligible,const Color (&Pattern)[3]){
 if(!Item.Valid(Rarity,T,PerkEligible))return false;
 bool Any=false;
 for(int I=0;I<3;++I){
  const auto S=SocketShape(Rarity,I,T,PerkEligible);
  if(S==Shape::Locked){if(Pattern[I]!=Color::None)return false;continue;}
  Any=true;
  if((S==Shape::Diamond)!=(Pattern[I]==Color::Meta)
     ||!MatchesColor(Pattern[I],RuneColor(Item.Sockets[I])))return false;
 }
 return Any;
}
inline bool HasDefaultSocketBonus(const Loadout& Item,int Rarity,Target T,bool PerkEligible){
 const Color Pattern[3]={DefaultSocketColor(Rarity,0,T,PerkEligible),
  DefaultSocketColor(Rarity,1,T,PerkEligible),DefaultSocketColor(Rarity,2,T,PerkEligible)};
 return HasSocketBonus(Item,Rarity,T,PerkEligible,Pattern);
}
struct ColorCounts{
 int Red=0,Yellow=0,Blue=0;
};
inline constexpr bool MetaActive(Rune R,ColorCounts C){
 if(C.Red<0||C.Yellow<0||C.Blue<0)return false;
 switch(BaseRune(R)){
  case Rune::FlamePerk:return C.Red>=2&&C.Yellow>=1;
  case Rune::FrostPerk:return C.Blue>=2&&C.Red>=1;
  case Rune::RestorationPerk:return C.Blue>=2&&C.Yellow>=1;
  case Rune::GuardianPerk:return C.Blue>=2&&C.Red>=1&&C.Yellow>=1;
  default:return false;
 }
}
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
 // Valid ledgers maintain strictly ascending IDs. Retain the public
 // linear Find behavior for callers that may inspect an invalid ledger.
 std::size_t FindSortedIndex(uint64_t Id)const{
  std::size_t First=0,Last=Items.size();
  while(First<Last){
   const auto Mid=First+(Last-First)/2;
   if(Items[Mid].Item.Instance<Id)First=Mid+1;else Last=Mid;
  }
  return First<Items.size()&&Items[First].Item.Instance==Id?First:Items.size();
 }
 ItemRecord* Find(uint64_t Id){
  for(auto& R:Items)if(R.Item.Instance==Id)return &R;
  return nullptr;
 }
 ItemRecord* FindValidated(uint64_t Id){
  const auto I=FindSortedIndex(Id);
  return I<Items.size()?&Items[I]:nullptr;
 }
 uint64_t Add(int Rarity,Target T,bool PerkEligible){
  if(!Valid()||Items.size()>=Capacity||NextId==UINT64_MAX||Rarity<0||Rarity>5||!ValidTarget(T))return 0;
  ItemRecord R{}; R.Item.Instance=NextId;R.Rarity=Rarity;R.Gear=T;R.PerkEligible=PerkEligible;
  Items.push_back(R);return NextId++;
 }
 bool InsertRune(uint64_t Id,int Index,Rune R){
  if(!Valid())return false;
  auto* P=FindValidated(Id);return P&&Socket(Bag,P->Item,P->Rarity,P->Gear,P->PerkEligible,Index,R);
 }
 bool RemoveRune(uint64_t Id,int Index){
  if(!Valid())return false;
  auto* P=FindValidated(Id);return P&&Unsocket(Bag,P->Item,P->Rarity,P->Gear,P->PerkEligible,Index);
 }
 // Upgrade metadata only if every installed rune remains compatible.
 bool UpdateQuality(uint64_t Id,int Rarity,bool PerkEligible){
  if(!Valid())return false;
  auto* P=FindValidated(Id);if(!P)return false;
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


// Resolve color counts only from distinct, explicitly equipped instances.
inline constexpr std::size_t MaxEquippedRuneItems=24;
namespace Detail {
inline bool ResolveEquipped(const Ledger& L,const std::vector<uint64_t>& Equipped,
                            const ItemRecord* (&Records)[MaxEquippedRuneItems]){
 if(!L.Valid()||Equipped.size()>MaxEquippedRuneItems)return false;
 for(std::size_t I=0;I<Equipped.size();++I){
  const auto Id=Equipped[I];
  if(!Id)return false;
  for(std::size_t J=0;J<I;++J)if(Equipped[J]==Id)return false;
  const auto Index=L.FindSortedIndex(Id);
  if(Index==L.Items.size())return false;
  Records[I]=&L.Items[Index];
 }
 return true;
}
inline ColorCounts CountColors(const ItemRecord* const (&Records)[MaxEquippedRuneItems],std::size_t Count){
 ColorCounts C{};
 for(std::size_t I=0;I<Count;++I){
  for(Rune R:Records[I]->Item.Sockets){
   const auto Color=RuneColor(R);
   if(MatchesColor(MoonfallRuneSockets::Color::Red,Color))++C.Red;
   if(MatchesColor(MoonfallRuneSockets::Color::Yellow,Color))++C.Yellow;
   if(MatchesColor(MoonfallRuneSockets::Color::Blue,Color))++C.Blue;
  }
 }
 return C;
}
} // namespace Detail
inline bool EquippedColors(const Ledger& L,const std::vector<uint64_t>& Equipped,ColorCounts& Out){
 const ItemRecord* Records[MaxEquippedRuneItems]{};
 if(!Detail::ResolveEquipped(L,Equipped,Records))return false;
 Out=Detail::CountColors(Records,Equipped.size());return true;
}


// All values are provisional tuning inputs for the native stat pipeline.
// Basis points are additive: 100 bps = one percentage point. Neither
// inactive meta runes nor items outside the equipped set contribute.
struct RuneBonuses {
 int Strength=0,Intellect=0,Stamina=0;
 int CritBps=0,HasteBps=0,ProtectionBps=0;
 int FlameBps=0,FrostBps=0,HealingBps=0,GuardianBps=0;
 int MatchedItems=0,ActiveMetas=0;
};
inline constexpr int BoundedAdd(int Old,int Value,int Cap){
 return Old+Value>Cap?Cap:Old+Value;
}
inline constexpr int QualityValue(Rune R,int Value){
 return Value*(RuneQuality(R)==3?6:RuneQuality(R)==2?5:RuneQuality(R)==1?4:0)/4;
}
inline void AddRoundBonus(RuneBonuses& B,Rune R){
 const auto Q=[R](int V){return QualityValue(R,V);};
 const auto Str=[&](int V){B.Strength=BoundedAdd(B.Strength,Q(V),24);};
 const auto Int=[&](int V){B.Intellect=BoundedAdd(B.Intellect,Q(V),24);};
 const auto Sta=[&](int V){B.Stamina=BoundedAdd(B.Stamina,Q(V),30);};
 const auto Crit=[&](int V){B.CritBps=BoundedAdd(B.CritBps,Q(V),600);};
 const auto Haste=[&](int V){B.HasteBps=BoundedAdd(B.HasteBps,Q(V),600);};
 const auto Prot=[&](int V){B.ProtectionBps=BoundedAdd(B.ProtectionBps,Q(V),400);};
 switch(BaseRune(R)){
  case Rune::Might:Str(4);break;
  case Rune::Precision:Crit(100);break;
  case Rune::Spellpower:Int(4);break;
  case Rune::Vitality:Sta(4);break;
  case Rune::Protection:Prot(60);break;
  case Rune::Haste:Haste(100);break;
  case Rune::Ember:Str(2);Crit(50);break;
  case Rune::Amethyst:Int(3);Str(1);break;
  case Rune::Jade:Crit(50);Int(2);break;
  case Rune::AmberGuard:Prot(30);Haste(50);break;
  case Rune::VioletGuard:Sta(2);Prot(30);break;
  case Rune::VerdantGuard:Sta(2);Haste(50);break;
  case Rune::PrismaticWeapon:Str(1);Int(1);Crit(25);break;
  case Rune::PrismaticArmor:Sta(1);Prot(15);Haste(25);break;
  default:break;
 }
}
inline bool EvaluateEquippedRunes(const Ledger& L,const std::vector<uint64_t>& Equipped,RuneBonuses& Out){
 const ItemRecord* Records[MaxEquippedRuneItems]{};
 if(!Detail::ResolveEquipped(L,Equipped,Records))return false;
 const auto Colors=Detail::CountColors(Records,Equipped.size());
 RuneBonuses B{};
 for(std::size_t I=0;I<Equipped.size();++I){
   const auto& R=*Records[I];
   for(Rune S:R.Item.Sockets){
    if(!ValidRune(S))continue;
    if(Catalog[int(S)].Form==Shape::Round)AddRoundBonus(B,S);
    else if(MetaActive(S,Colors)){
     ++B.ActiveMetas;
     // Identical meta families do not stack: strongest active quality wins.
     const int V=QualityValue(S,200);
     int* Channel=nullptr;
     switch(BaseRune(S)){
      case Rune::FlamePerk:Channel=&B.FlameBps;break;
      case Rune::FrostPerk:Channel=&B.FrostBps;break;
      case Rune::RestorationPerk:Channel=&B.HealingBps;break;
      case Rune::GuardianPerk:Channel=&B.GuardianBps;break;
      default:break;
     }
     if(Channel&&V>*Channel)*Channel=V;
    }
   }
   if(HasDefaultSocketBonus(R.Item,R.Rarity,R.Gear,R.PerkEligible)){
    ++B.MatchedItems;
    if(R.Gear==Target::Weapon)B.CritBps=BoundedAdd(B.CritBps,25,600);
    else B.HasteBps=BoundedAdd(B.HasteBps,25,600);
   }
 }
 Out=B;return true;
}
// Separate, caller-provided rolls in [0,9999]. This policy never grants a
// drop twice; the native caller must tie one roll to a committed reward.
enum class DropSource : uint8_t { Enemy,Elite,Boss,Dungeon };
inline constexpr int DropChanceBps(DropSource S){
 return S==DropSource::Enemy?500:S==DropSource::Elite?1500:
        S==DropSource::Boss?10000:S==DropSource::Dungeon?3500:0;
}
inline constexpr bool ValidRoll(int V){return V>=0&&V<10000;}
inline Rune RollRuneDrop(DropSource S,int Level,int ChanceRoll,int QualityRoll,int FamilyRoll){
 if(Level<1||Level>100||!ValidRoll(ChanceRoll)||!ValidRoll(QualityRoll)||!ValidRoll(FamilyRoll)
    ||ChanceRoll>=DropChanceBps(S))return Rune::Empty;
 const bool Premium=S==DropSource::Boss||S==DropSource::Dungeon;
 const bool Elite=S==DropSource::Elite;
 const int Q=Premium&&Level>=50&&QualityRoll<1000?3:
     Level>=20&&QualityRoll<(Premium?3500:Elite?1500:500)?2:1;
 Rune Pool[RuneFamilies]{};
 int N=0;
 for(int I=1;I<=RuneFamilies;++I){
  const auto R=static_cast<Rune>(I);
  const auto C=RuneColor(R);
  if(C==Color::Meta&&(!Premium||Level<30))continue;
  if(C==Color::Prismatic&&(!(Premium||Elite)||Level<20))continue;
  Pool[N++]=R;
 }
 return N?AtQuality(Pool[FamilyRoll*N/10000],Q):Rune::Empty;
}

// Rune Forge recipes use only loose runes; socketed runes cannot be consumed.
// Salvage and completed crafts are caller-owned until native integration.
struct ForgeProgress {
 int Crafts=0;
 int RecipeRankLimit=10; // Runtime discovery ceiling; lifetime crafts are never lost.
 static constexpr int MaxCrafts=10000;
 bool Valid()const{return Crafts>=0&&Crafts<=MaxCrafts&&RecipeRankLimit>=1&&RecipeRankLimit<=10;}
 int Rank()const{return !Valid()?0:Crafts/5+1>=RecipeRankLimit?RecipeRankLimit:1+Crafts/5;}
 int RankProgress()const{return !Valid()?0:Rank()==10||Crafts>=Rank()*5?5:Crafts%5;}
 int CraftsUntilRank(int Required)const{
  if(!Valid()||Required<1||Required>RecipeRankLimit)return -1;
  const int Missing=(Required-1)*5-Crafts;
  return Missing>0?Missing:0;
 }
};
struct Recipe {
 Rune Output=Rune::Empty,Input=Rune::Empty;
 int Copies=0,Salvage=0,RequiredRank=0;
 bool Valid()const{return ValidRune(Output)&&Salvage>0&&RequiredRank>0;}
};
inline constexpr Recipe ForgeRecipe(Rune Output){
 if(!ValidRune(Output))return {};
 const int Q=RuneQuality(Output);
 const bool Meta=RuneColor(Output)==Color::Meta,Prismatic=RuneColor(Output)==Color::Prismatic;
 if(Q==1)return {Output,Rune::Empty,0,Meta?60:Prismatic?45:20,Meta?5:Prismatic?4:1};
 return {Output,AtQuality(Output,Q-1),3,Q==2?30:90,
         Q==2?(Meta?6:Prismatic?5:3):(Meta?10:Prismatic?8:7)};
}
inline int UnlockedForgeRecipes(const ForgeProgress& P){
 if(!P.Valid())return 0;
 int Count=0;
 for(int I=1;I<RuneCount;++I)if(ForgeRecipe(static_cast<Rune>(I)).RequiredRank<=P.Rank())++Count;
 return Count;
}
inline int NextForgeUnlockRank(const ForgeProgress& P){
 if(!P.Valid())return 0;
 int Next=0;
 for(int I=1;I<RuneCount;++I){
  const int Required=ForgeRecipe(static_cast<Rune>(I)).RequiredRank;
  if(Required>P.Rank()&&(!Next||Required<Next))Next=Required;
 }
 return Next;
}
enum class ActionStatus { Ready, Invalid, Rank, Salvage, Ingredients, Full, EmptySocket, AlreadySocketed, NoRune, Incompatible };
inline ActionStatus ForgeStatus(const Inventory& Bag,const ForgeProgress& P,int Salvage,Rune Output){
 const Recipe R=ForgeRecipe(Output);
 if(!Bag.Valid()||!P.Valid()||!R.Valid())return ActionStatus::Invalid;
 if(P.Rank()<R.RequiredRank)return ActionStatus::Rank;
 if(Salvage<R.Salvage)return ActionStatus::Salvage;
 if(Bag.Counts[int(Output)]>=MaxOwned)return ActionStatus::Full;
 if(R.Copies>0&&(!ValidRune(R.Input)||Bag.Counts[int(R.Input)]<R.Copies))return ActionStatus::Ingredients;
 return ActionStatus::Ready;
}
inline bool CanForge(const Inventory& Bag,const ForgeProgress& P,int Salvage,Rune Output){
 return ForgeStatus(Bag,P,Salvage,Output)==ActionStatus::Ready;
}
inline ActionStatus SocketStatus(const Inventory& Bag,const Loadout& Item,int Rarity,Target T,bool Perk,int Index,Rune R){
 if(!Bag.Valid()||!Item.Valid(Rarity,T,Perk)||Index<0||Index>2)return ActionStatus::Invalid;
 if(SocketShape(Rarity,Index,T,Perk)==Shape::Locked)return ActionStatus::Incompatible;
 const Rune Old=Item.Sockets[Index];
 if(R==Rune::Empty){
  if(!ValidRune(Old))return ActionStatus::EmptySocket;
  return Bag.Counts[int(Old)]>=MaxOwned?ActionStatus::Full:ActionStatus::Ready;
 }
 if(!Fits(Rarity,Index,T,Perk,R))return ActionStatus::Incompatible;
 if(Old==R)return ActionStatus::AlreadySocketed;
 if(Bag.Counts[int(R)]<=0)return ActionStatus::NoRune;
 if(Old!=Rune::Empty&&Bag.Counts[int(Old)]>=MaxOwned)return ActionStatus::Full;
 return ActionStatus::Ready;
}
inline bool ForgeRune(Inventory& Bag,ForgeProgress& P,int& Salvage,Rune Output){
 if(!CanForge(Bag,P,Salvage,Output))return false;
 const Recipe R=ForgeRecipe(Output);
 if(R.Copies>0)Bag.Counts[int(R.Input)]-=R.Copies;
 ++Bag.Counts[int(Output)];
 Salvage-=R.Salvage;
 if(P.Crafts<ForgeProgress::MaxCrafts)++P.Crafts;
 return true;
}

inline constexpr int MaxForgeBatch=5;
inline int AvailableForgeBatch(const Inventory& Bag,const ForgeProgress& P,int Salvage,Rune Output){
 if(!CanForge(Bag,P,Salvage,Output))return 0;
 const Recipe R=ForgeRecipe(Output);
 int Count=MaxForgeBatch;
 const int Space=MaxOwned-Bag.Counts[int(Output)];
 if(Count>Space)Count=Space;
 if(Count>Salvage/R.Salvage)Count=Salvage/R.Salvage;
 if(R.Copies>0&&Count>Bag.Counts[int(R.Input)]/R.Copies)Count=Bag.Counts[int(R.Input)]/R.Copies;
 return Count;
}
// Material-only plan for making missing prerequisite runes, not a transaction
// or a promise of rank access. Each step descends one quality tier.
struct ForgeMaterialPlan {
 bool Valid=false;
 int TotalSalvage=0,PrerequisiteCrafts=0;
 Rune NextPrerequisite=Rune::Empty;
 int NextPrerequisiteCount=0;
 int CraftsByQuality[QualityCount]{};
};
inline ForgeMaterialPlan PlanForgeMaterials(const Inventory& Bag,Rune Output,int Count){
 ForgeMaterialPlan Plan{};
 if(!Bag.Valid()||!ValidRune(Output)||Count<1||Count>MaxForgeBatch
    ||Count>MaxOwned-Bag.Counts[int(Output)])return Plan;
 Rune Current=Output;int Needed=Count;
 for(int Depth=0;Depth<3;++Depth){
  const Recipe R=ForgeRecipe(Current);
  if(!R.Valid()||Needed<1||Needed>MaxOwned-Bag.Counts[int(Current)])return {};
  Plan.TotalSalvage+=R.Salvage*Needed;
  Plan.CraftsByQuality[RuneQuality(Current)-1]=Needed;
  if(Depth>0){
   Plan.PrerequisiteCrafts+=Needed;
   Plan.NextPrerequisite=Current;Plan.NextPrerequisiteCount=Needed;
  }
  if(R.Copies==0){Plan.Valid=true;return Plan;}
  if(!ValidRune(R.Input)||RuneQuality(R.Input)>=RuneQuality(Current))return {};
  const int Missing=R.Copies*Needed-Bag.Counts[int(R.Input)];
  if(Missing<=0){Plan.Valid=true;return Plan;}
  Current=R.Input;Needed=Missing;
 }
 return {};
}
// Suggest inexpensive training without consuming scarce prerequisite runes.
// Research gates are never bypassed; this is a read-only, one-batch plan.
struct ForgeTrainingPlan {
 Rune Selection=Rune::Empty;
 int Count=0,SalvageCost=0,RemainingActions=0;
 bool Ready()const{return ValidRune(Selection)&&Count>0;}
};
inline ForgeTrainingPlan PlanForgeTraining(const Inventory& Bag,const ForgeProgress& P,int Salvage,Rune Goal){
 ForgeTrainingPlan Best{};
 if(!Bag.Valid()||!P.Valid()||Salvage<0||!ValidRune(Goal))return Best;
 const int Need=P.CraftsUntilRank(ForgeRecipe(Goal).RequiredRank);
 if(Need<=0)return Best;
 Best.RemainingActions=Need;
 for(int I=1;I<=RuneFamilies;++I){
  const auto R=static_cast<Rune>(I);
  const auto Recipe=ForgeRecipe(R);
  const int Available=AvailableForgeBatch(Bag,P,Salvage,R);
  const int Count=Available<Need?Available:Need;
  if(Count<=0||Recipe.Copies!=0)continue;
  const int Cost=Recipe.Salvage*Count;
  const bool Same=R==BaseRune(Goal),BestSame=Best.Selection==BaseRune(Goal);
  if(Count>Best.Count||(Count==Best.Count&&(Cost<Best.SalvageCost||
      (Cost==Best.SalvageCost&&Same&&!BestSame)))){
   Best.Selection=R;Best.Count=Count;Best.SalvageCost=Cost;
  }
 }
 return Best;
}
// Transient navigation bookmark. Returning is explicit and never crafts.
struct ForgePrepBookmark {
 Rune Goal=Rune::Empty;
 int Quantity=0;
 bool Active()const{return ValidRune(Goal)&&Quantity>=1&&Quantity<=MaxForgeBatch;}
 void Clear(){Goal=Rune::Empty;Quantity=0;}
 bool Begin(Rune Output,int Count,const ForgeMaterialPlan& Plan,Rune& Selection,int& SelectedCount){
  if(Active()||!ValidRune(Output)||Count<1||Count>MaxForgeBatch||!Plan.Valid
     ||!ValidRune(Plan.NextPrerequisite)||BaseRune(Output)!=BaseRune(Plan.NextPrerequisite)
     ||RuneQuality(Plan.NextPrerequisite)>=RuneQuality(Output)||Plan.NextPrerequisiteCount<1)return false;
  Goal=Output;Quantity=Count;Selection=Plan.NextPrerequisite;
  SelectedCount=Plan.NextPrerequisiteCount>MaxForgeBatch?MaxForgeBatch:Plan.NextPrerequisiteCount;
  return true;
 }
 bool BeginTraining(Rune Output,int Count,const ForgeTrainingPlan& Plan,Rune& Selection,int& SelectedCount){
  if(Active()||!ValidRune(Output)||Count<1||Count>MaxForgeBatch||!Plan.Ready()
     ||Plan.Count>MaxForgeBatch||Plan.Count>Plan.RemainingActions||RuneQuality(Plan.Selection)!=1
     ||Plan.Selection==Output)return false;
  Goal=Output;Quantity=Count;Selection=Plan.Selection;SelectedCount=Plan.Count;return true;
 }
 bool Return(Rune& Selection,int& SelectedCount){
  if(!Active())return false;
  Selection=Goal;SelectedCount=Quantity;Clear();return true;
 }
};
// Lower-quality prerequisite crafts earn real profession progress. Estimate
// additional training actions only when a stage is still rank-locked. This
// does not assume which other recipes are used or their material costs.
struct ForgeChainProgress {
 bool Valid=false;
 int ExtraTrainingCrafts=0,FirstBlockedRank=0,ResultRank=0,MissingRankRecipes=0;
};
inline ForgeChainProgress PlanForgeProgress(const ForgeMaterialPlan& Plan,const ForgeProgress& P,Rune Output){
 ForgeChainProgress Result{};
 if(!Plan.Valid||!P.Valid()||!ValidRune(Output))return Result;
 ForgeProgress Progress=P;
 // Estimate the entire material chain, but explicitly distinguish research
 // requirements from training actions. No discovery is granted by this quote.
 const int GoalRank=ForgeRecipe(Output).RequiredRank;
 Result.MissingRankRecipes=GoalRank>P.RecipeRankLimit?GoalRank-P.RecipeRankLimit:0;
 if(Result.MissingRankRecipes>0)Progress.RecipeRankLimit=GoalRank;
 for(int Q=1;Q<=RuneQuality(Output);++Q){
  const int Count=Plan.CraftsByQuality[Q-1];
  if(Count<0||Count>MaxForgeBatch*9)return {};
  if(Count==0)continue;
  const auto Recipe=ForgeRecipe(AtQuality(Output,Q));
  const int Gap=Progress.CraftsUntilRank(Recipe.RequiredRank);
  if(Gap<0)return {};
  if(Gap>0&&!Result.FirstBlockedRank)Result.FirstBlockedRank=Recipe.RequiredRank;
  Result.ExtraTrainingCrafts+=Gap;
  const int Remaining=ForgeProgress::MaxCrafts-Progress.Crafts;
  Progress.Crafts+=Gap+Count<Remaining?Gap+Count:Remaining;
 }
 Result.Valid=true;Result.ResultRank=Progress.Rank();return Result;
}
// Read-only exact batch requirements and successful-transaction preview.
// Invalid input is rejected before catalog indexing.
struct ForgeBatchQuote {
 bool Valid=false;
 int RequiredRank=0,SalvageCost=0,IngredientCost=0,MissingSalvage=0,MissingIngredients=0,MissingSpace=0,Available=0;
 int IngredientOwned=0,ResultIngredients=0;
 ForgeMaterialPlan MaterialPlan{};
 ForgeChainProgress ChainProgress{};
 ForgeTrainingPlan TrainingPlan{};
 int MissingChainSalvage=0,MissingRankRecipes=0;
 int ResultRank=0,ResultRankProgress=0,ResultSalvage=0,ResultOwned=0,NewRecipes=0;
 bool Ready()const{return Valid&&MissingRankRecipes==0&&MissingSalvage==0&&MissingIngredients==0&&MissingSpace==0&&Available>0;}
};
inline ForgeBatchQuote QuoteForgeBatch(const Inventory& Bag,const ForgeProgress& P,int Salvage,Rune Output,int Count){
 ForgeBatchQuote Q{};
 const Recipe R=ForgeRecipe(Output);
 if(!Bag.Valid()||!P.Valid()||Salvage<0||!R.Valid()||Count<1||Count>MaxForgeBatch)return Q;
 Q.Valid=true;Q.RequiredRank=R.RequiredRank;Q.MissingRankRecipes=R.RequiredRank>P.RecipeRankLimit?R.RequiredRank-P.RecipeRankLimit:0;Q.SalvageCost=R.Salvage*Count;Q.IngredientCost=R.Copies*Count;
 Q.MissingSalvage=Q.SalvageCost>Salvage?Q.SalvageCost-Salvage:0;
 Q.IngredientOwned=R.Copies>0?Bag.Counts[int(R.Input)]:0;
 Q.MissingIngredients=Q.IngredientCost>Q.IngredientOwned?Q.IngredientCost-Q.IngredientOwned:0;
 const int Space=MaxOwned-Bag.Counts[int(Output)];
 Q.MissingSpace=Count>Space?Count-Space:0;
 Q.Available=AvailableForgeBatch(Bag,P,Salvage,Output);
 Q.TrainingPlan=PlanForgeTraining(Bag,P,Salvage,Output);
 if(Q.MissingIngredients>0){
  Q.MaterialPlan=PlanForgeMaterials(Bag,Output,Count);
  if(Q.MaterialPlan.Valid){
   Q.ChainProgress=PlanForgeProgress(Q.MaterialPlan,P,Output);
   Q.MissingChainSalvage=Q.MaterialPlan.TotalSalvage>Salvage?Q.MaterialPlan.TotalSalvage-Salvage:0;
  }
 }
 if(Q.Ready()){
  ForgeProgress After=P;
  const int Remaining=ForgeProgress::MaxCrafts-P.Crafts;
  After.Crafts+=Count<Remaining?Count:Remaining;
  Q.ResultRank=After.Rank();Q.ResultRankProgress=After.RankProgress();
  if(Q.ResultRank>P.Rank())Q.NewRecipes=UnlockedForgeRecipes(After)-UnlockedForgeRecipes(P);
  Q.ResultSalvage=Salvage-Q.SalvageCost;Q.ResultOwned=Bag.Counts[int(Output)]+Count;
  Q.ResultIngredients=Q.IngredientOwned-Q.IngredientCost;
 }
 return Q;
}
// Bounded, wrapping navigation across recipes affordable for one craft.
// A zero result means no affordable recipe; never silently changes inventory.
inline Rune NextCraftableForgeRecipe(const Inventory& Bag,const ForgeProgress& P,int Salvage,int Current,int Direction){
 if(!Bag.Valid()||!P.Valid()||Salvage<0||Current<0||Current>=RuneCount||(Direction!=1&&Direction!=-1))return Rune::Empty;
 int Choice=Current;
 for(int I=0;I<RuneCount;++I){
  Choice=(Choice+RuneCount+Direction)%RuneCount;
  if(Choice>0&&CanForge(Bag,P,Salvage,static_cast<Rune>(Choice)))return static_cast<Rune>(Choice);
 }
 return Rune::Empty;
}
// Only the filtered craftable view constrains quantity to available stock.
// Zero available keeps the quantity at one; the transaction stays blocked.
constexpr int CraftableQuantity(int Requested,int Available){
 const int Limit=Available<1?1:Available>MaxForgeBatch?MaxForgeBatch:Available;
 return Requested<1?1:Requested>Limit?Limit:Requested;
}
static_assert(CraftableQuantity(5,2)==2&&CraftableQuantity(3,0)==1,"bounded craftable quantity");
inline bool ForgeBatch(Inventory& Bag,ForgeProgress& P,int& Salvage,Rune Output,int Count){
 if(Count<1||Count>AvailableForgeBatch(Bag,P,Salvage,Output))return false;
 Inventory Candidate=Bag;ForgeProgress Progress=P;int Funds=Salvage;
 for(int I=0;I<Count;++I)if(!ForgeRune(Candidate,Progress,Funds,Output))return false;
 Bag=Candidate;P=Progress;Salvage=Funds;return true;
}

// Versioned, portable ledger record. IDs are stored as unsigned 64-bit words;
// a platform save adapter must preserve their full width. No actor pointers,
// inventory indices or compiler-dependent struct layouts enter this format.
inline constexpr uint64_t SaveVersion=3;
inline constexpr int V2RuneCount=19;
inline constexpr int LegacyRuneCount=11;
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
 if(Words.size()<3+LegacyRuneCount||Words.size()>MaxSaveWords
    ||(Words[0]!=1&&Words[0]!=2&&Words[0]!=SaveVersion)||Words[2]>Ledger::Capacity)return false;
 const int StoredRuneCount=Words[0]==1?LegacyRuneCount:Words[0]==2?V2RuneCount:RuneCount;
 const auto Count=static_cast<std::size_t>(Words[2]);
 if(Words.size()!=3+StoredRuneCount+Count*SaveItemWords)return false;
 Ledger Candidate;
 Candidate.NextId=Words[1];
 std::size_t P=3;
 for(int I=0;I<StoredRuneCount;++I){
  if(Words[P]>MaxOwned)return false;
  Candidate.Bag.Counts[I]=static_cast<int>(Words[P++]);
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
   if(Words[P]>=static_cast<uint64_t>(StoredRuneCount))return false;
   Slot=static_cast<Rune>(Words[P++]);
  }
  Candidate.Items.push_back(R);
 }
 if(!Candidate.Valid())return false;
 Out=std::move(Candidate);return true;
}

}
