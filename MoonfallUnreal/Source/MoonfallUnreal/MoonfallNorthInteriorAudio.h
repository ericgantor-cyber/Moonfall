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
constexpr int ApproachAudio(int Value,int Target,int Step){
 if(Step<=0)return Value;
 return Value<Target?(Target-Value<=Step?Target:Value+Step):
        Value>Target?(Value-Target<=Step?Target:Value-Step):Value;
}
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
