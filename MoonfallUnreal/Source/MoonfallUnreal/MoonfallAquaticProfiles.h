#pragma once
#include "CoreMinimal.h"
#include "MoonfallAquaticTactics.h"

namespace MoonfallAquatic
{
    struct FProfile {
        const TCHAR* Name;
        const TCHAR* Attack;
        float Health, Damage, Speed, Windup, Recovery, Reach;
        FVector Scale;
    };
    inline FProfile Profile(int32 Id)
    {
        switch (Id) {
        case 1: return {TEXT("Pearlback"), TEXT("SHELL RAM"), 85.f, 10.f, 105.f, 1.1f, 2.4f, 165.f, FVector(0.95f,0.75f,0.55f)};
        case 2: return {TEXT("Lantern Eel"), TEXT("SHOCK BITE"), 55.f, 9.f, 185.f, 0.75f, 1.9f, 180.f, FVector(1.65f,0.32f,0.32f)};
        case 3: return {TEXT("Kelp Stalker"), TEXT("LUNGE"), 70.f, 11.f, 170.f, 0.85f, 2.2f, 195.f, FVector(1.25f,0.4f,0.6f)};
        case 4: return {TEXT("Glassfin Rare"), TEXT("RAZOR FIN"), 115.f, 14.f, 180.f, 0.9f, 2.2f, 200.f, FVector(1.45f,0.45f,0.65f)};
        case 5: return {TEXT("Brineheart Leviathan"), TEXT("TIDAL CRUSH"), 240.f, 18.f, 110.f, 1.4f, 3.f, 220.f, FVector(1.7f,0.8f,0.7f)};
        default: return {TEXT("Saltveil Hunter"), TEXT("BITE"), 60.f, 8.f, 140.f, 0.8f, 2.f, 160.f, FVector(1.2f,0.48f,0.48f)};
        }
    }
    // One roll per authored slot per world. No extra spawns or repeated rolls.
    // The Leviathan remains guaranteed, Glassfin appears only in its own grotto.
    inline int32 SelectEncounter(int32 Slot, int32 Roll)
    {
        if (Slot < 0 || Slot > 5 || Roll < 0 || Roll > 99) return 0;
        if (Slot == 5) return 5;
        if (Slot == 4) return Roll < 25 ? 4 : (Roll - 25) % 4;
        if (Roll < 70) return Slot;
        return (Slot + 1 + (Roll - 70) % 3) % 4;
    }
    inline int32 Phase(int32 Id, float HealthFraction)
    {
        if (Id != 5 || !FMath::IsFinite(HealthFraction)) return 1;
        return HealthFraction <= 0.3f ? 3 : HealthFraction <= 0.65f ? 2 : 1;
    }
    struct FMove {
        const TCHAR* Name;
        float Reach, Damage, Windup, HalfAngleCos;
        bool bRadial, bUnblockable;
    };
    inline int32 SelectMove(int32 Id, int32 PhaseId, int32 Sequence)
    {
        if (Sequence < 0) return 0;
        if (Id >= 0 && Id <= 3) return Sequence % 3 == 2 ? 1 : 0;
        if (Id == 4) return Sequence % 2 == 1 ? 1 : 0;
        if (Id == 5 && PhaseId >= 2) {
            const int32 Cycle = Sequence % (PhaseId >= 3 ? 3 : 2);
            return Cycle;
        }
        return 0;
    }
    inline FMove Move(int32 Id, int32 MoveId)
    {
        const auto P = Profile(Id);
        // Ordinary species mix a distinctive telegraphed attack into each
        // three-move cycle. Every move retains a finite 3D hit envelope.
        if (MoveId == 1) {
            switch (Id) {
            case 0: return {TEXT("SALT VEIL SNAP"), 205.f, 11.f, 1.05f, 0.75f, false, false};
            case 1: return {TEXT("SHELL SPIN"), 200.f, 13.f, 1.40f, 0.f, true, false};
            case 2: return {TEXT("STATIC DISCHARGE"), 220.f, 12.f, 1.25f, 0.f, true, false};
            case 3: return {TEXT("STALKER PIERCER"), 160.f, 16.f, 1.10f, 0.85f, false, false};
            default: break;
            }
        }
        if (Id == 4 && MoveId == 1)
            return {TEXT("GLASSFIN SWEEP"), 245.f, 17.f, 1.2f, 0.f, true, false};
        if (Id == 5 && MoveId == 1)
            return {TEXT("UNDERTOW PULSE"), 295.f, 22.f, 1.6f, 0.f, true, true};
        if (Id == 5 && MoveId == 2)
            return {TEXT("BRINE LUNGE"), 280.f, 23.f, 1.25f, 0.85f, false, false};
        return {P.Attack, P.Reach + 20.f, P.Damage, P.Windup, 0.35f, false, false};
    }
    inline bool Hits(const FMove& M, const FVector& Offset, const FVector& LockedDirection)
    {
        if (Offset.ContainsNaN() || LockedDirection.ContainsNaN()) return false;
        if (Offset.SizeSquared() > FMath::Square(M.Reach)) return false;
        if (M.bRadial || Offset.IsNearlyZero()) return true;
        return !LockedDirection.IsNearlyZero()
            && FVector::DotProduct(Offset.GetSafeNormal(), LockedDirection.GetSafeNormal()) >= M.HalfAngleCos;
    }
    // Water dampens flame; frost and arcane are reliable alternatives.
    // Species affinities are preview-local, not campaign elemental mastery.
    constexpr float SpellAffinity(int32 Id,int32 School) {
        if(Id<0||Id>5||School<0||School>5||School==3)return 1.f;
        if(School==0)return Id==2?0.90f:0.80f;
        if(School==1)return Id==5?1.05f:Id==2?1.10f:1.20f;
        if(School==2)return Id==1?1.20f:1.05f;
        if(School==4)return Id==2?0.85f:Id==5?0.95f:1.15f;
        if(School==5)return Id==3?0.85f:Id==1?1.10f:1.f;
        return 1.f;
    }
    constexpr float SwordAffinity(int32 Id,int32 Angle) {
        if(Angle<0||Angle>3)return 1.f;
        return Id==1?(Angle==0?1.10f:0.85f):Id==3&&Angle==0?0.90f:1.f;
    }
    constexpr float FrostSwimScale(int32 Id) {
        return Id>=0&&Id<5?0.80f:Id==5?0.92f:1.f;
    }
    constexpr float FrostDuration(int32 Id){return Id<0||Id>5?0.f:Id==5?1.25f:Id==2?1.5f:2.f;}
    constexpr float StormRecoveryBonus(int32 Id){return Id<0||Id>5?0.f:Id==2?0.10f:Id==5?0.12f:0.30f;}
    constexpr float StormCooldown=4.f;
    // A storm hit only extends an actual resolved aquatic attack's recovery.
    // A generic delay from losing sight or acquiring a target is not recovery.
    inline bool CanExtendStormRecovery(int32 Id,float Now,float AttackAt,float RecoveryUntil,float ReadyAt,float WindupAt){
        const float Bonus=StormRecoveryBonus(Id);
        return Bonus>0.f&&FMath::IsFinite(Now)&&Now>=0.f
            &&FMath::IsFinite(AttackAt)&&FMath::IsFinite(RecoveryUntil)
            &&FMath::IsFinite(ReadyAt)&&FMath::IsFinite(WindupAt)
            &&WindupAt<0.f&&Now>=ReadyAt&&MoonfallAquaticTactics::ResolvedRecovery(Now,AttackAt,RecoveryUntil)
            &&FMath::IsFinite(AttackAt+Bonus)&&AttackAt+Bonus>AttackAt
            &&FMath::IsFinite(Now+StormCooldown)&&Now+StormCooldown>Now;
    }
    inline float RecoveryScale(int32 PhaseId) { return PhaseId == 3 ? 0.72f : PhaseId == 2 ? 0.85f : 1.f; }
}
