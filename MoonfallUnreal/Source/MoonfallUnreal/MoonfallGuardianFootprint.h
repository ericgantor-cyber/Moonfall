#pragma once
// Engine-free, deterministic 2D guardian strike geometry. Units are Unreal cm.
// Six footprints reuse the existing enemy attack and defense pipeline.
#include <cmath>
namespace MoonfallGuardianFootprint {
 enum class Shape : int { None=-1, MoonboundRing=0, EmberCharge=1, VenomPool=2, EclipseCross=3, FrostLanes=4, StormDiamond=5 };
 // Phase one retains the authored identity. Later phases mix the existing
 // elemental geometries without creating extra attacks or changing a locked tell.
 constexpr Shape PhaseShape(Shape authored,int phase,int sequence) {
  const int base=static_cast<int>(authored);
  if(base<0||base>3)return Shape::None;
  if(sequence<=0||phase<2||phase>3)return authored;
  if(phase==2)return sequence%6==0?Shape::FrostLanes:sequence%3==0?static_cast<Shape>((base+1)%4):authored;
  if(sequence%8==0)return Shape::StormDiamond;
  if(sequence%6==0)return Shape::FrostLanes;
  if(sequence%4==0)return static_cast<Shape>((base+2)%4);
  if(sequence%2==0)return static_cast<Shape>((base+1)%4);
  return authored;
 }
 inline constexpr float FrostOffset=0.42f,FrostHalfWidth=0.16f,StormRadius=0.85f;
 struct AttackProfile {float Windup,Damage,Reach,Recovery;};
 constexpr AttackProfile Profile(Shape s,int phase){
  const float phaseScale=phase==3?1.10f:phase==2?1.05f:1.f;
  switch(s){
   case Shape::MoonboundRing:return {1.45f,1.35f*phaseScale,2.0f,0.20f};
   case Shape::EmberCharge:return {1.35f,1.50f*phaseScale,2.05f,0.35f};
   case Shape::VenomPool:return {1.50f,1.25f*phaseScale,2.1f,0.20f};
   case Shape::EclipseCross:return {1.55f,1.45f*phaseScale,2.0f,0.35f};
   case Shape::FrostLanes:return {1.65f,1.45f*phaseScale,2.15f,0.40f};
   case Shape::StormDiamond:return {1.75f,1.65f*phaseScale,2.2f,0.60f};
   default:return {0.f,0.f,0.f,0.f};
  }
 }
 inline const char* Name(Shape s) {
  switch(s) {
   case Shape::MoonboundRing: return "MOONBOUND RING";
   case Shape::EmberCharge: return "EMBER CHARGE";
   case Shape::VenomPool: return "VENOM POOL";
   case Shape::EclipseCross: return "ECLIPSE CROSS";
   case Shape::FrostLanes: return "FROST LANES";
   case Shape::StormDiamond: return "STORM DIAMOND";
   default: return "STRIKE";
  }
 }
 inline bool Hit(Shape shape,float originX,float originY,float targetX,float targetY,
                 float facingX,float facingY,float heroX,float heroY,float range) {
  if (!std::isfinite(originX)||!std::isfinite(originY)||!std::isfinite(targetX)||
      !std::isfinite(targetY)||!std::isfinite(facingX)||!std::isfinite(facingY)||
      !std::isfinite(heroX)||!std::isfinite(heroY)||!std::isfinite(range)||
      range<=0.f||range>100000.f) return false;
  const float dx=heroX-originX, dy=heroY-originY;
  const float dist2=dx*dx+dy*dy;
  switch(shape) {
   case Shape::MoonboundRing:
    return dist2 >= (0.34f*range)*(0.34f*range) && dist2 <= range*range;
   case Shape::EmberCharge: {
    const float norm=std::sqrt(facingX*facingX+facingY*facingY);
    if (norm<0.0001f || !std::isfinite(norm)) return false;
    const float fx=facingX/norm,fy=facingY/norm;
    const float forward=dx*fx+dy*fy,side=dx*(-fy)+dy*fx;
    return forward>=0.f && forward<=range*1.25f && std::fabs(side)<=range*0.22f;
   }
   case Shape::VenomPool: {
    const float tx=heroX-targetX,ty=heroY-targetY;
    return tx*tx+ty*ty <= (0.46f*range)*(0.46f*range);
   }
   case Shape::EclipseCross: {
    const float tx=heroX-targetX,ty=heroY-targetY;
    return (std::fabs(tx)<=range && std::fabs(ty)<=range*0.16f) ||
           (std::fabs(ty)<=range && std::fabs(tx)<=range*0.16f);
   }
   case Shape::FrostLanes: {
    const float norm=std::sqrt(facingX*facingX+facingY*facingY);
    if(norm<0.0001f||!std::isfinite(norm))return false;
    const float fx=facingX/norm,fy=facingY/norm;
    const float forward=dx*fx+dy*fy,side=dx*(-fy)+dy*fx;
    return forward>=0.f&&forward<=range&&
      std::fabs(std::fabs(side)-FrostOffset*range)<=FrostHalfWidth*range;
   }
   case Shape::StormDiamond:
    return std::fabs(heroX-targetX)+std::fabs(heroY-targetY)<=StormRadius*range;
   default: return false;
  }
 }
}
