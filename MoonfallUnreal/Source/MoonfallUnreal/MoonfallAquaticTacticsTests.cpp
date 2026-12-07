#include "MoonfallAquaticTactics.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallAquaticTacticsTest, "Moonfall.Traversal.AquaticMovementAndLeash", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallAquaticTacticsTest::RunTest(const FString& Parameters)
{
    using namespace MoonfallAquaticTactics;
    const double NaN=std::numeric_limits<double>::quiet_NaN();
    TestTrue(TEXT("Native swimming inside territory"),CanEngage(true,true,false,480.0*480.0,480.0,0.0));
    TestFalse(TEXT("Stale swimming flag cannot attack"),CanEngage(false,true,false,0.0,480.0,0.0));
    TestFalse(TEXT("Air pocket cancels combat"),CanEngage(true,true,true,0.0,480.0,0.0));
    TestFalse(TEXT("Target outside awareness"),CanEngage(true,true,false,481.0*481.0,480.0,0.0));
    TestFalse(TEXT("Displaced enemy returns home"),CanEngage(true,true,false,0.0,480.0,281.0*281.0));
    TestFalse(TEXT("Invalid target distance"),CanEngage(true,true,false,NaN,480.0,0.0));
    TestFalse(TEXT("Negative squared distance"),WithinTerritory(-1.0,270.0));
    TestFalse(TEXT("Invalid radius"),WithinTerritory(0.0,NaN));
    TestTrue(TEXT("Authored depth boundary"),WithinHome(55.0*55.0,55.0));
    TestFalse(TEXT("Displaced above patrol depth"),WithinHome(56.0*56.0,56.0));
    TestFalse(TEXT("Displaced below attack depth"),WithinHome(66.0*66.0,-66.0,10.0));
    TestTrue(TEXT("Attack depth tolerance boundary"),WithinHome(65.0*65.0,-65.0,10.0));
    TestFalse(TEXT("No unbounded leash tolerance"),WithinHome(0.0,0.0,11.0));
    TestFalse(TEXT("Invalid home depth"),WithinHome(0.0,NaN));
    TestTrue(TEXT("Patrol within authored bounds"),MayPatrol(true,false,false,850.f));
    TestFalse(TEXT("No patrol when engaged"),MayPatrol(true,false,true,600.f));
    TestEqual(TEXT("Pearlback remains grounded in recovery lane"),RecoveryHeight(1),0.f);
    TestEqual(TEXT("Leviathan rests during recovery"),RecoveryHeight(5),0.f);
    TestTrue(TEXT("Eel is more agile than hunter"),PatrolHeight(2)>PatrolHeight(0));
    TestEqual(TEXT("Short special approaches within windup range"),ApproachDistance(160.f),135.f);
    TestEqual(TEXT("Long special retains longer engagement range"),ApproachDistance(295.f),270.f);
    TestEqual(TEXT("Invalid reach rejected"),ApproachDistance(float(NaN)),0.f);
    TestTrue(TEXT("Commit at exact start distance"),MayCommitAttack(140.0*140.0,160.f,10.0,10.0));
    TestFalse(TEXT("Cannot commit beyond start distance"),MayCommitAttack(140.01*140.01,160.f,10.0,10.0));
    TestFalse(TEXT("Cannot commit during cooldown"),MayCommitAttack(0.0,160.f,9.99,10.0));
    TestFalse(TEXT("Reject invalid squared distance"),MayCommitAttack(-1.0,160.f,10.0,10.0));
    TestFalse(TEXT("Reject invalid reach even at zero distance"),MayCommitAttack(0.0,float(NaN),10.0,10.0));
    TestEqual(TEXT("Resolved cycle wraps"),AfterResolvedAttack(5),0);
    TestEqual(TEXT("Invalid cycle resets"),AfterResolvedAttack(-1),0);
    TestTrue(TEXT("Miss leaves a longer recovery"),AttackRecovery(2.f,1.f,false,false,false)>AttackRecovery(2.f,1.f,false,false,true));
    TestTrue(TEXT("Special has a longer recovery"),AttackRecovery(2.f,1.f,true,false,true)>AttackRecovery(2.f,1.f,false,false,true));
    TestTrue(TEXT("Radial special leaves additional recovery"),AttackRecovery(2.f,1.f,true,true,true)>AttackRecovery(2.f,1.f,true,false,true));
    TestTrue(TEXT("Phase acceleration remains"),AttackRecovery(3.f,0.72f,true,true,true)<AttackRecovery(3.f,1.f,true,true,true));
    TestEqual(TEXT("Recovery lower bound"),AttackRecovery(0.01f,1.f,false,false,true),0.8f);
    TestEqual(TEXT("Recovery upper bound"),AttackRecovery(100.f,1.f,true,true,false),5.f);
    TestEqual(TEXT("Invalid recovery is safe"),AttackRecovery(float(NaN),1.f,true,true,false),1.f);
    TestEqual(TEXT("Short move recovery spacing"),RecoverySpacing(160.f,45.f),205.f);
    TestEqual(TEXT("Long move spacing remains bounded"),RecoverySpacing(295.f,85.f),350.f);
    TestEqual(TEXT("Invalid spacing rejected"),RecoverySpacing(160.f,-1.f),0.f);
    TestEqual(TEXT("Alternating recovery side"),RecoveryDirection(1),-1);
    TestEqual(TEXT("Alternating recovery side"),RecoveryDirection(2),1);
    TestTrue(TEXT("Completed attack allows retreat"),ResolvedRecovery(10.0,12.0,12.0));
    TestFalse(TEXT("Initial delay cannot force retreat"),ResolvedRecovery(10.0,12.0,-1.0));
    TestFalse(TEXT("Other delay cannot prolong retreat"),ResolvedRecovery(10.0,13.0,12.0));
    TestFalse(TEXT("Exact expiry resumes pursuit"),ResolvedRecovery(12.0,12.0,12.0));
    TestFalse(TEXT("Invalid clock cannot recover"),ResolvedRecovery(NaN,12.0,12.0));
    TestTrue(TEXT("Brief flinch preserves longer resolved recovery"),PreserveRecoveryDuringFlinch(10.0,12.0,12.0,10.35,false));
    TestTrue(TEXT("Equal deadline preserves recovery"),PreserveRecoveryDuringFlinch(10.0,12.0,12.0,12.0,false));
    TestFalse(TEXT("Longer independent delay supersedes recovery"),PreserveRecoveryDuringFlinch(10.0,12.0,12.0,12.1,false));
    TestFalse(TEXT("Posture break supersedes recovery"),PreserveRecoveryDuringFlinch(10.0,12.0,12.0,10.35,true));
    TestFalse(TEXT("Acquisition delay is not preserved as recovery"),PreserveRecoveryDuringFlinch(10.0,12.0,-1.0,10.35,false));
    TestFalse(TEXT("Invalid flinch deadline"),PreserveRecoveryDuringFlinch(10.0,12.0,12.0,NaN,false));
    TestTrue(TEXT("Brief lost sight permits investigation"),MayInvestigate(true,false,10.5,10.0));
    TestFalse(TEXT("Expired sight memory"),MayInvestigate(true,false,11.5,10.0));
    TestFalse(TEXT("No investigation outside engagement"),MayInvestigate(false,false,10.5,10.0));
    TestFalse(TEXT("Visible target uses direct pursuit"),MayInvestigate(true,true,10.5,10.0));
    TestFalse(TEXT("Never investigate future sightings"),MayInvestigate(true,false,9.0,10.0));
    TestFalse(TEXT("No fabricated memory"),MayInvestigate(true,false,0.0,-1.0));
    TestFalse(TEXT("Invalid memory rejected"),MayInvestigate(true,false,10.0,NaN));
    TestEqual(TEXT("Half blocked step leaves half budget"),SlideBudget(20.0,0.5,true,false),10.0);
    TestEqual(TEXT("Unblocked step cannot slide"),SlideBudget(20.0,0.5,false,false),0.0);
    TestEqual(TEXT("Penetrating hit cannot slide"),SlideBudget(20.0,0.0,true,true),0.0);
    TestEqual(TEXT("Completed step cannot slide"),SlideBudget(20.0,1.0,true,false),0.0);
    TestEqual(TEXT("Invalid hit time cannot slide"),SlideBudget(20.0,NaN,true,false),0.0);
    TestEqual(TEXT("Negative step cannot slide"),SlideBudget(-1.0,0.5,true,false),0.0);
    TestEqual(TEXT("Actual displacement limits slide"),MeasuredSlideBudget(20.0,0.5,15.0,true,false),5.0);
    TestEqual(TEXT("Hit time also limits slide"),MeasuredSlideBudget(20.0,0.5,2.0,true,false),10.0);
    TestEqual(TEXT("Spent budget cannot slide"),MeasuredSlideBudget(20.0,0.5,20.0,true,false),0.0);
    TestEqual(TEXT("Invalid displacement cannot slide"),MeasuredSlideBudget(20.0,0.5,NaN,true,false),0.0);
    TestTrue(TEXT("Displaced enemy can move inward before reaching home"),MaySlideWithinHome(300.0*300.0,70.0,290.0*290.0,65.0));
    TestFalse(TEXT("Returning enemy cannot worsen depth"),MaySlideWithinHome(300.0*300.0,70.0,290.0*290.0,75.0));
    TestFalse(TEXT("Returning enemy cannot worsen radius"),MaySlideWithinHome(300.0*300.0,70.0,310.0*310.0,65.0));
    TestFalse(TEXT("Inside enemy cannot slide outside"),MaySlideWithinHome(260.0*260.0,0.0,280.0*280.0,0.0));
    TestFalse(TEXT("Invalid origin distance rejected even with legal destination"),MaySlideWithinHome(NaN,0.0,0.0,0.0));
    TestFalse(TEXT("Negative origin distance rejected"),MaySlideWithinHome(-1.0,0.0,0.0,0.0));
    TestFalse(TEXT("Invalid origin depth rejected"),MaySlideWithinHome(0.0,NaN,0.0,0.0));
    TestTrue(TEXT("Valid displaced enemy can return directly home"),MaySlideWithinHome(300.0*300.0,70.0,0.0,0.0));
    for(int Id=0;Id<6;++Id)
    {
        const auto B=Behavior(Id);
        TestTrue(TEXT("Patrol height remains within authored depth"),PatrolHeight(Id)<=HomeHalfDepth);
        TestTrue(TEXT("Recovery height remains within authored depth"),RecoveryHeight(Id)<=HomeHalfDepth);
        const double Before=PatrolAngle(119.999,B.PatrolRate,0u,Id);
        const double After=PatrolAngle(120.001,B.PatrolRate,0u,Id);
        TestTrue(TEXT("No old 120-second patrol snap"),std::abs(std::sin(Before)-std::sin(After))<0.003);
        const double Period=Tau/B.PatrolRate;
        TestTrue(TEXT("Continuous phase wrap"),std::abs(std::cos(PatrolAngle(Period-0.001,B.PatrolRate,0u,Id))-
            std::cos(PatrolAngle(Period+0.001,B.PatrolRate,0u,Id)))<0.003);
        TestTrue(TEXT("Different creatures have different lanes"),PatrolAngle(10.0,B.PatrolRate,0u,Id)!=
            PatrolAngle(10.0,B.PatrolRate,1u,Id));
    }
    return true;
}
#endif
