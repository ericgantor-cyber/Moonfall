// Native-free C++17 regression for Moonfall's confirmed-hit camera polish.
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallImpactFeedback.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <string_view>
#include <initializer_list>
#ifdef NDEBUG
#error Impact feedback regression requires active assertions
#endif

namespace I = MoonfallImpactFeedback;
int main() {
 using Spell=I::ESpellCue;
 for(int School=-1;School<=6;++School)
  for(float Amount:{-1.f,0.f,1.f,100.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
   for(int Flags=0;Flags<32;++Flags){
    const bool Dual=Flags&1,Critical=Flags&2,Riposte=Flags&4,Reaction=Flags&8,Kill=Flags&16;
    const auto Actual=I::SpellCue(School,Amount,Dual,Critical,Riposte,Reaction,Kill);
    const auto Expected=School<0||School>=6||!std::isfinite(Amount)||Amount<=0.f?Spell::None:
        School==3?Spell::Heal:Kill?Spell::Kill:Reaction?Spell::Reaction:Riposte?Spell::Riposte:
        Critical?Spell::Critical:Dual?Spell::Dual:Spell::Hit;
    assert(Actual==Expected);
    assert(I::SpellCueScale(Actual)>=1.f&&I::SpellCueScale(Actual)<=1.35f);
    assert((I::SpellCueName(Actual)[0]=='\0')==(Actual==Spell::None));
   }
 assert(std::string_view(I::SpellSchoolName(0))=="Flame");
 assert(std::string_view(I::SpellSchoolName(3))=="Restoration");
 assert(std::string_view(I::SpellSchoolName(5))=="Nature");
 using Cue=I::EMeleeCue;
 for(int Angle=-1;Angle<=4;++Angle)
  for(float Damage:{-1.f,0.f,1.f,100.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
   for(int Flags=0;Flags<16;++Flags){
    const bool Crit=Flags&1,Riposte=Flags&2,Kill=Flags&4,Secondary=Flags&8;
    const auto Actual=I::MeleeCue(Damage,Angle,Crit,Riposte,Kill,Secondary);
    const auto Expected=Angle<0||Angle>3||!std::isfinite(Damage)||Damage<=0.f?Cue::None:
       Kill?Cue::Kill:Riposte?Cue::Riposte:Crit?Cue::Critical:Secondary?Cue::Cleave:Angle==0?Cue::Heavy:Cue::Hit;
    assert(Actual==Expected);
    assert(I::MeleeCueScale(Actual)>=.85f&&I::MeleeCueScale(Actual)<=1.35f);
    assert((I::MeleeCueName(Actual)[0]=='\0')==(Actual==Cue::None));
   }
 for(int Q=-2;Q<=5;++Q){
  const double ExpectedAmbient=Q<=0?650.0:Q==1?900.0:Q==2?1400.0:2200.0;
  assert(I::EnemyImpactVisualRange(Q,false)==ExpectedAmbient);
  assert(I::EnemyImpactVisualRange(Q,true)==2200.0);
  for(bool Important:{false,true}){
   const double Radius=Important?2200.0:ExpectedAmbient;
   assert(I::AllowEnemyImpactVisual(Radius*Radius,Q,Important));
   assert(!I::AllowEnemyImpactVisual(Radius*Radius+1.0,Q,Important));
   assert(!I::AllowEnemyImpactVisual(-1.0,Q,Important));
   assert(!I::AllowEnemyImpactVisual(std::numeric_limits<double>::infinity(),Q,Important));
   assert(!I::AllowEnemyImpactVisual(std::numeric_limits<double>::quiet_NaN(),Q,Important));
   for(int Distance=0;Distance<=3000;++Distance)
    assert(I::AllowEnemyImpactVisual(double(Distance)*Distance,Q,Important)==(Distance<=Radius));
  }
 }
 assert(I::SafeImpactLifetime(I::DefaultAmbientImpactLifetime)==.45f);
 assert(I::SafeImpactLifetime(I::DefaultEnemyImpactLifetime)==.9f);
 assert(I::SafeImpactLifetime(2.f)==2.f);
 assert(I::SafeImpactLifetime(5.f)==2.f);
 assert(I::SafeImpactLifetime(.01f)==.15f);
 assert(I::SafeImpactLifetime(0.f,.45f)==.45f);
 assert(I::SafeImpactLifetime(-1.f,.9f)==.9f);
 assert(I::SafeImpactLifetime(std::numeric_limits<float>::quiet_NaN(),.45f)==.45f);
 assert(I::SafeImpactLifetime(std::numeric_limits<float>::infinity())==2.f);
 assert(I::SafeImpactLifetime(-1.f,-1.f)==2.f);
 for(int Step=-1000;Step<=3000;++Step){
  const float Requested=Step*.001f;
  const float Actual=I::SafeImpactLifetime(Requested,.45f);
  const float Expected=Requested<=0.f?.45f:std::fmin(2.f,std::fmax(.15f,Requested));
  assert(Actual==Expected);
 }
 for(int Q=-1;Q<=4;++Q){
  const auto P=I::SpellFXProfile(Q);
  assert(P.MaxActive>=2&&P.MaxActive<=4&&P.Segments>=8&&P.Segments<=20);
  assert(P.FallbackGap>=0.10f&&P.Thickness<=2.f);
  for(int Active=-1;Active<=5;++Active)
   for(int Ambient=-1;Ambient<=5;++Ambient)
    for(bool Low:{false,true}){
     const bool Valid=Active>=0&&Ambient>=0&&Ambient<=Active&&Active<P.MaxActive;
     const bool Expected=Valid&&(!Low||(Ambient==0&&Active+1<P.MaxActive));
     assert(I::AllowSharedImpactFX(P,Active,Ambient,Low)==Expected);
    }
  // An ambient storm cannot fill the pool. Important contacts and player
  // spells still have access to the remaining slots at every quality.
  assert(I::AllowSharedImpactFX(P,0,0,true));
  assert(!I::AllowSharedImpactFX(P,1,1,true));
  assert(I::AllowSharedImpactFX(P,1,1,false));
  assert(!I::AllowSharedImpactFX(P,P.MaxActive-1,0,true));
  assert(I::AllowSharedImpactFX(P,P.MaxActive-1,0,false));
  assert(I::AllowFallbackFX(1.f,-100.f,P));
  assert(!I::AllowFallbackFX(1.01f,1.f,P));
  assert(I::AllowFallbackFX(1.2f,1.f,P));
  assert(I::AllowFallbackFX(1.f,300.f,P));
  assert(!I::AllowFallbackFX(std::numeric_limits<float>::quiet_NaN(),0.f,P));
  float LastFX=-100.f;int Bursts=0;
  for(int Frame=0;Frame<600;++Frame){
   const float Now=float(Frame)/120.f;
   if(I::AllowFallbackFX(Now,LastFX,P)){LastFX=Now;++Bursts;}
  }
  assert(Bursts>0&&Bursts<=51);
 }
 assert(I::SpellFXProfile(0).MaxActive<I::SpellFXProfile(3).MaxActive);
 assert(I::SpellFXProfile(0).Segments<I::SpellFXProfile(3).Segments);
 // Equal elapsed time must produce the same recoil and arm position.
 const auto Reference=I::AdvanceCamera(24.f,450.f,450.f,0.1f);
 for(int Steps:{3,6,12,24}){
  I::FCameraFrame Frame{24.f,450.f};
  for(int K=0;K<Steps;++K)Frame=I::AdvanceCamera(Frame.Offset,Frame.Distance,450.f,0.1f/Steps);
  assert(std::abs(Frame.Offset-Reference.Offset)<0.0001f);
  assert(std::abs(Frame.Distance-Reference.Distance)<0.001f);
 }
 for(int FPS:{30,60,120,240}){
  I::FCameraFrame Frame{24.f,250.f};
  for(int K=0;K<FPS;++K)Frame=I::AdvanceCamera(Frame.Offset,Frame.Distance,850.f,1.f/FPS);
  assert(Frame.Offset<0.001f&&std::abs(Frame.Distance-850.f)<0.1f);
 }
 const float Bad=std::numeric_limits<float>::quiet_NaN();
 // Camera preferences and every combination of framing contexts.
 for(float Zoom:{Bad,-100.f,250.f,450.f,849.f,850.f,10000.f})
  for(float Fov:{Bad,50.f,70.f,90.f,105.f,150.f})
   for(int Mask=0;Mask<64;++Mask){
    const bool Reduced=Mask&16,Modal=Mask&32;
    const auto Frame=I::Framing(Zoom,Fov,Mask&1,Mask&2,Mask&4,Mask&8,Reduced,Modal);
    assert(std::isfinite(Frame.Distance)&&Frame.Distance>=I::SafeZoom(Zoom)&&Frame.Distance<=850.f);
    assert(std::isfinite(Frame.Fov)&&Frame.Fov>=60.f&&Frame.Fov<=120.f);
    if(Reduced||Modal){
     assert(Frame.Distance==I::SafeZoom(Zoom));
     assert(Frame.Fov==(std::isfinite(Fov)?I::Clamp(Fov,60.f,120.f):90.f));
    }
    const auto Next=I::AdaptiveCamera(24.f,874.f,Frame.Distance,.1f,Reduced,Modal);
    assert(Next.Distance>=250.f&&Next.Distance<=874.f);
    if(Reduced||Modal)assert(Next.Offset==0.f);
    if(Reduced)assert(Next.Distance==Frame.Distance);
   }
 assert(I::StepZoom(Bad,1)==515.f&&I::StepZoom(250.f,-1)==250.f&&I::StepZoom(850.f,1)==850.f);
 assert(I::StepFov(Bad,1)==95.f&&I::StepFov(60.f,-1)==60.f&&I::StepFov(120.f,1)==120.f);
 // Every dynamic mode, including malformed saved settings, stays in bounds.
 for(int F=50;F<=130;++F)for(int Mode=-1;Mode<=4;++Mode)
  for(int Mask=0;Mask<64;++Mask){
   const bool Reduced=Mask&16,Modal=Mask&32;
   const auto Frame=I::Framing(450.f,float(F),Mask&1,Mask&2,Mask&4,Mask&8,Reduced,Modal,Mode);
   assert(Frame.Fov>=60.f&&Frame.Fov<=120.f);
   if(Reduced||Modal||Mode<=0)assert(Frame.Fov==I::SafeFov(float(F)));
   else assert(Frame.Fov>=I::SafeFov(float(F)));
   const auto Normal=I::Framing(450.f,float(F),Mask&1,Mask&2,Mask&4,Mask&8,Reduced,Modal,2);
   assert(Frame.Distance==Normal.Distance);
  }
 assert(I::StepFovMode(0,-1)==0&&I::StepFovMode(3,1)==3);
 assert(I::Framing(450.f,90.f,true,false,false,false,false,false,0).Fov==90.f);
 assert(I::Framing(450.f,90.f,true,false,false,false,false,false,1).Fov==92.5f);
 assert(I::Framing(450.f,90.f,true,false,false,false,false,false,3).Fov==100.f);
 assert(I::StepShoulder(0,-1)==-1&&I::StepShoulder(0,1)==1);
 assert(I::StepShoulder(-1,-1)==-1&&I::StepShoulder(1,1)==1);
 for(int Side=-3;Side<=3;++Side)for(float Zoom:{Bad,250.f,450.f,850.f,9999.f})
  for(int Mask=0;Mask<32;++Mask){
   const bool Combat=Mask&1,Swim=Mask&2,Finisher=Mask&4,Reduced=Mask&8,Modal=Mask&16;
   const float X=I::ShoulderOffset(Side,Zoom,Combat,Swim,Finisher,Reduced,Modal);
   assert(std::isfinite(X)&&std::abs(X)<=75.f);
   if(Modal||Side==0)assert(X==0.f);
   else assert(Side<0?X<0.f:X>0.f);
   assert(I::ShoulderOffset(-Side,Zoom,Combat,Swim,Finisher,Reduced,Modal)==-X);
   const float Next=I::AdvanceShoulder(0.f,X,.1f,Reduced);
   assert(std::abs(Next)<=std::abs(X));
   if(Reduced)assert(Next==X);
  }
 assert(I::AdvanceShoulder(Bad,30.f,.1f,false)==30.f);
 assert(I::AdvanceShoulder(30.f,Bad,.1f,true)==0.f);
 const float ShoulderReference=I::AdvanceShoulder(-44.f,58.f,.1f,false);
 for(int Steps:{3,6,12,24}){
  float Offset=-44.f;
  for(int K=0;K<Steps;++K)Offset=I::AdvanceShoulder(Offset,58.f,.1f/Steps,false);
  assert(std::abs(Offset-ShoulderReference)<.001f);
 }

 for(int F=0;F<=180;++F){
  const float Base=I::SafeFov(float(F));
  assert(I::StepFov(float(F),-1)<=Base&&I::StepFov(float(F),1)>=Base);
  assert(I::Framing(450.f,Base,true,true,true,true,true,false).Fov==Base);
  assert(I::Framing(450.f,Base,true,true,true,true,false,true).Fov==Base);
 }
 assert(I::Framing(450.f,90.f,true,false,false,false,false,false).Fov==95.f);
 assert(I::Framing(450.f,90.f,true,true,false,false,false,false).Distance==490.f);
 assert(I::Framing(450.f,90.f,true,true,true,true,false,false).Distance==482.f);
 assert(I::AdvanceFov(Bad,95.f,.1f,false)==95.f);
 assert(I::AdvanceFov(95.f,90.f,.1f,true)==90.f);
 assert(I::AdvanceFov(90.f,95.f,Bad,false)==90.f);
 // Repeated one-frame occlusions must not allow dynamic FOV to flicker.
 for(int FPS:{30,60,120,240}){
  const float Delta=1.f/FPS;
  float Hold=0.f;
  for(int Frame=0;Frame<FPS*2;++Frame){
   Hold=I::ObstructionHold(Hold,(Frame%2)==0,Delta);
   assert(Hold>0.f&&Hold<=I::ObstructionHoldSeconds);
  }
  for(int Frame=0;Frame<FPS;++Frame)Hold=I::ObstructionHold(Hold,false,Delta);
  assert(Hold==0.f);
 }
 assert(I::ObstructionHold(Bad,false,.1f)==0.f);
 assert(I::ObstructionHold(.3f,false,Bad)==.3f);
 assert(I::ObstructionHold(Bad,true,Bad)==.3f);
 assert(I::AdvanceFov(90.001f,90.f,.1f,false)==90.f);
 const float FovReference=I::AdvanceFov(90.f,95.f,.1f,false);
 for(int Steps:{3,6,12,24}){
  float Fov=90.f;
  for(int K=0;K<Steps;++K)Fov=I::AdvanceFov(Fov,95.f,.1f/Steps,false);
  assert(std::abs(Fov-FovReference)<.001f);
 }
 const auto InvalidCamera=I::AdvanceCamera(Bad,Bad,Bad,Bad);
 assert(InvalidCamera.Offset==0.f&&InvalidCamera.Distance==450.f);
 const auto Frozen=I::AdvanceCamera(12.f,500.f,450.f,-1.f);
 assert(Frozen.Offset==12.f&&Frozen.Distance==500.f);
 const auto Hitch=I::AdvanceCamera(24.f,450.f,450.f,10.f);
 assert(Hitch.Offset==Reference.Offset&&Hitch.Distance==Reference.Distance);
 assert(!I::ConfirmedHit(0.f,-100.f,-1.f,40.f,4,true,true,false,false).Triggered);
 const auto Base = I::ConfirmedHit(0.f, -100.f, 1.f, 40.f,
    1, false, false, false, false);
 assert(Base.Triggered && Base.Offset >= 3.f && Base.Offset <= 5.f);
 assert(Base.LastAt == 1.f);
 const auto SameFrame = I::ConfirmedHit(Base.Offset, Base.LastAt, 1.01f,
    200.f, 12, true, true, false, false);
 assert(!SameFrame.Triggered && SameFrame.Offset == Base.Offset);
 assert(SameFrame.LastAt == Base.LastAt);

 const auto Later = I::ConfirmedHit(Base.Offset, Base.LastAt, 1.11f,
    40.f, 2, false, false, false, false);
 assert(Later.Triggered && Later.LastAt == 1.11f);
 assert(Later.Offset > Base.Offset && Later.Offset <= I::MaxImpulse);
 const auto Milestone = I::ConfirmedHit(0.f, -100.f, 1.f,
    40.f, 4, false, false, false, false);
 const auto Ordinary = I::ConfirmedHit(0.f, -100.f, 1.f,
    40.f, 3, false, false, false, false);
 assert(Milestone.Triggered && Milestone.Offset > Ordinary.Offset);
 const auto BossKill = I::ConfirmedHit(0.f, -100.f, 1.f,
    100.f, 12, true, true, false, false);
 assert(BossKill.Triggered && BossKill.Offset > Milestone.Offset);
 assert(BossKill.Offset <= 10.f);

 // Reduce Motion removes existing oscillation and refuses new impulses.
 const auto Reduced = I::ConfirmedHit(14.f, 0.f, 1.f,
    100.f, 12, true, true, true, false);
 assert(!Reduced.Triggered && Reduced.Offset == 0.f);
 const auto Menu = I::ConfirmedHit(5.f, 0.f, 1.f,
    100.f, 12, true, true, false, true);
 assert(!Menu.Triggered && Menu.Offset == 5.f);
 for (float Damage : {0.f, -1.f, std::numeric_limits<float>::infinity(),
                      std::numeric_limits<float>::quiet_NaN()}) {
  const auto Result = I::ConfirmedHit(3.f, 0.f, 1.f,
     Damage, 4, true, true, false, false);
  assert(!Result.Triggered && Result.Offset == 3.f);
 }
 const auto NonFiniteTime = I::ConfirmedHit(3.f, 0.f,
    std::numeric_limits<float>::quiet_NaN(), 100.f, 4, true, true, false, false);
 assert(!NonFiniteTime.Triggered && NonFiniteTime.Offset == 3.f);
 const auto NonFiniteOffset = I::ConfirmedHit(
    std::numeric_limits<float>::infinity(), -100.f, 1.f,
    30.f, 1, false, false, false, false);
 assert(NonFiniteOffset.Triggered && std::isfinite(NonFiniteOffset.Offset));
 const auto ZeroStage = I::ConfirmedHit(3.f, -100.f, 1.f,
    40.f, 0, false, false, false, false);
 assert(!ZeroStage.Triggered);
 const auto ClockReset = I::ConfirmedHit(4.f, 300.f, 1.f,
    40.f, 4, false, false, false, false);
 assert(ClockReset.Triggered && ClockReset.LastAt == 1.f);

 // Execution contact uses the same cooldown and never stacks another impulse.
 for(float Weight:{0.65f,1.f,1.35f,10.f})
  for(bool Boss:{false,true})for(bool Shatter:{false,true}){
   const auto Contact=I::ExecutionContact(0.f,-100.f,1.f,Weight,Boss,Shatter,false,false);
   assert(Contact.Triggered&&Contact.Offset>0.f&&Contact.Offset<=6.5f);
   const auto Same=I::ExecutionContact(Contact.Offset,Contact.LastAt,1.01f,Weight,Boss,Shatter,false,false);
   assert(!Same.Triggered&&Same.Offset==Contact.Offset);
   const auto Strong=I::ExecutionContact(18.f,0.f,1.f,Weight,Boss,Shatter,false,false);
   assert(!Strong.Triggered&&Strong.Offset==18.f);
   assert(I::ExecutionContact(10.f,0.f,1.f,Weight,Boss,Shatter,true,false).Offset==0.f);
   assert(!I::ExecutionContact(0.f,0.f,1.f,Weight,Boss,Shatter,false,true).Triggered);
  }
 assert(!I::ExecutionContact(0.f,0.f,Bad,1.f,true,true,false,false).Triggered);
 assert(!I::ExecutionContact(0.f,0.f,1.f,Bad,true,true,false,false).Triggered);
 float Offset = 0.f;
 float Last = -100.f;
 int Triggers = 0;
 for (int Frame=0; Frame<600; ++Frame) {
  // 120 high-damage spells per second. Visible response must not build
  // beyond the existing 24-unit camera arm safety limit.
  const auto R = I::ConfirmedHit(Offset, Last, static_cast<float>(Frame) / 120.f,
     10000.f, 12, true, true, false, false);
  Offset = R.Offset; Last = R.LastAt;
  Triggers += R.Triggered ? 1 : 0;
  assert(std::isfinite(Offset) && Offset >= 0.f && Offset <= I::MaxImpulse);
 }
 assert(Triggers > 0 && Triggers < 100);

 // Exhaustively exercise the same policy used by sword and spell callers.
 int Cases = 0;
 for (int Stage = -1; Stage <= 13; ++Stage)
  for (float Damage : {-1.f, 0.f, 1.f, 40.f, 120.f, 10000.f})
   for (float Current : {-5.f, 0.f, 12.f, 24.f, 80.f})
    for (bool Boss : {false, true}) for (bool Lethal : {false, true})
     for (bool ReducedMotion : {false, true}) for (bool MenuOpen : {false, true}) {
      const auto R = I::ConfirmedHit(Current, -100.f, 1.f, Damage, Stage,
       Boss, Lethal, ReducedMotion, MenuOpen);
      const bool Expected = Damage > 0.f && Stage >= 1 && !ReducedMotion && !MenuOpen;
      assert(R.Triggered == Expected);
      assert(std::isfinite(R.Offset) && R.Offset >= 0.f && R.Offset <= I::MaxImpulse);
      if (ReducedMotion) assert(R.Offset == 0.f);
      else if (!Expected) assert(R.Offset == I::Clamp(Current, 0.f, I::MaxImpulse));
      ++Cases;
     }
 std::cout << "Moonfall confirmed-hit policy: " << Cases << " combinations plus boundary and rapid-hit tests passed\n";
}
