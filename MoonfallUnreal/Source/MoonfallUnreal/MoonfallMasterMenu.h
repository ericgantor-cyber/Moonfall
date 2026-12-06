#pragma once
#include "MoonfallMenuScale.h"
#include "MoonfallMoney.h"
#include <cmath>
namespace MoonfallMasterMenu {
 enum Page { Abilities,Skills,Inventory,Character,World,Quests,Count };
 constexpr bool ValidPage(int P){return P>=0&&P<Count;}
 constexpr int Active(bool Talent,bool Atlas,bool Quest,bool Bag,bool Spell,bool Stats){
  return Talent?Skills:Atlas?(Quest?Quests:World):Bag?(Spell?Abilities:Stats?Character:Inventory):-1;
 }
 constexpr int Step(int P,int Direction){return ValidPage(P)&&(Direction==1||Direction==-1)?(P+Count+Direction)%Count:-1;}
 // Compact vertical movement preserves the visible column.
 constexpr int VerticalStep(int P,int Direction,int Columns){
  if(!ValidPage(P)||(Direction!=1&&Direction!=-1))return -1;
  return Columns==3?(P+3)%Count:Step(P,Direction);
 }
 // Navigation bookmarks cannot unlock unavailable subpages.
 constexpr int CharacterBookmark(int Page,bool Professions){
  return Page>=0&&Page<=(Professions?3:2)?Page:0;
 }
 constexpr int ChronicleBookmark(int SavedRegion,int Region,int Chapter,int TabCount){
  return SavedRegion==Region&&Region>=0&&Region<6&&Chapter>=0&&Chapter<TabCount?Chapter:-1;
 }
 enum class Notice { None, TalentPoints, BagNearFull, BagFull, BagOverCapacity, BagInvalid };
 constexpr Notice PageNotice(int P,int Points,MoonfallMoney::BagSpace Space){
  if(P==Skills&&Points>0)return Notice::TalentPoints;
  if(P!=Inventory)return Notice::None;
  switch(Space){
   case MoonfallMoney::BagSpace::NearFull:return Notice::BagNearFull;
   case MoonfallMoney::BagSpace::Full:return Notice::BagFull;
   case MoonfallMoney::BagSpace::OverCapacity:return Notice::BagOverCapacity;
   case MoonfallMoney::BagSpace::Invalid:return Notice::BagInvalid;
   default:return Notice::None;
  }
 }
 struct Rect{float X=0,Y=0,W=0,H=0;};
 struct Layout{
  bool Valid=false,Vertical=false;
  float Scale=1.f,X=0,Y=0,W=0,H=0;
  int Columns=0;
  Rect Button(int P)const{
   if(!Valid||!ValidPage(P))return {};
   if(Columns>0)return {X+(P%Columns)*W,Y+(P/Columns)*H,W-4.f*Scale,H-4.f*Scale};
   return Vertical?Rect{X,Y+P*H,W-2.f*Scale,H-2.f*Scale}:
       Rect{X+P*W,Y,W-2.f*Scale,H};
  }
  int Hit(float PX,float PY)const{
   if(!Valid||!std::isfinite(PX)||!std::isfinite(PY))return -1;
   for(int I=0;I<Count;++I){const auto B=Button(I);
    if(PX>=B.X&&PX<B.X+B.W&&PY>=B.Y&&PY<B.Y+B.H)return I;}
   return -1;
  }
 };
 inline Layout FocusLayout(float Width,float Height){
  if(!std::isfinite(Width)||!std::isfinite(Height)||Width<300.f||Height<240.f)return {};
  const auto V=MoonfallMenuScale::Viewport(Width,Height);
  const int Cols=V.Width>=780.f?6:3;
  const float Span=V.Width<1100.f?V.Width-32.f:1080.f;
  const float Row=60.f,Rows=float(Count/Cols);
  return {true,false,V.Scale,(V.Width-Span)*.5f*V.Scale,
    (V.Height-Row*Rows)*.5f*V.Scale,Span/Cols*V.Scale,Row*V.Scale,Cols};
 }
 // Detail card occupies only free space above the focus grid; compact
 // displays retain the full-size navigation buttons and essential hints.
 inline Rect FocusDetails(const Layout& L){
  if(!L.Valid||L.Columns<=0||!std::isfinite(L.Scale)||L.Scale<=0.f
      ||L.Y<124.f*L.Scale)return {};
  return {L.X,L.Y-102.f*L.Scale,L.W*L.Columns-4.f*L.Scale,84.f*L.Scale};
 }
 inline Layout Resolve(float Width,float Height,int P){
  if(!ValidPage(P)||!std::isfinite(Width)||!std::isfinite(Height)||Width<=0||Height<=0)return {};
  const auto V=MoonfallMenuScale::Viewport(Width,Height);
  const float MaxHeight=P==Skills?690.f:(P==World||P==Quests)?650.f:860.f;
  if(V.Width>=660.f&&V.Height>=MaxHeight+100.f){
   const float Bar=V.Width<1100.f?V.Width-24.f:1080.f;
   return {true,false,V.Scale,(V.Width-Bar)*.5f*V.Scale,8.f*V.Scale,Bar/Count*V.Scale,36.f*V.Scale};
  }
  const float MaxWidth=P==Skills?1020.f:(P==World||P==Quests)?900.f:P==Abilities?1080.f:720.f;
  const float FreeLeft=P==Inventory?V.Width-MaxWidth-12.f:(V.Width-MaxWidth)*.5f;
  if(P!=Character&&FreeLeft>=100.f&&V.Height>=300.f)
   return {true,true,V.Scale,8.f*V.Scale,(V.Height-240.f)*.5f*V.Scale,84.f*V.Scale,40.f*V.Scale};
  return {};
 }
}
