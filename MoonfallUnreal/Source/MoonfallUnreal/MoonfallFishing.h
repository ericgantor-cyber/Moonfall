#pragma once
#include <cmath>
namespace MoonfallFishing
{
    constexpr int Rank(int Catches) { return Catches<0?1:Catches>=27?10:1+Catches/3; }
    constexpr int RodTier(int Catches) { return 1+(Rank(Catches)-1)/3; }
    constexpr float CastReach(int Catches) { return 850.f+100.f*(RodTier(Catches)-1); }
    inline bool InCastRange(double DistanceSquared,float Reach)
    {
        return std::isfinite(DistanceSquared)&&std::isfinite(Reach)&&Reach>=100.f
            && DistanceSquared>=100.0*100.0&&DistanceSquared<=double(Reach)*Reach;
    }
    inline bool OnCastSurface(double X,double Y,double Z,double MinX,double MinY,double MaxX,double MaxY,double SurfaceZ)
    {
        return std::isfinite(X)&&std::isfinite(Y)&&std::isfinite(Z)
            &&std::isfinite(MinX)&&std::isfinite(MinY)&&std::isfinite(MaxX)&&std::isfinite(MaxY)&&std::isfinite(SurfaceZ)
            &&X>=MinX+30.0&&X<=MaxX-30.0&&Y>=MinY+30.0&&Y<=MaxY-30.0
            &&std::abs(Z-(SurfaceZ+2.0))<=1.0;
    }
    constexpr double BiteSeconds(int Catches) { return 10.0+(Rank(Catches)-1)*0.5; }
    constexpr double CastWait(double Roll,int Catches) {
        const double Bounded=Roll>=0.0&&Roll<=1.0?Roll:0.5;
        return 2.0+Bounded*(5.0-(Rank(Catches)-1)*0.3-(RodTier(Catches)-1)*0.2);
    }
    constexpr int SchoolCount=8;
    constexpr int SchoolSpecies(int Id) { return Id>=0&&Id<SchoolCount?Id%3:-1; }
    constexpr int SchoolCapacity=4;
    constexpr double SchoolRecovery=90.0;
    struct FSchoolStock {
        int Used[SchoolCount]={};
        double RecoverAt[SchoolCount]={};
        int Remaining(int Id,double Now) const {
            if(SchoolSpecies(Id)<0||!std::isfinite(Now)||Now<0||
                Used[Id]<0||Used[Id]>SchoolCapacity||!std::isfinite(RecoverAt[Id])||RecoverAt[Id]<0.0)return 0;
            // A successful catch arms renewal even for partially fished schools.
            // Legacy partial records with no deadline retain their current stock.
            return (RecoverAt[Id]>0.0&&Now>=RecoverAt[Id])||Used[Id]==0?SchoolCapacity:
                Used[Id]==SchoolCapacity&&RecoverAt[Id]==0.0?SchoolCapacity:SchoolCapacity-Used[Id];
        }
        bool Available(int Id,double Now) const { return Remaining(Id,Now)>0; }
        bool Take(int Id,double Now,double Recovery=SchoolRecovery) {
            if(!Available(Id,Now)||!std::isfinite(Recovery)||Recovery<75.0||Recovery>SchoolRecovery
                ||!std::isfinite(Now+Recovery)||Now+Recovery<=Now) return false;
            Used[Id]=SchoolCapacity-Remaining(Id,Now)+1;
            RecoverAt[Id]=Now+Recovery;
            return true;
        }
    };
    // Outstanding units are the depleted portion, not an entire extra school.
    inline int PendingSchoolRenewal(const FSchoolStock& S,int I,double Now){
        return I>=0&&I<SchoolCount&&std::isfinite(Now)&&Now>=0.0&&S.Used[I]>0&&S.Used[I]<=SchoolCapacity&&
            std::isfinite(S.RecoverAt[I])&&S.RecoverAt[I]>Now?S.Used[I]:0;
    }
    struct FSchoolRenewalEntry {double Delay=0.0;int Units=0;};
    template<int N> inline void InsertSchoolRenewal(FSchoolRenewalEntry (&Entries)[N],int& Count,double Delay,int Units){
        if(Count<0||Count>=N||Units<=0||Units>SchoolCapacity||!std::isfinite(Delay)||Delay<=0.0)return;
        int Pos=Count++;
        while(Pos>0&&Entries[Pos-1].Delay>Delay){Entries[Pos]=Entries[Pos-1];--Pos;}
        Entries[Pos]={Delay,Units};
    }
    struct FSchoolSupply {
        int Ready=0;
        double NextSeconds=-1.0;
    };
    inline FSchoolSupply SchoolSupply(const FSchoolStock& S,double Now){
        FSchoolSupply P{};
        if(!std::isfinite(Now)||Now<0.0)return P;
        for(int I=0;I<SchoolCount;++I){
            if(S.Used[I]<0||S.Used[I]>SchoolCapacity||!std::isfinite(S.RecoverAt[I])||S.RecoverAt[I]<0.0)continue;
            P.Ready+=S.Remaining(I,Now);
            if(PendingSchoolRenewal(S,I,Now)>0){
                const double Delay=S.RecoverAt[I]-Now;
                if(P.NextSeconds<0.0||Delay<P.NextSeconds)P.NextSeconds=Delay;
            }
        }
        return P;
    }
    // Forecast one replenishment per depleted school, without assuming
    // successful catches or repeated harvests of the same school.
    inline double SchoolSupplyDeadline(const FSchoolStock& S,double Now,int Missing){
        if(Missing<=0||!std::isfinite(Now)||Now<0.0)return -1.0;
        const auto P=SchoolSupply(S,Now);
        if(P.Ready>=Missing)return 0.0;
        FSchoolRenewalEntry Entries[SchoolCount]{};
        int Count=0;
        for(int I=0;I<SchoolCount;++I){
            const int Units=PendingSchoolRenewal(S,I,Now);
            if(Units>0)InsertSchoolRenewal(Entries,Count,S.RecoverAt[I]-Now,Units);
        }
        int Needed=Missing-P.Ready;
        for(int I=0;I<Count;++I){Needed-=Entries[I].Units;if(Needed<=0)return Entries[I].Delay;}
        return -1.0;
    }
    struct FFishingSupplyAdvice {
        int Province=-2,Ready=0;
        double NextSeconds=-1.0,CompleteSeconds=-1.0;
    };
    // Each bank describes school stock, not guaranteed landed fish.
    inline FFishingSupplyAdvice RecommendFishingSupply(const FSchoolStock (&Banks)[10],
        double Now,unsigned Visited,int Missing,int Preferred=-2){
        FFishingSupplyAdvice Best{};
        if(Missing<=0||!std::isfinite(Now)||Now<0.0)return Best;
        for(int Slot=0;Slot<10;++Slot){
            const int Province=Slot-1;
            if(Slot>0&&!(Visited&(1u<<Province)))continue;
            const auto P=SchoolSupply(Banks[Slot],Now);
            if(P.Ready<=0&&P.NextSeconds<0.0)continue;
            const int Coverage=P.Ready<Missing?P.Ready:Missing;
            const int BestCoverage=Best.Ready<Missing?Best.Ready:Missing;
            const bool Here=Province==Preferred,There=Best.Province==Preferred;
            const bool Better=Best.Province==-2||Coverage>BestCoverage||
                (Coverage==BestCoverage&&(Coverage>0?
                    (Here!=There?Here:P.Ready>Best.Ready):
                    (P.NextSeconds<Best.NextSeconds||(P.NextSeconds==Best.NextSeconds&&Here&&!There))));
            const double Deadline=SchoolSupplyDeadline(Banks[Slot],Now,Missing);
            const bool SameCoverage=Best.Province!=-2&&Coverage==BestCoverage&&Coverage<Missing;
            const bool EarlierComplete=Deadline>=0.0&&(Best.CompleteSeconds<0.0||Deadline<Best.CompleteSeconds);
            const bool LaterComplete=Best.CompleteSeconds>=0.0&&(Deadline<0.0||Deadline>Best.CompleteSeconds);
            if(SameCoverage?(EarlierComplete||(!LaterComplete&&Better)):Better)
                Best={Province,P.Ready,P.NextSeconds,Deadline};
        }
        return Best;
    }
    struct FFishingItinerary {
        int Provinces[10]{},Units[10]{};
        int Count=0,Ready=0,Missing=0,ExtraStops=0;
    };
    // Maximize immediate coverage, then minimize additional travel stops.
    // Banks already on the material route have zero additional stop cost.
    inline FFishingItinerary PlanFishingItinerary(const FSchoolStock (&Banks)[10],
        double Now,unsigned Visited,int Missing,int Preferred=-2,unsigned RouteMask=0u){
        FFishingItinerary P{};
        if(Missing<=0||!std::isfinite(Now)||Now<0.0)return P;
        P.Missing=Missing;
        int Stock[10]{};
        unsigned Eligible=0;
        int Total=0,OnRouteTotal=0;
        for(int Slot=0;Slot<10;++Slot){
            if(Slot>0&&!(Visited&(1u<<(Slot-1))))continue;
            Stock[Slot]=SchoolSupply(Banks[Slot],Now).Ready;
            if(Stock[Slot]>0){
                const unsigned Bit=1u<<Slot;
                Eligible|=Bit;Total+=Stock[Slot];
                if(RouteMask&Bit)OnRouteTotal+=Stock[Slot];
            }
        }
        const int Target=Total<Missing?Total:Missing;
        const unsigned PreferredBit=Preferred>=-1&&Preferred<9?1u<<(Preferred+1):0u;
        unsigned Selected=0;
        // Every positive-stock bank is necessary if all known stock is needed.
        if(Total<=Missing)Selected=Eligible;
        // If the existing material route covers the demand, no off-route
        // combination can improve the optimum of zero additional stops.
        if(OnRouteTotal>=Target&&Target>0)Eligible&=RouteMask;
        int BestUnits=0,BestExtra=11,BestStops=11;
        // A single sufficient on-route bank is globally optimal. The same
        // holds for a single bank when there are no eligible shared stops.
        if(!Selected&&Target>0){
            for(int Slot=0;Slot<10;++Slot){
                const unsigned Bit=1u<<Slot;
                if(!(Eligible&Bit)||Stock[Slot]<Target)continue;
                if(OnRouteTotal>0&&!(RouteMask&Bit))continue;
                if(!Selected||Bit==PreferredBit)Selected=Bit;
            }
        }
        if(!Selected)for(unsigned Mask=Eligible;Mask;Mask=(Mask-1u)&Eligible){
            int Units=0,Extra=0,Stops=0;
            for(int Slot=0;Slot<10;++Slot)if(Mask&(1u<<Slot)){
                Units+=Stock[Slot];++Stops;
                if(!(RouteMask&(1u<<Slot)))++Extra;
            }
            if(Units<Target)continue;
            Units=Target;
            const bool Here=(Mask&PreferredBit)!=0,There=(Selected&PreferredBit)!=0;
            if(Units>BestUnits||(Units==BestUnits&&(Extra<BestExtra||(Extra==BestExtra&&
                (Stops<BestStops||(Stops==BestStops&&(Here!=There?Here:Mask<Selected))))))){
                Selected=Mask;BestUnits=Units;BestExtra=Extra;BestStops=Stops;
            }
        }
        while(Selected&&P.Ready<Missing){
            int Best=-1,Contribution=0;
            for(int Slot=0;Slot<10;++Slot)if(Selected&(1u<<Slot)){
                const int Units=Stock[Slot]<Missing-P.Ready?Stock[Slot]:Missing-P.Ready;
                const bool OnRoute=(RouteMask&(1u<<Slot))!=0;
                const bool BestOnRoute=Best>=0&&(RouteMask&(1u<<Best))!=0;
                if(Best<0|| (OnRoute!=BestOnRoute?OnRoute:
                    Units>Contribution||(Units==Contribution&&Slot-1==Preferred))){
                    Best=Slot;Contribution=Units;
                }
            }
            if(Best<0||Contribution<=0)break;
            P.Provinces[P.Count]=Best-1;P.Units[P.Count++]=Contribution;
            P.Ready+=Contribution;
            if(!(RouteMask&(1u<<Best)))++P.ExtraStops;
            Selected&=~(1u<<Best);
        }
        return P;
    }
    struct FFishingRenewal {
        int Ready=0,Future=0,Missing=0;
        double NextSeconds=-1.0,CompleteSeconds=-1.0;
    };
    // Aggregate each known school's current stock and its next existing
    // recovery only. No assumed repeat harvests or guaranteed catches.
    inline FFishingRenewal ForecastFishingRenewal(const FSchoolStock (&Banks)[10],
        double Now,unsigned Visited,int Missing){
        FFishingRenewal P{};
        if(Missing<=0||!std::isfinite(Now)||Now<0.0)return P;
        P.Missing=Missing;
        FSchoolRenewalEntry Entries[10*SchoolCount]{};
        int Count=0;
        for(int Slot=0;Slot<10;++Slot){
            if(Slot>0&&!(Visited&(1u<<(Slot-1))))continue;
            const auto& S=Banks[Slot];
            P.Ready+=SchoolSupply(S,Now).Ready;
            for(int I=0;I<SchoolCount;++I){
                const int Units=PendingSchoolRenewal(S,I,Now);
                if(Units>0)InsertSchoolRenewal(Entries,Count,S.RecoverAt[I]-Now,Units);
            }
        }
        if(P.Ready>=Missing){P.Ready=Missing;P.CompleteSeconds=0.0;return P;}
        const int Left=Missing-P.Ready;
        int Total=0;
        if(Count>0)P.NextSeconds=Entries[0].Delay;
        for(int I=0;I<Count;++I){
            Total+=Entries[I].Units;
            if(Total>=Left){P.CompleteSeconds=Entries[I].Delay;break;}
        }
        P.Future=Total<Left?Total:Left;
        return P;
    }
    // Trophy quality is a catch record, not a separate crafting item.
    constexpr int TrophyChance(int Catches,bool School,int Event,bool Bait=false) {
        return 2+(Rank(Catches)-1)/2+(School?4:0)+(Event==1?3:0)+(Bait?5:0);
    }
    // Legendary specimens share ordinary species stock; their unique records
    // are independent from consumable fish and never grant campaign items.
    constexpr int LegendaryCount=3;
    // Grandmaster anglers improve rare specimen odds but still require
    // the matching school and ocean activity. No guaranteed catches.
    constexpr int LegendaryChance(int Catches,bool Bait=false){
        return Rank(Catches)<7?0:Rank(Catches)>=10?(Bait?8:5):(Bait?5:3);
    }
    constexpr int LegendarySpecies(int Catches,int SchoolId,int Event,int Roll,bool Bait=false) {
        return SchoolSpecies(SchoolId)<0||Event<0||Event>=LegendaryCount||
               Roll<0||Roll>=LegendaryChance(Catches,Bait)||SchoolSpecies(SchoolId)!=Event ? -1 : Event;
    }
    static_assert(LegendaryChance(17,true)==0&&LegendaryChance(18,true)==5&&LegendaryChance(27,true)==8);
    struct FSchoolPosition { double X=0,Y=0; };
    inline FSchoolPosition SchoolPosition(int Id,double Now,double Width,double Length) {
        if(SchoolSpecies(Id)<0||!std::isfinite(Now)||Now<0||!std::isfinite(Width)||!std::isfinite(Length)||Width<600||Length<600) return {};
        const double Phase=std::fmod(Now,120.0)*0.0523598775598+Id*0.785398163397;
        const double Along=(Id%2?0.75:0.25)+0.08*std::sin(Phase);
        const double Inset=200+60*std::cos(Phase);
        switch(Id/2) {
        case 0:return {Inset,Length*Along};
        case 1:return {Width-Inset,Length*Along};
        case 2:return {Width*Along,Inset};
        default:return {Width*Along,Length-Inset};
        }
    }
    constexpr double SchoolWait(double Wait) { return Wait>3.5?3.5:Wait; }
    enum class EStage { Idle, Waiting, Bite, Reeling };
    enum class EEndNotice { None, Interrupted, Escaped };
    inline EEndNotice EndNotice(EStage Previous,EStage Current,bool Eligible,double Now)
    {
        if(Previous==EStage::Idle||Current!=EStage::Idle) return EEndNotice::None;
        if(!Eligible||!std::isfinite(Now)||Now<0.0) return EEndNotice::Interrupted;
        if(Previous==EStage::Bite) return EEndNotice::Escaped;
        return Previous==EStage::Waiting?EEndNotice::Interrupted:EEndNotice::None;
    }
    inline double ReelProgress(double Now,double Started,double Deadline) {
        if(!std::isfinite(Now)||!std::isfinite(Started)||!std::isfinite(Deadline)||Deadline<=Started) return 0.0;
        if(Now<=Started) return 0.0;
        if(Now>=Deadline) return 1.0;
        return (Now-Started)/(Deadline-Started);
    }
    inline double RippleRadius(double Age,bool Bite,bool ReduceMotion) {
        if(ReduceMotion||!std::isfinite(Age)||Age<0.0) return Bite?18.0:10.0;
        return (Bite?12.0:6.0)+12.0*std::fmod(Age,1.0);
    }
    struct FSession {
        EStage Stage=EStage::Idle;
        double Deadline=0.0;
        double HookWindow=10.0;
        double StageStarted=0.0;
        bool ValidActiveTiming() const {
            if(!std::isfinite(StageStarted)||StageStarted<0.0
                ||!std::isfinite(Deadline)||Deadline<=StageStarted
                ||!std::isfinite(HookWindow)||HookWindow<BiteSeconds(0)||HookWindow>BiteSeconds(27))return false;
            const double Duration=Deadline-StageStarted;
            constexpr double Tolerance=0.001;
            switch(Stage){
                case EStage::Waiting:return Duration>=2.0-Tolerance&&Duration<=7.0+Tolerance;
                case EStage::Bite:return std::abs(Duration-HookWindow)<=Tolerance;
                case EStage::Reeling:return std::abs(Duration-1.5)<=Tolerance;
                default:return false;
            }
        }
        void Cancel() { Stage=EStage::Idle; Deadline=0.0; HookWindow=10.0; StageStarted=0.0; }
        bool Start(double Now,double Wait,int Catches=0) {
            if(Stage!=EStage::Idle||!std::isfinite(Now)||Now<0.0||!std::isfinite(Wait)||Wait<2.0||Wait>7.0) return false;
            if(!std::isfinite(Now+Wait)||Now+Wait<=Now) return false;
            HookWindow=BiteSeconds(Catches); Stage=EStage::Waiting; StageStarted=Now; Deadline=Now+Wait;
            if(!ValidActiveTiming()){Cancel();return false;}return true;
        }
        bool Hook(double Now) {
            if(!ValidActiveTiming()||!std::isfinite(Now)||Now<StageStarted) return false;
            // Input can arrive just before the tick that announces the bite.
            // Promote only a due waiting cast, never an early click.
            if(Stage==EStage::Waiting && std::isfinite(Now) && Now>=Deadline)
                Advance(Now,true);
            if(Stage==EStage::Bite&&Now>=Deadline){Cancel();return false;}
            if(Stage!=EStage::Bite||!std::isfinite(Now)||Now<StageStarted||Now+1.5<=Now||!std::isfinite(Now+1.5)) return false;
            Stage=EStage::Reeling; StageStarted=Now; Deadline=Now+1.5;
            if(!ValidActiveTiming()){Cancel();return false;}return true;
        }
        bool Advance(double Now,bool Eligible) {
            if(!Eligible||!std::isfinite(Now)||Now<0.0) { Cancel(); return false; }
            if(Stage==EStage::Idle) return false;
            if(!ValidActiveTiming()||Now<StageStarted) { Cancel(); return false; }
            if(Now<Deadline) return false;
            if(Stage==EStage::Waiting) {
                // Normal frame delays retain the full accessible hook window.
                // A cast already overdue by an entire hook window is stale.
                if(Now-Deadline>=HookWindow||!std::isfinite(Now+HookWindow)||Now+HookWindow<=Now) { Cancel(); return false; }
                Stage=EStage::Bite; StageStarted=Now; Deadline=Now+HookWindow;
                if(!ValidActiveTiming())Cancel();
                return false;
            }
            const bool Caught=Stage==EStage::Reeling;
            Cancel();
            return Caught;
        }
    };
}
