#pragma once
namespace MoonfallLegacyDragons {
// Original boss identities; these native profiles are a provisional mapping
// to the existing grounded boss move set, not authored dragon animations.
struct Profile {const char* Id;const char* Name;const char* Element;const char* Fury;int Signature;float Health,Damage;};
inline constexpr Profile Profiles[]={
 {"thaloryx","Thaloryx","Water","TIDAL FURY",4,1.15f,1.04f},
 {"aerys","Aerys","Ice / Storm","TEMPEST FURY",3,1.10f,1.06f},
 {"ignaroth","Ignaroth","Infernal Fire","INFERNAL FURY",5,1.18f,1.08f},
 {"terrakon","Terrakon","Earth","EARTHQUAKE",2,1.25f,1.05f},
 {"aetherion","Aetherion","All Elements","ELEMENTAL APOCALYPSE",1,1.30f,1.10f}
};
constexpr bool Valid(int id){return id>=0&&id<5;}
// Authored legacy encounters use recurring specials, never health phases.
constexpr bool UsesRecurringCombat(int id,bool regional,bool divine){return Valid(id)&&regional&&!divine;}
constexpr int FuryMove(int id,int sequence){
 if(!Valid(id)||sequence<=0||sequence%6!=0)return 0;
 return id==4?1+((sequence/6-1)%5):Profiles[id].Signature;
}
constexpr const char* FuryLabel(int id,int sequence){
 return FuryMove(id,sequence)?Profiles[id].Fury:"";
}
}
