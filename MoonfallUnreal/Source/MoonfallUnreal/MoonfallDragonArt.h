#pragma once
#include "CoreMinimal.h"
#include "MoonfallDragonProfiles.h"
namespace MoonfallDragonArt {
struct FLook { float Span,Neck,Tail,Horn; uint8 R,G,B; };
inline constexpr FLook Looks[]={
 {2.1f,1.0f,1.2f,1.1f,140,25,45},
 {2.7f,1.25f,1.1f,1.4f,230,204,130},
 {2.5f,1.1f,1.45f,1.3f,65,45,130},
 {1.95f,1.2f,1.35f,1.0f,180,170,145},
 {2.65f,1.15f,1.3f,1.3f,83,42,110},
 {2.4f,1.0f,1.2f,1.6f,190,48,20},
 {2.6f,1.3f,1.4f,1.2f,115,175,220},
 {2.3f,1.15f,1.55f,1.45f,166,128,75},
 {2.15f,1.1f,1.6f,1.4f,45,110,55},
 {2.45f,1.25f,1.1f,1.6f,140,220,230},
 {2.0f,1.2f,1.5f,1.1f,104,120,42},
 {2.8f,1.3f,1.2f,1.3f,155,100,195},
 {1.9f,.9f,1.15f,1.7f,80,85,95},
 {2.65f,1.1f,1.35f,1.2f,80,150,235},
 {2.55f,1.35f,1.6f,1.1f,170,205,215},
 {2.3f,1.05f,1.4f,1.6f,100,65,54},
 {2.4f,1.3f,1.6f,1.0f,35,145,165},
 {2.2f,1.2f,1.3f,1.4f,218,157,45},
 {2.3f,1.0f,1.2f,1.6f,170,215,240},
 {2.6f,1.2f,1.3f,1.5f,110,80,175},
 {2.5f,1.1f,1.55f,1.2f,198,160,96},
 {2.15f,1.3f,1.5f,1.2f,65,160,75},
 {1.9f,.95f,1.2f,1.7f,42,40,52},
 {2.8f,1.3f,1.5f,1.4f,225,100,75},
 {2.35f,1.2f,1.4f,1.05f,125,170,165},
 {2.1f,1.0f,1.4f,1.55f,110,55,45},
 {2.8f,1.3f,1.2f,1.3f,100,210,195},
 {1.9f,.95f,1.2f,1.7f,65,85,100},
 {2.75f,1.1f,1.5f,1.4f,245,145,70},
 {2.5f,1.2f,1.6f,1.6f,48,35,68},
 {2.3f,1.2f,1.4f,1.05f,205,223,215},
 {2.65f,1.1f,1.45f,1.2f,110,95,145},
 {2.0f,1.0f,1.2f,1.5f,205,230,245},
 {2.15f,1.15f,1.5f,1.5f,115,80,60},
 {2.4f,1.25f,1.4f,1.3f,40,160,110},
 {2.75f,1.3f,1.2f,1.5f,235,180,65},
 {2.5f,1.35f,1.65f,1.1f,35,75,115},
 {2.55f,1.1f,1.4f,1.7f,48,55,85},
 {2.3f,1.2f,1.4f,1.2f,215,105,95},
 {2.5f,1.0f,1.3f,1.5f,225,75,32},
 {2.6f,1.2f,1.2f,1.6f,195,215,230},
 {1.9f,.95f,1.4f,1.65f,95,80,70},
 {2.15f,1.1f,1.5f,1.4f,80,115,50},
 {2.8f,1.15f,1.35f,1.6f,105,135,185},
 {2.7f,1.3f,1.5f,1.3f,165,120,230},
 {2.4f,1.15f,1.6f,1.5f,35,135,90}
};
constexpr const FLook* Look(int Id){return MoonfallDragons::Profile(Id)?&Looks[Id]:nullptr;}
inline FLinearColor Tint(int Id) {
 const auto* L=Look(Id);return L?FLinearColor(FColor(L->R,L->G,L->B)):FLinearColor::White;
}
// Preview primitives only. Art coordinates are relative to the collision body.
inline TArray<FTransform> BodyParts(int Id) {
 TArray<FTransform> P;
 const auto* L=Look(Id);if(!L)return P;
 P.Reserve(16);
 P.Emplace(FRotator(0,0,0),FVector(39,0,14),FVector(.70f,.54f,.57f));
 P.Emplace(FRotator(30,0,0),FVector(69*L->Neck,0,39),FVector(.62f,.30f,.42f));
 P.Emplace(FRotator(0,0,0),FVector(101*L->Neck,0,55),FVector(.49f,.39f,.32f));
 P.Emplace(FRotator(0,0,0),FVector(126*L->Neck,0,48),FVector(.39f,.25f,.19f));
 for(int I=0;I<4;++I){
  const float T=float(I);
  P.Emplace(FRotator(0,0,0),FVector(-47.f-(T+1)*30.f*L->Tail,0,-T*6),FVector(.55f-.09f*T,.28f-.045f*T,.26f-.04f*T));
 }
 for(float Side:{-1.f,1.f}) {
  P.Emplace(FRotator(-20,0,Side*18),FVector(22,Side*38,-27),FVector(.25f,.25f,.48f));
  P.Emplace(FRotator(-25,0,Side*15),FVector(-28,Side*38,-26),FVector(.33f,.27f,.43f));
  P.Emplace(FRotator(0,0,0),FVector(42,Side*37,-55),FVector(.34f,.19f,.14f));
  P.Emplace(FRotator(0,0,0),FVector(-7,Side*38,-55),FVector(.34f,.19f,.14f));
 }
 return P;
}
inline TArray<FTransform> Horns(int Id) {
 TArray<FTransform> P;const auto* L=Look(Id);if(!L)return P;
 for(float Side:{-1.f,1.f})
  P.Emplace(FRotator(-30,0,Side*24),FVector(91*L->Neck,Side*19,77),FVector(.10f,.10f,.34f*L->Horn));
 for(int I=0;I<5;++I)
  P.Emplace(FRotator(-20,0,0),FVector(22.f-I*22,0,36),FVector(.12f,.12f,.23f+I*.02f));
 return P;
}
inline TArray<FTransform> WingParts(int Id,float Side) {
 TArray<FTransform> P;const auto* L=Look(Id);if(!L)return P;
 // Two rounded panels and two spars per wing, hinged at the shoulder.
 P.Emplace(FRotator(0,Side*24,0),FVector(-16,Side*52*L->Span,0),FVector(.70f,1.1f*L->Span,.065f));
 P.Emplace(FRotator(0,Side*40,0),FVector(-58,Side*94*L->Span,0),FVector(.52f,.65f*L->Span,.05f));
 P.Emplace(FRotator(0,Side*18,0),FVector(12,Side*47*L->Span,5),FVector(.10f,1.0f*L->Span,.10f));
 return P;
}
inline float WingRoll(MoonfallDragons::EFlightMode Mode,float Time,bool ReduceMotion) {
 using M=MoonfallDragons::EFlightMode;
 if(Mode==M::Grounded)return 58.f;
 if(ReduceMotion)return 0.f;
 const float Frequency=Mode==M::TakingOff||Mode==M::Landing?5.f:3.f;
 return 22.f*FMath::Sin(Time*Frequency);
}
static_assert(sizeof(Looks)/sizeof(Looks[0])==MoonfallDragons::Count,"Visual identity for every dragon");
}
