#pragma once
#include "MoonfallOceanGathering.h"
#include "MoonfallAquaticRewards.h"

namespace MoonfallOceanCrafting
{
    constexpr int BaitCapacity=20;
    constexpr int BaitPerCraft=5;
    constexpr int RecipeCount=6;
    constexpr int ArmorPiece(int Recipe){return Recipe==1?0:Recipe==2?1:Recipe==5?2:-1;}
    constexpr bool HuntUnlocked(int Recipe,int Rank){return Recipe>=0&&Recipe<RecipeCount&&(Recipe!=5||Rank>=2);}
    constexpr int MaxBatchCrafts=5;
    // Gear upgrades remain explicit single-rarity decisions.
    constexpr bool BatchRecipe(int Recipe) { return Recipe==0||Recipe==3||Recipe==4; }
    constexpr int ProvisionCapacity=5;
    constexpr int MaxCraftCount=1000000;
    constexpr int ContractRegionCount=9;
    constexpr unsigned ContractMask=(1u<<ContractRegionCount)-1u;
    constexpr int ContractMineral(int Province) { return Province>=0&&Province<ContractRegionCount?1+Province%3:-1; }
    constexpr unsigned MaterialMask(int Recipe) {
        return Recipe==0?1u:Recipe==1?6u:Recipe==2?8u:Recipe==3?9u:Recipe==4?1u:Recipe==5?14u:0u;
    }
    struct FWorkshop {
        int Spent[4]={};
        int FishSpent[3]={};
        int Bait=0;
        int CookingCrafts=0,AlchemyCrafts=0,SmithingCrafts=0;
        int Provisions=0;
        unsigned DeliveredContracts=0;
        int ContractCount() const {
            int N=0; for(int I=0;I<ContractRegionCount;++I) N+=int(bool(DeliveredContracts&(1u<<I))); return N;
        }
        bool HasDelivered(int Province) const {
            return ContractMineral(Province)>=0 && (DeliveredContracts&(1u<<Province));
        }
        bool ConsumeProvision() {
            if(Provisions<=0||Provisions>ProvisionCapacity) return false;
            --Provisions; return true;
        }
        int FirstAvailableFish(const MoonfallOceanGathering::FCollection& C) const {
            int FishId=-1, LargestStock=0;
            // Spend abundant fish first, preserving scarce species where possible.
            // Ties retain the established species order.
            for(int I=0;I<3;++I) {
                if(FishSpent[I]<0||FishSpent[I]>C.Species(I)) return -1;
                const int Stock=C.Species(I)-FishSpent[I];
                if(Stock>LargestStock) { FishId=I; LargestStock=Stock; }
            }
            return FishId;
        }
        bool CanDeliver(int Province,const MoonfallOceanGathering::FCollection& C,
                        const MoonfallAquaticRewards::FSessionGear& Gear) const {
            const int Mineral=ContractMineral(Province);
            return Mineral>=0 && !(DeliveredContracts&~ContractMask) && !HasDelivered(Province)
                && HasMaterial(0,C) && HasMaterial(Mineral,C) && FirstAvailableFish(C)>=0
                && Gear.TonicCharges>=0 && Gear.TonicCharges<3;
        }
        // Caller verifies regional discovery milestones and the trader context.
        bool Deliver(int Province,const MoonfallOceanGathering::FCollection& C,
                     MoonfallAquaticRewards::FSessionGear& Gear) {
            if(!CanDeliver(Province,C,Gear)) return false;
            const int FishId=FirstAvailableFish(C);
            ++Spent[0]; ++Spent[ContractMineral(Province)]; ++FishSpent[FishId];
            ++Gear.TonicCharges; DeliveredContracts|=1u<<Province;
            return true;
        }
        bool UseBait() { if(Bait<=0||Bait>BaitCapacity) return false; --Bait; return true; }
        int RemainingSpecies(int Id,const MoonfallOceanGathering::FCollection& C) const {
            return Id>=0&&Id<3&&FishSpent[Id]>=0&&FishSpent[Id]<=C.Species(Id)?C.Species(Id)-FishSpent[Id]:0;
        }
        int RemainingFish(const MoonfallOceanGathering::FCollection& C) const {
            int N=0;
            for(int I=0;I<3;++I) N+=RemainingSpecies(I,C);
            return N;
        }
        int AvailableMaterials(const MoonfallOceanGathering::FCollection& C) const {
            int N=0;
            for(int I=0;I<4;++I) N+=RemainingMaterial(I,C);
            return N;
        }
        int RemainingMaterial(int Id,const MoonfallOceanGathering::FCollection& C) const {
            return Id>=0&&Id<4&&Spent[Id]>=0&&Spent[Id]<=C.Material(Id)?C.Material(Id)-Spent[Id]:0;
        }
        bool HasMaterial(int Id,const MoonfallOceanGathering::FCollection& C) const {
            return Id>=0&&Id<4&&Spent[Id]>=0&&Spent[Id]<C.Material(Id);
        }
        int BatchCount(int Recipe,const MoonfallOceanGathering::FCollection& C,
                       const MoonfallAquaticRewards::FSessionGear& Gear) const {
            if(!BatchRecipe(Recipe)) return 0;
            auto Copy=*this;
            auto Preview=Gear;
            int N=0;
            while(N<MaxBatchCrafts && Copy.Craft(Recipe,C,Preview)) ++N;
            return N;
        }
        // Commit all requested crafts or none; use the ordinary recipe path
        // for every reagent, output capacity and profession action.
        bool CraftBatch(int Recipe,int Count,const MoonfallOceanGathering::FCollection& C,
                        MoonfallAquaticRewards::FSessionGear& Gear) {
            if(!BatchRecipe(Recipe)||Count<2||Count>MaxBatchCrafts) return false;
            auto Copy=*this;
            auto Preview=Gear;
            for(int I=0;I<Count;++I) if(!Copy.Craft(Recipe,C,Preview)) return false;
            *this=Copy;
            Gear=Preview;
            return true;
        }
        bool CanCraft(int Recipe,const MoonfallOceanGathering::FCollection& C,
                      const MoonfallAquaticRewards::FSessionGear& Gear) const {
            auto Copy=*this;
            auto Preview=Gear;
            return Copy.Craft(Recipe,C,Preview);
        }
        bool Craft(int Recipe,const MoonfallOceanGathering::FCollection& C,
                   MoonfallAquaticRewards::FSessionGear& Gear) {
            const unsigned Mask=MaterialMask(Recipe);
            if(!Mask) return false;
            for(int I=0;I<4;++I) if((Mask&(1u<<I))&&!HasMaterial(I,C)) return false;
            int FishId=-1;
            if(Recipe!=1 && Recipe!=3 && Recipe!=5) {
                FishId=FirstAvailableFish(C);
                if(FishId<0) return false;
            }
            if(Recipe==0&&(AlchemyCrafts<0||AlchemyCrafts>=MaxCraftCount)) return false;
            if(ArmorPiece(Recipe)>=0&&(SmithingCrafts<0||SmithingCrafts>=MaxCraftCount)) return false;
            if(Recipe==4&&(CookingCrafts<0||CookingCrafts>=MaxCraftCount
                || Provisions<0||Provisions>=ProvisionCapacity||Provisions>CookingCrafts)) return false;
            if(Recipe==3) {
                if(Bait<0||Bait>BaitCapacity-BaitPerCraft) return false;
                Bait+=BaitPerCraft;
            } else if(Recipe==0) {
                if(Gear.TonicCharges<0||Gear.TonicCharges>=3) return false;
                ++Gear.TonicCharges; ++AlchemyCrafts;
            } else if(Recipe==4) {
                ++Provisions; ++CookingCrafts;
            } else {
                const int Piece=ArmorPiece(Recipe);
                if(Piece<0||!MoonfallAquaticRewards::ValidPiece(Piece,Gear.Codes[Piece])
                    ||Gear.Rarity(Piece)<1)return false;
                const int Slot=MoonfallAquaticRewards::RewardSlot(Piece);
                const auto Item=MoonfallEquipmentLayout::DecodeFullItem(Gear.Codes[Piece]);
                if(!MoonfallEquipmentLayout::ValidFullItem(Gear.Codes[Piece],Slot)
                   || Item.Trait!=3 || Item.Rarity<1 || Item.Rarity>=5) return false;
                const int Code=MoonfallEquipmentLayout::EncodeFullItem(Slot,Item.Trait,Item.Rarity+1,Item.Tier);
                if(!Code) return false;
                Gear.Codes[Piece]=Code; ++SmithingCrafts;
            }
            for(int I=0;I<4;++I) if(Mask&(1u<<I)) ++Spent[I];
            if(FishId>=0) ++FishSpent[FishId];
            return true;
        }
    };
}
