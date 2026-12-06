#pragma once
namespace MoonfallRegionalRecovery
{
 // Escalation retains the original 35/65 thresholds. Recovery uses a
 // five-point margin so residents do not oscillate on adjacent pulses.
 constexpr int Band(int Danger,int Previous) {
  if(Danger<0||Danger>100)return 0;
  if(Danger>=65)return 2;
  if(Previous==2&&Danger>=60)return 2;
  if(Danger>=35)return 1;
  if((Previous==1||Previous==2)&&Danger>=30)return 1;
  return 0;
 }
 constexpr int EffectiveDanger(int Danger,int ConcernBand) {
  if(Danger<0||Danger>100)return Danger;
  if(ConcernBand==2&&Danger<65)return 65;
  if(ConcernBand==1&&Danger<35)return 35;
  return Danger;
 }
 static_assert(Band(65,0)==2&&Band(35,0)==1);
 static_assert(Band(60,2)==2&&Band(59,2)==1);
 static_assert(Band(30,1)==1&&Band(29,1)==0);
}
