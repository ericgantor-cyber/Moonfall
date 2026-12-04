#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAgeOfGods.h"
#include <cassert>
using namespace MoonfallAgeOfGods;
int main(){
 for(unsigned g=0;g<Quests.size();++g){
  assert(Valid(static_cast<God>(g)));
  for(auto c:{Choice::Support,Choice::Defy,Choice::Mediate}){
   Record r; Evidence ok{true,true,true,true};
   assert(!Advance(r,Event::Resolve,ok));
   assert(!Advance(r,Event::Discover,{}));
   assert(Advance(r,Event::Discover,ok));
   assert(!Advance(r,Event::Discover,ok));
   assert(Advance(r,Event::Evidence,ok));
   assert(!Advance(r,Event::Witness,{true,false,false,false}));
   assert(Advance(r,Event::Witness,ok));
   assert(!Advance(r,Event::Decide,ok,Choice::None));
   assert(Advance(r,Event::Decide,ok,c));
   assert(!Advance(r,Event::Decide,ok,c));
   assert(!CanClaimRelic(r,false,true));
   assert(!Advance(r,Event::Resolve,{true,c!=Choice::Defy,c==Choice::Defy,true}));
   assert(Advance(r,Event::Resolve,ok));
   assert(!Advance(r,Event::Resolve,ok));
   assert(Valid(r)&&r.Result==ResultFor(c));
   Record decoded;
   assert(Decode(Encode(r),decoded)&&decoded.Stage==r.Stage&&decoded.Decision==r.Decision&&decoded.Result==r.Result);
   assert(Response(r).PatrolPressure==(c==Choice::Defy?2:c==Choice::Mediate?-1:1));

   assert(Effects(r).CourtHostile==(c==Choice::Defy));
   assert(CanClaimRelic(r,false,true));
   assert(!CanClaimRelic(r,true,true));
   assert(!CanClaimRelic(r,false,false));
  }
 }

 int valid=0;
 for(int code=-256;code<=256;++code){
  Record r;
  if(Decode(code,r)){++valid;assert(Encode(r)==code);}
 }
 assert(valid==10);
 std::array<Record,4> war{};
 assert(Summarize(war).State==WarState::Unsettled);
 war[0]={Phase::Investigation,Choice::None,Outcome::None};
 assert(Summarize(war).State==WarState::Mobilizing);
 assert(Objective(war[0],God::Z)==Quests[0].Objectives[1]);
 war[0]={Phase::Resolved,Choice::Mediate,Outcome::Accord};
 war[1]=war[0];
 assert(Summarize(war).State==WarState::Truce);
 war[2]={Phase::Resolved,Choice::Defy,Outcome::Overthrow};
 assert(Summarize(war).State==WarState::Contested);
 war[0]={Phase::Resolved,Choice::Support,Outcome::Pact};
 war[1]=war[0];war[2]={};
 assert(Summarize(war).State==WarState::Covenant);
 assert(!Valid(static_cast<God>(255)));
 Record bad{Phase::Resolved,Choice::None,Outcome::Pact};
 assert(!Valid(bad)&&!CanClaimRelic(bad,false,true));
 for(int m=-1;m<=13;++m)for(int r=-1;r<=13;++r){
  auto t=Adapt(m,r);
  if(m<0||r<0||m>12||r>12||m+r<6||m+r>12) assert(t==Tactic::Neutral);
  else assert(t==(m>=r+4?Tactic::AntiMelee:r>=m+4?Tactic::AntiRanged:Tactic::Neutral));
 }
}
