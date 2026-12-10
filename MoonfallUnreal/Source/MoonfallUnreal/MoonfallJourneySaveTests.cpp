#include "MoonfallJourneySavePolicy.h"
namespace {
constexpr bool VerifyJourneySave(){
 using namespace MoonfallJourney;
 FProgress P{},Restored{};
 for(unsigned I=1;I<=3;++I)if(!Record(P,ETrack::Exploration,I))return false;
 FProgress Claimed{};
 if(!PrepareClaim(P,0,Claimed))return false;
 MoonfallJourneySave::FWords Words{};
 if(!MoonfallJourneySave::Encode(Claimed,Words))return false;
 if(!MoonfallJourneySave::Decode(1,Words.data(),40,Restored))return false;
 if(Restored.Claimed!=1||Restored.Counts[1]!=3||Record(Restored,ETrack::Exploration,1))return false;
 if(MoonfallJourneySave::Decode(2,Words.data(),40,Restored))return false;
 if(MoonfallJourneySave::Decode(1,Words.data(),39,Restored))return false;
 Words[17]=1;
 if(MoonfallJourneySave::Decode(1,Words.data(),40,Restored)||Restored.Claimed!=1)return false;
 return MoonfallJourneySave::Decode(0,nullptr,0,Restored)&&Restored.Claimed==0&&Restored.Counts[1]==0;
}
constexpr bool VerifyLifetimeReconciliation(){
 using namespace MoonfallJourney;
 FProgress P{};
 if(!MoonfallJourneySave::ReconcileLifetime(P,0x3fffffffu,0x3fffffffu,1000000000))return false;
 if(P.Counts[0]!=12||P.Counts[1]!=12||P.Counts[2]!=12||Available(P)!=7)return false;
 FProgress Claimed{};
 if(!PrepareClaim(P,1,Claimed))return false;
 if(!MoonfallJourneySave::ReconcileLifetime(Claimed,0x3fffffffu,0x3fffffffu,1000000000))return false;
 if(Claimed.Claimed!=2||Available(Claimed)!=5||Claimed.Counts[2]!=12)return false;
 FProgress Partial{};
 if(!Record(Partial,ETrack::Exploration,5)||!Record(Partial,ETrack::Crafting,2))return false;
 if(!MoonfallJourneySave::ReconcileLifetime(Partial,0x15u,0x11u,3))return false;
 if(Partial.Counts[0]!=2||Partial.Counts[1]!=3||Partial.Counts[2]!=3||
    Partial.CompletionIds[1][0]!=5||Partial.CompletionIds[2][0]!=2)return false;
 if(!MoonfallJourneySave::ReconcileLifetime(Partial,0x15u,0x11u,3)||
    Partial.Counts[1]!=3||Partial.Counts[2]!=3)return false;
 if(MoonfallJourneySave::ReconcileLifetime(Partial,1u<<30,0,0)||
    MoonfallJourneySave::ReconcileLifetime(Partial,1,2,0)||
    MoonfallJourneySave::ReconcileLifetime(Partial,1,0,-1))return false;
 MoonfallJourneySave::FWords Words{};
 FProgress Restored{};
 return MoonfallJourneySave::Encode(Partial,Words)&&
    MoonfallJourneySave::Decode(1,Words.data(),40,Restored)&&
    MoonfallJourneySave::ReconcileLifetime(Restored,0x15u,0x11u,3)&&
    Restored.Counts[0]==2&&Restored.Counts[1]==3&&Restored.Counts[2]==3;
}
constexpr bool VerifyShrineReconciliation(){
 using namespace MoonfallJourney;
 FProgress P{};
 if(!MoonfallJourneySave::ReconcileLifetime(P,3,0,0)||
    !MoonfallJourneySave::ReconcileShrines(P,1)||P.Counts[1]!=3||
    P.CompletionIds[1][2]!=31||Available(P)!=1)return false;
 FProgress Claimed{};
 if(!PrepareClaim(P,0,Claimed))return false;
 if(!MoonfallJourneySave::ReconcileShrines(Claimed,1)||Claimed.Counts[1]!=3||
    Available(Claimed)!=0)return false;
 if(MoonfallJourneySave::ReconcileShrines(Claimed,-1)||
    MoonfallJourneySave::ReconcileShrines(Claimed,65)||Claimed.Counts[1]!=3)return false;
 if(!MoonfallJourneySave::ReconcileShrines(Claimed,64)||
    Claimed.Counts[1]!=12||Claimed.Claimed!=1||Available(Claimed)!=6)return false;
 MoonfallJourneySave::FWords Words{};
 FProgress Restored{};
 return MoonfallJourneySave::Encode(Claimed,Words)&&
    MoonfallJourneySave::Decode(1,Words.data(),40,Restored)&&
    MoonfallJourneySave::ReconcileShrines(Restored,64)&&
    Restored.Counts[1]==12&&Restored.Claimed==1;
}
static_assert(VerifyShrineReconciliation(),"Shrines must be distinct from dungeon IDs and never reset claimed milestones");
static_assert(VerifyLifetimeReconciliation(),"Lifetime reconciliation must be bounded, idempotent and preserve claims");
static_assert(VerifyJourneySave(),"Journey saves must round-trip and reject corrupt records");
}
