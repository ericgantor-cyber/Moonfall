#pragma once
#include <cmath>
#include <initializer_list>
#include <string_view>
namespace MoonfallDivineAbilities {
enum class God { None, Z, Nyra, Morvella };
enum class Shape { Radial, Lane, Cross, TwinLanes };
struct Move { const char* Id; const char* Label; bool CasterCentered; float Outer; float Inner; float Windup; float Damage; Shape Geometry=Shape::Radial; };
inline constexpr God Identity(std::string_view Id) {
 return Id=="z_void_reaper"?God::Z:Id=="nyra_eclipse_queen"?God::Nyra:
  Id=="death_goddess_crimson_reaper"?God::Morvella:God::None;
}
inline constexpr Move ZMoves[]={
 {"VoidJudgment","VOID JUDGMENT",false,300,0,1.7f,1.8f},
 {"VoidCollapse","VOID COLLAPSE",true,440,0,1.2f,1.8f},
 {"VoidRift","VOID RIFT",true,520,185,1.6f,2.05f},
 {"AbyssalCleave","ABYSSAL CLEAVE",true,600,105,1.65f,2.1f,Shape::Lane}};
inline constexpr Move NyraMoves[]={
 {"EclipsePulse","ECLIPSE PULSE",true,410,0,1.7f,1.5f},
 {"EclipseMark","ECLIPSE MARK",false,350,0,1.2f,1.5f},
 {"LunarCrown","LUNAR CROWN",true,540,235,1.65f,1.9f},
 {"AstralCross","ASTRAL CROSS",true,550,95,1.7f,2.0f,Shape::Cross}};
inline constexpr Move MorvellaMoves[]={
 {"GraveNeedle","GRAVE NEEDLE",false,110,0,1.55f,1.3f},
 {"SoulHarvest","SOUL HARVEST",true,345,0,1.7f,1.35f},
 {"CrimsonEclipse","CRIMSON ECLIPSE",true,460,140,1.7f,1.9f},
 {"ReapersProcession","REAPER\u0027S PROCESSION",true,560,80,1.8f,2.1f,Shape::TwinLanes}};
inline constexpr Move Invalid={nullptr,nullptr,false,0,0,0,0};
inline constexpr const Move* Moves(God G) {
 return G==God::Z?ZMoves:G==God::Nyra?NyraMoves:G==God::Morvella?MorvellaMoves:nullptr;
}
inline constexpr Move Select(God G,int Phase,int Resolved) {
 const auto* Pool=Moves(G);
 if(!Pool||Phase<1||Phase>3||Resolved<0)return Invalid;
 // New signature pools unlock at phases two and three. Advance only on resolution.
 const int Index=Resolved%(Phase==3?4:Phase);
 Move M=Pool[Index];
 if(Index==0&&Phase==3&&G!=God::Morvella)M.Windup=1.2f;
 return M;
}
inline constexpr const char* Label(std::string_view Id) {
 for(God G:{God::Z,God::Nyra,God::Morvella})
  for(int I=0;I<4;++I)if(Id==Moves(G)[I].Id)return Moves(G)[I].Label;
 return nullptr;
}
inline bool Hit(double DistanceSquared,float Outer,float Inner) {
 return std::isfinite(DistanceSquared)&&DistanceSquared>=0
  &&std::isfinite(Outer)&&std::isfinite(Inner)&&Outer>0&&Inner>=0&&Inner<Outer
  &&DistanceSquared<=double(Outer)*Outer&&DistanceSquared>=double(Inner)*Inner;
}
struct Rect { double X,Y,HalfX,HalfY; };
struct Footprint { Rect Boxes[2]{}; int Count=0; };
// Shared geometry for collision and warning outlines, in the locked cast frame.
inline constexpr Footprint Rectangles(Shape S,float Reach,float Width) {
 if(!(Reach>0&&Width>0&&Width<Reach))return {};
 if(S==Shape::Lane)return {{{Reach*.5,0,Reach*.5,Width},{}},1};
 if(S==Shape::Cross)return {{{0,0,Reach,Width},{0,0,Width,Reach}},2};
 if(S==Shape::TwinLanes)return {{{0,Width*2.0,Reach,Width},{0,-Width*2.0,Reach,Width}},2};
 return {};
}
inline bool HitLocal(Shape S,double X,double Y,float Outer,float Inner) {
 if(!std::isfinite(X)||!std::isfinite(Y)||!std::isfinite(Outer)||!std::isfinite(Inner))return false;
 if(S==Shape::Radial)return Hit(X*X+Y*Y,Outer,Inner);
 const auto F=Rectangles(S,Outer,Inner);
 for(int I=0;I<F.Count;++I){
  const auto& B=F.Boxes[I];
  if(std::abs(X-B.X)<=B.HalfX&&std::abs(Y-B.Y)<=B.HalfY)return true;
 }
 return false;
}
}
