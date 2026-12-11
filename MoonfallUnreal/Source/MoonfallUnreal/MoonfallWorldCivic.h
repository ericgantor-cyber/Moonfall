#pragma once
#include "MoonfallLivingSimulation.h"
#include "MoonfallNorthZones.h"
// Append-only civic IDs: never change dungeon, quest, ferry or exploration IDs.
namespace MoonfallWorldCivic {
using namespace MoonfallLivingSimulation;
inline constexpr int CampaignCount=RegionCount;
inline constexpr int NorthFirst=CampaignCount;
// Preserve the island ID even if new Northern provinces are appended.
inline constexpr int IslandId=15;
inline constexpr int TerritoryCount=CampaignCount+MoonfallNorth::ZoneCount+1;
inline constexpr int SaveVersion=3;
inline constexpr int FirstWorldRecordCount=16;
constexpr bool ValidTerritory(int Id){return Id>=0&&Id<TerritoryCount;}
constexpr int NorthIndex(int Id){return !ValidTerritory(Id)||Id<NorthFirst||Id==IslandId?-1:Id-NorthFirst-(Id>IslandId?1:0);}
constexpr int RecordCount(int Version){return Version==1||Version==2?CampaignCount:Version==SaveVersion?TerritoryCount:0;}
constexpr bool ValidRecordCount(int Version,int Count){
 return Version==SaveVersion?Count>=FirstWorldRecordCount&&Count<=TerritoryCount:
     RecordCount(Version)>0&&Count==RecordCount(Version);
}
constexpr bool ValidRecord(int Record,int Version){
 return ValidCivicRecordVersion(Record,Version==SaveVersion?2:Version);
}
constexpr FCivicGrowth Decode(int Record,int Version){
 return UnpackCivicGrowthVersion(Record,Version==SaveVersion?2:Version);
}
constexpr const char* Name(int Id){
 constexpr const char* CampaignNames[]={"Ashen Wilds","Moonveil Forest","Hollow Depths","Iron Foundry","Frostbound Reach","Eclipse Wastes"};
 if(!ValidTerritory(Id))return "";
 if(Id<CampaignCount)return CampaignNames[Id];
 if(Id==IslandId)return "Island settlement";
 return MoonfallNorth::Zones[NorthIndex(Id)].Name;
}
// Abstract coastal trade links, not new physical ferry or travel routes.
constexpr bool Linked(int A,int B){
 if(!ValidTerritory(A)||!ValidTerritory(B)||A==B)return false;
 if(A<CampaignCount&&B<CampaignCount)return A-B==1||B-A==1;
 if(A==IslandId||B==IslandId){const int Other=A==IslandId?B:A;return Other==0||Other==NorthFirst;}
 if(NorthIndex(A)>=0&&NorthIndex(B)>=0)return MoonfallNorth::Linked(NorthIndex(A),NorthIndex(B));
 return false;
}
struct FNetwork { FCivicGrowth Regions[TerritoryCount]{}; };
struct FConditions { EWeather Weather[TerritoryCount]{}; int Danger[TerritoryCount]{},Strain[TerritoryCount]{}; };
constexpr bool Valid(const FNetwork& S,const FConditions& C){
 for(int I=0;I<TerritoryCount;++I)if(!ValidCivicGrowth(S.Regions[I])||!ValidWeather(C.Weather[I])||
   C.Danger[I]<0||C.Danger[I]>100||C.Strain[I]<0||C.Strain[I]>100)return false;
 return true;
}
constexpr bool OpenRoute(const FConditions& C,int A,int B){
 return Linked(A,B)&&C.Danger[A]<65&&C.Danger[B]<65&&!Severe(C.Weather[A])&&!Severe(C.Weather[B])&&
  C.Weather[A]!=EWeather::Ash&&C.Weather[B]!=EWeather::Ash;
}
constexpr FNetwork Trade(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int A=0;A<TerritoryCount;++A)for(int B=A+1;B<TerritoryCount;++B){
  if(!OpenRoute(C,A,B))continue;
  const int X=Before.Regions[A].Reserves,Y=Before.Regions[B].Reserves;
  const int Donor=X>=65&&Y<=35?A:Y>=65&&X<=35?B:-1;
  if(Donor<0)continue;
  const int Recipient=Donor==A?B:A;
  const int Available=S.Regions[Donor].Reserves-60,Need=40-S.Regions[Recipient].Reserves;
  const int Units=Available<Need?Available:Need;
  const int Transfer=Units<0?0:Units>5?5:Units;
  S.Regions[Donor].Reserves-=Transfer;S.Regions[Recipient].Reserves+=Transfer;
 }
 return S;
}
constexpr FNetwork Migrate(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int A=0;A<TerritoryCount;++A){
  const auto Src=Before.Regions[A];
  if(Src.Households<=1||Severe(C.Weather[A])||
   !(C.Danger[A]>=65||Src.Reserves<20||Src.Households>CivicHouseholdCapacity(CivicGrowthTier(Src.Development))))continue;
  int Best=-1,Score=-1;
  for(int B=0;B<TerritoryCount;++B){
   if(!Linked(A,B)||C.Danger[B]>=50||Severe(C.Weather[B])||C.Weather[B]==EWeather::Ash)continue;
   const auto Dest=Before.Regions[B];
   const int Capacity=CivicHouseholdCapacity(CivicGrowthTier(Dest.Development));
   if(Dest.Reserves<35||Dest.Households>=Capacity||S.Regions[B].Households>=Capacity)continue;
   const int Rank=Dest.Development+Dest.Reserves-C.Danger[B];
   if(Rank>Score){Best=B;Score=Rank;}
  }
  if(Best>=0&&S.Regions[A].Households>1){--S.Regions[A].Households;++S.Regions[Best].Households;}
 }
 return S;
}
// Local production and upkeep use aggregate reserve units only.
// A larger population is productive in safe conditions but also consumes supplies.
enum class EIndustry : unsigned char { Farming, Forestry, Mining, Harbor, Craft };
constexpr EIndustry Industry(int Id){
 if(Id==IslandId)return EIndustry::Harbor;
 if(Id<CampaignCount){
  return Id==1?EIndustry::Forestry:Id==2||Id==4?EIndustry::Mining:
      Id==3?EIndustry::Craft:EIndustry::Farming;
 }
 const int N=NorthIndex(Id);
 if(N<0)return EIndustry::Farming;
 using B=MoonfallNorth::EBiome;
 switch(MoonfallNorth::Zones[N].Biome){
  case B::GlacialCoast:return EIndustry::Harbor;
  case B::PineForest:return EIndustry::Forestry;
  case B::Tundra:case B::HighMountains:case B::CrystalValley:return EIndustry::Mining;
  case B::RuinedCity:case B::EclipseCitadel:return EIndustry::Craft;
  default:return EIndustry::Farming;
 }
}
constexpr const char* IndustryName(EIndustry I){
 switch(I){case EIndustry::Farming:return "Farming";case EIndustry::Forestry:return "Forestry";
 case EIndustry::Mining:return "Mining";case EIndustry::Harbor:return "Harbor";
 case EIndustry::Craft:return "Crafts";}
 return "";
}
constexpr int Production(int Id,FCivicGrowth R,EWeather W,int Danger){
 if(!ValidTerritory(Id)||!ValidCivicGrowth(R)||!ValidWeather(W)||Danger<0||Danger>=65||
    W==EWeather::Ash||W==EWeather::Storm)return 0;
 const auto Type=Industry(Id);
 if(W==EWeather::Snow&&Type!=EIndustry::Mining)return 0;
 const bool Favorable=(Type==EIndustry::Farming&&(W==EWeather::Clear||W==EWeather::Rain))||
   (Type==EIndustry::Forestry&&(W==EWeather::Rain||W==EWeather::Fog))||
   (Type==EIndustry::Mining&&(W==EWeather::Snow||W==EWeather::Clear))||
   (Type==EIndustry::Harbor&&W==EWeather::Clear)||Type==EIndustry::Craft;
 return R.Households==0?0:(R.Households/4)+(Favorable?1:0);
}
constexpr int Upkeep(FCivicGrowth R){
 return ValidCivicGrowth(R)?(R.Households+3)/4:0;
}
struct FOfflineReport {
 int Hours=0,DevelopmentDelta=0,ReserveDelta=0,HouseholdDelta=0;
 int Expanded=0,Declined=0,Formed=0,Migrated=0,TradeUnits=0;
 bool Capped=false;
};
constexpr FNetwork Step(FNetwork S,const FConditions& C,FOfflineReport* Report=nullptr){
 if(!Valid(S,C))return S;
 for(int I=0;I<TerritoryCount;++I){
  auto& R=S.Regions[I];
  R.Reserves=CivicClamp(R.Reserves+Production(I,R,C.Weather[I],C.Danger[I])-Upkeep(R));
  R=StepCivicGrowth(R,C.Weather[I],C.Danger[I],C.Strain[I]);
 }
 const FNetwork BeforeTrade=S;
 S=Trade(S,C);
 if(Report)for(int I=0;I<TerritoryCount;++I){
  const int Gain=S.Regions[I].Reserves-BeforeTrade.Regions[I].Reserves;
  if(Gain>0)Report->TradeUnits+=Gain;
 }
 for(int I=0;I<TerritoryCount;++I){
  auto& R=S.Regions[I];
  if(R.Households<CivicHouseholdCapacity(CivicGrowthTier(R.Development))&&R.Reserves>=70&&
     C.Danger[I]<35&&!Severe(C.Weather[I])&&C.Weather[I]!=EWeather::Ash){++R.Households;R.Reserves-=10;if(Report)++Report->Formed;}
 }
 const FNetwork BeforeMigration=S;
 S=Migrate(S,C);
 if(Report)for(int I=0;I<TerritoryCount;++I){const int Gain=S.Regions[I].Households-BeforeMigration.Regions[I].Households;if(Gain>0)Report->Migrated+=Gain;}
 return S;
}
constexpr FOfflineCivicConditions Conditions(int Id,long long Hour){
 if(!ValidTerritory(Id)||Hour<0||Hour>CivicMaxUtc/3600)return {};
 if(Id<CampaignCount)return OfflineCivicConditions(Id,Hour);
 const int Day=static_cast<int>((Hour/24)%7),Shift=static_cast<int>(Hour%24);
 const int Cycle=static_cast<int>((Hour+Id+Hour/24)%6);
 EWeather W=Cycle==0?EWeather::Storm:Cycle<3?EWeather::Rain:EWeather::Clear;
 if(Id!=IslandId){
  using B=MoonfallNorth::EBiome;
  const auto Biome=MoonfallNorth::Zones[NorthIndex(Id)].Biome;
  if(Biome==B::GlacialCoast||Biome==B::Tundra||Biome==B::HighMountains)
   W=Cycle<3?EWeather::Snow:Cycle==3?EWeather::Storm:EWeather::Fog;
  else if(Biome==B::Deadlands||Biome==B::EclipseCitadel)
   W=Cycle<2?EWeather::Ash:Cycle==2?EWeather::Storm:EWeather::Clear;
 }
 const bool Disruption=(Day+Id*2)%7==0&&Shift>=18;
 return {W,Disruption?65:30+((Day+Id)%5)*5,
  Disruption?65:15+((Day+Id*2)%5)*5+(Severe(W)?10:0)};
}
constexpr FNetwork CatchUp(FNetwork S,long long Saved,long long Now,FOfflineReport* Report=nullptr){
 if(Report)*Report={};
 for(int I=0;I<TerritoryCount;++I)if(!ValidCivicGrowth(S.Regions[I]))return S;
 const FNetwork Before=S;
 const int Steps=OfflineCivicSteps(Saved,Now);
 if(Report){Report->Hours=Steps;Report->Capped=ValidCivicUtc(Saved)&&ValidCivicUtc(Now)&&Now>Saved&&(Now-Saved)/3600>OfflineCivicHourCap;}
 for(int H=0;H<Steps;++H){
  FConditions C{};
  for(int I=0;I<TerritoryCount;++I){const auto V=Conditions(I,Saved/3600+H+1);C.Weather[I]=V.Weather;C.Danger[I]=V.Danger;C.Strain[I]=V.Strain;}
  S=Step(S,C,Report);
 }
 if(Report)for(int I=0;I<TerritoryCount;++I){
  const auto A=Before.Regions[I],B=S.Regions[I];
  Report->DevelopmentDelta+=B.Development-A.Development;Report->ReserveDelta+=B.Reserves-A.Reserves;
  Report->HouseholdDelta+=B.Households-A.Households;
  Report->Expanded+=B.Development>A.Development;Report->Declined+=B.Development<A.Development;
 }
 return S;
}
constexpr bool Symmetric(){for(int A=0;A<TerritoryCount;++A)for(int B=0;B<TerritoryCount;++B)if(Linked(A,B)!=Linked(B,A))return false;return true;}
static_assert(CampaignCount==6&&NorthFirst==6&&IslandId==15&&TerritoryCount>=16&&MoonfallNorth::ZoneCount>=9);
static_assert(Symmetric()&&Linked(0,IslandId)&&Linked(IslandId,NorthFirst));
static_assert(ValidRecordCount(1,6)&&ValidRecordCount(2,6)&&ValidRecordCount(3,16)&&!ValidRecordCount(3,6));
}
