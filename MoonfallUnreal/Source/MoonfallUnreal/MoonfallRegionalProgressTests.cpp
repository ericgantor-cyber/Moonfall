#include "MoonfallRegionalDiscovery.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallRegionalProgressTest,"Moonfall.Traversal.RegionalMilestoneAndDeliveryStatus",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallRegionalProgressTest::RunTest(const FString& Parameters)
{
    using namespace MoonfallRegionalDiscovery;
    FProgress P;
    TestTrue(TEXT("Fish before visit is recorded"),P.Fish(2));
    TestEqual(TEXT("Fish has its own indicator"),P.MilestoneBits(2),unsigned(FishBit));
    TestEqual(TEXT("Most advanced unfinished region"),NextUnfinished(P.Visited,P.Caught,P.Harvested,0),2);
    P.Gather(2);
    TestEqual(TEXT("Gather without visit"),P.MilestoneBits(2),unsigned(FishBit|GatherBit));
    P.Visit(2);
    TestEqual(TEXT("All three milestones"),P.MilestoneBits(2),7u);
    TestTrue(TEXT("Mastery still uses existing bits"),P.Complete(2));
    TestEqual(TEXT("Delivered region excluded"),NextUnfinished(P.Visited,P.Caught,P.Harvested,1u<<2),0);
    TestEqual(TEXT("No remaining contracts"),NextUnfinished(0,0,0,Mask),-1);
    TestEqual(TEXT("Invalid region"),P.MilestoneBits(-1),0u);
    TestEqual(TEXT("All requirements met"),DeliveryMissing(7,true,true,true,true),0u);
    TestEqual(TEXT("All requirements missing"),DeliveryMissing(0,false,false,false,false),31u);
    TestEqual(TEXT("Full tonic stock"),DeliveryMissing(7,true,true,true,false),16u);
    for(unsigned M=0;M<8;++M)
      for(unsigned Stock=0;Stock<16;++Stock) {
        const unsigned Missing=DeliveryMissing(M,Stock&1u,Stock&2u,Stock&4u,Stock&8u);
        TestTrue(TEXT("Ready iff mastery and all stock requirements"),(Missing==0)==(M==7&&Stock==15));
      }
    return true;
}
#endif
