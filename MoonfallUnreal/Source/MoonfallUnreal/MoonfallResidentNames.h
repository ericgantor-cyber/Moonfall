#pragma once
#include <string_view>
// Authored names are presentation data, not relationship or ancestry evidence.
// Stable IDs remain the sole keys for saves, quests and relationship systems.
namespace MoonfallResidentNames {
struct FNameRecord { std::string_view Id; const char* Surname; const char* FullName; };
inline constexpr FNameRecord Names[]={
 {"CrossroadsGuide","Wayfarer","Elian Wayfarer"},
 {"Alden","Ironvale","Alden Ironvale"},
 {"Starweaver","Mooncrest","Starweaver Mooncrest"},
 {"Leafwhisper","Greenbough","Leafwhisper Greenbough"},
 {"Anvilkeeper","Stoneforge","Anvilkeeper Stoneforge"},
 {"PipHearthfoot","Hearthfoot","Pip Hearthfoot"},
 {"EmberScout","Emberfall","Ember Scout Emberfall"},
 {"Geargrin","Copperwheel","Geargrin Copperwheel"},
 {"Mossfang","Wildthorn","Mossfang Wildthorn"},
 {"Birchroot","Elderwood","Birchroot Elderwood"},
 {"Duskveil","Nightbloom","Duskveil Nightbloom"},
 {"Silverwatch","Dawnshield","Silverwatch Dawnshield"},
 {"Ashscale","Cindercrest","Ashscale Cindercrest"},
 {"FirstlightArchivist","Dawnquill","Archivist Veyra Dawnquill"},
 {"FirstlightWatchkeeper","Stoneward","Warden Cael Stoneward"},
 {"waystation_ashen_scout","Runner","Cinder Runner"},
 {"waystation_ashen_artisan","Keeper","Ashforge Keeper"},
 {"waystation_moonveil_scout","Fernstep","Mira Fernstep"},
 {"waystation_moonveil_scholar","Whisper","Selune Whisper"},
 {"waystation_hollows_scout","Tunnelwatch","Nox Tunnelwatch"},
 {"waystation_hollows_tinker","Flint","Dara Flint"},
 {"waystation_foundry_scout","Spark","Kora Spark"},
 {"waystation_foundry_tinker","Ironhand","Mek Ironhand"},
 {"waystation_frost_scout","Froststep","Eira Froststep"},
 {"waystation_frost_scholar","Snowbind","Orin Snowbind"},
 {"waystation_eclipse_scout","Nightroad","Sable Nightroad"},
 {"waystation_eclipse_elder","Rune","Vesper Rune"}
};
constexpr const FNameRecord* Find(std::string_view Id){
 for(const auto& Record:Names)if(Record.Id==Id)return &Record;
 return nullptr;
}
constexpr const char* FullNameOr(std::string_view Id,const char* Fallback){
 const auto* Record=Find(Id);return Record?Record->FullName:Fallback;
}
constexpr bool ValidCatalog(){
 for(const auto& A:Names){
  if(A.Id.empty()||std::string_view(A.Surname).empty())return false;
  const std::string_view Full(A.FullName),Last(A.Surname);
  if(Full.size()<=Last.size()||Full.substr(Full.size()-Last.size())!=Last||
      Full[Full.size()-Last.size()-1]!=' ')return false;
  for(const auto& B:Names)if(&A!=&B&&(A.Id==B.Id||Full==B.FullName))return false;
 }
 return true;
}
// Deterministic generated house surnames, separate from the authored NPCs.
// IDs retain the same name when a household relocates.
inline constexpr const char* HousePrefixes[]={"Amber","Briar","Cobalt","Dawn","Ebon","Flint","Gilded","Hollow","Ivory","Juniper","Kestrel","Lunar"};
inline constexpr const char* HouseSuffixes[]={"brook","cairn","dell","field","glen","haven","mere","peak","ridge","shore","spire","wood"};
constexpr const char* HousePrefix(int Id){return Id>=0&&Id<144?HousePrefixes[Id/12]:"";}
constexpr const char* HouseSuffix(int Id){return Id>=0&&Id<144?HouseSuffixes[Id%12]:"";}
// Stable personal names derive from the original parent house and birth slot.
inline constexpr const char* GivenStarts[]={"Ael","Bel","Cael","Daer","Eli","Fael","Galen","Halen","Iri","Jor","Kael","Lio","Maer","Neri","Orin","Phae","Quin","Rael","Sera","Talen","Uri","Vael","Wyn","Yara"};
inline constexpr const char* GivenEnds[]={"an","el","en","ia","in","is","on","or","ra","ren","wyn","ys"};
constexpr const char* ChildNameStart(int Parent,int Slot){
 const int Id=Parent>=0&&Parent<144&&Slot>=0&&Slot<2?Parent*2+Slot:-1;
 return Id>=0?GivenStarts[Id/12]:"";
}
constexpr const char* ChildNameEnd(int Parent,int Slot){
 const int Id=Parent>=0&&Parent<144&&Slot>=0&&Slot<2?Parent*2+Slot:-1;
 return Id>=0?GivenEnds[Id%12]:"";
}
static_assert(std::string_view(HousePrefix(0))=="Amber"&&std::string_view(HouseSuffix(143))=="wood");
static_assert(ValidCatalog());
static_assert(sizeof(Names)/sizeof(Names[0])==27);
static_assert(std::string_view(FullNameOr("Alden",""))=="Alden Ironvale");
static_assert(std::string_view(FullNameOr("Unknown","Custom"))=="Custom");
}
