#pragma once
#include "MoonfallDragonProfiles.h"
#include <cstdint>
namespace MoonfallDragonPopulation {
enum class ETerritory { Campaign, Northern, Hellforge, DeepWaters };
struct FRegion {
 ETerritory Territory;
 const char* Name;
 int LocalZone, Count, MinLevel, MaxLevel;
 int Species[8];
};
// Each campaign and Northern province has its own species pool.
// Stable region ordering and slot IDs must not be changed after release.
inline constexpr FRegion Regions[]={
 {ETerritory::Campaign,"Ashen Wilds",0,14,8,18,{39,15,25,5,23,41,45,22}},
 {ETerritory::Campaign,"Moonveil Forest",1,14,12,22,{8,24,17,21,34,42,31,10}},
 {ETerritory::Campaign,"Hollow Depths",2,14,18,28,{27,2,3,41,36,7,20,33}},
 {ETerritory::Campaign,"Iron Foundry",3,14,24,34,{12,22,19,43,40,9,15,39}},
 {ETerritory::Campaign,"Frostbound Reach",4,14,30,40,{32,18,26,9,13,40,30,43}},
 {ETerritory::Campaign,"Eclipse Wastes",5,14,36,48,{14,4,37,29,11,44,6,0}},
 {ETerritory::Northern,"Shiverwake Coast",0,12,9,20,{16,13,30,38,36,24,31,26}},
 {ETerritory::Northern,"Wolfsong Timberlands",1,12,12,24,{10,17,24,31,39,8,21,42}},
 {ETerritory::Northern,"Palehorn Tundra",2,12,16,28,{9,18,20,32,40,26,13,27}},
 {ETerritory::Northern,"Gravewind Barrens",3,12,22,38,{0,3,25,33,41,14,29,37}},
 {ETerritory::Northern,"Verdant Rift",4,12,22,34,{8,19,21,34,42,17,10,24}},
 {ETerritory::Northern,"Skyshard Summits",5,12,28,44,{1,12,26,35,43,13,28,40}},
 {ETerritory::Northern,"Sunken Crown",6,12,32,46,{2,7,27,36,20,16,37,3}},
 {ETerritory::Northern,"Starveil Vale",7,12,34,46,{6,11,28,44,1,26,35,9}},
 {ETerritory::Northern,"Nightspire Dominion",8,12,40,50,{4,14,29,37,0,7,11,44}},
 {ETerritory::Hellforge,"Dom's Hellforge",0,16,30,50,{5,15,22,23,45,5,15,22}},
 {ETerritory::DeepWaters,"Deep Waters Island",0,14,15,42,{16,30,38,36,27,2,26,13}}
};
inline constexpr int RegionCount=sizeof(Regions)/sizeof(Regions[0]);
inline constexpr int Count=222;
inline constexpr const char* Titles[]={"the Firstborn","the Stormcaller","the Scarred","the Ancient","the Wanderer","the Watchful","the Veiled","the Crowned","the Unbroken","the Silent","the Roaring","the Lost","the Dread","the Guardian","the Exiled","the Eternal"};
struct FDragon {int Id,Region,Slot,Species,Level; const char* Title;};
constexpr FDragon Get(int Id) {
 if(Id<0||Id>=Count)return {-1,-1,-1,-1,0,nullptr};
 int Offset=Id;
 for(int R=0;R<RegionCount;++R){
  const auto& Z=Regions[R];
  if(Offset<Z.Count)return {Id,R,Offset,Z.Species[Offset%8],Z.MinLevel+(Z.MaxLevel-Z.MinLevel)*Offset/(Z.Count-1),Titles[Offset]};
  Offset-=Z.Count;
 }
 return {-1,-1,-1,-1,0,nullptr};
}
constexpr int IdFor(int Region,int Slot) {
 if(Region<0||Region>=RegionCount||Slot<0||Slot>=Regions[Region].Count)return -1;
 int Id=Slot;for(int R=0;R<Region;++R)Id+=Regions[R].Count;return Id;
}
constexpr bool Valid(){
 int Total=0;
 for(int R=0;R<RegionCount;++R){
  const auto& Z=Regions[R];
  if(Z.Count<2||Z.Count>16||Z.MinLevel<1||Z.MaxLevel<Z.MinLevel)return false;
  for(int S:Z.Species)if(!MoonfallDragons::Profile(S))return false;
  for(int S=0;S<Z.Count;++S){const auto D=Get(IdFor(R,S));if(D.Region!=R||D.Slot!=S||D.Level<Z.MinLevel||D.Level>Z.MaxLevel)return false;}
  Total+=Z.Count;
 }
 return Total==Count&&Get(-1).Id==-1&&Get(Count).Id==-1;
}
static_assert(Valid(),"Exactly 222 individually addressable dragons across 17 regions");
// Four words hold the entire population; no shifting by >=64.
// Layout is shared by mouse hit testing and drawing. One bounded regional
// page rather than materializing 222 UI widgets.
// Only untouched, distant encounters can be retired; a damaged dragon is never reset.
constexpr bool CanRetire(float Distance,float HP,float MaxHP){
 return Distance>4200.f&&Distance<=1000000.f&&MaxHP>0.f&&MaxHP<=100000000.f&&HP==MaxHP;
}
constexpr int ClampRegion(int R){return R<0?0:R>=RegionCount?RegionCount-1:R;}
constexpr int StepRegion(int R,int Direction){return ClampRegion(ClampRegion(R)+(Direction==1?1:Direction==-1?-1:0));}
constexpr int PageRows(float H){const int N=H>=650.f?16:H>=240.f?int((H-118.f)/25.f):0;return N<1?1:N>16?16:N;}
constexpr int PageStart(int Row,int Rows,int N){if(Rows<1||N<1)return 0;const int S=Row<0?0:Row>=N?N-1:Row;return (S/Rows)*Rows;}
struct FDefeats {
 std::uint64_t Words[4]{};
 constexpr bool Has(int Id) const {return Id>=0&&Id<Count&&(Words[Id/64]&(std::uint64_t{1}<<(Id%64)));}
 constexpr bool Mark(int Id){if(Id<0||Id>=Count||Has(Id))return false;Words[Id/64]|=std::uint64_t{1}<<(Id%64);return true;}
 constexpr bool Valid() const {return !(Words[3]>>30);}
 constexpr int RegionVictories(int R) const {
  if(!Valid()||R<0||R>=RegionCount)return 0;
  int N=0;for(int S=0;S<Regions[R].Count;++S)if(Has(IdFor(R,S)))++N;return N;
 }
 constexpr int Victories() const {
  if(!Valid())return 0;
  int N=0;for(int R=0;R<RegionCount;++R)N+=RegionVictories(R);return N;
 }
 constexpr int Next(int R) const {
  if(!Valid()||R<0||R>=RegionCount)return -1;
  for(int S=0;S<Regions[R].Count;++S){const int Id=IdFor(R,S);if(!Has(Id))return Id;}
  return -1;
 }
};
}
