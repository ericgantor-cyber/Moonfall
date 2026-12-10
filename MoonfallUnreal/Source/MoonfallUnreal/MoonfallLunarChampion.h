#pragma once
namespace MoonfallLunarChampion {
constexpr int Special(int Region,int Phase,int Sequence,int DefaultMove){
 if(Region<0||Region>=6||Phase<2||Phase>3||Sequence<=0)return DefaultMove;
 const int Interval=Phase==3?3:4;
 if(Sequence%Interval!=0)return DefaultMove;
 constexpr int Primary[6]={2,4,1,3,5,1};
 constexpr int Secondary[6]={1,3,5,2,4,2};
 return Phase==3&&(Sequence/Interval)%2==0?Secondary[Region]:Primary[Region];
}
constexpr const char* Name(int Region,int Move){
 if(Region<0||Region>=6||Move<1||Move>5)return "";
 constexpr const char* Names[6][5]={
 {"Ashen Cleave","Cinderfall","Ember Rush","Ash Cyclone","Falling Cinder"},
 {"Thorn Cleave","Rootbreaker","Briar Rush","Moonveil Spiral","Canopy Fall"},
 {"Hollow Crescent","Grave Impact","Rift Rush","Echo Spiral","Starfall"},
 {"Iron Crescent","Forge Hammer","Sentinel Charge","Gearstorm","Foundry Fall"},
 {"Frost Crescent","Glacial Impact","Ice Rush","Winter Spiral","Frostmoon Fall"},
 {"Eclipse Cleave","Umbra Impact","Shadow Rush","Darkmoon Spiral","Eclipse Fall"}};
 return Names[Region][Move-1];
}
static_assert(Special(0,2,4,0)==2&&Special(1,2,4,0)==4);
static_assert(Special(4,3,6,0)==4&&Special(4,3,3,0)==5);
static_assert(Special(-1,3,3,2)==2&&Special(0,1,4,0)==0);
static_assert(Special(0,2,5,3)==3&&Name(5,1)[0]=='E');
}
