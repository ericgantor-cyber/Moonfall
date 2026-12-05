#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDamnationPolitics.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallDamnationDistrictQuest.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAscendant.h"
#include <cassert>
#include <limits>
#include <cstring>
#include <initializer_list>
int main(){
 using namespace MoonfallAscendant;
 assert(Resolve(1,76,100)==1 && Resolve(1,75,100)==2);
 assert(Resolve(2,50,100)==3 && Resolve(3,25,100)==4);
 assert(Resolve(4,99,100)==4 && Resolve(1,0,100)==1);
 assert(Resolve(1,1,0)==1 && Resolve(2,std::numeric_limits<float>::quiet_NaN(),100)==2);
 assert(Resolve(1,1,0.1f)==1 && Resolve(1,0.02f,0.1f)==4);
 assert(VisualProgress(1)==0.f && VisualProgress(4)==1.f);
 assert(CenterOnCaster(4,0) && !CenterOnCaster(4,1));
 for(int p=1;p<=4;++p){
  assert(Form(p).Warning>=1.5f && Form(p).Radius>0);
  for(int c=0;c<3;++c){
   assert(MoveIndex(p,c)==(p-1)*3+c);
   assert(MoveIndex(p,c+3)==MoveIndex(p,c));
   const auto& m=Move(p,c);
   assert(m.Warning>=1.5f && m.Radius>0 && m.Damage>0 && m.Damage<=2.3f);
  }
 }
 assert(MoveIndex(-1,-1)==0);
 assert(PhaseCount==4);
 for(int g=1;g<=4;++g){
  auto god=static_cast<God>(g);
  assert(IsGod(god));
  for(int p=1;p<=4;++p)assert(std::strlen(GodForm(god,p))>0);
  assert(std::strcmp(GodForm(god,1),GodForm(god,4))!=0);
 }
 for(int g=1;g<=4;++g){
  auto god=static_cast<God>(g);
  auto prev=Visual(god,1);
  for(int phase=1;phase<=4;++phase){
   auto v=Visual(god,phase);
   for(float x:{v.R,v.G,v.B,v.Wings,v.Crown,v.Aura})assert(x>=0.f&&x<=1.f);
   assert(v.Wings>=prev.Wings&&v.Crown>=prev.Crown&&v.Aura>=prev.Aura);
   prev=v;
  }
  assert(prev.Wings==1.f&&prev.Crown==1.f&&prev.Aura==1.f);
 }
 assert(Visual(God::None,4).Aura==0.f&&Visual(God::Z,5).Wings==0.f);
 for(int g=1;g<=4;++g){
  auto god=static_cast<God>(g);
  for(int phase=1;phase<=4;++phase){
   assert(std::strlen(Cue(god,phase))>0);
   for(int g2=1;g2<=4;++g2)for(int p2=1;p2<=4;++p2)
    if(g!=g2||phase!=p2)assert(std::strcmp(Cue(god,phase),Cue(static_cast<God>(g2),p2))!=0);
  }
  const auto a=Visual(god,1),b=Visual(god,4),mid=BlendVisual(god,1,4,.5f,false);
  assert(mid.Aura>a.Aura&&mid.Aura<b.Aura);
  assert(BlendVisual(god,1,4,0.f,false).Wings==a.Wings);
  assert(BlendVisual(god,1,4,0.f,true).Wings==b.Wings);
  assert(BlendVisual(god,1,4,1.f,false).Crown==b.Crown);
 }
 for(int g=1;g<=4;++g){
  auto god=static_cast<God>(g);
  auto first=AuraLight(god,1,1,1.f,false),last=AuraLight(god,1,4,1.f,false);
  auto mid=AuraLight(god,1,4,.5f,false);
  assert(first.Intensity<mid.Intensity&&mid.Intensity<last.Intensity);
  assert(first.Radius>=180.f&&last.Radius<=400.f&&last.Intensity<=1250.f);
  assert(AuraLight(god,1,4,0.f,true).Intensity==last.Intensity);
 }
 assert(AuraLight(God::None,1,4,1.f,false).Intensity==0.f);
 assert(AuraVisible(9000000.f,true)&&!AuraVisible(9000001.f,true));
 for(int g=1;g<=4;++g){
  auto god=static_cast<God>(g);
  float lastDamage=0.f,lastRecovery=1.f;
  for(int phase=1;phase<=4;++phase){
   const auto v=Tactics(god,phase);
   assert(v.MeleeDamage>=lastDamage&&v.Recovery<=lastRecovery);
   assert(v.Recovery>=.8f&&v.MinMeleeTell>=.38f);
   assert(RecoveryScale(god,phase,true)==1.f);
   assert(MeleeWarning(god,phase,.2f)>=.38f);
   assert(MeleeDamage(god,phase,2.3f)<=2.3f);
   lastDamage=v.MeleeDamage;lastRecovery=v.Recovery;
  }
 }
 assert(RecoveryScale(God::None,4,false)==1.f);
 assert(MeleeDamage(God::Z,4,std::nanf(""))==0.f);
 assert(Tactics(God::Z,4).MeleeDamage>Tactics(God::Nyra,4).MeleeDamage);
 assert(Tactics(God::Nyra,4).Recovery<Tactics(God::Z,4).Recovery);
 for(auto god:{God::Z,God::Nyra}){
  for(int phase=1;phase<=4;++phase){
   assert(!ExtraSignature(god,phase,0)&&!ExtraSignature(god,phase,1));
   const auto* extra=ExtraSignature(god,phase,2);
   assert(extra&&extra==ExtraSignature(god,phase,5));
   assert(ValidRingRadius(extra->Profile.Radius));
   assert(extra->Profile.Warning>=1.5f&&extra->Profile.Damage<=2.3f);
   assert(std::strlen(extra->Id)>0&&std::strlen(extra->Label)>0);
  }
 }
 assert(!ExtraSignature(God::Morvella,4,2)&&!ExtraSignature(God::Ascendant,4,2));
 assert(!ExtraSignature(God::Z,0,2)&&!ExtraSignature(God::Nyra,5,2)&&!ExtraSignature(God::Z,1,-1));
 int annular=0;
 for(int g=1;g<=4;++g)for(int phase=1;phase<=4;++phase)for(int cast=0;cast<3;++cast){
  const auto god=static_cast<God>(g);
  const float inner=InnerFraction(god,phase,cast);
  assert(inner>=0.f&&inner<=.45f);
  if(inner>0.f){
   ++annular;
   assert(!HitsFootprint(0.0,400.f,400.f*inner));
   assert(HitsFootprint(40000.0,400.f,400.f*inner));
  }
 }
 assert(annular==6);
 assert(HitsFootprint(0.0,400.f,0.f));
 assert(HitsFootprint(10000.0,400.f,100.f));
 assert(HitsFootprint(160000.0,400.f,100.f));
 assert(!HitsFootprint(9999.0,400.f,100.f));
 assert(!HitsFootprint(160001.0,400.f,100.f));
 assert(!HitsFootprint(0.0,400.f,400.f));
 assert(!HitsFootprint(std::nan(""),400.f,0.f));
 assert(std::strcmp(RealmId,"GateOfDamnation")==0);
 assert(ValidVictoryRecord(0,false)&&!ValidVictoryRecord(0,true));
 assert(ValidVictoryRecord(1,true)&&ValidVictoryRecord(1,false)&&ValidVictoryRecord(2,true));
 assert(!ValidVictoryRecord(1,true,true)&&ValidVictoryRecord(2,true,true)&&!ValidVictoryRecord(2,false,true));
 assert(ValidVictoryRecord(3,true,true)&&!ValidVictoryRecord(4,true,true));
 assert(QuestStage(0,0,false,false)==0&&QuestStage(1,2,false,false)==1&&QuestStage(1,3,false,false)==2);
 for(int m=2;m<=5;++m)assert(QuestStage(m,3,false,false)==m+1);
 assert(QuestStage(5,3,true,false)==7&&QuestStage(6,3,true,false)==8&&QuestStage(6,3,true,true)==-1);
 assert(QuestStage(-1,3,false,false)==-1);
 for(int stage=0;stage<QuestCount;++stage)assert(std::strlen(QuestTitle(stage))&&std::strlen(QuestObjective(stage)));
 assert(CanClaimLegendary(true,false,true)&&!CanClaimLegendary(true,true,true));
 assert(!CanClaimLegendary(true,false,false)&&!CanClaimLegendary(false,false,true));
 assert(RewardSlot==0&&RewardAffix==3&&RewardRarity==5);
 assert(VictoryReward(0)==250&&VictoryReward(99999900)==100);
 assert(VictoryReward(100000000)==0&&VictoryReward(-1)==0);
 assert(PortalNear(62500.0)&&!PortalNear(62501.0)&&!PortalNear(-1.0)&&!PortalNear(std::nan("")));
 for(int exit=0;exit<2;++exit)for(int ready=0;ready<2;++ready)for(int dead=0;dead<2;++dead)
  for(int hero=0;hero<2;++hero)for(int near=0;near<2;++near)
   assert(PortalAllowed(exit,ready,dead,hero,near)==bool(ready&&hero&&near&&(exit||!dead)));
 assert(DistrictCount==3&&DistrictWallCount==28);
 float districtArea=0.f;
 for(const auto& d:Districts){
  districtArea+=d.SX*d.SY;
  assert(std::strlen(d.Name)>0);
 }
 assert(districtArea==8000.f);
 for(int x=-7400;x<=7400;x+=25)assert(DistrictPathClear(float(x),-6750.f));
 for(int y=-13200;y<=-6100;y+=25)assert(DistrictPathClear(0.f,float(y)));
 assert(!DistrictPathClear(-3000.f,-8450.f)&&!DistrictPathClear(3000.f,-5550.f));
 assert(!DistrictPathClear(-1700.f,-9500.f)&&!DistrictPathClear(6500.f,-7900.f));
 for(int i=0;i<ForecourtBlockCount;++i){
  assert(RetainForecourtBlock(i,false));
  assert(RetainForecourtBlock(i,true)==(i!=1&&i!=2&&i!=4));
 }
 namespace D=MoonfallDamnationDistrictQuest;
 for(int mask=-1;mask<=512;++mask){
  if(!D::Valid(mask)){assert(!D::Active(mask));continue;}
  for(int i=0;i<3;++i)for(int e=0;e<3;++e){
   const auto kind=static_cast<D::Evidence>(e);
   const int next=D::Advance(mask,i,kind);
   if(next>=0){assert(D::Valid(next)&&D::Has(next,i,kind));assert(D::Advance(next,i,kind)==-1);}
  }
 }
 int evidence=0;
 for(int i=0;i<3;++i){
  assert(D::Advance(evidence,i,D::Evidence::Testimony)==-1);
  evidence=D::Advance(evidence,i,D::Evidence::Clue);
  assert(D::Active(evidence));
  evidence=D::Advance(evidence,i,D::Evidence::Guard);
  evidence=D::Advance(evidence,i,D::Evidence::Testimony);
  assert(D::Completed(evidence)==i+1);
  const auto& site=D::Sites[i];
  assert(DistrictPathClear(site.KX,site.KY)&&DistrictPathClear(site.WX,site.WY)&&DistrictPathClear(site.GX,site.GY));
 }
 assert(evidence==511&&!D::Active(evidence));
 assert(ReliquaryBlockCount==21);
 assert(D::ClaimTreasure(0,0,0)==-1);
 int treasures=0;
 for(int i=0;i<3;++i){
  const auto& r=D::Reliquaries[i];
  assert(ReliquaryPathClear(r.X,r.Y));
  treasures=D::ClaimTreasure(treasures,evidence,i);
  assert(treasures>=0&&D::ValidTreasures(treasures,evidence));
  assert(D::ClaimTreasure(treasures,evidence,i)==-1);
 }
 assert(treasures==7&&!D::ValidTreasures(7,0));
 namespace P=MoonfallDamnationPolitics;
 for(int mask=-1;mask<=512;++mask)for(int choice=-1;choice<=4;++choice){
  const bool allowed=choice>=1&&choice<=3&&D::Completed(mask)==3;
  assert(P::Choose(0,choice,mask)==(allowed?choice:-1));
  for(int existing=1;existing<=3;++existing)assert(P::Choose(existing,choice,mask)==-1);
 }
 for(int choice=1;choice<=3;++choice){
  assert(P::Valid(choice,evidence));
  for(int district=0;district<3;++district)assert(std::strlen(P::Reaction(choice,district))>0);
 }
 assert(P::Standing(1,0)==2&&P::Standing(1,1)==-2);
 assert(P::Standing(2,0)==-2&&P::Standing(2,1)==2);
 assert(P::Standing(3,0)==1&&P::Standing(3,1)==1&&P::Standing(3,2)==2);

 assert(D::ClaimTreasure(0,evidence,-1)==-1);
 for(int y=-11600;y<=-9600;y+=25){
  if(y>=-11100){assert(ReliquaryPathClear(-5500.f,float(y)));assert(ReliquaryPathClear(5500.f,float(y)));}
 }
 for(int y=-16000;y<=-14700;y+=25)assert(ReliquaryPathClear(0.f,float(y)));

 assert(ForecourtBlockCount==16);
 assert(ForecourtClear(0.f,ForecourtEntranceY)&&ForecourtClear(0.f,ForecourtReturnY));
 assert(ForecourtEntranceY<-5150.f&&ForecourtReturnY<-5150.f);
 for(int y=-8300;y<=-6100;y+=25)assert(ForecourtClear(0.f,float(y)));
 assert(!ForecourtClear(-1700.f,-7000.f)&&!ForecourtClear(3000.f,-7000.f));
 assert(RealmPieceCount==24);
 for(int phase=1;phase<=4;++phase)for(int i=0;i<RealmPieceCount;++i){
  auto piece=RealmPiece(phase,i);
  assert(std::isfinite(piece.X)&&std::isfinite(piece.Y)&&std::isfinite(piece.Z));
  assert(piece.Z>=630.f&&piece.Z<=1050.f);
  assert(piece.SX>0.f&&piece.SY>0.f&&piece.SZ>0.f);
  const float conservativeHalfExtent=50.f*std::sqrt(piece.SX*piece.SX+piece.SY*piece.SY+piece.SZ*piece.SZ);
  assert(piece.Z-conservativeHalfExtent>400.f);
 }
 assert(RealmPiece(0,0).SX==0.f&&RealmPiece(1,24).SX==0.f);
 for(int phase=1;phase<=4;++phase){
  assert(std::strlen(RealmStage(phase))>0);
  for(int i=0;i<4;++i){
   auto light=RealmLight(phase,i);
   assert(light.Intensity>0.f&&light.Intensity<=2200.f);
  }
 }
 assert(RealmLight(4,0).R>RealmLight(4,1).R);
 assert(RealmLight(4,1).B>RealmLight(4,0).B);
 assert(std::strlen(RealmStage(0))==0);
 assert(RingSegments==32&&RingScale(100.f)==1.f&&RingScale(450.f)==4.5f);
 assert(RingScale(0.f)==0.f&&RingScale(501.f)==0.f&&RingScale(std::nanf(""))==0.f);
 assert(UsesCircularTell(God::Ascendant)&&UsesCircularTell(God::Z)&&UsesCircularTell(God::Nyra));
 assert(!UsesCircularTell(God::Morvella)&&!UsesCircularTell(God::None));
 for(int phase=1;phase<=4;++phase)for(int cast=0;cast<3;++cast)
  assert(ValidRingRadius(Move(phase,cast).Radius));
 for(auto god:{God::Z,God::Nyra})for(int cast=0;cast<2;++cast)
  assert(ValidRingRadius(FinalGodMove(god,cast).Radius));
 assert(!AuraVisible(0.f,false)&&!AuraVisible(-1.f,true)&&!AuraVisible(std::nanf(""),true));
 assert(TransitionProgress(10.f,11.5f,1.5f)==0.f);
 assert(TransitionProgress(10.75f,11.5f,1.5f)==.5f);
 assert(TransitionProgress(12.f,11.5f,1.5f)==1.f);
 assert(TransitionProgress(10.f,11.5f,0.f)==1.f);
 assert(TransitionProgress(std::nanf(""),11.5f,1.5f)==1.f);
 assert(!IsGod(God::None)&&std::strlen(GodForm(God::None,1))==0);
 assert(std::strlen(GodForm(God::Z,5))==0);
 for(auto god:{God::Z,God::Nyra}){
  for(int c=0;c<2;++c){auto m=FinalGodMove(god,c);assert(m.Radius>0&&m.Warning>=1.5f&&m.Damage<=2.3f);}
  assert(FinalGodMove(god,0).CasterCentered!=FinalGodMove(god,1).CasterCentered);
 }
 assert(std::strcmp(PhaseName(4),"Infernal Abyssal God")==0);
 assert(std::strcmp(MoveName(4,2),"Voidflame Rupture")==0);
 assert(std::strcmp(MoveName(4,5),MoveName(4,2))==0);
 assert(Move(4,2).Damage>Move(4,0).Damage);
 assert(CenterOnCaster(4,2) && !CenterOnCaster(4,4));
}
