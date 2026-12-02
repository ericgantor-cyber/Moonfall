#pragma once
// Shared, native-free Atlas travel control geometry. Local panel coordinates.
namespace MoonfallStrongholdTravel {
struct FButton {
 float X=0,Y=0,W=0,H=0;
 constexpr bool Hit(float PX,float PY) const {
  return W>0&&H>0&&PX>=X&&PX<X+W&&PY>=Y&&PY<Y+H;
 }
};
constexpr FButton Button(float W,float H) {
 if(!(W>=300.f&&W<=900.f&&H>=240.f&&H<=650.f))return {};
 const float Raw=W*.27f;
 const float Sidebar=Raw<132.f?132.f:Raw>238.f?238.f:Raw;
 return {Sidebar+19.f,85.f,W-Sidebar-36.f,18.f};
}
static_assert(Button(300,240).Hit(151,85));
static_assert(!Button(300,240).Hit(151,103));
static_assert(!Button(900,650).Hit(14,90));
static_assert(!Button(299,240).Hit(151,85));
static_assert(Button(900,650).X+Button(900,650).W==883.f);
}
