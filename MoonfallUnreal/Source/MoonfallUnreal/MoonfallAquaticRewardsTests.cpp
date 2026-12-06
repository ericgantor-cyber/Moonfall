#include "MoonfallAquaticRewards.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallAquaticRewardsTest, "Moonfall.Traversal.AquaticRewards", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallAquaticRewardsTest::RunTest(const FString& Parameters)
{
    using namespace MoonfallAquaticRewards;
    for (int Slot=0; Slot<6; ++Slot) {
        int High=0;
        for (int Roll=0; Roll<100; ++Roll) {
            const auto Code=RewardCode(Slot,Roll);
            const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Code);
            TestTrue(TEXT("Reward uses a canonical existing slot"),
                MoonfallEquipmentLayout::ValidFullItem(Code,RewardSlot(Slot)));
            TestEqual(TEXT("Reward carries Focus"),Item.Trait,3);
            TestTrue(TEXT("Reward remains within supported equipment tier"),Item.Tier>=1 && Item.Tier<=6);
            if (Item.Rarity==(Slot==5?5:Slot>=3?4:3)) ++High;
        }
        TestEqual(TEXT("Exact higher-rarity chance"),High,Slot==5?20:Slot>=3?15:20);
    }
    FGuardianJournal Guardians;
    TestFalse(TEXT("Invalid guardian rejected"),Guardians.Record(-1,0));
    TestTrue(TEXT("First guardian recorded"),Guardians.Record(0,2));
    TestFalse(TEXT("Guardian cannot count twice"),Guardians.Record(0,2));
    TestFalse(TEXT("Different grotto remains unboosted"),Guardians.Has(1));
    TestEqual(TEXT("Guardian journal counts unique slots"),Guardians.Count(),1);
    TestTrue(TEXT("Actual randomized species recorded"),Guardians.HasSpecies(2));
    TestEqual(TEXT("Slot identifies actual creature"),Guardians.SlotSpecies(0),2);
    TestFalse(TEXT("Rare cannot be recorded in ordinary grotto"),Guardians.Record(1,4));
    TestFalse(TEXT("Final guardian must be Leviathan"),Guardians.Record(5,0));
    TestTrue(TEXT("Repeated species in distinct slots permitted"),Guardians.Record(1,2));
    TestEqual(TEXT("Species total excludes duplicate species"),Guardians.SpeciesCount(),1);
    TestTrue(TEXT("Third unique guardian"),Guardians.Record(2,1));
    TestEqual(TEXT("Veteran milestone"),Guardians.Rank(),2);
    TestTrue(TEXT("Fourth guardian"),Guardians.Record(3,3));
    TestTrue(TEXT("Rare guardian"),Guardians.Record(4,4));
    TestTrue(TEXT("Final guardian"),Guardians.Record(5,5));
    TestEqual(TEXT("Champion milestone"),Guardians.Rank(),3);
    TestEqual(TEXT("Six slots need not mean six species"),Guardians.SpeciesCount(),5);
    TestTrue(TEXT("Returning guardian can add missing species"),Guardians.Record(0,0));
    TestEqual(TEXT("First-clear species unchanged"),Guardians.SlotSpecies(0),2);
    TestEqual(TEXT("No extra guardian completion"),Guardians.Count(),6);
    TestEqual(TEXT("All six species attainable"),Guardians.SpeciesCount(),6);
    TestTrue(TEXT("Revisit journal remains valid"),Guardians.Valid());
    TestFalse(TEXT("Known repeat is not progress"),Guardians.Record(0,0));
    FGuardianJournal Corrupt;
    Corrupt.SpeciesDefeated=16u;
    TestFalse(TEXT("Rare cannot exist without its grotto clear"),Corrupt.Valid());
    for(int Slot=0;Slot<6;++Slot){
        int High=0;
        for(int Roll=0;Roll<100;++Roll){
            const auto Item=MoonfallEquipmentLayout::DecodeFullItem(RewardCode(Slot,GuardianRoll(Roll,true)));
            if(Item.Rarity==(Slot==5?5:Slot>=3?4:3))++High;
        }
        TestEqual(TEXT("Guardian adds fifteen percentage points"),High,Slot>=3&&Slot<5?30:35);
    }
    FSessionGear Gear;
    TestFalse(TEXT("Invalid chest"),Gear.Claim(-1,0));
    TestFalse(TEXT("Invalid roll"),Gear.Claim(0,100));
    TestTrue(TEXT("First discovery grants a piece"),Gear.Claim(0,0));
    TestEqual(TEXT("First piece"),Gear.Pieces(),1);
    TestFalse(TEXT("Duplicate claim rejected"),Gear.Claim(0,99));
    TestTrue(TEXT("Second discovery"),Gear.Claim(1,99));
    TestTrue(TEXT("Third discovery"),Gear.Claim(2,99));
    TestEqual(TEXT("Three distinct set pieces"),Gear.Pieces(),3);
    TestTrue(TEXT("Later reward upgrades the same slot"),Gear.Claim(3,0));
    TestEqual(TEXT("Accessory upgraded"),Gear.Rarity(0),4);
    TestTrue(TEXT("Later footwear"),Gear.Claim(4,99));
    TestTrue(TEXT("Final reward"),Gear.Claim(5,0));
    TestEqual(TEXT("Six unique claims"),Gear.Count(),6);
    TestEqual(TEXT("Legendary final piece"),Gear.Rarity(2),5);
    TestEqual(TEXT("No extra set slots"),Gear.Pieces(),3);
    TestEqual(TEXT("Three unique chests award three tonics"),Gear.TonicCharges,3);
    TestTrue(TEXT("Consume one tonic"),Gear.ConsumeTonic());
    TestEqual(TEXT("Two remaining"),Gear.TonicCharges,2);
    TestFalse(TEXT("Claim replay cannot replenish"),Gear.Claim(0,0));
    TestTrue(TEXT("Consume second tonic"),Gear.ConsumeTonic());
    TestTrue(TEXT("Consume third tonic"),Gear.ConsumeTonic());
    TestFalse(TEXT("Empty stock cannot consume"),Gear.ConsumeTonic());
    FSessionGear Invalid;
    Invalid.Codes[0]=RewardCode(5,0);
    Invalid.Codes[1]=RewardCode(1,0);
    TestEqual(TEXT("Foreign and unclaimed gear cannot grant set bonuses"),Invalid.Pieces(),0);
    TestEqual(TEXT("Foreign slot cannot grant breath rarity"),Invalid.Rarity(0),-1);
    TestTrue(TEXT("Legitimate claim replaces foreign slot"),Invalid.Claim(0,99));
    TestEqual(TEXT("One validated claimed piece"),Invalid.Pieces(),1);
    TestEqual(TEXT("Correct replacement rarity"),Invalid.Rarity(0),2);
    Invalid.TonicCharges=-1;
    TestFalse(TEXT("Corrupt tonic stock rejects claim"),Invalid.Claim(1,0));
    TestEqual(TEXT("Rejected claim cannot consume chest"),Invalid.Count(),1);
    Invalid.TonicCharges=0; Invalid.Claims|=64u;
    TestFalse(TEXT("Unknown claim bits reject further mutations"),Invalid.Claim(1,0));
    return true;
}
#endif
