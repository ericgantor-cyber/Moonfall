#pragma once
namespace MoonfallNorth {
enum class EInteriorAudio : int { Outside, Tavern, Dungeon, Count };
struct FInteriorAudio { int GainPercent, LowPassHz; };
constexpr FInteriorAudio InteriorAudio(EInteriorAudio Type){
 switch(Type){
 case EInteriorAudio::Tavern:return {45,2200};
 case EInteriorAudio::Dungeon:return {30,1400};
 default:return {100,20000};
 }
}
// One interior loop and a separate sparse cue lane; outside never selects assets.
constexpr int InteriorLoopIndex(EInteriorAudio Type){
 return Type==EInteriorAudio::Tavern?0:Type==EInteriorAudio::Dungeon?1:-1;
}
constexpr int InteriorCueIndex(EInteriorAudio Type,int Step){
 if(Step<0||Step>=3600)return -1;
 if(Type==EInteriorAudio::Tavern&&Step>=35&&(Step-35)%65==0)return ((Step-35)/65)%3;
 if(Type==EInteriorAudio::Dungeon&&Step>=55&&(Step-55)%115==0)return 3+((Step-55)/115)%2;
 return -1;
}
constexpr bool ValidInteriorCues(){
 for(int T=0;T<3;++T){
  int Prev=-1000,Count=0;
  for(int S=0;S<3600;++S){
   const int Cue=InteriorCueIndex(static_cast<EInteriorAudio>(T),S);
   if(Cue<0)continue;
   if(T==0||S-Prev<65||Cue>4)return false;
   Prev=S;++Count;
  }
  if(T!=0&&Count<20)return false;
 }
 return InteriorLoopIndex(EInteriorAudio::Outside)==-1&&InteriorLoopIndex(EInteriorAudio::Tavern)==0&&InteriorLoopIndex(EInteriorAudio::Dungeon)==1;
}
static_assert(ValidInteriorCues(),"Interior cues must stay sparse and isolated");
constexpr int ApproachAudio(int Value,int Target,int Step){
 if(Step<=0)return Value;
 return Value<Target?(Target-Value<=Step?Target:Value+Step):
        Value>Target?(Value-Target<=Step?Target:Value-Step):Value;
}
// Combat ambience retreats quickly, and recovers more gradually.
constexpr int CombatDuck(int Current,bool Combat){
 return ApproachAudio(Current,Combat?45:100,Combat?25:10);
}
static_assert(CombatDuck(100,true)==75&&CombatDuck(50,true)==45&&CombatDuck(45,false)==55);
constexpr FInteriorAudio AdvanceInteriorAudio(FInteriorAudio Current,EInteriorAudio Type){
 const auto Target=InteriorAudio(Type);
 return {ApproachAudio(Current.GainPercent,Target.GainPercent,15),
         ApproachAudio(Current.LowPassHz,Target.LowPassHz,3800)};
}
constexpr bool ValidInteriorAudio(){
 for(int T=0;T<static_cast<int>(EInteriorAudio::Count);++T){
  const auto Type=static_cast<EInteriorAudio>(T);
  auto P=InteriorAudio(EInteriorAudio::Outside);
  for(int I=0;I<6;++I){
   P=AdvanceInteriorAudio(P,Type);
   if(P.GainPercent<30||P.GainPercent>100||P.LowPassHz<1400||P.LowPassHz>20000)return false;
  }
  const auto Target=InteriorAudio(Type);
  if(P.GainPercent!=Target.GainPercent||P.LowPassHz!=Target.LowPassHz)return false;
  for(int I=0;I<6;++I)P=AdvanceInteriorAudio(P,EInteriorAudio::Outside);
  if(P.GainPercent!=100||P.LowPassHz!=20000)return false;
 }
 return true;
}
static_assert(ValidInteriorAudio(),"Indoor ambience must smoothly return to outdoor levels");
}
