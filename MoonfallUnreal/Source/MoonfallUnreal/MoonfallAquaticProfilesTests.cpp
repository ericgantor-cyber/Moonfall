#include "MoonfallAquaticProfiles.h"
#include "MoonfallAquaticArt.h"
#include "MoonfallOceanEvents.h"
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
    for (int32 Id=0; Id<4; ++Id) {
        TestEqual(TEXT("Common first move"),SelectMove(Id,1,0),0);
        TestEqual(TEXT("Common second move"),SelectMove(Id,1,1),0);
        TestEqual(TEXT("Common third move is special"),SelectMove(Id,1,2),1);
        TestEqual(TEXT("Common cycle repeats"),SelectMove(Id,1,3),0);
        const auto Basic=Move(Id,0);
        const auto Special=Move(Id,1);
        TestTrue(TEXT("Special gives warning"),Special.Windup>Basic.Windup);
        TestTrue(TEXT("Special has distinct name"),FString(Special.Name)!=FString(Basic.Name));
        TestFalse(TEXT("Special can be escaped by range"),Hits(Special,FVector(300,0,0),FVector::ForwardVector));
    }
    TestTrue(TEXT("Shell shockwave hits rear"),Hits(Move(1,1),FVector(-200,0,0),FVector::ForwardVector));
    TestTrue(TEXT("Eel burst hits rear"),Hits(Move(2,1),FVector(-200,0,0),FVector::ForwardVector));
    TestFalse(TEXT("Stalker ambush can be sidestepped"),Hits(Move(3,1),FVector(0,200,0),FVector::ForwardVector));
    TestTrue(TEXT("Eels migrate farther than stalkers"),MoonfallOceanEvents::PatrolScale(1,2)>MoonfallOceanEvents::PatrolScale(1,3));
    TestTrue(TEXT("Stalkers hunt farther than eels"),MoonfallOceanEvents::AwarenessRadius(2,3)>MoonfallOceanEvents::AwarenessRadius(2,2));
    TestEqual(TEXT("Leviathan unchanged"),MoonfallOceanEvents::AwarenessRadius(2,5),480.f);
    TestEqual(TEXT("Pearlback remains stationary in migration"),MoonfallOceanEvents::PatrolScale(1,1),1.f);
    TestEqual(TEXT("Invalid species falls back"),MoonfallOceanEvents::PatrolScale(1,-1),1.f);
    TestEqual(TEXT("Rare alternates sweep"), SelectMove(4,1,1),1);
    TestEqual(TEXT("First boss phase has no specials"), SelectMove(5,1,2),0);
    TestEqual(TEXT("Second boss phase has pulse"), SelectMove(5,2,1),1);
    TestEqual(TEXT("Third boss phase has lunge"), SelectMove(5,3,2),2);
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
