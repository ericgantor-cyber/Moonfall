#pragma once
namespace MoonfallJourneyUI {
struct FRect {
 float X=0,Y=0,W=0,H=0;
 constexpr bool Hit(float PX,float PY)const{return W>0&&H>0&&PX>=X&&PX<X+W&&PY>=Y&&PY<Y+H;}
};
constexpr bool Valid(float W,float H){return W>=276&&W<=900&&H>=216&&H<=650;}
constexpr FRect Toggle(float W,float H){
 return Valid(W,H)?FRect{(W-84)/2,H-28,84,22}:FRect{};
}
constexpr FRect Claim(float W,float H){
 return Valid(W,H)?FRect{W-96,H-28,84,22}:FRect{};
}
constexpr int FirstAvailable(unsigned Mask){
 for(int I=0;I<3;++I)if(Mask&(1u<<I))return I*3;
 return 0;
}
constexpr FRect Cell(float W,float H,int Index){
 if(!Valid(W,H)||Index<0||Index>=9)return {};
 const float CW=(W-40)/3;
 return {12+(Index%3)*(CW+8),66+(Index/3)*36,CW,32};
}
constexpr int Hit(float W,float H,float X,float Y){
 for(int I=0;I<9;++I)if(Cell(W,H,I).Hit(X,Y))return I;
 return -1;
}
constexpr int Step(int Selected,int Delta){
 const int S=Selected<0||Selected>=9?0:Selected;
 const int N=S+Delta;
 return N<0?0:N>8?8:N;
}
static_assert(Hit(276,216,13,67)==0&&Hit(276,216,13,139)==6);
static_assert(!Toggle(276,216).Hit(1,1)&&Toggle(276,216).Y>=Cell(276,216,8).Y+32);
static_assert(Claim(276,216).X>=Toggle(276,216).X+Toggle(276,216).W);
static_assert(Claim(900,650).X+Claim(900,650).W<=900);
static_assert(Claim(276,216).Hit(181,189)&&Hit(276,216,181,189)==-1);
static_assert(!Claim(275,216).Hit(181,189)&&!Claim(276,215).Hit(181,189));
static_assert(FirstAvailable(0)==0&&FirstAvailable(1)==0&&FirstAvailable(2)==3&&FirstAvailable(4)==6&&FirstAvailable(6)==3);
}
