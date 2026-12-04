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
// Shared rune modal geometry; input is converted to this logical space.
struct FRunePanel {
 FViewport View;
 float Width,Left,Top;
};
inline FRunePanel RunePanel(float Width,float Height){
 const auto V=Viewport(Width,Height);
 const float Available=V.Width-24.f;
 const float PW=Available<560.f?Available:560.f;
 return {V,PW,(V.Width-PW)*0.5f,(V.Height-280.f)*0.5f};
}
}
