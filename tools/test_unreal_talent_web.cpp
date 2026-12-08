#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallTalentWeb.h"
#include <cassert>
#include <cmath>
#include <limits>
using namespace MoonfallTalentWeb;
int main() {
 const auto Normal=ForViewport(1280.0,800.0,1);
 assert(Normal.Valid && Normal.VisibleTiers==5 && Normal.FirstTier==1);
 assert(Normal.Panel.W<=1020 && Normal.Panel.H<=690);
 assert(!ForViewport(480.0,800.0,1).Valid);
 assert(!ForViewport(1280.0,320.0,1).Valid);
 assert(!ForViewport(std::numeric_limits<double>::quiet_NaN(),720.0,1).Valid);
 assert(ForViewport(600.0,480.0,80).FirstTier==12);
 for (int branch=0;branch<3;++branch) {
  const int root=Root(branch);
  assert(root>=0 && BranchOf(root)==branch);
  assert(Row(root)==0);
  int count=0,visible=0;
  for (int i=0;i<MoonfallTalents::NodeCount;++i) {
   if (BranchOf(i)!=branch) {
    assert(NodeRect(Normal,i,branch).W==0);
    continue;
   }
   ++count;
   const int row=Row(i);
   assert(row>=0 && row<4);
   const auto n=MoonfallTalents::Nodes[i];
   auto local=ForViewport(1280.0,800.0,n.Tier);
   const auto rect=NodeRect(local,i,branch);
   assert(rect.W>100 && rect.H>=36);
   assert(rect.X>=local.Panel.X && rect.X+rect.W<=local.Panel.X+local.Panel.W);
   assert(rect.Y>=local.Panel.Y && rect.Y+rect.H<local.Panel.Y+local.Panel.H-110);
   assert(HitNode(local,branch,rect.X+rect.W/2,rect.Y+rect.H/2)==i);
   if (n.Tier<=Normal.FirstTier+Normal.VisibleTiers-1)++visible;
   // Each axis navigation retains the selected branch and finds
   // the nearest authored row in the requested tier.
   const int right=Move(i,branch,1,0);
   const int down=Move(i,branch,0,1);
   assert(BranchOf(right)==branch && BranchOf(down)==branch);
   assert(MoonfallTalents::Nodes[right].Tier>=n.Tier);
   assert(MoonfallTalents::Nodes[down].Tier==n.Tier);
   // Every node can switch branches while retaining its tier.
   for (int target=0;target<3;++target) {
    const int next=SameTierInBranch(i,target);
    assert(next>=0 && BranchOf(next)==target);
    assert(MoonfallTalents::Nodes[next].Tier==n.Tier);
    if (target==branch) assert(next==i);
    for (int candidate=0;candidate<MoonfallTalents::NodeCount;++candidate) {
     if (BranchOf(candidate)==target && MoonfallTalents::Nodes[candidate].Tier==n.Tier)
      assert(std::abs(Row(next)-row)<=std::abs(Row(candidate)-row));
    }
   }
  }
  assert(count==47 && visible>0);
  const auto rootRect=NodeRect(Normal,root,branch);
  assert(HitNode(Normal,branch,rootRect.X+2,rootRect.Y+2)==root);
  assert(HitNode(Normal,branch,-10,-10)==-1);
  assert(HitNode(Normal,branch,std::numeric_limits<double>::infinity(),0)==-1);
  assert(FirstTierForSelection(root,11,Normal.VisibleTiers)==1);
 }
 assert(SameTierInBranch(-1,0)==Root(0));
 assert(SameTierInBranch(0,-1)==-1);
 assert(SameTierInBranch(0,3)==-1);
 const auto spend=SpendRect(Normal),respec=RespecRect(Normal);
 assert(spend.W>0 && respec.W>0 && spend.X+spend.W<respec.X);
 assert(CloseRect(Normal).Hit(Normal.Panel.X+Normal.Panel.W-25,
    Normal.Panel.Y+20));
 for(int branch=0;branch<3;++branch) {
  const auto tab=BranchTab(Normal,branch);
  assert(tab.W>0 && tab.H>0 && tab.Hit(tab.X+4,tab.Y+4));
 }
 // Native-size panels scale without changing the 141-node catalog or navigation.
 assert(ForViewport(1920,1080,1).Scale==1.f);
 assert(std::abs(ForViewport(2560,1440,1).Scale-4.f/3.f)<0.0001f);
 assert(ForViewport(3840,2160,1).Scale==2.f);
 assert(ForViewport(3840,1080,1).Scale==1.f);
 for(int W:{1920,2560,3440,3840,4096,5120})for(int H:{1080,1440,2160}){
  for(int First=1;First<=MaxTier;++First){
   const auto P=ForViewport(W,H,First);
   assert(P.Valid && P.VisibleTiers==5);
   assert(P.ToPhysical(P.Panel.X)>=0 && P.ToPhysical(P.Panel.Y)>=0);
   assert(P.ToPhysical(P.Panel.X+P.Panel.W)<=W+0.001);
   assert(P.ToPhysical(P.Panel.Y+P.Panel.H)<=H+0.001);
   for(int B=0;B<3;++B){
    const auto Tab=BranchTab(P,B);
    assert(Tab.Hit(P.ToLogical(P.ToPhysical(Tab.X+4)),P.ToLogical(P.ToPhysical(Tab.Y+4))));
    for(int I=0;I<MoonfallTalents::NodeCount;++I){
     const auto R=NodeRect(P,I,B);
     if(R.W<=0)continue;
     const double X=P.ToPhysical(R.X+R.W/2),Y=P.ToPhysical(R.Y+R.H/2);
     assert(HitNode(P,B,P.ToLogical(X),P.ToLogical(Y))==I);
    }
   }
   for(const auto R:{CloseRect(P),SpendRect(P),RespecRect(P)}){
    assert(R.Hit(P.ToLogical(P.ToPhysical(R.X+R.W/2)),P.ToLogical(P.ToPhysical(R.Y+R.H/2))));
   }
  }
 }
 // Verify the preview against actual legal purchases for every node.
 using namespace MoonfallTalents;
 for(int Target=0;Target<NodeCount;++Target){
  Ranks R{};
  auto Read=[&R](int I){return R[I];};
  const auto Initial=PurchasePath(Target,Read);
  assert(Initial.Valid&&!Initial.Maxed&&Initial.PointsNeeded>=1);
  assert(Initial.RequiredLevel==Nodes[Target].MinLevel);
  int Bought=0;
  while(R[Target]==0){
   const auto Path=PurchasePath(Target,Read);
   assert(Path.Valid&&Path.PointsNeeded==Initial.PointsNeeded-Bought);
   const int Next=Path.FirstMissing<0?Target:Path.FirstMissing;
   assert(Spend(100,R,Next)==Result::Ok);
   ++Bought;
   assert(Bought<=NodeCount);
  }
  assert(Bought==Initial.PointsNeeded);
  const auto Next=PurchasePath(Target,Read);
  assert(Next.Valid&&Next.FirstMissing==-1);
  assert(Next.Maxed==(Nodes[Target].MaxRank==1));
  if(!Next.Maxed)assert(Next.PointsNeeded==1);
 }
 Ranks Empty{};
 auto Read=[&Empty](int I){return Empty[I];};
 const auto Titan=PurchasePath(3,Read);
 assert(Titan.PointsNeeded==4&&Titan.FirstMissing==0);
 assert(!PurchasePath(-1,Read).Valid&&!PurchasePath(NodeCount,Read).Valid);
 Empty[0]=-1;
 assert(!PurchasePath(3,Read).Valid);
 return 0;
}
