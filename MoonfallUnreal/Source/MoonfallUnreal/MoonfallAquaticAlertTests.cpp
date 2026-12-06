#include "MoonfallAquaticAlertPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallAquaticAlertTest, "Moonfall.Traversal.AquaticAlertPriority", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallAquaticAlertTest::RunTest(const FString& Parameters)
{
    using namespace MoonfallAquaticAlert;
    const FCandidate CloseSlow{1.f,10000.0,180.f,1u};
    const FCandidate CloseFast{0.2f,20000.0,180.f,2u};
    const FCandidate FarFast{0.1f,250000.0,180.f,3u};
    const FCandidate InsideSlow{1.2f,30000.0,180.f,4u,true};
    const FCandidate OutsideFast{0.1f,10000.0,180.f,5u,false};
    TestTrue(TEXT("Current attack envelope takes priority"),Prefer(InsideSlow,OutsideFast));
    TestFalse(TEXT("Outside arc cannot replace active envelope"),Prefer(OutsideFast,InsideSlow));
    TestTrue(TEXT("Earlier impact wins within envelope"),Prefer({0.2f,30000.0,180.f,6u,true},InsideSlow));
    TestFalse(TEXT("Expired envelope ignored"),Prefer({0.f,0.0,180.f,0u,true},InsideSlow));
    TestTrue(TEXT("Near threat before distant threat"),Prefer(CloseSlow,FarFast));
    TestTrue(TEXT("Earlier impact before nearer slow threat"),Prefer(CloseFast,CloseSlow));
    TestFalse(TEXT("Distant warning cannot replace near threat"),Prefer(FarFast,CloseFast));
    TestTrue(TEXT("First candidate accepted"),Prefer(CloseFast,{}));
    TestFalse(TEXT("Expired candidate ignored"),Prefer({0.f,0.0,180.f,0u},CloseFast));
    TestFalse(TEXT("NaN candidate ignored"),Prefer({0.2f,std::numeric_limits<double>::quiet_NaN(),180.f,0u},CloseFast));
    TestTrue(TEXT("Stable ID tie breaker"),Prefer({1.f,10000.0,180.f,0u},CloseSlow));
    TestTrue(TEXT("Final three tenths urgent"),Urgent(0.3f));
    TestFalse(TEXT("Earlier warning not urgent"),Urgent(0.31f));
    TestTrue(TEXT("Positive warning never reads zero"),DisplaySeconds(0.001f)>=0.1);
    TestTrue(TEXT("Countdown rounds up"),std::abs(DisplaySeconds(0.24f)-0.3)<0.0001);
    for(int Height=240;Height<=2160;++Height) {
        const float BreathTop=std::clamp(Height*0.60f,8.f,Height-MaxBreathingPanelHeight-20.f);
        TestTrue(TEXT("Combat alert stays clear of oxygen panel"),PanelTop(float(Height))>=8.f
            &&PanelTop(float(Height))+PanelHeight+8.f<=BreathTop+0.001f);
    }
    return true;
}
#endif
