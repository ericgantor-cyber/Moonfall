#pragma once
#include <algorithm>
#include <cmath>
namespace MoonfallCharacterPresentation {
enum class ViewAction { None, RotateLeft, RotateRight, ZoomOut, ZoomIn, Reset };
struct View { int Angle=0, Zoom=0; };
inline View Apply(View V,ViewAction A){
 V.Angle=std::clamp(V.Angle,-6,6);V.Zoom=std::clamp(V.Zoom,-2,2);
 switch(A){
 case ViewAction::RotateLeft: V.Angle=V.Angle<=-6?5:V.Angle-1;break;
 case ViewAction::RotateRight: V.Angle=V.Angle>=5?-6:V.Angle+1;break;
 case ViewAction::ZoomOut: V.Zoom=std::max(-2,V.Zoom-1);break;
 case ViewAction::ZoomIn: V.Zoom=std::min(2,V.Zoom+1);break;
 case ViewAction::Reset: return {};
 default: break;
 }
 return V;
}
inline double DistanceScale(View V){return 1.0-0.15*std::clamp(V.Zoom,-2,2);}
struct Layout {
 float Left=0,Top=0,MainWidth=0,MainHeight=0;
 float MasteryX=0,MasteryWidth=0,MasteryHeight=0;
 float PortraitX=0,PortraitWidth=0,PortraitHeight=0;
 bool Detailed=false;
};
// Match the existing right-docked HUD geometry without modifying input hitboxes.
inline Layout Resolve(float Width,float Height,bool Mastery,bool Portrait){
 Layout L{};
 if(!std::isfinite(Width)||!std::isfinite(Height)||Width<304||Height<304)return L;
 L.MainWidth=std::min(720.f,std::max(280.f,std::min(Width-24.f,Width*.48f)));
 L.MainHeight=std::min(860.f,std::max(280.f,Height-24.f));
 L.Left=Width-L.MainWidth-12.f;L.Top=(Height-L.MainHeight)*.5f;
 float Remaining=L.Left-12.f;
 if(Mastery&&L.Left>=356.f&&L.MainHeight>=470.f){
  L.Detailed=L.MainHeight>=580.f;
  L.MasteryWidth=std::min(420.f,L.Left-24.f);
  // Reserve enough room for both panels only when both remain readable.
  if(Portrait&&L.Left>=620.f&&L.MainHeight>=406.f)
   L.MasteryWidth=std::min(420.f,L.Left-270.f);
  L.MasteryX=L.Left-L.MasteryWidth-12.f;
  L.MasteryHeight=L.Detailed?535.f:440.f;
  Remaining=L.MasteryX-24.f;
 }
 if(Portrait&&Remaining>=236.f&&L.MainHeight>=406.f){
  L.PortraitWidth=std::min(350.f,Remaining);
  L.PortraitHeight=std::min(680.f,L.MainHeight);
  L.PortraitX=(L.MasteryWidth>0?L.MasteryX:L.Left)-L.PortraitWidth-12.f;
 }
 return L;
}
struct Button {float X=0,Y=0,W=0,H=0;};
inline Button ViewButton(const Layout& L,int I){
 if(L.PortraitWidth<=0||I<0||I>=5)return {};
 const float W=(L.PortraitWidth-36.f)/5.f;
 return {L.PortraitX+12.f+I*(W+3.f),L.Top+L.PortraitHeight-150.f,W,20.f};
}
inline ViewAction HitView(const Layout& L,float X,float Y){
 if(!std::isfinite(X)||!std::isfinite(Y)||L.PortraitWidth<=0)return ViewAction::None;
 for(int I=0;I<5;++I){
  const auto B=ViewButton(L,I);
  if(X>=B.X&&X<B.X+B.W&&Y>=B.Y&&Y<B.Y+B.H)
   return static_cast<ViewAction>(I+1);
 }
 return ViewAction::None;
}
}
