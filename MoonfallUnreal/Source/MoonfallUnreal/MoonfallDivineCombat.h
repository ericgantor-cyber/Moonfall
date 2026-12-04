#pragma once
// Exact relic identity is verified by the caller. Reuse existing combat
// pipelines and animation styles; no independent damage event or free cast.
namespace MoonfallDivineCombat {
struct Profile { int Style; const char* Ability; const char* Description; };
inline constexpr Profile Profiles[4]={
 {1,"Void Rend","Overhead attacks deal 8% more damage; low sweeps deal 12% more posture damage."},
 {2,"Eclipse Rhythm","Every second connected combo strike deals 8% more damage."},
 {4,"Grave Harvest","Low sweeps deal 10% more damage; Nature spells deal 6% more damage."},
 {6,"Fallen Radiance","Flame and Arcane spells deal 6% more damage; overhead strikes deal 5% more damage."}
};
constexpr bool Valid(int relic){return relic>=0&&relic<4;}
constexpr int Style(int relic){return Valid(relic)?Profiles[relic].Style:-1;}
constexpr float Melee(int relic,int angle,int priorStage){
 if(!Valid(relic)||angle<0||angle>3||priorStage<0||priorStage>11)return 1.f;
 return relic==0&&angle==0?1.08f:
        relic==1&&priorStage%2==1?1.08f:
        relic==2&&angle==2?1.10f:
        relic==3&&angle==0?1.05f:1.f;
}
constexpr float Posture(int relic,int angle){return relic==0&&angle==2?1.12f:1.f;}
constexpr float Spell(int relic,int school){
 return relic==2&&school==5?1.06f:relic==3&&(school==0||school==2)?1.06f:1.f;
}
} // namespace MoonfallDivineCombat
