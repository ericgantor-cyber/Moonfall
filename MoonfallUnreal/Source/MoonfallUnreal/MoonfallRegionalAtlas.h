#pragma once
#include "MoonfallNorthContinentLayout.h"
namespace MoonfallRegionalAtlas {
 struct FRect { float X,Y,W,H; };
 constexpr FRect Node(int Id,float W,float H) {
  if(!MoonfallNorth::ValidZone(Id)||!(W>=276&&W<=10000&&H>=216&&H<=10000)) return {};
  const auto P=MoonfallNorth::ContinentCenters[Id];
  const float Gap=(H-102.f)/5.f;
  return {W*(P.Xcm<0?.25f:.71f)-W*.22f,54.f+Gap*(4.f-float(P.Ycm)/13000.f),W*.44f,Gap-2.f<37.f?Gap-2.f:37.f};
 }
 constexpr int Hit(float X,float Y,float W,float H) {
  for(int I=0;I<MoonfallNorth::ZoneCount;++I) {
   const auto R=Node(I,W,H);
   if(R.W>0&&R.H>0&&X>=R.X&&X<R.X+R.W&&Y>=R.Y&&Y<R.Y+R.H) return I;
  }
  return -1;
 }
 constexpr int Step(int Current,int Direction,unsigned Available) {
  if(Direction!=1&&Direction!=-1) return -1;
  if(Current<-1||Current>=MoonfallNorth::ZoneCount) Current=-1;
  for(int I=0;I<=MoonfallNorth::ZoneCount;++I) {
   constexpr int Slots=MoonfallNorth::ZoneCount+1;
   Current=(Current+1+Direction+Slots)%Slots-1;
   if(Current<0||(Available&(1u<<Current))) return Current;
  }
  return -1;
 }
 // Route only across visited regions with a resolved bank waypoint.
 // This is a catalog connectivity hint, not a navmesh path or teleport.
 constexpr MoonfallNorth::FRoute KnownRoute(int Start,int Goal,unsigned Available){
  using namespace MoonfallNorth;
  FRoute Out{};
  if(!ValidZone(Start)||!ValidZone(Goal)||!(Available&(1u<<Start))||!(Available&(1u<<Goal)))return Out;
  int Prev[ZoneCount]{},Queue[ZoneCount]{};
  for(int I=0;I<ZoneCount;++I)Prev[I]=-1;
  unsigned Seen=1u<<Start;
  int Head=0,Tail=0;
  Queue[Tail++]=Start;
  while(Head<Tail&&!(Seen&(1u<<Goal))){
   const int Current=Queue[Head++];
   for(int Next=0;Next<ZoneCount;++Next){
    const unsigned Bit=1u<<Next;
    if((Available&Bit)&&!(Seen&Bit)&&Linked(Current,Next)){
     Seen|=Bit;Prev[Next]=Current;Queue[Tail++]=Next;
    }
   }
  }
  if(!(Seen&(1u<<Goal)))return Out;
  int Reverse[ZoneCount]{},Count=0;
  for(int I=Goal;I!=-1;I=Prev[I])Reverse[Count++]=I;
  Out.Length=Count;
  for(int I=0;I<Count;++I)Out.Stops[I]=Reverse[Count-1-I];
  return Out;
 }
 constexpr bool RouteEdge(const MoonfallNorth::FRoute& Route,int A,int B){
  if(Route.Length<2||Route.Length>MoonfallNorth::ZoneCount)return false;
  for(int I=1;I<Route.Length;++I)
   if((Route.Stops[I-1]==A&&Route.Stops[I]==B)||(Route.Stops[I-1]==B&&Route.Stops[I]==A))return true;
  return false;
 }
 static_assert(KnownRoute(0,8,511u).Length==MoonfallNorth::ShortestRoute(0,8).Length);
 static_assert(KnownRoute(0,8,257u).Length==0);
 static_assert(KnownRoute(0,0,1u).Length==1);
 static_assert(RouteEdge(KnownRoute(0,1,3u),0,1));
 static_assert(Step(-1,1,1u)==0);
 static_assert(Step(-1,-1,1u<<(MoonfallNorth::ZoneCount-1))==MoonfallNorth::ZoneCount-1);
 static_assert(Step(0,1,0u)==-1);
 static_assert(Step(MoonfallNorth::ZoneCount-1,1,~0u)==-1);
}
