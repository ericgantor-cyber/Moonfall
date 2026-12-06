#pragma once
#include "MoonfallGearAdvisorPolicy.h"

namespace MoonfallAquaticRewards
{
    // Three existing gear slots. Preview loaned gear never enters the campaign bag.
    constexpr int RewardSlot(int Index) { return Index==0||Index==3 ? 2 : Index==1||Index==4 ? 7 : Index==2||Index==5 ? 6 : -1; }
    constexpr int RewardCode(int Index, int Roll)
    {
        const int Slot=RewardSlot(Index);
        if (Slot<0 || Roll<0 || Roll>99) return 0;
        const int Rarity=Index==5 ? (Roll<20?5:4) : Index>=3 ? (Roll<15?4:3) : (Roll<20?3:2);
        return MoonfallEquipmentLayout::EncodeFullItem(Slot,3,Rarity,Index+1);
    }
    // Each piece has a fixed Focus slot. Invalid or foreign equipment never
    // counts toward a set or suppresses the next legitimate reward.
    constexpr bool ValidPiece(int Piece,int Code) {
        return Piece>=0 && Piece<3 && MoonfallEquipmentLayout::ValidFullItem(Code,RewardSlot(Piece))
            && MoonfallEquipmentLayout::DecodeFullItem(Code).Trait==3;
    }
    // A guardian victory improves the existing one-time chest roll, never
    // grants an extra chest or allows a consumed claim to be rerolled.
    constexpr int GuardianRoll(int Roll,bool Defeated) {
        return Roll<0||Roll>99?-1:Defeated?(Roll<15?0:Roll-15):Roll;
    }
    struct FGuardianJournal {
        unsigned Defeated=0,SpeciesDefeated=0;
        int SpeciesBySlot[6]={-1,-1,-1,-1,-1,-1};
        bool Record(int Slot,int Species) {
            if(Slot<0||Slot>=6||Species<0||Species>=6||!Valid())return false;
            if((Slot==5)!=(Species==5)||(Species==4&&Slot!=4))return false;
            const bool FirstSlot=!(Defeated&(1u<<Slot));
            const bool FirstSpecies=!(SpeciesDefeated&(1u<<Species));
            if(!FirstSlot&&!FirstSpecies)return false;
            if(FirstSlot){
                Defeated|=1u<<Slot;
                SpeciesBySlot[Slot]=Species;
            }
            SpeciesDefeated|=1u<<Species;
            return true;
        }
        bool HasSpecies(int Species) const {return Species>=0&&Species<6&&!(SpeciesDefeated&~63u)&&(SpeciesDefeated&(1u<<Species));}
        int SpeciesCount() const {int N=0;for(int I=0;I<6;++I)if(HasSpecies(I))++N;return N;}
        int SlotSpecies(int Slot) const {return Has(Slot)&&HasSpecies(SpeciesBySlot[Slot])?SpeciesBySlot[Slot]:-1;}
        int Rank() const {const int N=Count();return N>=6?3:N>=3?2:N>=1?1:0;}
        bool Valid() const {
            if((Defeated&~63u)||(SpeciesDefeated&~63u))return false;
            unsigned Derived=0;
            for(int Slot=0;Slot<6;++Slot){
                const int Species=SpeciesBySlot[Slot];
                if(!(Defeated&(1u<<Slot))){if(Species!=-1)return false;continue;}
                if(Species<0||Species>=6||(Slot==5)!=(Species==5)||(Species==4&&Slot!=4))return false;
                Derived|=1u<<Species;
            }
            // First clears remain immutable, while later encounters may add
            // species. Rare and boss entries require their authored grotto.
            if((Derived&~SpeciesDefeated)||(!Defeated&&SpeciesDefeated))return false;
            if((SpeciesDefeated&(1u<<4))&&!(Defeated&(1u<<4)))return false;
            if((SpeciesDefeated&(1u<<5))&&!(Defeated&(1u<<5)))return false;
            if((SpeciesDefeated&15u)&&!(Defeated&31u))return false;
            return true;
        }
        bool Has(int Slot) const {return Slot>=0&&Slot<6&&!(Defeated&~63u)&&(Defeated&(1u<<Slot));}
        int Count() const {int N=0;for(int I=0;I<6;++I)if(Has(I))++N;return N;}
    };
    static_assert(GuardianRoll(34,true)==19&&GuardianRoll(35,true)==20);
    static_assert(GuardianRoll(99,false)==99&&GuardianRoll(100,true)==-1);
    struct FSessionGear {
        unsigned Claims=0;
        int Codes[3]={};
        int LastCode=0;
        int TonicCharges=0;
        bool Claim(int Index,int Roll)
        {
            const int Code=RewardCode(Index,Roll);
            if (!Code || (Claims&~63u) || TonicCharges<0 || TonicCharges>3 || (Claims&(1u<<Index))) return false;
            const int SlotIndex=Index%3;
            const auto Old=MoonfallEquipmentLayout::DecodeFullItem(Codes[SlotIndex]);
            const auto New=MoonfallEquipmentLayout::DecodeFullItem(Code);
            if (!ValidPiece(SlotIndex,Codes[SlotIndex]) || New.Rarity>Old.Rarity || (New.Rarity==Old.Rarity && New.Tier>Old.Tier))
                Codes[SlotIndex]=Code;
            LastCode=Code;
            Claims|=1u<<Index;
            if (Index%2==0 && TonicCharges<3) ++TonicCharges;
            return true;
        }
        bool ConsumeTonic() {
            if (TonicCharges<=0 || TonicCharges>3) return false;
            --TonicCharges;
            return true;
        }
        int Count() const {
            int N=0; for (int I=0;I<6;++I) if (Claims&(1u<<I)) ++N; return N;
        }
        int Pieces() const {
            int N=0; for (int I=0;I<3;++I) if (ValidPiece(I,Codes[I]) && (Claims&((1u<<I)|(1u<<(I+3))))) ++N; return N;
        }
        int Rarity(int Piece) const {
            return Piece>=0 && Piece<3 && ValidPiece(Piece,Codes[Piece]) && (Claims&((1u<<Piece)|(1u<<(Piece+3)))) ? MoonfallEquipmentLayout::DecodeFullItem(Codes[Piece]).Rarity : -1;
        }
    };
}
