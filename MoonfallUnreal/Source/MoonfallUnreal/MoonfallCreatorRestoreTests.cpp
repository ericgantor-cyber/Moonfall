#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "MoonfallCreatorRestore.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallCreatorRestoreTest,
 "Moonfall.Character.CreatorRestore", EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallCreatorRestoreTest::RunTest(const FString& Parameters){
 using namespace MoonfallCreatorRestore;
 TArray<int32> Draft;Draft.Init(0,26);Draft[0]=1;Draft[7]=80;Draft[18]=6;Draft[25]=2;
 TArray<int32> Shape;Shape.Init(0,11);Shape[0]=25;Shape[6]=-50;
 const TArray<int32> R=Current(Draft,Shape,{2,3,4},{10,20,30,40});
 TestEqual(TEXT("Version"),R[0],1);
 TestEqual(TEXT("Committed face overrides draft"),R[7],25);
 TestEqual(TEXT("Signed proportion"),R[13],-50);
 TestEqual(TEXT("Committed color"),R[18],2);
 TestEqual(TEXT("Baseline enabled"),R[2],1);
 TestEqual(TEXT("Baseline restored"),R[6],40);
 TestEqual(TEXT("Anatomy draft retained"),R[25],2);
 const TArray<int32> Empty=Current(Draft,{},{},{});
 TestEqual(TEXT("No committed face uses default"),Empty[7],0);
 TestEqual(TEXT("No committed colors uses default"),Empty[18],0);
 TestEqual(TEXT("No baseline uses current physique"),Empty[2],0);
 TestEqual(TEXT("Legacy empty size"),Current({},{},{},{}).Num(),26);
 return true;
}
#endif
