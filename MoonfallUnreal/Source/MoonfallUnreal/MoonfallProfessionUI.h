#pragma once
namespace MoonfallProfessionUI {
 constexpr int LineCount=52;
 constexpr float RowTop=123.f,RowHeight=22.f,NavBottom=65.f,NavHeight=28.f,Inset=15.f;
 constexpr float NavTop(float PanelHeight){return PanelHeight-NavBottom-NavHeight;}
 constexpr int NavDirection(float X,float Y,float L,float T,float W,float H){
  return H>=280.f&&W>2.f*Inset&&X>=L+Inset&&X<L+W-Inset&&Y>=T+NavTop(H)&&Y<T+H-NavBottom
   ?(X<L+W*.5f?-1:1):0;
 }
 constexpr int Rows(float PanelHeight) {
  if(!(PanelHeight>=280.f)) return 1;
  // Clamp in floating point before conversion, including oversized viewports.
  if(PanelHeight>=RowTop+NavBottom+NavHeight+LineCount*RowHeight)return LineCount;
  const int N=int((NavTop(PanelHeight)-RowTop)/RowHeight);
  return N<1?1:N>LineCount?LineCount:N;
 }
 constexpr int Start(int Offset,int Visible) {
  if(Visible<1||Visible>=LineCount) return 0;
  return Offset<0?0:Offset>LineCount-Visible?LineCount-Visible:Offset;
 }
 constexpr int Step(int Offset,int Visible,int Direction) {
  const int Current=Start(Offset,Visible);
  return Direction==1?Start(Current+1,Visible):Direction==-1?Start(Current-1,Visible):Current;
 }
 static_assert(Rows(280.f)==2&&Rows(860.f)==29&&Rows(1000.f)==35&&Rows(1100.f)==40&&Rows(1200.f)==44&&Rows(1400.f)==LineCount,"Rows fit above navigation");
 static_assert(Rows(1.e30f)==LineCount&&Rows(-1.f)==1,"Extreme viewport sizes remain bounded");
 static_assert(NavDirection(20,10,0,0,300,100)==0,"Undersized panels cannot receive navigation");
 static_assert(Start(99,2)==50&&Step(50,2,1)==50&&Step(0,2,-1)==0,"Scroll clamps");
 static_assert(NavDirection(20,189,0,0,300,280)==-1&&NavDirection(250,189,0,0,300,280)==1,"Navigation halves");
 static_assert(NavDirection(20,186,0,0,300,280)==0&&NavDirection(20,215,0,0,300,280)==0,"Navigation bounds");
}
