#include "MoonfallOceanPickupPolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallOceanPickupTest, "Moonfall.Traversal.OceanPickupLifecycle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallOceanPickupTest::RunTest(const FString& Parameters)
{
    using namespace MoonfallOceanPickupPolicy;
    const double NaN=std::numeric_limits<double>::quiet_NaN();
    const float Inf=std::numeric_limits<float>::infinity();
    TestTrue(TEXT("Reach inclusive at 250 cm"),WithinReach(62500.0));
    TestFalse(TEXT("Out of reach"),WithinReach(62500.01));
    TestFalse(TEXT("Invalid squared distance"),WithinReach(-1.0));
    TestFalse(TEXT("NaN cannot bypass reach"),WithinReach(NaN));
    TestFalse(TEXT("Infinity cannot bypass reach"),WithinReach(Inf));
    TestTrue(TEXT("Valid expired node may restore"),CanRestore(90.0,0.f));
    TestFalse(TEXT("Positive cooldown remains depleted"),CanRestore(89.0,1.f));
    TestFalse(TEXT("Invalid clock does not restore"),CanRestore(NaN,0.f));
    TestFalse(TEXT("Negative clock does not restore"),CanRestore(-1.0,0.f));
    TestFalse(TEXT("Invalid cooldown does not restore"),CanRestore(90.0,Inf));
    TestFalse(TEXT("Negative cooldown does not restore"),CanRestore(90.0,-1.f));
    TestEqual(TEXT("Zero timer gets a safe positive delay"),RetryDelay(0.f),0.05f);
    TestEqual(TEXT("Normal resource delay"),RetryDelay(45.f),45.f);
    TestEqual(TEXT("Large timer delay bounded"),RetryDelay(10000.f),90.f);
    TestEqual(TEXT("Invalid delay retries without spinning"),RetryDelay(Inf),1.f);
    return true;
}
#endif
