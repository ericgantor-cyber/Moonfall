#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include "MoonfallMenuScale.h"

namespace MoonfallCurrencyLayout {
 // Exact integer display, including large balances. Never abbreviate,
 // round or modify actual wallet values.
 inline std::string FormatAmount(std::int64_t Value) {
  std::string Digits=std::to_string(Value);
  const std::size_t First=Digits.front()=='-'?1u:0u;
  for(std::size_t End=Digits.size();End>First+3u;){
   End-=3u;
   Digits.insert(End,1,',');
  }
  return Digits;
 }
 constexpr int Count=5; // optional bag prefix, gold, silver, copper, salvage
 constexpr float Gap=12.f,CompactGap=6.f;
 struct Plan {
  float X[Count]{},Y[Count]{};
  float Scale=0.f,Width=0.f,Height=0.f,Spacing=Gap;
  bool Valid=false,PrefixAbove=false;
 };
 inline float Min(float A,float B){return A<B?A:B;}
 inline float Max(float A,float B){return A>B?A:B;}
 // Shared backpack button geometry for drawing and pointer hit testing.
 struct BagButton {
  float X=0.f,Y=0.f,W=0.f,H=0.f;
  bool Valid=false;
  bool Hit(float PX,float PY) const {
   return Valid&&std::isfinite(PX)&&std::isfinite(PY)&&PX>=X&&PX<X+W&&PY>=Y&&PY<Y+H;
  }
 };
 inline BagButton ResolveBagButton(float Width,float Height){
  if(!std::isfinite(Width)||!std::isfinite(Height)||Width<320.f||Height<304.f)return {};
  const auto V=MoonfallMenuScale::Viewport(Width,Height);
  Width=V.Width;Height=V.Height;
  const float Radius=Max(50.f,Min(80.f,Min(Width,Height)*0.092f));
  const float W=Min(180.f,Width-(2.f*Radius+61.f));
  if(W<64.f)return {};
  return {V.ToPhysical(Width-18.f-W),V.ToPhysical(Height-22.f),V.ToPhysical(W),V.ToPhysical(20.f),true};
 }
 inline Plan Resolve(const float (&Widths)[Count],float TextHeight,
                     float AvailableWidth,float AvailableHeight,float MaxScale,bool HasPrefix) {
  Plan Result{};
  if(!std::isfinite(AvailableWidth)||!std::isfinite(AvailableHeight)||!std::isfinite(MaxScale)
     ||!std::isfinite(TextHeight)||AvailableWidth<=0.f||AvailableHeight<=0.f
     ||MaxScale<=0.f||TextHeight<=0.f)return Result;
  const int First=HasPrefix?0:1;
  float CurrencyTextWidth=0.f;
  for(int I=First;I<Count;++I){
   if(!std::isfinite(Widths[I])||Widths[I]<0.f||Widths[I]>100000.f)return Result;
   if(I>0)CurrencyTextWidth+=Widths[I];
  }
  const float RowGap=3.f;
  const float PrefixWidth=HasPrefix?Widths[0]:0.f;
  const auto SingleFit=[&](float Spacing){
   const float W=CurrencyTextWidth+3.f*Spacing+(HasPrefix?PrefixWidth+Spacing:0.f);
   return Min(MaxScale,Min(AvailableWidth/Max(1.f,W),AvailableHeight/TextHeight));
  };
  const auto StackedFit=[&](float Spacing){
   if(!HasPrefix)return 0.f;
   const float W=Max(CurrencyTextWidth+3.f*Spacing,PrefixWidth);
   return Min(MaxScale,Min(AvailableWidth/Max(1.f,W),(AvailableHeight-RowGap)/(2.f*TextHeight)));
  };
  // Reduce only gaps first when space is constrained, preserving exact values.
  const float NormalBest=Max(SingleFit(Gap),StackedFit(Gap));
  const float CompactBest=Max(SingleFit(CompactGap),StackedFit(CompactGap));
  Result.Spacing=NormalBest<0.75f&&CompactBest>NormalBest+0.01f?CompactGap:Gap;
  const float CurrencyWidth=CurrencyTextWidth+3.f*Result.Spacing;
  const float SingleWidth=CurrencyWidth+(HasPrefix?PrefixWidth+Result.Spacing:0.f);
  const float SingleScale=SingleFit(Result.Spacing);
  const float StackedWidth=Max(CurrencyWidth,PrefixWidth);
  const float StackedScale=StackedFit(Result.Spacing);
  // Keep all four currencies together; only the optional bag label may wrap.
  Result.PrefixAbove=HasPrefix&&SingleScale<0.65f&&StackedScale>SingleScale+0.05f;
  Result.Scale=Result.PrefixAbove?StackedScale:SingleScale;
  if(!std::isfinite(Result.Scale)||Result.Scale<=0.f)return Plan{};
  const float RowY=Result.PrefixAbove?TextHeight*Result.Scale+RowGap:0.f;
  float Cursor=0.f;
  for(int I=First;I<Count;++I){
   if(Result.PrefixAbove&&I==1)Cursor=0.f;
   Result.X[I]=Cursor;
   Result.Y[I]=I==0?0.f:RowY;
   Cursor+=(Widths[I]+Result.Spacing)*Result.Scale;
  }
  Result.Width=(Result.PrefixAbove?StackedWidth:SingleWidth)*Result.Scale;
  Result.Height=TextHeight*Result.Scale+RowY;
  Result.Valid=true;
  return Result;
 }
}
