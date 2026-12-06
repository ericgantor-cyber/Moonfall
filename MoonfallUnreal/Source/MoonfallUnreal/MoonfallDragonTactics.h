#pragma once
#include "MoonfallDragonProfiles.h"
#include "MoonfallDragonPopulation.h"
namespace MoonfallDragonTactics {
using namespace MoonfallDragons;
struct FTactics {
 float CircleSeconds,HoverSeconds,GroundSeconds,Altitude,Radius,FlightSpeed,GroundSpeed,Recovery,PreferredRange;
 bool Aggressive;
};
inline constexpr FTactics Tactics[]={
 {3,4,15,260,230,280,155,1.6f,170,true}, // blood: aggressive melee
 {6,7,10,390,340,320,100,2.1f,390,false}, // celestial: aerial pressure
 {4,6,13,310,270,255,115,2.0f,360,false}, // abyssal: ranged control
 {3,4,19,230,200,230,125,1.9f,180,true}, // bone: sustained ground combat
 {5,6,11,350,320,310,135,1.7f,330,false}, // eclipse: mobile hunter
 {3,5,16,280,250,285,150,1.7f,190,true}, // infernal: close assault
 {6,6,12,360,310,280,105,2.2f,400,false}, // moon: patient caster
 {5,5,14,320,290,300,130,1.85f,300,false},
 {3,4,17,240,210,250,150,1.8f,185,true},
 {5,6,12,320,285,300,120,2.0f,340,false},
 {4,5,16,260,230,260,140,1.9f,220,true},
 {6,7,11,370,320,310,105,2.25f,410,false},
 {3,4,20,210,180,220,95,2.2f,160,true},
 {4,5,10,390,340,340,145,1.65f,300,false},
 {6,6,12,350,310,320,115,2.0f,360,false},
 {3,5,18,270,245,275,155,1.8f,180,true},
 {4,5,13,260,225,270,135,1.8f,230,false},
 {5,6,15,290,250,260,110,2.1f,330,false},
 {3,4,18,230,200,240,105,2.0f,180,true},
 {6,7,11,350,300,290,110,2.2f,380,false},
 {5,5,13,310,295,310,140,1.8f,320,false},
 {4,5,17,250,220,250,150,1.9f,190,true},
 {3,4,20,210,180,220,95,2.3f,160,true},
 {6,7,10,390,340,325,120,2.1f,410,false},
 {5,6,12,280,240,285,120,2.0f,300,false},
 {3,4,17,230,210,250,150,1.8f,180,true},
 {6,7,10,380,330,320,105,2.15f,390,false},
 {3,4,20,210,180,220,95,2.3f,160,true},
 {4,5,11,390,350,340,140,1.65f,310,false},
 {5,6,15,320,285,295,145,1.8f,210,true},
 {4,5,12,260,225,265,135,1.85f,230,false},
 {5,6,11,350,300,325,140,1.75f,320,false},
 {3,4,18,230,200,235,105,2.2f,170,true},
 {3,5,17,250,220,255,150,1.85f,185,true},
 {4,5,16,280,240,275,145,1.9f,205,true},
 {6,7,10,390,340,335,115,2.0f,400,false},
 {4,6,19,290,270,255,110,2.3f,350,false},
 {6,6,12,370,320,315,130,2.1f,380,false},
 {4,5,12,260,225,265,135,1.85f,230,false},
 {3,4,16,280,250,295,150,1.7f,180,true},
 {5,6,13,320,270,280,110,2.05f,360,false},
 {3,4,20,210,180,225,100,2.25f,165,true},
 {4,5,17,240,220,250,155,1.85f,190,true},
 {6,7,10,390,340,335,120,2.0f,390,false},
 {6,6,11,370,320,315,110,2.2f,410,false},
 {4,6,17,290,260,270,145,1.9f,220,true}
};
constexpr const FTactics* Get(int Id){return Profile(Id)?&Tactics[Id]:nullptr;}
// Temperament is derived from stable regional slot, not frame RNG or save changes.
// Named legacy encounters retain their exact species baseline.
enum class ETemperament { Baseline, Relentless, Skydancer, Sentinel, Stalker };
constexpr ETemperament Temperament(int Species,int PopulationId){
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 if(D.Id<0||D.Species!=Species)return ETemperament::Baseline;
 return static_cast<ETemperament>(1+D.Slot%4);
}
constexpr float Bounded(float V,float Low,float High){return V<Low?Low:V>High?High:V;}
constexpr FTactics Individual(int Species,int PopulationId){
 const auto* Base=Get(Species);
 if(!Base)return {};
 auto T=*Base;
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Relentless:
  T.CircleSeconds-=1;T.GroundSeconds+=3;T.GroundSpeed+=12;T.Recovery-=.15f;T.PreferredRange-=25;T.Aggressive=true;break;
 case ETemperament::Skydancer:
  T.CircleSeconds+=1;T.HoverSeconds+=1;T.GroundSeconds-=2;T.Altitude+=20;T.Radius+=20;T.FlightSpeed+=12;T.Aggressive=false;break;
 case ETemperament::Sentinel:
  T.GroundSeconds+=2;T.GroundSpeed-=10;T.PreferredRange+=35;T.Recovery+=.15f;T.Aggressive=false;break;
 case ETemperament::Stalker:
  T.CircleSeconds+=.5f;T.HoverSeconds-=.5f;T.Radius-=15;T.FlightSpeed+=10;T.PreferredRange-=15;break;
 default:return T;
 }
 T.CircleSeconds=Bounded(T.CircleSeconds,3,7);T.HoverSeconds=Bounded(T.HoverSeconds,4,8);
 T.GroundSeconds=Bounded(T.GroundSeconds,10,23);T.Altitude=Bounded(T.Altitude,200,400);
 T.Radius=Bounded(T.Radius,180,350);T.FlightSpeed=Bounded(T.FlightSpeed,200,350);
 T.GroundSpeed=Bounded(T.GroundSpeed,90,170);T.Recovery=Bounded(T.Recovery,1.5f,2.5f);
 T.PreferredRange=Bounded(T.PreferredRange,150,450);
 return T;
}
constexpr float OrbitOffset(int Species,int PopulationId){
 return Temperament(Species,PopulationId)==ETemperament::Baseline?0.f:float(PopulationId%17)*.3696f;
}
// A continuous orbit never asks the dragon to travel faster than its flight speed.
inline double OrbitAngle(int Species,int PopulationId,double Seconds){
 if(!Get(Species)||!std::isfinite(Seconds)||Seconds<0.0)return 0.0;
 const auto T=Individual(Species,PopulationId);
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const bool Reverse=D.Id>=0&&D.Species==Species&&(D.Slot/4)%2!=0;
 const double Rate=Bounded(.75f*T.FlightSpeed/T.Radius,.35f,.8f)*(Reverse?-1.0:1.0);
 return std::fmod(Seconds*Rate+double(Species)*.7+OrbitOffset(Species,PopulationId),6.283185307179586);
}
// Shift a combat orbit toward an observed target. The entire orbit remains
// inside the flight leash; idle flights stay centered on the roost.
inline float CombatOrbitAdvance(int Species,int PopulationId,float Horizontal,bool Tracking){
 if(!Tracking||!std::isfinite(Horizontal)||Horizontal<0.f)return 0.f;
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline)return 0.f;
 const auto T=Individual(Species,PopulationId);
 const float Limit=Kind==ETemperament::Stalker?500.f:Kind==ETemperament::Skydancer?425.f:Kind==ETemperament::Relentless?350.f:200.f;
 return Bounded(Horizontal-T.Radius,0.f,Bounded(1050.f-T.Radius,0.f,Limit));
}
// Hover toward a reachable target instead of waiting above the roost indefinitely.
inline float HoverAdvance(int Species,int PopulationId,float Horizontal){
 if(!Get(Species)||!std::isfinite(Horizontal)||Horizontal<0.f||Temperament(Species,PopulationId)==ETemperament::Baseline)return 0.f;
 const auto T=Individual(Species,PopulationId);
 return Bounded(Horizontal-T.PreferredRange,0.f,450.f);
}
// Local, bounded flight avoidance. Only attempted after a direct sweep
// makes no progress; committed attacks never use these alternative paths.
struct FFlightDetour {float Side,Up;};
inline FFlightDetour FlightDetour(int Species,int PopulationId,EFlightMode Mode,float Delta,int Attempt){
 if(Temperament(Species,PopulationId)==ETemperament::Baseline||!std::isfinite(Delta)||Delta<=0.f||
    (Mode!=EFlightMode::Circling&&Mode!=EFlightMode::Hovering&&Mode!=EFlightMode::TakingOff&&Mode!=EFlightMode::Landing)||
    Attempt<0||Attempt>=3)return {};
 const float Budget=Individual(Species,PopulationId).FlightSpeed*Bounded(Delta,0.f,.1f);
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const float Sign=D.Slot%2==0?1.f:-1.f;
 if(Attempt==0)return {0.f,Budget};
 return {Budget*.8f*Sign*(Attempt==1?1.f:-1.f),Budget*.6f};
}
// Retain lateral escape routes at the altitude ceiling.
inline FFlightDetour LimitDetourClimb(FFlightDetour Step,float Height){
 if(!std::isfinite(Height)||Height>500.f||Height<0.f)return {};
 Step.Up=Bounded(Step.Up,0.f,500.f-Height);
 return Step;
}
inline bool ReachedFlightHeight(float Height,float Desired){
 return std::isfinite(Height)&&std::isfinite(Desired)&&Desired>0.f&&Height>=Desired*.75f;
}
inline bool AbortLowFlight(EFlightMode Mode,float Height,float Desired,float Elapsed,float Normal){
 return (Mode==EFlightMode::TakingOff||Mode==EFlightMode::Circling||Mode==EFlightMode::Hovering)&&
  !ReachedFlightHeight(Height,Desired)&&std::isfinite(Elapsed)&&std::isfinite(Normal)&&Normal>0.f&&Elapsed>=Normal+2.f;
}
// Only count failed commanded motion, not deliberate hovering or windups.
inline float FlightBlockedSince(float Now,float Previous,float Requested,float Actual){
 if(!std::isfinite(Now)||!std::isfinite(Requested)||!std::isfinite(Actual)||Now<0.f||Requested<=1.f||Actual<0.f||Actual>=.5f)return -1.f;
 return std::isfinite(Previous)&&Previous>=0.f&&Previous<=Now?Previous:Now;
}
inline bool AbortBlockedFlight(int Species,int PopulationId,EFlightMode Mode,float Now,float Since){
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline||!std::isfinite(Now)||!std::isfinite(Since)||Since<0.f||Now<Since||
    (Mode!=EFlightMode::TakingOff&&Mode!=EFlightMode::Circling&&Mode!=EFlightMode::Hovering))return false;
 const float Delay=Kind==ETemperament::Skydancer?3.f:Kind==ETemperament::Stalker?2.5f:2.f;
 return Now-Since>=Delay;
}
inline bool SafeFlightDetour(float Horizontal,float Height){
 return std::isfinite(Horizontal)&&std::isfinite(Height)&&Horizontal>=0.f&&Horizontal<=1050.f&&Height>=0.f&&Height<=500.f;
}
constexpr float DiveSpeed(int Species,int PopulationId){
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Relentless:return 720.f;
 case ETemperament::Skydancer:return 760.f;
 case ETemperament::Sentinel:return 600.f;
 case ETemperament::Stalker:return 700.f;
 default:return 650.f;
 }
}
inline float DiveDuration(int Species,int PopulationId,float Distance){
 if(!Get(Species)||!std::isfinite(Distance)||Distance<0.f)return 0.f;
 if(Temperament(Species,PopulationId)==ETemperament::Baseline)return 2.f;
 return Bounded(Distance/DiveSpeed(Species,PopulationId)+.25f,.75f,2.5f);
}
constexpr float Duration(const FTactics& T,EFlightMode Mode){
 return Mode==EFlightMode::Circling?T.CircleSeconds:Mode==EFlightMode::Hovering?T.HoverSeconds:Mode==EFlightMode::Grounded?T.GroundSeconds:3.f;
}
// A genuine posture break interrupts flight without imposing a health phase.
// Ground hold only prevents takeoff; it does not restrict ground combat.
struct FPostureLanding {float GroundHold;};
constexpr FPostureLanding PostureLanding(int Species,int PopulationId){
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Relentless:return {5.f};
 case ETemperament::Skydancer:return {6.f};
 case ETemperament::Sentinel:return {8.f};
 case ETemperament::Stalker:return {7.f};
 default:return {};
 }
}
inline bool HoldGround(float Now,float Until,bool ForcedLanding){
 return ForcedLanding||(std::isfinite(Now)&&std::isfinite(Until)&&Now>=0.f&&Now<Until);
}
// Only forced descent can continue during a posture stun. No attacks or
// ground movement are permitted by this exception.
constexpr bool CanDescendDuringStagger(EFlightMode Mode,bool ForcedLanding){
 return ForcedLanding&&Mode==EFlightMode::Landing;
}
inline float ExtendRecovery(float Existing,float Now,float Seconds){
 if(!std::isfinite(Now)||Now<0.f||!std::isfinite(Seconds)||Seconds<0.f)return Existing;
 const float End=Now+Seconds;
 if(!std::isfinite(End))return Existing;
 return !std::isfinite(Existing)||Existing<End?End:Existing;
}
// Adaptive, recurring flight decisions. Never interrupt a committed attack.
// Timers remain the baseline, with bounded extensions or early transitions.
inline bool ReadyToChangeMode(int Species,int PopulationId,EFlightMode Mode,float Elapsed,float Horizontal,bool Visible,bool Reachable){
 if(!Get(Species)||!std::isfinite(Elapsed)||Elapsed<0.f||Mode==EFlightMode::Landing)return false;
 const auto T=Individual(Species,PopulationId);
 const auto Kind=Temperament(Species,PopulationId);
 const float Normal=Duration(T,Mode);
 if(Kind==ETemperament::Baseline||!Visible||!std::isfinite(Horizontal)||Horizontal<0.f)return Elapsed>=Normal;
 if(Mode==EFlightMode::Grounded){
  // Close-range fighters stay down longer; airborne hunters leave unreachable fights sooner.
  if(Horizontal<=T.PreferredRange&&Reachable&&(Kind==ETemperament::Relentless||Kind==ETemperament::Sentinel))
   return Elapsed>=Normal+(Kind==ETemperament::Relentless?4.f:2.f);
  if(Horizontal>550.f&&!Reachable&&(Kind==ETemperament::Skydancer||Kind==ETemperament::Stalker))
   return Elapsed>=Normal*.65f;
 }
 if(Mode==EFlightMode::Circling&&Reachable&&Horizontal<=400.f)
  return Elapsed>=Normal*.75f;
 if(Mode==EFlightMode::Hovering){
  if(Horizontal<=150.f&&(Kind==ETemperament::Relentless||Kind==ETemperament::Sentinel))
   return Elapsed>=Normal*.75f;
  if(Horizontal>300.f&&Reachable&&Kind==ETemperament::Skydancer)
   return Elapsed>=Normal+2.f;
 }
 return Elapsed>=Normal;
}
// Sustained failed ground movement may justify a new aerial approach, but
// only when no attack can reach and ordinary grounding restrictions allow it.
inline bool EscapeBlockedGround(int Species,int PopulationId,float Now,float BlockedSince,float ModeElapsed,bool Visible,bool Reachable,bool GroundOnly){
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline||!Visible||Reachable||GroundOnly||!std::isfinite(Now)||!std::isfinite(BlockedSince)||!std::isfinite(ModeElapsed)||BlockedSince<0.f||Now<BlockedSince||ModeElapsed<4.f)return false;
 const float Delay=Kind==ETemperament::Skydancer?1.5f:Kind==ETemperament::Stalker?2.f:Kind==ETemperament::Relentless?3.f:4.f;
 return Now-BlockedSince>=Delay;
}
// Landing retries are bounded: home plus eight inner and eight outer pads.
// Approach above a distant pad before descending, avoiding diagonal ground sweeps.
inline constexpr int LandingPads=17;
constexpr int NextLandingPad(int Index){return Index<0||Index>=LandingPads-1?0:Index+1;}
constexpr float LandingRadius(int Index){return Index<=0||Index>=LandingPads?0.f:Index<=8?250.f:450.f;}
constexpr int LandingAngle(int Index){return Index<=0||Index>=LandingPads?0:(Index-1)%8;}
// Pick the nearest authored pad to the current horizontal position. The
// candidate must still pass the engine's terrain and occupancy checks.
inline int PreferredLandingPad(float X,float Y){
 if(!std::isfinite(X)||!std::isfinite(Y)||std::abs(X)>100000.f||std::abs(Y)>100000.f)return 0;
 int Best=0;float BestDistance=X*X+Y*Y;
 for(int I=1;I<LandingPads;++I){
  const float A=float(LandingAngle(I))*3.14159265358979323846f/4.f;
  const float R=LandingRadius(I),DX=X-std::cos(A)*R,DY=Y-std::sin(A)*R;
  const float Distance=DX*DX+DY*DY;
  if(Distance<BestDistance){BestDistance=Distance;Best=I;}
 }
 return Best;
}
// Rank candidate pads by travel cost and useful combat distance, using
// only a remembered target. Exclude pads already rejected by terrain checks.
inline int CombatLandingPad(int Species,int PopulationId,float X,float Y,float TX,float TY,bool Tracking,unsigned Excluded=0u){
 if(!std::isfinite(X)||!std::isfinite(Y)||std::abs(X)>100000.f||std::abs(Y)>100000.f)return -1;
 if(Tracking&&(!std::isfinite(TX)||!std::isfinite(TY)||std::abs(TX)>100000.f||std::abs(TY)>100000.f))Tracking=false;
 const auto T=Individual(Species,PopulationId);
 const auto Kind=Temperament(Species,PopulationId);
 const float Weight=Tracking&&Kind!=ETemperament::Baseline?(Kind==ETemperament::Relentless?.8f:.55f):0.f;
 int Best=-1;float BestScore=0.f;
 for(int I=0;I<LandingPads;++I){
  if(Excluded&(1u<<unsigned(I)))continue;
  const float A=float(LandingAngle(I))*3.14159265358979323846f/4.f;
  const float R=LandingRadius(I),PX=std::cos(A)*R,PY=std::sin(A)*R;
  float Score=std::hypot(X-PX,Y-PY);
  if(Weight>0.f)Score+=Weight*std::abs(std::hypot(TX-PX,TY-PY)-T.PreferredRange);
  if(Best<0||Score<BestScore){Best=I;BestScore=Score;}
 }
 return Best;
}
// Regional landing pads can follow moderate changes in terrain elevation.
// Require a walkable surface and remain within the ground movement envelope.
inline bool ValidLandingSurface(float NormalZ,float FloorOffset,bool Regional){
 return std::isfinite(NormalZ)&&std::isfinite(FloorOffset)&&NormalZ>=.7f&&NormalZ<=1.f&&std::abs(FloorOffset)<=(Regional?100.f:35.f);
}
// Check support around the pad, not only its center. This rejects ledges
// and small isolated surfaces while accepting moderately uneven ground.
inline bool LandingFootprintSupport(float NormalZ,float NeighborOffset){
 return std::isfinite(NormalZ)&&std::isfinite(NeighborOffset)&&NormalZ>=.7f&&NormalZ<=1.f&&std::abs(NeighborOffset)<=45.f;
}
constexpr float LandingProbeDepth(bool Regional){return Regional?220.f:160.f;}
// Radial warnings follow the regional dragon's current ground clearance.
constexpr float RingWarningZ(float ActorZ,float HomeZ,bool Regional,bool Debug){
 return (Regional?ActorZ:HomeZ)-(Debug?55.f:95.f);
}
inline float LandingClearance(float Horizontal,float HeightAbovePad){
 if(!std::isfinite(Horizontal)||!std::isfinite(HeightAbovePad)||Horizontal<=30.f)return 0.f;
 return Bounded(HeightAbovePad,150.f,400.f);
}
inline bool SupportedLanding(float NormalZ,float Clearance){
 return std::isfinite(NormalZ)&&std::isfinite(Clearance)&&NormalZ>=.7f&&NormalZ<=1.f&&Clearance>=65.f&&Clearance<=125.f;
}
// Follow supported terrain gradually rather than walking at the roost's height.
struct FGroundAdjustment {bool Valid;float Vertical;};
inline FGroundAdjustment FollowGround(float NormalZ,float Clearance,float Horizontal,float RelativeHeight){
 if(!std::isfinite(NormalZ)||!std::isfinite(Clearance)||!std::isfinite(Horizontal)||!std::isfinite(RelativeHeight)||
    NormalZ<.7f||NormalZ>1.f||Horizontal<=0.f||Horizontal>20.f||Clearance<65.f||Clearance>125.f)return {};
 const float Limit=Bounded(Horizontal*.7f,0.f,12.f);
 const float Vertical=Bounded(100.f-Clearance,-Limit,Limit);
 if(!SupportedLanding(NormalZ,Clearance+Vertical)||std::abs(RelativeHeight+Vertical)>240.f)return {};
 return {true,Vertical};
}
// Positive radial distance closes the gap; negative retreats. Lateral movement
// is limited to recovery windows, so it never postpones a ready attack.
struct FGroundStep {float Radial,Lateral;};
inline FGroundStep GroundStep(int Species,int PopulationId,float Distance,float Delta,bool Recovering){
 if(!Get(Species)||!std::isfinite(Distance)||!std::isfinite(Delta)||Distance<0.f||Delta<=0.f)return {};
 const auto T=Individual(Species,PopulationId);
 const auto Kind=Temperament(Species,PopulationId);
 const float Budget=T.GroundSpeed*Bounded(Delta,0.f,.1f);
 if(Distance>T.PreferredRange+30.f)return {Bounded(Distance-T.PreferredRange,0.f,Budget),0.f};
 if(!Recovering||Distance<1.f||Kind==ETemperament::Baseline||Kind==ETemperament::Relentless)return {};
 if(Kind==ETemperament::Sentinel||Kind==ETemperament::Skydancer){
  const float Minimum=T.PreferredRange*(Kind==ETemperament::Sentinel?.75f:.60f);
  if(Distance<Minimum-20.f)return {-Bounded(Minimum-Distance,0.f,Budget*.65f),0.f};
 }
 if(Kind==ETemperament::Stalker||Kind==ETemperament::Skydancer){
  // Distinct stable orbit direction per pair of regional slots.
  const auto D=MoonfallDragonPopulation::Get(PopulationId);
  const float Side=(D.Slot/4)%2==0?1.f:-1.f;
  return {0.f,Side*Budget*(Kind==ETemperament::Stalker?.7f:.45f)};
 }
 return {};
}
// When a visible target is vertically out of reach and no move fits,
// probe sideways for supported approaches rather than stand in place.
// Existing attack-ready and pursuit behavior takes priority.
inline FGroundStep ElevationSearchStep(int Species,int PopulationId,FGroundStep Normal,float Distance,float Height,float Delta,bool Reachable,float Now){
 if(Temperament(Species,PopulationId)==ETemperament::Baseline||Reachable||!std::isfinite(Distance)||!std::isfinite(Height)||!std::isfinite(Delta)||!std::isfinite(Now)||Now<0.f||
    Distance<1.f||std::abs(Height)<=85.f||Delta<=0.f||std::abs(Normal.Radial)+std::abs(Normal.Lateral)>.01f)return Normal;
 const auto T=Individual(Species,PopulationId);
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 // Alternate search directions every two seconds, staggered by individual.
 const float Phase=std::fmod(Now+float(D.Slot%4),4.f);
 const float Sign=Phase<2.f?1.f:-1.f;
 const float Budget=T.GroundSpeed*Bounded(Delta,0.f,.1f);
 return {Budget*.35f,Sign*Budget*.8f};
}
// Alternate a blocked ground step by sixty degrees to either side, retaining
// its original horizontal budget. Retreats still retreat and strafes still strafe.
inline FGroundStep GroundAlternative(int Species,int PopulationId,FGroundStep Desired,int Attempt,bool Wide=false){
 if(!Get(Species)||!std::isfinite(Desired.Radial)||!std::isfinite(Desired.Lateral)||Attempt<0||Attempt>2)return {};
 if(Attempt==0)return Desired;
 if(Temperament(Species,PopulationId)==ETemperament::Baseline)return {};
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const float Sin=.8660254038f*(D.Slot%2==0?1.f:-1.f)*(Attempt==1?1.f:-1.f);
 const float Cos=Wide?-.5f:.5f;
 return {Desired.Radial*Cos-Desired.Lateral*Sin,Desired.Radial*Sin+Desired.Lateral*Cos};
}
// Regional dragons remember a real sighting for a temperament-specific interval.
// No save changes, global tracking, or omniscient pursuit through walls.
constexpr float SearchSeconds(int Species,int PopulationId){
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Relentless:return 6.f;
 case ETemperament::Skydancer:return 4.f;
 case ETemperament::Sentinel:return 3.f;
 case ETemperament::Stalker:return 7.f;
 default:return 0.f;
 }
}
inline bool RemembersTarget(int Species,int PopulationId,float Now,float LastSeen,bool InTerritory){
 const float Window=SearchSeconds(Species,PopulationId);
 return InTerritory&&Window>0.f&&std::isfinite(Now)&&std::isfinite(LastSeen)&&LastSeen>=0.f&&Now>=LastSeen&&Now-LastSeen<Window;
}
// Once the last observed position is reached, investigate nearby sectors.
 // Never derive these offsets from an unseen player's current position.
struct FSearchPoint {float X,Y;};
inline FSearchPoint SearchPoint(int Species,int PopulationId,float Elapsed){
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline||!std::isfinite(Elapsed)||Elapsed<0.f||Elapsed>=SearchSeconds(Species,PopulationId))return {};
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const float Radius=Kind==ETemperament::Sentinel?65.f:Kind==ETemperament::Stalker?125.f:Kind==ETemperament::Relentless?95.f:80.f;
 const unsigned Sector=unsigned(Elapsed/1.5f);
 const unsigned Direction=(unsigned(D.Slot)%8u+Sector*2u)%8u;
 const float Angle=float(Direction)*3.14159265358979323846f/4.f;
 return {Radius*std::cos(Angle),Radius*std::sin(Angle)};
}
// Idle awareness differs by temperament. Close proximity can reveal a target
// from any direction, but a visibility trace is still required by the caller.
struct FAwareness {float Range,NearRange,FacingDot;};
constexpr FAwareness Awareness(int Species,int PopulationId){
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Relentless:return {1000.f,300.f,-.25f};
 case ETemperament::Skydancer:return {1150.f,275.f,-.35f};
 case ETemperament::Sentinel:return {850.f,350.f,-.15f};
 case ETemperament::Stalker:return {1250.f,325.f,-.5f};
 default:return {1400.f,1400.f,-1.f};
 }
}
inline bool CanNotice(int Species,int PopulationId,float Distance,float FacingDot,bool Alert){
 if(!std::isfinite(Distance)||Distance<0.f||!std::isfinite(FacingDot)||FacingDot< -1.f||FacingDot>1.f)return false;
 if(Alert||Temperament(Species,PopulationId)==ETemperament::Baseline)return true;
 const auto A=Awareness(Species,PopulationId);
 return Distance<=A.NearRange||(Distance<=A.Range&&FacingDot>=A.FacingDot);
}
// Direct damage raises suspicion without providing the attacker's position.
constexpr float DamageAlertSeconds(int Species,int PopulationId){
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Relentless:return 3.5f;
 case ETemperament::Skydancer:return 3.f;
 case ETemperament::Sentinel:return 4.f;
 case ETemperament::Stalker:return 5.f;
 default:return 0.f;
 }
}
inline bool DamageAlertActive(int Species,int PopulationId,float Now,float Until){
 return DamageAlertSeconds(Species,PopulationId)>0.f&&std::isfinite(Now)&&std::isfinite(Until)&&Now>=0.f&&Now<Until;
}
// Only aerial hunter temperaments take idle flights. A finite schedule
// prevents repeated takeoff loops, and combat overrides ambient behavior.
struct FIdleFlight {float Interval,Duration;};
constexpr FIdleFlight IdleFlight(int Species,int PopulationId){
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Skydancer:return {45.f,10.f};
 case ETemperament::Stalker:return {60.f,8.f};
 default:return {};
 }
}
inline bool StartIdleFlight(int Species,int PopulationId,float Now,float ReadyAt,bool Tracking,bool GroundOnly,bool NearRoost){
 const auto Plan=IdleFlight(Species,PopulationId);
 return Plan.Duration>0.f&&!Tracking&&!GroundOnly&&NearRoost&&std::isfinite(Now)&&std::isfinite(ReadyAt)&&ReadyAt>=0.f&&Now>=ReadyAt;
}
// Feeding uses real consumable world actors. Original grounded bosses and
// unnumbered profile dragons use a separate lair meal plan without changing combat.
enum class EFood { Meat, Fish, Essence };
struct FFeeding {float Interval,Duration,HealFraction; EFood Preferred;};
constexpr FFeeding Feeding(int Species,int PopulationId){
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline)return {};
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const bool Fish=Species==16||Species==30||Species==36||Species==38;
 const bool Essence=Species==1||Species==2||Species==3||Species==7||Species==14||Species==20||Species==25;
 const float Base=Kind==ETemperament::Relentless?75.f:Kind==ETemperament::Stalker?90.f:105.f;
 return {Base+float(D.Slot%11)*2.f,Kind==ETemperament::Sentinel?4.f:3.f,.03f,Fish?EFood::Fish:Essence?EFood::Essence:EFood::Meat};
}
// Map original dragon identities to diets without changing their combat profile IDs.
constexpr int LegacyFeedingSpecies(int LegacyId){
 return LegacyId==0?16:LegacyId==1?18:LegacyId==2?5:LegacyId==3?27:LegacyId==4?1:-1;
}
constexpr FFeeding EncounterFeeding(int Species){
 if(!Profile(Species))return {};
 const bool Fish=Species==16||Species==30||Species==36||Species==38;
 const bool Essence=Species==1||Species==2||Species==3||Species==7||Species==14||Species==20||Species==25;
 return {120.f+float(Species%5)*5.f,4.f,.03f,Fish?EFood::Fish:Essence?EFood::Essence:EFood::Meat};
}
inline bool EncounterMealAllowed(float Now,float Due,float HeroDistance,float HomeDistance,bool Threat,bool Grounded){
 return std::isfinite(Now)&&std::isfinite(Due)&&std::isfinite(HeroDistance)&&std::isfinite(HomeDistance)&&Due>=0.f&&Now>=Due&&HeroDistance>1800.f&&HomeDistance>=0.f&&HomeDistance<=350.f&&!Threat&&Grounded;
}
inline float EncounterMealHealing(float Health,float Maximum){
 if(!std::isfinite(Health)||!std::isfinite(Maximum)||Health<=0.f||Maximum<=Health)return 0.f;
 return Bounded(Maximum-Health,0.f,Maximum*.03f);
}
inline bool Hungry(int Species,int PopulationId,float Now,float Due,bool Threat){
 return Feeding(Species,PopulationId).Interval>0.f&&!Threat&&std::isfinite(Now)&&std::isfinite(Due)&&Due>=0.f&&Now>=Due;
}
inline float FoodScore(int Species,int PopulationId,EFood Food,float Distance){
 if(!std::isfinite(Distance)||Distance<0.f)return 1000000.f;
 return Distance+(Feeding(Species,PopulationId).Preferred==Food?0.f:200.f);
}
// Renewable lair caches are generated only for a hungry active individual.
// The four deterministic candidate offsets do not depend on hidden targets.
struct FFoodSite {float X,Y;};
inline FFoodSite FoodSite(int Species,int PopulationId,unsigned Attempt){
 if(Feeding(Species,PopulationId).Interval<=0.f||Attempt>=4u)return {};
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const float Angle=float((unsigned(D.Slot)%8u+Attempt*2u)%8u)*3.14159265358979323846f/4.f;
 const float Radius=220.f+float(D.Slot%4)*45.f;
 return {Radius*std::cos(Angle),Radius*std::sin(Angle)};
}
inline bool ValidFoodSite(float NormalZ,float Offset){
 return std::isfinite(NormalZ)&&std::isfinite(Offset)&&NormalZ>=.7f&&NormalZ<=1.f&&std::abs(Offset)<=100.f;
}
inline bool MealInReach(float Horizontal,float Vertical,bool Clear){
 return Clear&&std::isfinite(Horizontal)&&std::isfinite(Vertical)&&Horizontal>=0.f&&Horizontal<=140.f&&std::abs(Vertical)<=150.f;
}
inline float MealHealing(int Species,int PopulationId,float Health,float Maximum){
 if(!std::isfinite(Health)||!std::isfinite(Maximum)||Health<=0.f||Maximum<=Health)return 0.f;
 return Bounded(Maximum-Health,0.f,Maximum*Feeding(Species,PopulationId).HealFraction);
}
// Stable local patrols vary by temperament and individual. Combat and search
// always take priority. Patrol waypoints are suggestions, not teleport targets.
struct FPatrolPoint {float X,Y,Wait;};
inline FPatrolPoint PatrolPoint(int Species,int PopulationId,unsigned Index){
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline)return {};
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const float Radius=Kind==ETemperament::Sentinel?180.f:Kind==ETemperament::Stalker?380.f:Kind==ETemperament::Skydancer?300.f:240.f;
 const float Wait=Kind==ETemperament::Sentinel?5.f:Kind==ETemperament::Stalker?2.f:3.f;
 // Four compass points and the roost, staggered across individual dragons.
 const unsigned Slot=Index%5u;
 if(Slot==4u)return {0.f,0.f,Wait+2.f};
 const unsigned Direction=(unsigned(D.Slot)%8u+Slot*2u)%8u;
 const float Angle=float(Direction)*3.14159265358979323846f/4.f;
 return {Radius*std::cos(Angle),Radius*std::sin(Angle),Wait};
}
inline bool CanPatrol(int Species,int PopulationId,bool Engaged,bool Tracking,bool Grounded){
 return Grounded&&!Engaged&&!Tracking&&Temperament(Species,PopulationId)!=ETemperament::Baseline;
}
inline bool PatrolAdvance(float Now,float Deadline,float Distance){
 return std::isfinite(Now)&&std::isfinite(Deadline)&&std::isfinite(Distance)&&Now>=Deadline&&Distance>=0.f&&Distance<=30.f;
}
// Renew a patrol's stall deadline only after measurable improvement over
// its best distance. A separate absolute deadline prevents oscillation loops.
inline float PatrolProgressDeadline(float Now,float BestDistance,float ActualDistance,float Deadline,float HardDeadline){
 if(!std::isfinite(Now)||!std::isfinite(BestDistance)||!std::isfinite(ActualDistance)||!std::isfinite(Deadline)||!std::isfinite(HardDeadline)||
    ActualDistance<0.f||BestDistance<0.f||Now>=HardDeadline||BestDistance-ActualDistance<5.f)return Deadline;
 const float Renewed=Deadline>Now+8.f?Deadline:Now+8.f;
 return Renewed<HardDeadline?Renewed:HardDeadline;
}
// Bounded ground repositioning when cover blocks sight, or when returning home.
inline FGroundStep ObscuredStep(int Species,int PopulationId,float Distance,float Delta,bool Returning,int Attempt){
 if(Temperament(Species,PopulationId)==ETemperament::Baseline||!std::isfinite(Distance)||!std::isfinite(Delta)||Distance<=25.f||Delta<=0.f||Attempt<0||Attempt>2)return {};
 const auto T=Individual(Species,PopulationId);
 const auto D=MoonfallDragonPopulation::Get(PopulationId);
 const float Budget=Bounded(Distance-25.f,0.f,T.GroundSpeed*Bounded(Delta,0.f,.1f)*(Returning?.8f:1.f));
 const float Side=(D.Slot%2==0?1.f:-1.f);
 if(Attempt==0)return {Budget,0.f};
 return {Budget*.6f,Budget*.8f*Side*(Attempt==1?1.f:-1.f)};
}
// Prefer different attack families based on temperament and current range.
constexpr int Preference(int Id,ETemperament Kind,EFlightMode Mode,const FMove* M,float Distance){
 const auto* P=Profile(Id);
 if(!P||!M||Kind==ETemperament::Baseline)return 0;
 if(Mode==EFlightMode::Hovering){
  if(Kind==ETemperament::Skydancer||Kind==ETemperament::Relentless)return M==&P->Flight?3:0;
  return M==&P->Breath?3:0;
 }
 if(Mode!=EFlightMode::Grounded)return 0;
 switch(Kind){
 case ETemperament::Relentless:return Distance<210.f&&M==&Bite?4:Distance<270.f&&M==&Wing?3:0;
 case ETemperament::Skydancer:return M==&Wing?4:M==&P->Breath?2:0;
 case ETemperament::Sentinel:return M->Shape==EShape::Ring&&Distance<260.f?4:M==&P->Breath?3:0;
 case ETemperament::Stalker:return M==&Tail&&Distance<230.f?4:M->Shape==EShape::Line?3:0;
 default:return 0;
 }
}
constexpr float AttackRecovery(int Species,int PopulationId,const FMove* Move){
 const auto T=Individual(Species,PopulationId);
 if(!Move||Temperament(Species,PopulationId)==ETemperament::Baseline)return T.Recovery;
 return Bounded(T.Recovery+(Move->DamageScale>=1.7f?.45f:Move->DamageScale>=1.5f?.25f:0.f),1.5f,3.f);
}
// Predict only from consecutive visible samples. Reject teleport-sized jumps,
// stale observations and implausible movement; never home after telegraphing.
inline bool ValidMotionSample(float Seconds,float Distance){
 return std::isfinite(Seconds)&&std::isfinite(Distance)&&Seconds>=.12f&&Seconds<=.5f&&Distance>=0.f&&Distance<=900.f*Seconds;
}
inline float AimLead(int Species,int PopulationId,const FMove* Move,float Speed,float SampleAge){
 const auto* P=Profile(Species);
 const auto Kind=Temperament(Species,PopulationId);
 if(!P||!Move||Kind==ETemperament::Baseline||!std::isfinite(Speed)||Speed<20.f||Speed>900.f||
    !std::isfinite(SampleAge)||SampleAge<0.f||SampleAge>.5f)return 0.f;
 if(Move!=&P->Breath&&Move!=&P->Flight&&Move->Shape!=EShape::Line)return 0.f;
 const float LeadTime=Kind==ETemperament::Stalker?.32f:Kind==ETemperament::Skydancer?.28f:Kind==ETemperament::Sentinel?.16f:.20f;
 const float Limit=Move==&P->Flight?180.f:Move==&P->Breath?95.f:120.f;
 return Bounded(Speed*LeadTime,0.f,Limit);
}
// Shared attack footprint parameters: damage and warning geometry use the same bounds.
inline constexpr float DiveHalfWidth=120.f;
// Individual dives share their exact corridor with the warning renderer.
// Fly-through hunters can pass a struck target, but never strike it twice.
struct FDiveStyle {float HalfWidth,Overshoot;bool FlyThrough;};
constexpr FDiveStyle DiveStyle(int Species,int PopulationId){
 switch(Temperament(Species,PopulationId)){
 case ETemperament::Relentless:return {135.f,150.f,false};
 case ETemperament::Skydancer:return {105.f,240.f,true};
 case ETemperament::Sentinel:return {145.f,100.f,false};
 case ETemperament::Stalker:return {110.f,200.f,true};
 default:return {DiveHalfWidth,160.f,false};
 }
}
// Resolve the terminal dive height before the attack is telegraphed.
// Never aim below the local surface or force a climb during a dive.
inline float DiveEndHeight(float OriginHeight,float FloorHeight,bool Supported){
 const float Fallback=35.f;
 if(!std::isfinite(OriginHeight)||!std::isfinite(FloorHeight)||!Supported)return Fallback;
 if(FloorHeight< -200.f||FloorHeight>0.f)return Fallback;
 const float Desired=FloorHeight+135.f;
 if(Desired>OriginHeight-30.f)return Fallback;
 return Desired;
}
inline bool DiveFinished(const FDiveStyle& Style,bool Blocked,bool Hit,float Remaining){
 return Blocked||!std::isfinite(Remaining)||Remaining<=15.f||(Hit&&!Style.FlyThrough);
}
// A successful uninterrupted fly-through can lead into another airborne pass,
// but never indefinitely. Touchdown replenishes this single extra pass.
inline bool CanClimbAfterDive(int Species,int PopulationId,bool UsedPass,bool Blocked,bool GroundOnly,bool Visible,float Remaining){
 return DiveStyle(Species,PopulationId).FlyThrough&&!UsedPass&&!Blocked&&!GroundOnly&&Visible&&
   std::isfinite(Remaining)&&Remaining>=0.f&&Remaining<=15.f;
}
inline constexpr float LineHalfWidth=100.f;
inline constexpr float GroundConeCos=.5f;
// Regional tail sweeps cover the rear half of the body, not a full circle.
// Wing and bite remain forward-aimed; temperament adjusts their cone widths.
constexpr EShape MeleeShape(int Species,int PopulationId,const FMove* Move){
 return Move==&Tail&&Temperament(Species,PopulationId)!=ETemperament::Baseline?EShape::Cone:Move?Move->Shape:EShape::Ring;
}
constexpr float MeleeConeCos(int Species,int PopulationId,const FMove* Move){
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline)return GroundConeCos;
 if(Move==&Tail)return 0.f;
 if(Move==&Bite)return Kind==ETemperament::Relentless?.45f:.65f;
 if(Move==&Wing)return Kind==ETemperament::Skydancer?.2f:.35f;
 return GroundConeCos;
}
inline int PositionPreference(const FMove* Move,float FacingDot){
 if(!std::isfinite(FacingDot)||FacingDot< -1.f||FacingDot>1.f)return 0;
 if(Move==&Tail)return FacingDot<=0.f?16:0;
 if(Move==&Wing)return std::abs(FacingDot)<.55f?10:0;
 if(Move==&Bite)return FacingDot>=.55f?8:0;
 return 0;
}
// Once warned, finish the original move even if the player ducks behind
// cover. Impact still requires visibility; leaving the territory cancels it.
inline bool FinishCommittedWarning(int Species,int PopulationId,EFlightMode Mode,EFlightMode Committed,float Deadline,bool Engaged){
 return Temperament(Species,PopulationId)!=ETemperament::Baseline&&Engaged&&Mode==Committed&&
   (Mode==EFlightMode::Grounded||Mode==EFlightMode::Hovering)&&std::isfinite(Deadline)&&Deadline>=0.f;
}
inline bool GroundFootprint(const FMove& Move,float Distance,float Horizontal,float Forward,float Lateral,float Dot,int Species=-1,int PopulationId=-1){
 if(!std::isfinite(Distance)||!std::isfinite(Horizontal)||!std::isfinite(Forward)||!std::isfinite(Lateral)||!std::isfinite(Dot)||
    Distance<0.f||Horizontal<0.f||Lateral<0.f||!std::isfinite(Move.Reach)||Move.Reach<=0.f||Distance>Move.Reach)return false;
 const auto Shape=MeleeShape(Species,PopulationId,&Move);
 if(Shape==EShape::Ring||Horizontal<=.001f)return true;
 if(Shape==EShape::Cone)return Dot>=MeleeConeCos(Species,PopulationId,&Move);
 if(Shape==EShape::Line)return Forward>=0.f&&Lateral<=LineHalfWidth;
 return false;
}
// Independent move-family cooldowns survive takeoff, landing and interrupted windups.
inline constexpr unsigned FamilyBasic=1u,FamilyBreath=2u,FamilyDive=4u,FamilyPower=8u,AllFamilies=15u;
constexpr unsigned AttackFamily(int Species,const FMove* Move){
 const auto* P=Profile(Species);
 if(!P||!Move)return 0u;
 if(Move==&P->Breath)return FamilyBreath;
 if(Move==&P->Flight)return FamilyDive;
 if(Move==&Advanced[Species].Cataclysm||Move==&Advanced[Species].Apocalypse)return FamilyPower;
 return FamilyBasic;
}
// Temperament-specific anticipation is fixed at commitment, not changed
// mid-windup. Heavy attacks never receive shorter warnings.
constexpr float AttackWindup(int Species,int PopulationId,const FMove* Move){
 const auto* P=Profile(Species);
 if(!P||!Move)return 0.f;
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline)return Move->Windup;
 if(AttackFamily(Species,Move)==FamilyPower||Move==&P->Signature)
  return Move->Windup+(Kind==ETemperament::Sentinel?.25f:.12f);
 float Offset=0.f;
 if(Kind==ETemperament::Relentless)Offset=Move==&Bite||Move==&Wing?-.15f:.05f;
 else if(Kind==ETemperament::Skydancer)Offset=Move==&P->Flight||Move==&Wing?-.12f:.10f;
 else if(Kind==ETemperament::Sentinel)Offset=.15f;
 else if(Kind==ETemperament::Stalker)Offset=Move==&Tail||Move==&P->Breath?-.10f:.10f;
 return Bounded(Move->Windup+Offset,1.1f,Move->Windup+.25f);
}
constexpr float FamilyCooldown(int Species,int PopulationId,unsigned Family){
 const auto Kind=Temperament(Species,PopulationId);
 if(Kind==ETemperament::Baseline)return 0.f;
 if(Family==FamilyBreath)return Kind==ETemperament::Sentinel?5.f:6.f;
 if(Family==FamilyDive)return Kind==ETemperament::Skydancer?6.f:8.f;
 if(Family==FamilyPower)return Kind==ETemperament::Relentless?10.f:12.f;
 return 0.f;
}
struct FFamilyRecovery {
 float BreathAt=-1.f,DiveAt=-1.f,PowerAt=-1.f;
 unsigned Available(float Now) const {
  if(!std::isfinite(Now)||Now<0.f)return 0u;
  return FamilyBasic|(Now>=BreathAt?FamilyBreath:0u)|(Now>=DiveAt?FamilyDive:0u)|(Now>=PowerAt?FamilyPower:0u);
 }
 // Sustained attacks finish their family cooldown after actual completion.
 // Interrupted windups still retain their original commitment deadline.
 void Finish(int Species,int PopulationId,unsigned Family,float Now){
  if(!std::isfinite(Now)||Now<0.f)return;
  const float Cooldown=FamilyCooldown(Species,PopulationId,Family);
  if(Cooldown<=0.f)return;
  if(Family==FamilyBreath)BreathAt=ExtendRecovery(BreathAt,Now,Cooldown);
  if(Family==FamilyDive)DiveAt=ExtendRecovery(DiveAt,Now,Cooldown);
  if(Family==FamilyPower)PowerAt=ExtendRecovery(PowerAt,Now,Cooldown);
 }
 void Commit(int Species,int PopulationId,const FMove* Move,float Now){
  if(!Move||!std::isfinite(Now)||Now<0.f)return;
  const unsigned Family=AttackFamily(Species,Move);
  const float Cooldown=FamilyCooldown(Species,PopulationId,Family);
  if(Cooldown<=0.f)return;
  const float End=Now+AttackWindup(Species,PopulationId,Move)+Cooldown;
  if(!std::isfinite(End))return;
  if(Family==FamilyBreath&&End>BreathAt)BreathAt=End;
  if(Family==FamilyDive&&End>DiveAt)DiveAt=End;
  if(Family==FamilyPower&&End>PowerAt)PowerAt=End;
 }
};
// Three committed moves, shared across flight modes. Identical breath slots
// map to the same key, so changing mode cannot erase recent attack history.
constexpr unsigned MoveKey(int Species,const FMove* M){
 const auto* P=Profile(Species);
 if(!P||!M)return 0u;
 return M==&Bite?1u:M==&Tail?2u:M==&Wing?3u:M==&P->Breath?4u:M==&P->Flight?5u:
 M==&P->Signature?6u:M==&Advanced[Species].Cataclysm?7u:M==&Advanced[Species].Apocalypse&&Advanced[Species].bHasApocalypse?8u:0u;
}
constexpr unsigned RememberMove(unsigned History,unsigned Key){
 return Key>=1u&&Key<=8u?((History<<4u)|Key)&0xfffu:History&0xfffu;
}
constexpr int HistoryPenalty(unsigned History,unsigned Key){
 if(Key<1u||Key>8u)return 0;
 return ((History&15u)==Key?24:0)+((History>>4u&15u)==Key?9:0)+((History>>8u&15u)==Key?4:0);
}
// Three resolved geometric outcomes: four-bit move key and one miss bit.
// Interrupted moves are excluded; contact does not imply damage penetrated defense.
constexpr unsigned RememberOutcome(unsigned History,unsigned Key,bool Contact){
 return Key>=1u&&Key<=8u?((History<<5u)|Key|(Contact?0u:16u))&0x7fffu:History&0x7fffu;
}
constexpr int MissPenalty(unsigned History,unsigned Key){
 if(Key<1u||Key>8u)return 0;
 int Penalty=0;
 for(unsigned I=0;I<3u;++I){
  const unsigned Entry=(History>>(5u*I))&31u;
  if((Entry&15u)==Key){
   if(!(Entry&16u))break;
   Penalty+=I==0?18:I==1?10:5;
  }
 }
 return Penalty;
}
// Choose only a reachable move; avoid repeating a committed move if another
// fits. A fixed candidate budget means no per-frame allocation or RNG loop.
// Grounded physical strikes have finite vertical reach. Spells and
// aerial abilities retain their existing three-dimensional range tests.
inline bool VerticalReach(int Species,int PopulationId,EFlightMode Mode,const FMove* Move,float Height){
 if(!Move||!std::isfinite(Height))return false;
 if(Mode!=EFlightMode::Grounded||Temperament(Species,PopulationId)==ETemperament::Baseline)return true;
 const float Limit=Move==&Bite?120.f:Move==&Tail?85.f:Move==&Wing?150.f:2000.f;
 return std::abs(Height)<=Limit;
}
inline int Pick(int Id,EFlightMode Mode,float Distance,unsigned Cursor,int Previous,int PopulationId=-1,unsigned AvailableFamilies=AllFamilies,unsigned RecentMoves=0u,float FacingDot=2.f,unsigned Outcomes=0u,float Height=0.f) {
 if(!Get(Id)||!std::isfinite(Distance)||Distance<0.f)return -1;
 const auto T=Individual(Id,PopulationId);
 const auto Kind=Temperament(Id,PopulationId);
 const unsigned N=Mode==EFlightMode::Hovering?2u:Mode==EFlightMode::Grounded?7u:0u;
 const auto* Last=Previous>=0&&unsigned(Previous)<N?BehaviorMove(Id,Mode,unsigned(Previous)):nullptr;
 int Best=-1,BestScore=-1000;
 for(unsigned I=0;I<N;++I) {
  const unsigned Slot=(Cursor+I)%N;
  const auto* M=BehaviorMove(Id,Mode,Slot);
  if(!M||Distance>M->Reach-20.f||!(AvailableFamilies&AttackFamily(Id,M))||!VerticalReach(Id,PopulationId,Mode,M,Height))continue;
  if(Kind!=ETemperament::Baseline&&Mode==EFlightMode::Grounded&&M==&Tail&&FacingDot>0.f&&FacingDot<=1.f)continue;
  int Score=0;
  if(M==Last)Score-=100;
  if(int(Slot)==Previous)Score-=1;
  if(Kind!=ETemperament::Baseline)Score+=Preference(Id,Kind,Mode,M,Distance)-int(I)-HistoryPenalty(RecentMoves,MoveKey(Id,M))-MissPenalty(Outcomes,MoveKey(Id,M))+(Mode==EFlightMode::Grounded?PositionPreference(M,FacingDot):0);
  const bool Melee=M==&Bite||M==&Tail||M==&Wing;
  if(Mode==EFlightMode::Grounded&&Distance<185.f&&Melee)Score+=T.Aggressive?4:2;
  if(Mode==EFlightMode::Grounded&&Distance>300.f&&!Melee)Score+=3;
  if(Score>BestScore){BestScore=Score;Best=int(Slot);}
 }
 return Best;
}
constexpr bool Valid(){
 for(const auto& T:Tactics)
  if(T.CircleSeconds<3||T.HoverSeconds<4||T.GroundSeconds<10||T.Altitude<200||T.Altitude>400||
     T.Radius<180||T.Radius>350||T.FlightSpeed<200||T.FlightSpeed>350||T.GroundSpeed<90||
     T.GroundSpeed>170||T.Recovery<1.5f||T.Recovery>2.5f||T.PreferredRange<150||T.PreferredRange>450)return false;
 return true;
}
static_assert(sizeof(Tactics)/sizeof(Tactics[0])==Count&&Valid(),"Bounded dragon tactical profiles");
}
