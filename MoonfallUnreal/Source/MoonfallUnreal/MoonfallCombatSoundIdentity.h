#pragma once
namespace MoonfallCombatSound {
struct FProfile { const char* Name; float Pitch; float Gain; };
inline constexpr FProfile Weapons[]={
 {"BalancedSword",1.f,1.f},{"Greatsword",.82f,1.f},{"DuelistBlade",1.10f,.92f},{"Daggers",1.22f,.85f},
 {"Staff",.88f,.95f},{"Wand",1.16f,.85f},{"Spellblade",.96f,1.f},{"ArcaneFocus",1.08f,.90f}
};
inline constexpr FProfile Schools[]={
 {"Flame",.92f,1.f},{"Frost",1.08f,.94f},{"Arcane",1.12f,.95f},
 {"Restoration",1.04f,.80f},{"Storm",.85f,1.f},{"Nature",.96f,.90f}
};
constexpr FProfile Weapon(int Style){return Style>=0&&Style<8?Weapons[Style]:FProfile{"",1.f,1.f};}
constexpr FProfile School(int Index){return Index>=0&&Index<6?Schools[Index]:FProfile{"",1.f,1.f};}
constexpr bool ValidProfiles(){
 for(const auto P:Weapons)if(!P.Name[0]||P.Pitch<.8f||P.Pitch>1.25f||P.Gain<.8f||P.Gain>1.f)return false;
 for(const auto P:Schools)if(!P.Name[0]||P.Pitch<.8f||P.Pitch>1.25f||P.Gain<.8f||P.Gain>1.f)return false;
 return Weapon(-1).Pitch==1.f&&School(6).Gain==1.f;
}
static_assert(ValidProfiles(),"Combat identity profiles must remain bounded");
}
