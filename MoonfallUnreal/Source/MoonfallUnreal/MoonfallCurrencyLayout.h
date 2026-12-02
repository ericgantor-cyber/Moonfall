#pragma once
#include <cmath>
#include <cstdint>
#include <string>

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
 constexpr float Gap=12.f;
 struct Plan {
  float X[Count]{},Y[Count]{};
  float Scale=0.f,Width=0.f,Height=0.f;
  bool Valid=false,PrefixAbove=false;
 };
 inline float Min(float A,float B){return A<B?A:B;}
 inline float Max(float A,float B){return A>B?A:B;}
 inline Plan Resolve(const float (&Widths)[Count],float TextHeight,
                     float AvailableWidth,float AvailableHeight,float MaxScale,bool HasPrefix) {
  Plan Result{};
  if(!std::isfinite(AvailableWidth)||!std::isfinite(AvailableHeight)||!std::isfinite(MaxScale)
     ||!std::isfinite(TextHeight)||AvailableWidth<=0.f||AvailableHeight<=0.f
     ||MaxScale<=0.f||TextHeight<=0.f)return Result;
  const int First=HasPrefix?0:1;
  float CurrencyWidth=3.f*Gap;
  for(int I=First;I<Count;++I){
   if(!std::isfinite(Widths[I])||Widths[I]<0.f||Widths[I]>100000.f)return Result;
   if(I>0)CurrencyWidth+=Widths[I];
  }
  const float SingleWidth=CurrencyWidth+(HasPrefix?Widths[0]+Gap:0.f);
  const float SingleScale=Min(MaxScale,Min(AvailableWidth/Max(1.f,SingleWidth),AvailableHeight/TextHeight));
  const float RowGap=3.f;
  const float StackedWidth=Max(CurrencyWidth,Widths[0]);
  const float StackedScale=HasPrefix?Min(MaxScale,Min(AvailableWidth/Max(1.f,StackedWidth),
      (AvailableHeight-RowGap)/(2.f*TextHeight))):0.f;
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
   Cursor+=(Widths[I]+Gap)*Result.Scale;
  }
  Result.Width=(Result.PrefixAbove?StackedWidth:SingleWidth)*Result.Scale;
  Result.Height=TextHeight*Result.Scale+RowY;
  Result.Valid=true;
  return Result;
 }
}
