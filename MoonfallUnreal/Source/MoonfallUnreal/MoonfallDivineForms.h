#pragma once
// Pure phase presentation and signature geometry for the two native gods.
// Stable move IDs preserve existing Blueprint animation bindings.
namespace MoonfallDivineForms {
enum class God { VoidReaper, EclipseQueen };
constexpr bool Valid(God god,int phase){return (god==God::VoidReaper||god==God::EclipseQueen)&&phase>=1&&phase<=3;}
constexpr const char* Form(God god,int phase){
 if(!Valid(god,phase))return "";
 if(god==God::VoidReaper)return phase==1?"Void Reaper":phase==2?"Unbound Void":"Abyssal Sovereign";
 return phase==1?"Eclipse Queen":phase==2?"Veil of Midnight":"Sovereign Eclipse";
}
struct Signature {
 bool Alternate=false,HeroCentered=false;
 float Radius=0.f,Warning=0.f,Damage=0.f;
 const char* Move="",*Label="";
};
constexpr Signature For(God god,int phase,int resolved){
 if(!Valid(god,phase)||resolved<0)return {};
 const bool z=god==God::VoidReaper;
 // Phase two introduces the alternate after two resolved casts; final
 // phase alternates from its second cast. Interrupted casts do not count.
 const bool alternate=phase==3?resolved%2==1:phase==2&&resolved%3==2;
 const float radius=z?(alternate?440.f:300.f):(alternate?350.f:410.f);
 return {alternate,z!=alternate,radius+(phase==2?20.f:phase==3?35.f:0.f),
     phase==3?1.2f:1.7f,z?(phase==3?1.95f:1.8f):(phase==3?1.7f:1.5f),
     z?(alternate?"VoidCollapse":"VoidJudgment"):(alternate?"EclipseMark":"EclipsePulse"),
     z?(alternate?"VOID COLLAPSE":"VOID JUDGMENT"):(alternate?"ECLIPSE MARK":"ECLIPSE PULSE")};
}
}
