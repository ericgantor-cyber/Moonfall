#pragma once
#include "MoonfallOceanGathering.h"
#include "MoonfallAquaticRewards.h"
#include "MoonfallFishing.h"

namespace MoonfallOceanCrafting
{
    constexpr int MaxBatchCrafts=5;
    constexpr int BaitCapacity=20;
    constexpr int BaitPerCraft=5;
    constexpr int RecipeCount=12; // authored catalog, stable IDs
    // Original interleaved banks are immutable. New IDs append seven banks.
    constexpr int WorkshopGeneratedCount=666666;
    constexpr int FieldGeneratedCount=666666;
    constexpr int LegacyGeneratedCount=WorkshopGeneratedCount+FieldGeneratedCount;
    constexpr int FamilyCount=7,FormulasPerProfession=666666;
    constexpr int GeneratedCount=FamilyCount*FormulasPerProfession;
    constexpr int FieldCapacity=20;
    constexpr int TotalRecipeCount=RecipeCount+GeneratedCount;
    constexpr int ExtensionStart=RecipeCount+LegacyGeneratedCount;
    constexpr bool Generated(int R){return R>=RecipeCount&&R<TotalRecipeCount;}
    constexpr bool ValidRecipe(int R){return R>=0&&R<TotalRecipeCount;}
    constexpr int LegacyFamilyCount(int F){
        return F<0||F>=FamilyCount?0:F<4?(WorkshopGeneratedCount-1-F)/4+1:(FieldGeneratedCount-1-(F-4))/3+1;
    }
    constexpr int ExtensionSize(int F){return FormulasPerProfession-LegacyFamilyCount(F);}
    constexpr int ExtensionBase(int F){
        int Id=ExtensionStart;for(int I=0;I<F;++I)Id+=ExtensionSize(I);return Id;
    }
    constexpr int FormulaFamily(int R){
        if(!Generated(R))return -1;
        if(R<RecipeCount+WorkshopGeneratedCount)return (R-RecipeCount)%4;
        if(R<ExtensionStart)return 4+(R-RecipeCount-WorkshopGeneratedCount)%3;
        for(int F=0;F<FamilyCount;++F)if(R<ExtensionBase(F)+ExtensionSize(F))return F;
        return -1;
    }
    constexpr bool FieldFormula(int R){return FormulaFamily(R)>=4;}
    constexpr int FormulaVariant(int R){
        if(!Generated(R))return 0;
        if(R<RecipeCount+WorkshopGeneratedCount)return (R-RecipeCount)/4;
        if(R<ExtensionStart)return (R-RecipeCount-WorkshopGeneratedCount)/3;
        const int F=FormulaFamily(R);return LegacyFamilyCount(F)+R-ExtensionBase(F);
    }
    constexpr int FormulaId(int F,int Variant){
        if(F<0||F>=FamilyCount||Variant<0||Variant>=FormulasPerProfession)return -1;
        if(Variant>=LegacyFamilyCount(F))return ExtensionBase(F)+Variant-LegacyFamilyCount(F);
        return F<4?RecipeCount+F+4*Variant:RecipeCount+WorkshopGeneratedCount+(F-4)+3*Variant;
    }
    constexpr int TreasureSources=10;
    constexpr int TreasureSource(int R){
        return Generated(R)&&FormulaVariant(R)>=FormulasPerProfession-TreasureSources?
            FormulaVariant(R)-(FormulasPerProfession-TreasureSources):-1;
    }
    constexpr int TreasureFormula(int F,int Source){
        return Source>=0&&Source<TreasureSources?FormulaId(F,FormulasPerProfession-TreasureSources+Source):-1;
    }
    constexpr unsigned TreasureMask(unsigned Wrecks,unsigned Caves,unsigned Grottos){
        return (Wrecks&3u)|((Caves&3u)<<2)|((Grottos&63u)<<4);
    }
    constexpr bool FormulaKnown(int R,unsigned Mask){
        const int Source=TreasureSource(R);
        return ValidRecipe(R)&&(Source<0||(Mask&(1u<<Source))!=0);
    }
    constexpr int BrowseTreasure(int R){
        const int F=FormulaFamily(R);
        return TreasureFormula(F,(TreasureSource(R)+1)%TreasureSources);
    }
    // Browse only recovered formulas in the current profession. A full
    // pass is ten sources; no catalog scan, mutation or implicit crafting.
    constexpr int BrowseRecoveredTreasure(int R,unsigned Mask,int Direction=1){
        const int F=FormulaFamily(R);
        if(F<0||(Direction!=1&&Direction!=-1))return -1;
        int Source=TreasureSource(R);
        if(Source<0)Source=Direction>0?TreasureSources-1:0;
        for(int I=0;I<TreasureSources;++I){
            Source=(Source+TreasureSources+Direction)%TreasureSources;
            if(Mask&(1u<<Source))return TreasureFormula(F,Source);
        }
        return -1;
    }
    constexpr int BrowseUnrecoveredTreasure(int R,unsigned Mask,int Direction=1){
        return BrowseRecoveredTreasure(R,(~Mask)&1023u,Direction);
    }
    static_assert(BrowseUnrecoveredTreasure(FormulaId(0,0),1023u)==-1);
    static_assert(BrowseUnrecoveredTreasure(FormulaId(0,0),1022u)==TreasureFormula(0,0));
    static_assert(BrowseRecoveredTreasure(FormulaId(0,0),0u)==-1);
    static_assert(BrowseRecoveredTreasure(FormulaId(0,0),4u)==TreasureFormula(0,2));
    constexpr int FieldType(int R){return FieldFormula(R)?FormulaFamily(R)-4:-1;}
    constexpr int FieldForMaterial(int Type){return Type==0?0:Type>=1&&Type<4?1:-1;}
    constexpr int MandatoryMaterial(int F){return F==2||F==5?3:F==6?2:0;}
    constexpr int LegacyRadix(int F){return F>=4?22:21;}
    constexpr int ExpandedRadix=29;
    // Partition the new material space by the first digit outside the legacy cube.
    // No new recipe can duplicate any original material vector within its family.
    constexpr int BoxWidth(int Radix,int Box,int I){
        return Box<0?Radix:I<Box?Radix:I==Box?ExpandedRadix-Radix:ExpandedRadix;
    }
    constexpr int BoxSize(int Radix,int Box){
        int Size=1;for(int I=0;I<4;++I)Size*=BoxWidth(Radix,Box,I);return Size;
    }
    constexpr int FormulaMaterial(int R,int I){
        if(!Generated(R)||I<0||I>=4)return 0;
        const int F=FormulaFamily(R),Radix=LegacyRadix(F);
        int V=FormulaVariant(R),Box=-1;
        if(R>=ExtensionStart){
            V-=LegacyFamilyCount(F);
            for(Box=0;Box<4;++Box){
                const int Size=BoxSize(Radix,Box);
                if(V<Size)break;
                V-=Size;
            }
        }
        for(int J=0;J<I;++J)V/=BoxWidth(Radix,Box,J);
        return V%BoxWidth(Radix,Box,I)+int(I==MandatoryMaterial(F))+(I==Box?Radix:0);
    }
    constexpr int FormulaRank(int R){
        int Cost=0;for(int I=0;I<4;++I)Cost+=FormulaMaterial(R,I);
        return Cost>=72?10:1+Cost/8;
    }
    // Count only treasure recipes actually learned, including earlier
    // discoveries that become eligible with a newly recovered rank folio.
    constexpr unsigned LearnedTreasureMask(int Family,int Rank,unsigned Mask){
        if(Family<0||Family>=FamilyCount||Rank<1||Rank>10)return 0;
        unsigned Learned=0;
        for(int Source=0;Source<TreasureSources;++Source)
            if((Mask&(1u<<Source))&&FormulaRank(TreasureFormula(Family,Source))<=Rank)Learned|=1u<<Source;
        return Learned;
    }
    constexpr unsigned NewlyLearnedTreasureMask(int Family,int OldRank,unsigned Before,int NewRank,unsigned After){
        return LearnedTreasureMask(Family,NewRank,After)&~LearnedTreasureMask(Family,OldRank,Before);
    }
    constexpr int LearnedTreasureCount(int Rank,unsigned Mask){
        int N=0;
        for(int F=0;F<FamilyCount;++F){
            const unsigned Learned=LearnedTreasureMask(F,Rank,Mask);
            for(int Source=0;Source<TreasureSources;++Source)N+=int((Learned&(1u<<Source))!=0);
        }
        return N;
    }
    // Count learned ordinary formulas exactly using bounded compositions
    // and inclusion-exclusion, with no per-recipe catalog traversal.
    constexpr int CompositionCount(int Budget){
        return Budget<0?0:int((1LL+Budget)*(2+Budget)*(3+Budget)*(4+Budget)/24);
    }
    constexpr int BoundedDigitCount(const int (&Cap)[4],int Budget){
        if(Budget<0)return 0;
        int Total=0;
        for(unsigned Mask=0;Mask<16;++Mask){
            int Left=Budget,Sign=1;
            for(int I=0;I<4;++I)if(Mask&(1u<<I)){Left-=Cap[I]+1;Sign=-Sign;}
            Total+=Sign*CompositionCount(Left);
        }
        return Total;
    }
    constexpr int CountDigitPrefix(const int (&Width)[4],int Last,int Budget){
        int Digits[4]{};
        for(int I=0;I<4;++I){Digits[I]=Last%Width[I];Last/=Width[I];}
        int Count=0;
        for(int Pivot=3;Pivot>=0;--Pivot){
            if(Digits[Pivot]>0){
                int Cap[4]{};
                for(int I=0;I<=Pivot;++I)Cap[I]=I==Pivot?Digits[I]-1:Width[I]-1;
                Count+=BoundedDigitCount(Cap,Budget);
            }
            Budget-=Digits[Pivot];
        }
        return Count+int(Budget>=0);
    }
    // Prefix length is exclusive, so the selected formula's 1-based
    // position is its prefix count through Variant+1.
    constexpr int LearnedFamilyPrefix(int Family,int Rank,unsigned Mask,int Length){
        if(Family<0||Family>=FamilyCount||Rank<1||Rank>10||Length<0||Length>FormulasPerProfession)return 0;
        const int Ordinary=FormulasPerProfession-TreasureSources;
        int Count=0,Remaining=Length<Ordinary?Length:Ordinary;
        if(Rank==10)Count=Remaining;
        else{
            const int Radix=LegacyRadix(Family);
            for(int Box=-1;Box<4&&Remaining>0;++Box){
                const int Size=Box<0?LegacyFamilyCount(Family):BoxSize(Radix,Box);
                const int BoxLength=Size<Remaining?Size:Remaining;
                int Width[4]{};
                for(int I=0;I<4;++I)Width[I]=BoxWidth(Radix,Box,I);
                Count+=CountDigitPrefix(Width,BoxLength-1,Rank*8-2-(Box>=0?Radix:0));
                Remaining-=BoxLength;
            }
        }
        const unsigned Learned=LearnedTreasureMask(Family,Rank,Mask);
        for(int Source=0;Source<TreasureSources&&Ordinary+Source<Length;++Source)Count+=int((Learned&(1u<<Source))!=0);
        return Count;
    }
    // Full ordinary totals are invariant; compute them once at compile time.
    struct FOrdinaryCatalogTotals {
        int Counts[FamilyCount][11]{};
        constexpr FOrdinaryCatalogTotals(){
            for(int F=0;F<FamilyCount;++F)for(int Rank=1;Rank<=10;++Rank)
                Counts[F][Rank]=LearnedFamilyPrefix(F,Rank,0u,FormulasPerProfession);
        }
    };
    inline constexpr FOrdinaryCatalogTotals OrdinaryCatalogTotals{};
    constexpr int LearnedFamilyCount(int Family,int Rank,unsigned Mask){
        if(Family<0||Family>=FamilyCount||Rank<1||Rank>10)return 0;
        int Count=OrdinaryCatalogTotals.Counts[Family][Rank];
        const unsigned Learned=LearnedTreasureMask(Family,Rank,Mask);
        for(int I=0;I<TreasureSources;++I)Count+=int((Learned&(1u<<I))!=0);
        return Count;
    }
    constexpr int LearnedTierCount(int Family,int Rank,unsigned Mask){
        if(Rank<1||Rank>10)return 0;
        return LearnedFamilyCount(Family,Rank,Mask)-LearnedFamilyCount(Family,Rank-1,Mask);
    }
    constexpr int OrdinaryCatalogGain(int BeforeRank,int AfterRank){
        if(BeforeRank<1||AfterRank<BeforeRank||AfterRank>10)return 0;
        int Gain=0;
        for(int F=0;F<FamilyCount;++F)
            Gain+=OrdinaryCatalogTotals.Counts[F][AfterRank]-OrdinaryCatalogTotals.Counts[F][BeforeRank];
        return Gain;
    }
    static_assert(OrdinaryCatalogGain(1,10)==FamilyCount*(FormulasPerProfession-TreasureSources-210));
    static_assert(OrdinaryCatalogGain(10,10)==0);
    constexpr int LearnedFormulaPosition(int Recipe,int Rank,unsigned Mask){
        if(!Generated(Recipe)||Rank<1||Rank>10||FormulaRank(Recipe)>Rank||!FormulaKnown(Recipe,Mask))return 0;
        return LearnedFamilyPrefix(FormulaFamily(Recipe),Rank,Mask,FormulaVariant(Recipe)+1);
    }
    // Invert the monotonic learned-prefix count on explicit navigation.
    // At most 20 binary-search iterations for a 666,666-entry family.
    constexpr int LearnedFormulaAt(int Family,int Rank,unsigned Mask,int Position){
        if(Position<1||Position>LearnedFamilyCount(Family,Rank,Mask))return -1;
        int Low=0,High=FormulasPerProfession-1;
        while(Low<High){
            const int Mid=Low+(High-Low)/2;
            if(LearnedFamilyPrefix(Family,Rank,Mask,Mid+1)>=Position)High=Mid;
            else Low=Mid+1;
        }
        return FormulaId(Family,Low);
    }
    // A rank-specific view is the difference between two cumulative prefixes.
    // Rank 1 has no preceding tier. No extra catalog or mutable index.
    constexpr int LearnedTierPrefix(int Family,int Rank,unsigned Mask,int Length){
        if(Rank<1||Rank>10)return 0;
        return LearnedFamilyPrefix(Family,Rank,Mask,Length)-LearnedFamilyPrefix(Family,Rank-1,Mask,Length);
    }
    constexpr int LearnedTierPosition(int Recipe,int Rank,unsigned Mask){
        if(!Generated(Recipe)||Rank<1||Rank>10||FormulaRank(Recipe)!=Rank||!FormulaKnown(Recipe,Mask))return 0;
        return LearnedTierPrefix(FormulaFamily(Recipe),Rank,Mask,FormulaVariant(Recipe)+1);
    }
    constexpr int LearnedTierAt(int Family,int Rank,unsigned Mask,int Position){
        if(Position<1||Position>LearnedTierCount(Family,Rank,Mask))return -1;
        int Low=0,High=FormulasPerProfession-1;
        while(Low<High){
            const int Mid=Low+(High-Low)/2;
            if(LearnedTierPrefix(Family,Rank,Mask,Mid+1)>=Position)High=Mid;
            else Low=Mid+1;
        }
        return FormulaId(Family,Low);
    }
    // Preserve the reader's place when changing tiers. Clamp only if
    // the destination tier has fewer learned formulas.
    constexpr int BrowseTierPosition(int Recipe,int LearnedRank,unsigned Mask){
        if(!Generated(Recipe)||LearnedRank<2||LearnedRank>10)return -1;
        const int Current=FormulaRank(Recipe),Family=FormulaFamily(Recipe);
        if(Current>LearnedRank||!FormulaKnown(Recipe,Mask))return -1;
        const int Tier=Current%LearnedRank+1;
        const int Position=LearnedTierPosition(Recipe,Current,Mask);
        const int Count=LearnedTierCount(Family,Tier,Mask);
        return LearnedTierAt(Family,Tier,Mask,Position>Count?Count:Position);
    }
    static_assert(LearnedTierPosition(FormulaId(0,0),1,0u)==1);
    static_assert(LearnedTierAt(0,1,0u,211)==-1);
    // Retain the same material variant if learned in the next profession.
    // Otherwise preserve the learned ordinal, clamped to that family's size.
    constexpr int BrowseLearnedProfession(int Recipe,int Rank,unsigned Mask){
        if(!Generated(Recipe)||Rank<1||Rank>10)return -1;
        const int Family=(FormulaFamily(Recipe)+1)%FamilyCount;
        const int Next=FormulaId(Family,FormulaVariant(Recipe));
        if(LearnedFormulaPosition(Next,Rank,Mask)>0)return Next;
        const int Position=LearnedFormulaPosition(Recipe,Rank,Mask);
        const int Count=LearnedFamilyCount(Family,Rank,Mask);
        if(Count<=0)return -1;
        return LearnedFormulaAt(Family,Rank,Mask,Position<1?1:Position>Count?Count:Position);
    }
    static_assert(LearnedFormulaAt(0,1,0u,1)==FormulaId(0,0));
    static_assert(LearnedFormulaAt(0,1,0u,211)==-1);
    static_assert(LearnedFormulaAt(6,10,1023u,FormulasPerProfession)==TreasureFormula(6,9));
    static_assert(LearnedFormulaPosition(FormulaId(0,0),1,0u)==1);
    static_assert(LearnedFormulaPosition(TreasureFormula(0,9),10,0u)==0);
    static_assert(LearnedFormulaPosition(TreasureFormula(0,9),10,1023u)==FormulasPerProfession);
    static_assert(LearnedFamilyCount(0,1,0u)==210);
    static_assert(LearnedFamilyCount(6,10,0u)==FormulasPerProfession-TreasureSources);
    static_assert(LearnedFamilyCount(6,10,1023u)==FormulasPerProfession);
    static_assert(LearnedTreasureCount(10,1023u)==70);
    static_assert(LearnedTreasureCount(1,0u)==0);
    // Exact bounded ordinary-recipe search. Each mixed-radix box is clipped
    // to the published catalog (and excludes the discovery-only treasure tail).
    // Partition its valid ordinal prefix into at most five rectangular ranges,
    // then minimize missing ingredients, total cost and stable recipe ID.
    // No catalog scan, heap allocation or hidden treasure recipe selection.
    constexpr int AffordableRankFormula(int Family,int Rank,const int (&Stock)[4],const int* Owned=nullptr,int Quantity=1){
        if(Family<0||Family>=FamilyCount||Rank<1||Rank>10||Quantity<1||Quantity>MaxBatchCrafts)return -1;
        for(int I=0;I<4;++I)
            if(Stock[I]<0||(Owned&&(Owned[I]<0||Owned[I]>Stock[I])))return -1;
        const int Radix=LegacyRadix(Family),Mandatory=MandatoryMaterial(Family);
        const int Required=Rank==1?1:8*(Rank-1);
        const int MaxCost=Rank==10?4*(ExpandedRadix-1)+1:Rank*8-1;
        int Best=-1,BestCost=1000,BestMissing=1000,Offset=0;
        for(int Box=-1;Box<4;++Box){
            const int Size=Box<0?LegacyFamilyCount(Family):BoxSize(Radix,Box);
            const int Start=Offset;
            Offset+=Size;
            const int Remaining=FormulasPerProfession-TreasureSources-Start;
            if(Remaining<=0)break;
            const int Limit=(Size<Remaining?Size:Remaining)-1;
            int Width[4]{},Base[4]{},MaxDigit[4]{},Rest=Limit;
            for(int I=0;I<4;++I){
                Width[I]=BoxWidth(Radix,Box,I);
                Base[I]=int(I==Mandatory)+(I==Box?Radix:0);
                MaxDigit[I]=Rest%Width[I];Rest/=Width[I];
            }
            // High digits equal the limit until the first smaller digit.
            // Pivot -1 represents the single vector exactly at the limit.
            for(int Pivot=3;Pivot>=-1;--Pivot){
                int Digits[4]{},Cap[4]{},Minimum=0;
                bool Fits=true;
                for(int I=0;I<4;++I){
                    Digits[I]=I>Pivot?MaxDigit[I]:0;
                    const int Upper=I>Pivot?MaxDigit[I]:I==Pivot?MaxDigit[I]-1:Width[I]-1;
                    const int Available=Stock[I]/Quantity-Base[I];
                    Cap[I]=Available<Upper?Available:Upper;
                    if(Cap[I]<Digits[I]){Fits=false;break;}
                    Minimum+=Base[I]+Digits[I];
                }
                if(!Fits)continue;
                const int Target=Minimum>Required?Minimum:Required;
                if(Target>MaxCost)continue;
                int Left=Target-Minimum;
                if(Owned)for(int I=0;I<4;++I){
                    const int Full=Owned[I]/Quantity;
                    const int Free=Full>Base[I]+Digits[I]?Full-Base[I]-Digits[I]:0;
                    const int Space=Cap[I]-Digits[I];
                    const int Available=Free<Space?Free:Space;
                    const int Add=Left<Available?Left:Available;
                    Digits[I]+=Add;Left-=Add;
                }
                // Partial owned stacks still pay for part of a batch unit.
                // Prefer the largest remaining saving before spending entirely
                // new ingredients; equal savings favor the lower ordinal digit.
                if(Owned)for(int Step=0;Step<4&&Left>0;++Step){
                    int BestDigit=-1,Saving=0;
                    for(int I=0;I<4;++I){
                        if(Digits[I]>=Cap[I])continue;
                        const int Remainder=Owned[I]-Quantity*(Base[I]+Digits[I]);
                        if(Remainder>Saving&&Remainder<Quantity){BestDigit=I;Saving=Remainder;}
                    }
                    if(BestDigit<0)break;
                    ++Digits[BestDigit];--Left;
                }
                int Missing=0,Variant=0,Place=1;
                for(int I=0;I<4;++I){
                    const int Available=Cap[I]-Digits[I];
                    const int Add=Left<Available?Left:Available;
                    Digits[I]+=Add;Left-=Add;
                    Variant+=Digits[I]*Place;Place*=Width[I];
                    const int Need=Quantity*(Base[I]+Digits[I]);
                    if(Owned&&Need>Owned[I])Missing+=Need-Owned[I];
                }
                if(Left!=0)continue;
                const int Id=FormulaId(Family,Start+Variant);
                if(Id<0)continue;
                if(Missing<BestMissing||(Missing==BestMissing&&(Target<BestCost||
                    (Target==BestCost&&(Best<0||Id<Best))))){
                    Best=Id;BestCost=Target;BestMissing=Missing;
                }
            }
        }
        return Best;
    }
    constexpr int BrowseFormula(int R,int Delta){
        if(!Generated(R))return RecipeCount;
        if(Delta<-GeneratedCount||Delta>GeneratedCount)return R;
        return RecipeCount+(R-RecipeCount+GeneratedCount+Delta)%GeneratedCount;
    }
    constexpr int BrowseFamily(int R,int Delta){
        if(!Generated(R)||Delta<-FormulasPerProfession||Delta>FormulasPerProfession)return R;
        return FormulaId(FormulaFamily(R),(FormulaVariant(R)+FormulasPerProfession+Delta)%FormulasPerProfession);
    }
    constexpr int BrowseProfession(int R){
        if(!Generated(R))return RecipeCount;
        return FormulaId((FormulaFamily(R)+1)%FamilyCount,FormulaVariant(R));
    }
    static_assert(ExtensionBase(FamilyCount)==TotalRecipeCount);
    static_assert(FormulaId(0,0)==RecipeCount&&FormulaId(6,FormulasPerProfession-1)==TotalRecipeCount-1);
    static_assert(FormulaFamily(FormulaId(5,500000))==5&&FormulaVariant(FormulaId(5,500000))==500000);
    static_assert(ExpandedRadix*ExpandedRadix*ExpandedRadix*ExpandedRadix-21*21*21*21>=ExtensionSize(0));
    static_assert(ExpandedRadix*ExpandedRadix*ExpandedRadix*ExpandedRadix-22*22*22*22>=ExtensionSize(6));
    // Search only on explicit navigation, keeping the selected profession.
    template<class Known> inline int BrowseLearned(int R,int Delta,Known IsKnown){
        if(!Generated(R)||Delta==0||Delta<-FormulasPerProfession||Delta>FormulasPerProfession)return -1;
        int Candidate=BrowseFamily(R,Delta);
        for(int I=0;I<FormulasPerProfession;++I){
            if(IsKnown(Candidate))return Candidate;
            Candidate=BrowseFamily(Candidate,Delta>0?1:-1);
        }
        return -1;
    }
    // Find the first/last mixed-radix digit vector in an interval whose
    // digit sum fits the learned rank. Entire impossible prefixes are skipped.
    constexpr int FindRankDigits(int Radix,int Box,int Digit,int Low,int High,int Budget,int Direction){
        if(Low>High||Budget<0)return -1;
        if(Digit<0)return 0;
        int Place=1;for(int I=0;I<Digit;++I)Place*=BoxWidth(Radix,Box,I);
        const int Min=Low/Place,Max=High/Place;
        for(int D=Direction>0?Min:Max;D>=Min&&D<=Max;D+=Direction){
            if(D>Budget)continue;
            const int Base=D*Place;
            const int L=Low>Base?Low-Base:0;
            const int H=High-Base<Place-1?High-Base:Place-1;
            const int Tail=FindRankDigits(Radix,Box,Digit-1,L,H,Budget-D,Direction);
            if(Tail>=0)return Base+Tail;
        }
        return -1;
    }
    constexpr int FindLearnedRange(int Family,int Low,int High,int Rank,unsigned Mask,int Direction){
        if(Low>High)return -1;
        const int Radix=LegacyRadix(Family);
        const int Cap=Rank==10?4*(ExpandedRadix-1)+1:Rank*8-1;
        int Best=-1,Offset=0;
        for(int Box=-1;Box<4;++Box){
            const int Size=Box<0?LegacyFamilyCount(Family):BoxSize(Radix,Box);
            const int Start=Offset,End=Start+Size-1;
            Offset+=Size;
            const int L=Low>Start?Low:Start;
            int H=High<End?High:End;
            if(H>=FormulasPerProfession-TreasureSources)H=FormulasPerProfession-TreasureSources-1;
            if(L>H)continue;
            const int Budget=Cap-1-(Box>=0?Radix:0);
            const int Found=FindRankDigits(Radix,Box,3,L-Start,H-Start,Budget,Direction);
            if(Found>=0){
                const int Candidate=Start+Found;
                if(Best<0||(Direction>0?Candidate<Best:Candidate>Best))Best=Candidate;
            }
        }
        // Individually learned treasure recipes are a separate ten-entry tail.
        for(int Source=0;Source<TreasureSources;++Source){
            const int V=FormulasPerProfession-TreasureSources+Source;
            if(V<Low||V>High||!(Mask&(1u<<Source)))continue;
            if(FormulaRank(FormulaId(Family,V))>Rank)continue;
            if(Best<0||(Direction>0?V<Best:V>Best))Best=V;
        }
        return Best;
    }
    constexpr int BrowseLearnedRank(int R,int Delta,int Rank,unsigned Mask){
        if(!Generated(R)||Delta==0||Delta<-FormulasPerProfession||Delta>FormulasPerProfession||Rank<1||Rank>10)return -1;
        const int Family=FormulaFamily(R),Direction=Delta>0?1:-1;
        const int Start=(FormulaVariant(R)+FormulasPerProfession+Delta)%FormulasPerProfession;
        int Found=Direction>0?FindLearnedRange(Family,Start,FormulasPerProfession-1,Rank,Mask,Direction)
            :FindLearnedRange(Family,0,Start,Rank,Mask,Direction);
        if(Found<0)Found=Direction>0?FindLearnedRange(Family,0,Start-1,Rank,Mask,Direction)
            :FindLearnedRange(Family,Start+1,FormulasPerProfession-1,Rank,Mask,Direction);
        return FormulaId(Family,Found);
    }
    static_assert(BrowseLearnedRank(FormulaId(0,0),1,1,0u)==FormulaId(0,1));
    // Navigate by learned recipe tier instead of arbitrary catalog offsets.
    // Each tier representative is a cheap ordinary formula, independent of
    // the player's inventory; treasure-only entries remain discovery gated.
    constexpr int BrowseNextLearnedTier(int R,int LearnedRank,unsigned Mask){
        if(!Generated(R)||LearnedRank<2||LearnedRank>10)return -1;
        const int Family=FormulaFamily(R),Current=FormulaRank(R);
        const int Stock[4]={ExpandedRadix,ExpandedRadix,ExpandedRadix,ExpandedRadix};
        for(int Offset=1;Offset<=LearnedRank;++Offset){
            const int Tier=(Current-1+Offset)%LearnedRank+1;
            if(Tier==Current)continue;
            const int Id=AffordableRankFormula(Family,Tier,Stock);
            if(Generated(Id)&&FormulaRank(Id)==Tier&&FormulaKnown(Id,Mask))return Id;
        }
        return -1;
    }
    static_assert(BrowseNextLearnedTier(FormulaId(0,0),1,0u)==-1);
    static_assert(FormulaRank(BrowseNextLearnedTier(FormulaId(0,0),2,0u))==2);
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
    // Gear upgrades remain explicit single-rarity decisions.
    constexpr bool BatchRecipe(int Recipe) { return FieldFormula(Recipe)||TonicYield(Recipe)>0||MealYield(Recipe)>0||BaitYield(Recipe)>0; }
    constexpr int FirstBatchRow(int Recipe){return MealYield(Recipe)>0?4:3;}
    constexpr int BatchQuantityForRow(int Recipe,int Row){
        return BatchRecipe(Recipe)&&Row>=FirstBatchRow(Recipe)&&Row<FirstBatchRow(Recipe)+MaxBatchCrafts-1?2+Row-FirstBatchRow(Recipe):0;
    }
    constexpr int DetailRowCount(int Recipe){return BatchRecipe(Recipe)?FirstBatchRow(Recipe)+MaxBatchCrafts-1:3;}
    // Inverse of the existing batch row mapping. Single craft remains row 0.
    constexpr int CraftRowForQuantity(int Recipe,int Quantity){
        return !ValidRecipe(Recipe)||Quantity<1||Quantity>MaxBatchCrafts?-1:
            Quantity==1?0:BatchRecipe(Recipe)?FirstBatchRow(Recipe)+Quantity-2:-1;
    }
    static_assert(CraftRowForQuantity(4,2)==4&&CraftRowForQuantity(0,2)==3&&CraftRowForQuantity(1,2)==-1);
    constexpr int ProvisionCapacity=5;
    enum class ProvisionReadiness { Ready, Combat, Empty, FullHealth, Invalid };
    inline ProvisionReadiness CanEatProvision(int Stock,float Health,float MaxHealth,bool Combat){
        if(Combat)return ProvisionReadiness::Combat;
        if(Stock<0||Stock>ProvisionCapacity||!std::isfinite(Health)||!std::isfinite(MaxHealth)
            ||Health<=0.f||MaxHealth<=0.f||Health>MaxHealth)return ProvisionReadiness::Invalid;
        if(Stock==0)return ProvisionReadiness::Empty;
        if(Health>=MaxHealth)return ProvisionReadiness::FullHealth;
        return ProvisionReadiness::Ready;
    }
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
        // Use the same counter limits for real crafts and supply advice.
        bool CanRecordCrafts(int Recipe,int Count)const{
            if(!ValidRecipe(Recipe)||Count<1||Count>MaxBatchCrafts)return false;
            if(TonicYield(Recipe)>0)return AlchemyCrafts>=0&&AlchemyCrafts<=MaxCraftCount-Count;
            if(ArmorPiece(Recipe)>=0||TackleRecipe(Recipe))return SmithingCrafts>=0&&SmithingCrafts<=MaxCraftCount-Count;
            if(MealYield(Recipe)>0)return CookingCrafts>=0&&CookingCrafts<=MaxCraftCount-Count&&
                Provisions>=0&&Provisions<=ProvisionCapacity&&Provisions<=MaxMealYield*CookingCrafts;
            return true;
        }
        int FieldCharges[3]{};
        int FieldStock(int Type)const{return Type>=0&&Type<3?FieldCharges[Type]:0;}
        int AvailableFieldKit(int Material)const{
            const int Type=FieldForMaterial(Material);
            if(Type<0)return -1;
            return FieldCharges[Type]>0&&FieldCharges[Type]<=FieldCapacity?Type:FieldCharges[2]>0&&FieldCharges[2]<=FieldCapacity?2:-1;
        }
        // Choose by actual renewal, not theoretical bonus. Equal outcomes
        // consume the more abundant stock; ties conserve universal supplies.
        // A capped resource never consumes a kit for zero benefit.
        struct FFieldKitPlan {int Type=-1;float Seconds=0.f;};
        constexpr FFieldKitPlan PlanFieldKit(int Material,int General,int Specialty,bool Mastered)const{
            using namespace MoonfallOceanGathering;
            const float Baseline=SpecializedRecovery(General,Specialty,false,Mastered);
            FFieldKitPlan Best{-1,Baseline};
            const int Specific=FieldForMaterial(Material);
            if(Specific<0||General<0||Specialty<0)return Best;
            const int Types[2]={Specific,2};
            for(int Type:Types){
                const int Stock=FieldCharges[Type];
                if(Stock<=0||Stock>FieldCapacity)continue;
                const float Seconds=SpecializedRecovery(General,Specialty,true,Mastered,Type<2);
                if(Seconds>=Baseline)continue;
                if(Seconds<Best.Seconds||(Seconds==Best.Seconds&&Best.Type>=0&&Stock>FieldCharges[Best.Type]))
                    Best={Type,Seconds};
            }
            return Best;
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
            if(C.Catches()<0)return -1;
            // Use the largest remaining stack first, retaining a stable
            // species order for ties. Trophy records are independent of stock.
            int FishId=-1,BestStock=0;
            for(int I=0;I<3;++I) {
                const int Stock=RemainingSpecies(I,C);
                if(Stock<0)return -1;
                if(Stock>BestStock){FishId=I;BestStock=Stock;}
            }
            return FishId;
        }
        bool CanDeliver(int Province,const MoonfallOceanGathering::FCollection& C,
                        const MoonfallAquaticRewards::FSessionGear& Gear) const {
            const int Mineral=ContractMineral(Province);
            return Mineral>=0 && AvailableMaterials(C)>=0 && !(DeliveredContracts&~ContractMask) && !HasDelivered(Province)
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
            if(Id<0||Id>=3)return 0;
            const int Total=C.Species(Id),Used=FishSpent[Id];
            return Total>=0&&Total<=MoonfallOceanGathering::MaxSessionCatches&&Used>=0&&Used<=Total?Total-Used:-1;
        }
        int RemainingFish(const MoonfallOceanGathering::FCollection& C) const {
            if(C.Catches()<0)return -1;
            int N=0;
            for(int I=0;I<3;++I){const int Stock=RemainingSpecies(I,C);if(Stock<0)return -1;N+=Stock;}
            return N;
        }
        int AvailableMaterials(const MoonfallOceanGathering::FCollection& C) const {
            int N=0;
            for(int I=0;I<4;++I){const int Stock=RemainingMaterial(I,C);if(Stock<0)return -1;N+=Stock;}
            return N;
        }
        int RemainingMaterial(int Id,const MoonfallOceanGathering::FCollection& C) const {
            if(Id<0||Id>=4)return 0;
            const int Total=C.Material(Id),Used=Spent[Id];
            return Total>=0&&Total<=MoonfallOceanGathering::MaxMaterialPerType&&Used>=0&&Used<=Total?Total-Used:-1;
        }
        bool HasMaterial(int Id,const MoonfallOceanGathering::FCollection& C) const {
            return Id>=0&&Id<4&&RemainingMaterial(Id,C)>0;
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
            if(!Mask||AvailableMaterials(C)<0||!CanRecordCrafts(Recipe,1)) return false;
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
    // Commit landed stock, trophy records and bait together. The caller
    // commits staged school depletion only after this succeeds.
    inline bool LandFish(FWorkshop& Workshop,MoonfallOceanGathering::FCollection& Collection,
        int Event,int Roll,int Preferred,bool Trophy,int Legendary,bool ConsumeBait){
        if(Workshop.Bait<0||Workshop.Bait>BaitCapacity||Workshop.RemainingFish(Collection)<0)return false;
        auto NextWorkshop=Workshop;
        auto NextCollection=Collection;
        if(!NextCollection.Catch(Event,Roll,Preferred,Trophy,Legendary))return false;
        if(ConsumeBait&&!NextWorkshop.UseBait())return false;
        Workshop=NextWorkshop;
        Collection=NextCollection;
        return true;
    }
    struct FQuote {
        bool Valid=false,RankLocked=false,HuntLocked=false,MissingFish=false,MissingGear=false,MaxRarity=false,OutputFull=false,DiscoveryLocked=false;
        bool TrainingUnavailable=false;
        unsigned MissingMaterials=0;
        int Recipe=-1,Rank=1,Required=1,Available=0,OutputPerCraft=0;
        bool Ready()const{return Valid&&Available>0;}
        int BatchOutput()const{return Ready()?Available*OutputPerCraft:0;}
    };
    // Pure requirements for an explicit quantity, even when the batch
    // cannot be crafted. Separate from the authoritative transaction quote.
    struct FBatchRequirements {
        bool Valid=false;
        int Required[4]{},Missing[4]{};
        int FishRequired=0,FishMissing=0;
    };
    inline FBatchRequirements BatchRequirements(const FWorkshop& W,int Recipe,int Count,
        const MoonfallOceanGathering::FCollection& C){
        FBatchRequirements P{};
        if(!ValidRecipe(Recipe)||Count<1||Count>MaxBatchCrafts||(Count>1&&!BatchRecipe(Recipe))
           ||W.AvailableMaterials(C)<0||(NeedsFish(Recipe)&&W.RemainingFish(C)<0))return P;
        P.Valid=true;
        for(int I=0;I<4;++I){
            P.Required[I]=MaterialCost(Recipe,I)*Count;
            const int Stock=W.RemainingMaterial(I,C);
            const int Available=Stock>0?Stock:0;
            P.Missing[I]=P.Required[I]>Available?P.Required[I]-Available:0;
        }
        P.FishRequired=NeedsFish(Recipe)?Count:0;
        const int Fish=W.RemainingFish(C);
        const int AvailableFish=Fish>0?Fish:0;
        P.FishMissing=P.FishRequired>AvailableFish?P.FishRequired-AvailableFish:0;
        return P;
    }
    // Prefer immediately renewable missing materials, then the largest
    // shortfall. When none are ready, prefer the shortest renewal delay.
    struct FGatheringAdvice {
        int Material=-1,Missing=0,ReadyNodes=0;
        double NextSeconds=-1.0;
    };
    inline FGatheringAdvice GatherNext(const FBatchRequirements& Need,
        const MoonfallOceanGathering::FCollection& C,double Now){
        FGatheringAdvice Best{};
        if(!Need.Valid||!std::isfinite(Now)||Now<0.0)return Best;
        for(int I=0;I<4;++I){
            if(Need.Missing[I]<=0)continue;
            const auto R=C.MaterialRenewal(I,Now);
            if(R.NextSeconds<0.0)continue;
            const bool Ready=R.ReadyNodes>0,BestReady=Best.ReadyNodes>0;
            const bool Better=Best.Material<0||(Ready&&!BestReady)
                ||(Ready==BestReady&&(Ready?Need.Missing[I]>Best.Missing:
                    R.NextSeconds<Best.NextSeconds||(R.NextSeconds==Best.NextSeconds&&Need.Missing[I]>Best.Missing)));
            if(Better)Best={I,Need.Missing[I],R.ReadyNodes,R.NextSeconds};
        }
        return Best;
    }
    // Compare only known regions, preferring a ready node in the selected
    // region when possible. The base island (-1) is always a candidate.
    struct FRegionalGatheringAdvice {
        FGatheringAdvice Advice{};
        int Province=-2;
    };
    inline FRegionalGatheringAdvice GatherNextRegional(const FBatchRequirements& Need,
        const MoonfallOceanGathering::FCollection& C,double Now,unsigned Visited,int Preferred=-2){
        FRegionalGatheringAdvice Best{};
        if(!Need.Valid||!std::isfinite(Now)||Now<0.0)return Best;
        for(int Province=-1;Province<9;++Province){
            if(Province>=0&&!(Visited&(1u<<Province)))continue;
            for(int I=0;I<4;++I){
                if(Need.Missing[I]<=0)continue;
                const auto R=C.MaterialRenewal(I,Now,Province);
                if(R.NextSeconds<0.0)continue;
                const auto& Prev=Best.Advice;
                const bool Ready=R.ReadyNodes>0,BestReady=Prev.ReadyNodes>0;
                bool Better=Prev.Material<0||(Ready&&!BestReady);
                if(Prev.Material>=0&&Ready==BestReady){
                    if(Ready){
                        const bool Here=Province==Preferred,There=Best.Province==Preferred;
                        Better=Here!=There?Here:Need.Missing[I]>Prev.Missing||
                            (Need.Missing[I]==Prev.Missing&&R.ReadyNodes>Prev.ReadyNodes);
                    }else Better=R.NextSeconds<Prev.NextSeconds||
                        (R.NextSeconds==Prev.NextSeconds&&Need.Missing[I]>Prev.Missing);
                }
                if(Better)Best={{I,Need.Missing[I],R.ReadyNodes,R.NextSeconds},Province};
            }
        }
        return Best;
    }
    // A gathering trip groups all missing materials available in one known
    // region. Count only immediately harvestable nodes, never future yields.
    struct FRegionalSupplyPlan {
        int Province=-2,ReadyUnits=0,MissingUnits=0,ReadyTypes=0;
        int Ready[4]{};
        constexpr bool Complete()const{return MissingUnits>0&&ReadyUnits==MissingUnits;}
    };
    inline FRegionalSupplyPlan PlanRegionalSupplies(const FBatchRequirements& Need,
        const MoonfallOceanGathering::FCollection& C,double Now,unsigned Visited,int Preferred=-2,bool IncludeIsland=true){
        FRegionalSupplyPlan Best{};
        if(!Need.Valid||!std::isfinite(Now)||Now<0.0)return Best;
        int Total=0;
        for(int I=0;I<4;++I){
            if(Need.Missing[I]<0||Need.Missing[I]>MaxBatchCrafts*ExpandedRadix)return Best;
            Total+=Need.Missing[I];
        }
        if(Total==0)return Best;
        for(int Province=-1;Province<9;++Province){
            if(Province>=0&&!(Visited&(1u<<Province)))continue;
            if(Province==-1&&!IncludeIsland)continue;
            FRegionalSupplyPlan Candidate{};
            Candidate.Province=Province;Candidate.MissingUnits=Total;
            for(int I=0;I<4;++I){
                if(Need.Missing[I]==0)continue;
                const int Stock=C.MaterialRenewal(I,Now,Province).ReadyNodes;
                Candidate.Ready[I]=Stock<Need.Missing[I]?Stock:Need.Missing[I];
                Candidate.ReadyUnits+=Candidate.Ready[I];
                Candidate.ReadyTypes+=int(Candidate.Ready[I]>0);
            }
            if(Candidate.ReadyUnits<=0)continue;
            const bool Better=Candidate.ReadyUnits>Best.ReadyUnits||
                (Candidate.ReadyUnits==Best.ReadyUnits&&
                 ((Province==Preferred)!=(Best.Province==Preferred)?Province==Preferred:Candidate.ReadyTypes>Best.ReadyTypes));
            if(Better)Best=Candidate;
        }
        return Best;
    }
    // A bounded supply itinerary, not a travel-time or pathfinding estimate.
    // Each region contributes its currently ready stock at most once.
    struct FSupplyItinerary {
        FRegionalSupplyPlan Stops[10]{};
        int Count=0,ReadyUnits=0,MissingUnits=0;
        int Remaining[4]{};
        constexpr bool Complete()const{return MissingUnits>0&&ReadyUnits==MissingUnits;}
    };
    inline FSupplyItinerary PlanSupplyItinerary(const FBatchRequirements& Need,
        const MoonfallOceanGathering::FCollection& C,double Now,unsigned Visited,int Preferred=-2){
        FSupplyItinerary Route{};
        if(!Need.Valid||!std::isfinite(Now)||Now<0.0||C.Materials()<0)return Route;
        for(int I=0;I<4;++I)
            if(Need.Missing[I]<0||Need.Missing[I]>MaxBatchCrafts*ExpandedRadix)return Route;
        int Stock[10][4]{},Target[4]{};
        unsigned Eligible=0;
        for(int I=0;I<4;++I){
            Route.Remaining[I]=Need.Missing[I];
            Route.MissingUnits+=Need.Missing[I];
            const int Capacity=MoonfallOceanGathering::MaxMaterialPerType-C.Material(I);
            Target[I]=Need.Missing[I]<Capacity?Need.Missing[I]:Capacity;
        }
        if(Route.MissingUnits==0)return Route;
        // Cache each known region once. Exhaustive selection is bounded to
        // 1023 subsets, finding the fewest stops for maximum immediate supply.
        for(int Slot=0;Slot<10;++Slot){
            if(Slot>0&&!(Visited&(1u<<(Slot-1))))continue;
            for(int I=0;I<4;++I){
                if(Target[I]==0)continue;
                Stock[Slot][I]=C.MaterialRenewal(I,Now,Slot-1).ReadyNodes;
                if(Stock[Slot][I]>0)Eligible|=1u<<Slot;
            }
        }
        const unsigned PreferredBit=Preferred>=-1&&Preferred<9?1u<<(Preferred+1):0u;
        unsigned Selected=0;
        int BestUnits=0,BestStops=11;
        int AllStock[4]{},MaxUnits=0;
        for(int Slot=0;Slot<10;++Slot)if(Eligible&(1u<<Slot))
            for(int I=0;I<4;++I)AllStock[I]+=Stock[Slot][I];
        for(int I=0;I<4;++I)MaxUnits+=AllStock[I]<Target[I]?AllStock[I]:Target[I];
        // A single stop attaining the global maximum is provably optimal.
        for(int Slot=0;Slot<10;++Slot)if(Eligible&(1u<<Slot)){
            int Units=0;
            for(int I=0;I<4;++I)Units+=Stock[Slot][I]<Target[I]?Stock[Slot][I]:Target[I];
            if(Units!=MaxUnits)continue;
            const unsigned Bit=1u<<Slot;
            if(!Selected||Bit==PreferredBit){Selected=Bit;BestUnits=Units;BestStops=1;}
        }
        for(unsigned Mask=BestStops==1?0u:Eligible;Mask;Mask=(Mask-1u)&Eligible){
            int Totals[4]{},Stops=0,Units=0;
            for(int Slot=0;Slot<10;++Slot)if(Mask&(1u<<Slot)){
                ++Stops;
                if(BestUnits==MaxUnits&&Stops>BestStops)break;
                for(int I=0;I<4;++I)Totals[I]+=Stock[Slot][I];
            }
            if(BestUnits==MaxUnits&&Stops>BestStops)continue;
            for(int I=0;I<4;++I)Units+=Totals[I]<Target[I]?Totals[I]:Target[I];
            const bool Here=(Mask&PreferredBit)!=0,There=(Selected&PreferredBit)!=0;
            if(Units>BestUnits||(Units==BestUnits&&(Stops<BestStops||
                (Stops==BestStops&&(Here!=There?Here:Mask<Selected))))){
                Selected=Mask;BestUnits=Units;BestStops=Stops;
            }
        }
        // Order the chosen stops by actual contribution to remaining demand.
        while(Selected&&Route.Count<10){
            FRegionalSupplyPlan Best{};
            for(int Slot=0;Slot<10;++Slot)if(Selected&(1u<<Slot)){
                FRegionalSupplyPlan Candidate{};
                Candidate.Province=Slot-1;
                for(int I=0;I<4;++I){
                    Candidate.MissingUnits+=Route.Remaining[I];
                    Candidate.Ready[I]=Stock[Slot][I]<Target[I]?Stock[Slot][I]:Target[I];
                    Candidate.ReadyUnits+=Candidate.Ready[I];
                    Candidate.ReadyTypes+=int(Candidate.Ready[I]>0);
                }
                const bool Here=Candidate.Province==Preferred,There=Best.Province==Preferred;
                if(Candidate.ReadyUnits>Best.ReadyUnits||
                    (Candidate.ReadyUnits==Best.ReadyUnits&&(Here!=There?Here:Candidate.ReadyTypes>Best.ReadyTypes)))
                    Best=Candidate;
            }
            if(Best.ReadyUnits<=0)break;
            Route.Stops[Route.Count++]=Best;
            Route.ReadyUnits+=Best.ReadyUnits;
            for(int I=0;I<4;++I){Route.Remaining[I]-=Best.Ready[I];Target[I]-=Best.Ready[I];}
            Selected&=~(1u<<(Best.Province+1));
        }
        return Route;
    }
    // One renewal per currently depleted node; no assumptions about repeated
    // harvests, player travel, or undiscovered regions.
    struct FSupplyRenewal {
        double NextSeconds=-1.0,CompleteSeconds=-1.0;
        int FutureUnits=0,MissingUnits=0;
    };
    inline FSupplyRenewal ForecastSupplyRenewal(const FBatchRequirements& Need,
        const FSupplyItinerary& Route,const MoonfallOceanGathering::FCollection& C,double Now,unsigned Visited){
        FSupplyRenewal P{};
        if(!Need.Valid||!std::isfinite(Now)||Now<0.0||C.Materials()<0)return P;
        // Validate the entire route before crediting its immediate stock.
        // A malformed route must not hide an impossible material requirement.
        int Requested=0,PlannedReady=0;
        for(int Type=0;Type<4;++Type){
            const int NeedUnits=Need.Missing[Type],Remaining=Route.Remaining[Type];
            if(NeedUnits<0||NeedUnits>MaxBatchCrafts*ExpandedRadix||Remaining<0||Remaining>NeedUnits)return {};
            const int Ready=NeedUnits-Remaining;
            if(Ready>MoonfallOceanGathering::MaxMaterialPerType-C.Material(Type))return {};
            Requested+=NeedUnits;
            PlannedReady+=Ready;
        }
        if(Route.Count<0||Route.Count>10||Route.MissingUnits!=Requested||Route.ReadyUnits!=PlannedReady||
            (Route.Count==0)!=(PlannedReady==0))return {};
        bool Complete=true;
        double Latest=0.0;
        for(int Type=0;Type<4;++Type){
            const int Missing=Route.Remaining[Type];
            P.MissingUnits+=Missing;
            if(Missing==0)continue;
            double Delays[MoonfallOceanGathering::NodeCount]{};
            int Count=0;
            const int Capacity=MoonfallOceanGathering::MaxMaterialPerType-C.Material(Type);
            const int Allowance=Capacity-(Need.Missing[Type]-Missing);
            if(Allowance>0)for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id){
                const int Province=MoonfallOceanGathering::ResourceProvince(Id);
                if(MoonfallOceanGathering::MaterialType(Id)!=Type||(Province>=0&&!(Visited&(1u<<Province))))continue;
                const double At=C.ReadyAt[Id];
                if(!std::isfinite(At)||At<=Now)continue;
                const double Delay=At-Now;
                int Pos=Count++;
                while(Pos>0&&Delays[Pos-1]>Delay){Delays[Pos]=Delays[Pos-1];--Pos;}
                Delays[Pos]=Delay;
            }
            if(Count>Allowance)Count=Allowance>0?Allowance:0;
            const int Units=Count<Missing?Count:Missing;
            P.FutureUnits+=Units;
            if(Units>0&&(P.NextSeconds<0.0||Delays[0]<P.NextSeconds))P.NextSeconds=Delays[0];
            if(Units<Missing)Complete=false;
            else if(Delays[Missing-1]>Latest)Latest=Delays[Missing-1];
        }
        if(Complete&&P.MissingUnits>0)P.CompleteSeconds=Latest;
        return P;
    }
    constexpr int BatchOutputYield(int Recipe){
        return FieldFormula(Recipe)?FieldYield(Recipe):BaitYield(Recipe)>0?BaitYield(Recipe):MealYield(Recipe)>0?MealYield(Recipe):TonicYield(Recipe);
    }
    constexpr int BatchOutputCapacity(int Recipe){
        return !BatchRecipe(Recipe)?0:FieldFormula(Recipe)?FieldCapacity:BaitYield(Recipe)>0?BaitCapacity:MealYield(Recipe)>0?ProvisionCapacity:3;
    }
    constexpr int EmptyStorageBatchLimit(int Recipe){
        const int Yield=BatchOutputYield(Recipe);
        if(Yield<=0)return 0;
        const int Limit=BatchOutputCapacity(Recipe)/Yield;
        return Limit<MaxBatchCrafts?Limit:MaxBatchCrafts;
    }
    static_assert(EmptyStorageBatchLimit(0)==3&&EmptyStorageBatchLimit(8)==1&&EmptyStorageBatchLimit(11)==1&&EmptyStorageBatchLimit(1)==0);
    // Units of output space still needed for a requested batch.
    // Negative means the request or current stock is invalid.
    inline int MissingBatchSpace(const FWorkshop& W,int Recipe,int Count,
        const MoonfallAquaticRewards::FSessionGear& Gear){
        if(!ValidRecipe(Recipe)||!BatchRecipe(Recipe)||Count<1||Count>MaxBatchCrafts)return -1;
        const int Yield=BatchOutputYield(Recipe);
        const int Capacity=BatchOutputCapacity(Recipe);
        const int Stock=FieldFormula(Recipe)?W.FieldStock(FieldType(Recipe)):BaitYield(Recipe)>0?W.Bait:MealYield(Recipe)>0?W.Provisions:Gear.TonicCharges;
        if(Stock<0||Stock>Capacity||Yield<=0)return -1;
        const int Missing=Count*Yield-(Capacity-Stock);
        return Missing>0?Missing:0;
    }
    struct FBatchPreview {
        bool Ready=false;
        int MaterialCost[4]{},FishCost[3]{},Output=0,ResultStock=0;
        int ProfessionActions=0;
        unsigned NextMissingMaterials=0;
        bool NextMissingFish=false;
        int NextMissingSpace=0;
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
        // Forecast the next unit from the simulated post-craft stock, not
        // the current inventory. Keep all simultaneous shortages visible.
        if(BatchRecipe(Recipe)){
            const auto Next=BatchRequirements(After,Recipe,1,C);
            if(Next.Valid){
                for(int I=0;I<4;++I)if(Next.Missing[I]>0)P.NextMissingMaterials|=1u<<I;
                P.NextMissingFish=Next.FishMissing>0;
            }
            P.NextMissingSpace=MissingBatchSpace(After,Recipe,1,ResultGear);
        }
        return P;
    }
    inline FQuote Quote(const FWorkshop& W,int Recipe,int Rank,int HuntRank,
        const MoonfallOceanGathering::FCollection& C,const MoonfallAquaticRewards::FSessionGear& Gear,unsigned Discoveries=1023u){
        FQuote Q{};const unsigned Mask=MaterialMask(Recipe);
        if(!Mask||Rank<1||Rank>10||W.AvailableMaterials(C)<0
           ||(NeedsFish(Recipe)&&W.RemainingFish(C)<0))return Q;
        Q.Valid=true;Q.Recipe=Recipe;Q.Rank=Rank;
        Q.TrainingUnavailable=!W.CanRecordCrafts(Recipe,1);
        const int Piece=ArmorPiece(Recipe),Rarity=Piece>=0?Gear.Rarity(Piece):-1;
        Q.Required=RequiredRank(Recipe,Rarity);Q.RankLocked=Rank<Q.Required;
        Q.DiscoveryLocked=!FormulaKnown(Recipe,Discoveries);
        Q.HuntLocked=!HuntUnlocked(Recipe,HuntRank);
        Q.MissingGear=Piece>=0&&Rarity<1;Q.MaxRarity=Piece>=0&&Rarity>=5;
        for(int I=0;I<4;++I)if((Mask&(1u<<I))&&(!W.HasMaterial(I,C)||W.RemainingMaterial(I,C)<MaterialCost(Recipe,I)))Q.MissingMaterials|=1u<<I;
        Q.MissingFish=NeedsFish(Recipe)&&W.FirstAvailableFish(C)<0;
        Q.OutputPerCraft=FieldFormula(Recipe)?FieldYield(Recipe):BaitYield(Recipe)>0?BaitYield(Recipe):TonicYield(Recipe)>0?TonicYield(Recipe):MealYield(Recipe)>0?MealYield(Recipe):1;
        Q.OutputFull=FieldFormula(Recipe)?W.FieldStock(FieldType(Recipe))<0||W.FieldStock(FieldType(Recipe))>FieldCapacity-FieldYield(Recipe):BaitYield(Recipe)>0?W.Bait<0||W.Bait>BaitCapacity-BaitYield(Recipe):
            TonicYield(Recipe)>0?Gear.TonicCharges<0||Gear.TonicCharges>3-TonicYield(Recipe):MealYield(Recipe)>0?W.Provisions<0||W.Provisions>ProvisionCapacity-MealYield(Recipe):false;
        if(!Q.RankLocked&&!Q.HuntLocked&&!Q.DiscoveryLocked)Q.Available=BatchRecipe(Recipe)?W.BatchCount(Recipe,C,Gear):int(W.CanCraft(Recipe,C,Gear));
        return Q;
    }
    // Explicit smart selection considers affordable batches and recovered
    // treasure formulas. Bound work to 50 ordinary and 10 treasure candidates,
    // quote each distinct recipe once, and never mutate inventory.
    // Only processing professions gain training from these recipes.
    constexpr int TrainingPriority(int Family,int Available,int Target){
        return Family>=0&&Family<=2&&Target>0&&Available>0?(Available<Target?Available:Target):0;
    }
    constexpr int RecommendedQuantity(int Family,int Available,int Target){
        const int Training=TrainingPriority(Family,Available,Target);
        return Training>0?Training:Available>0&&Available<=MaxBatchCrafts?Available:0;
    }
    static_assert(RecommendedQuantity(0,5,2)==2&&RecommendedQuantity(3,5,2)==5);
    inline int RecommendFormula(int Family,int Rank,int HuntRank,const FWorkshop& W,
        const MoonfallOceanGathering::FCollection& C,const MoonfallAquaticRewards::FSessionGear& Gear,unsigned Discoveries=1023u,int TrainingTarget=0){
        if(Family<0||Family>=FamilyCount||Rank<1||Rank>10)return -1;
        int Stock[4]{};
        for(int I=0;I<4;++I){Stock[I]=W.RemainingMaterial(I,C);if(Stock[I]<0)return -1;}
        int Best=-1,BestOutput=0,BestCost=0,BestTraining=0;
        int Seen[10*MaxBatchCrafts+TreasureSources]{};
        int SeenCount=0;
        const auto Consider=[&](int R){
            if(!Generated(R)||FormulaFamily(R)!=Family||!FormulaKnown(R,Discoveries)||FormulaRank(R)>Rank)return;
            for(int I=0;I<SeenCount;++I)if(Seen[I]==R)return;
            if(SeenCount>=10*MaxBatchCrafts+TreasureSources)return;
            Seen[SeenCount++]=R;
            const auto Q=Quote(W,R,Rank,HuntRank,C,Gear,Discoveries);
            if(!Q.Ready())return;
            const int Training=TrainingPriority(Family,Q.Available,TrainingTarget);
            const int Quantity=RecommendedQuantity(Family,Q.Available,TrainingTarget);
            const int Output=Q.OutputPerCraft*Quantity;
            int Cost=0;for(int I=0;I<4;++I)Cost+=MaterialCost(R,I)*Quantity;
            // Training mode minimizes spend for the same attainable progress.
            // Normal production retains maximum-output-first ordering.
            const bool BetterTie=Training>0
                ?Cost<BestCost||(Cost==BestCost&&(Output>BestOutput||(Output==BestOutput&&R<Best)))
                :Output>BestOutput||(Output==BestOutput&&(Cost<BestCost||(Cost==BestCost&&R<Best)));
            if(Training>BestTraining||(Training==BestTraining&&BetterTie)){
                Best=R;BestOutput=Output;BestCost=Cost;BestTraining=Training;
            }
        };
        for(int Tier=1;Tier<=Rank;++Tier){
            // All formulas of a family and tier share output yield. Stop
            // before testing quantities impossible even with empty storage.
            const int TierRecipe=AffordableRankFormula(Family,Tier,Stock);
            if(TierRecipe<0)continue;
            const int Limit=EmptyStorageBatchLimit(TierRecipe);
            for(int Quantity=1;Quantity<=Limit;++Quantity){
                int PerCraft[4]{};
                for(int I=0;I<4;++I)PerCraft[I]=Stock[I]/Quantity;
                Consider(AffordableRankFormula(Family,Tier,PerCraft));
            }
        }
        const unsigned Learned=LearnedTreasureMask(Family,Rank,Discoveries);
        for(int Source=0;Source<TreasureSources;++Source)
            if(Learned&(1u<<Source))Consider(TreasureFormula(Family,Source));
        return Best;
    }
    // When nothing can be crafted now, suggest a learned formula whose
    // missing materials can be gathered from currently known, ready nodes.
    inline int RecommendGatherableFormula(int Family,int Rank,int HuntRank,const FWorkshop& W,
        const MoonfallOceanGathering::FCollection& C,const MoonfallAquaticRewards::FSessionGear& Gear,
        double Now,unsigned Visited,unsigned Discoveries,const MoonfallFishing::FSchoolStock (*Banks)[10]=nullptr,int TrainingTarget=0,int* PlannedQuantity=nullptr){
        if(PlannedQuantity)*PlannedQuantity=0;
        if(Family<0||Family>=FamilyCount||Rank<1||Rank>10||!std::isfinite(Now)||Now<0.0||C.Materials()<0)return -1;
        const int CatchRoom=C.CanCatch()?MoonfallOceanGathering::MaxSessionCatches-C.Catches():0;
        const int FishReady=Banks?MoonfallFishing::ForecastFishingRenewal(*Banks,Now,Visited,MaxBatchCrafts).Ready:MaxBatchCrafts;
        const int FishSupply=FishReady<CatchRoom?FishReady:CatchRoom;
        const bool Training=Family<=2&&TrainingTarget>0;
        int Supply[4]{},Owned[4]{};
        for(int I=0;I<4;++I){
            const int Stock=W.RemainingMaterial(I,C);
            if(Stock<0)return -1;
            int Ready=C.MaterialRenewal(I,Now,-1).ReadyNodes;
            for(int Province=0;Province<9;++Province)if(Visited&(1u<<Province))
                Ready+=C.MaterialRenewal(I,Now,Province).ReadyNodes;
            const int Capacity=MoonfallOceanGathering::MaxMaterialPerType-C.Material(I);
            Owned[I]=Stock;
            Supply[I]=Stock+(Ready<Capacity?Ready:Capacity);
        }
        int Best=-1,BestMissing=1000,BestOutput=0,BestTraining=0;
        int Seen[10*MaxBatchCrafts+TreasureSources]{},SeenCount=0;
        const auto Consider=[&](int R){
            if(!Generated(R)||!FormulaKnown(R,Discoveries)||FormulaRank(R)>Rank)return;
            const auto Q=Quote(W,R,Rank,HuntRank,C,Gear,Discoveries);
            if(!Q.Valid||Q.Ready()||Q.RankLocked||Q.DiscoveryLocked||Q.HuntLocked||Q.OutputFull||Q.TrainingUnavailable)return;
            for(int I=0;I<SeenCount;++I)if(Seen[I]==R)return;
            if(SeenCount>=10*MaxBatchCrafts+TreasureSources)return;
            Seen[SeenCount++]=R;
            const int Limit=Training?EmptyStorageBatchLimit(R):1;
            for(int Quantity=1;Quantity<=Limit;++Quantity){
                if(Training&&Quantity>TrainingTarget)break;
                if(!W.CanRecordCrafts(R,Quantity))break;
                if(BatchRecipe(R)&&MissingBatchSpace(W,R,Quantity,Gear)!=0)break;
                const auto Need=BatchRequirements(W,R,Quantity,C);
                if(!Need.Valid||Need.FishMissing>FishSupply)break;
                int Missing=Need.FishMissing;
                bool Fits=true;
                for(int I=0;I<4;++I){
                    if(Need.Required[I]>Supply[I]){Fits=false;break;}
                    Missing+=Need.Missing[I];
                }
                if(!Fits)break;
                if(Missing<=0)continue;
                const int Progress=Training?Quantity:0,Output=Q.OutputPerCraft*Quantity;
                if(Progress>BestTraining||(Progress==BestTraining&&(Missing<BestMissing||
                    (Missing==BestMissing&&(Output>BestOutput||(Output==BestOutput&&(Best<0||R<Best))))))){
                    Best=R;BestTraining=Progress;BestMissing=Missing;BestOutput=Output;
                    if(PlannedQuantity)*PlannedQuantity=Quantity;
                }
            }
        };
        for(int Tier=1;Tier<=Rank;++Tier){
            const int R=AffordableRankFormula(Family,Tier,Supply,Owned);
            if(R<0)continue;
            Consider(R);
            if(!Training)continue;
            const int Limit=EmptyStorageBatchLimit(R);
            for(int Quantity=2;Quantity<=Limit&&Quantity<=TrainingTarget;++Quantity){
                Consider(AffordableRankFormula(Family,Tier,Supply,Owned,Quantity));
            }
        }
        const unsigned Learned=LearnedTreasureMask(Family,Rank,Discoveries);
        for(int Source=0;Source<TreasureSources;++Source)
            if(Learned&(1u<<Source))Consider(TreasureFormula(Family,Source));
        return Best;
    }
    struct FRenewingFormula {
        int Recipe=-1;
        double WaitSeconds=-1.0;
        int Quantity=0;
    };
    // Explicit smart-selection fallback, evaluated only after immediate and
    // ready-node choices fail. Examine existing renewal deadlines in order.
    inline FRenewingFormula RecommendRenewingFormula(int Family,int Rank,int HuntRank,const FWorkshop& W,
        const MoonfallOceanGathering::FCollection& C,const MoonfallAquaticRewards::FSessionGear& Gear,
        double Now,unsigned Visited,unsigned Discoveries,const MoonfallFishing::FSchoolStock (*Banks)[10]=nullptr,int TrainingTarget=0){
        if(Family<0||Family>=FamilyCount||Rank<1||Rank>10||!std::isfinite(Now)||Now<0.0||C.Materials()<0)return {};
        const int Target=Family<=2&&TrainingTarget>0?(TrainingTarget<MaxBatchCrafts?TrainingTarget:MaxBatchCrafts):1;
        double Times[MoonfallOceanGathering::NodeCount+MaxBatchCrafts]{};
        int Count=0;
        for(int Id=0;Id<MoonfallOceanGathering::NodeCount;++Id){
            const int Province=MoonfallOceanGathering::ResourceProvince(Id);
            const int Type=MoonfallOceanGathering::MaterialType(Id);
            const double At=C.ReadyAt[Id];
            if((Province>=0&&!(Visited&(1u<<Province)))||!std::isfinite(At)||At<=Now||
                C.Material(Type)>=MoonfallOceanGathering::MaxMaterialPerType)continue;
            int Pos=Count;
            while(Pos>0&&Times[Pos-1]>At)--Pos;
            if(Pos>0&&Times[Pos-1]==At)continue;
            for(int I=Count;I>Pos;--I)Times[I]=Times[I-1];
            Times[Pos]=At;++Count;
        }
        const int OwnedFish=W.RemainingFish(C);
        const int CatchRoom=C.CanCatch()?MoonfallOceanGathering::MaxSessionCatches-C.Catches():0;
        if(Banks&&OwnedFish>=0&&OwnedFish<Target&&CatchRoom>0)
        for(int Quantity=OwnedFish+1;Quantity<=Target&&Quantity-OwnedFish<=CatchRoom;++Quantity){
            const auto Fish=MoonfallFishing::ForecastFishingRenewal(*Banks,Now,Visited,Quantity-OwnedFish);
            const double At=Now+Fish.CompleteSeconds;
            if(Fish.CompleteSeconds>0.0&&std::isfinite(At)&&At>Now){
                int Pos=Count;
                while(Pos>0&&Times[Pos-1]>At)--Pos;
                if(Pos==0||Times[Pos-1]!=At){
                    for(int I=Count;I>Pos;--I)Times[I]=Times[I-1];
                    Times[Pos]=At;++Count;
                }
            }
        }
        FRenewingFormula Best{};
        for(int I=0;I<Count;++I){
            int Quantity=0;
            const int Recipe=RecommendGatherableFormula(Family,Rank,HuntRank,W,C,Gear,Times[I],Visited,Discoveries,Banks,TrainingTarget,&Quantity);
            if(Recipe<0||Quantity<=0)continue;
            if(Quantity>Best.Quantity)Best={Recipe,Times[I]-Now,Quantity};
            // A full training target needs no further search. Non-training
            // recommendations retain the earliest feasible single craft.
            if(Best.Quantity>=Target)break;
        }
        return Best;
    }
}
