#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSpellBook.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSkillMastery.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallCharacterPresentation.h"
#include <cassert>
#include <limits>
#ifdef NDEBUG
#error Tests require assertions
#endif
namespace M=MoonfallSkillMastery;
int main(){
 namespace C=MoonfallCharacterPresentation;
 for(int W=280;W<=3840;W+=8)for(int H=280;H<=2160;H+=16)
  for(int Flags=0;Flags<4;++Flags){
   const auto L=C::Resolve(float(W),float(H),(Flags&1)!=0,(Flags&2)!=0);
   if(L.MainWidth==0){assert(W<304||H<304);continue;}
   assert(L.Left>=12.f&&L.Left+L.MainWidth<=W-12.f+.001f);
   if(L.MasteryWidth>0){
    assert(L.MasteryX>=12.f&&L.MasteryX+L.MasteryWidth<=L.Left-12.f+.001f);
    assert(L.MasteryHeight<=L.MainHeight);
   }
   if(L.PortraitWidth>0){
    assert(L.PortraitX>=0.f&&L.PortraitHeight<=L.MainHeight);
    assert(L.PortraitX+L.PortraitWidth<=(L.MasteryWidth>0?L.MasteryX:L.Left)-12.f+.001f);
   }
  }
 const auto ViewLayout=C::Resolve(1920,1080,true,true);
 for(int I=0;I<5;++I){
  const auto B=C::ViewButton(ViewLayout,I);
  assert(C::HitView(ViewLayout,B.X+B.W/2,B.Y+B.H/2)==static_cast<C::ViewAction>(I+1));
 }
 assert(C::HitView(ViewLayout,0,0)==C::ViewAction::None);
 C::View V{};
 for(int I=0;I<100;++I)V=C::Apply(V,C::ViewAction::ZoomIn);
 assert(V.Zoom==2&&C::DistanceScale(V)>0.0);
 for(int I=0;I<100;++I)V=C::Apply(V,C::ViewAction::RotateLeft);
 assert(V.Angle>=-6&&V.Angle<=5);
 V=C::Apply(V,C::ViewAction::Reset);assert(V.Angle==0&&V.Zoom==0);
 assert(C::Resolve(1920,1080,true,true).PortraitWidth>0);
 assert(C::Resolve(1366,768,true,true).MasteryWidth>0);
 assert(C::Resolve(800,600,true,true).PortraitWidth==0);
 assert(C::Resolve(std::numeric_limits<float>::quiet_NaN(),600,true,true).MainWidth==0);
 M::State S{},Out{};
 assert(M::Valid(S)&&M::RankFor(S,M::Skill::Agility)==0);
 assert(M::Rank(-1)==-1&&M::Rank(M::MaxXP+1)==-1);
 static_assert(M::MaxRank==10);
 // Elemental synthesis uses only existing earned ranks and unique victories.
 for(int School=0;School<6;++School){
  const int Partner=M::SynthesisPartner(School);
  assert(Partner!=School&&M::SynthesisPartner(Partner)==School);
  for(int A=0;A<=10;++A)for(int B=0;B<=10;++B)for(int Bosses=0;Bosses<=30;++Bosses){
   const int Expected=A>=10&&B>=10&&Bosses>=15?3:A>=6&&B>=6&&Bosses>=5?2:A>=3&&B>=3&&Bosses>=1?1:0;
   const auto Fusion=M::Synthesis(School,A,B,Bosses);
   assert(Fusion.Tier==Expected&&Fusion.BonusBps==Expected*100);
   assert(M::Synthesis(Partner,B,A,Bosses).Tier==Expected);
   assert(M::ElementSynthesisBonusBps(School,A,B,Bosses)==A*50+Expected*100);
  }
 }
 assert(M::Synthesis(-1,10,10,30).BonusBps==0);
 assert(M::Synthesis(0,10,11,30).BonusBps==0);
 assert(M::Synthesis(0,10,10,31).BonusBps==0);
 assert(M::ElementSynthesisBonusBps(0,10,10,30)==800);
 assert(M::ElementSynthesisBonusBps(0,10,-1,30)==500);
 assert(M::ElementSynthesisBonusBps(0,11,10,30)==0);
 // Boss echoes use unique regional completions; invalid indices grant no bonus.
 int EchoRegions=0;
 for(int School=0;School<6;++School){
  const int Region=M::EchoRegion(School);
  assert(Region>=0&&Region<6&&!(EchoRegions&(1<<Region)));
  EchoRegions|=1<<Region;
  for(int Victories=0;Victories<=5;++Victories){
   const auto Echo=M::BossEcho(School,Victories);
   const int Expected=Victories==5?3:Victories>=3?2:Victories>=1?1:0;
   assert(Echo.Tier==Expected&&Echo.BonusBps==Expected*50);
   assert(Echo.NextVictories==(Expected==3?0:Expected==2?5:Expected==1?3:1));
   for(int Rank=0;Rank<=10;++Rank)for(int Fusion=0;Fusion<=300;Fusion+=100){
    const int Bonus=M::CombinedElementBonusBps(Rank,Fusion,Echo.BonusBps);
    assert(Bonus==Rank*50+Fusion+Expected*50&&Bonus<=950);
   }
  }
 }
 assert(EchoRegions==63);
 assert(M::BossEcho(-1,5).BonusBps==0&&M::BossEcho(6,5).BonusBps==0);
 assert(M::BossEcho(0,-1).BonusBps==0&&M::BossEcho(0,6).BonusBps==0);
 assert(M::CombinedElementBonusBps(10,300,150)==950);
 assert(M::CombinedElementBonusBps(11,300,150)==0);
 assert(M::CombinedElementBonusBps(10,301,150)==0);
 assert(M::CombinedElementBonusBps(10,300,151)==0);
 // Signature effects unlock only at mastery rank five and five distinct bosses.
 for(int School=-1;School<=6;++School)for(int Rank=-1;Rank<=11;++Rank)for(int Bosses=-1;Bosses<=6;++Bosses){
  const auto E=M::EvolvedEcho(School,Rank,Bosses);
  const bool Active=School>=0&&School<6&&Rank>=5&&Rank<=10&&Bosses==5;
  assert(E.Periodic==(Active&&(School==0||School==5)?1.10f:1.f));
  assert(E.ExtraSlow==(Active&&School==1?0.05f:0.f));
  assert(E.Healing==(Active&&School==3?1.05f:1.f));
  assert(E.Splash==(Active&&School==4?1.10f:1.f));
  assert(E.PenetrationBps==(Active&&School==2?200:0));
 }
 assert(M::EchoPenetration(-1500,200)==-1500);
 assert(M::EchoPenetration(125,200)==0);
 assert(M::EchoPenetration(3000,200)==2800);
 assert(M::EchoPenetration(3000,201)==3000);
 // Exhaust every school, rank pair and consistent regional/world ledger.
 for(int School=0;School<6;++School)for(int A=0;A<=10;++A)for(int B=0;B<=10;++B)
 for(int R=0;R<=5;++R)for(int P=0;P<=5;++P)for(int T=0;T<=30;++T){
  const auto E=M::AnalyzeEvolution(School,A,B,R,P,T);
  if(T<R+P||T>R+P+20){assert(!E.Valid&&!E.Hidden&&!E.Ultimate);continue;}
  assert(E.Valid);
  assert(E.Hidden==(A>=7&&B>=3&&R>=3));
  assert(E.Ultimate==(A==10&&B==10&&R==5&&P==5&&T==30));
  const auto F=M::EvolutionFor(School,E);
  assert(F.Primary==1.f);
  const float U=E.Hidden?(E.Ultimate?2.f:1.f):0.f;
  assert(std::fabs(F.Periodic-(1.f+((School==0||School==5)?0.05f*U:0.f)))<0.00001f);
  assert(std::fabs(F.Healing-(1.f+(School==3?0.03f*U:0.f)))<0.00001f);
  assert(std::fabs(F.Splash-(1.f+(School==4?0.05f*U:0.f)))<0.00001f);
  assert(F.Slow==(School==1?0.025f*U:0.f));
  assert(F.Penetration==(School==2?int(100.f*U):0));
 }
 assert(!M::AnalyzeEvolution(-1,10,10,5,5,30).Valid);
 assert(!M::AnalyzeEvolution(0,11,10,5,5,30).Valid);
 assert(!M::AnalyzeEvolution(0,10,10,0,0,30).Valid);
 assert(M::TotalEchoPenetration(3000,200,200)==2600);
 assert(M::TotalEchoPenetration(50,200,100)==0);
 assert(M::TotalEchoPenetration(-1500,200,200)==-1500);
 assert(M::TotalEchoPenetration(3000,201,300)==3000);
 assert(std::fabs(MoonfallSpellBook::CombinedFrostSlow(10,0.05f,0.05f)-0.40f)<0.00001f);
 assert(MoonfallSpellBook::CombinedFrostSlow(10,100.f,-100.f)==MoonfallSpellBook::FrostMasterySlow(10));
 // Blood bending cannot chain with Frost or apply on unearned/unconfirmed hits.
 namespace BloodBook=MoonfallSpellBook;
 for(int A=-1;A<=11;++A)for(int N=-1;N<=11;++N)for(int B=-1;B<=31;++B)
  assert(BloodBook::BloodBendingUnlocked(A,N,B)==(A>=7&&A<=10&&N>=7&&N<=10&&B>=3&&B<=30));
 for(int Race=-1;Race<=12;++Race)
  assert(BloodBook::BloodBendingRace(Race)==(Race>=0&&Race<12&&Race!=8&&Race!=9));
 BloodBook::FDebuffs Blood{};
 assert(!BloodBook::TryBloodBind(Blood,0.f,false,true,10.f));
 assert(!BloodBook::TryBloodBind(Blood,0.f,true,false,10.f));
 assert(!BloodBook::TryBloodBind(Blood,0.f,true,true,0.f));
 assert(!BloodBook::TryBloodBind(Blood,0.f,true,true,std::numeric_limits<float>::quiet_NaN()));
 assert(BloodBook::TryBloodBind(Blood,0.f,true,true,10.f));
 assert(BloodBook::BloodBound(Blood,1.f,true)&&!BloodBook::BloodBound(Blood,1.f,false));
 assert(!BloodBook::BloodBound(Blood,1.25f,true));
 assert(!BloodBook::TryFreeze(Blood,2.f,true));
 assert(!BloodBook::TryBloodBind(Blood,9.99f,true,true,10.f));
 assert(BloodBook::TryFreeze(Blood,10.f,true));
 assert(!BloodBook::TryBloodBind(Blood,10.f,true,true,10.f));
 assert(BloodBook::TryBloodBind(Blood,16.f,true,true,10.f));
 const auto BloodStatus=BloodBook::StatusSnapshot(Blood,BloodBook::FPeriodicState{},16.f,true,false,0.f);
 assert(BloodStatus.Count==1&&BloodStatus.Entries[0].Id==BloodBook::StatusId::BloodBind);


 namespace EB=MoonfallSpellBook;
 for(int Rank=0;Rank<=10;++Rank){
  EB::FDebuffs Chill{};
  Chill.ChillUntil=5.f;
  Chill.ChillSlow=EB::EchoFrostSlow(Rank,0.05f);
  assert(Chill.ChillSlow<=EB::MaxEarnedChill+0.000001f);
  // A three-second debuff ending at t=5 is valid from t=2 onward.
  assert(std::fabs(EB::ChillScale(Chill,2.f,true)-(1.f-Chill.ChillSlow))<0.00001f);
  assert(EB::ChillScale(Chill,1.f,true)==1.f);
  assert(EB::ChillScale(Chill,5.f,true)==1.f);
  assert(EB::EchoFrostSlow(Rank,100.f)==EB::FrostMasterySlow(Rank));
 }



 for(int R=0;R<=M::MaxRank;++R){
  assert(M::Rank(M::RankThresholds[static_cast<std::size_t>(R)])==R);
  if(R>0)assert(M::Rank(M::RankThresholds[static_cast<std::size_t>(R)]-1)==R-1);
 }
 for(int I=0;I<M::SkillCount;++I){
  const auto A=static_cast<M::Action>(I);
  assert(M::TryAward(S,A,true,Out));
  for(int J=0;J<M::SkillCount;++J)
   assert(Out.XP[static_cast<std::size_t>(J)]==(I==J?M::Reward(A):0));
 }
 // Profile projection agrees with earned rank thresholds and bounded passives.
 for(int K=0;K<M::SkillCount;++K){
  const auto Skill=static_cast<M::Skill>(K);
  for(int R=0;R<=M::MaxRank;++R){
   const auto P=M::ProfileFor(Skill,M::RankThresholds[R]);
   assert(P.Rank==R&&P.RankXP==0&&P.CurrentBps<=P.NextBps);
   if(R<M::MaxRank){
    assert(P.RequiredXP==M::RankThresholds[R+1]-M::RankThresholds[R]);
    const auto Near=M::ProfileFor(Skill,M::RankThresholds[R+1]-1);
    assert(Near.Rank==R&&Near.RankXP==P.RequiredXP-1);
   }else assert(P.RequiredXP==0&&P.NextBps==P.CurrentBps);
  }
 }
 assert(M::ProfileFor(M::Skill::Agility,-1).Rank==-1);
 assert(M::ProfileFor(M::Skill::Agility,M::MaxXP+1).Rank==-1);
 assert(M::ProfileFor(M::Skill::Count,0).Rank==-1);
 const auto Previous=Out;
 assert(!M::TryAward(S,M::Action::MeleeVictory,false,Out));
 assert(!M::TryAward(S,static_cast<M::Action>(-1),true,Out));
 assert(Out.XP==Previous.XP&&Out.Collected==Previous.Collected);
 assert(M::TryCollect(S,0,63,M::Orb::Agility,true,S));
 assert(M::XPFor(S,M::Skill::Agility)==60&&M::IsCollected(S,0,63));
 assert(!M::TryCollect(S,0,63,M::Orb::Hidden,true,S));
 assert(M::TryCollect(S,7,63,M::Orb::Hidden,true,S));
 for(int I=0;I<M::SkillCount;++I)
  assert(S.XP[static_cast<std::size_t>(I)]==(I==static_cast<int>(M::Skill::Agility)?85:25));
 const auto Collected=S;
 for(int I:{-1,64,std::numeric_limits<int>::max()})
  assert(!M::TryCollect(S,0,I,M::Orb::Agility,true,S));
 assert(!M::TryCollect(S,8,0,M::Orb::Hidden,true,S));
 assert(!M::TryCollect(S,0,0,static_cast<M::Orb>(9),true,S));
 assert(!M::TryCollect(S,0,0,M::Orb::Hidden,false,S));
 assert(S.XP==Collected.XP&&S.Collected==Collected.Collected);
 S.XP.fill(M::MaxXP-1);
 assert(M::TryCollect(S,0,0,M::Orb::Hidden,true,S));
 for(int XP:S.XP)assert(XP==M::MaxXP);
 assert(!M::TryAward(S,M::Action::MeleeVictory,true,S));
 assert(M::TryCollect(S,0,1,M::Orb::Hidden,true,S));
 assert(M::IsCollected(S,0,1));
 S.XP[0]=std::numeric_limits<int>::max();
 assert(!M::TryCollect(S,0,2,M::Orb::Hidden,true,S));
 assert(!M::TryAward(S,M::Action::MeleeVictory,true,S));
 assert(!M::IsCollected(S,0,2));
 // Record restoration is atomic, with exact lengths and range checks.
 M::State Restored{};
 const std::array<int,6> SavedXP{{0,650,1800,300,650,300}};
 const std::array<std::uint64_t,8> SavedOrbs{{1,0,0,0,0,0,0,std::uint64_t{1}<<63}};
 assert(M::TryRestoreRecord(1,SavedXP,SavedOrbs,Restored));
 assert(Restored.XP==SavedXP&&Restored.Collected==SavedOrbs);
 assert(M::HasUnlock(Restored,M::Unlock::Vault));
 assert(M::HasUnlock(Restored,M::Unlock::AdvancedClimb));
 assert(M::HasUnlock(Restored,M::Unlock::PerfectGuard));
 assert(M::HasUnlock(Restored,M::Unlock::HeavyFollowup));
 assert(M::HasUnlock(Restored,M::Unlock::ArcaneChain));
 assert(M::HasUnlock(Restored,M::Unlock::EfficientCraft));
 assert(!M::HasUnlock(Restored,static_cast<M::Unlock>(99)));
 assert(!M::TryRestoreRecord(2,SavedXP,SavedOrbs,Restored));
 assert(!M::TryRestoreRecord(0,SavedXP,SavedOrbs,Restored));
 auto BadXP=SavedXP;BadXP[2]=-1;
 assert(!M::TryRestoreRecord(1,BadXP,SavedOrbs,Restored));
 assert(!M::TryRestoreRecord(1,std::array<int,5>{},SavedOrbs,Restored));
 assert(!M::TryRestoreRecord(1,SavedXP,std::array<std::uint64_t,7>{},Restored));
 assert(Restored.XP==SavedXP&&Restored.Collected==SavedOrbs);
 assert(M::TryRestoreRecord(0,std::array<int,0>{},std::array<std::uint64_t,0>{},Restored));
 assert(M::RankFor(Restored,M::Skill::Agility)==0&&!M::HasUnlock(Restored,M::Unlock::Vault));
 for(auto Bits:Restored.Collected)assert(Bits==0);
 // Stable route identities, bounded region capacity and exactly one hidden
 // collectible per enabled route; no random IDs or overlapping coordinates.
 int Hidden=0;
 for(int I=0;I<M::WorldRouteCount;++I){
  const auto P=M::RoutePlacement(I);
  assert(M::ValidOrbID(P.Region,P.Index)&&P.Index<M::RouteOrbsPerRegion);
  if(P.Kind==M::Orb::Hidden)++Hidden;
  for(int J=0;J<I;++J){
   const auto Q=M::RoutePlacement(J);
   assert(P.Region!=Q.Region||P.Index!=Q.Index);
   assert(P.X!=Q.X||P.Y!=Q.Y);
  }
  if(P.Region<6)assert(P.Y>=-2950&&P.Y<=-2050);
 }
 assert(Hidden==21);
 assert(M::WorldRouteCount==84);
 assert(!M::ValidOrbID(M::RoutePlacement(-1).Region,0));
 assert(!M::ValidOrbID(M::RoutePlacement(M::WorldRouteCount).Region,0));
 M::State Travel{};
 assert(M::JumpBonusBps(Travel)==0);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=100;
 assert(M::JumpBonusBps(Travel)==600);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=650;
 assert(M::JumpBonusBps(Travel)==1800);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=1800;
 assert(M::JumpBonusBps(Travel)==2500);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=M::MaxXP;
 assert(M::RankFor(Travel,M::Skill::Agility)==10&&M::JumpBonusBps(Travel)==4000);
 int PreviousBonus=0;
 for(int R=0;R<=M::MaxRank;++R){
  Travel.XP[static_cast<int>(M::Skill::Agility)]=M::RankThresholds[R];
  const int Bonus=M::JumpBonusBps(Travel);
  assert(Bonus>=PreviousBonus&&Bonus<=4000);
  PreviousBonus=Bonus;
 }
 Travel.XP[0]=-1;
 assert(M::JumpBonusBps(Travel)==0);
 M::State Rewards{};
 assert(M::TryAward(Rewards,M::Action::MeleeVictory,true,Rewards,M::Challenge::Boss));
 assert(M::XPFor(Rewards,M::Skill::Swordsmanship)==48);
 assert(M::TryAward(Rewards,M::Action::HeavyVictory,true,Rewards,M::Challenge::Elite));
 assert(M::XPFor(Rewards,M::Skill::Strength)==24);
 const auto Snapshot=Rewards;
 assert(!M::TryAward(Rewards,M::Action::CompletedCraft,true,Rewards,M::Challenge::Boss));
 assert(!M::TryAward(Rewards,M::Action::SpellVictory,true,Rewards,static_cast<M::Challenge>(99)));
 assert(Rewards.XP==Snapshot.XP);
 Rewards.XP.fill(M::MaxXP);
 const int Caps[]={1000,1000,4000,1500,2000,1500};
 for(int K=0;K<M::SkillCount;++K){
  const auto Skill=static_cast<M::Skill>(K);
  assert(M::PassiveBonusBps(Rewards,Skill)==Caps[K]);
  int PreviousRankBonus=0;
  for(int R=0;R<=M::MaxRank;++R){
   Rewards.XP[K]=M::RankThresholds[R];
   const int Bonus=M::PassiveBonusBps(Rewards,Skill);
   assert(Bonus>=PreviousRankBonus&&Bonus<=Caps[K]);PreviousRankBonus=Bonus;
  }
 }
 Rewards.XP[0]=-1;
 assert(M::PassiveBonusBps(Rewards,M::Skill::Strength)==0);
 // Stable old indices, three trails per region and exactly-once rewards.
 assert(M::RoutePlacement(0).Region==0&&M::RoutePlacement(0).Index==0&&M::RoutePlacement(0).X==-18875);
 assert(M::RoutePlacement(27).Region==6&&M::RoutePlacement(27).Index==3);
 assert(M::RoutePlacement(28).Region==0&&M::RoutePlacement(28).Index==4);
 M::State Trail{};
 // The generic ledger retains its reserved IDs, but the authored route
 // transaction must not grant rewards for those IDs.
 const auto UntouchedTrail=Trail;
 assert(!M::TryCollectWithTrailReward(Trail,-1,0,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,0,-1,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,0,M::RouteOrbsPerRegion,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,M::RouteRegions,0,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,0,63,M::Orb::Hidden,true,Trail));
 assert(Trail.XP==UntouchedTrail.XP&&Trail.Collected==UntouchedTrail.Collected);
 assert(!M::TryCollectWithTrailReward(Trail,0,0,M::Orb::Hidden,true,Trail));
 for(int I=0;I<4;++I){
  assert(M::TryCollectWithTrailReward(Trail,0,I,I==3?M::Orb::Hidden:M::Orb::Agility,true,Trail));
  assert(M::RegionOrbCount(Trail,0)==I+1);
  assert(M::CompletedTrails(Trail,0)==(I==3?1:0));
 }
 assert(M::XPFor(Trail,M::Skill::Agility)==285);
 assert(M::XPFor(Trail,M::Skill::Swordsmanship)==45);
 assert(!M::TryCollectWithTrailReward(Trail,0,3,M::Orb::Hidden,true,Trail));
 assert(M::XPFor(Trail,M::Skill::Agility)==285);
 assert(M::RegionOrbCount(Trail,7)==-1);
 M::State Full{};
 Full.XP.fill(M::MaxXP-1);
 for(int I=0;I<4;++I)assert(M::TryCollectWithTrailReward(Full,6,I,I==3?M::Orb::Hidden:M::Orb::Agility,true,Full));
 for(int XP:Full.XP)assert(XP==M::MaxXP);
 // Exhaust all 4,096 authored masks, including non-sequential discoveries.
 for(unsigned Mask=0;Mask<(1u<<M::RouteOrbsPerRegion);++Mask){
  M::State MaskState{};
  MaskState.Collected[0]=Mask|(std::uint64_t{1}<<63);
  int Total=0,Complete=0;
  for(int T=0;T<M::TrailsPerRegion;++T){
   int Expected=0;
   for(int L=0;L<M::OrbsPerTrail;++L)
    if(Mask&(1u<<(T*M::OrbsPerTrail+L)))++Expected;
   const int Count=M::TrailOrbCount(MaskState,0,T);
   assert(Count==Expected);
   Total+=Count;Complete+=Count==M::OrbsPerTrail;
  }
  assert(Total==M::RegionOrbCount(MaskState,0));
  assert(Complete==M::CompletedTrails(MaskState,0));
 }
 assert(M::TrailOrbCount(Trail,-1,0)==-1);
 assert(M::TrailOrbCount(Trail,M::RouteRegions,0)==-1);
 assert(M::TrailOrbCount(Trail,0,-1)==-1);
 assert(M::TrailOrbCount(Trail,0,M::TrailsPerRegion)==-1);
 M::State InvalidTrail{};InvalidTrail.XP[0]=-1;
 assert(M::TrailOrbCount(InvalidTrail,0,0)==-1);
 // Province completion is derived from the same persisted identities.
 M::State Explorer{};
 for(int Region=0;Region<M::RouteRegions;++Region){
  for(int Index=0;Index<M::RouteOrbsPerRegion;++Index){
   assert(M::TryCollectWithTrailReward(Explorer,Region,Index,
       Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Explorer));
   assert(M::ProvinceCompleted(Explorer,Region)==(Index==M::RouteOrbsPerRegion-1));
  }
  const auto CompletedProvince=Explorer;
  assert(!M::TryCollectWithTrailReward(Explorer,Region,11,M::Orb::Hidden,true,Explorer));
  assert(Explorer.XP==CompletedProvince.XP&&Explorer.Collected==CompletedProvince.Collected);
 }
 // Collection order must not change total rewards or completion identity.
 M::State Reverse{};
 for(int Region=M::RouteRegions-1;Region>=0;--Region)
  for(int Index=M::RouteOrbsPerRegion-1;Index>=0;--Index)
   assert(M::TryCollectWithTrailReward(Reverse,Region,Index,
       Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Reverse));
 assert(Reverse.XP==Explorer.XP&&Reverse.Collected==Explorer.Collected);
 // Restore midway through a province and finish in a different order.
 M::State Partial{};
 for(int Index=0;Index<8;++Index)
  assert(M::TryCollectWithTrailReward(Partial,2,Index,
      Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Partial));
 M::State Resumed{};
 assert(M::TryRestoreRecord(M::RecordVersion,Partial.XP,Partial.Collected,Resumed));
 assert(M::CompletedTrails(Resumed,2)==2&&!M::ProvinceCompleted(Resumed,2));
 assert(!M::TryCollectWithTrailReward(Resumed,2,3,M::Orb::Hidden,true,Resumed));
 assert(Resumed.XP==Partial.XP&&Resumed.Collected==Partial.Collected);
 for(int Index=11;Index>=8;--Index)
  assert(M::TryCollectWithTrailReward(Resumed,2,Index,
      Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Resumed));
 M::State Reference{};
 for(int Index=0;Index<12;++Index)
  assert(M::TryCollectWithTrailReward(Reference,2,Index,
      Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Reference));
 assert(M::ProvinceCompleted(Resumed,2)&&M::CompletedTrails(Resumed,2)==3);
 assert(Resumed.XP==Reference.XP&&Resumed.Collected==Reference.Collected);
 assert(M::RankFor(Explorer,M::Skill::Agility)==M::MaxRank);
 assert(M::XPFor(Explorer,M::Skill::Arcane)==1365);
 assert(!M::ProvinceCompleted(Explorer,-1)&&!M::ProvinceCompleted(Explorer,7));
 return 0;
}
