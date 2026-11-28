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
          Base+Clamp(ArmorTier,0,25)};
 }
 // Strength, Agility and Intellect affect hostile damage. Stamina tracks existing health progression.
 constexpr int PhysicalBonusBps(int Strength) {return Clamp(Strength,0,250)*8;}
 constexpr int FinesseBonusBps(int Agility) {return Clamp(Agility,0,250)*4;}
 // Combine additive physical bonuses before multiplying existing damage.
 constexpr int MeleeBonusBps(FPrimary Stats) {
  return PhysicalBonusBps(Stats.Strength)+FinesseBonusBps(Stats.Agility);
 }
 constexpr int SpellBonusBps(int Intellect) {return Clamp(Intellect,0,250)*8;}
 // Only earned points above the baseline contribute to existing permanent health.
 constexpr int HealthBonus(int Stamina) {return (Clamp(Stamina,10,233)-10)*2;}
 // Owned boots grant 0.4% ground movement speed per tier, capped at 10%.
 constexpr int SpeedBonusBps(int FeetTier) {return 40*Clamp(FeetTier,0,25);}
 // Owned bracers convert 0.2% of confirmed damage per tier into health, capped at 5%.
 constexpr int LeechBonusBps(int WristTier) {return 20*Clamp(WristTier,0,25);}
 constexpr int LevelHealthGain(int Levels) {return 4*Clamp(Levels,0,99);}
 constexpr int ArmorHealthDelta(int Before,int After) {return 2*(Clamp(After,0,25)-Clamp(Before,0,25));}
}
