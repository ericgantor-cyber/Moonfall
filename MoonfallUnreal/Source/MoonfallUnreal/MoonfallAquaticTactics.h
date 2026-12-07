#pragma once
#include <cmath>
namespace MoonfallAquaticTactics
{
    struct FBehavior {
        float PatrolRadius, PatrolRate, RecoveryDistance, StrafeDistance, RecoverySpeedScale;
    };
    constexpr FBehavior Behavior(int Id) {
        switch (Id) {
        case 1: return {45.f,0.35f,0.f,0.f,0.f};       // Pearlback braces
        case 2: return {105.f,0.85f,45.f,85.f,0.65f}; // Eel circles
        case 3: return {75.f,0.50f,85.f,30.f,0.70f};  // Stalker retreats
        case 4: return {95.f,0.65f,60.f,70.f,0.65f};  // Rare flanks
        case 5: return {35.f,0.25f,0.f,0.f,0.f};       // Leviathan rests
        default:return {80.f,0.55f,35.f,40.f,0.55f};  // Hunter repositions
        }
    }
    // Keep all authored grotto bounds: varying swim heights are presentation
    // and positioning within the original home envelope, not new territory.
    constexpr double HomeRadius=270.0;
    constexpr double HomeHalfDepth=55.0;
    constexpr double Tau=6.28318530717958647692;
    constexpr float PatrolHeight(int Id) {
        return Id==1?5.f:Id==2?38.f:Id==3?24.f:Id==4?32.f:Id==5?8.f:18.f;
    }
    constexpr float RecoveryHeight(int Id) {
        return Id==2?26.f:Id==3?14.f:Id==4?22.f:Id==0?10.f:0.f;
    }
    inline bool WithinTerritory(double DistanceSq,double Radius) {
        return std::isfinite(DistanceSq)&&DistanceSq>=0.0&&std::isfinite(Radius)
            &&Radius>=0.0&&Radius<=850.0&&DistanceSq<=Radius*Radius;
    }
    // A spherical radius alone permits creatures displaced above or below
    // their authored depth to attack or patrol instead of returning home.
    inline bool WithinHome(double DistanceSq,double HeightOffset,double Tolerance=0.0) {
        return std::isfinite(HeightOffset)&&std::isfinite(Tolerance)
            &&Tolerance>=0.0&&Tolerance<=10.0
            &&WithinTerritory(DistanceSq,HomeRadius+Tolerance)
            &&std::abs(HeightOffset)<=HomeHalfDepth+Tolerance;
    }
    inline bool CanEngage(bool NativeSwim,bool CachedSwim,bool InPocket,
                          double TargetHomeSq,double Awareness,double SelfHomeSq) {
        // An externally displaced creature must return home before attacking.
        return NativeSwim&&CachedSwim&&!InPocket
            &&WithinTerritory(TargetHomeSq,Awareness)&&WithinTerritory(SelfHomeSq,HomeRadius+10.0);
    }
    // Wrap angular phase rather than world time, eliminating the old 120s
    // patrol discontinuity. A stable identity offset separates same species.
    inline double PatrolAngle(double Now,double Rate,unsigned Identity,int Id) {
        if(!std::isfinite(Now)||Now<0.0||!std::isfinite(Rate)||Rate<=0.0||Rate>2.0) return 0.0;
        const double Period=Tau/Rate;
        return std::fmod(std::fmod(Now,Period)*Rate+Tau*double(Identity%16u)/16.0+double(Id),Tau);
    }
    // Approach range must depend on the upcoming move, not baseline reach.
    // The five-unit margin avoids settling outside a shorter attack's windup gate.
    inline bool ValidAttackReach(float Reach) {
        return std::isfinite(Reach)&&Reach>=50.f&&Reach<=350.f;
    }
    inline float ApproachDistance(float Reach) {
        return ValidAttackReach(Reach)?Reach-25.f:0.f;
    }
    inline bool MayCommitAttack(double DistanceSq,float Reach,double Now,double ReadyAt) {
        if(!ValidAttackReach(Reach)||!std::isfinite(DistanceSq)||DistanceSq<0.0
           ||!std::isfinite(Now)||Now<0.0||!std::isfinite(ReadyAt)||Now<ReadyAt)return false;
        const double StartDistance=double(Reach)-20.0;
        return DistanceSq<=StartDistance*StartDistance;
    }
    // Six steps cover the ordinary, rare and boss cycles without overflow.
    // Cancellation leaves the sequence unchanged; a resolved miss counts.
    constexpr int AfterResolvedAttack(int Sequence) {
        return Sequence<0||Sequence>=6?0:(Sequence+1)%6;
    }
    // Committed heavy attacks and missed strikes leave a larger punish window.
    // Phase acceleration still applies, without eliminating the recovery floor.
    inline float AttackRecovery(float Base,float PhaseScale,bool Special,bool Radial,bool Hit) {
        if(!std::isfinite(Base)||Base<=0.f||!std::isfinite(PhaseScale)||PhaseScale<=0.f)return 1.f;
        const float Time=Base*PhaseScale*(Special?1.15f:1.f)*(Radial?1.10f:1.f)+(Hit?0.f:0.45f);
        return Time<0.8f?0.8f:Time>5.f?5.f:Time;
    }
    // Recovery movement respects the next attack's own reach and species style.
    inline float RecoverySpacing(float NextReach,float Extra) {
        if(!std::isfinite(NextReach)||NextReach<50.f||NextReach>350.f
            ||!std::isfinite(Extra)||Extra<0.f)return 0.f;
        const float Distance=NextReach+Extra;
        return Distance>350.f?350.f:Distance;
    }
    constexpr int RecoveryDirection(int Sequence) { return Sequence%2==0?1:-1; }
    constexpr bool MayPatrol(bool Swimming,bool InPocket,bool Engaged,float HomeDistance) {
        return Swimming&&!InPocket&&!Engaged&&HomeDistance>=0.f&&HomeDistance<=850.f;
    }
    // At most one swept tangent adjustment, using only the unused part of
    // the original movement budget. Penetration and malformed hits fail closed.
    inline double SlideBudget(double StepLength,double HitTime,bool Blocking,bool Penetrating) {
        if(!Blocking||Penetrating||!std::isfinite(StepLength)||StepLength<=0.0
           ||!std::isfinite(HitTime)||HitTime<0.0||HitTime>=1.0)return 0.0;
        return StepLength*(1.0-HitTime);
    }
    // Engine collision recovery may consume more distance than hit time
    // suggests. Never spend more than the remaining measured movement.
    inline double MeasuredSlideBudget(double StepLength,double HitTime,double Travelled,bool Blocking,bool Penetrating) {
        const double Budget=SlideBudget(StepLength,HitTime,Blocking,Penetrating);
        if(Budget<=0.0||!std::isfinite(Travelled)||Travelled<0.0||Travelled>=StepLength)return 0.0;
        const double Remaining=StepLength-Travelled;
        return Budget<Remaining?Budget:Remaining;
    }
    // A displaced creature may slide toward home even before it can reach
    // the legal envelope, but neither existing boundary violation may grow.
    inline bool MaySlideWithinHome(double CurrentSq,double CurrentDepth,double CandidateSq,double CandidateDepth) {
        if(!std::isfinite(CurrentSq)||CurrentSq<0.0||!std::isfinite(CurrentDepth)
           ||!std::isfinite(CandidateSq)||CandidateSq<0.0||!std::isfinite(CandidateDepth))return false;
        if(WithinHome(CandidateSq,CandidateDepth))return true;
        const double R=HomeRadius*HomeRadius;
        const double BeforeR=CurrentSq>R?CurrentSq-R:0.0;
        const double AfterR=CandidateSq>R?CandidateSq-R:0.0;
        const double BeforeZ=std::abs(CurrentDepth)>HomeHalfDepth?std::abs(CurrentDepth)-HomeHalfDepth:0.0;
        const double AfterZ=std::abs(CandidateDepth)>HomeHalfDepth?std::abs(CandidateDepth)-HomeHalfDepth:0.0;
        return AfterR<=BeforeR&&AfterZ<=BeforeZ&&(AfterR<BeforeR||AfterZ<BeforeZ);
    }
    constexpr double SightMemorySeconds=1.5;
    inline bool MayInvestigate(bool Engaged,bool SightClear,double Now,double LastSeen) {
        return Engaged&&!SightClear&&std::isfinite(Now)&&std::isfinite(LastSeen)
            &&LastSeen>=0.0&&Now>=LastSeen&&Now-LastSeen<SightMemorySeconds;
    }
    inline bool ResolvedRecovery(double Now,double AttackAt,double RecoveryUntil) {
        return std::isfinite(Now)&&Now>=0.0&&std::isfinite(AttackAt)
            &&std::isfinite(RecoveryUntil)&&Now<RecoveryUntil&&AttackAt==RecoveryUntil;
    }
    // Brief hit reactions may suspend movement without erasing a genuine
    // recovery. Posture breaks and longer independent delays supersede it.
    inline bool PreserveRecoveryDuringFlinch(double Now,double AttackAt,double RecoveryUntil,
                                              double MinimumReadyAt,bool PostureBroken) {
        return !PostureBroken&&ResolvedRecovery(Now,AttackAt,RecoveryUntil)
            &&std::isfinite(MinimumReadyAt)&&MinimumReadyAt<=RecoveryUntil;
    }
    // Only completed attacks cause a retreat or brace; acquisition delays
    // still permit approaching. Never reposition during committed windup.
    constexpr bool MayReposition(bool SightClear,bool Recovering,bool WindingUp) {
        return SightClear&&Recovering&&!WindingUp;
    }
}
