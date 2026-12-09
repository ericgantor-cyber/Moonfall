#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallCouncilPolicy.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDivineCombatVisual.h"
#include <cassert>
#include <limits>
int main(){
 using namespace MoonfallDivineAbilities;
 using MoonfallDivineCombatVisual::Sample;
 namespace V=MoonfallDivineCombatVisual;
 // Relic recovery accents must remain bounded, preserve all inactive
 // channels and expire with the original cosmetic recovery envelope.
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int J=0;J<(G==God::Dom?12:8);++J){
   const auto M=Moves(G)[J];
   for(auto O:{V::Outcome::ResolvedInside,V::Outcome::ResolvedOutside,V::Outcome::Interrupted}){
    const float D=O==V::Outcome::Interrupted?.25f:.45f;
    for(int I=0;I<=100;++I){
     const auto Base=V::SampleRecovery(G,M,O,D*(float(I)/100.f),false);
     const auto P=V::AccentRelicRecovery(G,Base,true,false);
     assert(P.Release>=Base.Release&&P.Release<=1.f);
     assert(P.Settle>=Base.Settle&&P.Settle<=1.f);
     assert(P.Recoil>=Base.Recoil&&P.Recoil<=1.f);
     assert((P.Release==0.f)==(Base.Release==0.f));
     assert((P.Settle==0.f)==(Base.Settle==0.f));
     assert((P.Recoil==0.f)==(Base.Recoil==0.f));
     const auto Normal=V::AccentRelicRecovery(G,Base,false,false);
     assert(Normal.Release==Base.Release&&Normal.Settle==Base.Settle&&Normal.Recoil==Base.Recoil);
     const auto Static=V::AccentRelicRecovery(G,Base,true,true);
     assert(Static.Release==0.f&&Static.Settle==0.f&&Static.Recoil==0.f);
     if(I==100)assert(P.Release==0.f&&P.Settle==0.f&&P.Recoil==0.f);
    }
   }
  }
 }
 assert(V::AccentRelicRecovery(God::None,{.5f,0,0},true,false).Release==0.f);
 assert(V::AccentRelicRecovery(God::Z,{.5f,0,.5f},true,false).Release==0.f);
 assert(V::AccentRelicRecovery(God::Z,{std::numeric_limits<float>::quiet_NaN(),0,0},true,false).Release==0.f);
 assert(V::AccentRelicRecovery(God::Dom,{.5f,0,0},true,false).Release>
        V::AccentRelicRecovery(God::Nyra,{.5f,0,0},true,false).Release);
 // Recovery shape sequencing remains continuous, bounded and independent
 // of attack resolution and gameplay recovery time.
 for(Shape S:{Shape::Lane,Shape::Cross,Shape::TwinLanes,Shape::Prison,
              Shape::TripleBurst,Shape::Fork,Shape::Radial}){
  auto Prev=V::SequenceRecovery(S,0.f);
  for(int I=1;I<=1000;++I){
   const auto W=V::SequenceRecovery(S,I/1000.f);
   for(float X:{W.Release,W.Settle,W.Recoil})assert(X>=.70f&&X<=1.f);
   assert(std::abs(W.Release-Prev.Release)<.003f);
   assert(std::abs(W.Settle-Prev.Settle)<.003f);
   assert(std::abs(W.Recoil-Prev.Recoil)<.003f);
   Prev=W;
  }
 }
 assert(V::SequenceRecovery(Shape::Lane,.1f).Release>V::SequenceRecovery(Shape::Lane,.9f).Release);
 assert(V::SequenceRecovery(Shape::Prison,.1f).Release<V::SequenceRecovery(Shape::Prison,.9f).Release);
 assert(V::SequenceRecovery(Shape::Cross,.5f).Recoil>V::SequenceRecovery(Shape::Cross,0.f).Recoil);
 assert(V::SequenceRecovery(Shape::Radial,.9f).Recoil>V::SequenceRecovery(Shape::Radial,.1f).Recoil);
 assert(V::SequenceRecovery(Shape::Lane,std::numeric_limits<float>::infinity()).Release==1.f);
 assert(V::SequenceRecovery(static_cast<Shape>(99),.5f).Settle==1.f);
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int J=0;J<(G==God::Dom?12:8);++J){
   const auto M=Moves(G)[J];
   for(auto O:{V::Outcome::ResolvedInside,V::Outcome::ResolvedOutside,V::Outcome::Interrupted}){
    const float Duration=O==V::Outcome::Interrupted?.25f:.45f;
    for(int I=0;I<=100;++I){
     const float Time=Duration*(float(I)/100.f);
     const auto P=V::SampleRecovery(G,M,O,Time,false);
     for(float X:{P.Release,P.Settle,P.Recoil})assert(X>=0.f&&X<=1.f);
     if(O==V::Outcome::Interrupted)assert(P.Release==0.f&&P.Settle==0.f);
     else assert(P.Recoil==0.f);
     if(I==100)assert(P.Release==0.f&&P.Settle==0.f&&P.Recoil==0.f);
     const auto Static=V::SampleRecovery(G,M,O,Time,true);
     assert(Static.Release==0.f&&Static.Settle==0.f&&Static.Recoil==0.f);
    }
   }
  }
 }
 // Every authored shape has bounded continuous timing, using only the
 // committed windup; lane reach and cross sweep grow toward release.
 for(Shape S:{Shape::Lane,Shape::Cross,Shape::TwinLanes,Shape::Prison,
              Shape::TripleBurst,Shape::Fork,Shape::Radial}){
  auto Prev=V::SequenceShape(S,0.f);
  for(int I=1;I<=1000;++I){
   const auto W=V::SequenceShape(S,I/1000.f);
   for(float X:{W.Brace,W.Reach,W.Sweep,W.Lift})assert(X>=.55f&&X<=1.f);
   assert(std::abs(W.Brace-Prev.Brace)<.004f);
   assert(std::abs(W.Reach-Prev.Reach)<.004f);
   assert(std::abs(W.Sweep-Prev.Sweep)<.004f);
   assert(std::abs(W.Lift-Prev.Lift)<.004f);
   Prev=W;
  }
 }
 const auto LaneEarly=V::SequenceShape(Shape::Lane,.35f);
 const auto LaneLate=V::SequenceShape(Shape::Lane,.75f);
 assert(LaneEarly.Brace>LaneLate.Brace&&LaneEarly.Reach<LaneLate.Reach);
 assert(V::SequenceShape(Shape::Cross,.35f).Sweep<V::SequenceShape(Shape::Cross,.75f).Sweep);
 assert(V::SequenceShape(Shape::Radial,.35f).Lift<V::SequenceShape(Shape::Radial,.75f).Lift);
 assert(V::SequenceShape(Shape::Prison,.35f).Brace<V::SequenceShape(Shape::Prison,.75f).Brace);
 assert(V::SequenceShape(Shape::Lane,std::numeric_limits<float>::quiet_NaN()).Reach==1.f);
 assert(V::SequenceShape(static_cast<Shape>(99),.5f).Reach==1.f);
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int J=0;J<(G==God::Dom?12:8);++J){
   const auto M=Moves(G)[J];
   const auto Early=Sample(G,M,M.Windup*.65f,M.Windup,false);
   const auto Late=Sample(G,M,M.Windup*.25f,M.Windup,false);
   assert(Early.Charge==1.f&&Late.Charge==1.f);
   assert(Early.Brace!=Late.Brace||Early.Reach!=Late.Reach||
          Early.Sweep!=Late.Sweep||Early.Lift!=Late.Lift);
   const auto Static=Sample(G,M,M.Windup*.65f,M.Windup,true);
   assert(Static.Charge==0.f&&Static.Brace==0.f&&Static.Reach==0.f&&Static.Sweep==0.f&&Static.Lift==0.f);
  }
 }
 for(int G=1;G<=4;++G)for(int I=0;I<=1000;++I){
  const auto GodId=static_cast<God>(G);
  const float T=I/1000.f;
  const V::Pose Base{T,T*.6f,T*.7f,T*.5f,T*.8f};
  const auto P=V::AccentRelicPose(GodId,Base,true,false);
  assert(P.Charge==Base.Charge);
  assert(P.Brace>=Base.Brace&&P.Brace<=1.f);
  assert(P.Reach>=Base.Reach&&P.Reach<=1.f);
  assert(P.Sweep>=Base.Sweep&&P.Sweep<=1.f);
  assert(P.Lift>=Base.Lift&&P.Lift<=1.f);
  assert(V::AccentRelicPose(GodId,Base,false,false).Lift==Base.Lift);
  assert(V::AccentRelicPose(GodId,Base,true,true).Charge==0.f);
  const auto Part=V::AccentRelicParticles(GodId,{},T,true,false);
  assert(Part.TrailLength>=1.f&&Part.TrailLength<=1.8f);
  assert(Part.EmberRise>=1.f&&Part.EmberRise<=1.8f);
  assert(V::AccentRelicParticles(GodId,{},T,true,true).TrailLength==1.f);
  if(I==0)assert(P.Brace==0.f&&P.Lift==0.f&&Part.TrailLength==1.f);
 }
 assert(V::AccentRelicPose(God::None,{},true,false).Charge==0.f);
 assert(V::AccentRelicParticles(God::Dom,{},std::numeric_limits<float>::quiet_NaN(),true,false).TrailLength==1.f);
 // Transformation openings must demonstrate a newly unlocked signature.
 // A canceled cast does not mutate the bag or consume its opener.
 for(unsigned Seed=0;Seed<128;++Seed)for(int Previous=0;Previous<4;++Previous)
 for(int Phase=Previous+1;Phase<=4;++Phase){
  Rotation R{};
  if(Previous>0){
   const int Old=Plan(R,Previous,Seed,0);
   assert(Commit(R,Previous,Old));
  }
  const auto Before=R;
  const int Opening=Plan(R,Phase,Seed,0);
  assert(Opening>=PoolCount(Phase-1)&&Opening<PoolCount(Phase));
  assert(Plan(R,Phase,Seed,0)==Opening);
  assert(R.Phase==Before.Phase&&R.Remaining==Before.Remaining&&R.Last==Before.Last);
  unsigned Seen=0;
  for(int I=0;I<PoolCount(Phase);++I){
   const int Index=Plan(R,Phase,Seed,I);
   assert(Index>=0&&Index<PoolCount(Phase)&&!(Seen&(1u<<Index)));
   Seen|=1u<<Index;
   assert(Commit(R,Phase,Index));
  }
  assert(Seen==(1u<<PoolCount(Phase))-1u);
  if(Phase>1)assert(Plan(R,Phase,Seed,PoolCount(Phase))!=R.Last);
 }

 static_assert(Identity("heaven_hell_ascendant")==God::None);
 static_assert(EncounterIdentity("heaven_hell_ascendant",false)==God::None);
 static_assert(EncounterIdentity("heaven_hell_ascendant",true)==God::Dom);
 static_assert(EncounterIdentity("z_void_reaper",false)==God::Z);
 for(unsigned Seed=0;Seed<128;++Seed){
  Rotation R{};
  for(int Phase=1;Phase<=4;++Phase){
   for(int Cast=0;Cast<12;++Cast){
    const auto Before=R;
    const int I=PlanForGod(God::Dom,R,Phase,Seed,Cast);
    assert(I==Cast%3);
    assert(Select(God::Dom,Phase,I).Id==DomMoves[(Phase-1)*3+I].Id);
    assert(PlanForGod(God::Dom,R,Phase,Seed,Cast)==I);
    assert(R.Phase==Before.Phase&&R.Last==Before.Last&&R.Remaining==Before.Remaining);
    assert(!CommitForGod(God::Dom,R,Phase,(I+1)%3));
    assert(CommitForGod(God::Dom,R,Phase,I));
   }
  }
 }
 // Dom's form tactics never shorten authored signatures or bypass caps.
 for(int Phase=1;Phase<=4;++Phase){
  const auto T=DomTactics(Phase);
  for(int I=0;I<=1000;++I){
   const float V=I*.01f;
   const float Damage=DomMeleeDamage(Phase,V);
   assert(Damage>=0.f&&Damage<=2.3f);
   assert(std::abs(Damage-std::fmin(2.3f,V*T.MeleeDamage))<.0001f);
   assert(DomMeleeWarning(Phase,V)>=T.MinMeleeTell);
   const float Recovery=DomRecovery(Phase,V,false);
   assert(Recovery>=.65f&&Recovery<=10.f);
   if(V>=.65f&&V<=10.f)assert(DomRecovery(Phase,V,true)==V);
  }
  assert(DomMeleeWarning(Phase,std::numeric_limits<float>::quiet_NaN())==T.MinMeleeTell);
  assert(DomMeleeDamage(Phase,std::numeric_limits<float>::infinity())==0.f);
  assert(DomRecovery(Phase,std::numeric_limits<float>::quiet_NaN(),false)==1.f);
 }
 assert(DomTactics(4).MeleeDamage>DomTactics(1).MeleeDamage);
 assert(DomTactics(4).MinMeleeTell>DomTactics(1).MinMeleeTell);
 assert(DomTactics(4).Recovery<DomTactics(1).Recovery);
 // Dom's preset creates exactly one authoritative opponent; other
 // presets retain all original clamped roster counts.
 for(int Requested=-32;Requested<=32;++Requested)for(bool Authority:{false,true}){
  assert(ArenaRosterCount(Requested,true,Authority)==(Requested>0&&Authority?1:0));
  assert(ArenaRosterCount(Requested,false,Authority)==(Requested<=0?0:Requested>12?12:Requested));
 }
 assert(ArenaRosterCount(std::numeric_limits<int>::max(),true,true)==1);
 assert(ArenaRosterCount(std::numeric_limits<int>::min(),true,true)==0);
 int Count=0;
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int I=0;I<(G==God::Dom?12:8);++I){
   const auto M=Moves(G)[I];
   ++Count;
   for(int J=0;J<=1000;++J){
    const float R=M.Windup*(1.f-float(J)/1000.f);
    const auto P=Sample(G,M,R,M.Windup,false);
    for(float Weight:{P.Charge,P.Brace,P.Reach,P.Sweep,P.Lift})
     assert(Weight>=0.f&&Weight<=1.f);
    if(J==0||J==1000)assert(P.Charge==0.f);
    const auto Static=Sample(G,M,R,M.Windup,true);
    assert(Static.Charge==0.f&&Static.Brace==0.f&&Static.Reach==0.f&&Static.Sweep==0.f&&Static.Lift==0.f);
   }
   assert(Sample(G,M,-1.f,M.Windup,false).Charge==0.f);
   assert(Sample(G,M,std::numeric_limits<float>::quiet_NaN(),M.Windup,false).Charge==0.f);
   assert(Sample(G,M,M.Windup*0.5f,M.Windup,false).Charge>0.f);
  }
 }
 using O=MoonfallDivineCombatVisual::Outcome;
 using MoonfallDivineCombatVisual::SampleRecovery;
 for(O Outcome:{O::ResolvedInside,O::ResolvedOutside,O::Interrupted}){
  const float Duration=Outcome==O::Interrupted?0.25f:0.45f;
  for(int I=0;I<=1000;++I){
   const float Elapsed=Duration*float(I)/1000.f;
   const auto P=SampleRecovery(Outcome,Elapsed,false);
   for(float Weight:{P.Release,P.Settle,P.Recoil})assert(Weight>=0.f&&Weight<=1.f);
   if(Outcome==O::Interrupted)assert(P.Release==0.f&&P.Settle==0.f);
   else assert(P.Recoil==0.f);
   const auto Static=SampleRecovery(Outcome,Elapsed,true);
   assert(Static.Release==0.f&&Static.Settle==0.f&&Static.Recoil==0.f);
  }
  const auto End=SampleRecovery(Outcome,Duration,false);
  assert(End.Release==0.f&&End.Settle==0.f&&End.Recoil==0.f);
  const auto Bad=SampleRecovery(Outcome,std::numeric_limits<float>::quiet_NaN(),false);
  assert(Bad.Release==0.f&&Bad.Settle==0.f&&Bad.Recoil==0.f);
 }
 assert(SampleRecovery(O::ResolvedInside,0.f,false).Release==1.f);
 assert(SampleRecovery(O::Interrupted,0.f,false).Recoil==1.f);
 assert(SampleRecovery(O::ResolvedOutside,0.2f,false).Settle>0.f);
 assert(SampleRecovery(O::None,0.f,false).Release==0.f);
 // Every canonical move supports distinct, bounded recovery, including
 // neutral invalid/reduced-motion states and exact endpoint expiry.
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int I=0;I<(G==God::Dom?12:8);++I){
   const auto M=Moves(G)[I];
   for(O Outcome:{O::ResolvedInside,O::ResolvedOutside,O::Interrupted}){
    const float Duration=Outcome==O::Interrupted?0.25f:0.45f;
    for(int J=0;J<=1000;++J){
     const float T=Duration*float(J)/1000.f;
     const auto P=SampleRecovery(G,M,Outcome,T,false);
     for(float W:{P.Release,P.Settle,P.Recoil})assert(W>=0.f&&W<=1.f);
     const auto Static=SampleRecovery(G,M,Outcome,T,true);
     assert(Static.Release==0.f&&Static.Settle==0.f&&Static.Recoil==0.f);
    }
    const auto End=SampleRecovery(G,M,Outcome,Duration,false);
    assert(End.Release==0.f&&End.Settle==0.f&&End.Recoil==0.f);
   }
   auto Modified=M;
   Modified.CasterCentered=!M.CasterCentered;
   Modified.Inner=M.Inner>0.f?0.f:100.f;
   const auto A=Sample(G,M,M.Windup*0.5f,M.Windup,false);
   const auto B=Sample(G,Modified,M.Windup*0.5f,M.Windup,false);
   assert(A.Reach==B.Reach&&A.Sweep==B.Sweep);
   assert(SampleRecovery(G,M,O::ResolvedInside,0.f,false).Release==
          SampleRecovery(G,Modified,O::ResolvedInside,0.f,false).Release);
   const auto Inside=SampleRecovery(G,M,O::ResolvedInside,0.2f,false);
   const auto Outside=SampleRecovery(G,M,O::ResolvedOutside,0.2f,false);
   assert(Inside.Settle>Outside.Settle);
  }
 }
 assert(SampleRecovery(God::Nyra,ZMoves[0],O::Interrupted,0.f,false).Recoil==0.f);
 assert(SampleRecovery(God::None,ZMoves[0],O::Interrupted,0.f,false).Recoil==0.f);
 assert(SampleRecovery(God::Z,Invalid,O::Interrupted,0.f,false).Recoil==0.f);
 assert(SampleRecovery(God::Z,ZMoves[0],O::Interrupted,0.f,false).Recoil!=
        SampleRecovery(God::Nyra,NyraMoves[0],O::Interrupted,0.f,false).Recoil);
 // The wing layer is bounded, neutral when disabled, and accepts only
 // mutually exclusive finite animation weights for every catalog move.
 using MoonfallDivineCombatVisual::SampleWings;
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int I=0;I<(G==God::Dom?12:8);++I){
   const auto M=Moves(G)[I];
   for(int J=0;J<=1000;++J){
    const float T=float(J)/1000.f;
    const auto A=Sample(G,M,M.Windup*(1.f-T),M.Windup,false);
    const auto W=SampleWings(G,A,{},false);
    assert(W.Fold>=-29.f&&W.Fold<=29.f&&W.Span>=0.89f&&W.Span<=1.23f&&W.Energy>=0.f&&W.Energy<=1.f);
    const auto Static=SampleWings(G,A,{},true);
    assert(Static.Fold==0.f&&Static.Span==1.f&&Static.Energy==0.f);
    for(O Outcome:{O::ResolvedInside,O::ResolvedOutside,O::Interrupted}){
     const auto R=SampleRecovery(G,M,Outcome,T*(Outcome==O::Interrupted?0.25f:0.45f),false);
     const auto V=SampleWings(G,{},R,false);
     assert(V.Fold>=-29.f&&V.Fold<=29.f&&V.Span>=0.89f&&V.Span<=1.23f&&V.Energy>=0.f&&V.Energy<=1.f);
     if(J==1000)assert(V.Fold==0.f&&V.Span==1.f&&V.Energy==0.f);
    }
   }
  }
 }
 const auto InvalidWing=SampleWings(God::Z,{std::numeric_limits<float>::quiet_NaN(),0,0,0,0},{},false);
 assert(InvalidWing.Fold==0.f&&InvalidWing.Span==1.f&&InvalidWing.Energy==0.f);
 const auto Overlap=SampleWings(God::Z,{1,1,1,1,1},{1,0,0},false);
 assert(Overlap.Fold==0.f&&Overlap.Span==1.f&&Overlap.Energy==0.f);
 const auto UnknownWing=SampleWings(God::None,{1,1,1,1,1},{},false);
 assert(UnknownWing.Fold==0.f&&UnknownWing.Span==1.f&&UnknownWing.Energy==0.f);
 // All crown profiles stay within the authored scale budget and restore
 // neutral exactly when the pose ends or reduced motion is requested.
 using MoonfallDivineCombatVisual::SampleCrown;
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int I=0;I<(G==God::Dom?12:8);++I){
   const auto M=Moves(G)[I];
   for(int J=0;J<=1000;++J){
    const float T=float(J)/1000.f;
    const auto A=Sample(G,M,M.Windup*(1.f-T),M.Windup,false);
    const auto C=SampleCrown(G,A,{},false);
    assert(C.Scale>=0.92f&&C.Scale<=1.13f&&C.Energy>=0.f&&C.Energy<=1.f);
    const auto Static=SampleCrown(G,A,{},true);
    assert(Static.Scale==1.f&&Static.Energy==0.f);
    if(J==0||J==1000)assert(C.Scale==1.f&&C.Energy==0.f);
    for(O Outcome:{O::ResolvedInside,O::ResolvedOutside,O::Interrupted}){
     const auto R=SampleRecovery(G,M,Outcome,T*(Outcome==O::Interrupted?0.25f:0.45f),false);
     const auto V=SampleCrown(G,{},R,false);
     assert(V.Scale>=0.92f&&V.Scale<=1.13f&&V.Energy>=0.f&&V.Energy<=1.f);
     if(J==1000)assert(V.Scale==1.f&&V.Energy==0.f);
    }
   }
  }
 }
 const auto InvalidCrown=SampleCrown(God::Z,{std::numeric_limits<float>::quiet_NaN(),0,0,0,0},{},false);
 assert(InvalidCrown.Scale==1.f&&InvalidCrown.Energy==0.f);
 const auto OverlapCrown=SampleCrown(God::Z,{1,1,1,1,1},{1,0,0},false);
 assert(OverlapCrown.Scale==1.f&&OverlapCrown.Energy==0.f);
 const auto UnknownCrown=SampleCrown(God::None,{1,1,1,1,1},{},false);
 assert(UnknownCrown.Scale==1.f&&UnknownCrown.Energy==0.f);
 assert(SampleCrown(God::Dom,{1,1,1,1,1},{},false).Scale>
        SampleCrown(God::Z,{1,1,1,1,1},{},false).Scale);
 using MoonfallDivineCombatVisual::SampleParticles;
 auto CheckParticle=[](const auto& P){
  assert(P.TrailLength>=0.84f&&P.TrailLength<=1.46f);
  assert(P.TrailSize>=0.79f&&P.TrailSize<=1.26f);
  assert(P.EmberRadius>=0.89f&&P.EmberRadius<=1.21f);
  assert(P.EmberRise>=0.89f&&P.EmberRise<=1.46f);
  assert(P.EmberSize>=0.84f&&P.EmberSize<=1.21f);
 };
 auto Neutral=[](const auto& P){
  assert(P.TrailLength==1.f&&P.TrailSize==1.f&&P.EmberRadius==1.f&&P.EmberRise==1.f&&P.EmberSize==1.f);
 };
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  for(int I=0;I<(G==God::Dom?12:8);++I){
   const auto M=Moves(G)[I];
   for(int J=0;J<=1000;++J){
    const float T=float(J)/1000.f;
    const auto A=Sample(G,M,M.Windup*(1.f-T),M.Windup,false);
    CheckParticle(SampleParticles(G,A,{},0.f,false));
    Neutral(SampleParticles(G,A,{},0.f,true));
    for(O Outcome:{O::ResolvedInside,O::ResolvedOutside,O::Interrupted}){
     const auto R=SampleRecovery(G,M,Outcome,T*(Outcome==O::Interrupted?0.25f:0.45f),false);
     CheckParticle(SampleParticles(G,{},R,0.f,false));
     if(J==1000)Neutral(SampleParticles(G,{},R,0.f,false));
    }
    CheckParticle(SampleParticles(G,{},{},T,false));
   }
  }
 }
 Neutral(SampleParticles(God::None,{},{},1.f,false));
 Neutral(SampleParticles(God::Z,{1,1,1,1,1},{1,0,0},0.f,false));
 Neutral(SampleParticles(God::Z,{1,1,1,1,1},{},1.f,false));
 Neutral(SampleParticles(God::Z,{},{},std::numeric_limits<float>::quiet_NaN(),false));
 Neutral(SampleParticles(God::Z,{},{},0.f,false));
 assert(SampleParticles(God::Dom,{},{},1.f,false).TrailLength>
        SampleParticles(God::Morvella,{},{},1.f,false).TrailLength);
 for(God Speaker:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  int Seen=0;
  for(God Other:{God::None,God::Z,God::Nyra,God::Morvella,God::Dom,static_cast<God>(99)}){
   const bool Known=Other!=God::None&&Other!=static_cast<God>(99)&&Other!=Speaker;
   assert(KnowsGod(Speaker,Other)==Known);
   assert(KnowsGod(Other,Speaker)==Known);
   assert((RecognitionLine(Speaker,Other)[0]!='\0')==Known);
  }
  for(int Phase=2;Phase<=4;++Phase){
   const God Other=RecalledGod(Speaker,Phase);
   assert(KnowsGod(Speaker,Other));
   const int Bit=1<<static_cast<int>(Other);
   assert((Seen&Bit)==0);
   Seen|=Bit;
  }
  assert(RecalledGod(Speaker,1)==God::None);
  assert(RecalledGod(Speaker,5)==God::None);
 }
 assert(RecalledGod(God::None,2)==God::None);
 assert(RecognitionLine(static_cast<God>(99),God::Z)[0]=='\0');
 for(int Mask=-1;Mask<=16;++Mask){
  assert(ValidDefeatHistory(Mask)==(Mask>=0&&Mask<=15));
  for(God Speaker:{God::None,God::Z,God::Nyra,God::Morvella,God::Dom,static_cast<God>(99)}){
   const int Bit=GodBit(Speaker);
   assert(RecordDefeat(RecordDefeat(Mask,Speaker),Speaker)==RecordDefeat(Mask,Speaker));
   if(ValidDefeatHistory(Mask))assert(RecordDefeat(Mask,Speaker)==(Mask|Bit));
   else assert(RecordDefeat(Mask,Speaker)==Mask);
   for(int Phase=0;Phase<=5;++Phase){
    const auto Other=RecalledGod(Speaker,Phase);
    const char* Line=PhaseLore(Speaker,Phase,Mask);
    if(!ValidDefeatHistory(Mask)||!KnowsGod(Speaker,Other))assert(Line[0]=='\0');
    else if(HasDefeat(Mask,Other))assert(std::string_view(Line)==DefeatReaction(Speaker,Other,Mask));
    else assert(std::string_view(Line)==RecognitionLine(Speaker,Other));
   }
  }
 }
 for(int H=0;H<16;++H)for(int I=0;I<6;++I){
  const auto P=MoonfallCouncil::Pairs[I];
  assert(MoonfallCouncil::PairIndex(P.A,P.B)==I&&MoonfallCouncil::PairIndex(P.B,P.A)==I);
  assert(MoonfallCouncil::Available(P,H)==(!HasDefeat(H,P.A)&&!HasDefeat(H,P.B)));
 }
 for(int Score=-120;Score<=120;++Score)for(int T=0;T<4;++T){
  const auto Topic=static_cast<MoonfallCouncil::Topic>(T);const auto V=MoonfallCouncil::UpdateStanding(Score,Topic);
  assert(V>=-100&&V<=100);
  for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom})assert(MoonfallCouncil::Opening(G,Topic)[0]&&MoonfallCouncil::Reply(G,Topic)[0]);
 }
 for(int A=0;A<=5;++A)for(int B=0;B<=5;++B)
  assert(IsDivineFamily(static_cast<God>(A),static_cast<God>(B))==(A>=1&&A<=4&&B>=1&&B<=4&&A!=B));
 for(int Trust=0;Trust<=100;++Trust)for(int Score=-100;Score<=100;++Score){
  using namespace MoonfallCouncil;
  const FamilyState State{Score,Trust};
  const int Record=PackFamily(State);
  assert(ValidFamilyRecord(Record));
  const auto Restored=UnpackFamily(Record);
  assert(Restored.Standing==Score&&Restored.Trust==Trust);
  assert(BondFor(State,true)==FamilyBond::Mourning);
  for(int T=0;T<4;++T){
   const auto Next=AdvanceFamily(State,static_cast<Topic>(T));
   assert(Next.Trust>=0&&Next.Trust<=100&&Next.Standing>=-100&&Next.Standing<=100);
  }
 }
 assert(!MoonfallCouncil::ValidFamilyRecord(-1)&&!MoonfallCouncil::ValidFamilyRecord(20301));
 // Family events remain bounded and cannot replace grief or create a
 // betrayal between relatives without an established trust relationship.
 for(int Trust=0;Trust<=100;Trust+=5)for(int Score=-100;Score<=100;Score+=5)
 for(int Round=0;Round<12;++Round)for(int PairId=0;PairId<6;++PairId)
 for(int T=0;T<4;++T){
  using namespace MoonfallCouncil;
  const FamilyState Old{Score,Trust};const auto TopicId=static_cast<Topic>(T);
  const auto Event=SelectFamilyEvent(Old,TopicId,Round,PairId,false);
  const auto Next=ResolveFamilyEvent(Old,TopicId,Event);
  assert(ValidFamilyRecord(PackFamily(Next)));
  assert(Next.Trust>=0&&Next.Trust<=100&&Next.Standing>=-100&&Next.Standing<=100);
  assert(SelectFamilyEvent(Old,TopicId,Round,PairId,true)==FamilyEvent::Grief);
  if(Event==FamilyEvent::Betrayal)assert(Trust>=60&&Score>=15&&TopicId==Topic::Dispute);
  if(Event==FamilyEvent::Reconciliation)assert(TopicId==Topic::Accord&&Next.Trust>=Trust&&Next.Standing>=Score&&(Next.Trust>Trust||Next.Standing>Score));
 }
 for(int G=0;G<=100;++G)for(int B=0;B<=99;++B)for(int R=0;R<=99;R+=11)for(int O=0;O<2;++O){
  using namespace MoonfallCouncil;
  const FamilyMemory M{B,R,G,O!=0};
  const auto Packed=PackMemory(M);const auto Decoded=UnpackMemory(Packed);
  assert(ValidFamilyMemory(Packed)&&Decoded.Betrayals==B&&Decoded.Repairs==R&&Decoded.Grudge==G&&Decoded.Oath==M.Oath);
  const auto Broken=RememberEvent(M,FamilyEvent::Betrayal);
  assert(!Broken.Oath&&Broken.Betrayals==(M.Oath?ClampFamily(B+1,0,99):B));
  const auto Healed=RememberEvent(M,FamilyEvent::Reconciliation);
  assert(Healed.Betrayals==B&&Healed.Grudge<=G);
  assert(RememberedEvent({50,80},M,Topic::Dispute,0,0,false)!=FamilyEvent::Betrayal||M.Oath);
  assert(RememberedEvent({50,80},M,Topic::Dispute,0,0,true)==FamilyEvent::Grief);
 }
 assert(!MoonfallCouncil::ValidFamilyMemory(-1)&&!MoonfallCouncil::ValidFamilyMemory(2020000));
 // Family memory affects boss phase lore without changing encounter damage.
 for(int A=1;A<=4;++A)for(int B=1;B<=4;++B)if(A!=B)
 for(int H=0;H<16;++H)for(int Grudge=0;Grudge<=100;Grudge+=5)
 for(int Trust=0;Trust<=100;Trust+=20)for(int Score=-100;Score<=100;Score+=20)
 for(int Oath=0;Oath<2;++Oath)for(int Betrayal=0;Betrayal<2;++Betrayal){
  using namespace MoonfallCouncil;
  const auto Speaker=static_cast<God>(A),Other=static_cast<God>(B);
  const auto Tone=CombatTone(Speaker,Other,H,{Score,Trust},{Betrayal,0,Grudge,Oath!=0});
  if(HasDefeat(H,Other))assert(Tone==CombatFamilyTone::Mourning);
  else if(Grudge>=35)assert(Tone==CombatFamilyTone::Grudge);
  else if(Grudge>0)assert(Tone==CombatFamilyTone::Healing);
  const char* Line=CombatFamilyLine(Speaker,Tone);
  if(Tone==CombatFamilyTone::Recognition||Tone==CombatFamilyTone::Mourning)assert(Line[0]=='\0');
  else assert(Line[0]!='\0');
 }
 // Reject invalid enum values before offset arithmetic or matrix indexing.
 using namespace MoonfallCouncil;
 static_assert(CombatFamilyLine(God::Z,static_cast<CombatFamilyTone>(-2147483647-1))[0]=='\0');
 static_assert(CombatFamilyLine(God::Z,static_cast<CombatFamilyTone>(2147483647))[0]=='\0');
 static_assert(CombatFamilyLine(God::None,CombatFamilyTone::Oath)[0]=='\0');
 static_assert(CombatTone(God::Z,God::Z,0,{50,80},{1,0,100,true})==CombatFamilyTone::Recognition);
 static_assert(CombatTone(God::Z,God::Nyra,16,{50,80},{1,0,100,true})==CombatFamilyTone::Recognition);
 // Third-party politics must be grounded in a living relative's real oath.
 for(int A=1;A<=4;++A)for(int B=1;B<=4;++B)if(A!=B)
 for(int C=1;C<=4;++C)for(int H=0;H<16;++H)
 for(int TA=0;TA<=100;TA+=10)for(int TB=0;TB<=100;TB+=10)
 for(int OA=0;OA<2;++OA)for(int OB=0;OB<2;++OB){
  using namespace MoonfallCouncil;
  const Pair P{static_cast<God>(A),static_cast<God>(B)};
  const God Third=static_cast<God>(C);
  const FamilyState SA{30,TA},SB{30,TB};
  const FamilyMemory MA{0,0,0,OA!=0},MB{0,0,0,OB!=0};
  const auto V=AssessPoliticalPressure(P,Third,H,SA,MA,SB,MB,Topic::Dispute,FamilyEvent::Ordinary);
  if(C==A||C==B||!Available(P,H)||HasDefeat(H,Third)||(!OA&&!OB))assert(V.Pressure==PoliticalPressure::None);
  if(V.Pressure!=PoliticalPressure::None)assert(V.Strength>=25&&V.Third==Third);
  assert(AssessPoliticalPressure(P,Third,H,SA,MA,SB,MB,Topic::Dispute,FamilyEvent::Grief).Pressure==PoliticalPressure::None);
  const auto Alliance=AssessPoliticalPressure(P,Third,H,SA,MA,SB,MB,Topic::Accord,FamilyEvent::Ordinary);
  const bool ExpectedAlliance=C!=A&&C!=B&&Available(P,H)&&!HasDefeat(H,Third)&&OA&&OB&&TA>=50&&TB>=50;
  assert((Alliance.Pressure==PoliticalPressure::SharedAlliance)==ExpectedAlliance);
  const auto Split=AssessPoliticalPressure(P,Third,H,SA,MA,{-10,TB},MB,Topic::Dispute,FamilyEvent::Ordinary);
  if(Split.Pressure==PoliticalPressure::DividedLoyalty)assert(OA&&TA>=50&&TA-TB>=25&&!Split.Reverse);
  const auto State=ApplyPoliticalPressure({-100,0},V.Pressure);
  assert(State.Standing>=-100&&State.Trust>=0);
 }
 // Discovery is monotonic, idempotent, and excludes defeated witnesses.
 for(int M=-1;M<=16;++M)for(int H=-1;H<=16;++H)for(int G=0;G<=5;++G){
  const auto Speaker=static_cast<God>(G);
  const int Next=HearTestimony(M,Speaker,H);
  if(!ValidTestimonyMask(M)||!ValidDefeatHistory(H)||!IsKnownGod(Speaker)||HasDefeat(H,Speaker))assert(Next==M);
  else {assert(Next==(M|GodBit(Speaker)));assert(HearTestimony(Next,Speaker,H)==Next);}
 }
 static_assert(TestimonyCount(15)==4&&TestimonyCount(0)==0&&TestimonyCount(16)==0);
 static_assert(TestimonySummary(7,8)[0]!='\0');
 static_assert(TestimonySummary(0,15)[0]=='\0');
 // Exhaustive saved-cursor/availability scheduling, including dead gods.
 for(int C=0;C<1152;++C){
  const auto Cursor=UnpackCursor(C);
  assert(PackCursor(Cursor)==C);
  for(int H=0;H<16;++H)for(int M=0;M<64;++M){
   const auto Turn=SelectCouncilTurn(Cursor,M,H);
   int Expected=-1,Offset=0;
   for(;Offset<6;++Offset){const int I=(Cursor.Next+Offset)%6;
    if((M&(1<<I))&&Available(Pairs[I],H)){Expected=I;break;}}
   assert(Turn.PairId==Expected);
   if(Expected>=0){
    const int R=(Cursor.Round+(Cursor.Next+Offset)/6)%12;
    assert(Turn.Round==R&&Turn.Next.Next==(Expected+1)%6);
    assert(Turn.Next.Round==(R+(Expected==5?1:0))%12);
    assert(Turn.Next.Acknowledged==H&&ValidCouncilCursor(PackCursor(Turn.Next)));
    assert(!HasNewCouncilLoss(Turn.Next,H));
   }
  }
 }
 static_assert(!ValidCouncilCursor(-1)&&!ValidCouncilCursor(1152));
 // Dom's twelve resident homes fit the connected service annex.
 for(float X:{-1100.f,-850.f,-600.f}){
  assert(DuelResidentX(X,false)==X);
  assert(DuelResidentX(X,true)>=1900.f&&DuelResidentX(X,true)<=2400.f);
  assert(DuelResidentX(X,true)-200.f>1500.f);
 }
 for(int Requested=-1;Requested<=13;++Requested)for(int Attempts=-1;Attempts<=8;++Attempts)
 for(bool Authority:{false,true})for(bool Committed:{false,true})
  assert(CanAttemptDomSpawn(Requested,Authority,Committed,Attempts)==
   (Requested>0&&Authority&&!Committed&&Attempts>=0&&Attempts<6));
 for(int I=0;I<5;++I)for(bool Confirmed:{false,true}){
  const auto S=static_cast<DuelStatus>(I);
  const auto N=DuelAfterRemoval(S,Confirmed);
  assert(N==(S==DuelStatus::Active?(Confirmed?DuelStatus::Defeated:DuelStatus::Unavailable):S));
  assert(DuelAfterRemoval(N,false)==N);
  assert(DuelStatusLabel(S)[0]!='\0');
 }
 assert(Count==36);
 assert(Sample(God::Nyra,ZMoves[0],0.5f,1.f,false).Charge==0.f);
 assert(Sample(God::None,ZMoves[0],0.5f,1.f,false).Charge==0.f);
 assert(Sample(God::Z,Invalid,0.5f,1.f,false).Charge==0.f);
 assert(Sample(God::Z,ZMoves[0],0.5f,0.f,false).Charge==0.f);
 assert(Sample(God::Z,ZMoves[0],2.f,1.f,false).Charge==0.f);
}
