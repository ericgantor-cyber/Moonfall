#pragma once
#include <cmath>
// Shared resolution policy. Render resolution and graphics quality are unrelated
// to physical input coordinates and must not affect the menu scale.
namespace MoonfallMenuScale {
inline float Resolve(float Width,float Height,bool Enabled=true){
 if(!Enabled||!std::isfinite(Width)||!std::isfinite(Height)||Width<=0.f||Height<=0.f)return 1.f;
 const float X=Width/1920.f,Y=Height/1080.f;
 const float Fit=X<Y?X:Y;
 return Fit<1.f?1.f:Fit>2.f?2.f:Fit;
}
struct FViewport {
 float Width,Height,Scale;
 constexpr float ToLogical(float Value)const{return Value/Scale;}
 constexpr float ToPhysical(float Value)const{return Value*Scale;}
};
inline FViewport Viewport(float Width,float Height,bool Enabled=true){
 const float Scale=Resolve(Width,Height,Enabled);
 return {Width/Scale,Height/Scale,Scale};
}
}
