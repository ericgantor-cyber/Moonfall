#include "MoonfallAquaticProfiles.h"
#include "MoonfallAquaticArt.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallAquaticProfilesTest, "Moonfall.Traversal.AquaticProfiles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallAquaticProfilesTest::RunTest(const FString& Parameters)
{
    TSet<FString> Names;
    for (int32 Id = 0; Id < 6; ++Id) {
        const auto P = MoonfallAquatic::Profile(Id);
        Names.Add(FString(P.Name));
        TestTrue(TEXT("Positive health and damage"), P.Health > 0.f && P.Damage > 0.f);
        TestTrue(TEXT("Readable windup"), P.Windup >= 0.7f && P.Windup <= 1.5f);
        TestTrue(TEXT("Bounded speed and reach"), P.Speed <= 200.f && P.Reach <= 220.f);
        TestTrue(TEXT("Positive recovery"), P.Recovery > 0.f);
    }
    for (int32 Slot = 0; Slot < 6; ++Slot) {
        int32 Authored = 0;
        for (int32 Roll = 0; Roll < 100; ++Roll) {
            const int32 Id = MoonfallAquatic::SelectEncounter(Slot, Roll);
            if (Id == Slot) ++Authored;
            TestTrue(TEXT("Valid encounter selection"), Id >= 0 && Id <= 5);
            TestTrue(TEXT("Rare restricted to its own grotto"), Id != 4 || Slot == 4);
            TestTrue(TEXT("Leviathan restricted to final grotto"), Id != 5 || Slot == 5);
        }
        TestEqual(TEXT("Exact authored encounter chance"), Authored, Slot == 5 ? 100 : Slot == 4 ? 25 : 70);
    }
    TestEqual(TEXT("Invalid slot fails to default"), MoonfallAquatic::SelectEncounter(9, 50), 0);
    TestEqual(TEXT("Invalid roll fails to default"), MoonfallAquatic::SelectEncounter(5, 100), 0);
    TestEqual(TEXT("Six distinct names"), Names.Num(), 6);
    TestEqual(TEXT("Invalid profile uses default"), MoonfallAquatic::Profile(-1).Health, 60.f);
    TestEqual(TEXT("Ordinary creature has no phase changes"), MoonfallAquatic::Phase(0,0.1f), 1);
    TestEqual(TEXT("Leviathan phase one"), MoonfallAquatic::Phase(5,0.66f), 1);
    TestEqual(TEXT("Leviathan phase two"), MoonfallAquatic::Phase(5,0.65f), 2);
    TestEqual(TEXT("Leviathan phase three"), MoonfallAquatic::Phase(5,0.3f), 3);
    TestTrue(TEXT("Bounded accelerated recovery"), MoonfallAquatic::RecoveryScale(3) >= 0.7f);
    using namespace MoonfallAquatic;
    for (int32 Id=0;Id<4;++Id) {
        TestEqual(TEXT("Ordinary creature opens with basic attack"),SelectMove(Id,1,0),0);
        TestEqual(TEXT("Third attack is species special"),SelectMove(Id,1,2),1);
        TestEqual(TEXT("Cycle returns to basic"),SelectMove(Id,1,3),0);
        const auto Special=Move(Id,1);
        TestTrue(TEXT("Species special has readable windup and bounded reach"),Special.Windup>=1.f&&Special.Reach<=220.f);
        TestTrue(TEXT("Special has a distinct name"),FString(Special.Name)!=FString(Move(Id,0).Name));
        TestFalse(TEXT("Special cannot strike beyond reach"),Hits(Special,FVector(Special.Reach+1.f,0,0),FVector::ForwardVector));
    }
    TestTrue(TEXT("Shell spin reaches rear"),Hits(Move(1,1),FVector(-100,0,0),FVector::ForwardVector));
    TestTrue(TEXT("Discharge reaches above"),Hits(Move(2,1),FVector(0,0,100),FVector::ForwardVector));
    TestFalse(TEXT("Piercer misses lateral swimmer"),Hits(Move(3,1),FVector(0,100,0),FVector::ForwardVector));
    TestEqual(TEXT("Rare alternates sweep"), SelectMove(4,1,1),1);
    TestEqual(TEXT("First boss phase has no specials"), SelectMove(5,1,2),0);
    TestEqual(TEXT("Second boss phase has pulse"), SelectMove(5,2,1),1);
    TestEqual(TEXT("Third boss phase has lunge"), SelectMove(5,3,2),2);
    TestEqual(TEXT("Water dampens flame"),SpellAffinity(0,0),0.80f);
    TestEqual(TEXT("Frost exploits ordinary creatures"),SpellAffinity(0,1),1.20f);
    TestEqual(TEXT("Arcane counters Pearlback armor"),SpellAffinity(1,2),1.20f);
    TestEqual(TEXT("Healing unaffected"),SpellAffinity(1,3),1.f);
    TestEqual(TEXT("Invalid species neutral"),SpellAffinity(-1,1),1.f);
    TestEqual(TEXT("Heavy angle cracks shell"),SwordAffinity(1,0),1.10f);
    TestEqual(TEXT("Light angle resisted by shell"),SwordAffinity(1,2),0.85f);
    TestEqual(TEXT("Ordinary frost slows movement"),FrostSwimScale(2),0.80f);
    TestEqual(TEXT("Leviathan resists stronger slow"),FrostSwimScale(5),0.92f);
    TestEqual(TEXT("Storm eel resists storm"),SpellAffinity(2,4),0.85f);
    TestEqual(TEXT("Shell weak to nature"),SpellAffinity(1,5),1.10f);
    TestEqual(TEXT("Leviathan shorter frost"),FrostDuration(5),1.25f);
    TestEqual(TEXT("Ordinary storm recovery"),StormRecoveryBonus(0),0.30f);
    TestEqual(TEXT("Invalid frost duration"),FrostDuration(-1),0.f);
    TestEqual(TEXT("Invalid storm extension"),StormRecoveryBonus(6),0.f);
    for(int32 Species=0;Species<6;++Species){
     TestTrue(TEXT("Frost bounded"),FrostDuration(Species)>0.f&&FrostDuration(Species)<=2.f);
     TestTrue(TEXT("Storm recovery bounded"),StormRecoveryBonus(Species)>0.f&&StormRecoveryBonus(Species)<=0.30f);
     for(int32 School=0;School<6;++School)TestTrue(TEXT("Affinity bounded"),SpellAffinity(Species,School)>=0.80f&&SpellAffinity(Species,School)<=1.20f);
    }
    for(int32 Species=0;Species<6;++Species){
     TestTrue(TEXT("Resolved recovery is eligible"),CanExtendStormRecovery(Species,10.f,12.f,12.f,-1.f,-1.f));
     TestFalse(TEXT("Engagement delay is not recovery"),CanExtendStormRecovery(Species,10.f,12.f,-1.f,-1.f,-1.f));
     TestFalse(TEXT("Unrelated cooldown is not recovery"),CanExtendStormRecovery(Species,10.f,12.f,11.f,-1.f,-1.f));
     TestFalse(TEXT("Announced strike cannot be delayed"),CanExtendStormRecovery(Species,10.f,12.f,12.f,-1.f,11.f));
     TestFalse(TEXT("Storm cooldown prevents repeat"),CanExtendStormRecovery(Species,10.f,12.f,12.f,10.1f,-1.f));
     TestFalse(TEXT("Recovery expiry boundary"),CanExtendStormRecovery(Species,12.f,12.f,12.f,-1.f,-1.f));
     TestTrue(TEXT("Storm cooldown exact expiry"),CanExtendStormRecovery(Species,10.f,12.f,12.f,10.f,-1.f));
    }
    TestFalse(TEXT("Invalid aquatic species"),CanExtendStormRecovery(-1,10.f,12.f,12.f,-1.f,-1.f));
    const auto Pulse = Move(5,1);
    TestTrue(TEXT("Pulse is radial and unblockable"),Pulse.bRadial && Pulse.bUnblockable);
    TestTrue(TEXT("Pulse reaches rear"),Hits(Pulse,FVector(-250,0,0),FVector::ForwardVector));
    TestFalse(TEXT("Leaving pulse radius avoids damage"),Hits(Pulse,FVector(300,0,0),FVector::ForwardVector));
    const auto Lunge = Move(5,2);
    TestTrue(TEXT("Lunge hits locked direction"),Hits(Lunge,FVector(200,0,0),FVector::ForwardVector));
    TestFalse(TEXT("Side swimming avoids lunge"),Hits(Lunge,FVector(0,200,0),FVector::ForwardVector));
    TestFalse(TEXT("Ascending avoids lunge"),Hits(Lunge,FVector(0,0,200),FVector::ForwardVector));
    TestFalse(TEXT("Out of reach avoids lunge"),Hits(Lunge,FVector(300,0,0),FVector::ForwardVector));
    for (int32 Id=0; Id<6; ++Id) {
        const auto Parts = MoonfallAquaticArt::Fins(Id);
        TestTrue(TEXT("Bounded instance count"),Parts.Num()>=5 && Parts.Num()<=8);
        for (const auto& Part : Parts) {
            TestFalse(TEXT("Finite ornament transform"),Part.ContainsNaN());
            TestTrue(TEXT("Positive bounded ornament scale"),Part.GetScale3D().GetMin()>0.f && Part.GetScale3D().GetMax()<=0.5f);
        }
    }
    TestEqual(TEXT("Leviathan has four dorsal spines"),MoonfallAquaticArt::Fins(5).Num(),8);
    TestEqual(TEXT("Pearlback has three shell ridges"),MoonfallAquaticArt::Fins(1).Num(),7);
    return true;
}
#endif
