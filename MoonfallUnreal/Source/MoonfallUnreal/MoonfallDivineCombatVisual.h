#pragma once
#include "MoonfallDivineAbilities.h"
#include <cmath>
namespace MoonfallDivineCombatVisual {
using namespace MoonfallDivineAbilities;
struct Pose { float Charge=0.f, Brace=0.f, Reach=0.f, Sweep=0.f, Lift=0.f; };
inline float Smooth(float X) {
 const float T=X<0.f?0.f:X>1.f?1.f:X;
 return T*T*(3.f-2.f*T);
}
enum class Outcome { None, ResolvedInside, ResolvedOutside, Interrupted };
struct RecoveryPose { float Release=0.f, Settle=0.f, Recoil=0.f; };
inline RecoveryPose SampleRecovery(Outcome O,float Elapsed,bool ReduceMotion){
 if(ReduceMotion||!std::isfinite(Elapsed)||Elapsed<0.f)return {};
 if(O==Outcome::Interrupted){
  if(Elapsed>=0.25f)return {};
  return {0.f,0.f,1.f-Smooth(Elapsed/0.25f)};
 }
 if(O!=Outcome::ResolvedInside&&O!=Outcome::ResolvedOutside)return {};
 if(Elapsed>=0.45f)return {};
 const float T=Elapsed/0.45f;
 return {1.f-Smooth(T/0.35f),Smooth(T/0.35f)*(1.f-Smooth((T-0.35f)/0.65f)),0.f};
}
// Only catalog-owned moves can drive a divine pose. Canonical geometry and
// centering remain authoritative even if a caller supplies a modified move.
inline const Move* OwnedMove(God G,Move M){
 const auto* Pool=Moves(G);
 if(!Pool||!M.Id)return nullptr;
 for(int I=0;I<(G==God::Dom?12:8);++I)
  if(std::string_view(M.Id)==Pool[I].Id&&M.Geometry==Pool[I].Geometry)return &Pool[I];
 return nullptr;
}
// Distinct follow-through and interrupted-cast silhouettes, within the
// existing cosmetic recovery windows. No gameplay timing is altered.
struct RecoveryTiming { float Release=1.f, Settle=1.f, Recoil=1.f; };
inline RecoveryTiming SequenceRecovery(Shape Geometry,float T){
 if(!std::isfinite(T)||T<0.f||T>1.f)return {};
 const float Late=Smooth(T);
 const float Early=1.f-Late;
 const float Mid=Smooth(T/.4f)*(1.f-Smooth((T-.6f)/.4f));
 const auto W=[](float V){return .70f+.30f*V;};
 switch(Geometry){
  case Shape::Lane: return {W(Early),W(Late),W(Early)};
  case Shape::Cross: return {W(Mid),W(Early),W(Mid)};
  case Shape::TwinLanes: return {W(Early),W(Mid),W(Late)};
  case Shape::Prison: return {W(Late),W(Mid),W(Early)};
  case Shape::TripleBurst: return {W(Mid),W(Late),W(Mid)};
  case Shape::Fork: return {W(Early),W(Early),W(Mid)};
  case Shape::Radial: return {W(Mid),W(Mid),W(Late)};
 }
 return {};
}
inline RecoveryPose SampleRecovery(God G,Move M,Outcome O,float Elapsed,bool ReduceMotion){
 const auto* Canonical=OwnedMove(G,M);
 if(!Canonical)return {};
 auto P=SampleRecovery(O,Elapsed,ReduceMotion);
 const int Index=static_cast<int>(G)-1;
 // Distinct follow-through silhouettes; all weights stay normalized.
 // "Outside" means outside the footprint, not a confirmed hit or miss.
 constexpr float Release[]={0.95f,0.80f,1.f,0.90f};
 constexpr float Settle[]={0.75f,1.f,0.85f,0.95f};
 constexpr float Recoil[]={0.80f,0.65f,0.95f,1.f};
 if(ReduceMotion||!std::isfinite(Elapsed)||Elapsed<0.f)return {};
 const auto Timing=SequenceRecovery(Canonical->Geometry,Elapsed/(O==Outcome::Interrupted?.25f:.45f));
 P.Release*=Release[Index]*(Canonical->CasterCentered?1.f:0.85f)*Timing.Release;
 P.Settle*=Settle[Index]*(O==Outcome::ResolvedOutside?0.85f:1.f)*Timing.Settle;
 P.Recoil*=Recoil[Index]*Timing.Recoil;
 return P;
}
// Only the resolved/cancelled cast's captured relic state can accent its
// existing recovery. Each active channel decays with its original envelope;
// no new motion is introduced after expiry or under reduced motion.
inline RecoveryPose AccentRelicRecovery(God G,RecoveryPose P,bool Active,bool ReduceMotion){
 if(ReduceMotion||!Moves(G))return {};
 for(float V:{P.Release,P.Settle,P.Recoil})
  if(!std::isfinite(V)||V<0.f||V>1.f)return {};
 if(P.Recoil>0.f&&(P.Release>0.f||P.Settle>0.f))return {};
 if(!Active)return P;
 constexpr float Bias[4][3]={
  {.18f,.10f,.14f}, // Z: release
  {.12f,.20f,.10f}, // Nyra: settle
  {.14f,.12f,.20f}, // Morvella: recoil
  {.22f,.16f,.18f}  // Dom: release and recoil
 };
 const auto& B=Bias[static_cast<int>(G)-1];
 const auto Accent=[](float V,float Gain){return V+Gain*V*(1.f-V);};
 return {Accent(P.Release,B[0]),Accent(P.Settle,B[1]),Accent(P.Recoil,B[2])};
}
// Geometry-specific anticipation sequencing uses the committed windup clock.
// Multipliers are bounded and never increase the original silhouette budget.
struct ShapeTiming { float Brace=1.f, Reach=1.f, Sweep=1.f, Lift=1.f; };
inline ShapeTiming SequenceShape(Shape Geometry,float T){
 if(!std::isfinite(T)||T<0.f||T>1.f)return {};
 const float Early=1.f-Smooth((T-.20f)/.60f);
 const float Late=Smooth((T-.20f)/.60f);
 const float Middle=Smooth(T/.40f)*(1.f-Smooth((T-.60f)/.40f));
 const auto Weight=[](float V){return .55f+.45f*V;};
 switch(Geometry){
  case Shape::Lane: return {Weight(Early),Weight(Late),Weight(Middle),Weight(Early)};
  case Shape::Cross: return {Weight(Early),Weight(Middle),Weight(Late),Weight(Middle)};
  case Shape::TwinLanes: return {Weight(Middle),Weight(Late),Weight(Middle),Weight(Early)};
  case Shape::Prison: return {Weight(Late),Weight(Middle),Weight(Early),Weight(Late)};
  case Shape::TripleBurst: return {Weight(Middle),Weight(Late),Weight(Early),Weight(Middle)};
  case Shape::Fork: return {Weight(Early),Weight(Middle),Weight(Late),Weight(Early)};
  case Shape::Radial: return {Weight(Early),Weight(Early),Weight(Middle),Weight(Late)};
 }
 return {};
}
inline Pose Sample(God G,Move M,float Remaining,float Duration,bool ReduceMotion) {
 const auto* Canonical=OwnedMove(G,M);
 if(ReduceMotion||!Canonical||!std::isfinite(Remaining)||!std::isfinite(Duration)
     ||Duration<=0.f||Remaining<=0.f||Remaining>Duration)return {};
 M=*Canonical;
 const float T=1.f-Remaining/Duration;
 // Anticipation only. Impact and recovery remain owned by combat animation.
 const float Envelope=Smooth(T/0.30f)*(1.f-Smooth((T-0.85f)/0.15f));
 const int Index=static_cast<int>(G)-1;
 constexpr float Braces[]={0.8f,0.45f,0.95f,1.f};
 constexpr float Lifts[]={0.50f,0.90f,0.35f,0.85f};
 float Reach=M.CasterCentered?0.35f:0.9f;
 float Sweep=0.2f;
 switch(M.Geometry){
  case Shape::Lane: Reach=1.f;Sweep=0.35f;break;
  case Shape::Cross: Sweep=0.95f;break;
  case Shape::TwinLanes: Sweep=0.8f;break;
  case Shape::Prison: Reach=0.85f;Sweep=0.55f;break;
  case Shape::TripleBurst: Reach=1.f;Sweep=0.65f;break;
  case Shape::Fork: Reach=0.95f;Sweep=1.f;break;
  case Shape::Radial: Sweep=M.Inner>0.f?0.75f:0.45f;break;
 }
 const auto Timing=SequenceShape(M.Geometry,T);
 return {Envelope,Braces[Index]*Envelope*Timing.Brace,Reach*Envelope*Timing.Reach,
         Sweep*Envelope*Timing.Sweep,Lifts[Index]*Envelope*Timing.Lift};
}

// Relic anticipation accent follows the existing envelope. Never add motion
// at the beginning/end of the windup or in reduced-motion mode.
inline Pose AccentRelicPose(God G,Pose P,bool Active,bool ReduceMotion){
 if(ReduceMotion)return {};
 if(!Active||!Moves(G))return P;
 for(float V:{P.Charge,P.Brace,P.Reach,P.Sweep,P.Lift})
  if(!std::isfinite(V)||V<0.f||V>1.f)return {};
 constexpr float Bias[4][4]={
  {.12f,.16f,.08f,.06f}, // Z: deliberate reach
  {.06f,.08f,.14f,.18f}, // Nyra: expansive lift
  {.18f,.10f,.14f,.06f}, // Morvella: reaper brace
  {.14f,.14f,.18f,.16f}  // Dom: broad release
 };
 const auto& B=Bias[static_cast<int>(G)-1];
 const auto Accent=[&](float V,float Gain){return V+Gain*P.Charge*(1.f-V);};
 return {P.Charge,Accent(P.Brace,B[0]),Accent(P.Reach,B[1]),
         Accent(P.Sweep,B[2]),Accent(P.Lift,B[3])};
}
// Secondary ornament motion: bounded offsets only, never a combat transform.
inline bool ValidOrnamentLayers(Pose A,RecoveryPose R){
 for(float V:{A.Charge,A.Brace,A.Reach,A.Sweep,A.Lift,R.Release,R.Settle,R.Recoil})
  if(!std::isfinite(V)||V<0.f||V>1.f)return false;
 const bool Anticipating=A.Charge>0.f||A.Brace>0.f||A.Reach>0.f||A.Sweep>0.f||A.Lift>0.f;
 const bool Recovering=R.Release>0.f||R.Settle>0.f||R.Recoil>0.f;
 return !(Anticipating&&Recovering);
}
struct WingPose { float Fold=0.f, Span=1.f, Energy=0.f; };
inline WingPose SampleWings(God G,Pose A,RecoveryPose R,bool ReduceMotion){
 if(ReduceMotion||!Moves(G)||!ValidOrnamentLayers(A,R))return {};
 const bool Anticipating=A.Charge>0.f||A.Brace>0.f||A.Reach>0.f||A.Sweep>0.f||A.Lift>0.f;
 const int I=static_cast<int>(G)-1;
 constexpr float Fold[]={19.f,14.f,25.f,29.f};
 constexpr float Open[]={13.f,19.f,12.f,22.f};
 constexpr float Recoil[]={9.f,7.f,14.f,17.f};
 const float Energy=Anticipating?A.Charge:0.7f*R.Release+0.2f*R.Settle;
 return {Fold[I]*A.Brace-Open[I]*(0.65f*A.Lift+0.35f*A.Sweep+R.Release)
           +Recoil[I]*R.Recoil,
         1.f-0.10f*A.Brace+0.12f*A.Lift+0.10f*R.Release-0.08f*R.Recoil,
         Energy>1.f?1.f:Energy};
}


// Crown expansion and continuous emission follow the same exclusive layers.
// FlameMotion remains an independent accessibility gate in the renderer.
struct CrownPose { float Scale=1.f, Energy=0.f; };
inline CrownPose SampleCrown(God G,Pose A,RecoveryPose R,bool ReduceMotion){
 if(ReduceMotion||!Moves(G)||!ValidOrnamentLayers(A,R))return {};
 const int I=static_cast<int>(G)-1;
 constexpr float Expansion[]={0.07f,0.09f,0.06f,0.12f};
 constexpr float Compression[]={0.04f,0.03f,0.06f,0.07f};
 constexpr float Release[]={0.75f,0.85f,0.70f,0.90f};
 const float Energy=A.Charge+Release[I]*R.Release+0.1f*R.Settle;
 return {1.f+Expansion[I]*(0.6f*A.Charge+0.4f*A.Lift+R.Release)
           -Compression[I]*R.Recoil,Energy>1.f?1.f:Energy};
}


// Keep the particle count constant during combat; modulate only the
// existing cosmetic instances. No phase-dependent clock speed changes,
// which would otherwise cause particles to jump when energy changes.
struct ParticlePose { float TrailLength=1.f, TrailSize=1.f, EmberRadius=1.f, EmberRise=1.f, EmberSize=1.f; };
// Same particle count and clock. Only accent the already-present particles.
inline ParticlePose AccentRelicParticles(God G,ParticlePose P,float Charge,bool Active,bool ReduceMotion){
 if(ReduceMotion)return {};
 if(!Active||!Moves(G)||!std::isfinite(Charge)||Charge<=0.f||Charge>1.f)return P;
 for(float V:{P.TrailLength,P.TrailSize,P.EmberRadius,P.EmberRise,P.EmberSize})
  if(!std::isfinite(V)||V<=0.f)return {};
 constexpr float Trail[]={.18f,.22f,.14f,.25f};
 constexpr float Ember[]={.12f,.18f,.16f,.22f};
 const int I=static_cast<int>(G)-1;
 const auto Cap=[](float V){return V>1.8f?1.8f:V;};
 return {Cap(P.TrailLength+Trail[I]*Charge),Cap(P.TrailSize+.10f*Charge),
         Cap(P.EmberRadius+.10f*Charge),Cap(P.EmberRise+Ember[I]*Charge),
         Cap(P.EmberSize+.12f*Charge)};
}
inline ParticlePose SampleParticles(God G,Pose A,RecoveryPose R,float TransitionEnergy,bool ReduceMotion){
 if(ReduceMotion||!Moves(G)||!ValidOrnamentLayers(A,R)||
    !std::isfinite(TransitionEnergy)||TransitionEnergy<0.f||TransitionEnergy>1.f)return {};
 if(TransitionEnergy>0.f&&(A.Charge>0.f||A.Brace>0.f||A.Reach>0.f||A.Sweep>0.f||A.Lift>0.f||
    R.Release>0.f||R.Settle>0.f||R.Recoil>0.f))return {};
 const int I=static_cast<int>(G)-1;
 constexpr float Reach[]={0.30f,0.38f,0.24f,0.45f};
 constexpr float Rise[]={0.25f,0.40f,0.22f,0.45f};
 const float Drive=0.5f*A.Charge+0.5f*A.Sweep+R.Release+TransitionEnergy;
 const float Lift=A.Lift+R.Release+TransitionEnergy;
 return {1.f+Reach[I]*Drive-0.15f*R.Recoil,
         1.f+0.25f*Drive-0.2f*R.Recoil,
         1.f+0.20f*Drive-0.10f*R.Recoil,
         1.f+Rise[I]*Lift-0.10f*R.Recoil,
         1.f+0.20f*Drive-0.15f*R.Recoil};
}

}
