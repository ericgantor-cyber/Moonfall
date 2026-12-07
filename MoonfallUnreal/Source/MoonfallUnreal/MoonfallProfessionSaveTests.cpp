#include "MoonfallProfessionSavePolicy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <initializer_list>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallProfessionSaveTest,"Moonfall.Traversal.ProfessionSaveVerification",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallProfessionSaveTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallProfessionSavePolicy;
 using namespace MoonfallProfessionLedger;
 TestTrue(TEXT("Legacy slot accepted"),ValidEnvelope(1,1,1,LegacyCount));
 TestTrue(TEXT("Regional slot accepted"),ValidEnvelope(2,2,0,RegionalCount));
 TestTrue(TEXT("Craft-era slot accepted"),ValidEnvelope(3,3,1,CraftCount));
 TestTrue(TEXT("Guardian-era slot accepted"),ValidEnvelope(4,3,1,GuardianCount));
 TestTrue(TEXT("Current slot accepted"),ValidEnvelope(5,3,1,Count));
 TestFalse(TEXT("Wrong slot parity"),ValidEnvelope(5,3,0,Count));
 TestFalse(TEXT("Wrong ledger size"),ValidEnvelope(5,3,1,Count-1));
 TestFalse(TEXT("Zero sequence"),ValidEnvelope(5,0,0,Count));
 TestFalse(TEXT("Negative sequence"),ValidEnvelope(5,-1,1,Count));
 TestFalse(TEXT("Unknown old version"),ValidEnvelope(0,1,1,0));
 TestFalse(TEXT("Future version never decoded"),ValidEnvelope(6,1,1,Count));
 TestTrue(TEXT("Future version blocks writes"),FutureVersion(6));
 TestTrue(TEXT("First write sequence"),CanAdvance(0));
 TestFalse(TEXT("Sequence exhaustion"),CanAdvance(std::numeric_limits<std::int64_t>::max()));
 TestFalse(TEXT("Invalid negative sequence"),CanAdvance(-1));
 FSnapshot S,Decoded;
 TestTrue(TEXT("Record guardian for save"),S.Guardians.Record(0,2));
 S.Sightings.Discover(2);
 TestTrue(TEXT("Record revisited species"),S.Guardians.Record(0,0));
 S.Sightings.Discover(0);
 int Expected[Count]={},Actual[Count]={};
 S.Gathering.Harvested[0]=S.Workshop.Spent[0]=1;
 S.Gathering.Harvested[3]=S.Workshop.Spent[3]=1;
 S.Gathering.Harvested[2]=S.Workshop.Spent[2]=2;
 S.Workshop.FieldCharges[0]=3;S.Workshop.FieldCharges[1]=4;S.Workshop.FieldCharges[2]=5;
 S.Encode(Expected);S.Encode(Actual);
 TestTrue(TEXT("Identical ledger"),SameLedger(Expected,Count,Actual,Count));
 TestTrue(TEXT("Valid readback decodes"),Decoded.Decode(Actual,Count));
 TestEqual(TEXT("Guardian survives round trip"),Decoded.Guardians.SlotSpecies(0),2);
 TestEqual(TEXT("Revisit species survive save"),Decoded.Guardians.SpeciesCount(),2);
 TestEqual(TEXT("Revisit does not add a clear"),Decoded.Guardians.Count(),1);
 TestEqual(TEXT("Field kit persists"),Decoded.Workshop.FieldStock(2),5);
 Actual[GuardianCount]=5;
 TestFalse(TEXT("Field stock without sufficient spent reagents rejected"),Decoded.Decode(Actual,Count));
 Actual[GuardianCount]=Expected[GuardianCount];
 TestTrue(TEXT("Guardian-era ledger migrates"),Decoded.Decode(Actual,GuardianCount));
 TestEqual(TEXT("Older save has no invented supplies"),Decoded.Workshop.FieldStock(2),0);
 TestTrue(TEXT("Legacy craft ledger migrates"),Decoded.Decode(Actual,CraftCount));
 TestEqual(TEXT("Legacy starts without invented victories"),Decoded.Guardians.Count(),0);
 Actual[CraftCount+1]=0;
 TestFalse(TEXT("Inconsistent species mask rejected"),Decoded.Decode(Actual,Count));
 Actual[CraftCount+1]=Expected[CraftCount+1];
 Actual[CraftCount+2]=5;
 TestFalse(TEXT("Invalid guardian slot rejected"),Decoded.Decode(Actual,Count));
 Actual[CraftCount+2]=Expected[CraftCount+2];
 for(int I=0;I<Count;++I) {
  ++Actual[I];
  TestFalse(TEXT("Every altered word rejects verification"),SameLedger(Expected,Count,Actual,Count));
  --Actual[I];
 }
 // Failed decodes must leave the live ledger untouched, even when the
 // invalid word is near the end of the payload.
 TestTrue(TEXT("Restore baseline before corruption checks"),Decoded.Decode(Expected,Count));
 int Before[Count]={},After[Count]={};
 Decoded.Encode(Before);
 for(int Size : {0,LegacyCount-1,RegionalCount-1,CraftCount-1,GuardianCount-1,Count-1,Count+1}){
  TestFalse(TEXT("Unsupported ledger length rejected"),Decoded.Decode(Expected,Size));
  Decoded.Encode(After);
  TestTrue(TEXT("Invalid length preserves live ledger"),SameLedger(Before,Count,After,Count));
 }
 for(int I=GuardianCount;I<Count;++I){
  Actual[I]=-1;
  TestFalse(TEXT("Negative field charge rejected"),Decoded.Decode(Actual,Count));
  Decoded.Encode(After);
  TestTrue(TEXT("Late corruption preserves live ledger"),SameLedger(Before,Count,After,Count));
  Actual[I]=Expected[I];
 }
 TestFalse(TEXT("Null payload rejected"),Decoded.Decode(nullptr,Count));
 Decoded.Encode(After);
 TestTrue(TEXT("Null payload preserves live ledger"),SameLedger(Before,Count,After,Count));
 TestFalse(TEXT("Short readback rejected"),SameLedger(Expected,Count,Actual,Count-1));
 TestFalse(TEXT("Missing readback rejected"),SameLedger(Expected,Count,nullptr,Count));
 return true;
}
#endif
