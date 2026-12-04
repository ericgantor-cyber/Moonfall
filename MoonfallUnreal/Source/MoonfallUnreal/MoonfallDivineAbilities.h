#pragma once
#include <cmath>
#include <initializer_list>
#include <string_view>
namespace MoonfallDivineAbilities {
enum class God { None, Z, Nyra, Morvella };
struct Move { const char* Id; const char* Label; bool CasterCentered; float Outer; float Inner; float Windup; float Damage; };
inline constexpr God Identity(std::string_view Id) {
 return Id=="z_void_reaper"?God::Z:Id=="nyra_eclipse_queen"?God::Nyra:
  Id=="death_goddess_crimson_reaper"?God::Morvella:God::None;
}
inline constexpr Move ZMoves[]={
 {"VoidJudgment","VOID JUDGMENT",false,300,0,1.7f,1.8f},
 {"VoidCollapse","VOID COLLAPSE",true,440,0,1.2f,1.8f},
 {"VoidRift","VOID RIFT",true,520,185,1.6f,2.05f}};
inline constexpr Move NyraMoves[]={
 {"EclipsePulse","ECLIPSE PULSE",true,410,0,1.7f,1.5f},
 {"EclipseMark","ECLIPSE MARK",false,350,0,1.2f,1.5f},
 {"LunarCrown","LUNAR CROWN",true,540,235,1.65f,1.9f}};
inline constexpr Move MorvellaMoves[]={
 {"GraveNeedle","GRAVE NEEDLE",false,110,0,1.55f,1.3f},
 {"SoulHarvest","SOUL HARVEST",true,345,0,1.7f,1.35f},
 {"CrimsonEclipse","CRIMSON ECLIPSE",true,460,140,1.7f,1.9f}};
inline constexpr Move Invalid={nullptr,nullptr,false,0,0,0,0};
inline constexpr const Move* Moves(God G) {
 return G==God::Z?ZMoves:G==God::Nyra?NyraMoves:G==God::Morvella?MorvellaMoves:nullptr;
}
inline constexpr Move Select(God G,int Phase,int Resolved) {
 const auto* Pool=Moves(G);
 if(!Pool||Phase<1||Phase>3||Resolved<0)return Invalid;
 // New signature pools unlock at phases two and three. Advance only on resolution.
 const int Index=Resolved%Phase;
 Move M=Pool[Index];
 if(Index==0&&Phase==3&&G!=God::Morvella)M.Windup=1.2f;
 return M;
}
inline constexpr const char* Label(std::string_view Id) {
 for(God G:{God::Z,God::Nyra,God::Morvella})
  for(int I=0;I<3;++I)if(Id==Moves(G)[I].Id)return Moves(G)[I].Label;
 return nullptr;
}
inline bool Hit(double DistanceSquared,float Outer,float Inner) {
 return std::isfinite(DistanceSquared)&&DistanceSquared>=0
  &&std::isfinite(Outer)&&std::isfinite(Inner)&&Outer>0&&Inner>=0&&Inner<Outer
  &&DistanceSquared<=double(Outer)*Outer&&DistanceSquared>=double(Inner)*Inner;
}
}
