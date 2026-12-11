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
inline constexpr int AtlasRows=4;
inline constexpr int AtlasPages=(TerritoryCount+AtlasRows-1)/AtlasRows;
constexpr int ClampAtlasPage(int Page){return Page<0?0:Page>=AtlasPages?AtlasPages-1:Page;}
constexpr int StepAtlasPage(int Page,int Direction){return ClampAtlasPage(ClampAtlasPage(Page)+(Direction==-1?-1:Direction==1?1:0));}
constexpr int AtlasTerritory(int Page,int Row){
 if(Page<0||Page>=AtlasPages||Row<0||Row>=AtlasRows)return -1;
 const int Id=Page*AtlasRows+Row;return ValidTerritory(Id)?Id:-1;
}
constexpr bool AtlasToggleHit(float X,float Y){return X>=18.f&&X<126.f&&Y>=84.f&&Y<102.f;}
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
 return Linked(A,B)&&C.Danger[A]<65&&C.Danger[B]<65&&C.Strain[A]<80&&C.Strain[B]<80&&!Severe(C.Weather[A])&&!Severe(C.Weather[B])&&
  C.Weather[A]!=EWeather::Ash&&C.Weather[B]!=EWeather::Ash;
}
// Larger communities retain additional reserves to cover household upkeep.
constexpr int ReserveFloor(FCivicGrowth R,int Base){
 const int Extra=R.Households>8?R.Households-8:0;
 return CivicClamp(Base+Extra);
}
constexpr FNetwork Trade(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int A=0;A<TerritoryCount;++A)for(int B=A+1;B<TerritoryCount;++B){
  if(!OpenRoute(C,A,B))continue;
  const int X=Before.Regions[A].Reserves,Y=Before.Regions[B].Reserves;
  const int Donor=X>=65&&Y<=35&&Before.Regions[A].Households>0?A:Y>=65&&X<=35&&Before.Regions[B].Households>0?B:-1;
  if(Donor<0)continue;
  const int Recipient=Donor==A?B:A;
  const int Available=S.Regions[Donor].Reserves-ReserveFloor(S.Regions[Donor],60),Need=40-S.Regions[Recipient].Reserves;
  const int Units=Available<Need?Available:Need;
  const int Transfer=Units<0?0:Units>5?5:Units;
  S.Regions[Donor].Reserves-=Transfer;S.Regions[Recipient].Reserves+=Transfer;
 }
 return S;
}
// Emergency relief moves existing supplies, prioritizing the most depleted neighbor.
constexpr FNetwork Relief(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int A=0;A<TerritoryCount;++A){
  if(Before.Regions[A].Households==0||Before.Regions[A].Reserves<50||S.Regions[A].Reserves<=ReserveFloor(S.Regions[A],45))continue;
  int Best=-1;
  for(int B=0;B<TerritoryCount;++B){
   if(!OpenRoute(C,A,B)||Before.Regions[B].Reserves>=15||S.Regions[B].Reserves>=20)continue;
   if(Best<0||S.Regions[B].Reserves<S.Regions[Best].Reserves)Best=B;
  }
  if(Best<0)continue;
  const int Available=S.Regions[A].Reserves-ReserveFloor(S.Regions[A],45),Need=20-S.Regions[Best].Reserves;
  const int Units=Available<Need?Available:Need;
  const int Transfer=Units>4?4:Units;
  S.Regions[A].Reserves-=Transfer;S.Regions[Best].Reserves+=Transfer;
 }
 return S;
}
// Emergency regional corridors reach isolated shortages through inhabited transit hubs.
// Only original donors export; transit hubs neither create nor consume cargo.
constexpr int ReliefDistance(const FNetwork& S,const FConditions& C,int A,int B){
 if(!ValidTerritory(A)||!ValidTerritory(B)||A==B)return -1;
 int Distance[TerritoryCount]{},Queue[TerritoryCount]{};
 for(int I=0;I<TerritoryCount;++I)Distance[I]=-1;
 int Head=0,Tail=0;Distance[A]=0;Queue[Tail++]=A;
 while(Head<Tail){
  const int From=Queue[Head++];
  if(Distance[From]>=3)continue;
  for(int To=0;To<TerritoryCount;++To){
   if(Distance[To]>=0||!OpenRoute(C,From,To))continue;
   if(To!=B&&(S.Regions[To].Households==0||S.Regions[To].Reserves<20))continue;
   Distance[To]=Distance[From]+1;
   if(To==B)return Distance[To];
   Queue[Tail++]=To;
  }
 }
 return -1;
}
constexpr FNetwork CorridorRelief(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int B=0;B<TerritoryCount;++B){
  if(Before.Regions[B].Households==0||S.Regions[B].Reserves>=10)continue;
  int Best=-1,BestDistance=4,BestSurplus=0;
  for(int A=0;A<TerritoryCount;++A){
   if(Before.Regions[A].Households==0||Before.Regions[A].Reserves<75)continue;
   const int Surplus=S.Regions[A].Reserves-ReserveFloor(S.Regions[A],65);
   if(Surplus<=0)continue;
   const int Distance=ReliefDistance(Before,C,A,B);
   if(Distance<2||Distance>3)continue;
   if(Distance<BestDistance||(Distance==BestDistance&&Surplus>BestSurplus)){
    Best=A;BestDistance=Distance;BestSurplus=Surplus;
   }
  }
  if(Best<0)continue;
  const int Need=15-S.Regions[B].Reserves;
  const int Units=Need<BestSurplus?Need:BestSurplus;
  const int Transfer=Units<3?Units:3;
  S.Regions[Best].Reserves-=Transfer;S.Regions[B].Reserves+=Transfer;
 }
 return S;
}
constexpr FNetwork Migrate(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int A=0;A<TerritoryCount;++A){
  const auto Src=Before.Regions[A];
  // A final household can evacuate only when reserves are exhausted or danger is extreme.
  const bool Critical=Src.Reserves==0||C.Danger[A]>=85;
  const int Minimum=Critical?0:1;
  if(Src.Households<=Minimum||Severe(C.Weather[A])||C.Weather[A]==EWeather::Ash||
   !(C.Danger[A]>=65||Src.Reserves<20||Src.Households>CivicHouseholdCapacity(CivicGrowthTier(Src.Development))))continue;
  int Best=-1,Score=-1;
  for(int B=0;B<TerritoryCount;++B){
   if(!Linked(A,B)||C.Danger[B]>=50||C.Strain[B]>=80||Severe(C.Weather[B])||C.Weather[B]==EWeather::Ash)continue;
   const auto Dest=Before.Regions[B];
   const int Capacity=CivicHouseholdCapacity(CivicGrowthTier(Dest.Development));
   if(Dest.Reserves<35||Dest.Households>=Capacity||S.Regions[B].Households>=Capacity)continue;
   const int Rank=Dest.Development+Dest.Reserves-C.Danger[B];
   if(Rank>Score){Best=B;Score=Rank;}
  }
  if(Best>=0&&S.Regions[A].Households>Minimum){--S.Regions[A].Households;++S.Regions[Best].Households;}
 }
 return S;
}
// Household labor and upkeep supplement the existing civic economy.
constexpr FCivicGrowth HouseholdEconomy(FCivicGrowth R,EWeather Weather,int Danger,int Strain){
 if(!ValidCivicGrowth(R)||!ValidWeather(Weather)||Danger<0||Danger>100||Strain<0||Strain>100)return R;
 const int Upkeep=R.Households/4;
 const bool Productive=!Severe(Weather)&&Weather!=EWeather::Ash&&Danger<50&&Strain<65;
 const int Labor=Productive?R.Households/3:0;
 R.Reserves=CivicClamp(R.Reserves+Labor-Upkeep);
 return R;
}
// Invest surplus in reconstruction only where residents can safely work.
constexpr FCivicGrowth Reconstruct(FCivicGrowth R,EWeather Weather,int Danger,int Strain){
 if(!ValidCivicGrowth(R)||!ValidWeather(Weather)||Danger<0||Danger>=35||Strain<0||Strain>=50||
    Severe(Weather)||Weather==EWeather::Ash||R.Households<2||R.Development>=35||R.Reserves<45)return R;
 const int Room=35-R.Development;
 const int Work=Room<2?Room:2;
 R.Development+=Work;
 R.Reserves-=Work;
 return R;
}
// Reopen vacant settlements using existing households, never spontaneous population.
// Establish a supply cache for a vacant territory before relocation.
constexpr FNetwork PrepareResettlement(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int B=0;B<TerritoryCount;++B){
  if(Before.Regions[B].Households!=0||S.Regions[B].Reserves>=40||
     C.Danger[B]>=35||C.Strain[B]>=50)continue;
  int Best=-1;
  for(int A=0;A<TerritoryCount;++A){
   if(!OpenRoute(C,A,B)||C.Danger[A]>=35||C.Strain[A]>=50||
      Before.Regions[A].Households<5||S.Regions[A].Reserves<ReserveFloor(S.Regions[A],60)+5)continue;
   if(Best<0||S.Regions[A].Reserves>S.Regions[Best].Reserves)Best=A;
  }
  if(Best<0)continue;
  const int Available=S.Regions[Best].Reserves-ReserveFloor(S.Regions[Best],60);
  const int Need=40-S.Regions[B].Reserves;
  const int Units=Available<Need?Available:Need;
  const int Transfer=Units<8?Units:8;
  S.Regions[Best].Reserves-=Transfer;
  S.Regions[B].Reserves+=Transfer;
 }
 return S;
}
constexpr FNetwork Resettle(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 const FNetwork Before=S;
 for(int B=0;B<TerritoryCount;++B){
  if(Before.Regions[B].Households!=0||S.Regions[B].Households!=0||
     S.Regions[B].Reserves<40||C.Danger[B]>=35||C.Strain[B]>=50)continue;
  int Best=-1;
  for(int A=0;A<TerritoryCount;++A){
   if(!OpenRoute(C,A,B)||C.Danger[A]>=35||C.Strain[A]>=50||
      Before.Regions[A].Households<5||S.Regions[A].Households<5||S.Regions[A].Reserves<ReserveFloor(S.Regions[A],60))continue;
   if(Best<0||S.Regions[A].Households>S.Regions[Best].Households)Best=A;
  }
  if(Best>=0){--S.Regions[Best].Households;++S.Regions[B].Households;S.Regions[B].Reserves-=5;}
 }
 return S;
}
// Unoccupied infrastructure deteriorates; supplies can still arrive via the network.
constexpr FCivicGrowth VacancyDecay(FCivicGrowth R,EWeather Weather,int Danger){
 if(!ValidCivicGrowth(R)||R.Households!=0||!ValidWeather(Weather)||Danger<0||Danger>100)return R;
 const bool Harsh=Severe(Weather)||Weather==EWeather::Ash;
 R.Development=CivicClamp(R.Development-(Harsh||Danger>=65?2:1));
 R.Reserves=CivicClamp(R.Reserves-(Harsh?2:1));
 return R;
}
// Read-only settlement health: stable values for UI, map and NPC consumers.
// Visual-only tier: abandoned lots retain foundations but lose occupied structures.
constexpr int ConstructionVisualState(int Development,int Households){
 const int Tier=CivicGrowthTier(Development);
 if(Tier<0||Households<0||Households>CivicHouseholdsMax)return -1;
 return Households==0?Tier+4:Tier;
}
constexpr bool ConstructionPieceVisible(int State,int Lot,int Piece){
 if(State<0||State>7||Lot<0||Lot>=CivicConstructionLots||Piece<0||Piece>=CivicPiecesPerLot)return false;
 return Lot<CivicLotCount(State%4)&&(State<4||Piece==0);
}
enum class ECivicHealth : unsigned char { Unknown, Vacant, Crisis, Strained, Stable, Flourishing };
constexpr ECivicHealth Health(FCivicGrowth R){
 if(!ValidCivicGrowth(R))return ECivicHealth::Unknown;
 if(R.Households==0)return ECivicHealth::Vacant;
 if(R.Reserves<15)return ECivicHealth::Crisis;
 if(R.Reserves<35||R.Households>CivicHouseholdCapacity(CivicGrowthTier(R.Development)))return ECivicHealth::Strained;
 if(R.Development>=85&&R.Reserves>=70)return ECivicHealth::Flourishing;
 return ECivicHealth::Stable;
}
// Civic shortages can request relief through the existing ambient encounter budget.
// Authored road cargo is an external supply inflow, separate from ledger-to-ledger transfers.
constexpr FCivicGrowth ReceiveRoadCargo(FCivicGrowth R,bool Relief){
 if(!ValidCivicGrowth(R))return R;
 R.Reserves=CivicClamp(R.Reserves+(Relief?8:4));
 return R;
}
constexpr bool CivicReliefNeeded(FCivicGrowth R,EWeather Weather,int Danger){
 return ValidCivicGrowth(R)&&R.Households>0&&R.Reserves<15&&ValidWeather(Weather)&&
  !Severe(Weather)&&Weather!=EWeather::Ash&&Danger>=0&&Danger<50;
}
constexpr EEvent CivicReliefEncounter(EEvent Planned,FCivicGrowth R,EWeather Weather,int Danger){
 return Planned==EEvent::Dispute&&CivicReliefNeeded(R,Weather,Danger)?EEvent::Merchant:Planned;
}
constexpr const char* HealthName(ECivicHealth H){
 switch(H){
 case ECivicHealth::Vacant:return "Abandoned";
 case ECivicHealth::Crisis:return "Critical shortage";
 case ECivicHealth::Strained:return "Struggling";
 case ECivicHealth::Stable:return "Stable";
 case ECivicHealth::Flourishing:return "Prosperous";
 default:return "Unknown";
 }
}
struct FSummary { int Households=0,Reserves=0,Occupied=0,Crisis=0,Prosperous=0; };
constexpr FSummary Summarize(const FNetwork& S){
 FSummary R{};
 for(int I=0;I<TerritoryCount;++I){
  const auto V=S.Regions[I];
  if(!ValidCivicGrowth(V))return {};
  R.Households+=V.Households;R.Reserves+=V.Reserves;
  if(V.Households>0)++R.Occupied;
  const auto H=Health(V);
  if(H==ECivicHealth::Crisis)++R.Crisis;
  if(H==ECivicHealth::Flourishing)++R.Prosperous;
 }
 return R;
}
constexpr FNetwork Step(FNetwork S,const FConditions& C){
 if(!Valid(S,C))return S;
 for(int I=0;I<TerritoryCount;++I){
  auto& R=S.Regions[I];
  R=R.Households==0?VacancyDecay(R,C.Weather[I],C.Danger[I]):StepCivicGrowth(R,C.Weather[I],C.Danger[I],C.Strain[I]);
 }
 for(int I=0;I<TerritoryCount;++I)S.Regions[I]=HouseholdEconomy(S.Regions[I],C.Weather[I],C.Danger[I],C.Strain[I]);
 S=Relief(S,C);
 S=Trade(S,C);
 S=CorridorRelief(S,C);
 for(int I=0;I<TerritoryCount;++I){
  auto& R=S.Regions[I];
  R=Reconstruct(R,C.Weather[I],C.Danger[I],C.Strain[I]);
  if(R.Households>0&&R.Households<CivicHouseholdCapacity(CivicGrowthTier(R.Development))&&R.Reserves>=70&&
     C.Danger[I]<35&&!Severe(C.Weather[I])&&C.Weather[I]!=EWeather::Ash){++R.Households;R.Reserves-=10;}
 }
 S=Migrate(S,C);
 S=PrepareResettlement(S,C);
 return Resettle(S,C);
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
constexpr FNetwork CatchUp(FNetwork S,long long Saved,long long Now){
 for(int I=0;I<TerritoryCount;++I)if(!ValidCivicGrowth(S.Regions[I]))return S;
 const int Steps=OfflineCivicSteps(Saved,Now);
 for(int H=0;H<Steps;++H){
  FConditions C{};
  for(int I=0;I<TerritoryCount;++I){const auto V=Conditions(I,Saved/3600+H+1);C.Weather[I]=V.Weather;C.Danger[I]=V.Danger;C.Strain[I]=V.Strain;}
  S=Step(S,C);
 }
 return S;
}
constexpr bool Symmetric(){for(int A=0;A<TerritoryCount;++A)for(int B=0;B<TerritoryCount;++B)if(Linked(A,B)!=Linked(B,A))return false;return true;}
static_assert(CampaignCount==6&&NorthFirst==6&&IslandId==15&&TerritoryCount>=16&&MoonfallNorth::ZoneCount>=9);
static_assert(Symmetric()&&Linked(0,IslandId)&&Linked(IslandId,NorthFirst));
static_assert(ValidRecordCount(1,6)&&ValidRecordCount(2,6)&&ValidRecordCount(3,16)&&!ValidRecordCount(3,6));
}
