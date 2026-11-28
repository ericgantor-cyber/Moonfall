#pragma once
namespace MoonfallAttributes {
 constexpr int Clamp(int Value,int Low,int High) {
  return Value<Low?Low:Value>High?High:Value;
 }
 // Derived points only. No new persistent fields or random rolls.
 struct FPrimary {int Strength=0,Agility=0,Intellect=0,Stamina=0;};
 constexpr FPrimary BuildPrimary(int Level,int WeaponTier,int ArmorTier,int AccessoryTier) {
  const int Base=10+2*(Clamp(Level,1,100)-1);
  return {Base+2*Clamp(WeaponTier,0,25),
          Base+Clamp(WeaponTier,0,25)+Clamp(ArmorTier,0,25),
          Base+2*Clamp(AccessoryTier,0,25),
          Base+2*Clamp(ArmorTier,0,25)};
 }
 // Strength, Agility and Intellect affect hostile damage; Stamina remains proposed.
 constexpr int PhysicalBonusBps(int Strength) {return Clamp(Strength,0,250)*8;}
 constexpr int FinesseBonusBps(int Agility) {return Clamp(Agility,0,250)*4;}
 // Combine additive physical bonuses before multiplying existing damage.
 constexpr int MeleeBonusBps(FPrimary Stats) {
  return PhysicalBonusBps(Stats.Strength)+FinesseBonusBps(Stats.Agility);
 }
 constexpr int SpellBonusBps(int Intellect) {return Clamp(Intellect,0,250)*8;}
 constexpr int HealthBonus(int Stamina) {return Clamp(Stamina,0,250)*2;}
}
