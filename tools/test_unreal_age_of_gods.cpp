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
   assert(Effects(r).CourtHostile==(c==Choice::Defy));
   assert(CanClaimRelic(r,false,true));
   assert(!CanClaimRelic(r,true,true));
   assert(!CanClaimRelic(r,false,false));
  }
 }
 assert(!Valid(static_cast<God>(255)));
 Record bad{Phase::Resolved,Choice::None,Outcome::Pact};
 assert(!Valid(bad)&&!CanClaimRelic(bad,false,true));
 for(int m=-1;m<=13;++m)for(int r=-1;r<=13;++r){
  auto t=Adapt(m,r);
  if(m<0||r<0||m>12||r>12||m+r<6||m+r>12) assert(t==Tactic::Neutral);
  else assert(t==(m>=r+4?Tactic::AntiMelee:r>=m+4?Tactic::AntiRanged:Tactic::Neutral));
 }
}
