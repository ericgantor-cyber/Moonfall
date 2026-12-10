#pragma once
#include "MoonfallGearAdvisorPolicy.h"
// Named regional caches use existing equipment codes, set traits and slots.
// The cache names identify the discovery, not a new persistent item family.
namespace MoonfallLunarEquipment {
struct FCache { const char* Name; int Code; };
struct FDefinition {const char* Name; int Slot,Trait,Quality,Tier;};
inline constexpr FDefinition Regions[6]={
 {"Ashen Oath",0,1,2,5},
 {"Moonveil Covenant",1,2,2,5},
 {"Hollow Chorus",2,3,2,5},
 {"Foundry Testament",3,1,2,5},
 {"Frostbound Memory",7,2,2,5},
 {"Eclipse Seal",8,3,2,5}
};
constexpr FCache ForRegion(int Region,int ActiveSlots){
 using namespace MoonfallEquipmentLayout;
 if(Region<0||Region>=6||!ValidFullActiveCount(ActiveSlots))return {"",0};
 const auto R=Regions[Region];
 const int Code=EncodeFullItem(R.Slot,R.Trait,R.Quality,R.Tier);
 return CanOperateFull(Code,ActiveSlots,EInventoryOperation::Equip)?FCache{R.Name,Code}:FCache{"",0};
}
constexpr bool ValidCaches(){
 for(int R=0;R<6;++R){
  const auto C=ForRegion(R,9);
  if(!C.Code)return false;
  for(int J=0;J<R;++J)if(C.Code==ForRegion(J,9).Code)return false;
 }
 return !ForRegion(-1,9).Code&&!ForRegion(6,9).Code&&!ForRegion(0,0).Code;
}
static_assert(ValidCaches(),"All mainland cache equipment must be distinct and valid");
}
