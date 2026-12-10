#pragma once
// Lightweight six-region living-world policy. Pure engine-free C++17.
#include <cmath>
#include <limits>
#include <string_view>
namespace MoonfallLivingSimulation {
constexpr int RegionCount=6;
// Up to 80 weak resident references; select at most 20 nearby residents
// per world pulse, with rotating fairness when a settlement is crowded.
// Distant residents cost only lightweight eligibility checks, not movement.
constexpr int ResidentBudget=20;
constexpr int ResidentRegistryBudget=80;
constexpr int ResidentWindowCount(int registered) {
 return registered<=0?0:(registered<ResidentBudget?registered:ResidentBudget);
}
constexpr int ResidentWindowIndex(int cursor,int step,int registered) {
 return registered<=0 || cursor<0 || step<0 ? -1 : static_cast<int>((static_cast<long long>(cursor)+step)%registered);
}
// This engine-free selector evaluates at most 80 cheap eligibility predicates
// and executes at most 20 expensive resident routines. When <=20 are nearby
// they are all updated on every 4-second pulse, regardless of registry slot.
// With >20 nearby, continuation begins immediately after the last inspected
// resident, so a crowded settlement gets fair round-robin service.
template <typename IsNearby, typename UpdateResident>
int ProcessNearbyResidents(int cursor,int registered,
                           IsNearby isNearby,UpdateResident updateResident) {
 if(registered<=0)return 0;
 const int start=cursor<0?0:cursor%registered;
 int inspected=0;
 int processed=0;
 while(inspected<registered && processed<ResidentBudget) {
  const int index=ResidentWindowIndex(start,inspected,registered);
  ++inspected;
  if(!isNearby(index))continue;
  updateResident(index);
  ++processed;
 }
 return ResidentWindowIndex(start,inspected,registered);
}
constexpr float PulseSeconds=4.f;
// One 24-hour celestial day takes 7200 real gameplay seconds, starting at noon.
// Persistent phase drives regional and explicitly opted-in global lighting.
inline constexpr double CelestialDaySeconds=7200.0;
inline bool ValidCelestialSave(double Value){return Value==-1.0||(std::isfinite(Value)&&Value>=0.0&&Value<CelestialDaySeconds);}
inline double AdvanceCelestialClock(double Saved,double Anchor,double Now){
 const double Base=ValidCelestialSave(Saved)&&Saved>=0.0?Saved:0.0;
 if(!std::isfinite(Anchor)||!std::isfinite(Now)||Anchor<0.0||Now<Anchor)return Base;
 return std::fmod(Base+std::fmod(Now-Anchor,CelestialDaySeconds),CelestialDaySeconds);
}
constexpr bool ValidCelestialWait(int Hours){return Hours>=1&&Hours<=24;}
inline double WaitCelestialClock(double Current,int Hours){
 if(!ValidCelestialWait(Hours)||!ValidCelestialSave(Current)||Current<0.0)return Current;
 return std::fmod(Current+Hours*300.0,CelestialDaySeconds);
}
inline int CelestialMinute(double Seconds) {
 if(!std::isfinite(Seconds)||Seconds<0.0)return 720;
 return (720+static_cast<int>(std::fmod(Seconds,CelestialDaySeconds)/5.0))%1440;
}
constexpr int CelestialLightBucket(int Minute){return Minute>=0&&Minute<1440?Minute/10:72;}
constexpr float GlobalCelestialLightScale(int Bucket){
 if(Bucket<0||Bucket>=144)return 1.f;
 const int FromNoon=Bucket>=72?Bucket-72:72-Bucket;
 const float Day=1.f-static_cast<float>(FromNoon)/72.f;
 return 0.30f+0.70f*Day*Day*(3.f-2.f*Day);
}
constexpr int CelestialHour(int Minute){return Minute>=0&&Minute<1440?Minute/60:12;}
constexpr float RegionalCelestialLightScale(int Hour){
 if(Hour<0||Hour>=24)return 1.f;
 const int FromNoon=Hour>=12?Hour-12:12-Hour;
 return 1.f-0.025f*FromNoon;
}
enum class EWeather { Clear, Fog, Rain, Storm, Snow, Ash };
enum class EEvent { Merchant, Patrol, Rescue, Dispute, Monster };
enum class EActivity { Work, Patrol, Travel, Rest, Shelter };
enum class ERole { Citizen, Guard, Merchant, Scout, Scholar, Tinker, Elder };
// Short lived, per-resident danger memory drives behaviour as well as dialogue.
// It never creates save fields, enemy targets or independent NPC ticking.
enum class EAlertReaction { Normal, HoldPost, SeekShelter };
inline EAlertReaction ReactionFor(ERole role,float secondsSinceDanger) {
 if(!std::isfinite(secondsSinceDanger) ||
     secondsSinceDanger<0.f || secondsSinceDanger>=85.f)
  return EAlertReaction::Normal;
 return role==ERole::Guard?EAlertReaction::HoldPost:EAlertReaction::SeekShelter;
}
// Hearing nearby combat is local to the same floor. This is a danger
// observation, not a line-of-sight claim or proof of a particular crime.
inline bool LocalCombatAwareness(double distanceSquared,double height){
 return std::isfinite(distanceSquared)&&distanceSquared>=0.0&&distanceSquared<700.0*700.0
     &&std::isfinite(height)&&std::abs(height)<=150.0;
}
// Nearby civilians must still retreat during danger or severe weather,
// and guards should return to their posts. A conversation always pins the
// focused resident in place so mouse/gamepad dialogue is not interrupted.
constexpr bool PauseResidentMotion(bool inConversation,bool nearHero,
                                   bool sheltering,bool holdingPost) {
 return inConversation || (nearHero && !sheltering && !holdingPost);
}
inline int Phase(float time, float duration) {
 if(!std::isfinite(time)||time<0.f||!std::isfinite(duration)||duration<=0.f)return 0;
 return static_cast<int>(std::fmin(time/duration,10000000.f));
}
constexpr int RegionFromWorldX(float x) {
 if(!(x>=-20250.f&&x<20250.f))return -1;
 // Compare directly: adding the world offset in float can round a valid
 // coordinate across a province boundary or into nonexistent region six.
 return x<-13500.f?0:x<-6750.f?1:x<0.f?2:x<6750.f?3:x<13500.f?4:5;
}
// Road encounters should appear ahead of actual east/west travel, not
// permanently on the east. A candidate may never cross a province boundary:
// switch sides near the edge rather than silently skipping the event.
// Returning zero rejects invalid coordinates or movement, with no actor scan.
inline float RoadEncounterOffset(float worldX,float travelVelocityX) {
 if(!std::isfinite(worldX)||!std::isfinite(travelVelocityX))return 0.f;
 const int region=RegionFromWorldX(worldX);
 if(region<0)return 0.f;
 const float preferred=travelVelocityX<-25.f?-600.f:600.f;
 if(RegionFromWorldX(worldX+preferred)==region)return preferred;
 if(RegionFromWorldX(worldX-preferred)==region)return -preferred;
 return 0.f;
}
// Residual Moonfall fragments cause one six-minute regional surge every
// twelve weather phases. Only one region is affected; no new actors or saves.
// This is a session weather cycle, not a persistent or offline event calendar.
constexpr int LunarSurgeCycle=72;
constexpr int LunarSurgeRegion(int phase) {
 if(phase<0)return -1;
 const int Step=phase%LunarSurgeCycle;
 return Step%12==11?Step/12:-1;
}
constexpr bool LunarSurgeActive(int region,int phase){
 return region>=0&&region<RegionCount&&LunarSurgeRegion(phase)==region;
}
// Residual corruption remains for one weather phase after a surge.
constexpr bool LunarAftershock(int Region,int Phase){
 return Phase>0&&LunarSurgeActive(Region,Phase-1);
}
constexpr EWeather WeatherFor(int region,int phase) {
 if(region<0||region>=6||phase<0)return EWeather::Clear;
 if(LunarSurgeActive(region,phase))return EWeather::Storm;
 const int cycle=(phase%6+region*3)%6;
 if(region==4)return cycle<3?EWeather::Snow:(cycle==3?EWeather::Storm:EWeather::Fog);
 if(region==0||region==5)return cycle<2?EWeather::Ash:
   (cycle<4?EWeather::Clear:EWeather::Storm);
 if(region==1)return cycle<3?EWeather::Fog:(cycle<5?EWeather::Rain:EWeather::Clear);
 if(region==2)return cycle<2?EWeather::Fog:(cycle<4?EWeather::Rain:EWeather::Clear);
 return cycle<2?EWeather::Rain:(cycle<4?EWeather::Storm:EWeather::Clear);
}
constexpr const char* WeatherName(EWeather w) {
 switch(w) {
 case EWeather::Clear:return "CLEAR";
 case EWeather::Fog:return "FOG";
 case EWeather::Rain:return "RAIN";
 case EWeather::Storm:return "STORM";
 case EWeather::Snow:return "SNOW";
 case EWeather::Ash:return "ASHFALL";
 }return "CLEAR";
}
constexpr bool Severe(EWeather w){return w==EWeather::Storm||w==EWeather::Snow;}
// Session-local abstract civic development. No spawned population, player
// rewards, quest completion or territory ownership changes are implied.
constexpr float CivicGrowthPeriod=60.f;
constexpr int CivicHouseholdsMax=24;
struct FCivicGrowth { int Development=20; int Reserves=50; int Households=4; };
constexpr int CivicClamp(int Value){return Value<0?0:Value>100?100:Value;}
constexpr bool ValidCivicGrowth(FCivicGrowth S){
 return S.Development>=0&&S.Development<=100&&S.Reserves>=0&&S.Reserves<=100
     &&S.Households>=0&&S.Households<=CivicHouseholdsMax;
}
constexpr FCivicGrowth StepCivicGrowth(FCivicGrowth S,EWeather Weather,int Danger,int TradeStrain){
 if(!ValidCivicGrowth(S)||Danger<0||Danger>100||TradeStrain<0||TradeStrain>100||
    static_cast<int>(Weather)<0||static_cast<int>(Weather)>static_cast<int>(EWeather::Ash))return S;
 const bool Harsh=Severe(Weather)||Weather==EWeather::Ash;
 const int Income=Harsh?1:Weather==EWeather::Clear?6:4;
 const int Expense=2+TradeStrain/25+(Danger>=65?4:Danger>=50?2:0);
 S.Reserves=CivicClamp(S.Reserves+Income-Expense);
 if(Danger>=65||S.Reserves<15)S.Development=CivicClamp(S.Development-2);
 else if(!Harsh&&Danger<50&&S.Reserves>=35){
  const int Planned=S.Reserves>=70?4:2;
  const int Build=100-S.Development<Planned?100-S.Development:Planned;
  S.Development+=Build;
  S.Reserves=CivicClamp(S.Reserves-Build);
 }
 return S;
}
// Adjacent settlements exchange surplus using a single immutable snapshot
// and bounded donor/recipient budgets. No player wallet or treaty changes.
struct FCivicNetwork { FCivicGrowth Regions[RegionCount]{}; };
// Permanent statistical house IDs. Zero means unassigned; 1..6 is region+1.
constexpr int CivicFamilyLimit=RegionCount*CivicHouseholdsMax;
// Two persistent offspring slots per statistical household. Zero is empty;
// a positive value is simulated age in civic steps, not real-world years.
constexpr int CivicAdultAge=180;
constexpr int CivicChildSlots=2;
constexpr int CivicAgeStride=CivicAdultAge+1;
struct FCivicFamilies {
 int Home[CivicFamilyLimit]{};
 int Age[CivicFamilyLimit][CivicChildSlots]{};
 // Zero is a founding house; positive links encode parent house and adult offspring slot.
 int Lineage[CivicFamilyLimit]{};
 // Portable productive property, not land deeds or player inventory.
 int Property[CivicFamilyLimit]{};
};
constexpr int CivicPropertyMax=100;
constexpr int CivicBusinessThreshold=20;
constexpr int CivicBusinessKind(int Id){return Id>=0&&Id<CivicFamilyLimit?Id%6:-1;}
constexpr const char* CivicBusinessName(int Kind){
 return Kind==0?"FARMING":Kind==1?"SMITHING":Kind==2?"WEAVING":Kind==3?"TRADING":Kind==4?"HERBALISM":Kind==5?"CARPENTRY":"UNKNOWN";
}
constexpr int CivicPropertyGrant(int ParentProperty){
 return ParentProperty>=20?(ParentProperty/4>10?10:ParentProperty/4):0;
}
constexpr bool ValidCivicProperty(int Property){return Property>=0&&Property<=CivicPropertyMax;}
constexpr int CivicParentLink(int Parent,int Slot){
 return Parent>=0&&Parent<CivicFamilyLimit&&Slot>=0&&Slot<CivicChildSlots?1+Parent*CivicChildSlots+Slot:0;
}
constexpr int CivicParentHouse(int Link){return Link>0&&Link<=CivicFamilyLimit*CivicChildSlots?(Link-1)/CivicChildSlots:-1;}
constexpr int CivicParentSlot(int Link){return Link>0&&Link<=CivicFamilyLimit*CivicChildSlots?(Link-1)%CivicChildSlots:-1;}
constexpr int CivicLineageRoot(const FCivicFamilies& Families,int Id){
 if(Id<0||Id>=CivicFamilyLimit||Families.Home[Id]<=0)return -1;
 for(int Depth=0;Depth<CivicFamilyLimit;++Depth){
  const int Link=Families.Lineage[Id];if(Link==0)return Id;
  const int Parent=CivicParentHouse(Link);
  if(Parent<0||Parent>=Id||Families.Home[Parent]<=0)return -1;
  Id=Parent;
 }
 return -1;
}
constexpr int CivicGeneration(const FCivicFamilies& Families,int Id){
 if(Id<0||Id>=CivicFamilyLimit||Families.Home[Id]<=0)return -1;
 int Generation=1;
 for(int Depth=0;Depth<CivicFamilyLimit;++Depth){
  const int Link=Families.Lineage[Id];if(Link==0)return Generation;
  const int Parent=CivicParentHouse(Link);
  if(Parent<0||Parent>=Id||Families.Home[Parent]<=0)return -1;
  Id=Parent;++Generation;
 }
 return -1;
}
constexpr int CivicDescendantHouse(const FCivicFamilies& Families,int Parent,int Slot){
 const int Link=CivicParentLink(Parent,Slot);if(!Link)return -1;
 for(int Id=Parent+1;Id<CivicFamilyLimit;++Id)if(Families.Home[Id]>0&&Families.Lineage[Id]==Link)return Id;
 return -1;
}
constexpr const char* CivicLifeStage(int Age){
 return Age<=0||Age>CivicAdultAge?"EMPTY":Age<12?"BABY":Age<36?"TODDLER":Age<96?"CHILD":Age<CivicAdultAge?"TEEN":"ADULT";
}
constexpr bool ValidCivicChildRecord(int Record){return Record>=0&&Record<CivicAgeStride*CivicAgeStride;}
constexpr int PackCivicChildren(const FCivicFamilies& F,int Id){
 if(Id<0||Id>=CivicFamilyLimit)return -1;
 return F.Age[Id][0]+CivicAgeStride*F.Age[Id][1];
}
constexpr bool RestoreCivicChildren(FCivicFamilies& F,int Id,int Record){
 if(Id<0||Id>=CivicFamilyLimit||!ValidCivicChildRecord(Record))return false;
 F.Age[Id][0]=Record%CivicAgeStride;F.Age[Id][1]=Record/CivicAgeStride;
 return true;
}
constexpr bool ValidCivicFamilies(const FCivicNetwork& State,const FCivicFamilies& Families){
 int Counts[RegionCount]{};
 bool Linked[CivicFamilyLimit][CivicChildSlots]{};
 for(int Id=0;Id<CivicFamilyLimit;++Id){
  const int Home=Families.Home[Id];
  if(Home<0||Home>RegionCount||!ValidCivicProperty(Families.Property[Id])||(!Home&&Families.Property[Id]))return false;
  if(Home>0)++Counts[Home-1];
  for(int Age:Families.Age[Id])if(Age<0||Age>CivicAdultAge||(!Home&&Age))return false;
  if(!Families.Age[Id][0]&&Families.Age[Id][1])return false;
  if(Families.Age[Id][1]>Families.Age[Id][0])return false;
  const int Link=Families.Lineage[Id];
  if(Link!=0){
   const int Parent=CivicParentHouse(Link),Slot=CivicParentSlot(Link);
   // Strictly older IDs prevent cycles. Each grown offspring can found only one house.
   if(!Home||Parent<0||Parent>=Id||Slot<0||!Families.Home[Parent]||
      Families.Age[Parent][Slot]!=CivicAdultAge||Linked[Parent][Slot])return false;
   Linked[Parent][Slot]=true;
  }
 }
 for(int Z=0;Z<RegionCount;++Z)
  if(!ValidCivicGrowth(State.Regions[Z])||Counts[Z]!=State.Regions[Z].Households)return false;
 return true;
}
constexpr FCivicFamilies SeedCivicFamilies(const FCivicNetwork& State){
 FCivicFamilies Result{};int Next=0;
 for(int Z=0;Z<RegionCount;++Z){
  if(!ValidCivicGrowth(State.Regions[Z]))return {};
  for(int H=0;H<State.Regions[Z].Households;++H)Result.Home[Next++]=Z+1;
 }
 return Result;
}
constexpr int FreeCivicFamily(const FCivicFamilies& Families){
 for(int I=0;I<CivicFamilyLimit;++I)if(Families.Home[I]==0)return I;
 return -1;
}
constexpr int MigratingCivicFamily(const FCivicFamilies& Before,const FCivicFamilies& Current,int Source){
 for(int I=CivicFamilyLimit-1;I>=0;--I)
  if(Before.Home[I]==Source+1&&Current.Home[I]==Source+1)return I;
 return -1;
}
// Safe, developed corridors support stronger relief shipments without
// creating resources. Risky corridors keep the original modest transfer.
constexpr int CivicCorridorCapacity(int DangerA,int DangerB,int DevelopmentA,int DevelopmentB){
 if(DangerA<0||DangerB<0||DangerA>=65||DangerB>=65||
    DevelopmentA<0||DevelopmentA>100||DevelopmentB<0||DevelopmentB>100)return 0;
 return DangerA<25&&DangerB<25&&DevelopmentA>=60&&DevelopmentB>=35?8:5;
}
static_assert(CivicCorridorCapacity(10,10,60,35)==8);
static_assert(CivicCorridorCapacity(25,10,60,35)==5);
static_assert(CivicCorridorCapacity(10,10,59,35)==5);
static_assert(CivicCorridorCapacity(65,10,100,100)==0);
constexpr FCivicNetwork ExchangeCivicReserves(FCivicNetwork State,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount]){
 for(int Z=0;Z<RegionCount;++Z)if(!ValidCivicGrowth(State.Regions[Z])||Danger[Z]<0||Danger[Z]>100||
     static_cast<int>(Weather[Z])<0||static_cast<int>(Weather[Z])>static_cast<int>(EWeather::Ash))return State;
 const FCivicNetwork Before=State;
 for(int Z=0;Z<RegionCount-1;++Z){
  if(Danger[Z]>=65||Danger[Z+1]>=65||Severe(Weather[Z])||Severe(Weather[Z+1])||Weather[Z]==EWeather::Ash||Weather[Z+1]==EWeather::Ash)continue;
  const int A=Before.Regions[Z].Reserves,B=Before.Regions[Z+1].Reserves;
  const int Donor=A>=65&&B<=35?Z:B>=65&&A<=35?Z+1:-1;
  if(Donor<0)continue;
  const int Recipient=Donor==Z?Z+1:Z;
  const int Available=State.Regions[Donor].Reserves-60;
  const int Need=40-State.Regions[Recipient].Reserves;
  const int Units=Available<Need?Available:Need;
  const int Capacity=CivicCorridorCapacity(Danger[Donor],Danger[Recipient],
      Before.Regions[Donor].Development,Before.Regions[Recipient].Development);
  const int Transfer=Units<0?0:Units>Capacity?Capacity:Units;
  State.Regions[Donor].Reserves-=Transfer;
  State.Regions[Recipient].Reserves+=Transfer;
 }
 return State;
}
constexpr int CivicGrowthTier(int Development);
constexpr int CivicHouseholdCapacity(int Tier);
// Destination scoring accounts for current housing headroom, reserve pressure
// and safety. No new persistent state; ties retain deterministic road order.
constexpr int CivicMigrationScore(int Reserves,int Development,int Danger,int Households,int Capacity){
 if(Reserves<35||Reserves>100||Development<0||Development>100||
    Danger<0||Danger>=50||Households<0||Capacity>24||Capacity<=Households)return -1;
 return Reserves+Development-2*Danger+3*(Capacity-Households);
}
static_assert(CivicMigrationScore(60,60,10,5,12)>CivicMigrationScore(60,60,20,5,12));
static_assert(CivicMigrationScore(60,60,10,5,12)>CivicMigrationScore(60,60,10,11,12));
static_assert(CivicMigrationScore(60,60,10,12,12)==-1);
static_assert(CivicMigrationScore(34,60,10,5,12)==-1);
// Aggregate migration preserves persistent family identities.
// Snapshot destinations and sources; each source can send at most one household.
constexpr FCivicNetwork MigrateCivicHouseholds(FCivicNetwork State,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount],FCivicFamilies* Families=nullptr){
 if(Families&&!ValidCivicFamilies(State,*Families))return State;
 const FCivicFamilies BeforeFamilies=Families?*Families:FCivicFamilies{};
 for(int Z=0;Z<RegionCount;++Z)if(!ValidCivicGrowth(State.Regions[Z])||Danger[Z]<0||Danger[Z]>100||
     static_cast<int>(Weather[Z])<0||static_cast<int>(Weather[Z])>static_cast<int>(EWeather::Ash))return State;
 const FCivicNetwork Before=State;
 for(int Z=0;Z<RegionCount;++Z){
  const auto Source=Before.Regions[Z];
  const int Capacity=CivicHouseholdCapacity(CivicGrowthTier(Source.Development));
  if(Source.Households<=1||Severe(Weather[Z])||Weather[Z]==EWeather::Ash||
     !(Danger[Z]>=65||Source.Reserves<20||Source.Households>Capacity))continue;
  int Best=-1,BestScore=-1;
  for(int N=Z-1;N<=Z+1;N+=2){
   if(N<0||N>=RegionCount||Danger[N]>=50||Severe(Weather[N])||Weather[N]==EWeather::Ash)continue;
   const auto Dest=Before.Regions[N];
   const int DestCapacity=CivicHouseholdCapacity(CivicGrowthTier(Dest.Development));
   if(Dest.Reserves<35||State.Regions[N].Households>=DestCapacity||Dest.Households>=DestCapacity)continue;
   const int Score=CivicMigrationScore(Dest.Reserves,Dest.Development,Danger[N],State.Regions[N].Households,DestCapacity);
   if(Score>BestScore){Best=N;BestScore=Score;}
  }
  if(Best>=0&&State.Regions[Z].Households>1){
   if(Families){
    const int Id=MigratingCivicFamily(BeforeFamilies,*Families,Z);
    if(Id<0)continue;
    Families->Home[Id]=Best+1;
   }
   --State.Regions[Z].Households;++State.Regions[Best].Households;
  }
 }
 return State;
}
// Births are abstract family events, never spawned actors or romantic rewards.
// One birth per region per step, with a resource charge and 12-step spacing.
constexpr void AdvanceCivicChildren(FCivicNetwork& State,FCivicFamilies& Families,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount]){
 for(int Id=0;Id<CivicFamilyLimit;++Id)if(Families.Home[Id]>0)
  for(int& Age:Families.Age[Id])if(Age>0&&Age<CivicAdultAge)++Age;
 for(int Z=0;Z<RegionCount;++Z){
  auto& S=State.Regions[Z];
  if(Danger[Z]>40||Severe(Weather[Z])||Weather[Z]==EWeather::Ash||
     S.Reserves<80||S.Households>CivicHouseholdCapacity(CivicGrowthTier(S.Development)))continue;
  for(int Id=0;Id<CivicFamilyLimit;++Id){
   if(Families.Home[Id]!=Z+1||Families.Age[Id][1]!=0)continue;
   if(Families.Age[Id][0]==0)Families.Age[Id][0]=1;
   else if(Families.Age[Id][0]>=12)Families.Age[Id][1]=1;
   else continue;
   S.Reserves-=8;break;
  }
 }
}
// Mature offspring may establish their own household, preserving the original
// family tree record. The new home is a branch of the same surname, not a clone.
constexpr bool EstablishCivicDescendant(FCivicGrowth& S,FCivicFamilies& Families,int Region,int Danger,EWeather Weather){
 if(Region<0||Region>=RegionCount||Danger<0||Danger>40||Severe(Weather)||Weather==EWeather::Ash||
    S.Reserves<70||S.Households>=CivicHouseholdCapacity(CivicGrowthTier(S.Development)))return false;
 for(int Parent=0;Parent<CivicFamilyLimit;++Parent){
  if(Families.Home[Parent]!=Region+1)continue;
  for(int Slot=0;Slot<CivicChildSlots;++Slot){
   if(Families.Age[Parent][Slot]!=CivicAdultAge||CivicDescendantHouse(Families,Parent,Slot)>=0)continue;
   for(int Id=Parent+1;Id<CivicFamilyLimit;++Id){
    if(Families.Home[Id]!=0)continue;
    Families.Home[Id]=Region+1;Families.Lineage[Id]=CivicParentLink(Parent,Slot);
    const int Grant=CivicPropertyGrant(Families.Property[Parent]);
    Families.Property[Parent]-=Grant;Families.Property[Id]=Grant;
    ++S.Households;S.Reserves-=10;return true;
   }
  }
 }
 return false;
}
// Workshops preserve their capital during temporary closures. In calm regions
// diversified mature workshops can support additional production, while
// moderate danger reduces surplus before it reaches the communal ledger.
constexpr int CivicWorkshopSurplus(int Output,int Danger){
 if(Output<=0||Danger<0||Danger>=65)return 0;
 const int Cap=Danger>=45?2:6;
 return Output<Cap?Output:Cap;
}
constexpr int CivicWorkshopInvestment(int Property,int Reserves,int Danger){
 if(!ValidCivicProperty(Property)||Property>=CivicPropertyMax||Reserves<=60||Reserves>100||Danger<0||Danger>=45)return 0;
 const int Budget=Reserves>=85&&Danger<25?4:2;
 const int Affordable=Reserves-60<Budget?Reserves-60:Budget;
 return Property>CivicPropertyMax-Affordable?CivicPropertyMax-Property:Affordable;
}
static_assert(CivicWorkshopSurplus(12,20)==6&&CivicWorkshopSurplus(12,50)==2);
static_assert(CivicWorkshopSurplus(12,65)==0&&CivicWorkshopSurplus(-1,0)==0);
static_assert(CivicWorkshopInvestment(98,90,10)==2);
static_assert(CivicWorkshopInvestment(20,85,24)==4&&CivicWorkshopInvestment(20,85,25)==2);
static_assert(CivicWorkshopInvestment(20,59,0)==0&&CivicWorkshopInvestment(20,90,45)==0);
static_assert(CivicWorkshopInvestment(20,60,0)==0&&CivicWorkshopInvestment(20,61,0)==1);
static_assert(CivicWorkshopInvestment(20,101,0)==0);
// Existing mature workshops contribute to communal reserves. Investment
// is a real reserve expense, bounded to one house per region per step.
constexpr void AdvanceCivicLivelihoods(FCivicNetwork& State,FCivicFamilies& Families,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount]){
 if(!ValidCivicFamilies(State,Families))return;
 for(int Z=0;Z<RegionCount;++Z)if(Danger[Z]<0||Danger[Z]>100||
    static_cast<int>(Weather[Z])<0||static_cast<int>(Weather[Z])>static_cast<int>(EWeather::Ash))return;
 for(int Z=0;Z<RegionCount;++Z){
  auto& S=State.Regions[Z];
  if(Danger[Z]>=65||Severe(Weather[Z])||Weather[Z]==EWeather::Ash)continue;
  int Output=0,Invest=-1;
  for(int Id=0;Id<CivicFamilyLimit;++Id){
   if(Families.Home[Id]!=Z+1)continue;
   const int Property=Families.Property[Id];
   if(Property>=CivicBusinessThreshold)Output+=Property>=60?2:1;
   if(Property<CivicPropertyMax&&(Invest<0||Property<Families.Property[Invest]))Invest=Id;
  }
  S.Reserves=CivicClamp(S.Reserves+CivicWorkshopSurplus(Output,Danger[Z]));
  if(Danger[Z]<45&&S.Reserves>=60&&Invest>=0){
   const int Amount=CivicWorkshopInvestment(Families.Property[Invest],S.Reserves,Danger[Z]);
   Families.Property[Invest]+=Amount;S.Reserves-=Amount;
  }
 }
}
constexpr FCivicNetwork StepCivicNetwork(FCivicNetwork State,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount],const int (&Strain)[RegionCount],FCivicFamilies* Families=nullptr){
 if(Families&&!ValidCivicFamilies(State,*Families))return State;
 for(int Z=0;Z<RegionCount;++Z){
  if(!ValidCivicGrowth(State.Regions[Z])||Danger[Z]<0||Danger[Z]>100||Strain[Z]<0||Strain[Z]>100||
      static_cast<int>(Weather[Z])<0||static_cast<int>(Weather[Z])>static_cast<int>(EWeather::Ash))return State;
 }
 for(int Z=0;Z<RegionCount;++Z)State.Regions[Z]=StepCivicGrowth(State.Regions[Z],Weather[Z],Danger[Z],Strain[Z]);
 State=ExchangeCivicReserves(State,Danger,Weather);
 // New households represent aggregate settlement formation, not instant births.
 for(int Z=0;Z<RegionCount;++Z){
  auto& S=State.Regions[Z];
  const int Capacity=CivicHouseholdCapacity(CivicGrowthTier(S.Development));
  // Prefer a grown local descendant before an unrelated new household.
  if(Families&&EstablishCivicDescendant(S,*Families,Z,Danger[Z],Weather[Z]))continue;
  if(S.Households<Capacity&&S.Reserves>=70&&Danger[Z]<35&&!Severe(Weather[Z])&&Weather[Z]!=EWeather::Ash){
   if(Families){
    const int Id=FreeCivicFamily(*Families);if(Id<0)continue;
    Families->Home[Id]=Z+1;
   }
   ++S.Households;S.Reserves-=10;
  }
 }
 State=MigrateCivicHouseholds(State,Danger,Weather,Families);
 if(Families){
  AdvanceCivicChildren(State,*Families,Danger,Weather);
  AdvanceCivicLivelihoods(State,*Families,Danger,Weather);
 }
 return State;
}
constexpr int CivicGrowthTier(int Development){
 return Development<0||Development>100?-1:Development<35?0:Development<60?1:Development<85?2:3;
}
constexpr const char* CivicGrowthLabel(int Tier){
 return Tier==0?"ESTABLISHED":Tier==1?"EXPANDING":Tier==2?"DEVELOPED":Tier==3?"PROSPEROUS":"UNKNOWN";
}
constexpr float CivicGrowthVisualScale(int Tier){return Tier==1?1.08f:Tier==2?1.16f:Tier==3?1.24f:1.f;}
// Planning estimates, not actual NPC headcounts. Each tier adds one lot.
constexpr int CivicConstructionLots=3;
constexpr int CivicPiecesPerLot=3;
constexpr int CivicLotCount(int Tier){return Tier>=0&&Tier<=3?Tier:0;}
// Fixed-size visual market plan. Preserve business identity by house ID;
// highest investment wins, with stable ID tie-breaking. No economy mutation.
struct FCivicMarketPlan {int Owner[CivicConstructionLots]={-1,-1,-1};};
constexpr FCivicMarketPlan CivicMarketPlan(const FCivicFamilies& Families,int Region,int Tier){
 FCivicMarketPlan Plan{};
 if(Region<0||Region>=RegionCount)return Plan;
 for(int Lot=0;Lot<CivicLotCount(Tier);++Lot){
  int Best=-1;
  for(int Id=0;Id<CivicFamilyLimit;++Id){
   if(Families.Home[Id]!=Region+1||!ValidCivicProperty(Families.Property[Id])||Families.Property[Id]<CivicBusinessThreshold)continue;
   bool Used=false;for(int Prior=0;Prior<Lot;++Prior)if(Plan.Owner[Prior]==Id)Used=true;
   if(Used)continue;
   if(Best<0||Families.Property[Id]>Families.Property[Best])Best=Id;
  }
  Plan.Owner[Lot]=Best;
 }
 return Plan;
}
// Presentation tiers change only at investment milestones.
constexpr int CivicBusinessVisualTier(int Value){
 return !ValidCivicProperty(Value)||Value<CivicBusinessThreshold?0:Value<60?1:2;
}
constexpr int CivicMarketVisualKey(int Owner,int Property){
 return Owner>=0&&Owner<CivicFamilyLimit&&CivicBusinessVisualTier(Property)>0?1+Owner*2+CivicBusinessVisualTier(Property)-1:0;
}
// Only existing permanent contract residents may act as market brokers.
// Keep their stable IDs for buyback, quests and saved relationships.
constexpr std::string_view CivicBrokerIds[RegionCount]={
 "waystation_ashen_artisan","waystation_moonveil_scholar","waystation_hollows_tinker",
 "waystation_foundry_tinker","waystation_frost_scholar","waystation_eclipse_elder"
};
constexpr int CivicBrokerRegion(std::string_view Id){
 for(int Z=0;Z<RegionCount;++Z)if(Id==CivicBrokerIds[Z])return Z;
 return -1;
}
constexpr bool CivicBrokerOpen(int Region,int Tier,int FirstOwner){
 return Region>=0&&Region<RegionCount&&CivicLotCount(Tier)>0&&FirstOwner>=0&&FirstOwner<CivicFamilyLimit;
}
constexpr int CivicMarketVisualOwner(int Key){return Key>0&&Key<=CivicFamilyLimit*2?(Key-1)/2:-1;}
constexpr int CivicMarketVisualTier(int Key){return Key>0&&Key<=CivicFamilyLimit*2?1+(Key-1)%2:0;}
static_assert(CivicMarketVisualKey(143,100)==288&&CivicMarketVisualOwner(288)==143);
static_assert(CivicMarketVisualTier(1)==1&&CivicMarketVisualTier(2)==2);

constexpr int CivicHouseholdCapacity(int Tier){return Tier>=0&&Tier<=3?4+Tier*4:0;}
constexpr int CivicPieceIndex(int Region,int Lot,int Piece){
 return Region>=0&&Region<RegionCount&&Lot>=0&&Lot<CivicConstructionLots&&Piece>=0&&Piece<CivicPiecesPerLot?
 (Region*CivicConstructionLots+Lot)*CivicPiecesPerLot+Piece:-1;
}
static_assert(CivicPieceIndex(5,2,2)==53&&CivicPieceIndex(6,0,0)==-1);
static_assert(CivicHouseholdCapacity(3)==16&&CivicLotCount(0)==0);
constexpr bool ShouldAdvanceCivicGrowth(int Previous,int Current){return Previous>=0&&Current>Previous;}
// Versioned six-entry save ledger. Each entry contains both bounded values.
constexpr int PackCivicGrowth(FCivicGrowth S){return ValidCivicGrowth(S)?S.Development*101+S.Reserves:-1;}
constexpr bool ValidCivicRecord(int Record){return Record>=0&&Record<=10200;}
constexpr FCivicGrowth UnpackCivicGrowth(int Record){
 return ValidCivicRecord(Record)?FCivicGrowth{Record/101,Record%101}:FCivicGrowth{};
}
// V2 extends the existing tagged record; V1 restores four initial households.
constexpr int CivicRecordStride=10201;
constexpr bool ValidCivicRecordVersion(int Record,int Version){
 return Version==1?ValidCivicRecord(Record):(Version==2||Version==3||Version==4||Version==5||Version==6)&&Record>=0&&Record<CivicRecordStride*(CivicHouseholdsMax+1);
}
constexpr int PackCivicGrowthV2(FCivicGrowth S){
 return ValidCivicGrowth(S)?PackCivicGrowth(S)+S.Households*CivicRecordStride:-1;
}
constexpr FCivicGrowth UnpackCivicGrowthVersion(int Record,int Version){
 if(!ValidCivicRecordVersion(Record,Version))return FCivicGrowth{};
 if(Version==1)return UnpackCivicGrowth(Record);
 auto S=UnpackCivicGrowth(Record%CivicRecordStride);S.Households=Record/CivicRecordStride;return S;
}
static_assert(UnpackCivicGrowthVersion(10200,1).Households==4);
static_assert(UnpackCivicGrowthVersion(PackCivicGrowthV2({100,100,24}),2).Households==24);
constexpr long long CivicMaxUtc=253402300799LL;
constexpr bool ValidCivicUtc(long long Utc){return Utc>0&&Utc<=CivicMaxUtc;}
// One simulated step per full offline hour, maximum 24 steps per load.
// Backward clocks and sub-hour gaps do not generate extra progress.
constexpr int OfflineCivicSteps(long long Saved,long long Now){
 if(!ValidCivicUtc(Saved)||!ValidCivicUtc(Now)||Now<=Saved)return 0;
 const auto Hours=(Now-Saved)/3600;
 return Hours>24?24:static_cast<int>(Hours);
}
constexpr FCivicGrowth CatchUpCivicGrowth(FCivicGrowth S,int Region,long long Saved,long long Now){
 if(!ValidCivicGrowth(S)||Region<0||Region>=RegionCount)return S;
 const int Steps=OfflineCivicSteps(Saved,Now);
 // Conservative background assumptions: no simulated combat or quest
 // victories, fixed trade strain and deterministic regional weather.
 for(int I=0;I<Steps;++I){
  const int Phase=static_cast<int>((Saved/3600+I+1)%6);
  S=StepCivicGrowth(S,WeatherFor(Region,Phase),40,25);
 }
 return S;
}
constexpr FCivicNetwork CatchUpCivicGrowthNetwork(FCivicNetwork State,long long Saved,long long Now,FCivicFamilies* Families=nullptr){
 const int Steps=OfflineCivicSteps(Saved,Now);
 for(int I=0;I<Steps;++I){
  int Danger[RegionCount]{},Strain[RegionCount]{};
  EWeather Weather[RegionCount]{};
  for(int Z=0;Z<RegionCount;++Z){
   Danger[Z]=40;Strain[Z]=25;
   Weather[Z]=WeatherFor(Z,static_cast<int>((Saved/3600+I+1)%6));
  }
  State=StepCivicNetwork(State,Danger,Weather,Strain,Families);
 }
 return State;
}
static_assert(PackCivicGrowth({100,100})==10200&&UnpackCivicGrowth(10200).Reserves==100);
static_assert(OfflineCivicSteps(3600,7199)==0&&OfflineCivicSteps(3600,7200)==1);
static_assert(OfflineCivicSteps(3600,360000)==24&&OfflineCivicSteps(7200,3600)==0);
static_assert(StepCivicGrowth({20,50},EWeather::Clear,40,0).Development==22);
static_assert(StepCivicGrowth({20,50},EWeather::Storm,80,0).Development==18);
static_assert(CivicGrowthTier(34)==0&&CivicGrowthTier(35)==1&&CivicGrowthTier(85)==3);
static_assert(!ShouldAdvanceCivicGrowth(-1,5)&&ShouldAdvanceCivicGrowth(5,6));

// A nocturnal road hunter uses the existing monster slot, never an extra
// spawn. Civilian events, weather rescues and liberated regions stay intact.
struct FRoadMonsterProfile {float Health=35.f;float Damage=4.f;bool Nocturnal=false;};
constexpr bool RoadNight(int Minute){return Minute>=0&&Minute<1440&&(Minute<360||Minute>=1200);}
constexpr FRoadMonsterProfile RoadMonsterProfile(int Minute,EWeather Weather,int Danger,int Victories){
 if(!RoadNight(Minute)||Severe(Weather)||Danger<0||Danger>100||Victories<0||Victories>=5)return {};
 return Danger>=65?FRoadMonsterProfile{45.f,5.f,true}:FRoadMonsterProfile{42.f,4.5f,true};
}
// Upgrade only an already-approved monster encounter. No hostile spawns
// during severe weather, and fully liberated regions retain their safety.
struct FLunarHunterProfile {bool Active;float Health,Damage;int ResistanceSchool;};
constexpr FLunarHunterProfile LunarHunter(int Region,int Phase,EWeather Weather,int Danger,int Victories){
 if(!LunarAftershock(Region,Phase)||Severe(Weather)||Danger<0||Danger>100||Victories<0||Victories>=5)
  return {false,0.f,0.f,-1};
 const int School=Region==0?0:Region==1?5:Region==2?2:Region==3?4:Region==4?1:2;
 return {true,Danger>=65?52.f:48.f,5.f,School};
}
// Promote an eligible hunter only on alternating road phases, after
// the player has earned regional experience. No additional spawn slot.
constexpr bool LunarChampion(bool Hunter,int RoadPhase,int Level,int Victories){
 return Hunter&&RoadPhase>=0&&RoadPhase%2==0&&Level>=10&&Level<=100&&Victories>=2&&Victories<5;
}
static_assert(LunarChampion(true,24,10,2)&&!LunarChampion(true,25,10,2));
static_assert(!LunarChampion(true,24,9,2)&&!LunarChampion(true,24,10,5)&&!LunarChampion(false,24,10,2));
constexpr const char* LunarChampionName(int Region){
 return Region==0?"Ashen Moon Warden":Region==1?"Moonveil Ravager":
 Region==2?"Hollow Star Revenant":Region==3?"Iron Eclipse Sentinel":
 Region==4?"Frostmoon Colossus":Region==5?"Eclipse Harbinger":"Lunar Champion";
}
static_assert(LunarHunter(0,12,EWeather::Clear,40,0).Active);
static_assert(LunarHunter(5,72,EWeather::Clear,65,0).Health==52.f);
static_assert(!LunarHunter(0,11,EWeather::Clear,40,0).Active);
static_assert(!LunarHunter(0,12,EWeather::Storm,40,0).Active);
static_assert(!LunarHunter(0,12,EWeather::Clear,40,5).Active);
static_assert(!LunarHunter(5,0,EWeather::Clear,40,0).Active);
static_assert(!RoadMonsterProfile(360,EWeather::Clear,40,0).Nocturnal);
static_assert(RoadMonsterProfile(1200,EWeather::Clear,40,0).Health==42.f);
static_assert(RoadMonsterProfile(0,EWeather::Fog,65,0).Damage==5.f);
static_assert(!RoadMonsterProfile(0,EWeather::Storm,80,0).Nocturnal);
static_assert(!RoadMonsterProfile(0,EWeather::Clear,40,5).Nocturnal);

constexpr EActivity ActivityFor(ERole role,int phase,EWeather weather) {
 const int shift=phase<0?0:phase%4;
 if(Severe(weather))return role==ERole::Guard?EActivity::Patrol:EActivity::Shelter;
 if(shift==3)return role==ERole::Guard?EActivity::Patrol:EActivity::Rest;
 if(role==ERole::Guard)return shift==1?EActivity::Patrol:EActivity::Work;
 if(role==ERole::Scout)return shift==0?EActivity::Travel:EActivity::Work;
 if(role==ERole::Merchant||role==ERole::Citizen)
  return shift==2?EActivity::Travel:EActivity::Work;
 return shift==2?EActivity::Rest:EActivity::Work;
}
static_assert(ActivityFor(ERole::Guard,0,EWeather::Storm)==EActivity::Patrol);
static_assert(ActivityFor(ERole::Guard,2,EWeather::Snow)==EActivity::Patrol);
static_assert(ActivityFor(ERole::Merchant,1,EWeather::Storm)==EActivity::Shelter);
static_assert(ActivityFor(ERole::Guard,0,EWeather::Clear)==EActivity::Work);
constexpr EEvent EncounterFor(int region,int phase) {
 if(region<0||region>=6||phase<0)return EEvent::Patrol;
 const int slot=(region*7+(phase%5)*3)%5;
 return slot==0?EEvent::Merchant:slot==1?EEvent::Patrol:
  slot==2?EEvent::Rescue:slot==3?EEvent::Dispute:EEvent::Monster;
}
// Rotate recurring encounter dialogue without additional state or actors.
constexpr int EncounterDialogueVariant(int Region,int Phase){
 return Region<0||Region>=RegionCount||Phase<0?0:((Phase/5)%3+Region%3)%3;
}
static_assert(EncounterDialogueVariant(0,0)==0&&EncounterDialogueVariant(0,5)==1&&EncounterDialogueVariant(0,10)==2&&EncounterDialogueVariant(0,15)==0,"Dialogue rotation");
static_assert(EncounterDialogueVariant(5,0)==2&&EncounterDialogueVariant(-1,5)==0&&EncounterDialogueVariant(6,5)==0&&EncounterDialogueVariant(0,-1)==0,"Dialogue region boundaries");
// Weather influences which story can start; avoid unexpected hostile spawns
// during severe, low-visibility conditions. Ordinary weather is unchanged.
constexpr EEvent EncounterForWeather(int region,int phase,EWeather weather) {
 const EEvent planned=EncounterFor(region,phase);
 if(Severe(weather))
  return planned==EEvent::Patrol?EEvent::Patrol:EEvent::Rescue;
 return planned;
}
// Regional pressure is transient, bounded and updated on the existing pulse.
// Dungeon victories lower baseline danger; recent local combat raises pressure.
// The pressure is not evidence of crime and never authorizes NPC aggression.
constexpr int ClampPressure(int Value){return Value<0?0:Value>60?60:Value;}
constexpr int StepRegionalPressure(int Previous,bool LocalCombat){
 return ClampPressure(ClampPressure(Previous)+(LocalCombat?8:-2));
}
constexpr int RegionalDanger(int Pressure,int DefeatedBosses){
 if(DefeatedBosses<0||DefeatedBosses>5)return -1;
 return (5-DefeatedBosses)*8+ClampPressure(Pressure);
}
// Lunar impact severity varies across the six campaign regions.
// Each defeated guardian removes one fifth of the local residual corruption.
constexpr int LunarCorruption(int Region,int DefeatedBosses){
 if(Region<0||Region>=RegionCount||DefeatedBosses<0||DefeatedBosses>5)return -1;
 constexpr int Severity[6]={10,5,15,10,5,20};
 return Severity[Region]*(5-DefeatedBosses)/5;
}
constexpr int RegionalLunarDanger(int Region,int Pressure,int DefeatedBosses){
 const int Base=RegionalDanger(Pressure,DefeatedBosses);
 const int Corruption=LunarCorruption(Region,DefeatedBosses);
 if(Base<0||Corruption<0)return -1;
 return Base+Corruption>100?100:Base+Corruption;
}
static_assert(RegionCount==6,"Lunar severity must match campaign regions");
static_assert(RegionalLunarDanger(5,0,0)==60);
static_assert(RegionalLunarDanger(1,0,0)==45);
static_assert(RegionalLunarDanger(5,60,0)==100);
static_assert(RegionalLunarDanger(5,0,5)==0);
static_assert(RegionalLunarDanger(5,20,5)==20);
static_assert(RegionalLunarDanger(5,0,1)<RegionalLunarDanger(5,0,0));
static_assert(RegionalLunarDanger(-1,0,0)==-1&&RegionalLunarDanger(6,0,0)==-1);
static_assert(RegionalLunarDanger(0,0,6)==-1);
constexpr const char* RegionalDangerName(int Danger){
 return Danger<0||Danger>100?"UNKNOWN":Danger>=65?"HIGH":Danger>=35?"WATCH":"CALM";
}
// Reuse the existing one-event scheduler. A dangerous province gets more
// watch patrols; liberated provinces favour trade. Severe weather always wins.
constexpr EEvent ReactiveEncounter(EEvent Planned,EWeather Weather,int Danger,int DefeatedBosses){
 if(Danger<0||Danger>100||DefeatedBosses<0||DefeatedBosses>5)return Planned;
 if(Severe(Weather))return Planned==EEvent::Patrol?EEvent::Patrol:EEvent::Rescue;
 if(Danger>=35&&Planned==EEvent::Dispute)return EEvent::Patrol;
 if(Danger>=65&&Planned==EEvent::Merchant)return EEvent::Patrol;
 if(Danger<35&&DefeatedBosses==5&&Planned==EEvent::Monster)return EEvent::Merchant;
 return Planned;
}
// The caller supplies only a validated recorded Chronicle outcome (0 otherwise).
// These modifiers never manufacture danger or override weather and safety.
constexpr int RegimeWelfareOffset(int ending){return ending==1?2:ending==2?-2:0;}
constexpr bool RegimeGuardWatch(int ending,int danger,bool eligible){
 return eligible&&ending==2&&danger>=0&&danger<35;
}
constexpr EEvent RegimeEncounter(EEvent event,EWeather weather,int danger,int ending){
 if(Severe(weather)||danger<0||danger>=35)return event;
 if(ending==1&&event==EEvent::Dispute)return EEvent::Merchant;
 if(ending==2&&event==EEvent::Merchant)return EEvent::Patrol;
 return event;
}
static_assert(RegimeWelfareOffset(1)==2&&RegimeWelfareOffset(2)==-2&&RegimeWelfareOffset(3)==0);
static_assert(RegimeGuardWatch(2,0,true)&&!RegimeGuardWatch(2,35,true)&&!RegimeGuardWatch(2,0,false));
static_assert(RegimeEncounter(EEvent::Dispute,EWeather::Clear,0,1)==EEvent::Merchant);
static_assert(RegimeEncounter(EEvent::Merchant,EWeather::Clear,0,2)==EEvent::Patrol);
static_assert(RegimeEncounter(EEvent::Merchant,EWeather::Storm,0,2)==EEvent::Merchant);
static_assert(RegimeEncounter(EEvent::Merchant,EWeather::Clear,35,2)==EEvent::Merchant);
static_assert(RegimeEncounter(EEvent::Merchant,EWeather::Clear,0,3)==EEvent::Merchant);
// Adjacent provinces share a road border. Relations are symmetric and
// derived from the recorded government and existing danger, not new saves.
enum class EDiplomacy { Unknown, Allied, Supervised, Independent, Strained, Rival, Accord };
constexpr EDiplomacy BorderRelation(int a,int b,int ending,int dangerA,int dangerB){
 if(a<0||a>=RegionCount||b<0||b>=RegionCount||(a-b!=1&&b-a!=1)
    ||ending<1||ending>3||dangerA<0||dangerA>100||dangerB<0||dangerB>100)return EDiplomacy::Unknown;
 const int danger=dangerA>dangerB?dangerA:dangerB;
 if(danger>=65)return ending==1?EDiplomacy::Strained:EDiplomacy::Rival;
 if(danger>=35)return EDiplomacy::Strained;
 return ending==1?EDiplomacy::Allied:ending==2?EDiplomacy::Supervised:EDiplomacy::Independent;
}
constexpr const char* DiplomacyLabel(EDiplomacy relation){
 switch(relation){
 case EDiplomacy::Allied:return "Allied";
 case EDiplomacy::Supervised:return "Supervised";
 case EDiplomacy::Independent:return "Independent";
 case EDiplomacy::Strained:return "Strained";
 case EDiplomacy::Rival:return "Rival";
 case EDiplomacy::Accord:return "Accord";
 default:return "Unknown";
 }
}
// Two independent delegate signatures per border, five borders total.
constexpr int TreatyMaskLimit=(1<<((RegionCount-1)*2))-1;
constexpr bool ValidTreatyMask(int mask,int ending){
 return mask>=0&&mask<=TreatyMaskLimit&&(mask==0||(ending>=1&&ending<=3));
}
constexpr int TreatySignature(int zone,int border){
 return border>=0&&border<RegionCount-1&&(zone==border||zone==border+1)
  ?1<<(border*2+zone-border):0;
}
constexpr bool TreatySigned(int mask,int zone,int border){
 return TreatySignature(zone,border)!=0&&(mask&TreatySignature(zone,border))!=0;
}
constexpr bool TreatyComplete(int mask,int border){
 return ValidTreatyMask(mask,1)&&border>=0&&border<RegionCount-1
  &&(mask&(3<<(border*2)))==(3<<(border*2));
}
// Influence is derived only from completed bilateral agreements.
constexpr int DiplomaticInfluenceRank(int mask){
 if(!ValidTreatyMask(mask,1))return 0;
 int rank=0;
 for(int b=0;b<RegionCount-1;++b)if(TreatyComplete(mask,b))++rank;
 return rank;
}
constexpr int RegionalTradePrivilege(int mask,int zone){
 if(zone<0||zone>=RegionCount||!ValidTreatyMask(mask,1))return 0;
 const int local=(TreatyComplete(mask,zone-1)?1:0)+(TreatyComplete(mask,zone)?1:0);
 return local*2+(DiplomaticInfluenceRank(mask)==RegionCount-1?1:0);
}
constexpr const char* InfluenceTitle(int rank){
 switch(rank){
 case 1:return "Envoy";case 2:return "Mediator";case 3:return "Diplomat";
 case 4:return "Ambassador";case 5:return "Alliance Master";
 default:return "Unranked";
 }
}
static_assert(DiplomaticInfluenceRank(1)==0&&DiplomaticInfluenceRank(3)==1);
static_assert(DiplomaticInfluenceRank(1023)==5&&DiplomaticInfluenceRank(1024)==0);
static_assert(RegionalTradePrivilege(3,0)==2&&RegionalTradePrivilege(3,2)==0);
static_assert(RegionalTradePrivilege(1023,0)==3&&RegionalTradePrivilege(1023,2)==5);
// Shared settlement and architecture score: treaties and first deliveries
// matter permanently, but never overwrite committed personal deeds.
constexpr int PoliticalWelfare(int ending,int zone,int treaties,int escorts,int development){
 if(ending<1||ending>3||zone<0||zone>=RegionCount||!ValidTreatyMask(treaties,ending)
    ||escorts<0||escorts>63||development<0||development>3)return 0;
 const int links=(TreatyComplete(treaties,zone-1)?1:0)+(TreatyComplete(treaties,zone)?1:0);
 return RegimeWelfareOffset(ending)+(ending==2?development:0)+links+((escorts&(1<<zone))?1:0);
}
static_assert(PoliticalWelfare(1,0,3,1,0)==4);
static_assert(PoliticalWelfare(2,2,1023,4,3)==4);
static_assert(PoliticalWelfare(3,2,0,0,0)==0);
constexpr EDiplomacy TreatyRelation(EDiplomacy relation,int mask,int border){
 if(!TreatyComplete(mask,border))return relation;
 return relation==EDiplomacy::Rival?EDiplomacy::Strained:
   relation==EDiplomacy::Strained?EDiplomacy::Accord:relation;
}
static_assert(TreatySignature(0,0)==1&&TreatySignature(1,0)==2&&TreatySignature(2,0)==0);
static_assert(TreatyComplete(3,0)&&!TreatyComplete(1,0)&&!TreatyComplete(3,1));
static_assert(!ValidTreatyMask(1024,1)&&!ValidTreatyMask(1,0));
static_assert(TreatyRelation(EDiplomacy::Rival,3,0)==EDiplomacy::Strained);
static_assert(TreatyRelation(EDiplomacy::Strained,3,0)==EDiplomacy::Accord);
// Use the actual road travel direction; endpoints have one valid neighbor.
constexpr int BorderNeighbor(int region,float offset){
 if(region<0||region>=RegionCount)return -1;
 return region==0?1:region==RegionCount-1?RegionCount-2:region+(offset<0?-1:1);
}
constexpr EEvent DiplomaticEncounter(EEvent event,EWeather weather,int localDanger,EDiplomacy relation){
 if(Severe(weather)||localDanger<0||localDanger>=35)return event;
 if(relation==EDiplomacy::Rival&&event==EEvent::Merchant)return EEvent::Dispute;
 if(relation==EDiplomacy::Strained&&event==EEvent::Merchant)return EEvent::Patrol;
 return event;
}
static_assert(BorderRelation(0,1,1,0,0)==EDiplomacy::Allied);
static_assert(BorderRelation(1,0,1,0,65)==BorderRelation(0,1,1,65,0));
static_assert(BorderRelation(1,2,2,0,0)==EDiplomacy::Supervised);
static_assert(BorderRelation(1,2,3,0,65)==EDiplomacy::Rival);
static_assert(BorderRelation(1,3,3,0,65)==EDiplomacy::Unknown);
static_assert(BorderRelation(1,2,0,0,0)==EDiplomacy::Unknown);
static_assert(BorderNeighbor(0,-600)==1&&BorderNeighbor(5,600)==4&&BorderNeighbor(2,-600)==1);
static_assert(DiplomaticEncounter(EEvent::Merchant,EWeather::Clear,0,EDiplomacy::Rival)==EEvent::Dispute);
static_assert(DiplomaticEncounter(EEvent::Merchant,EWeather::Storm,0,EDiplomacy::Rival)==EEvent::Merchant);
static_assert(DiplomaticEncounter(EEvent::Rescue,EWeather::Clear,0,EDiplomacy::Rival)==EEvent::Rescue);
// Supply is a derived market condition, not an inventory or a second clock.
enum class ESupply { Unknown, Stable, Connected, Scarce, Critical };
constexpr ESupply RegionalSupply(int zone,int ending,int danger,int treaties){
 if(zone<0||zone>=RegionCount||ending<1||ending>3||danger<0||danger>100
    ||!ValidTreatyMask(treaties,ending))return ESupply::Unknown;
 if(danger>=65)return ESupply::Critical;
 if(danger>=35)return ESupply::Scarce;
 return (TreatyComplete(treaties,zone-1)||TreatyComplete(treaties,zone))
   ?ESupply::Connected:ESupply::Stable;
}
// Trade disruptions outlast immediate combat. Six bounded, session-local ledgers
// recover on the existing world pulse and never modify crime or combat danger.
constexpr int ClampTradeStrain(int value){return value<0?0:value>40?40:value;}
constexpr int TradeStrainAfterRaid(int value){return ClampTradeStrain(ClampTradeStrain(value)+20);}
constexpr int TradeStrainAfterDelivery(int value,bool escorted){
 return ClampTradeStrain(ClampTradeStrain(value)-(escorted?20:12));
}
// Relief shipments carry essential supplies, so successful arrival clears
// eight additional strain points. Ordinary trade and escort rewards are unchanged.
constexpr int TradeStrainAfterReliefDelivery(int value,bool escorted){
 return ClampTradeStrain(TradeStrainAfterDelivery(value,escorted)-8);
}
static_assert(TradeStrainAfterReliefDelivery(40,false)==20);
static_assert(TradeStrainAfterReliefDelivery(40,true)==12);
static_assert(TradeStrainAfterReliefDelivery(5,false)==0);
static_assert(TradeStrainAfterReliefDelivery(-1,true)==0);
static_assert(TradeStrainAfterReliefDelivery(100,true)==12);
// A missed shipment is less disruptive than a raid; no crime or morality penalty.
constexpr int TradeStrainAfterFailure(int value,bool relief){
 return ClampTradeStrain(ClampTradeStrain(value)+(relief?8:4));
}
static_assert(TradeStrainAfterFailure(38,true)==40&&TradeStrainAfterFailure(0,false)==4);
static_assert(TradeStrainAfterFailure(-1,true)==8);
constexpr int RecoverTradeStrain(int value){return ClampTradeStrain(ClampTradeStrain(value)-1);}
// Completed bilateral routes accelerate peaceful recovery, without adding
// another clock or reducing the underlying combat danger. A half-signed
// agreement and a dangerous route cannot grant a logistics bonus.
constexpr int ConnectedTradeRecoveryBonus(int ending,int zone,int treaties,int danger,EWeather weather,bool combat){
 if(ending<1||ending>3||zone<0||zone>=RegionCount||!ValidTreatyMask(treaties,ending)
    ||danger<0||danger>=35||Severe(weather)||combat)return 0;
 return (TreatyComplete(treaties,zone-1)?1:0)+(TreatyComplete(treaties,zone)?1:0);
}
constexpr int RecoverConnectedTradeStrain(int value,int ending,int zone,int treaties,int danger,EWeather weather,bool combat){
 return ClampTradeStrain(RecoverTradeStrain(value)-ConnectedTradeRecoveryBonus(ending,zone,treaties,danger,weather,combat));
}
static_assert(RecoverConnectedTradeStrain(40,1,0,3,0,EWeather::Clear,false)==38);
static_assert(RecoverConnectedTradeStrain(40,1,1,15,34,EWeather::Clear,false)==37);
static_assert(RecoverConnectedTradeStrain(40,1,0,1,0,EWeather::Clear,false)==39);
static_assert(RecoverConnectedTradeStrain(40,1,0,3,35,EWeather::Clear,false)==39);
static_assert(RecoverConnectedTradeStrain(40,1,0,3,0,EWeather::Storm,false)==39);
static_assert(RecoverConnectedTradeStrain(40,1,0,3,0,EWeather::Clear,true)==39);
static_assert(RecoverConnectedTradeStrain(40,0,0,3,0,EWeather::Clear,false)==39);
static_assert(RecoverConnectedTradeStrain(1,1,1,15,0,EWeather::Clear,false)==0);
constexpr ESupply MarketSupply(int zone,int ending,int danger,int treaties,int strain){
 if(zone<0||zone>=RegionCount||danger<0||danger>100||ending<0||ending>3
     ||!ValidTreatyMask(treaties,ending))return ESupply::Unknown;
 const int combined=danger+ClampTradeStrain(strain);
 const int risk=combined>100?100:combined;
 if(ending==0)return risk>=65?ESupply::Critical:risk>=35?ESupply::Scarce:ESupply::Stable;
 return RegionalSupply(zone,ending,risk,treaties);
}
static_assert(TradeStrainAfterRaid(30)==40&&TradeStrainAfterDelivery(12,true)==0);
static_assert(RecoverTradeStrain(1)==0&&RecoverTradeStrain(40)==39);
static_assert(MarketSupply(0,0,25,0,20)==ESupply::Scarce);
static_assert(MarketSupply(0,0,25,0,40)==ESupply::Critical);
static_assert(MarketSupply(0,1,20,3,0)==ESupply::Connected);
static_assert(MarketSupply(0,0,0,3,0)==ESupply::Unknown);
// Supply relief never replaces patrols, rescues or hostile events. Use only
// existing dispute slots while the road is safe enough for ordinary traders.
// Existing merchants also carry emergency cargo when shortages justify it.
// The same gate governs cargo selection and conversion of dispute slots.
constexpr bool NeedsReliefCargo(EWeather weather,int danger,ESupply supply,int strain){
 return !Severe(weather)&&danger>=0&&danger<50&&ClampTradeStrain(strain)>=8
     &&(supply==ESupply::Scarce||supply==ESupply::Critical);
}
constexpr EEvent ReliefEncounter(EEvent event,EWeather weather,int danger,ESupply supply,int strain){
 return event==EEvent::Dispute&&NeedsReliefCargo(weather,danger,supply,strain)
     ?EEvent::Merchant:event;
}
static_assert(NeedsReliefCargo(EWeather::Clear,49,ESupply::Scarce,8));
static_assert(NeedsReliefCargo(EWeather::Clear,30,ESupply::Critical,40));
static_assert(!NeedsReliefCargo(EWeather::Clear,50,ESupply::Critical,40));
static_assert(!NeedsReliefCargo(EWeather::Clear,30,ESupply::Scarce,7));
static_assert(!NeedsReliefCargo(EWeather::Clear,30,ESupply::Connected,40));
static_assert(!NeedsReliefCargo(EWeather::Snow,30,ESupply::Critical,40));
static_assert(!NeedsReliefCargo(EWeather::Clear,-1,ESupply::Critical,40));
static_assert(ReliefEncounter(EEvent::Dispute,EWeather::Clear,40,ESupply::Scarce,20)==EEvent::Merchant);
static_assert(ReliefEncounter(EEvent::Dispute,EWeather::Clear,50,ESupply::Critical,20)==EEvent::Dispute);
static_assert(ReliefEncounter(EEvent::Dispute,EWeather::Storm,20,ESupply::Scarce,20)==EEvent::Dispute);
static_assert(ReliefEncounter(EEvent::Patrol,EWeather::Clear,20,ESupply::Critical,40)==EEvent::Patrol);
static_assert(ReliefEncounter(EEvent::Dispute,EWeather::Clear,20,ESupply::Stable,20)==EEvent::Dispute);
constexpr int SupplyPricePercent(ESupply supply){
 return supply==ESupply::Critical?110:supply==ESupply::Scarce?105:100;
}
constexpr const char* SupplyLabel(ESupply supply){
 switch(supply){
 case ESupply::Stable:return "Stable";
 case ESupply::Connected:return "Connected";
 case ESupply::Scarce:return "Scarce";
 case ESupply::Critical:return "Critical";
 default:return "Unknown";
 }
}
// A signed, calm route can turn a dispute into a supply caravan.
// Never replace rescue, monster or existing patrol encounters.
constexpr EEvent SupplyEncounter(EEvent event,EWeather weather,int danger,EDiplomacy relation,bool treaty){
 if(Severe(weather)||danger<0||danger>=35||!treaty)return event;
 return event==EEvent::Dispute&&(relation==EDiplomacy::Allied||relation==EDiplomacy::Accord
    ||relation==EDiplomacy::Independent)?EEvent::Merchant:event;
}
static_assert(RegionalSupply(0,1,0,3)==ESupply::Connected);
static_assert(RegionalSupply(0,1,35,3)==ESupply::Scarce);
static_assert(RegionalSupply(0,1,65,3)==ESupply::Critical);
static_assert(RegionalSupply(0,0,0,0)==ESupply::Unknown);
static_assert(SupplyPricePercent(ESupply::Critical)==110&&SupplyPricePercent(ESupply::Connected)==100);
static_assert(SupplyEncounter(EEvent::Dispute,EWeather::Clear,0,EDiplomacy::Accord,true)==EEvent::Merchant);
static_assert(SupplyEncounter(EEvent::Rescue,EWeather::Clear,0,EDiplomacy::Accord,true)==EEvent::Rescue);
static_assert(SupplyEncounter(EEvent::Dispute,EWeather::Storm,0,EDiplomacy::Accord,true)==EEvent::Dispute);
// Security capacity and unrest are derived, never independent military actors.
// Committed treaties and public works improve stability without changing
// personal faction standing or the historical ending.
struct FSecurity { int Capacity; int Unrest; };
constexpr int ClampSecurity(int value){return value<0?0:value>100?100:value;}
constexpr FSecurity RegionalSecurity(int ending,int zone,int danger,int treaties,int development,int escorts){
 if(ending<1||ending>3||zone<0||zone>=RegionCount||danger<0||danger>100
    ||!ValidTreatyMask(treaties,ending)||development<0||development>3||escorts<0||escorts>63)return {-1,-1};
 const int links=(TreatyComplete(treaties,zone-1)?1:0)+(TreatyComplete(treaties,zone)?1:0);
 const int delivery=(escorts&(1<<zone))?1:0;
 const int capacity=ClampSecurity(35+(ending==2?15:ending==1?5:0)+links*10+development*5+delivery*5-danger/3);
 const int unrest=ClampSecurity(danger+(ending==2?15:ending==1?-10:0)-links*10-development*5-delivery*5);
 return {capacity,unrest};
}
constexpr const char* SecurityLabel(FSecurity state){
 return state.Capacity<0||state.Unrest<0?"Unknown":state.Unrest>=65?"Conflict":state.Unrest>=35?"Tense":"Stable";
}
// Single existing road event may become a security patrol or hostile encounter.
// A signed treaty prevents escalation to hostile encounters on its border.
constexpr EEvent SecurityEncounter(EEvent event,EWeather weather,FSecurity security,bool treaty,int phase,bool wasDispute=false){
 if(Severe(weather)||security.Unrest<35||security.Capacity<0||phase<0
    ||(event!=EEvent::Dispute&&!(event==EEvent::Patrol&&wasDispute)))return event;
 if(security.Unrest>=65&&security.Capacity<45&&!treaty&&(phase/5)%3==0)return EEvent::Monster;
 return EEvent::Patrol;
}
static_assert(RegionalSecurity(0,0,0,0,0,0).Capacity==-1);
static_assert(RegionalSecurity(2,2,60,0,0,0).Unrest==75);
static_assert(RegionalSecurity(1,2,40,1023,0,4).Unrest==5);
static_assert(SecurityEncounter(EEvent::Dispute,EWeather::Clear,{30,70},false,3)==EEvent::Monster);
static_assert(SecurityEncounter(EEvent::Dispute,EWeather::Clear,{30,70},true,3)==EEvent::Patrol);
static_assert(SecurityEncounter(EEvent::Rescue,EWeather::Clear,{30,70},false,3)==EEvent::Rescue);
static_assert(SecurityEncounter(EEvent::Patrol,EWeather::Clear,{30,70},false,3,true)==EEvent::Monster);
static_assert(SecurityEncounter(EEvent::Patrol,EWeather::Clear,{30,70},false,3)==EEvent::Patrol);
static_assert(SecurityEncounter(EEvent::Dispute,EWeather::Storm,{30,70},false,3)==EEvent::Dispute);
// Territorial control describes civilian administration, not ownership transfer.
// Defensive strength and civil legitimacy remain distinct.
struct FTerritory { int Defense; int Influence; };
constexpr FTerritory TerritoryControl(int ending,int zone,FSecurity security,int treaties,int development,int escorts){
 if(ending<1||ending>3||zone<0||zone>=RegionCount||security.Capacity<0||security.Capacity>100
    ||security.Unrest<0||security.Unrest>100||!ValidTreatyMask(treaties,ending)
    ||development<0||development>3||escorts<0||escorts>63)return {-1,-1};
 const int links=(TreatyComplete(treaties,zone-1)?1:0)+(TreatyComplete(treaties,zone)?1:0);
 const int delivered=(escorts&(1<<zone))?1:0;
 const int defense=ClampSecurity(security.Capacity+links*5+development*3);
 const int influence=ClampSecurity(60-security.Unrest+(ending==1?10:ending==2?-10:0)+links*10+delivered*10);
 return {defense,influence};
}
constexpr const char* TerritoryLabel(FTerritory state){
 return state.Defense<0||state.Influence<0?"Unknown":state.Influence<25?"Contested":state.Influence<60?"Fragile":"Established";
}
// Durable logistical support speeds recovery only in the absence of combat.
// Preserve the baseline combat pressure increase and cap.
constexpr int TerritorialRecovery(int pressure,int ending,int zone,int treaties,int development,int escorts,bool combat){
 if(combat||ending<1||ending>3||zone<0||zone>=RegionCount||!ValidTreatyMask(treaties,ending)
    ||development<0||development>3||escorts<0||escorts>63)return ClampPressure(pressure);
 const int links=(TreatyComplete(treaties,zone-1)?1:0)+(TreatyComplete(treaties,zone)?1:0);
 const int bonus=(links>0?1:0)+(development>=2?1:0)+((escorts&(1<<zone))?1:0);
 return ClampPressure(ClampPressure(pressure)-bonus);
}
static_assert(TerritoryControl(1,2,{60,0},1023,0,4).Influence==100);
static_assert(TerritoryControl(2,2,{30,75},0,0,0).Influence==0);
static_assert(TerritoryControl(0,2,{30,75},0,0,0).Defense==-1);
static_assert(TerritorialRecovery(20,2,2,1023,2,4,false)==17);
static_assert(TerritorialRecovery(20,2,2,1023,2,4,true)==20);
static_assert(TerritorialRecovery(1,2,2,1023,2,4,false)==0);
// Outposts are upgrades of the six authored waystations, not extra actors.
enum class EOutpost { Unrecorded, Refuge, Watchpost, Bastion };
constexpr EOutpost OutpostStage(FTerritory territory){
 if(territory.Defense<0||territory.Defense>100||territory.Influence<0||territory.Influence>100)return EOutpost::Unrecorded;
 if(territory.Defense>=75&&territory.Influence>=60)return EOutpost::Bastion;
 if(territory.Defense>=45&&territory.Influence>=25)return EOutpost::Watchpost;
 return EOutpost::Refuge;
}
// Read-only next-tier requirements, derived from the same territory scores.
struct FOutpostUpgrade { EOutpost Next; int DefenseNeeded; int InfluenceNeeded; };
constexpr FOutpostUpgrade OutpostUpgrade(FTerritory territory){
 const auto stage=OutpostStage(territory);
 if(stage==EOutpost::Unrecorded||stage==EOutpost::Bastion)return {stage,0,0};
 const bool refuge=stage==EOutpost::Refuge;
 const int defense=refuge?45:75,influence=refuge?25:60;
 return {refuge?EOutpost::Watchpost:EOutpost::Bastion,
   territory.Defense<defense?defense-territory.Defense:0,
   territory.Influence<influence?influence-territory.Influence:0};
}
static_assert(OutpostUpgrade({40,20}).DefenseNeeded==5&&OutpostUpgrade({40,20}).InfluenceNeeded==5);
static_assert(OutpostUpgrade({75,24}).Next==EOutpost::Watchpost&&OutpostUpgrade({75,24}).DefenseNeeded==0);
static_assert(OutpostUpgrade({45,25}).Next==EOutpost::Bastion&&OutpostUpgrade({45,25}).InfluenceNeeded==35);
static_assert(OutpostUpgrade({75,60}).Next==EOutpost::Bastion&&OutpostUpgrade({75,60}).DefenseNeeded==0);
static_assert(OutpostUpgrade({101,25}).Next==EOutpost::Unrecorded);
constexpr float OutpostPillarScale(EOutpost stage){
 return stage==EOutpost::Bastion?1.35f:stage==EOutpost::Watchpost?1.15f:1.f;
}
constexpr const char* OutpostLabel(EOutpost stage){
 switch(stage){
 case EOutpost::Bastion:return "Bastion";
 case EOutpost::Watchpost:return "Watchpost";
 case EOutpost::Refuge:return "Refuge";
 default:return "Unknown";
 }
}
static_assert(OutpostStage({75,60})==EOutpost::Bastion);
static_assert(OutpostStage({75,24})==EOutpost::Refuge);
static_assert(OutpostStage({45,25})==EOutpost::Watchpost);
static_assert(OutpostStage({-1,-1})==EOutpost::Unrecorded);
// Short physical delivery legs stay inside the existing road province.
constexpr float CaravanDestinationX(float start,int zone,float direction){
 if(RegionFromWorldX(start)!=zone||zone<0||zone>=RegionCount)return start;
 const float end=start+(direction<0?-480.f:480.f);
 return RegionFromWorldX(end)==zone?end:
   RegionFromWorldX(start-(direction<0?-480.f:480.f))==zone?start-(direction<0?-480.f:480.f):start;
}
// Route lengths vary deterministically without additional actors or saved state.
constexpr int SupplyRouteLength(int zone,int phase,bool treaty){
 if(zone<0||zone>=RegionCount||phase<0)return 480;
 return 480+120*((zone+phase%4)%4)+(treaty?120:0);
}
constexpr float SupplyRouteDestination(float start,int zone,float direction,int length){
 if(RegionFromWorldX(start)!=zone||zone<0||zone>=RegionCount||length<480||length>960)return start;
 const float offset=direction<0?-static_cast<float>(length):static_cast<float>(length);
 return RegionFromWorldX(start+offset)==zone?start+offset:
    RegionFromWorldX(start-offset)==zone?start-offset:start;
}
constexpr float SupplyRouteLifetime(int length){
 return length>=480&&length<=960?100.f+static_cast<float>(length-480)/6.f:100.f;
}
constexpr int EscortCoinReward(bool politicalMilestone,bool relief=false){
 return politicalMilestone?500:relief?150:75;
}
static_assert(SupplyRouteLength(0,0,false)==480&&SupplyRouteLength(3,0,true)==960);
static_assert(SupplyRouteDestination(-20000.f,0,-1.f,960)==-19040.f);
static_assert(SupplyRouteDestination(0.f,3,1.f,720)==720.f);
static_assert(SupplyRouteLifetime(960)==180.f&&SupplyRouteLifetime(480)==100.f);
static_assert(EscortCoinReward(true)==500&&EscortCoinReward(false)==75);
static_assert(EscortCoinReward(false,true)==150&&EscortCoinReward(true,true)==500);
constexpr bool CanAdvanceCaravan(EWeather weather,int danger,bool conversation,bool combat){
 return !Severe(weather)&&danger>=0&&danger<65&&!conversation&&!combat;
}
// Ordinary routes exist before diplomacy; treaties still enhance established routes.
constexpr bool CanStartSupplyCaravan(EEvent event,EWeather weather,int danger,bool treaty){
 return event==EEvent::Merchant&&CanAdvanceCaravan(weather,danger,false,false)
     &&(treaty||danger<50);
}
static_assert(CanStartSupplyCaravan(EEvent::Merchant,EWeather::Clear,40,false));
static_assert(!CanStartSupplyCaravan(EEvent::Merchant,EWeather::Clear,50,false));
static_assert(CanStartSupplyCaravan(EEvent::Merchant,EWeather::Clear,64,true));
static_assert(!CanStartSupplyCaravan(EEvent::Merchant,EWeather::Clear,65,true));
static_assert(!CanStartSupplyCaravan(EEvent::Merchant,EWeather::Snow,0,true));
static_assert(!CanStartSupplyCaravan(EEvent::Patrol,EWeather::Clear,0,true));
constexpr int DeliveredSupplyPressure(int pressure){return pressure<=4?0:ClampPressure(pressure-4);}
constexpr bool EscortArrivalEligible(int nearbySteps,int totalSteps){return totalSteps>=3&&nearbySteps>=3&&nearbySteps<=totalSteps&&nearbySteps>=totalSteps-nearbySteps;}
static_assert(EscortArrivalEligible(3,5)&&!EscortArrivalEligible(2,3)&&!EscortArrivalEligible(3,7));
static_assert(CaravanDestinationX(-20000.f,0,-1.f)==-19520.f);
static_assert(CaravanDestinationX(0.f,3,1.f)==480.f);
static_assert(!CanAdvanceCaravan(EWeather::Storm,0,false,false));
static_assert(!CanAdvanceCaravan(EWeather::Clear,0,true,false));
static_assert(DeliveredSupplyPressure(2)==0&&DeliveredSupplyPressure(20)==16);
// Regional concern is distinct from personal witness memory.
enum class ERegionalRoutine { Normal, CautiousWork, GuardWatch, ReturnHome };
constexpr ERegionalRoutine RegionalRoutine(ERole Role,int Danger,bool Eligible){
 if(!Eligible||Danger<35||Danger>100)return ERegionalRoutine::Normal;
 // Moderate concern keeps guards on watch while civilians resume cautious
 // activity. Only high concern sends ordinary residents back home.
 if(Danger<65)return Role==ERole::Guard?ERegionalRoutine::GuardWatch:ERegionalRoutine::CautiousWork;
 switch(Role){
 case ERole::Guard:return ERegionalRoutine::GuardWatch;
 case ERole::Merchant:case ERole::Scout:return ERegionalRoutine::CautiousWork;
 default:return ERegionalRoutine::ReturnHome;
 }
}
// Severe-weather duty remains local to authored guard posts. A conversation,
 // escort hold, or immediate danger takes precedence over ordinary patrols.
constexpr bool WeatherGuardPatrol(ERole role,EWeather weather,bool eligible){
 return eligible&&role==ERole::Guard&&Severe(weather);
}
constexpr float WeatherGuardOffset(float offset,bool patrol){return patrol?offset*0.5f:offset;}
constexpr float WeatherGuardStep(float step,bool patrol){return patrol&&step>16.f?16.f:step;}
static_assert(WeatherGuardPatrol(ERole::Guard,EWeather::Storm,true));
static_assert(WeatherGuardPatrol(ERole::Guard,EWeather::Snow,true));
static_assert(!WeatherGuardPatrol(ERole::Citizen,EWeather::Storm,true));
static_assert(!WeatherGuardPatrol(ERole::Guard,EWeather::Clear,true));
static_assert(!WeatherGuardPatrol(ERole::Guard,EWeather::Snow,false));
static_assert(WeatherGuardOffset(-65.f,true)==-32.5f&&WeatherGuardOffset(45.f,false)==45.f);
static_assert(WeatherGuardStep(32.f,true)==16.f&&WeatherGuardStep(32.f,false)==32.f);
// Try a shallow lateral detour after a blocked direct step, alternating
// sides with a direct retry between detours. Never add another trace.
constexpr int RoutineRetryCount(int Count){return Count<0?1:Count>=6?1:Count+1;}
constexpr float RoutineRetryAngle(int Count,unsigned Hash){
 if(Count<1||Count>6||Count%2==0)return 0.f;
 const float Angle=Count==5?65.f:40.f;
 const bool Left=((unsigned(Count/2)+Hash%2u)%2u)==0u;
 return Left?Angle:-Angle;
}
static_assert(RoutineRetryAngle(1,0)==40.f&&RoutineRetryAngle(3,0)==-40.f);
constexpr float RegionalRoutineStepLimit(ERegionalRoutine Routine){
 return Routine==ERegionalRoutine::CautiousWork?16.f:32.f;
}
constexpr bool RegionalAllowsSocial(int Danger){return Danger<65||Danger>100;}
static_assert(RegionalRoutine(ERole::Guard,65,true)==ERegionalRoutine::GuardWatch,"Guard watch");
static_assert(RegionalRoutine(ERole::Citizen,65,true)==ERegionalRoutine::ReturnHome,"Civilian shelter");
static_assert(RegionalRoutine(ERole::Merchant,65,true)==ERegionalRoutine::CautiousWork,"Trade retained");
static_assert(RegionalRoutine(ERole::Scout,65,false)==ERegionalRoutine::Normal,"Protected residents");
static_assert(RegionalRoutine(ERole::Guard,64,true)==ERegionalRoutine::GuardWatch,"Watch through recovery");
static_assert(RegionalRoutine(ERole::Citizen,64,true)==ERegionalRoutine::CautiousWork,"Gradual civilian recovery");
static_assert(RegionalRoutine(ERole::Merchant,35,true)==ERegionalRoutine::CautiousWork,"Cautious trade");
static_assert(RegionalRoutine(ERole::Guard,34,true)==ERegionalRoutine::Normal,"Calm recovery");
static_assert(RegionalRoutine(ERole::Citizen,-1,true)==ERegionalRoutine::Normal,"Unknown danger");
static_assert(RegionalRoutine(ERole::Guard,101,true)==ERegionalRoutine::Normal,"Invalid danger");
static_assert(StepRegionalPressure(58,true)==60,"Pressure cap");
static_assert(StepRegionalPressure(1,false)==0,"Pressure decay");
static_assert(RegionalDanger(60,0)==100&&RegionalDanger(0,5)==0,"Danger bounds");
static_assert(RegionalDanger(0,6)==-1,"Invalid dungeon count");
static_assert(ReactiveEncounter(EEvent::Merchant,EWeather::Clear,70,0)==EEvent::Patrol,"High pressure patrol");
static_assert(ReactiveEncounter(EEvent::Monster,EWeather::Clear,10,5)==EEvent::Merchant,"Liberated region trade");
static_assert(ReactiveEncounter(EEvent::Monster,EWeather::Storm,10,5)==EEvent::Rescue,"Weather priority");
// Encounter expiry is deliberately paused while a player is actively
// speaking with its visitor or fighting its nearby monster. No actor Tick,
// extra timers, quest state or immortal crowd of world events is required.
inline bool ShouldRetireAmbient(float now,float expiresAt,bool conversationActive,
                                bool monsterBattleActive) {
 return std::isfinite(now)&&std::isfinite(expiresAt)&&now>=expiresAt
      &&!conversationActive&&!monsterBattleActive;
}
constexpr bool MayEncounter(int region,bool sanctuary,bool nearRoad,bool inMenu,bool eventAlive){
 return region>=0&&region<6&&!sanctuary&&nearRoad&&!inMenu&&!eventAlive;
}
static_assert(ResidentWindowIndex(std::numeric_limits<int>::max(),1,80)==48,"Cursor arithmetic must not overflow");
static_assert(WeatherFor(5,std::numeric_limits<int>::max())==WeatherFor(5,std::numeric_limits<int>::max()%LunarSurgeCycle),"Weather cycle arithmetic must not overflow");
constexpr bool ValidLunarSurgeSchedule(){
 int Counts[RegionCount]{};
 for(int P=0;P<LunarSurgeCycle;++P){
  int Active=0;
  for(int Z=0;Z<RegionCount;++Z)if(LunarSurgeActive(Z,P)){
   ++Counts[Z];++Active;
   if(WeatherFor(Z,P)!=EWeather::Storm)return false;
  }
  if(Active>1)return false;
 }
 for(int Count:Counts)if(Count!=1)return false;
 return true;
}
static_assert(ValidLunarSurgeSchedule(),"One bounded surge per region per cycle");
static_assert(!LunarSurgeActive(-1,11)&&!LunarSurgeActive(6,11)&&!LunarSurgeActive(0,-1));
static_assert(LunarSurgeActive(0,11)&&LunarSurgeActive(5,71)&&LunarSurgeActive(0,83));
static_assert(!LunarSurgeActive(0,10)&&!LunarSurgeActive(0,12));
static_assert(EncounterFor(5,std::numeric_limits<int>::max())==EncounterFor(5,std::numeric_limits<int>::max()%5),"Encounter cycle arithmetic must not overflow");
static_assert(ResidentWindowCount(0)==0,"Empty resident registry");
static_assert(ResidentWindowCount(8)==8,"Small settlement pulse");
static_assert(ResidentWindowCount(80)==20,"Large settlement pulse");
static_assert(ResidentWindowIndex(60,19,80)==79,"Final resident in a pulse");
static_assert(ResidentWindowIndex(60,20,80)==0,"Registry wrap");
static_assert(ResidentWindowIndex(0,0,0)==-1,"No empty modulo");
static_assert(RegionFromWorldX(20249.998f)==5&&RegionFromWorldX(-0.001f)==2);
static_assert(RegionFromWorldX(6749.9995f)==3&&RegionFromWorldX(13500.f)==5);
static_assert(EscortArrivalEligible(std::numeric_limits<int>::max(),std::numeric_limits<int>::max()));
static_assert(DeliveredSupplyPressure(std::numeric_limits<int>::min())==0);
static_assert(RegionFromWorldX(0.f)==3,"World region mapping");
static_assert(ActivityFor(ERole::Merchant,0,EWeather::Storm)==EActivity::Shelter,"Weather routines");
static_assert(!MayEncounter(2,true,true,false,false),"Sanctuary is safe");
// Cross-system regression contract: corruption must decay with progress,
// preserve normal danger after liberation, and never exceed danger bounds.
constexpr bool LunarDangerRegression(){
 for(int Region=0;Region<RegionCount;++Region){
  for(int Pressure=0;Pressure<=60;++Pressure){
   for(int Victories=0;Victories<=5;++Victories){
    const int Danger=RegionalLunarDanger(Region,Pressure,Victories);
    if(Danger<RegionalDanger(Pressure,Victories)||Danger>100)return false;
    if(Victories==5&&Danger!=RegionalDanger(Pressure,Victories))return false;
    if(Victories<5&&RegionalLunarDanger(Region,Pressure,Victories+1)>Danger)return false;
    if(Pressure<60&&RegionalLunarDanger(Region,Pressure+1,Victories)<Danger)return false;
   }
  }
 }
 return true;
}
static_assert(LunarDangerRegression(),"Lunar danger bounds, recovery and monotonicity");
// A severe impact can push trade and resident activity across existing
// safety thresholds without introducing extra event slots or NPC routines.
static_assert(!CanStartSupplyCaravan(EEvent::Merchant,EWeather::Clear,
 RegionalLunarDanger(5,0,0),false));
static_assert(CanStartSupplyCaravan(EEvent::Merchant,EWeather::Clear,
 RegionalLunarDanger(5,0,1),false));
static_assert(ReactiveEncounter(EEvent::Merchant,EWeather::Clear,
 RegionalLunarDanger(5,5,0),0)==EEvent::Patrol);
static_assert(RegionalRoutine(ERole::Citizen,RegionalLunarDanger(5,5,0),true)
 ==ERegionalRoutine::ReturnHome);
static_assert(RegionalRoutine(ERole::Citizen,RegionalLunarDanger(5,5,5),true)
 ==ERegionalRoutine::Normal);
static_assert(ReactiveEncounter(EEvent::Monster,EWeather::Storm,
 RegionalLunarDanger(5,0,5),5)==EEvent::Rescue);
} // namespace MoonfallLivingSimulation
