#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallInnPolicy.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAINutrition.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDragonHunts.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallCampaignDragonSites.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDragonPopulation.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDragonTactics.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDragonBreath.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDragonLairDesign.h"
#include <cassert>
#include <limits>
#include <iostream>
int main(){
 using namespace MoonfallDragons;
 assert(MoonfallDragonPopulation::Valid());
 assert(MoonfallDragonPopulation::StepRegion(0,-1)==0&&MoonfallDragonPopulation::StepRegion(16,1)==16);
 assert(MoonfallDragonPopulation::PageRows(650.f)==16&&MoonfallDragonPopulation::PageStart(13,5,14)==10);
 assert(MoonfallDragonPopulation::CanRetire(4300.f,400.f,400.f));
 assert(!MoonfallDragonPopulation::CanRetire(4200.f,400.f,400.f)&&!MoonfallDragonPopulation::CanRetire(5000.f,399.f,400.f));
 assert(!MoonfallDragonPopulation::CanRetire(std::numeric_limits<float>::quiet_NaN(),400.f,400.f));
 MoonfallDragonPopulation::FDefeats Population;
 int Total=0;
 for(int R=0;R<MoonfallDragonPopulation::RegionCount;++R){
  const auto& Region=MoonfallDragonPopulation::Regions[R];
  for(int S=0;S<Region.Count;++S){
   const int Id=MoonfallDragonPopulation::IdFor(R,S);
   assert(Id==Total++&&Population.Next(R)==Id);
   const auto D=MoonfallDragonPopulation::Get(Id);
   assert(D.Id==Id&&D.Region==R&&D.Slot==S&&Profile(D.Species));
   assert(!Population.Has(Id)&&Population.Mark(Id)&&Population.Has(Id)&&!Population.Mark(Id));
  }
  assert(Population.Next(R)==-1&&Population.RegionVictories(R)==Region.Count&&Population.Victories()==Total);
 }
 // Every individual uses a stable, bounded temperament; legacy encounters are unchanged.
 using namespace MoonfallDragonTactics;
 int TemperamentCounts[5]{};
 int Pad=0;
 for(int I=1;I<LandingPads;++I){
  Pad=NextLandingPad(Pad);
  assert(Pad==I&&LandingRadius(Pad)==(I<=8?250.f:450.f)&&LandingAngle(Pad)==(I-1)%8);
 }
 assert(NextLandingPad(Pad)==0&&NextLandingPad(-1)==0&&NextLandingPad(100)==0);
 assert(LandingClearance(200.f,20.f)==150.f&&LandingClearance(200.f,500.f)==400.f);
 assert(LandingClearance(30.f,200.f)==0.f&&LandingClearance(0.f,200.f)==0.f);
 assert(LandingClearance(std::numeric_limits<float>::quiet_NaN(),200.f)==0.f);
 assert(SupportedLanding(.7f,65.f)&&SupportedLanding(1.f,125.f));
 assert(!SupportedLanding(.69f,100.f)&&!SupportedLanding(1.f,126.f)&&!SupportedLanding(1.f,64.f));
 assert(!SupportedLanding(std::numeric_limits<float>::quiet_NaN(),100.f));
 for(int Id=0;Id<MoonfallDragonPopulation::Count;++Id){
  const auto D=MoonfallDragonPopulation::Get(Id);
  const auto T=Individual(D.Species,Id);
  const auto Again=Individual(D.Species,Id);
  const auto Base=Individual(D.Species,-1);
  assert(Base.CircleSeconds==Get(D.Species)->CircleSeconds&&Base.Recovery==Get(D.Species)->Recovery);
  assert(Temperament(D.Species,-1)==ETemperament::Baseline&&OrbitOffset(D.Species,-1)==0.f);
  assert(Temperament((D.Species+1)%Count,Id)==ETemperament::Baseline);
  ++TemperamentCounts[int(Temperament(D.Species,Id))];
  assert(T.CircleSeconds>=3&&T.CircleSeconds<=7&&T.HoverSeconds>=4&&T.HoverSeconds<=8);
  assert(T.GroundSeconds>=10&&T.GroundSeconds<=23&&T.Altitude>=200&&T.Altitude<=400);
  assert(T.Radius>=180&&T.Radius<=350&&T.FlightSpeed>=200&&T.FlightSpeed<=350);
  assert(T.GroundSpeed>=90&&T.GroundSpeed<=170&&T.Recovery>=1.5f&&T.Recovery<=2.5f);
  assert(T.PreferredRange>=150&&T.PreferredRange<=450&&T.Recovery==Again.Recovery);
  const double AngleA=OrbitAngle(D.Species,Id,99.99);
  const double AngleB=OrbitAngle(D.Species,Id,100.01);
  assert(std::abs(std::sin(AngleA)-std::sin(AngleB))<.02);
  assert(std::abs(std::cos(AngleA)-std::cos(AngleB))<.02);
  assert(OrbitAngle(D.Species,Id,std::numeric_limits<double>::quiet_NaN())==0.);
  assert(HoverAdvance(D.Species,Id,T.PreferredRange)==0.f);
  assert(HoverAdvance(D.Species,Id,10000.f)==450.f);
  assert(HoverAdvance(D.Species,-1,10000.f)==0.f);
  assert(DiveSpeed(D.Species,Id)>=600.f&&DiveSpeed(D.Species,Id)<=760.f);
  assert(DiveDuration(D.Species,Id,0.f)==.75f&&DiveDuration(D.Species,Id,10000.f)==2.5f);
  assert(DiveDuration(D.Species,-1,500.f)==2.f&&DiveSpeed(D.Species,-1)==650.f);
  assert(DiveDuration(D.Species,Id,-1.f)==0.f);
  const auto Breath=MoonfallDragonBreath::Individual(D.Species,Id);
  const auto Legacy=MoonfallDragonBreath::Individual(D.Species,-1);
  const auto* SpeciesBreath=MoonfallDragonBreath::Get(D.Species);
  assert(SpeciesBreath&&Legacy.Pulses==SpeciesBreath->Pulses&&Legacy.Interval==SpeciesBreath->Interval&&Legacy.ConeCos==SpeciesBreath->ConeCos);
  assert(Breath.Pulses>=3&&Breath.Pulses<=6&&Breath.Interval>=.25f&&Breath.Interval<=.6f);
  assert(Breath.ConeCos>=.4f&&Breath.ConeCos<=.8f&&Breath.TotalScale==Legacy.TotalScale);
  assert(std::abs(MoonfallDragonBreath::PulseScale(Breath)*Breath.Pulses-Legacy.TotalScale)<.0001f);
  assert(MoonfallDragonBreath::Inside(Breath,100.f,300.f,Breath.ConeCos));
  assert(!MoonfallDragonBreath::Inside(Breath,100.f,300.f,Breath.ConeCos-.001f));
  assert(!MoonfallDragonBreath::Inside(Breath,301.f,300.f,1.f));
  const auto Mismatch=MoonfallDragonBreath::Individual((D.Species+1)%Count,Id);
  assert(Mismatch.ConeCos==MoonfallDragonBreath::Get((D.Species+1)%Count)->ConeCos);
  const auto FlightKind=Temperament(D.Species,Id);
  assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Landing,100.f,200.f,true,true));
  assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,-1.f,200.f,true,true));
  assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,std::numeric_limits<float>::quiet_NaN(),200.f,true,true));
  assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,T.GroundSeconds-.01f,100.f,false,true));
  assert(ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,T.GroundSeconds,100.f,false,true));
  assert(ReadyToChangeMode(D.Species,-1,EFlightMode::Grounded,Base.GroundSeconds,100.f,true,true));
  assert(!ReadyToChangeMode(D.Species,-1,EFlightMode::Grounded,Base.GroundSeconds-.01f,900.f,true,false));
  assert(ReadyToChangeMode(D.Species,Id,EFlightMode::Circling,T.CircleSeconds*.75f,300.f,true,true));
  assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Circling,T.CircleSeconds*.75f-.01f,300.f,true,true));
  if(FlightKind==ETemperament::Relentless||FlightKind==ETemperament::Sentinel){
   const float Extended=T.GroundSeconds+(FlightKind==ETemperament::Relentless?4.f:2.f);
   assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,Extended-.01f,100.f,true,true));
   assert(ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,Extended,100.f,true,true));
   assert(ReadyToChangeMode(D.Species,Id,EFlightMode::Hovering,T.HoverSeconds*.75f,100.f,true,true));
  }else{
   assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,T.GroundSeconds*.65f-.01f,900.f,true,false));
   assert(ReadyToChangeMode(D.Species,Id,EFlightMode::Grounded,T.GroundSeconds*.65f,900.f,true,false));
  }
  if(FlightKind==ETemperament::Skydancer){
   assert(!ReadyToChangeMode(D.Species,Id,EFlightMode::Hovering,T.HoverSeconds,400.f,true,true));
   assert(ReadyToChangeMode(D.Species,Id,EFlightMode::Hovering,T.HoverSeconds+2.f,400.f,true,true));
  }
  FFamilyRecovery Families;
  const auto* SpeciesProfile=Profile(D.Species);
  assert(Families.Available(10.f)==AllFamilies);
  Families.Commit(D.Species,Id,&SpeciesProfile->Breath,10.f);
  const float BreathEnd=10.f+AttackWindup(D.Species,Id,&SpeciesProfile->Breath)+FamilyCooldown(D.Species,Id,FamilyBreath);
  assert(!(Families.Available(BreathEnd-.01f)&FamilyBreath));
  assert(Families.Available(BreathEnd)&FamilyBreath);
  assert(Families.Available(10.f)&FamilyDive);
  Families.Commit(D.Species,Id,&SpeciesProfile->Flight,10.f);
  Families.Commit(D.Species,Id,&Advanced[D.Species].Cataclysm,10.f);
  assert(Families.Available(10.f)==FamilyBasic);
  assert(Pick(D.Species,EFlightMode::Hovering,100.f,0,-1,Id,Families.Available(10.f))==-1);
  const int BasicMove=Pick(D.Species,EFlightMode::Grounded,100.f,0,-1,Id,Families.Available(10.f));
  assert(BasicMove>=0&&AttackFamily(D.Species,BehaviorMove(D.Species,EFlightMode::Grounded,unsigned(BasicMove)))==FamilyBasic);
  assert(Families.Available(100.f)==AllFamilies);
  assert(Families.Available(std::numeric_limits<float>::quiet_NaN())==0u);
  FFamilyRecovery LegacyFamilies;
  LegacyFamilies.Commit(D.Species,-1,&SpeciesProfile->Breath,10.f);
  assert(LegacyFamilies.Available(10.f)==AllFamilies);
  assert(GroundFootprint(Bite,100.f,100.f,50.f,86.f,GroundConeCos));
  assert(!GroundFootprint(Bite,100.f,100.f,49.f,87.f,GroundConeCos-.01f));
  assert(!GroundFootprint(Bite,211.f,211.f,211.f,0.f,1.f));
  assert(GroundFootprint(Tail,250.f,250.f,-250.f,0.f,-1.f));
  const FMove Line={"test_line",EShape::Line,1.f,1.5f,600.f};
  assert(GroundFootprint(Line,200.f,200.f,150.f,LineHalfWidth,.75f));
  assert(!GroundFootprint(Line,200.f,200.f,150.f,LineHalfWidth+.01f,.75f));
  assert(!GroundFootprint(Line,100.f,100.f,-100.f,0.f,-1.f));
  assert(!GroundFootprint(Line,std::numeric_limits<float>::quiet_NaN(),100.f,100.f,0.f,1.f));
  assert(DiveHalfWidth>LineHalfWidth);
  assert(ValidMotionSample(.2f,60.f));
  assert(!ValidMotionSample(.1f,60.f)&&!ValidMotionSample(.6f,60.f)&&!ValidMotionSample(.2f,500.f));
  assert(!ValidMotionSample(.2f,std::numeric_limits<float>::quiet_NaN()));
  const auto* AimProfile=Profile(D.Species);
  assert(AimLead(D.Species,Id,&AimProfile->Breath,300.f,.1f)>0.f);
  assert(AimLead(D.Species,Id,&AimProfile->Breath,900.f,.1f)<=95.f);
  assert(AimLead(D.Species,Id,&AimProfile->Flight,900.f,.1f)<=180.f);
  assert(AimLead(D.Species,Id,&AimProfile->Flight,901.f,.1f)==0.f);
  assert(AimLead(D.Species,Id,&AimProfile->Flight,300.f,.51f)==0.f);
  assert(AimLead(D.Species,Id,&AimProfile->Flight,0.f,.1f)==0.f);
  assert(AimLead(D.Species,-1,&AimProfile->Flight,300.f,.1f)==0.f);
  assert(AimLead(D.Species,Id,&Tail,300.f,.1f)==0.f);
  assert(AimLead(D.Species,Id,&Bite,300.f,.1f)==0.f);
  assert(AimLead(D.Species,Id,&AimProfile->Flight,std::numeric_limits<float>::infinity(),.1f)==0.f);
  const auto* HistoryProfile=Profile(D.Species);
  assert(MoveKey(D.Species,&HistoryProfile->Breath)==MoveKey(D.Species,BehaviorMove(D.Species,EFlightMode::Hovering,0)));
  unsigned History=RememberMove(0u,MoveKey(D.Species,&HistoryProfile->Breath));
  assert(HistoryPenalty(History,4u)==24);
  const int AirChoice=Pick(D.Species,EFlightMode::Hovering,100.f,0,-1,Id,AllFamilies,History);
  assert(AirChoice>=0&&BehaviorMove(D.Species,EFlightMode::Hovering,unsigned(AirChoice))==&HistoryProfile->Flight);
  const int LegacyAir=Pick(D.Species,EFlightMode::Hovering,100.f,0,-1,-1,AllFamilies,History);
  assert(LegacyAir==Pick(D.Species,EFlightMode::Hovering,100.f,0,-1,-1));
  History=RememberMove(History,5u);History=RememberMove(History,1u);
  assert(HistoryPenalty(History,4u)==4&&HistoryPenalty(History,5u)==9&&HistoryPenalty(History,1u)==24);
  History=RememberMove(History,2u);
  assert(HistoryPenalty(History,4u)==0&&History<=0xfffu);
  assert(RememberMove(History,0u)==History);
  const int OnlyBreath=Pick(D.Species,EFlightMode::Hovering,100.f,0,-1,Id,FamilyBreath,RememberMove(0u,4u));
  assert(OnlyBreath==0);
  assert(PreferredLandingPad(0.f,0.f)==0);
  assert(PreferredLandingPad(250.f,0.f)==1);
  assert(PreferredLandingPad(450.f,0.f)==9);
  assert(PreferredLandingPad(0.f,450.f)==11);
  assert(PreferredLandingPad(-450.f,0.f)==13);
  assert(PreferredLandingPad(0.f,-450.f)==15);
  assert(PreferredLandingPad(std::numeric_limits<float>::quiet_NaN(),0.f)==0);
  for(int PadIndex=1;PadIndex<LandingPads;++PadIndex){
   const float Angle=float(LandingAngle(PadIndex))*3.14159265358979323846f/4.f;
   const float Radius=LandingRadius(PadIndex);
   assert(PreferredLandingPad(std::cos(Angle)*Radius,std::sin(Angle)*Radius)==PadIndex);
  }
  for(auto AirMode:{EFlightMode::Circling,EFlightMode::Hovering,EFlightMode::TakingOff,EFlightMode::Landing}){
   for(int Attempt=0;Attempt<3;++Attempt){
    const auto Detour=FlightDetour(D.Species,Id,AirMode,1.f,Attempt);
    assert(Detour.Up>0.f&&std::hypot(Detour.Side,Detour.Up)<=T.FlightSpeed*.1f+.001f);
    assert(FlightDetour(D.Species,-1,AirMode,.1f,Attempt).Up==0.f);
   }
   const auto A=FlightDetour(D.Species,Id,AirMode,.1f,1),B=FlightDetour(D.Species,Id,AirMode,.1f,2);
   assert(A.Side==-B.Side&&A.Side!=0.f);
  }
  assert(FlightDetour(D.Species,Id,EFlightMode::Grounded,.1f,0).Up==0.f);
  assert(FlightDetour(D.Species,Id,EFlightMode::Hovering,-1.f,0).Up==0.f);
  assert(FlightDetour(D.Species,Id,EFlightMode::Hovering,.1f,3).Up==0.f);
  assert(SafeFlightDetour(1050.f,500.f)&&!SafeFlightDetour(1051.f,500.f)&&!SafeFlightDetour(100.f,501.f));
  assert(!SafeFlightDetour(100.f,-1.f)&&!SafeFlightDetour(std::numeric_limits<float>::quiet_NaN(),100.f));
  const auto Opening=PostureLanding(D.Species,Id);
  assert(Opening.GroundHold>=5.f&&Opening.GroundHold<=8.f);
  assert(PostureLanding(D.Species,-1).GroundHold==0.f);
  assert(PostureLanding((D.Species+1)%Count,Id).GroundHold==0.f);
  assert(HoldGround(10.f,10.f+Opening.GroundHold,false));
  assert(!HoldGround(10.f+Opening.GroundHold,10.f+Opening.GroundHold,false));
  assert(HoldGround(100.f,-1.f,true));
  assert(!HoldGround(100.f,-1.f,false));
  assert(!HoldGround(std::numeric_limits<float>::quiet_NaN(),100.f,false));
  assert(CanDescendDuringStagger(EFlightMode::Landing,true));
  assert(!CanDescendDuringStagger(EFlightMode::Landing,false));
  assert(!CanDescendDuringStagger(EFlightMode::Grounded,true));
  assert(!CanDescendDuringStagger(EFlightMode::Hovering,true));
  assert(ExtendRecovery(20.f,10.f,2.f)==20.f);
  assert(ExtendRecovery(11.f,10.f,2.f)==12.f);
  assert(ExtendRecovery(-1.f,10.f,2.f)==12.f);
  assert(ExtendRecovery(20.f,10.f,-1.f)==20.f);
  assert(ExtendRecovery(20.f,std::numeric_limits<float>::quiet_NaN(),2.f)==20.f);
  assert(ExtendRecovery(std::numeric_limits<float>::quiet_NaN(),10.f,2.f)==12.f);
  assert(MeleeShape(D.Species,Id,&Tail)==EShape::Cone);
  assert(MeleeShape(D.Species,-1,&Tail)==EShape::Ring);
  assert(GroundFootprint(Tail,100.f,100.f,100.f,0.f,1.f,D.Species,Id));
  assert(!GroundFootprint(Tail,100.f,100.f,-100.f,0.f,-1.f,D.Species,Id));
  assert(GroundFootprint(Tail,100.f,100.f,-100.f,0.f,-1.f,D.Species,-1));
  assert(MeleeConeCos(D.Species,Id,&Wing)<MeleeConeCos(D.Species,Id,&Bite));
  const int Rear=Pick(D.Species,EFlightMode::Grounded,100.f,0,-1,Id,FamilyBasic,0u,-1.f);
  assert(Rear>=0&&BehaviorMove(D.Species,EFlightMode::Grounded,unsigned(Rear))==&Tail);
  for(unsigned Cursor=0;Cursor<7;++Cursor){
   const int Front=Pick(D.Species,EFlightMode::Grounded,100.f,Cursor,-1,Id,FamilyBasic,0u,1.f);
   assert(Front>=0&&BehaviorMove(D.Species,EFlightMode::Grounded,unsigned(Front))!=&Tail);
  }
  assert(PositionPreference(&Wing,0.f)>PositionPreference(&Wing,1.f));
  const auto Uphill=FollowGround(.8f,90.f,10.f,0.f),Downhill=FollowGround(.8f,110.f,10.f,0.f);
  assert(Uphill.Valid&&Uphill.Vertical>0.f&&Uphill.Vertical<=7.f);
  assert(Downhill.Valid&&Downhill.Vertical<0.f&&Downhill.Vertical>=-7.f);
  assert(FollowGround(1.f,100.f,10.f,0.f).Valid&&FollowGround(1.f,100.f,10.f,0.f).Vertical==0.f);
  assert(!FollowGround(.69f,100.f,10.f,0.f).Valid);
  assert(!FollowGround(1.f,50.f,10.f,0.f).Valid&&!FollowGround(1.f,150.f,10.f,0.f).Valid);
  assert(!FollowGround(1.f,90.f,0.f,0.f).Valid&&!FollowGround(1.f,90.f,30.f,0.f).Valid);
  assert(!FollowGround(.8f,90.f,10.f,239.f).Valid);
  assert(!FollowGround(1.f,std::numeric_limits<float>::quiet_NaN(),10.f,0.f).Valid);
  for(float Sign:{-1.f,1.f}){
   const FGroundStep Desired{Sign*10.f,0.f};
   const auto Direct=GroundAlternative(D.Species,Id,Desired,0);
   const auto A=GroundAlternative(D.Species,Id,Desired,1),B=GroundAlternative(D.Species,Id,Desired,2);
   assert(Direct.Radial==Desired.Radial&&Direct.Lateral==0.f);
   assert(A.Radial==Sign*5.f&&B.Radial==A.Radial&&A.Lateral==-B.Lateral);
   assert(std::abs(std::hypot(A.Radial,A.Lateral)-10.f)<.001f);
   assert(GroundAlternative(D.Species,-1,Desired,1).Radial==0.f);
  }
  const auto Strafe=GroundAlternative(D.Species,Id,{0.f,8.f},1);
  assert(Strafe.Lateral==4.f&&std::abs(std::hypot(Strafe.Radial,Strafe.Lateral)-8.f)<.001f);
  assert(GroundAlternative(D.Species,Id,{10.f,0.f},3).Radial==0.f);
  assert(GroundAlternative(D.Species,Id,{std::numeric_limits<float>::quiet_NaN(),0.f},1).Radial==0.f);
  for(auto WindupMode:{EFlightMode::Grounded,EFlightMode::Hovering}){
   for(unsigned Slot=0;Slot<(WindupMode==EFlightMode::Grounded?7u:2u);++Slot){
    const auto* Move=BehaviorMove(D.Species,WindupMode,Slot);
    if(!Move)continue;
    const float Windup=AttackWindup(D.Species,Id,Move);
    assert(Windup>=1.1f&&Windup>=Move->Windup-.151f&&Windup<=Move->Windup+.251f);
    assert(AttackWindup(D.Species,-1,Move)==Move->Windup);
    if(AttackFamily(D.Species,Move)==FamilyPower||Move==&SpeciesProfile->Signature)assert(Windup>=Move->Windup);
    if(AttackFamily(D.Species,Move)!=FamilyBasic){
     FFamilyRecovery Clock;
     Clock.Commit(D.Species,Id,Move,20.f);
     const unsigned Family=AttackFamily(D.Species,Move);
     const float ReadyAt=20.f+Windup+FamilyCooldown(D.Species,Id,Family);
     assert(!(Clock.Available(ReadyAt-.01f)&Family));
     assert(Clock.Available(ReadyAt)&Family);
    }
   }
  }
  assert(AttackWindup(D.Species,Id,nullptr)==0.f);
  float WeightedTotal=0.f;
  for(int Pulse=0;Pulse<Breath.Pulses;++Pulse){
   const float Scale=MoonfallDragonBreath::IndividualPulseScale(D.Species,Id,Breath,Pulse);
   assert(Scale>0.f&&Scale<=MoonfallDragonBreath::PulseScale(Breath)*1.6f);
   WeightedTotal+=Scale;
  }
  assert(std::abs(WeightedTotal-Breath.TotalScale)<.0001f);
  assert(MoonfallDragonBreath::IndividualPulseScale(D.Species,Id,Breath,-1)==0.f);
  assert(MoonfallDragonBreath::IndividualPulseScale(D.Species,Id,Breath,Breath.Pulses)==0.f);
  assert(MoonfallDragonBreath::IndividualPulseScale(D.Species,-1,Legacy,0)==MoonfallDragonBreath::PulseScale(Legacy));
  const float FirstPulse=MoonfallDragonBreath::IndividualPulseScale(D.Species,Id,Breath,0);
  const float LastPulse=MoonfallDragonBreath::IndividualPulseScale(D.Species,Id,Breath,Breath.Pulses-1);
  if(Temperament(D.Species,Id)==ETemperament::Relentless)assert(FirstPulse>LastPulse);
  if(Temperament(D.Species,Id)==ETemperament::Sentinel||Temperament(D.Species,Id)==ETemperament::Stalker)assert(LastPulse>FirstPulse);
  if(Temperament(D.Species,Id)==ETemperament::Skydancer)assert(FirstPulse>MoonfallDragonBreath::IndividualPulseScale(D.Species,Id,Breath,1));
  const auto Dive=DiveStyle(D.Species,Id);
  assert(Dive.HalfWidth>=105.f&&Dive.HalfWidth<=145.f&&Dive.Overshoot>=100.f&&Dive.Overshoot<=240.f);
  assert(Dive.FlyThrough==(Temperament(D.Species,Id)==ETemperament::Skydancer||Temperament(D.Species,Id)==ETemperament::Stalker));
  assert(DiveFinished(Dive,true,false,200.f));
  assert(DiveFinished(Dive,false,false,15.f));
  assert(!DiveFinished(Dive,false,false,15.01f));
  assert(DiveFinished(Dive,false,true,200.f)==!Dive.FlyThrough);
  assert(DiveFinished(Dive,false,false,std::numeric_limits<float>::quiet_NaN()));
  const auto LegacyDive=DiveStyle(D.Species,-1);
  assert(LegacyDive.HalfWidth==DiveHalfWidth&&LegacyDive.Overshoot==160.f&&!LegacyDive.FlyThrough);
  assert(CanClimbAfterDive(D.Species,Id,false,false,false,true,0.f)==Dive.FlyThrough);
  assert(!CanClimbAfterDive(D.Species,Id,true,false,false,true,0.f));
  assert(!CanClimbAfterDive(D.Species,Id,false,true,false,true,0.f));
  assert(!CanClimbAfterDive(D.Species,Id,false,false,true,true,0.f));
  assert(!CanClimbAfterDive(D.Species,Id,false,false,false,false,0.f));
  assert(!CanClimbAfterDive(D.Species,Id,false,false,false,true,15.01f));
  assert(!CanClimbAfterDive(D.Species,-1,false,false,false,true,0.f));
  assert(!CanClimbAfterDive(D.Species,Id,false,false,false,true,std::numeric_limits<float>::quiet_NaN()));
  unsigned Outcomes=RememberOutcome(0u,1u,false);
  assert(MissPenalty(Outcomes,1u)==18&&MissPenalty(Outcomes,2u)==0);
  Outcomes=RememberOutcome(Outcomes,1u,false);
  assert(MissPenalty(Outcomes,1u)==28);
  Outcomes=RememberOutcome(Outcomes,1u,true);
  assert(MissPenalty(Outcomes,1u)==0);
  Outcomes=RememberOutcome(Outcomes,1u,false);
  assert(MissPenalty(Outcomes,1u)==18);
  Outcomes=RememberOutcome(RememberOutcome(RememberOutcome(Outcomes,2u,true),3u,true),4u,true);
  assert(MissPenalty(Outcomes,1u)==0&&Outcomes<=0x7fffu);
  assert(RememberOutcome(Outcomes,0u,false)==Outcomes);
  const int Required=Pick(D.Species,EFlightMode::Hovering,100.f,0,-1,Id,FamilyBreath,0u,2.f,RememberOutcome(0u,4u,false));
  assert(Required>=0&&BehaviorMove(D.Species,EFlightMode::Hovering,unsigned(Required))==&SpeciesProfile->Breath);
  FFamilyRecovery Sustained;
  Sustained.Commit(D.Species,Id,&SpeciesProfile->Breath,10.f);
  Sustained.Finish(D.Species,Id,FamilyBreath,20.f);
  const float BreathReady=20.f+FamilyCooldown(D.Species,Id,FamilyBreath);
  assert(Sustained.BreathAt==BreathReady);
  assert(!(Sustained.Available(BreathReady-.01f)&FamilyBreath));
  assert(Sustained.Available(BreathReady)&FamilyBreath);
  Sustained.Finish(D.Species,Id,FamilyBreath,10.f);
  assert(Sustained.BreathAt==BreathReady);
  Sustained.Finish(D.Species,Id,FamilyDive,20.f);
  assert(Sustained.DiveAt==20.f+FamilyCooldown(D.Species,Id,FamilyDive));
  assert(Sustained.PowerAt==-1.f);
  Sustained.Finish(D.Species,Id,FamilyBasic,30.f);
  Sustained.Finish(D.Species,Id,FamilyBreath,std::numeric_limits<float>::quiet_NaN());
  assert(Sustained.BreathAt==BreathReady);
  FFamilyRecovery LegacySustained;
  LegacySustained.Finish(D.Species,-1,FamilyBreath,20.f);
  assert(LegacySustained.Available(20.f)==AllFamilies);
  const auto CeilingStep=LimitDetourClimb({12.f,9.f},500.f);
  assert(CeilingStep.Side==12.f&&CeilingStep.Up==0.f);
  assert(LimitDetourClimb({12.f,9.f},495.f).Up==5.f);
  assert(LimitDetourClimb({12.f,9.f},501.f).Side==0.f);
  assert(ReachedFlightHeight(225.f,300.f)&&!ReachedFlightHeight(224.f,300.f));
  assert(!ReachedFlightHeight(300.f,0.f));
  assert(!AbortLowFlight(EFlightMode::TakingOff,100.f,300.f,4.99f,3.f));
  assert(AbortLowFlight(EFlightMode::TakingOff,100.f,300.f,5.f,3.f));
  assert(!AbortLowFlight(EFlightMode::Circling,250.f,300.f,5.f,3.f));
  assert(!AbortLowFlight(EFlightMode::Grounded,0.f,300.f,5.f,3.f));
  for(unsigned Index=0;Index<5u;++Index){
   const auto Point=PatrolPoint(D.Species,Id,Index);
   const auto Repeat=PatrolPoint(D.Species,Id,Index+5u);
   assert(Point.X==Repeat.X&&Point.Y==Repeat.Y&&Point.Wait==Repeat.Wait);
   assert(std::hypot(Point.X,Point.Y)<=381.f&&Point.Wait>=2.f&&Point.Wait<=7.f);
   if(Index==4u)assert(Point.X==0.f&&Point.Y==0.f);
  }
  assert(PatrolPoint(D.Species,-1,0u).Wait==0.f);
  assert(CanPatrol(D.Species,Id,false,false,true));
  assert(!CanPatrol(D.Species,Id,true,false,true));
  assert(!CanPatrol(D.Species,Id,false,true,true));
  assert(!CanPatrol(D.Species,Id,false,false,false));
  assert(!CanPatrol(D.Species,-1,false,false,true));
  assert(PatrolAdvance(10.f,10.f,30.f)&&!PatrolAdvance(9.f,10.f,30.f));
  assert(!PatrolAdvance(10.f,10.f,31.f));
  const auto AwarenessProfile=Awareness(D.Species,Id);
  assert(AwarenessProfile.Range>=850.f&&AwarenessProfile.Range<=1250.f);
  assert(CanNotice(D.Species,Id,AwarenessProfile.NearRange,-1.f,false));
  assert(!CanNotice(D.Species,Id,AwarenessProfile.NearRange+.01f,-1.f,false));
  assert(CanNotice(D.Species,Id,AwarenessProfile.Range,AwarenessProfile.FacingDot,false));
  assert(!CanNotice(D.Species,Id,AwarenessProfile.Range+.01f,1.f,false));
  assert(CanNotice(D.Species,Id,1400.f,-1.f,true));
  assert(CanNotice(D.Species,-1,1400.f,-1.f,false));
  assert(!CanNotice(D.Species,Id,std::numeric_limits<float>::quiet_NaN(),1.f,true));
  const float AlertSeconds=DamageAlertSeconds(D.Species,Id);
  assert(AlertSeconds>=3.f&&AlertSeconds<=5.f);
  assert(DamageAlertActive(D.Species,Id,10.f,10.f+AlertSeconds));
  assert(!DamageAlertActive(D.Species,Id,10.f+AlertSeconds,10.f+AlertSeconds));
  assert(!DamageAlertActive(D.Species,-1,10.f,20.f));
  assert(!DamageAlertActive(D.Species,Id,10.f,-1.f));
  assert(!DamageAlertActive(D.Species,Id,std::numeric_limits<float>::quiet_NaN(),20.f));
  assert(DamageAlertSeconds(D.Species,-1)==0.f);
  const auto FirstSearch=SearchPoint(D.Species,Id,0.f);
  const auto NextSearch=SearchPoint(D.Species,Id,1.5f);
  assert(std::hypot(FirstSearch.X,FirstSearch.Y)>=64.f&&std::hypot(FirstSearch.X,FirstSearch.Y)<=126.f);
  assert(std::abs(FirstSearch.X*NextSearch.X+FirstSearch.Y*NextSearch.Y)<.1f);
  assert(SearchPoint(D.Species,Id,SearchSeconds(D.Species,Id)).X==0.f);
  assert(SearchPoint(D.Species,-1,0.f).X==0.f);
  assert(SearchPoint(D.Species,Id,-1.f).Y==0.f);
  assert(SearchPoint(D.Species,Id,std::numeric_limits<float>::quiet_NaN()).Y==0.f);
  const auto Idle=IdleFlight(D.Species,Id);
  const bool AerialHunter=Temperament(D.Species,Id)==ETemperament::Skydancer||Temperament(D.Species,Id)==ETemperament::Stalker;
  assert((Idle.Duration>0.f)==AerialHunter);
  assert(StartIdleFlight(D.Species,Id,60.f,60.f,false,false,true)==AerialHunter);
  assert(!StartIdleFlight(D.Species,Id,59.f,60.f,false,false,true));
  assert(!StartIdleFlight(D.Species,Id,60.f,60.f,true,false,true));
  assert(!StartIdleFlight(D.Species,Id,60.f,60.f,false,true,true));
  assert(!StartIdleFlight(D.Species,Id,60.f,60.f,false,false,false));
  assert(!StartIdleFlight(D.Species,-1,60.f,60.f,false,false,true));
  assert(Idle.Duration<Idle.Interval||Idle.Duration==0.f);
  const float OrbitShift=CombatOrbitAdvance(D.Species,Id,1400.f,true);
  assert(OrbitShift>=200.f&&OrbitShift<=500.f&&OrbitShift+T.Radius<=1050.f);
  assert(CombatOrbitAdvance(D.Species,Id,1400.f,false)==0.f);
  assert(CombatOrbitAdvance(D.Species,Id,T.Radius,true)==0.f);
  assert(CombatOrbitAdvance(D.Species,Id,T.Radius+10.f,true)==10.f);
  assert(CombatOrbitAdvance(D.Species,-1,1400.f,true)==0.f);
  assert(CombatOrbitAdvance(D.Species,Id,std::numeric_limits<float>::quiet_NaN(),true)==0.f);
  assert(CombatLandingPad(D.Species,Id,450.f,0.f,0.f,0.f,false)==9);
  assert(CombatLandingPad(D.Species,Id,450.f,0.f,0.f,0.f,false,1u<<9u)!=9);
  unsigned RejectedPads=0u;
  for(int Attempt=0;Attempt<LandingPads;++Attempt){
   const int RankedPad=CombatLandingPad(D.Species,Id,200.f,50.f,800.f,100.f,true,RejectedPads);
   assert(RankedPad>=0&&RankedPad<LandingPads&&!(RejectedPads&(1u<<unsigned(RankedPad))));
   RejectedPads|=1u<<unsigned(RankedPad);
  }
  assert(CombatLandingPad(D.Species,Id,200.f,50.f,800.f,100.f,true,RejectedPads)==-1);
  assert(CombatLandingPad(D.Species,Id,450.f,0.f,std::numeric_limits<float>::quiet_NaN(),0.f,true)==9);
  assert(CombatLandingPad(D.Species,Id,std::numeric_limits<float>::quiet_NaN(),0.f,0.f,0.f,false)==-1);
  assert(ValidLandingSurface(.7f,100.f,true)&&ValidLandingSurface(1.f,-100.f,true));
  assert(!ValidLandingSurface(.69f,0.f,true)&&!ValidLandingSurface(1.f,100.01f,true));
  assert(ValidLandingSurface(1.f,35.f,false)&&!ValidLandingSurface(1.f,35.01f,false));
  assert(!ValidLandingSurface(std::numeric_limits<float>::quiet_NaN(),0.f,true));
  assert(!ValidLandingSurface(1.f,std::numeric_limits<float>::infinity(),true));
  assert(LandingProbeDepth(true)==220.f&&LandingProbeDepth(false)==160.f);
  assert(LandingFootprintSupport(.7f,-45.f)&&LandingFootprintSupport(1.f,45.f));
  assert(!LandingFootprintSupport(.69f,0.f)&&!LandingFootprintSupport(1.f,45.01f));
  assert(!LandingFootprintSupport(1.f,std::numeric_limits<float>::quiet_NaN()));
  assert(RingWarningZ(200.f,100.f,true,false)==105.f);
  assert(RingWarningZ(200.f,100.f,false,false)==5.f);
  assert(RingWarningZ(50.f,100.f,true,true)==-5.f);
  assert(DiveEndHeight(300.f,-100.f,true)==35.f);
  assert(DiveEndHeight(300.f,-200.f,true)==-65.f);
  assert(DiveEndHeight(300.f,0.f,true)==135.f);
  assert(DiveEndHeight(100.f,0.f,true)==35.f);
  assert(DiveEndHeight(300.f,-100.f,false)==35.f);
  assert(DiveEndHeight(300.f,-201.f,true)==35.f);
  assert(DiveEndHeight(300.f,std::numeric_limits<float>::quiet_NaN(),true)==35.f);
  assert(FinishCommittedWarning(D.Species,Id,EFlightMode::Grounded,EFlightMode::Grounded,10.f,true));
  assert(FinishCommittedWarning(D.Species,Id,EFlightMode::Hovering,EFlightMode::Hovering,10.f,true));
  assert(!FinishCommittedWarning(D.Species,Id,EFlightMode::Landing,EFlightMode::Hovering,10.f,true));
  assert(!FinishCommittedWarning(D.Species,Id,EFlightMode::Circling,EFlightMode::Circling,10.f,true));
  assert(!FinishCommittedWarning(D.Species,Id,EFlightMode::Grounded,EFlightMode::Grounded,10.f,false));
  assert(!FinishCommittedWarning(D.Species,Id,EFlightMode::Grounded,EFlightMode::Grounded,-1.f,true));
  assert(!FinishCommittedWarning(D.Species,-1,EFlightMode::Grounded,EFlightMode::Grounded,10.f,true));
  assert(!FinishCommittedWarning(D.Species,Id,EFlightMode::Grounded,EFlightMode::Grounded,std::numeric_limits<float>::quiet_NaN(),true));
  assert(VerticalReach(D.Species,Id,EFlightMode::Grounded,&Bite,120.f));
  assert(!VerticalReach(D.Species,Id,EFlightMode::Grounded,&Bite,121.f));
  assert(!VerticalReach(D.Species,Id,EFlightMode::Grounded,&Tail,-86.f));
  assert(VerticalReach(D.Species,Id,EFlightMode::Grounded,&Wing,150.f));
  assert(!VerticalReach(D.Species,Id,EFlightMode::Grounded,&Wing,-151.f));
  assert(VerticalReach(D.Species,Id,EFlightMode::Grounded,&SpeciesProfile->Breath,300.f));
  assert(VerticalReach(D.Species,-1,EFlightMode::Grounded,&Tail,200.f));
  assert(!VerticalReach(D.Species,Id,EFlightMode::Grounded,&Bite,std::numeric_limits<float>::quiet_NaN()));
  assert(Pick(D.Species,EFlightMode::Grounded,180.f,0,-1,Id,FamilyBasic,0u,2.f,0u,180.f)==-1||
    VerticalReach(D.Species,Id,EFlightMode::Grounded,BehaviorMove(D.Species,EFlightMode::Grounded,unsigned(Pick(D.Species,EFlightMode::Grounded,180.f,0,-1,Id,FamilyBasic,0u,2.f,0u,180.f))),180.f));
  const auto ElevationProbe=ElevationSearchStep(D.Species,Id,{},100.f,180.f,.1f,false,10.f);
  const auto ReverseProbe=ElevationSearchStep(D.Species,Id,{},100.f,180.f,.1f,false,12.f);
  assert(ElevationProbe.Radial>0.f&&std::abs(ElevationProbe.Lateral)>0.f);
  assert(ElevationProbe.Lateral==-ReverseProbe.Lateral);
  assert(std::hypot(ElevationProbe.Radial,ElevationProbe.Lateral)<=T.GroundSpeed*.1f);
  assert(ElevationSearchStep(D.Species,Id,{},100.f,180.f,.1f,true,10.f).Radial==0.f);
  assert(ElevationSearchStep(D.Species,Id,{},100.f,85.f,.1f,false,10.f).Lateral==0.f);
  assert(ElevationSearchStep(D.Species,Id,{5.f,0.f},100.f,180.f,.1f,false,10.f).Radial==5.f);
  assert(ElevationSearchStep(D.Species,-1,{},100.f,180.f,.1f,false,10.f).Lateral==0.f);
  assert(ElevationSearchStep(D.Species,Id,{},100.f,180.f,.1f,false,std::numeric_limits<float>::quiet_NaN()).Lateral==0.f);
  assert(EscapeBlockedGround(D.Species,Id,14.f,10.f,4.f,true,false,false));
  assert(!EscapeBlockedGround(D.Species,Id,14.f,10.f,3.99f,true,false,false));
  assert(!EscapeBlockedGround(D.Species,Id,11.f,10.f,4.f,true,false,false));
  assert(!EscapeBlockedGround(D.Species,Id,14.f,10.f,4.f,true,true,false));
  assert(!EscapeBlockedGround(D.Species,Id,14.f,10.f,4.f,true,false,true));
  assert(!EscapeBlockedGround(D.Species,Id,14.f,10.f,4.f,false,false,false));
  assert(!EscapeBlockedGround(D.Species,-1,14.f,10.f,4.f,true,false,false));
  const auto WideDetour=GroundAlternative(D.Species,Id,{10.f,0.f},1,true);
  assert(WideDetour.Radial==-5.f&&std::abs(std::hypot(WideDetour.Radial,WideDetour.Lateral)-10.f)<.01f);
  assert(GroundAlternative(D.Species,Id,{10.f,0.f},0,true).Radial==10.f);
  assert(PatrolProgressDeadline(10.f,100.f,95.f,12.f,30.f)==18.f);
  assert(PatrolProgressDeadline(10.f,100.f,96.f,12.f,30.f)==12.f);
  assert(PatrolProgressDeadline(10.f,100.f,110.f,12.f,30.f)==12.f);
  assert(PatrolProgressDeadline(27.f,100.f,90.f,29.f,30.f)==30.f);
  assert(PatrolProgressDeadline(30.f,100.f,90.f,30.f,30.f)==30.f);
  assert(PatrolProgressDeadline(10.f,100.f,std::numeric_limits<float>::quiet_NaN(),12.f,30.f)==12.f);
  assert(FlightBlockedSince(10.f,-1.f,5.f,0.f)==10.f);
  assert(FlightBlockedSince(11.f,10.f,5.f,.1f)==10.f);
  assert(FlightBlockedSince(11.f,10.f,5.f,.5f)==-1.f);
  assert(FlightBlockedSince(11.f,10.f,1.f,0.f)==-1.f);
  assert(FlightBlockedSince(11.f,10.f,5.f,std::numeric_limits<float>::quiet_NaN())==-1.f);
  assert(AbortBlockedFlight(D.Species,Id,EFlightMode::Circling,13.f,10.f));
  assert(!AbortBlockedFlight(D.Species,Id,EFlightMode::Hovering,11.f,10.f));
  assert(!AbortBlockedFlight(D.Species,Id,EFlightMode::Landing,13.f,10.f));
  assert(!AbortBlockedFlight(D.Species,-1,EFlightMode::TakingOff,13.f,10.f));
  assert(!AbortBlockedFlight(D.Species,Id,EFlightMode::TakingOff,13.f,-1.f));
  const auto Diet=Feeding(D.Species,Id);
  assert(Diet.Interval>=75.f&&Diet.Interval<=125.f&&Diet.Duration>=3.f&&Diet.Duration<=4.f);
  assert(Hungry(D.Species,Id,100.f,100.f,false));
  assert(!Hungry(D.Species,Id,99.f,100.f,false)&&!Hungry(D.Species,Id,100.f,100.f,true));
  assert(!Hungry(D.Species,-1,100.f,100.f,false));
  assert(FoodScore(D.Species,Id,Diet.Preferred,100.f)==100.f);
  assert(MealInReach(140.f,150.f,true)&&!MealInReach(141.f,0.f,true));
  assert(!MealInReach(100.f,151.f,true)&&!MealInReach(100.f,0.f,false));
  assert(std::abs(MealHealing(D.Species,Id,50.f,100.f)-3.f)<.001f);
  assert(MealHealing(D.Species,Id,99.f,100.f)==1.f);
  assert(MealHealing(D.Species,Id,0.f,100.f)==0.f);
  assert(MealHealing(D.Species,-1,50.f,100.f)==0.f);
  for(unsigned FoodIndex=0;FoodIndex<4u;++FoodIndex){
   const auto CacheSite=FoodSite(D.Species,Id,FoodIndex);
   assert(std::hypot(CacheSite.X,CacheSite.Y)>=219.f&&std::hypot(CacheSite.X,CacheSite.Y)<=356.f);
  }
  assert(FoodSite(D.Species,Id,4u).X==0.f);
  assert(FoodSite(D.Species,-1,0u).Y==0.f);
  assert(ValidFoodSite(.7f,-100.f)&&ValidFoodSite(1.f,100.f));
  assert(!ValidFoodSite(.69f,0.f)&&!ValidFoodSite(1.f,101.f));
  assert(!ValidFoodSite(1.f,std::numeric_limits<float>::quiet_NaN()));
  const auto EncounterDiet=EncounterFeeding(D.Species);
  assert(EncounterDiet.Interval>=120.f&&EncounterDiet.Interval<=140.f&&EncounterDiet.Duration==4.f);
  assert(EncounterMealAllowed(100.f,100.f,1801.f,350.f,false,true));
  assert(!EncounterMealAllowed(100.f,100.f,1800.f,350.f,false,true));
  assert(!EncounterMealAllowed(100.f,100.f,1801.f,351.f,false,true));
  assert(!EncounterMealAllowed(100.f,100.f,1801.f,350.f,true,true));
  assert(!EncounterMealAllowed(100.f,100.f,1801.f,350.f,false,false));
  assert(std::abs(EncounterMealHealing(50.f,100.f)-3.f)<.001f);
  assert(EncounterFeeding(-1).Interval==0.f);
  for(int OriginalId=0;OriginalId<5;++OriginalId)assert(EncounterFeeding(LegacyFeedingSpecies(OriginalId)).Interval>0.f);
  assert(LegacyFeedingSpecies(-1)==-1&&LegacyFeedingSpecies(5)==-1);
  const auto RationPlan=MoonfallAINutrition::Plan(0,unsigned(Id),false,false,false,false);
  MoonfallAINutrition::FState RationState;
  assert(!MoonfallAINutrition::Advance(RationState,RationPlan,0.f,true));
  assert(!MoonfallAINutrition::Advance(RationState,RationPlan,RationState.Due,true)&&RationState.Eating);
  const float RationEnd=RationState.Ends;
  assert(!MoonfallAINutrition::Advance(RationState,RationPlan,RationEnd,false)&&!RationState.Eating);
  assert(!MoonfallAINutrition::Advance(RationState,RationPlan,RationEnd+1.f,true)&&RationState.Eating);
  assert(MoonfallAINutrition::Advance(RationState,RationPlan,RationState.Ends,true)&&RationState.Meals==1u);
  assert(MoonfallAINutrition::Restore(RationPlan,99.f,100.f)==1.f);
  assert(MoonfallAINutrition::Restore(RationPlan,0.f,100.f)==0.f);
  assert(MoonfallAINutrition::Plan(8,0u,false,false,false,true).Diet==MoonfallAINutrition::EDiet::Plants);
  assert(MoonfallAINutrition::Plan(0,0u,true,false,false,false).Diet==MoonfallAINutrition::EDiet::Fish);
  assert(MoonfallAINutrition::Plan(0,0u,false,true,false,false).Diet==MoonfallAINutrition::EDiet::Essence);
  assert(MoonfallAINutrition::Plan(0,0u,false,false,true,false).Diet==MoonfallAINutrition::EDiet::Meat);
  const auto DrinkTestPlan=MoonfallAINutrition::Hydration(unsigned(Id),false,false,false,true);
  assert(DrinkTestPlan.Interval>=95.f&&DrinkTestPlan.Interval<=131.f&&DrinkTestPlan.Duration==4.f&&DrinkTestPlan.Recovery==0.f);
  assert(MoonfallAINutrition::DrinkKind(true,false)==MoonfallAINutrition::EDrink::Brine);
  assert(MoonfallAINutrition::DrinkKind(false,true)==MoonfallAINutrition::EDrink::Essence);
  assert(MoonfallAINutrition::DrinkKind(false,false)==MoonfallAINutrition::EDrink::Water);
  MoonfallAINutrition::FState DrinkTestState;
  assert(!MoonfallAINutrition::Advance(DrinkTestState,DrinkTestPlan,0.f,true));
  assert(!MoonfallAINutrition::Advance(DrinkTestState,DrinkTestPlan,DrinkTestState.Due,true)&&DrinkTestState.Eating);
  assert(!MoonfallAINutrition::Advance(DrinkTestState,DrinkTestPlan,DrinkTestState.Ends,false)&&!DrinkTestState.Eating);
  assert(MoonfallAINutrition::Restore(DrinkTestPlan,50.f,100.f)==0.f);
  assert(MoonfallAINutrition::ValidBank(.7f,-10.f,0.f));
  assert(MoonfallAINutrition::ValidBank(1.f,100.f,0.f));
  assert(!MoonfallAINutrition::ValidBank(.69f,0.f,0.f));
  assert(!MoonfallAINutrition::ValidBank(1.f,-11.f,0.f));
  assert(!MoonfallAINutrition::ValidBank(1.f,101.f,0.f));
  assert(!MoonfallAINutrition::ValidBank(1.f,std::numeric_limits<float>::quiet_NaN(),0.f));
  assert(MoonfallAINutrition::DrinkReach(100.f,120.f,100.f));
  assert(!MoonfallAINutrition::DrinkReach(101.f,0.f,100.f));
  assert(!MoonfallAINutrition::DrinkReach(20.f,121.f,100.f));
  using AIDietTest=MoonfallAINutrition::EDiet;
  assert(MoonfallAINutrition::AcceptsFood(AIDietTest::Mixed,AIDietTest::Plants));
  assert(MoonfallAINutrition::AcceptsFood(AIDietTest::Mixed,AIDietTest::Fish));
  assert(!MoonfallAINutrition::AcceptsFood(AIDietTest::Mixed,AIDietTest::Essence));
  assert(!MoonfallAINutrition::AcceptsFood(AIDietTest::Plants,AIDietTest::Meat));
  assert(MoonfallAINutrition::AcceptsFood(AIDietTest::Essence,AIDietTest::Essence));
  assert(MoonfallAINutrition::FoodReach(120.f,130.f,true));
  assert(!MoonfallAINutrition::FoodReach(121.f,0.f,true));
  assert(!MoonfallAINutrition::FoodReach(100.f,131.f,true));
  assert(!MoonfallAINutrition::FoodReach(100.f,0.f,false));
  assert(MoonfallAINutrition::CanLeaveCarrion(true,false,false,false,false,false,false));
  assert(!MoonfallAINutrition::CanLeaveCarrion(false,false,false,false,false,false,false));
  assert(!MoonfallAINutrition::CanLeaveCarrion(true,true,false,false,false,false,false));
  assert(!MoonfallAINutrition::CanLeaveCarrion(true,false,true,false,false,false,false));
  assert(!MoonfallAINutrition::CanLeaveCarrion(true,false,false,true,false,false,false));
  assert(!MoonfallAINutrition::CanLeaveCarrion(true,false,false,false,true,false,false));
  assert(!MoonfallAINutrition::CanLeaveCarrion(true,false,false,false,false,true,false));
  assert(!MoonfallAINutrition::CanLeaveCarrion(true,false,false,false,false,false,true));
  assert(MoonfallAINutrition::HuntCandidate(true,true,true,100.f,650.f,650.f,150.f));
  assert(!MoonfallAINutrition::HuntCandidate(true,false,true,100.f,650.f,650.f,150.f));
  assert(!MoonfallAINutrition::HuntCandidate(true,true,false,100.f,650.f,650.f,150.f));
  assert(!MoonfallAINutrition::HuntCandidate(true,true,true,100.f,651.f,650.f,150.f));
  assert(!MoonfallAINutrition::HuntCandidate(true,true,true,100.f,650.f,651.f,150.f));
  assert(!MoonfallAINutrition::HuntCandidate(true,true,true,0.f,100.f,100.f,0.f));
  assert(std::abs(MoonfallAINutrition::HuntDamage(100.f)-35.f)<.001f);
  assert(MoonfallAINutrition::CanFlee(10.f,14.f,400.f,2000.f,false,false));
  assert(!MoonfallAINutrition::CanFlee(14.f,14.f,400.f,2000.f,false,false));
  assert(!MoonfallAINutrition::CanFlee(10.f,14.f,901.f,2000.f,false,false));
  assert(!MoonfallAINutrition::CanFlee(10.f,14.f,400.f,1800.f,false,false));
  assert(!MoonfallAINutrition::CanFlee(10.f,14.f,400.f,2000.f,true,false));
  assert(!MoonfallAINutrition::CanFlee(10.f,14.f,400.f,2000.f,false,true));
  assert(std::abs(MoonfallAINutrition::EscapeSpeed(200.f,.1f,false)-27.f)<.001f);
  assert(std::abs(MoonfallAINutrition::EscapeSpeed(200.f,1.f,true)-17.f)<.001f);
  assert(MoonfallAINutrition::EscapeGround(.7f,35.f,800.f,100.f,110.f));
  assert(!MoonfallAINutrition::EscapeGround(.69f,0.f,700.f,100.f,110.f));
  assert(!MoonfallAINutrition::EscapeGround(1.f,36.f,700.f,100.f,110.f));
  assert(!MoonfallAINutrition::EscapeGround(1.f,0.f,801.f,100.f,110.f));
  assert(!MoonfallAINutrition::EscapeGround(1.f,0.f,700.f,100.f,99.f));
  assert(MoonfallInn::Quote(0,0,0,0)==35);
  assert(MoonfallInn::Quote(0,80,30,0)==26);
  assert(MoonfallInn::Quote(0,-40,-30,70)==53);
  assert(MoonfallInn::Stock(0,3,0)==3&&MoonfallInn::Stock(0,3,1)==12);
  assert(MoonfallInn::Available(3,2,0,0)&&!MoonfallInn::Available(3,1,0,0));
  assert(!MoonfallInn::Available(2,12,-50,0)&&!MoonfallInn::Available(2,12,0,85));
  assert(MoonfallInn::Available(2,0,0,0));
  assert(MoonfallInn::Gain(90.f,100.f,.7f)==10.f&&MoonfallInn::Gain(100.f,100.f,.7f)==0.f);
  assert(!MoonfallInn::ValidResource(101.f,100.f));
  assert(MoonfallInn::Quote(-1,0,0,0)==0);
  const float SearchWindow=SearchSeconds(D.Species,Id);
  assert(SearchWindow>=3.f&&SearchWindow<=7.f);
  assert(RemembersTarget(D.Species,Id,10.f,10.f,true));
  assert(RemembersTarget(D.Species,Id,10.f+SearchWindow-.01f,10.f,true));
  assert(!RemembersTarget(D.Species,Id,10.f+SearchWindow,10.f,true));
  assert(!RemembersTarget(D.Species,Id,10.f,10.f,false));
  assert(!RemembersTarget(D.Species,Id,9.f,10.f,true));
  assert(!RemembersTarget(D.Species,Id,10.f,-1.f,true));
  assert(!RemembersTarget(D.Species,-1,10.f,10.f,true));
  assert(!RemembersTarget((D.Species+1)%Count,Id,10.f,10.f,true));
  assert(!RemembersTarget(D.Species,Id,std::numeric_limits<float>::quiet_NaN(),10.f,true));
  assert(!RemembersTarget(D.Species,Id,10.f,std::numeric_limits<float>::infinity(),true));
  for(int Attempt=0;Attempt<3;++Attempt){
   const auto Search=ObscuredStep(D.Species,Id,500.f,1.f,false,Attempt);
   const auto Return=ObscuredStep(D.Species,Id,500.f,1.f,true,Attempt);
   assert(Search.Radial>0.f&&std::hypot(Search.Radial,Search.Lateral)<=T.GroundSpeed*.1f+.001f);
   assert(Return.Radial>0.f&&std::hypot(Return.Radial,Return.Lateral)<=T.GroundSpeed*.08f+.001f);
   assert(ObscuredStep(D.Species,-1,500.f,.1f,false,Attempt).Radial==0.f);
   assert(ObscuredStep(D.Species,Id,25.f,.1f,true,Attempt).Radial==0.f);
   assert(ObscuredStep(D.Species,Id,500.f,std::numeric_limits<float>::quiet_NaN(),false,Attempt).Radial==0.f);
  }
  const auto Left=ObscuredStep(D.Species,Id,500.f,.1f,false,1);
  const auto Right=ObscuredStep(D.Species,Id,500.f,.1f,false,2);
  assert(Left.Lateral==-Right.Lateral&&Left.Lateral!=0.f);
  assert(ObscuredStep(D.Species,Id,500.f,.1f,false,3).Radial==0.f);
  const auto Approach=GroundStep(D.Species,Id,T.PreferredRange+100.f,.1f,false);
  assert(Approach.Radial>0.f&&Approach.Radial<=T.GroundSpeed*.1f&&Approach.Lateral==0.f);
  const auto Ready=GroundStep(D.Species,Id,T.PreferredRange,.1f,false);
  assert(Ready.Radial==0.f&&Ready.Lateral==0.f);
  const auto Close=GroundStep(D.Species,Id,40.f,.1f,true);
  const auto Mid=GroundStep(D.Species,Id,T.PreferredRange,.1f,true);
  const auto Kind=Temperament(D.Species,Id);
  if(Kind==ETemperament::Sentinel||Kind==ETemperament::Skydancer)assert(Close.Radial<0.f);
  if(Kind==ETemperament::Stalker||Kind==ETemperament::Skydancer)assert(Mid.Lateral!=0.f);
  if(Kind==ETemperament::Relentless)assert(Close.Radial==0.f&&Close.Lateral==0.f);
  assert(GroundStep(D.Species,-1,40.f,.1f,true).Radial==0.f);
  assert(GroundStep(D.Species,Id,100.f,std::numeric_limits<float>::quiet_NaN(),true).Radial==0.f);
  assert(GroundStep(D.Species,Id,100.f,-1.f,true).Lateral==0.f);
  const int Move=Pick(D.Species,EFlightMode::Grounded,100.f,0,-1,Id);
  assert(Move>=0&&BehaviorMove(D.Species,EFlightMode::Grounded,unsigned(Move))->Reach>=120.f);
  assert(Pick(D.Species,EFlightMode::Landing,100.f,0,-1,Id)==-1);
  for(auto FlightMode:{EFlightMode::Grounded,EFlightMode::Hovering}){
   const unsigned Slots=FlightMode==EFlightMode::Grounded?7u:2u;
   for(float Range:{100.f,200.f,450.f,650.f,10000.f}){
    for(unsigned Prev=0;Prev<Slots;++Prev){
     const auto* Last=BehaviorMove(D.Species,FlightMode,Prev);
     bool Alternative=false,Any=false;
     for(unsigned J=0;J<Slots;++J){
      const auto* Option=BehaviorMove(D.Species,FlightMode,J);
      if(Option&&Range<=Option->Reach-20.f){Any=true;Alternative|=Option!=Last;}
     }
     const int Selected=Pick(D.Species,FlightMode,Range,Prev+1,int(Prev),Id);
     assert((Selected>=0)==Any);
     if(Selected>=0){
      const auto* Chosen=BehaviorMove(D.Species,FlightMode,unsigned(Selected));
      assert(Chosen&&Range<=Chosen->Reach-20.f&&(!Alternative||Chosen!=Last));
      const auto Recovery=AttackRecovery(D.Species,Id,Chosen);
      assert(Recovery>=T.Recovery&&Recovery<=3.f);
      assert(AttackRecovery(D.Species,-1,Chosen)==Base.Recovery);
     }
    }
   }
  }
 }
 assert(TemperamentCounts[0]==0);
 for(int I=1;I<5;++I)assert(TemperamentCounts[I]>0);
 assert(Total==222&&Population.Valid()&&Population.Has(63)&&Population.Has(64)&&Population.Has(127)&&Population.Has(128)&&Population.Has(191)&&Population.Has(192)&&Population.Has(221));
 assert(!Population.Mark(-1)&&!Population.Mark(222));
 Population.Words[3]|=std::uint64_t{1}<<30;
 assert(!Population.Valid()&&Population.Next(0)==-1&&Population.Victories()==0&&Population.RegionVictories(0)==0);

 assert(MoonfallCampaignDragons::Valid()&&MoonfallCampaignDragons::Count==6);
 for(int Zone=0;Zone<MoonfallCampaignDragons::Count;++Zone)assert(MoonfallCampaignDragons::Get(Zone));
 MoonfallDragonHunts::FLedger L;
 for(int I=0;I<Count;++I){
  const auto* R=MoonfallDragonRewards::Get(I);
  const auto* B=MoonfallDragonBreath::Get(I);
  assert(R&&B&&MoonfallDragonLairs::Design(I)&&MoonfallDragonTactics::Get(I));
  assert(!L.Defeat(I)&&!L.Craft(I)&&!L.ToggleEquip(I));
  assert(L.Accept(I)&&L.Objective(I,true,true,true)==1);
  assert(L.Investigate(I)&&!L.Investigate(I)&&L.Objective(I,true,true,true)==2);
  assert(L.Discover(I)&&L.Defeat(I)&&!L.Defeat(I));
  assert(L.Objective(I,true,true,false)==0);
  assert(L.Materials(I)==R->KillQuantity);
  assert(L.Craft(I)&&!L.Craft(I)&&L.ToggleEquip(I)&&L.Equipped==I);
  assert(L.Materials(I)==R->KillQuantity-R->Cost);
  assert(L.Report(I)&&!L.Report(I)&&L.Materials(I)==R->KillQuantity-R->Cost+R->ReportQuantity);
  assert(L.Objective(I,true,true,true)==-1&&L.Valid());
  assert(MoonfallDragonBreath::Inside(*B,100.f,300.f,1.f));
  assert(!MoonfallDragonBreath::Inside(*B,100.f,300.f,0.f));
  assert(!MoonfallDragonBreath::Inside(*B,std::numeric_limits<float>::quiet_NaN(),300.f,1.f));
  for(float D:{100.f,300.f,450.f}){
   const int Pick=MoonfallDragonTactics::Pick(I,EFlightMode::Grounded,D,0,-1);
   assert(Pick>=0&&BehaviorMove(I,EFlightMode::Grounded,unsigned(Pick))->Reach>=D+20.f);
   assert(MoonfallDragonTactics::Pick(I,EFlightMode::Grounded,D,0,Pick)!=Pick);
  }
  assert(MoonfallDragonTactics::Pick(I,EFlightMode::Landing,100.f,0,-1)==-1);
 }
 assert(L.Victories()==Count&&L.Clues()==Count&&L.Equipped==Count-1);
 assert(L.ToggleEquip(Count-1)&&L.Equipped==-1);
 assert(!L.ToggleEquip(-1));
 assert(Wounded(.25f)&&!Wounded(.26f));
 assert(NextMode(EFlightMode::Grounded,true)==EFlightMode::Grounded);
 assert(Count==46&&MoonfallDragonHunts::Bit(45)==35184372088832ull);
 assert(L.HasDefeat(45)&&L.HasCraft(45)&&L.Materials(45)>0);
 assert(MoonfallDragonHunts::Bit(46)==0u);
 auto Invalid=L;Invalid.Equipped=99;assert(!Invalid.Valid()&&Invalid.EquippedBonus().Crit==0);
 // Legacy territories may overlap in receipts. Union must never duplicate rewards.
 MoonfallDragonHunts::FLedger North,Hell;
 assert(North.Discover(0)&&North.Defeat(0)&&North.Craft(0)&&North.ToggleEquip(0));
 assert(Hell.Discover(5)&&Hell.Defeat(5)&&Hell.Craft(5)&&Hell.ToggleEquip(5));
 assert(MoonfallDragonHunts::MergeLegacy(North,Hell));
 assert(North.Victories()==2&&North.HasCraft(0)&&North.HasCraft(5)&&North.Equipped==0);
 const int Before=North.Materials(5);
 assert(MoonfallDragonHunts::MergeLegacy(North,Hell)&&North.Materials(5)==Before);
 auto Bad=Hell;Bad.Equipped=8;
 assert(!MoonfallDragonHunts::MergeLegacy(North,Bad)&&North.Victories()==2);
 std::cout<<"Dragon rules passed (portable only, not a native Unreal build).\n";
}
