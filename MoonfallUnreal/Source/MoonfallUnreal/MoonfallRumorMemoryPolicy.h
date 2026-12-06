#pragma once
#include <cmath>

namespace MoonfallRumorMemory
{
 inline bool ValidClock(double Now){return std::isfinite(Now)&&Now>=0.0;}
 inline bool Live(double Now,double Expiry){
  return ValidClock(Now)&&std::isfinite(Expiry)&&Expiry>Now;
 }
 constexpr bool ValidRecord(int Confidence,int Hops,bool Direct,bool Report,bool Crime){
  if(Confidence<20||Confidence>100||Hops<0||Hops>3)return false;
  if(Direct)return !Report&&Hops==0&&Confidence==100;
  if(Report)return Crime&&Hops==1&&Confidence==90;
  return !Crime&&Hops>=1&&Confidence<=75;
 }
 constexpr bool OrdinaryRelay(bool Crime,bool Report,int Confidence,int Hops){
  return !Crime&&!Report&&Confidence>=20&&Confidence<=100&&Hops>=0&&Hops<3
      &&Confidence*3/4>=20;
 }
}
