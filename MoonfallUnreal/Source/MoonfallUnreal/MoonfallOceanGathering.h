#pragma once
#include <cmath>
namespace MoonfallOceanGathering
{
    constexpr int BaseNodeCount=12;
    constexpr int NodeCount=48;
    constexpr int RegionalNode(int Province,int Type) { return Province>=0&&Province<9&&Type>=0&&Type<4?BaseNodeCount+Province*4+Type:-1; }
    constexpr float RespawnSeconds=90.f;
    constexpr int MaxMaterialPerType=1000000;
    constexpr int MaxSessionCatches=1000000; // arithmetic safety guard, not a gameplay quota
    constexpr int GatheringRank(int Harvests) { return Harvests<0?1:Harvests>=36?10:1+Harvests/4; }
    constexpr int ToolTier(int Harvests) { return 1+(GatheringRank(Harvests)-1)/3; }
    constexpr float RecoverySeconds(int Harvests) { return RespawnSeconds-10.f*(ToolTier(Harvests)-1); }
    // Specialization improves renewal without creating extra materials or XP.
    constexpr float RegionalRenewalBonus(int Harvests,bool Mastered){
        const int Tier=ToolTier(Harvests)-1;
        return !Mastered?0.f:Tier==3?20.f:Tier==2?12.f:Tier==1?5.f:0.f;
    }
    constexpr float SpecialistKitBonus(int SpecialtyActions,bool Specialist){
        const int Tier=ToolTier(SpecialtyActions)-1;
        return !Specialist?0.f:Tier==3?8.f:Tier==2?5.f:Tier==1?2.f:0.f;
    }
    constexpr float SpecializedRecovery(int Harvests,int SpecialtyActions,bool Prepared,bool Mastered=false,bool Specialist=false){
        const float Seconds=RecoverySeconds(Harvests)-5.f*(ToolTier(SpecialtyActions)-1)-(Prepared?15.f+SpecialistKitBonus(SpecialtyActions,Specialist):0.f)-RegionalRenewalBonus(Harvests,Mastered);
        return Seconds<30.f?30.f:Seconds;
    }
    // A supply is never consumed when the minimum renewal time already applies.
    constexpr bool BenefitsFromKit(int Harvests,int SpecialtyActions,bool Mastered,bool Specialist=false){
        return SpecializedRecovery(Harvests,SpecialtyActions,true,Mastered,Specialist)
            <SpecializedRecovery(Harvests,SpecialtyActions,false,Mastered);
    }
    constexpr bool IsResource(int Id) { return Id>=0 && Id<NodeCount; }
    constexpr int ResourceProvince(int Id){return IsResource(Id)&&Id>=BaseNodeCount?(Id-BaseNodeCount)/4:-1;}
    static_assert(RegionalRenewalBonus(36,true)==20.f&&RegionalRenewalBonus(36,false)==0.f);
    static_assert(SpecializedRecovery(36,36,true,true)==30.f);
    constexpr int MaterialType(int Id) { return IsResource(Id)?Id%4:-1; }
    constexpr bool CanCollect(int Id,bool Swimming,bool /*Grounded*/,bool Manual) {
        return IsResource(Id) && Swimming && Manual;
    }
    struct FMaterialRenewal {
        int ReadyNodes=0;
        double NextSeconds=-1.0;
    };
    struct FCollection {
        double ReadyAt[NodeCount]={};
        int Harvested[4]={};
        int Fish[3]={};
        unsigned LegendarySeen=0;
        bool LastLegendary=false;
        int TrophyCatches=0;
        int TrophySpecies[3]={};
        int LastSpecies=-1;
        bool LastTrophy=false;
        bool Ready(int Id,double Now) const {
            return IsResource(Id) && std::isfinite(Now) && Now>=0.0 && std::isfinite(ReadyAt[Id])
                && ReadyAt[Id]>=0.0 && Now>=ReadyAt[Id] && Materials()>=0
                && std::isfinite(Now+RespawnSeconds) && Now+RespawnSeconds>Now
                && Harvested[MaterialType(Id)]<MaxMaterialPerType;
        }
        bool Collect(int Id,int Event,double Now,int EffectiveHarvests=-1,bool Prepared=false,int SpecialtyActions=0,bool Mastered=false,bool Specialist=false) {
            if(Event<0||Event>2||!Ready(Id,Now)) return false;
            const double Deadline=Now+SpecializedRecovery(EffectiveHarvests<0?Materials():EffectiveHarvests,SpecialtyActions,Prepared,Mastered,Specialist);
            // A reduced recovery may be smaller than the clock's precision.
            if(!std::isfinite(Deadline)||Deadline<=Now)return false;
            ReadyAt[Id]=Deadline;
            ++Harvested[MaterialType(Id)];
            return true;
        }
        double RemainingCooldown(int Id,double Now) const {
            // Negative is unavailable/invalid; zero is an authoritative ready node.
            if(!IsResource(Id)||!std::isfinite(Now)||Now<0||!std::isfinite(ReadyAt[Id])
                ||ReadyAt[Id]<0.0||Materials()<0||Harvested[MaterialType(Id)]>=MaxMaterialPerType)return -1.0;
            if(Now>=ReadyAt[Id])return Ready(Id,Now)?0.0:-1.0;
            return ReadyAt[Id]-Now;
        }
        // Global node ledger forecast; this does not imply proximity or
        // access to a particular region.
        FMaterialRenewal MaterialRenewal(int Type,double Now,int Province=-2) const {
            FMaterialRenewal P{};
            if(Type<0||Type>=4||Province<-2||Province>=9||!std::isfinite(Now)||Now<0.0||Materials()<0
                ||Harvested[Type]>=MaxMaterialPerType)return P;
            for(int Id=0;Id<NodeCount;++Id){
                if(MaterialType(Id)!=Type||(Province!=-2&&ResourceProvince(Id)!=Province)||!std::isfinite(ReadyAt[Id])||ReadyAt[Id]<0.0)continue;
                if(Ready(Id,Now)){++P.ReadyNodes;P.NextSeconds=0.0;}
                else if(ReadyAt[Id]>Now){
                    const double Delay=ReadyAt[Id]-Now;
                    if(P.NextSeconds<0.0||Delay<P.NextSeconds)P.NextSeconds=Delay;
                }
            }
            const int Capacity=MaxMaterialPerType-Harvested[Type];
            if(P.ReadyNodes>Capacity)P.ReadyNodes=Capacity;
            return P;
        }
        bool ValidTrophies() const {
            if(Catches()<0||(LegendarySeen&~7u)!=0u)return false;
            int Total=0;
            for(int I=0;I<3;++I){
                if(TrophySpecies[I]<0||TrophySpecies[I]>Fish[I]||(HasLegendary(I)&&TrophySpecies[I]==0))return false;
                Total+=TrophySpecies[I];
            }
            return TrophyCatches==Total;
        }
        bool CanCatch() const { const int N=Catches(); return N>=0&&N<MaxSessionCatches&&ValidTrophies(); }
        bool Catch(int Event,int Roll,int Preferred=-1,bool Trophy=false,int Legendary=-1) {
            if(Event<0||Event>2||Roll<0||Roll>99||Preferred<-1||Preferred>2||Legendary<-1||Legendary>2||!CanCatch()) return false;
            const bool Unique=Legendary>=0&&!HasLegendary(Legendary);
            const int SpeciesId=Unique?Legendary:Preferred>=0&&Roll<75?Preferred:((Roll<50?0:Roll<80?1:2)+Event)%3;
            ++Fish[SpeciesId];
            LastSpecies=SpeciesId;
            LastLegendary=Unique;
            if(Unique) LegendarySeen|=1u<<Legendary;
            LastTrophy=Trophy||Unique;
            if(LastTrophy) { ++TrophyCatches; ++TrophySpecies[SpeciesId]; }
            return true;
        }
        int Material(int Type) const {
            if(Type<0||Type>=4) return 0;
            return Harvested[Type];
        }
        int Materials() const {
            int N=0; for(int I=0;I<4;++I){const int Stock=Material(I);if(Stock<0||Stock>MaxMaterialPerType)return -1;N+=Stock;} return N;
        }
        int Catches() const {
            int N=0; for(int I=0;I<3;++I){if(Fish[I]<0||Fish[I]>MaxSessionCatches-N)return -1;N+=Fish[I];}return N;
        }
        int Species(int Id) const { return Id>=0&&Id<3?Fish[Id]:0; }
        int Trophies(int Id) const { return Id>=0&&Id<3?TrophySpecies[Id]:0; }
        bool HasLegendary(int Id) const { return Id>=0&&Id<3&&(LegendarySeen&(1u<<Id))!=0; }
        int Legendaries() const { return int(HasLegendary(0))+int(HasLegendary(1))+int(HasLegendary(2)); }
        int DiscoveredSpecies() const { return int(Fish[0]>0)+int(Fish[1]>0)+int(Fish[2]>0); }
    };
}
