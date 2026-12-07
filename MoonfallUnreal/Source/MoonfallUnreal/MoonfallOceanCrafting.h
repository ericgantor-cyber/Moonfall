#pragma once
#include "MoonfallOceanGathering.h"
#include "MoonfallAquaticRewards.h"

namespace MoonfallOceanCrafting
{
    constexpr int BaitCapacity=20;
    constexpr int BaitPerCraft=5;
    constexpr int RecipeCount=12; // authored catalog, stable IDs
    constexpr int WorkshopGeneratedCount=666666;
    constexpr int FieldGeneratedCount=666666;
    constexpr int GeneratedCount=WorkshopGeneratedCount+FieldGeneratedCount;
    constexpr int FieldCapacity=20;
    constexpr int TotalRecipeCount=RecipeCount+GeneratedCount;
    constexpr bool Generated(int R){return R>=RecipeCount&&R<TotalRecipeCount;}
    constexpr bool ValidRecipe(int R){return R>=0&&R<TotalRecipeCount;}
    constexpr bool FieldFormula(int R){return Generated(R)&&R>=RecipeCount+WorkshopGeneratedCount;}
    constexpr int FormulaFamily(int R){return !Generated(R)?-1:FieldFormula(R)?4+(R-RecipeCount-WorkshopGeneratedCount)%3:(R-RecipeCount)%4;}
    constexpr int FormulaVariant(int R){return !Generated(R)?0:FieldFormula(R)?(R-RecipeCount-WorkshopGeneratedCount)/3:(R-RecipeCount)/4;}
    constexpr int FieldType(int R){return FieldFormula(R)?FormulaFamily(R)-4:-1;} // Herbalism, Mining, Gathering
    constexpr int FieldForMaterial(int Type){return Type==0?0:Type>=1&&Type<4?1:-1;}
    constexpr int FormulaMaterial(int R,int I){
        if(!Generated(R)||I<0||I>=4)return 0;
        const int Radix=FieldFormula(R)?22:21;
        int V=FormulaVariant(R);for(int J=0;J<I;++J)V/=Radix;
        const int F=FormulaFamily(R);
        return V%Radix+int(I==(F==2||F==5?3:F==6?2:0));
    }
    // Minimum-cost representable formula at a rank, respecting owned stock.
    constexpr int AffordableRankFormula(int Family,int Rank,const int (&Stock)[4]){
        if(Family<0||Family>=7||Rank<1||Rank>10)return -1;
        const bool Field=Family>=4;
        const int Mandatory=Family==2||Family==5?3:Family==6?2:0;
        const int Radix=Field?22:21,Stride=Field?3:4,Local=Field?Family-4:Family;
        int Left=Rank==1?0:8*(Rank-1)-1,Variant=0,Place=1;
        // Lower digits first minimize the variant ID for this material cost.
        for(int I=0;I<4;++I){
            const int Base=int(I==Mandatory);
            if(Stock[I]<Base)return -1;
            const int Cap=Stock[I]-Base<Radix-1?Stock[I]-Base:Radix-1;
            const int Digit=Left<Cap?Left:Cap;
            Variant+=Digit*Place;Place*=Radix;Left-=Digit;
        }
        const int Index=Local+Stride*Variant;
        if(Left||Index>=(Field?FieldGeneratedCount:WorkshopGeneratedCount))return -1;
        return RecipeCount+(Field?WorkshopGeneratedCount:0)+Index;
    }
    constexpr int FormulaRank(int R){
        int Cost=0;for(int I=0;I<4;++I)Cost+=FormulaMaterial(R,I);
        return Cost>=72?10:1+Cost/8;
    }
    constexpr int BrowseFormula(int R,int Delta){
        if(!Generated(R))return RecipeCount;
        if(Delta<-GeneratedCount||Delta>GeneratedCount)return R;
        return RecipeCount+(R-RecipeCount+GeneratedCount+Delta)%GeneratedCount;
    }
    constexpr int BrowseFamily(int R,int Delta){
        if(!Generated(R)||(Delta!=1&&Delta!=-1))return R;
        const int F=FormulaFamily(R),Stride=FieldFormula(R)?3:4;
        const int Local=FieldFormula(R)?F-4:F;
        const int Size=FieldFormula(R)?FieldGeneratedCount:WorkshopGeneratedCount;
        const int Rows=(Size-1-Local)/Stride+1;
        return RecipeCount+(FieldFormula(R)?WorkshopGeneratedCount:0)+Local+Stride*((FormulaVariant(R)+Rows+Delta)%Rows);
    }
    constexpr int BrowseProfession(int R){
        if(!Generated(R))return RecipeCount;
        const int Next=(FormulaFamily(R)+1)%7;
        const int Stride=Next<4?4:3,Local=Next<4?Next:Next-4;
        const int Size=Next<4?WorkshopGeneratedCount:FieldGeneratedCount;
        const int Rows=(Size-1-Local)/Stride+1;
        return RecipeCount+(Next<4?0:WorkshopGeneratedCount)+Local+Stride*(FormulaVariant(R)%Rows);
    }
    static_assert((WorkshopGeneratedCount+3)/4<=21*21*21*21);
    static_assert((FieldGeneratedCount+2)/3<=22*22*22*22);
    constexpr int FieldYield(int R){return FieldFormula(R)?1+(FormulaRank(R)-1)/3:0;}
    constexpr int RecipesPerPage=6;
    constexpr int RecipePageCount=(RecipeCount+RecipesPerPage-1)/RecipesPerPage;
    constexpr int RecipeListRows=RecipesPerPage+3;
    constexpr int RecipeAtRow(int Page,int Row){return Page>=0&&Page<RecipePageCount&&Row>=0&&Row<RecipesPerPage&&Page*RecipesPerPage+Row<RecipeCount?Page*RecipesPerPage+Row:-1;}
    constexpr int RecipePageFor(int Recipe){return Recipe>=0&&Recipe<RecipeCount?Recipe/RecipesPerPage:0;}
    constexpr int TonicYield(int Recipe){return FormulaFamily(Recipe)==1?(FormulaRank(Recipe)>=4?2:1):Recipe==8?2:Recipe==0?1:0;}
    constexpr int MealYield(int Recipe){return FormulaFamily(Recipe)==0?(FormulaRank(Recipe)>=4?2:1):Recipe==9?2:Recipe==4?1:0;}
    constexpr int MaxMealYield=2;
    constexpr bool TackleRecipe(int Recipe){return Recipe==6||Recipe==7||FormulaFamily(Recipe)==2;}
    constexpr int BaitYield(int Recipe){return (FormulaFamily(Recipe)==2||FormulaFamily(Recipe)==3)?(FormulaRank(Recipe)>=7?15:FormulaRank(Recipe)>=4?10:5):Recipe==11?15:Recipe==7||Recipe==10?10:Recipe==3||Recipe==6?5:0;}
    constexpr bool NeedsFish(int Recipe){return Recipe==2||TonicYield(Recipe)>0||MealYield(Recipe)>0;}
    constexpr int ProfessionTrack(int Recipe){return FieldFormula(Recipe)?(FieldType(Recipe)==2?6:FieldType(Recipe)+1):TonicYield(Recipe)>0?4:MealYield(Recipe)>0?3:Recipe==3||Recipe==10||Recipe==11||FormulaFamily(Recipe)==3?0:Recipe==1||Recipe==2||Recipe==5||TackleRecipe(Recipe)?5:-1;}
    constexpr int RequiredRank(int Recipe,int Rarity){
        return Generated(Recipe)?FormulaRank(Recipe):Recipe==11?7:Recipe==7||Recipe==8||Recipe==9||Recipe==10?4:Recipe==1||Recipe==2||Recipe==5?(Rarity>=4?7:Rarity==3?4:1):1;
    }
    constexpr int ArmorPiece(int Recipe){return Recipe==1?0:Recipe==2?1:Recipe==5?2:-1;}
    constexpr bool HuntUnlocked(int Recipe,int Rank){return ValidRecipe(Recipe)&&(Recipe!=5||Rank>=2);}
    constexpr int MaxBatchCrafts=5;
    // Gear upgrades remain explicit single-rarity decisions.
    constexpr bool BatchRecipe(int Recipe) { return FieldFormula(Recipe)||TonicYield(Recipe)>0||MealYield(Recipe)>0||BaitYield(Recipe)>0; }
    constexpr int FirstBatchRow(int Recipe){return MealYield(Recipe)>0?4:3;}
    constexpr int BatchQuantityForRow(int Recipe,int Row){
        return BatchRecipe(Recipe)&&Row>=FirstBatchRow(Recipe)&&Row<FirstBatchRow(Recipe)+MaxBatchCrafts-1?2+Row-FirstBatchRow(Recipe):0;
    }
    constexpr int DetailRowCount(int Recipe){return BatchRecipe(Recipe)?FirstBatchRow(Recipe)+MaxBatchCrafts-1:3;}
    constexpr int ProvisionCapacity=5;
    constexpr int MaxCraftCount=1000000;
    constexpr int ContractRegionCount=9;
    constexpr unsigned ContractMask=(1u<<ContractRegionCount)-1u;
    constexpr int ContractMineral(int Province) { return Province>=0&&Province<ContractRegionCount?1+Province%3:-1; }
    constexpr unsigned MaterialMask(int Recipe) {
        if(Generated(Recipe)){unsigned M=0;for(int I=0;I<4;++I)if(FormulaMaterial(Recipe,I)>0)M|=1u<<I;return M;}
        return Recipe==0?1u:Recipe==1?6u:Recipe==2?8u:Recipe==3?9u:Recipe==4?1u:Recipe==5?14u:Recipe==6?10u:Recipe==7?12u:Recipe==8?3u:Recipe==9?9u:Recipe==10?5u:Recipe==11?11u:0u;
    }
    constexpr int MaterialCost(int Recipe,int I){return I<0||I>=4?0:Generated(Recipe)?FormulaMaterial(Recipe,I):int(bool(MaterialMask(Recipe)&(1u<<I)));}
    struct FWorkshop {
        int Spent[4]={};
        int FishSpent[3]={};
        int Bait=0;
        int CookingCrafts=0,AlchemyCrafts=0,SmithingCrafts=0;
        int Provisions=0;
        int FieldCharges[3]{};
        int FieldStock(int Type)const{return Type>=0&&Type<3?FieldCharges[Type]:0;}
        int AvailableFieldKit(int Material)const{
            const int Type=FieldForMaterial(Material);
            if(Type<0)return -1;
            return FieldCharges[Type]>0&&FieldCharges[Type]<=FieldCapacity?Type:FieldCharges[2]>0&&FieldCharges[2]<=FieldCapacity?2:-1;
        }
        bool UseFieldKit(int Type){if(Type<0||Type>=3||FieldCharges[Type]<=0||FieldCharges[Type]>FieldCapacity)return false;--FieldCharges[Type];return true;}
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
            int FishId=-1;
            for(int I=0;I<3;++I) {
                if(FishSpent[I]<0||FishSpent[I]>C.Species(I)) return -1;
                if(FishId<0&&FishSpent[I]<C.Species(I)) FishId=I;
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
            return Id>=0&&Id<3?C.Species(Id)-FishSpent[Id]:0;
        }
        int RemainingFish(const MoonfallOceanGathering::FCollection& C) const {
            int N=0;
            for(int I=0;I<3;++I) N+=RemainingSpecies(I,C);
            return N;
        }
        int AvailableMaterials(const MoonfallOceanGathering::FCollection& C) const {
            int N=0;
            for(int I=0;I<4;++I) N+=C.Material(I)-Spent[I];
            return N;
        }
        int RemainingMaterial(int Id,const MoonfallOceanGathering::FCollection& C) const {
            return Id>=0&&Id<4?C.Material(Id)-Spent[Id]:0;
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
            for(int I=0;I<4;++I) if((Mask&(1u<<I))&&(!HasMaterial(I,C)||RemainingMaterial(I,C)<MaterialCost(Recipe,I))) return false;
            int FishId=-1;
            if(NeedsFish(Recipe)) {
                FishId=FirstAvailableFish(C);
                if(FishId<0) return false;
            }
            if(TonicYield(Recipe)>0&&(AlchemyCrafts<0||AlchemyCrafts>=MaxCraftCount)) return false;
            if((ArmorPiece(Recipe)>=0||TackleRecipe(Recipe))&&(SmithingCrafts<0||SmithingCrafts>=MaxCraftCount)) return false;
            if(MealYield(Recipe)>0&&(CookingCrafts<0||CookingCrafts>=MaxCraftCount
                || Provisions<0||Provisions>ProvisionCapacity-MealYield(Recipe)||Provisions>MaxMealYield*CookingCrafts)) return false;
            if(FieldFormula(Recipe)){
                const int Type=FieldType(Recipe),Yield=FieldYield(Recipe);
                if(FieldCharges[Type]<0||FieldCharges[Type]>FieldCapacity-Yield)return false;
                FieldCharges[Type]+=Yield;
            } else if(BaitYield(Recipe)>0) {
                if(Bait<0||Bait>BaitCapacity-BaitYield(Recipe)) return false;
                Bait+=BaitYield(Recipe);
                if(TackleRecipe(Recipe))++SmithingCrafts;
            } else if(TonicYield(Recipe)>0) {
                if(Gear.TonicCharges<0||Gear.TonicCharges>3-TonicYield(Recipe)) return false;
                Gear.TonicCharges+=TonicYield(Recipe); ++AlchemyCrafts;
            } else if(MealYield(Recipe)>0) {
                Provisions+=MealYield(Recipe); ++CookingCrafts;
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
            for(int I=0;I<4;++I) if(Mask&(1u<<I)) Spent[I]+=MaterialCost(Recipe,I);
            if(FishId>=0) ++FishSpent[FishId];
            return true;
        }
    };
    struct FQuote {
        bool Valid=false,RankLocked=false,HuntLocked=false,MissingFish=false,MissingGear=false,MaxRarity=false,OutputFull=false;
        unsigned MissingMaterials=0;
        int Recipe=-1,Rank=1,Required=1,Available=0,OutputPerCraft=0;
        bool Ready()const{return Valid&&Available>0;}
    };
    struct FBatchPreview {
        bool Ready=false;
        int MaterialCost[4]{},FishCost[3]{},Output=0,ResultStock=0;
        int ProfessionActions=0;
    };
    inline FBatchPreview PreviewBatch(const FWorkshop& W,int Recipe,int Count,const FQuote& Q,
        const MoonfallOceanGathering::FCollection& C,const MoonfallAquaticRewards::FSessionGear& Gear){
        FBatchPreview P{};
        if(!Q.Ready()||Q.Recipe!=Recipe||Count<1||Count>Q.Available||Count>MaxBatchCrafts)return P;
        auto After=W;auto ResultGear=Gear;
        if(!(Count==1?After.Craft(Recipe,C,ResultGear):After.CraftBatch(Recipe,Count,C,ResultGear)))return P;
        P.Ready=true;
        for(int I=0;I<4;++I)P.MaterialCost[I]=After.Spent[I]-W.Spent[I];
        for(int I=0;I<3;++I)P.FishCost[I]=After.FishSpent[I]-W.FishSpent[I];
        P.Output=Count*Q.OutputPerCraft;
        const int Piece=ArmorPiece(Recipe);
        P.ResultStock=FieldFormula(Recipe)?After.FieldStock(FieldType(Recipe)):BaitYield(Recipe)>0?After.Bait:TonicYield(Recipe)>0?ResultGear.TonicCharges:MealYield(Recipe)>0?After.Provisions:ResultGear.Rarity(Piece);
        P.ProfessionActions=After.CookingCrafts-W.CookingCrafts+After.AlchemyCrafts-W.AlchemyCrafts+After.SmithingCrafts-W.SmithingCrafts;
        return P;
    }
    inline FQuote Quote(const FWorkshop& W,int Recipe,int Rank,int HuntRank,
        const MoonfallOceanGathering::FCollection& C,const MoonfallAquaticRewards::FSessionGear& Gear){
        FQuote Q{};const unsigned Mask=MaterialMask(Recipe);
        if(!Mask||Rank<1||Rank>10)return Q;
        Q.Valid=true;Q.Recipe=Recipe;Q.Rank=Rank;
        const int Piece=ArmorPiece(Recipe),Rarity=Piece>=0?Gear.Rarity(Piece):-1;
        Q.Required=RequiredRank(Recipe,Rarity);Q.RankLocked=Rank<Q.Required;
        Q.HuntLocked=!HuntUnlocked(Recipe,HuntRank);
        Q.MissingGear=Piece>=0&&Rarity<1;Q.MaxRarity=Piece>=0&&Rarity>=5;
        for(int I=0;I<4;++I)if((Mask&(1u<<I))&&(!W.HasMaterial(I,C)||W.RemainingMaterial(I,C)<MaterialCost(Recipe,I)))Q.MissingMaterials|=1u<<I;
        Q.MissingFish=NeedsFish(Recipe)&&W.FirstAvailableFish(C)<0;
        Q.OutputPerCraft=FieldFormula(Recipe)?FieldYield(Recipe):BaitYield(Recipe)>0?BaitYield(Recipe):TonicYield(Recipe)>0?TonicYield(Recipe):MealYield(Recipe)>0?MealYield(Recipe):1;
        Q.OutputFull=FieldFormula(Recipe)?W.FieldStock(FieldType(Recipe))<0||W.FieldStock(FieldType(Recipe))>FieldCapacity-FieldYield(Recipe):BaitYield(Recipe)>0?W.Bait<0||W.Bait>BaitCapacity-BaitYield(Recipe):
            TonicYield(Recipe)>0?Gear.TonicCharges<0||Gear.TonicCharges>3-TonicYield(Recipe):MealYield(Recipe)>0?W.Provisions<0||W.Provisions>ProvisionCapacity-MealYield(Recipe):false;
        if(!Q.RankLocked&&!Q.HuntLocked)Q.Available=BatchRecipe(Recipe)?W.BatchCount(Recipe,C,Gear):int(W.CanCraft(Recipe,C,Gear));
        return Q;
    }
    // At most ten quotes on explicit user input; never scan the catalog.
    // Prefer the largest ready output, breaking ties by minimum material cost.
    inline int RecommendFormula(int Family,int Rank,int HuntRank,const FWorkshop& W,
        const MoonfallOceanGathering::FCollection& C,const MoonfallAquaticRewards::FSessionGear& Gear){
        if(Family<0||Family>=7||Rank<1||Rank>10)return -1;
        int Stock[4]{};for(int I=0;I<4;++I)Stock[I]=W.RemainingMaterial(I,C);
        int Best=-1,Yield=0;
        for(int Tier=1;Tier<=Rank;++Tier){
            const int R=AffordableRankFormula(Family,Tier,Stock);
            if(R<0)continue;
            const auto Q=Quote(W,R,Rank,HuntRank,C,Gear);
            if(Q.Ready()&&Q.OutputPerCraft>Yield){Best=R;Yield=Q.OutputPerCraft;}
        }
        return Best;
    }
}
