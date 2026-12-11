#pragma once
#include "MoonfallLunarRuntimePolicy.h"
// Lightweight six-region living-world policy. Pure engine-free C++17.
#include <cmath>
#include <limits>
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
constexpr EWeather WeatherFor(int region,int phase) {
 if(region<0||region>=6||phase<0)return EWeather::Clear;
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
constexpr bool ValidWeather(EWeather w){return static_cast<int>(w)>=0&&static_cast<int>(w)<=static_cast<int>(EWeather::Ash);}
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
  // Spend only on development actually delivered, including at the cap.
  const int Budget=S.Reserves>=70?4:2;
  const int Room=100-S.Development;
  const int Build=Budget<Room?Budget:Room;
  S.Development+=Build;
  S.Reserves-=Build;
 }
 return S;
}
// Adjacent settlements exchange surplus using a single immutable snapshot
// and bounded donor/recipient budgets. No player wallet or treaty changes.
struct FCivicNetwork { FCivicGrowth Regions[RegionCount]{}; };
constexpr FCivicNetwork ExchangeCivicReserves(FCivicNetwork State,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount]){
 for(int Z=0;Z<RegionCount;++Z)if(!ValidCivicGrowth(State.Regions[Z])||Danger[Z]<0||Danger[Z]>100||
     static_cast<int>(Weather[Z])<0||static_cast<int>(Weather[Z])>static_cast<int>(EWeather::Ash))return State;
 const FCivicNetwork Before=State;
 for(int Z=0;Z<RegionCount-1;++Z){
  if(Danger[Z]>=65||Danger[Z+1]>=65||Severe(Weather[Z])||Severe(Weather[Z+1]))continue;
  const int A=Before.Regions[Z].Reserves,B=Before.Regions[Z+1].Reserves;
  const int Donor=A>=65&&B<=35?Z:B>=65&&A<=35?Z+1:-1;
  if(Donor<0)continue;
  const int Recipient=Donor==Z?Z+1:Z;
  const int Available=State.Regions[Donor].Reserves-60;
  const int Need=40-State.Regions[Recipient].Reserves;
  const int Units=Available<Need?Available:Need;
  const int Transfer=Units<0?0:Units>5?5:Units;
  State.Regions[Donor].Reserves-=Transfer;
  State.Regions[Recipient].Reserves+=Transfer;
 }
 return State;
}
constexpr int CivicGrowthTier(int Development);
constexpr int CivicHouseholdCapacity(int Tier);
// Statistical migration only: no named resident or family is moved or removed.
// Snapshot destinations and sources; each source can send at most one household.
constexpr FCivicNetwork MigrateCivicHouseholds(FCivicNetwork State,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount]){
 for(int Z=0;Z<RegionCount;++Z)if(!ValidCivicGrowth(State.Regions[Z])||Danger[Z]<0||Danger[Z]>100||
     static_cast<int>(Weather[Z])<0||static_cast<int>(Weather[Z])>static_cast<int>(EWeather::Ash))return State;
 const FCivicNetwork Before=State;
 for(int Z=0;Z<RegionCount;++Z){
  const auto Source=Before.Regions[Z];
  const int Capacity=CivicHouseholdCapacity(CivicGrowthTier(Source.Development));
  if(Source.Households<=1||Severe(Weather[Z])||
     !(Danger[Z]>=65||Source.Reserves<20||Source.Households>Capacity))continue;
  int Best=-1,BestScore=-1;
  for(int N=Z-1;N<=Z+1;N+=2){
   if(N<0||N>=RegionCount||Danger[N]>=50||Severe(Weather[N])||Weather[N]==EWeather::Ash)continue;
   const auto Dest=Before.Regions[N];
   const int DestCapacity=CivicHouseholdCapacity(CivicGrowthTier(Dest.Development));
   if(Dest.Reserves<35||State.Regions[N].Households>=DestCapacity||Dest.Households>=DestCapacity)continue;
   const int Score=Dest.Reserves+Dest.Development-Danger[N];
   if(Score>BestScore){Best=N;BestScore=Score;}
  }
  if(Best>=0&&State.Regions[Z].Households>1){
   --State.Regions[Z].Households;++State.Regions[Best].Households;
  }
 }
 return State;
}
constexpr FCivicNetwork StepCivicNetwork(FCivicNetwork State,const int (&Danger)[RegionCount],const EWeather (&Weather)[RegionCount],const int (&Strain)[RegionCount]){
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
  if(S.Households<Capacity&&S.Reserves>=70&&Danger[Z]<35&&!Severe(Weather[Z])&&Weather[Z]!=EWeather::Ash){
   ++S.Households;S.Reserves-=10;
  }
 }
 return MigrateCivicHouseholds(State,Danger,Weather);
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
 return Version==1?ValidCivicRecord(Record):Version==2&&Record>=0&&Record<CivicRecordStride*(CivicHouseholdsMax+1);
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
// One step per elapsed hour, capped to a month of bounded work.
constexpr int OfflineCivicHourCap=30*24;
constexpr int OfflineCivicSteps(long long Saved,long long Now){
 if(!ValidCivicUtc(Saved)||!ValidCivicUtc(Now)||Now<=Saved)return 0;
 const auto Hours=(Now-Saved)/3600;
 return Hours>OfflineCivicHourCap?OfflineCivicHourCap:static_cast<int>(Hours);
}
// Never move the durable timestamp backwards when the system clock changes.
constexpr long long CivicSaveTimestamp(long long Previous,long long Now){
 if(!ValidCivicUtc(Now)|| (Previous!=0&&!ValidCivicUtc(Previous)))return 0;
 return Previous>Now?Previous:Now;
}
struct FOfflineCivicConditions { EWeather Weather=EWeather::Clear; int Danger=40,Strain=25; };
constexpr FOfflineCivicConditions OfflineCivicConditions(int Region,long long Hour){
 if(Region<0||Region>=RegionCount||Hour<0||Hour>CivicMaxUtc/3600)return {};
 // Repeatable regional cycles, not fabricated combat victories or actual NPC activity.
 const int Day=static_cast<int>((Hour/24)%7);
 const int Shift=static_cast<int>(Hour%24);
 const auto Weather=WeatherFor(Region,static_cast<int>((Hour+Hour/24)%6));
 const bool Disruption=(Day+Region*2)%7==0&&Shift>=18;
 const int Danger=Disruption?65:30+((Day+Region)%5)*5;
 const int Strain=Disruption?65:15+((Day+Region*2)%5)*5+(Severe(Weather)?10:0);
 return {Weather,Danger,Strain};
}
constexpr FCivicGrowth CatchUpCivicGrowth(FCivicGrowth S,int Region,long long Saved,long long Now){
 if(!ValidCivicGrowth(S)||Region<0||Region>=RegionCount)return S;
 const int Steps=OfflineCivicSteps(Saved,Now);
 for(int I=0;I<Steps;++I){
  const auto C=OfflineCivicConditions(Region,Saved/3600+I+1);
  S=StepCivicGrowth(S,C.Weather,C.Danger,C.Strain);
 }
 return S;
}
constexpr FCivicNetwork CatchUpCivicGrowthNetwork(FCivicNetwork State,long long Saved,long long Now){
 for(int Z=0;Z<RegionCount;++Z)if(!ValidCivicGrowth(State.Regions[Z]))return State;
 const int Steps=OfflineCivicSteps(Saved,Now);
 for(int I=0;I<Steps;++I){
  int Danger[RegionCount]{},Strain[RegionCount]{};
  EWeather Weather[RegionCount]{};
  for(int Z=0;Z<RegionCount;++Z){
   const auto C=OfflineCivicConditions(Z,Saved/3600+I+1);
   Danger[Z]=C.Danger;Strain[Z]=C.Strain;Weather[Z]=C.Weather;
  }
  State=StepCivicNetwork(State,Danger,Weather,Strain);
 }
 return State;
}
static_assert(CivicSaveTimestamp(7200,3600)==7200&&CivicSaveTimestamp(0,3600)==3600);
static_assert(OfflineCivicConditions(0,18).Danger==65);
static_assert(PackCivicGrowth({100,100})==10200&&UnpackCivicGrowth(10200).Reserves==100);
static_assert(OfflineCivicSteps(3600,7199)==0&&OfflineCivicSteps(3600,7200)==1);
static_assert(OfflineCivicSteps(3600,360000)==99&&OfflineCivicSteps(3600,9999999)==OfflineCivicHourCap&&OfflineCivicSteps(7200,3600)==0);
static_assert(StepCivicGrowth({20,50},EWeather::Clear,40,0).Development==22);
static_assert(StepCivicGrowth({20,50},EWeather::Storm,80,0).Development==18);
static_assert(CivicGrowthTier(34)==0&&CivicGrowthTier(35)==1&&CivicGrowthTier(85)==3);
static_assert(!ShouldAdvanceCivicGrowth(-1,5)&&ShouldAdvanceCivicGrowth(5,6));

// A nocturnal road hunter uses the existing monster slot, never an extra
// spawn. Civilian events, weather rescues and liberated regions stay intact.
struct FRoadMonsterProfile {float Health=35.f;float Damage=4.f;bool Nocturnal=false;bool LunarTouched=false;int LunarStage=0;};
constexpr bool RoadNight(int Minute){return Minute>=0&&Minute<1440&&(Minute<360||Minute>=1200);}
constexpr FRoadMonsterProfile RoadMonsterProfile(int Minute,EWeather Weather,int Danger,int Victories){
 if(!RoadNight(Minute)||!ValidWeather(Weather)||Severe(Weather)||Danger<0||Danger>100||Victories<0||Victories>=5)return {};
 return Danger>=65?FRoadMonsterProfile{45.f,5.f,true}:FRoadMonsterProfile{42.f,4.5f,true};
}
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
// Absolute corruption stages: touched, claimed, moon-broken.
constexpr int LunarMutationStage(int Corruption){
 return Corruption<1||Corruption>20?0:Corruption<=5?1:Corruption<=12?2:3;
}
static_assert(LunarMutationStage(0)==0&&LunarMutationStage(1)==1&&LunarMutationStage(5)==1);
static_assert(LunarMutationStage(6)==2&&LunarMutationStage(12)==2&&LunarMutationStage(13)==3);
static_assert(LunarMutationStage(20)==3&&LunarMutationStage(21)==0&&LunarMutationStage(-1)==0);
// Cross-region regression: every valid campaign progressively weakens
// corruption, never increases it, and fully restores the region at five wins.
constexpr bool AllLunarProgressionValid(){
 for(int Region=0;Region<RegionCount;++Region){
  int Previous=LunarCorruption(Region,0);
  if(Previous<=0||Previous>20)return false;
  for(int Wins=1;Wins<=5;++Wins){
   const int Current=LunarCorruption(Region,Wins);
   if(Current<0||Current>=Previous||LunarMutationStage(Current)>LunarMutationStage(Previous))return false;
   Previous=Current;
  }
  if(Previous!=0)return false;
 }
 return true;
}
static_assert(AllLunarProgressionValid());

// Steady cosmetic strengths, never used for damage, defense or visibility gates.
struct FLunarSurface {float Tint,Veins,Emission;};
constexpr FLunarSurface LunarSurface(int Stage){
 return Stage==1?FLunarSurface{.30f,.18f,.10f}:
        Stage==2?FLunarSurface{.65f,.42f,.22f}:
        Stage==3?FLunarSurface{.85f,.70f,.35f}:FLunarSurface{0.f,0.f,0.f};
}
static_assert(LunarSurface(0).Tint==0.f&&LunarSurface(-1).Veins==0.f&&LunarSurface(4).Emission==0.f);
static_assert(LunarSurface(1).Veins<LunarSurface(2).Veins&&LunarSurface(2).Veins<LunarSurface(3).Veins);
static_assert(LunarSurface(1).Emission<LunarSurface(2).Emission&&LunarSurface(2).Emission<LunarSurface(3).Emission);
static_assert(LunarSurface(3).Emission<=.35f&&LunarSurface(3).Tint<=1.f);
// Optional one-shot environmental voices: night only, quiet roads only.
constexpr int LunarAmbientGap(int Corruption,int Minute,EWeather Weather){
 if(!RoadNight(Minute)||!ValidWeather(Weather)||Severe(Weather))return 0;
 const int Stage=LunarMutationStage(Corruption);
 return MoonfallLunarRuntime::AmbientGapForStage(Stage);
}
static_assert(LunarAmbientGap(5,0,EWeather::Clear)==90);
static_assert(LunarAmbientGap(12,1200,EWeather::Fog)==60);
static_assert(LunarAmbientGap(20,359,EWeather::Rain)==40);
static_assert(LunarAmbientGap(20,360,EWeather::Clear)==0);
static_assert(LunarAmbientGap(20,0,EWeather::Storm)==0);
static_assert(LunarAmbientGap(0,0,EWeather::Clear)==0);
static_assert(LunarAmbientGap(-1,0,EWeather::Clear)==0);
// Subtle, steady regional lighting: retain weather identity and brightness.
 // Severe weather owns its original tint. Invalid or liberated regions are neutral.
 constexpr float LunarWeatherTintWeight(int Corruption,EWeather Weather){
  if(!ValidWeather(Weather)||Severe(Weather))return 0.f;
  const int Stage=LunarMutationStage(Corruption);
  return Stage==1?.08f:Stage==2?.16f:Stage==3?.24f:0.f;
 }
 static_assert(LunarWeatherTintWeight(1,EWeather::Clear)==.08f);
 static_assert(LunarWeatherTintWeight(12,EWeather::Fog)==.16f);
 static_assert(LunarWeatherTintWeight(20,EWeather::Rain)==.24f);
 static_assert(LunarWeatherTintWeight(20,EWeather::Storm)==0.f);
 static_assert(LunarWeatherTintWeight(20,EWeather::Snow)==0.f);
 static_assert(LunarWeatherTintWeight(0,EWeather::Clear)==0.f);
 static_assert(LunarWeatherTintWeight(-1,EWeather::Clear)==0.f);
 static_assert(LunarWeatherTintWeight(21,EWeather::Clear)==0.f);
// Roadside folklore reflects verified guardian progression, never a new quest
// or a claim that a particular creature is present. Weather/escort instructions
// retain priority over flavour text. Zero means no lunar report.
constexpr int LunarRoadRumorStage(int Region,int Victories,int Danger,EWeather Weather,EEvent Event){
 if(Danger<0||Danger>100||!ValidWeather(Weather)||Severe(Weather)||(Event!=EEvent::Patrol&&Event!=EEvent::Merchant))return 0;
 const int Corruption=LunarCorruption(Region,Victories);
 if(Corruption<0)return 0;
 if(Corruption==0)return 4; // restored roads
 return LunarMutationStage(Corruption);
}
static_assert(LunarRoadRumorStage(5,0,60,EWeather::Clear,EEvent::Patrol)==3);
static_assert(LunarRoadRumorStage(5,2,40,EWeather::Fog,EEvent::Merchant)==2);
static_assert(LunarRoadRumorStage(5,4,20,EWeather::Clear,EEvent::Patrol)==1);
static_assert(LunarRoadRumorStage(5,5,20,EWeather::Clear,EEvent::Merchant)==4);
static_assert(LunarRoadRumorStage(5,0,60,EWeather::Storm,EEvent::Patrol)==0);
static_assert(LunarRoadRumorStage(5,0,60,EWeather::Clear,EEvent::Rescue)==0);
static_assert(LunarRoadRumorStage(5,0,-1,EWeather::Clear,EEvent::Patrol)==0);
static_assert(LunarRoadRumorStage(-1,0,60,EWeather::Clear,EEvent::Patrol)==0);
static_assert(LunarRoadRumorStage(5,6,60,EWeather::Clear,EEvent::Patrol)==0);
// Existing road monsters absorb residual regional corruption, day or night.
// Guardian victories reduce this bonus; weather and invalid world state
// never grant a bonus. No additional actors, timers or save fields.
constexpr FRoadMonsterProfile LunarRoadMonsterProfile(int Region,int Minute,EWeather Weather,int Danger,int Victories){
 const int Corruption=LunarCorruption(Region,Victories);
 if(Corruption<0||!ValidWeather(Weather))return {};
 auto Profile=RoadMonsterProfile(Minute,Weather,Danger,Victories);
 if(Corruption<=0||Minute<0||Minute>=1440||Severe(Weather)||Danger<0||Danger>100)return Profile;
 Profile.Health+=Corruption*0.5f;
 Profile.Damage+=Corruption*0.05f;
 Profile.LunarTouched=true;
 Profile.LunarStage=LunarMutationStage(Corruption);
 return Profile;
}
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Clear,60,0).Health==45.f);
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Clear,60,0).Damage==5.f);
static_assert(LunarRoadMonsterProfile(5,0,EWeather::Clear,65,0).Health==55.f);
static_assert(LunarRoadMonsterProfile(5,0,EWeather::Clear,65,0).Nocturnal);
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Clear,40,2).Health==41.f);
static_assert(!LunarRoadMonsterProfile(5,720,EWeather::Clear,0,5).LunarTouched);
static_assert(!LunarRoadMonsterProfile(5,720,EWeather::Storm,80,0).LunarTouched);
static_assert(!LunarRoadMonsterProfile(-1,720,EWeather::Clear,60,0).LunarTouched);
static_assert(!LunarRoadMonsterProfile(5,-1,EWeather::Clear,60,0).LunarTouched);
static_assert(!LunarRoadMonsterProfile(5,720,EWeather::Clear,-1,0).LunarTouched);
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Clear,60,0).LunarStage==3);
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Clear,40,2).LunarStage==2);
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Clear,20,4).LunarStage==1);
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Clear,0,5).LunarStage==0);
static_assert(LunarRoadMonsterProfile(5,720,EWeather::Storm,80,0).LunarStage==0);
// Separate ecological monsters from conflict-driven encounters. Do not
// manufacture lunar or nocturnal stats when the regional ledger is unknown.
constexpr FRoadMonsterProfile RoadEncounterMonsterProfile(int Region,int Minute,
 EWeather Weather,int Danger,int Victories,bool Conflict,bool LedgerReady){
 if(!LedgerReady||Conflict||Region<0||Region>=RegionCount||
    Minute<0||Minute>=1440||Danger<0||Danger>100||Victories<0||Victories>5||
    !ValidWeather(Weather))return {};
 return LunarRoadMonsterProfile(Region,Minute,Weather,Danger,Victories);
}
// Flavor clues describe local ecology, not the actual presence of an enemy.
constexpr int LunarTrailClue(int Region,int Victories,int Minute,EWeather Weather,int Danger,EEvent Event){
 if(!RoadNight(Minute)||!ValidWeather(Weather))return 0;
 const int Stage=LunarRoadRumorStage(Region,Victories,Danger,Weather,Event);
 return Stage>=1&&Stage<=3?Stage:0;
}
static_assert(RoadEncounterMonsterProfile(5,0,EWeather::Clear,65,0,false,true).LunarStage==3);
static_assert(!RoadEncounterMonsterProfile(5,0,EWeather::Clear,65,0,true,true).Nocturnal);
static_assert(!RoadEncounterMonsterProfile(5,0,EWeather::Clear,65,0,false,false).LunarTouched);
static_assert(!RoadEncounterMonsterProfile(-1,0,EWeather::Clear,65,0,false,true).Nocturnal);
static_assert(RoadEncounterMonsterProfile(5,0,EWeather::Clear,65,5,false,true).Health==35.f);
static_assert(LunarTrailClue(5,0,1200,EWeather::Fog,50,EEvent::Patrol)==3);
static_assert(LunarTrailClue(5,0,720,EWeather::Fog,50,EEvent::Patrol)==0);
static_assert(LunarTrailClue(5,5,1200,EWeather::Fog,50,EEvent::Patrol)==0);
static_assert(LunarTrailClue(5,0,1200,EWeather::Storm,50,EEvent::Patrol)==0);
static_assert(!ValidWeather(static_cast<EWeather>(-1))&&!ValidWeather(static_cast<EWeather>(6)));
static_assert(LunarAmbientGap(20,0,static_cast<EWeather>(6))==0);
static_assert(LunarWeatherTintWeight(20,static_cast<EWeather>(6))==0.f);
static_assert(LunarRoadRumorStage(5,0,50,static_cast<EWeather>(6),EEvent::Merchant)==0);
static_assert(!LunarRoadMonsterProfile(-1,0,EWeather::Clear,65,0).Nocturnal);
static_assert(!LunarRoadMonsterProfile(5,0,static_cast<EWeather>(6),65,0).LunarTouched);
// Rare named variants replace an existing ordinary lunar encounter, not a
// new spawn. Rotate on the five-phase encounter cycle; no random rerolls on retries.
constexpr bool NamedLunarHorror(int Region,int Phase,int Stage,bool Conflict){
 if(Region<0||Region>=RegionCount||Phase<0||Stage<1||Stage>3||Conflict)return false;
 const int Cadence=Stage==1?8:Stage==2?5:3;
 return ((Phase/5)%Cadence+Region%Cadence)%Cadence==0;
}
// Named variants receive stage-scaled base bonuses in the same spawn slot.
// Reject malformed profiles before applying any reward-bearing identity.
struct FNamedLunarBonus {float Health,Damage;};
constexpr FNamedLunarBonus NamedLunarBonus(int Stage){
 return Stage==1?FNamedLunarBonus{3.f,.25f}:
        Stage==2?FNamedLunarBonus{5.f,.5f}:
        Stage==3?FNamedLunarBonus{8.f,.75f}:FNamedLunarBonus{};
}
static_assert(NamedLunarBonus(1).Health==3.f&&NamedLunarBonus(2).Health==5.f&&NamedLunarBonus(3).Health==8.f);
static_assert(NamedLunarBonus(1).Damage<NamedLunarBonus(2).Damage&&NamedLunarBonus(2).Damage<NamedLunarBonus(3).Damage);
static_assert(NamedLunarBonus(0).Health==0.f&&NamedLunarBonus(4).Damage==0.f);
constexpr const char* LunarHorrorName(int Region){
 switch(Region){
 case 0:return "ASH-VEIL DEVOURER";
 case 1:return "THE HUSHED ONE";
 case 2:return "RIB-SAINT";
 case 3:return "MOONSPLIT HOWLER";
 case 4:return "THE PALE STALKER";
 case 5:return "CROWN OF TEETH";
 default:return "";
 }
}
static_assert(NamedLunarHorror(0,0,1,false)&&!NamedLunarHorror(0,5,1,false));
static_assert(NamedLunarHorror(0,40,1,false)&&NamedLunarHorror(0,25,2,false));
static_assert(NamedLunarHorror(5,5,3,false)&&!NamedLunarHorror(5,10,3,false));
static_assert(!NamedLunarHorror(5,5,3,true)&&!NamedLunarHorror(5,5,0,false));
static_assert(!NamedLunarHorror(-1,0,3,false)&&!NamedLunarHorror(6,0,3,false));
static_assert(!NamedLunarHorror(0,-1,3,false)&&!NamedLunarHorror(0,0,4,false));
static_assert(LunarHorrorName(0)[0]=='A'&&LunarHorrorName(5)[0]=='C'&&LunarHorrorName(6)[0]=='\0');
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
static_assert(WeatherFor(5,std::numeric_limits<int>::max())==WeatherFor(5,std::numeric_limits<int>::max()%6),"Weather cycle arithmetic must not overflow");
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
