#pragma once
// Shared, engine-independent hospitality decisions. No Tick or save schema.
namespace MoonfallInnkeeper {
enum class DutyState { Emergency, Storm, Caution, Breakfast, Cleaning, Supplies, Supper, Evening, Rest };
constexpr DutyState ResolveDuty(float hour,bool danger,bool storm,int regionalDanger){
 if(danger)return DutyState::Emergency;
 if(storm)return DutyState::Storm;
 if(regionalDanger>=65&&regionalDanger<=100)return DutyState::Caution;
 if(hour>=6&&hour<10)return DutyState::Breakfast;
 if(hour>=10&&hour<13)return DutyState::Cleaning;
 if(hour>=13&&hour<17)return DutyState::Supplies;
 if(hour>=17&&hour<21)return DutyState::Supper;
 if(hour>=21&&hour<24)return DutyState::Evening;
 return DutyState::Rest;
}
constexpr bool ValidService(int choice){return choice==3||choice==4;}
constexpr int Price(int choice){return choice==3?25:choice==4?80:0;}
constexpr float HealthFraction(int choice){return choice==3?.25f:choice==4?.75f:0.f;}
constexpr float ManaFraction(int choice){return choice==3?0.f:choice==4?.5f:0.f;}
constexpr float StaminaFraction(int choice){return choice==3?.5f:choice==4?1.f:0.f;}
static_assert(ResolveDuty(6,false,false,0)==DutyState::Breakfast,"Breakfast shift");
static_assert(ResolveDuty(10,false,false,0)==DutyState::Cleaning,"Room cleaning");
static_assert(ResolveDuty(13,false,false,0)==DutyState::Supplies,"Pantry shift");
static_assert(ResolveDuty(17,false,false,0)==DutyState::Supper,"Supper shift");
static_assert(ResolveDuty(21,false,false,0)==DutyState::Evening,"Evening shift");
static_assert(ResolveDuty(0,false,false,0)==DutyState::Rest,"Night shift");
static_assert(ResolveDuty(18,true,true,90)==DutyState::Emergency,"Danger first");
static_assert(ResolveDuty(18,false,true,90)==DutyState::Storm,"Storm before regional warning");
static_assert(ResolveDuty(18,false,false,65)==DutyState::Caution,"Regional danger");
static_assert(!ValidService(2)&&!ValidService(5)&&Price(3)==25&&Price(4)==80,"Service boundaries");
}
